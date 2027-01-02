/*
 * File:    ppc/jitppc.c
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
 * VM side of the PowerPC JIT compiler: code memory, translation of a method
 * and entering its native code. See src/jit.h, jitemit.h and jitstub.S.
 */

#include "jit.h"

#ifdef JAMIGA_JIT

#include <math.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "jitvm.h"
#include "jconv.h"
#include "java_lang_VMSystem.h"
#include "java_lang_VMThread.h"
#include "ctrlc.h"
#include "fastsem.h"

/* Offsets that only the PowerPC version uses, see jitvm.c for the others */
JIT_CHECK(Flags, offsetof(struct MethodFrame, flags) == JIT_FRAME_FLAGS);
JIT_CHECK(LocalSize, offsetof(struct MethodFrame, localSize) == JIT_FRAME_LOCALSIZE);
JIT_CHECK(StackSize, offsetof(struct MethodFrame, stackSize) == JIT_FRAME_STACKSIZE);
JIT_CHECK(Caller, offsetof(struct MethodFrame, caller) == JIT_FRAME_CALLER);
JIT_CHECK(End, offsetof(struct MethodFrame, end) == JIT_FRAME_END);
JIT_CHECK(ThrEnv, offsetof(struct VMThread, env) == JIT_THREAD_ENV);
JIT_CHECK(ThrStack, offsetof(struct VMThread, nativeStackLimit) == JIT_THREAD_STACK);
JIT_CHECK(ThrLock, offsetof(struct VMThread, lockWord) == JIT_THREAD_LOCK && LOCK_ONCE == 2);
JIT_CHECK(Ref, offsetof(struct ConstPoolRefContent, reference) == JIT_REF_REFERENCE);
JIT_CHECK(CacheClass, offsetof(struct ConstPoolRefContent, cacheClass) == JIT_REF_CACHECLASS);
JIT_CHECK(CacheMethod, offsetof(struct ConstPoolRefContent, cacheMethod) == JIT_REF_CACHEMETHOD);
JIT_CHECK(Special, offsetof(struct ConstPoolRefContent, specialMethod) == JIT_REF_SPECIAL);
JIT_CHECK(CastPass, offsetof(struct ConstPoolClassContent, castPass) == JIT_CLASS_PASS);
JIT_CHECK(CastFail, offsetof(struct ConstPoolClassContent, castFail) == JIT_CLASS_FAIL);
JIT_CHECK(Direct, offsetof(struct MethodInfo, jitDirect) == JIT_METHOD_DIRECT);
JIT_CHECK(Code, offsetof(struct MethodInfo, jitCode) == JIT_METHOD_CODE);
JIT_CHECK(HandleLock, offsetof(struct JavaHeapEntry, lockWord) == JIT_HANDLE_LOCK);
JIT_CHECK(More, offsetof(struct ClassInfo, storeMore) == JIT_ARRAY_MORE);

int jitEnabled = 0;
int jitThreshold = JIT_THRESHOLD;
static int jitVerbose = 0;

static struct JitTarget jitTarget;
static struct SignalSemaphore jitSem;
/* What the branches backwards look at, see JitTarget.pollFlag */
static volatile long jitPoll = 0;
long jitCacheUsed = 0;
static long jitCacheMax = 0;		// 0: depends on the free memory, see JitInit()

/* jitstub.S */
struct JitResult { unsigned long r[2]; double d; float f; };
long JitEnterStub(void *code, void *target, struct MethodFrame *frame, struct VMThread *thrd, struct JitResult *result);
extern char JitLeaveStub[], JitSlowStub[], JitCallVirtual[], JitCallSpecial[], JitCallStatic[];
extern char JitNativeStub[], JitCopyStub[], JitThreadStub[], JitHashStub[];
extern char JitOpStub[], JitCastStub[], JitInstanceStub[], JitStoreStub[];
extern char JitNewStub[], JitNewArrayStub[], JitAnewArrayStub[];
extern char JitLockStub[], JitUnlockStub[], JitEnterMonitor[], JitExitMonitor[];
void JitNewCode(void *start, unsigned long size);

/*
 * Memory for the code, in blocks: the translated methods lie close to each
 * other and to the program, so that they can call each other with one branch,
 * and memory that may run code comes in whole pages.
 */
#define JIT_BLOCK (256 * 1024)
struct JitBlock {
	struct JitBlock *next;
	long size, used;
#ifdef JAMIGA_JDK17
	unsigned char *code;
#endif
};
static struct JitBlock *jitBlocks = NULL;

