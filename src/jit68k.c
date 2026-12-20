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
#include "jconv.h"
#include "gc.h"
#include "jnienv.h"
#include "interpreter.h"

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
                             unsigned long *stackTop, struct MethodFrame *frame,
                             void *env);

struct MethodFrame *Jop_InvokeVirtual(JNIEnv *env, struct MethodInfo *method, struct MethodFrame *frame, int index);
struct MethodFrame *Jop_InvokeSpecial(JNIEnv *env, struct MethodInfo *method, struct MethodFrame *frame, int index);
struct MethodFrame *Jop_InvokeStatic(JNIEnv *env, struct MethodInfo *method, struct MethodFrame *frame, int index);
struct MethodFrame *Jop_InvokeInterface(JNIEnv *env, struct MethodInfo *method, struct MethodFrame *frame, int index);
struct MethodFrame *RemoveAndPrev(JNIEnv *env, struct MethodFrame *frame);
void LoadDataFromConstPool(JNIEnv *env, struct MethodInfo *method, struct MethodFrame *frame, int index, int type);
float Jop_Frem(JNIEnv *env, float value1, float value2);
double Jop_Drem(JNIEnv *env, double value1, double value2);
jobject Jop_New(JNIEnv *env, struct MethodInfo *method, int index);
jobjectArray Jop_AnewArray(JNIEnv *env, struct MethodInfo *method, int index, int length);
int Jop_CheckCast(JNIEnv *env, struct MethodInfo *method, int classIndex, jobject object);

/* Nested calls from native code use the C stack (JitInvoke, InterpretMethod,
   jitEnter per level): keep this much free, and nest at most JIT_MAXDEPTH */
#define JIT_STACK_RESERVE 16384
#define JIT_MAXDEPTH      200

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
 * Method call from native code (see invokeHelper in jitemit.h). Does what
 * the interpreter does for the invoke byte code, then runs a Java callee to
 * its return in a nested interpreter (which enters the callee's native code
 * where there is some) and pushes the result. The callee frame carries
 * METHODFRAME_FLAG_RETURN, so the nested interpreter stops at its return
 * or at an exception it does not catch, and the frame chain stays intact
 * for stack walks.
 * Returns 0 when the call is done, 1 when the interpreter continues at
 * frame->pc (exception pending, or the call was left to the interpreter).
 */
