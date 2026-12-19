/*
 * File:    src/jit68k.c
 * Project: JAmiga
 *
 * Copyright (C) 2026 Peter Werno
 *
 * This library is free software; you can redistribute it and/or
 * modify it under the terms of the GNU Lesser General Public
 * License as published by the Free Software Foundation; either
 * version 2.1 of the License, or (at your option) any later version.
 *
 * This library is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 * Lesser General Public License for more details.
 *
 * You should have received a copy of the GNU Lesser General Public
 * License along with this library; if not, see
 * <https://www.gnu.org/licenses/>.
 *
 * Peter Werno <pwerno@gmx.de>
 *
 */

/*
 * VM side of the 68k JIT compiler: CPU detection, code cache, translation
 * of a method and entering its native code. See jit.h and jitemit.c.
 */

#include "jit.h"

#ifdef JAMIGA_JIT

#include <stddef.h>
#include <stdlib.h>
#include <string.h>
#include <exec/execbase.h>
#include <exec/memory.h>
#include <proto/exec.h>
#include <proto/dos.h>

#include "class.h"
#include "runtime.h"
#include "gc.h"
#include "jnienv.h"

/* the generated code uses these frame offsets */
typedef char jitCheckPc[(offsetof(struct MethodFrame, pc) == JIT_FRAME_PC) ? 1 : -1];
typedef char jitCheckSp[(offsetof(struct MethodFrame, stackPointer) == JIT_FRAME_STACKPTR) ? 1 : -1];
typedef char jitCheckStack[(offsetof(struct MethodFrame, stack) == JIT_FRAME_STACK) ? 1 : -1];
typedef char jitCheckHandle[(offsetof(struct JavaHeapEntry, address) == 0) ? 1 : -1];

extern struct ExecBase *SysBase;
extern int debug;

int jitEnabled = 0;
static int jitVerbose = 0;

static struct JitTarget jitTarget;
static struct SignalSemaphore jitSem;
static long jitCacheUsed = 0;
static long jitCacheMax = 128 * 1024;

typedef long (*JitEnterFunc)(void *code, unsigned long *locals,
                             unsigned long *stackTop, struct MethodFrame *frame);

/* 68000: division helpers called by the generated code (divisor != 0) */
static long JitIDiv(long a, long b) {
	if(b == -1) return (long)(0UL - (unsigned long)a);
	return a / b;
}

static long JitIRem(long a, long b) {
	if(b == -1) return 0;
	return a % b;
}

/*
 * Constant pool access for the code generator: only entries the interpreter
 * already resolved are used, so translating never loads or initializes a
 * class. A field the method has not touched yet stays with the interpreter.
 */
static int JitResolveField(void *ctx, int cpIndex, int isStatic, struct JitField *field) {
	struct MethodInfo *method = (struct MethodInfo *)ctx;
	struct ClassInfo *clInfo = (struct ClassInfo *)GetHeapAddress(NULL, method->clazz);
	struct ConstPoolRefContent *ref;
	struct FieldInfo *fi;

	if(!clInfo || cpIndex <= 0 || cpIndex >= clInfo->constPoolCount ||
	   clInfo->constPool[cpIndex].type != CONSTPOOL_TYPE_FIELDREF)
		return 0;
	ref = (struct ConstPoolRefContent *)clInfo->constPool[cpIndex].content;
	if(!ref || !ref->reference) return 0;
	fi = (struct FieldInfo *)ref->reference;
	if(!fi->type) return 0;
	field->type = fi->type[0];
	if(isStatic)
		field->addr = (unsigned long)&fi->value;
	else
		field->addr = (unsigned long)fi->position;
	return 1;
}

static int JitResolveConst(void *ctx, int cpIndex, unsigned long *value) {
	struct MethodInfo *method = (struct MethodInfo *)ctx;
	struct ClassInfo *clInfo = (struct ClassInfo *)GetHeapAddress(NULL, method->clazz);

	if(!clInfo || cpIndex <= 0 || cpIndex >= clInfo->constPoolCount) return 0;
	switch(clInfo->constPool[cpIndex].type) {
		case CONSTPOOL_TYPE_INTEGER:
		case CONSTPOOL_TYPE_FLOAT:
			if(!clInfo->constPool[cpIndex].content) return 0;
			*value = (unsigned long)((struct ConstPoolIntegerContent *)clInfo->constPool[cpIndex].content)->intValue;
			return 1;
	}
	return 0;
}