#ifdef JAMIGA_JDK17
/*
 * Whole pages for the code and nothing else: emulators like QEMU throw their
 * translation of a page away when somebody writes into it, so a method was up
 * to 30 times slower when a stack or an object happened to lie beside it.
 */
#define JIT_PAGE 4096

static struct JitBlock *JitNewBlock(long size) {
	struct JitBlock *b = OSAllocMemory(sizeof(struct JitBlock));

	if(!b) return NULL;
	size = (size + JIT_PAGE - 1) & -JIT_PAGE;
#ifdef __amigaos4__
	b->code = AllocVecTags(size, AVT_Type, MEMF_EXECUTABLE, AVT_Alignment, JIT_PAGE, TAG_DONE);
#else
	b->code = AllocMemAligned(size, MEMF_ANY, JIT_PAGE, 0);
#endif
	if(!b->code) {
		OSFreeMemory(b);
		return NULL;
	}
	b->size = size;
	b->used = 0;
	return b;
}

static void JitFreeBlock(struct JitBlock *b) {
#ifdef __amigaos4__
	FreeVec(b->code);
#else
	// (else QEMU treats the memory as code for whoever gets it next)
	memset(b->code, 0, b->size);
	FreeMem(b->code, b->size);
#endif
	OSFreeMemory(b);
}
#define JIT_BLOCK_CODE(b) ((b)->code)
#else
#define JitFreeBlock(b) FreeVec(b)
#define JIT_BLOCK_CODE(b) ((unsigned char *)(b))
#endif

/* Room for size bytes. It only counts as used after JitUseCode() */
static unsigned char *JitCodeRoom(long size) {
	struct JitBlock *b = jitBlocks;
	long n;

	if(!b || b->size - b->used < size) {
		n = size + 64 > JIT_BLOCK ? size + 64 : JIT_BLOCK;
#ifdef JAMIGA_JDK17
		b = JitNewBlock(n);
		if(!b) return NULL;
#else
#ifdef __amigaos4__
		b = AllocVecTags(n, AVT_Type, MEMF_EXECUTABLE, AVT_Alignment, 32, TAG_DONE);
#else
		b = AllocVec(n, MEMF_ANY);
#endif
		if(!b) return NULL;
		b->size = n;
		b->used = (sizeof(struct JitBlock) + 31) & ~31;
#endif
		b->next = jitBlocks;
		jitBlocks = b;
	}
	return JIT_BLOCK_CODE(b) + b->used;
}

static void JitUseCode(long size) {
	jitBlocks->used += (size + 31) & ~31;
}

/* At the end of the VM */
void JitFreeCode(void) {
	struct JitBlock *b;

	JitFreeBuffer();
	while((b = jitBlocks) != NULL) {
		jitBlocks = b->next;
		JitFreeBlock(b);
	}
}

/*
 * A native method that native code calls (JitNativeStub): makes the frame
 * behind the arguments, which end at top, as RunMethod() needs it. Returns 0,
 * -1 = exception, 1 = no room, nothing done.
 */
#define NATIVE_SLOTS 10
long JitNative(JNIEnv *env, struct VMThread *thrd, struct MethodInfo *method, unsigned long *top, struct JitResult *result) {
	struct MethodFrame *caller = thrd->currentFrame, *frame = (struct MethodFrame *)top;
	unsigned long *stack = (unsigned long *)(frame + 1);
	int i;

	if((char *)(stack + NATIVE_SLOTS) > thrd->frameLimit || (char *)&i < thrd->nativeStackLimit) return 1;
	// (no loop: gcc makes a call of memset() out of it)
	stack[0] = stack[1] = stack[2] = stack[3] = stack[4] = 0;
	stack[5] = stack[6] = stack[7] = stack[8] = stack[9] = 0;
	frame->runningMethod = method;
	frame->prev = NULL;			// as in RunMethod()
	frame->ownHandle = NULL;
	frame->flags = METHODFRAME_FLAG_RETURN;
	frame->pc = 0;
	frame->localSize = method->parameterCount + ((method->flags & METHOD_FLAG_STATIC) ? 0 : 1);
	frame->locals = top - frame->localSize;
	frame->stackSize = NATIVE_SLOTS;
	frame->stackPointer = 0;
	frame->stack = stack;
	frame->caller = caller;
	frame->end = (char *)(stack + NATIVE_SLOTS);
	thrd->currentFrame = frame;
	if(method->flags & METHOD_FLAG_NATIVEJAMIGA)
		((void (*)(JNIEnv *, struct MethodFrame *))method->address)(env, frame);
	else
		CallJNIMethod(env, (method->flags & METHOD_FLAG_STATIC) ? (jclass)method->clazz : NULL, method->type,
		              frame->locals, stack, method->address, method->extraArgs, &frame->stackPointer);
	thrd->currentFrame = caller;
	if(thrd->exception) {
		caller->stackPointer = frame->locals - caller->stack;
		return -1;
	}
	result->r[0] = stack[0];
	result->r[1] = stack[1];
	if(method->returnType == 2) result->d = *(double *)stack;
	else result->d = *(float *)stack;
	return 0;
}