static long JitInvoke(JNIEnv *env, struct MethodFrame *frame, long pc) {
	struct VMThread *thrd = (struct VMThread *)(*env)->reserved1;
	struct MethodInfo *method = frame->runningMethod;
	struct MethodFrame *newFrame;
	struct MethodInfo *newMethod;
	struct Task *task = thrd->systemTask;
	unsigned char *ip = method->code + pc;
	int index = (ip[1] << 8) | ip[2];
	unsigned long v1, v2;
	char here;

	if(thrd->jitDepth >= JIT_MAXDEPTH ||
	   (task && task->tc_SPLower && (char *)task->tc_SPLower < &here &&
	    &here - (char *)task->tc_SPLower < JIT_STACK_RESERVE)) {
		frame->pc = pc;			// let the interpreter make the call
		return 1;
	}

	switch(ip[0]) {
		case 0xB6:
			frame->pc = pc + 3;
			newFrame = Jop_InvokeVirtual(env, method, frame, index);
			break;
		case 0xB7:
			frame->pc = pc + 3;
			newFrame = Jop_InvokeSpecial(env, method, frame, index);
			break;
		case 0xB8:
			frame->pc = pc + 3;
			newFrame = Jop_InvokeStatic(env, method, frame, index);
			break;
		default:
			frame->pc = pc + 5;
			newFrame = Jop_InvokeInterface(env, method, frame, index);
			break;
	}
	if(!newFrame || newFrame == frame) return 1;

	newMethod = newFrame->runningMethod;
	if(!newMethod) {
		RemoveFrame(env, newFrame);
		thrd->currentFrame = frame;
		if(!thrd->exception) RaiseException(env, "java/lang/NoSuchMethodException", NULL);
		return 1;
	}
	if(thrd->exception) {
		RemoveAndPrev(env, newFrame);
		thrd->currentFrame = frame;
		return 1;
	}

	thrd->currentFrame = newFrame;
	if(newMethod->flags & METHOD_FLAG_NATIVE)
		RunMethod(env, newMethod, newFrame);
	else {
		newFrame->flags |= METHODFRAME_FLAG_RETURN;
		newFrame->pc = 0;
		thrd->jitDepth++;
		// a compiled callee runs its native code directly. The interpreter
		// is only needed if that stops before a return (or for a callee
		// without native code, unless it starts with a return, such as
		// the constructor of Object).
		if(newMethod->jitCode)
			JitRun(env, newMethod, newFrame);
		ip = newMethod->code + newFrame->pc;
		if(thrd->exception || *ip < 0xAC || *ip > 0xB1) {
			if(newMethod->jitCode)
				InterpretMethodAt(env, newMethod, newFrame, 1);
			else
				InterpretMethod(env, newMethod, newFrame);
		}
		thrd->jitDepth--;
	}

	if(thrd->exception)
		RemoveAndPrev(env, newFrame);
	else switch(newMethod->returnType) {
		case 1:
			v1 = newFrame->stack[newFrame->stackPointer - 1];
			RemoveAndPrev(env, newFrame);
			frame->stack[frame->stackPointer++] = v1;
			break;
		case 2:
			v1 = newFrame->stack[newFrame->stackPointer - 2];
			v2 = newFrame->stack[newFrame->stackPointer - 1];
			RemoveAndPrev(env, newFrame);
			frame->stack[frame->stackPointer++] = v1;
			frame->stack[frame->stackPointer++] = v2;
			break;
		default:
			RemoveAndPrev(env, newFrame);
			break;
	}
	thrd->currentFrame = frame;
	return thrd->exception ? 1 : 0;
}

/*
 * Byte codes the native code hands over (opHelper, see IsHelperOp in
 * jitemit.c). Does exactly what the interpreter does for them and sets
 * frame->pc behind the byte code. Returns 1 if an exception is pending.
 */
#define S(i)  (frame->stack[frame->stackPointer - (i)])
#define SF(i) (((float *)&frame->stack[frame->stackPointer - (i)])[0])
#define SD(i) (((double *)&frame->stack[frame->stackPointer - (i)])[0])
#define SL(i) (((signed long long *)&frame->stack[frame->stackPointer - (i)])[0])