void JitInit(void) {
	char *var = getenv("JAMIGAJIT");
	int force000 = 0;
	char *p;

	// comma separated options, e.g. JAMIGAJIT=68000,64,v
	for(p = var; p && *p; ) {
		if(!strncmp(p, "off", 3) || (p[0] == '0' && (p[1] == 0 || p[1] == ','))) return;
		if(!strncmp(p, "68000", 5))
			force000 = 1;
		else if(*p == 'v')
			jitVerbose = 1;
		else if(atoi(p) > 0)
			jitCacheMax = (long)atoi(p) * 1024;
		while(*p && *p != ',') p++;
		if(*p == ',') p++;
	}

	InitSemaphore(&jitSem);
	jitTarget.cpu020 = (!force000 && (SysBase->AttnFlags & AFF_68020)) ? 1 : 0;
	jitTarget.idivHelper = (unsigned long)&JitIDiv;
	jitTarget.iremHelper = (unsigned long)&JitIRem;
	jitTarget.ivarStartOffset = offsetof(struct ObjectInfo, instanceVarStart);
	jitTarget.arrayLengthOffset = offsetof(struct ArrayObjectInfo, arrayLength);
	jitTarget.arrayStartOffset = offsetof(struct ArrayObjectInfo, arrayStartOffset);
	jitTarget.resolveField = JitResolveField;
	jitTarget.resolveConst = JitResolveConst;
	jitEnabled = 1;
}

/*
 * Translates a method. Called by the interpreter once the method reached
 * JIT_THRESHOLD; any thread may call it, the semaphore makes it happen once.
 */
void JitCompile(struct MethodInfo *method) {
	unsigned char *buf, *code;
	unsigned short *entry;
	struct JitStats stats;
	int est, scr, size, i, enter;

	ObtainSemaphore(&jitSem);
	if(method->jitState != 0) {
		ReleaseSemaphore(&jitSem);
		return;
	}
	method->jitState = -1;		// unless it works out below

	if((method->flags & METHOD_FLAG_NATIVE) || !method->code || method->codeLength <= 0 ||
	   jitCacheUsed >= jitCacheMax) {
		ReleaseSemaphore(&jitSem);
		return;
	}

	est = JitCodeEstimate(method->codeLength);
	scr = JitScratchSize(method->codeLength);
	buf = AllocVec(est + scr, MEMF_ANY);
	entry = OSAllocMemory(method->codeLength * sizeof(unsigned short));
	if(!buf || !entry) {
		if(buf) FreeVec(buf);
		if(entry) OSFreeMemory(entry);
		ReleaseSemaphore(&jitSem);
		return;
	}

	jitTarget.ctx = method;
	size = JitEmit(method->code, method->codeLength, &jitTarget, buf, est, entry, buf + est, &stats);

	// Only keep code that can be entered somewhere
	enter = 0;
	if(size > 0)
		for(i = 0; i < method->codeLength; i++)
			if(!(entry[i] & JIT_NOENTER)) enter++;

	code = NULL;
	if(size > 0 && enter > 0 && jitCacheUsed + size + method->codeLength * 2 <= jitCacheMax)
		code = OSAllocMemory(size);

	if(code) {
		CopyMem(buf, code, size);
		if(SysBase->LibNode.lib_Version >= 37) CacheClearU();
		jitCacheUsed += size + method->codeLength * 2;
		method->jitEntry = entry;
		method->jitState = 1;
		method->jitCode = code;		// last: the interpreter tests jitCode
		if(debug || jitVerbose) {
			Printf("JIT: %s%s: %ld bytes byte code -> %ld bytes, %ld native, %ld exits, cache %ld\n",
			       method->name, method->type, (long)method->codeLength, (long)size,
			       (long)stats.nativeOps, (long)stats.exitOps, (long)jitCacheUsed);
		}
	}
	else
		OSFreeMemory(entry);

	FreeVec(buf);
	ReleaseSemaphore(&jitSem);
}

/* Runs native code from frame->pc on; updates frame->pc and frame->stackPointer */
void JitRun(struct MethodInfo *method, struct MethodFrame *frame) {
	unsigned char *code = (unsigned char *)method->jitCode;

	((JitEnterFunc)code)(code + JIT_OFFSET(method->jitEntry[frame->pc]),
	                     frame->locals, frame->stack + frame->stackPointer, frame);
}

#endif