/*
 * A native method has got its C function: the calls from native code do
 * not need RunMethod() from now on, and a few functions not even a frame.
 * (The profiler counts in RunMethod(), and that also locks.)
 */
void JitNativeMethod(struct MethodInfo *method, void *address) {
	char *stub;

	if(!jitEnabled || vmProfMethods || vmProfNatives || (method->flags & METHOD_FLAG_SYNCHRONIZED)) return;
	if(address == (void *)JAmiga_java_lang_VMSystem_arraycopy) stub = JitCopyStub;
	else if(address == (void *)JAmiga_java_lang_VMThread_currentThread) stub = JitThreadStub;
	else if(address == (void *)JAmiga_java_lang_VMSystem_identityHashCode) stub = JitHashStub;
	else stub = JitNativeStub;
	method->address = address;		// before jitDirect: another thread may call it at once
	method->jitDirect = stub;
}

/* The descriptor of a field, also when it is not resolved */
static int JitFieldType(void *ctx, int cpIndex) {
	struct ConstPoolRefContent *ref = JitConstPool(ctx, cpIndex, CONSTPOOL_TYPE_FIELDREF);
	struct ConstPoolNameAndTypeContent *nt;
	char *type;

	if(!ref) return 0;
	nt = JitConstPool(ctx, ref->nameAndTypeIndex, CONSTPOOL_TYPE_NAMEANDTYPE);
	type = nt ? JitConstPool(ctx, nt->descriptorIndex, CONSTPOOL_TYPE_UTF8) : NULL;
	return type ? type[0] : 0;
}

static int JitHandler(void *ctx, int n) {
	struct MethodInfo *method = (struct MethodInfo *)ctx;

	return n < method->exceptionTableLength ? method->exceptionTable[n].handlerPC : -1;
}

/*
 * The method a call runs. Like the call stubs this relies on what the VM
 * remembered in the constant pool when it made the call.
 */
static int JitResolveDirect(void *ctx, int op, int cpIndex, struct JitDirect *d) {
	struct ConstPoolRefContent *ref = JitConstPool(ctx, cpIndex, CONSTPOOL_TYPE_METHODREF);
	struct MethodInfo *m;

	if(!ref) ref = JitConstPool(ctx, cpIndex, CONSTPOOL_TYPE_INTERFACEMETHODREF);
	if(!ref) return 0;
	d->guard = 0;
	if(op == 0xB8) m = (struct MethodInfo *)ref->reference;
	else if(op == 0xB7) m = (struct MethodInfo *)ref->specialMethod;
	else {
		d->guard = (unsigned long)ref->cacheClass;
		m = d->guard ? (struct MethodInfo *)ref->cacheMethod : NULL;
	}
	if(!m || (m->flags & METHOD_FLAG_ABSTRACT)) return 0;
	if(op == 0xB6 && JitOnlyMethod(ctx, ref, m)) d->guard = 0;
	d->method = (unsigned long)m;
	d->synchronized = m->flags & METHOD_FLAG_SYNCHRONIZED;
	d->byteCode = (m->flags & METHOD_FLAG_NATIVE) ? NULL : m->code;
	d->codeLength = m->codeLength;
	d->ctx = m;
	// The entry of a translated method stays, that of a native one may not
	d->code = (d->byteCode && m->jitState > 0 && m->jitDirect && m->jitDirect != (void *)JitSlowStub) ? (unsigned long)m->jitDirect : 0;
	// Native code calls through jitDirect without looking at it
	if(!d->code) {
		Forbid();
		if(!m->jitDirect) m->jitDirect = JitSlowStub;
		Permit();
	}
	return 1;
}