static long JitSlowOp(JNIEnv *env, struct MethodFrame *frame, long pc) {
	JavaVM *vm = (JavaVM *)(*env)->reserved0;
	struct VMThread *thrd = (struct VMThread *)(*env)->reserved1;
	struct MethodInfo *method = frame->runningMethod;
	unsigned char *ip = method->code + pc;
	int index = (ip[1] << 8) | ip[2];
	unsigned long a;
	int n;

	frame->pc = pc + 1;
	switch(ip[0]) {
		case 0x12:	/* ldc */
			frame->pc = pc + 2;
			LoadDataFromConstPool(env, method, frame, ip[1], 1);
			break;
		case 0x13:	/* ldc_w */
			frame->pc = pc + 3;
			LoadDataFromConstPool(env, method, frame, index, 1);
			break;
		case 0x14:	/* ldc2_w */
			frame->pc = pc + 3;
			LoadDataFromConstPool(env, method, frame, index, 2);
			break;

		case 0x62: SF(2) += SF(1); frame->stackPointer--; break;
		case 0x63: SD(4) += SD(2); frame->stackPointer -= 2; break;
		case 0x66: SF(2) -= SF(1); frame->stackPointer--; break;
		case 0x67: SD(4) -= SD(2); frame->stackPointer -= 2; break;
		case 0x69: SL(4) *= SL(2); frame->stackPointer -= 2; break;
		case 0x6A: SF(2) = JaFMul(SF(2), SF(1)); frame->stackPointer--; break;
		case 0x6B: SD(4) = JaDMul(SD(4), SD(2)); frame->stackPointer -= 2; break;
		case 0x6D:	/* ldiv */
			if(!SL(2)) RaiseException(env, "java/lang/ArithmeticException", NULL);
			else {
				SL(4) /= SL(2);
				frame->stackPointer -= 2;
			}
			break;
		case 0x6E: SF(2) /= SF(1); frame->stackPointer--; break;
		case 0x6F: SD(4) /= SD(2); frame->stackPointer -= 2; break;
		case 0x71:	/* lrem */
			if(!SL(2)) RaiseException(env, "java/lang/ArithmeticException", NULL);
			else {
				SL(4) %= SL(2);
				frame->stackPointer -= 2;
			}
			break;
		case 0x72: SF(2) = Jop_Frem(env, SF(2), SF(1)); frame->stackPointer--; break;
		case 0x73: SD(4) = Jop_Drem(env, SD(4), SD(2)); frame->stackPointer -= 2; break;
		case 0x76: SF(1) = -SF(1); break;
		case 0x77: SD(2) = -SD(2); break;

		case 0x79:	/* lshl */
			a = frame->stack[--frame->stackPointer] & 0x3F;
			SL(2) <<= a;
			break;
		case 0x7B:	/* lshr */
			a = frame->stack[--frame->stackPointer] & 0x3F;
			SL(2) >>= a;
			break;
		case 0x7D:	/* lushr */
			a = frame->stack[--frame->stackPointer] & 0x3F;
			((unsigned long long *)&frame->stack[frame->stackPointer - 2])[0] >>= a;
			break;

		case 0x86: SF(1) = (float)((signed long)S(1)); break;
		case 0x87:	/* i2d */
			SD(1) = (double)((signed long)S(1));
			frame->stackPointer++;
			break;
		case 0x89: SF(2) = JaL2F(SL(2)); frame->stackPointer--; break;
		case 0x8A: SD(2) = JaL2D(SL(2)); break;
		case 0x8B: S(1) = (signed long)SF(1); break;
		case 0x8C:	/* f2l */
			{ float f = SF(1); SL(1) = JaF2L(f); }
			frame->stackPointer++;
			break;
		case 0x8D:	/* f2d */
			SD(1) = (double)SF(1);
			frame->stackPointer++;
			break;
		case 0x8E: S(2) = (signed long)SD(2); frame->stackPointer--; break;
		case 0x8F: SL(2) = JaD2L(SD(2)); break;
		case 0x90: SF(2) = (float)SD(2); frame->stackPointer--; break;

		case 0x95: case 0x96:	/* fcmpl, fcmpg */
			if(SF(2) > SF(1)) S(2) = 1;
			else if(SF(2) < SF(1)) S(2) = 0xFFFFFFFF;
			else if(SF(2) == SF(1)) S(2) = 0;
			else S(2) = (ip[0] == 0x95) ? 0xFFFFFFFF : 1;
			frame->stackPointer--;
			break;
		case 0x97: case 0x98:	/* dcmpl, dcmpg */
			if(SD(4) > SD(2)) S(4) = 1;
			else if(SD(4) < SD(2)) S(4) = 0xFFFFFFFF;
			else if(SD(4) == SD(2)) S(4) = 0;
			else S(4) = (ip[0] == 0x97) ? 0xFFFFFFFF : 1;
			frame->stackPointer -= 3;
			break;

		case 0xBB:	/* new */
			frame->pc = pc + 3;
			a = (unsigned long)Jop_New(env, method, index);
			frame->stack[frame->stackPointer++] = a;
			break;
		case 0xBC:	/* newarray */
			frame->pc = pc + 2;
			a = frame->stack[--frame->stackPointer];
			if((signed long)a < 0) {
				RaiseException(env, "java/lang/NegativeArraySizeException", NULL);
				break;
			}
			switch(ip[1]) {
				case 4:  a = (unsigned long)(*env)->NewBooleanArray(env, a); break;
				case 5:  a = (unsigned long)(*env)->NewCharArray(env, a); break;
				case 6:  a = (unsigned long)(*env)->NewFloatArray(env, a); break;
				case 7:  a = (unsigned long)(*env)->NewDoubleArray(env, a); break;
				case 8:  a = (unsigned long)(*env)->NewByteArray(env, a); break;
				case 9:  a = (unsigned long)(*env)->NewShortArray(env, a); break;
				case 10: a = (unsigned long)(*env)->NewIntArray(env, a); break;
				case 11: a = (unsigned long)(*env)->NewLongArray(env, a); break;
				default: a = 0; break;
			}
			frame->stack[frame->stackPointer++] = a;
			if(!a) RaiseException(env, "java/lang/OutOfMemoryError", NULL);
			break;
		case 0xBD:	/* anewarray */
			frame->pc = pc + 3;
			n = (int)frame->stack[--frame->stackPointer];
			a = (unsigned long)Jop_AnewArray(env, method, index, n);
			frame->stack[frame->stackPointer++] = a;
			break;
		case 0xBF:	/* athrow */
			thrd->exception = (HEAPHANDLE)frame->stack[--frame->stackPointer];
			break;
		case 0xC0:	/* checkcast */
			frame->pc = pc + 3;
			if(S(1) && !Jop_CheckCast(env, method, index, (jobject)S(1)))
				RaiseException(env, "java/lang/ClassCastException", NULL);
			break;
		case 0xC1:	/* instanceof */
			frame->pc = pc + 3;
			if(S(1)) S(1) = Jop_CheckCast(env, method, index, (jobject)S(1));
			break;
		case 0xC2:	/* monitorenter */
			a = frame->stack[--frame->stackPointer];
			if(!IsValidHeap(*vm, (HEAPHANDLE)a))
				RaiseException(env, "java/lang/NullPointerException", NULL);
			else
				(*env)->MonitorEnter(env, (jobject)a);
			break;
		case 0xC3:	/* monitorexit */
			a = frame->stack[--frame->stackPointer];
			if(!IsValidHeap(*vm, (HEAPHANDLE)a))
				RaiseException(env, "java/lang/NullPointerException", NULL);
			else if((*env)->MonitorExit(env, (jobject)a) != JNI_OK)
				RaiseException(env, "java/lang/IllegalMonitorStateException", NULL);
			break;
		default:
			frame->pc = pc;		// not mine: the interpreter does it
			return 1;
	}
	return thrd->exception ? 1 : 0;
}

#undef S
#undef SF
#undef SD
#undef SL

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
	int force000 = 0, noInvoke = 0, noOps = 0;
	char *p;

	// comma separated options, e.g. JAMIGAJIT=68000,64,v
	for(p = var; p && *p; ) {
		if(!strncmp(p, "off", 3) || (p[0] == '0' && (p[1] == 0 || p[1] == ','))) return;
		if(!strncmp(p, "68000", 5))
			force000 = 1;
		else if(!strncmp(p, "noinv", 5))	// no calls (and helper ops) in native code
			noInvoke = 1;
		else if(!strncmp(p, "noop", 4))		// no helper ops in native code
			noOps = 1;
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
	jitTarget.invokeHelper = noInvoke ? 0 : (unsigned long)&JitInvoke;
	jitTarget.opHelper = (noInvoke || noOps) ? 0 : (unsigned long)&JitSlowOp;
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
void JitRun(void *env, struct MethodInfo *method, struct MethodFrame *frame) {
	unsigned char *code = (unsigned char *)method->jitCode;

	((JitEnterFunc)code)(code + JIT_OFFSET(method->jitEntry[frame->pc]),
	                     frame->locals, frame->stack + frame->stackPointer, frame, env);
}

#endif