void JitInit(void) {
	char *var = getenv("JAMIGAJIT");
	int noInvoke = 0, noOps = 0, noInline = 0;
	char *p;

	for(p = var; p && *p; ) {
		if(!strncmp(p, "off", 3) || (p[0] == '0' && (p[1] == 0 || p[1] == ','))) return;
		if(!strncmp(p, "noinv", 5)) noInvoke = 1;
		else if(!strncmp(p, "noinl", 5)) noInline = 1;
		else if(!strncmp(p, "noop", 4)) noOps = 1;
		else if(*p == 'v') jitVerbose = 1;
		else if(*p == 't' && atoi(p + 1) > 0) jitThreshold = atoi(p + 1);
		else if(atoi(p) > 0) jitCacheMax = (long)atoi(p) * 1024;
		while(*p && *p != ',') p++;
		if(*p == ',') p++;
	}

#ifdef JAMIGA_JDK17
	if(jitVerbose) printf("JIT: program at %lx, stubs at %lx, data at %lx, %lx, %lx\n", (unsigned long)JitInit,
	                      (unsigned long)JitLeaveStub, (unsigned long)&jitThreshold, (unsigned long)&jitPoll, (unsigned long)&jitSem);
#endif
	InitSemaphore(&jitSem);
	jitTarget.arrayLengthOffset = offsetof(struct ArrayObjectInfo, arrayLength);
	jitTarget.arrayDataOffset = sizeof(struct ArrayObjectInfo);
	jitTarget.storeAnyOffset = offsetof(struct ClassInfo, storeAny);
	jitTarget.storePassOffset = offsetof(struct ClassInfo, storePass);
	jitTarget.pollFlag = (unsigned long)&jitPoll;
	jitTarget.resolveField = JitResolveField;
	jitTarget.fieldType = JitFieldType;
	jitTarget.resolveConst = JitResolveConst;
	jitTarget.resolveCall = JitResolveCall;
	jitTarget.resolveClass = JitResolveClass;
	jitTarget.handler = JitHandler;
	jitTarget.leaveStub = (unsigned long)JitLeaveStub;
	jitTarget.slowStub = (unsigned long)JitSlowStub;
	jitTarget.lockStub = (unsigned long)JitLockStub;
	jitTarget.unlockStub = (unsigned long)JitUnlockStub;
	jitTarget.storeStub = (unsigned long)JitStoreStub;
	if(!noInvoke) {
		jitTarget.callStub[0] = jitTarget.callStub[3] = (unsigned long)JitCallVirtual;
		jitTarget.callStub[1] = (unsigned long)JitCallSpecial;
		jitTarget.callStub[2] = (unsigned long)JitCallStatic;
		if(!noInline) jitTarget.resolveDirect = JitResolveDirect;
		if(!noOps) {
			jitTarget.opStub = (unsigned long)JitOpStub;
			jitTarget.castStub = (unsigned long)JitCastStub;
			jitTarget.instanceStub = (unsigned long)JitInstanceStub;
			jitTarget.newStub[0] = (unsigned long)JitNewStub;
			jitTarget.newStub[1] = (unsigned long)JitNewArrayStub;
			jitTarget.newStub[2] = (unsigned long)JitAnewArrayStub;
			jitTarget.monitorStub[0] = (unsigned long)JitEnterMonitor;
			jitTarget.monitorStub[1] = (unsigned long)JitExitMonitor;
			jitTarget.sqrt = (unsigned long)sqrt;
		}
	}
	if(jitCacheMax <= 0) {
		// 1/16 of the free memory, 1 MB to 32 MB. Only used as needed
		// (NetBeans 29 takes 13 MB after a few minutes)
		jitCacheMax = AvailMem(MEMF_ANY) / 16;
		if(jitCacheMax < 1024 * 1024) jitCacheMax = 1024 * 1024;
		if(jitCacheMax > 32 * 1024 * 1024) jitCacheMax = 32 * 1024 * 1024;
	}
	jitEnabled = 1;
}

/*
 * Translates a method. Called by the interpreter once the method reached
 * jitThreshold; any thread may call it, the semaphore makes it happen once.
 */
void JitCompile(void *env, struct MethodInfo *method) {
	unsigned char *buf, *code = NULL;
	unsigned short *entry;
	struct JitStats stats;
	int est, scr, size, i, enter, isStatic = method->flags & METHOD_FLAG_STATIC;

	SemObtain(&jitSem);
	if(method->jitState != 0 || jitPoll) {
		SemRelease(&jitSem);
		return;
	}
	method->jitState = -1;		// unless it works out below
	if((method->flags & METHOD_FLAG_NATIVE) || !method->code || method->codeLength <= 0 || jitCacheUsed >= jitCacheMax) {
		SemRelease(&jitSem);
		return;
	}

	est = JitCodeEstimate(method->codeLength);
	scr = JitScratchSize(method->codeLength, method->maxLocals, method->maxStack);
	buf = JitGetBuffer(est + scr);
	entry = OSAllocMemory(method->codeLength * sizeof(unsigned short));
	if(!buf || !entry) {
		if(entry) OSFreeMemory(entry);
		SemRelease(&jitSem);
		return;
	}

	jitEnv = (JNIEnv *)env;
	jitTarget.ctx = method;
	jitTarget.method = (unsigned long)method;
	// No direct entry and no direct calls when the profiler counts the calls
	jitTarget.direct = !vmProfMethods && jitTarget.callStub[0];
	if(vmProfMethods) jitTarget.resolveDirect = NULL;
	jitTarget.isSync = (method->flags & METHOD_FLAG_SYNCHRONIZED) != 0;
	jitTarget.syncClass = isStatic ? (unsigned long)method->clazz : 0;
	jitTarget.argSlots = method->parameterCount + (isStatic ? 0 : 1);
	jitTarget.maxLocals = method->maxLocals;
	jitTarget.maxStack = method->maxStack;
	jitTarget.isInstance = !isStatic;

	// The code depends on its address. How long it gets is only known then
	for(size = 4096; ; ) {
		code = JitCodeRoom(size);
		if(!code) break;
		jitTarget.base = (unsigned long)code;
		size = JitEmit(method->code, method->codeLength, &jitTarget, (unsigned long *)buf, est, entry, buf + est, &stats);
		if(size < 0 || code + size <= JIT_BLOCK_CODE(jitBlocks) + jitBlocks->size) break;
	}

	// Only keep code that can be entered somewhere
	enter = 0;
	if(code && size > 0)
		for(i = 0; i < method->codeLength && !enter; i++)
			if(!(entry[i] & JIT_NOENTER)) enter++;
	if(enter) {
		memcpy(code, buf, size);
		JitNewCode(code, size);
		JitUseCode(size);
		jitCacheUsed += size + method->codeLength * 2;
		if(jitCacheUsed > jitCacheMax / 4 * 3) jitThreshold = JIT_THRESHOLD_LATE;
		method->jitEntry = entry;
		method->jitState = 1;
		method->jitReturnPc = stats.returnPc < 0 ? 0 : stats.returnPc;
		__asm__ __volatile__("sync" : : : "memory");
		method->jitCode = code;		// last: the interpreter tests jitCode
		if(stats.directEntry >= 0) method->jitDirect = code + stats.directEntry;
	}
	else OSFreeMemory(entry);
	if((debug & DEBUG_TRACE) || jitVerbose) {
		struct ClassInfo *clInfo = (struct ClassInfo *)GetHeapAddress(NULL, method->clazz);
		printf("JIT: %s.%s%s: %ld bytes byte code -> %ld bytes at %lx, %ld native, %ld exits%s, cache %ld\n",
		       (char *)clInfo->className, method->name, method->type, (long)method->codeLength, (long)size, (unsigned long)code,
		       (long)stats.nativeOps, (long)stats.exitOps, stats.leaf ? ", no frame" : "", (long)jitCacheUsed);
	}

	if(jitBufferSize > JIT_BUFFER_KEEP) JitFreeBuffer();
	SemRelease(&jitSem);
}

/* All loops of native code go on in the interpreter (JitTarget.pollFlag) */
void JitOpenLoops(int open) {
	if(!jitEnabled) return;
	SemObtain(&jitSem);
	jitPoll = open;
	SemRelease(&jitSem);
}

/*
 * Runs native code from frame->pc on; updates frame->pc and
 * frame->stackPointer. When the method returned, frame->pc is at a return
 * byte code with the result on the operand stack.
 */
void JitRun(void *env, struct MethodInfo *method, struct MethodFrame *frame) {
	char *code = (char *)method->jitCode;
	struct VMThread *thrd = (struct VMThread *)(*(JNIEnv *)env)->reserved1;
	struct JitResult result;

	if(JitEnterStub(code, code + JIT_OFFSET(method->jitEntry[frame->pc]), frame, thrd, &result) < 0) return;
	frame->pc = method->jitReturnPc;
	frame->stackPointer = method->returnType;
	switch(method->code[frame->pc]) {
		case 0xAE: *(float *)frame->stack = result.f; break;
		case 0xAF: *(double *)frame->stack = result.d; break;
		case 0xB1: break;
		case 0xAD: frame->stack[1] = result.r[1];	// fall through
		default: frame->stack[0] = result.r[0];
	}
}

#endif
