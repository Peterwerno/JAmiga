/*
 * File:    m68k/jit68k.c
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
#include "monitor.h"
#include "jnienv.h"
#include "interpreter.h"
#include "vmprof.h"
#include "java_lang_VMSystem.h"
#include "java_lang_VMThread.h"
#include "ctrlc.h"
#include "fastsem.h"

/* Offsets in the generated code and the stubs below (JIT_... in jitemit.h).
   A wrong one stops the compiler here. */
#define JIT_CHECK(name, cond) typedef char jitCheck##name[(cond) ? 1 : -1]
JIT_CHECK(Prev, offsetof(struct MethodFrame, prev) == JIT_FRAME_PREV);
JIT_CHECK(Own, offsetof(struct MethodFrame, ownHandle) == JIT_FRAME_HANDLE);
JIT_CHECK(Pc, offsetof(struct MethodFrame, pc) == JIT_FRAME_PC);
JIT_CHECK(Sp, offsetof(struct MethodFrame, stackPointer) == JIT_FRAME_STACKPTR);
JIT_CHECK(Locals, offsetof(struct MethodFrame, locals) == JIT_FRAME_LOCALS);
JIT_CHECK(Stack, offsetof(struct MethodFrame, stack) == JIT_FRAME_STACK);
/* the direct entry (EmitDirectEntry) writes the whole frame in order */
JIT_CHECK(Order, offsetof(struct MethodFrame, runningMethod) == 0 && offsetof(struct MethodFrame, flags) == 12 &&
          offsetof(struct MethodFrame, localSize) == 20 && offsetof(struct MethodFrame, stackSize) == 24 &&
          offsetof(struct MethodFrame, caller) == 40 && offsetof(struct MethodFrame, end) == 44);
JIT_CHECK(Size, sizeof(struct MethodFrame) == JIT_FRAME_SIZE);
JIT_CHECK(Flag, METHODFRAME_FLAG_RETURN == 1);
JIT_CHECK(ThrFrame, offsetof(struct VMThread, currentFrame) == JIT_THREAD_FRAME);
JIT_CHECK(ThrJava, offsetof(struct VMThread, javaThread) == JIT_THREAD_JAVA);
JIT_CHECK(ThrLimit, offsetof(struct VMThread, frameLimit) == JIT_THREAD_LIMIT);
JIT_CHECK(Handle, offsetof(struct JavaHeapEntry, address) == 0);
JIT_CHECK(Class, offsetof(struct ObjectInfo, clazz) == 0);
/* only used by the stubs */
#define JIT_ENV_THREAD       4   /* struct JNINativeInterface: reserved1 */
#define JIT_REF_REFERENCE    4   /* struct ConstPoolRefContent */
#define JIT_REF_CACHECLASS   8
#define JIT_REF_CACHEMETHOD 12
#define JIT_REF_SPECIAL     16
#define JIT_CLASS_PASS      10   /* struct ConstPoolClassContent */
#define JIT_CLASS_FAIL      14
#define JIT_METHOD_DIRECT   44   /* struct MethodInfo: jitDirect */
JIT_CHECK(EnvThread, offsetof(struct JNINativeInterface, reserved1) == JIT_ENV_THREAD);
JIT_CHECK(Ref, offsetof(struct ConstPoolRefContent, reference) == JIT_REF_REFERENCE);
JIT_CHECK(CacheClass, offsetof(struct ConstPoolRefContent, cacheClass) == JIT_REF_CACHECLASS);
JIT_CHECK(CacheMethod, offsetof(struct ConstPoolRefContent, cacheMethod) == JIT_REF_CACHEMETHOD);
JIT_CHECK(Special, offsetof(struct ConstPoolRefContent, specialMethod) == JIT_REF_SPECIAL);
JIT_CHECK(CastPass, offsetof(struct ConstPoolClassContent, castPass) == JIT_CLASS_PASS);
JIT_CHECK(CastFail, offsetof(struct ConstPoolClassContent, castFail) == JIT_CLASS_FAIL);
#define JIT_ARRAY_MORE     120   /* struct ClassInfo: storeMore */
JIT_CHECK(More, offsetof(struct ClassInfo, storeMore) == JIT_ARRAY_MORE);
JIT_CHECK(Direct, offsetof(struct MethodInfo, jitDirect) == JIT_METHOD_DIRECT);
/* native methods */
#define JIT_METHOD_CLASS    12
#define JIT_METHOD_FLAGS    18
#define JIT_METHOD_ADDRESS  40
#define JIT_METHOD_ARGS     58
#define JIT_METHOD_RESULT   60
#define JIT_THREAD_EXC      12   /* struct VMThread */
#define JIT_THREAD_STACK    40
JIT_CHECK(MethodClass, offsetof(struct MethodInfo, clazz) == JIT_METHOD_CLASS);
JIT_CHECK(MethodFlags, offsetof(struct MethodInfo, flags) == JIT_METHOD_FLAGS && METHOD_FLAG_STATIC == 8);
JIT_CHECK(MethodAddress, offsetof(struct MethodInfo, address) == JIT_METHOD_ADDRESS);
JIT_CHECK(MethodArgs, offsetof(struct MethodInfo, nativeArgs) == JIT_METHOD_ARGS);
JIT_CHECK(MethodResult, offsetof(struct MethodInfo, nativeResult) == JIT_METHOD_RESULT);
JIT_CHECK(ThrException, offsetof(struct VMThread, exception) == JIT_THREAD_EXC);
JIT_CHECK(ThrStack, offsetof(struct VMThread, nativeStackLimit) == JIT_THREAD_STACK);
/* the lock of an object, see monitor.h */
#define JIT_HANDLE_LOCK     12   /* struct JavaHeapEntry */
#define JIT_THREAD_LOCK     44   /* struct VMThread */
JIT_CHECK(HandleLock, offsetof(struct JavaHeapEntry, lockWord) == JIT_HANDLE_LOCK);
JIT_CHECK(ThrLock, offsetof(struct VMThread, lockWord) == JIT_THREAD_LOCK && LOCK_ONCE == 2);
#define JIT_EXEC_FORBID    295   /* struct ExecBase */
#define JIT_EXEC_RESCHED   298
JIT_CHECK(ExecForbid, offsetof(struct ExecBase, TDNestCnt) == JIT_EXEC_FORBID);
JIT_CHECK(ExecResched, offsetof(struct ExecBase, AttnResched) == JIT_EXEC_RESCHED);

extern struct ExecBase *SysBase;

int jitEnabled = 0;
int jitThreshold = JIT_THRESHOLD;
static int jitVerbose = 0;
long jitFpu = 0;			// native code may use the FPU

static struct JitTarget jitTarget;
static struct SignalSemaphore jitSem;
/* The branches backwards of a translated method, for JitOpenLoops() */
struct JitLoops {
	struct JitLoops *next;
	unsigned char *code;
	long count;
	struct JitLoop loops[1];
};
static struct JitLoops *jitLoops = NULL;
static int jitLoopsOpen = 0;
/* What the branches backwards look at if they must not be changed, see
   JitTarget.pollFlag */
static volatile long jitPoll = 0;
static JNIEnv *jitEnv;			// of the thread that translates a method
long jitCacheUsed = 0;
static long jitCacheMax = 0;		// 0: depends on the free memory, see JitInit()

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
void Jop_GetField(JNIEnv *env, struct MethodInfo *method, struct MethodFrame *frame, int fieldDesc);
void Jop_PutField(JNIEnv *env, struct MethodInfo *method, struct MethodFrame *frame, int fieldDesc);
void Jop_GetStatic(JNIEnv *env, struct MethodInfo *method, struct MethodFrame *frame, int fieldDesc);
void Jop_PutStatic(JNIEnv *env, struct MethodInfo *method, struct MethodFrame *frame, int fieldDesc);
void Jop_MultiANewArray(JNIEnv *env, struct MethodInfo *method, struct MethodFrame *frame, int index, int dimensions);

/* Nested calls from native code use the C stack (JitInvoke, InterpretMethod,
   jitEnter per level): VMTHREAD_STACK_RESERVE bytes stay free, and they nest
   at most JIT_MAXDEPTH deep */
#define JIT_MAXDEPTH      200

/*
 * Stubs: the fixed code between the VM and the generated code. Registers as
 * described in jitemit.h: A2 locals, A3 operand stack, A4 frame, A5 env,
 * A6 thread. 68000 instructions only.
 *
 * Calls. A call in native code jumps to JitCallVirtual/Special/Static with
 * A1 = constant pool entry, D0.W = pc, D1 = object. The entry knows the
 * method once the VM made the call for the first time (inline cache for
 * virtual calls, then the table jitMethodCache). If the method has native
 * code, the stub calls its direct entry, which creates the frame. All the
 * rest goes through JitInvoke() below: first calls and methods that are not
 * translated. The direct entry of a native method is a stub, too: see
 * JitNativeMethod().
 *
 * Locks. JitSyncStub locks for the direct entry of a synchronized method,
 * JitEnterMonitor and JitExitMonitor are monitorenter and monitorexit. They
 * do what ObjectLock() and ObjectUnlock() do (monitor.c) while no other
 * task wants the lock, and call them for the rest.
 */
struct JitCacheEntry {
	void *clazz;
	void *ref;
	struct MethodInfo *method;
	struct JitCacheEntry *next;
};

/* Methods of virtual and interface calls by class and constant pool entry,
   for calls that see more than one class: a hash table, new entries come
   first in their slot. The entries never change once they are in the table
   (another thread may be reading them). A Swing program needs a few
   thousand of them. */
#define JIT_CACHE_SLOTS   1024
#define JIT_CACHE_ENTRIES 8192
struct JitCacheEntry *jitMethodCache[JIT_CACHE_SLOTS];
static int jitCacheEntries = 0;

static void *JitConstPool(void *ctx, int cpIndex, int type);
long JitInvoke(JNIEnv *env, struct MethodFrame *frame, long pc);
long JitFinish(JNIEnv *env, struct MethodFrame *frame);
long JitSlowOp(JNIEnv *env, struct MethodFrame *frame, long pc);
long JitEnterStub(void *code, unsigned long *locals, unsigned long *stackTop,
                  struct MethodFrame *frame, JNIEnv *env);
extern char JitExitStub[], JitOpStub[], JitNoRoomStub[], JitCastStub[], JitInstanceStub[], JitStoreStub[];
extern char JitCallVirtual[], JitCallSpecial[], JitCallStatic[];
extern char JitNewStub[], JitNewArrayStub[], JitAnewArrayStub[], JitEmptyStub[];
extern char JitSyncStub[], JitEnterMonitor[], JitExitMonitor[], JitCopyStub[], JitThreadStub[], JitHashStub[];
extern char JitNativeStub[], JitJniStub[];
extern char JitFpCompare[];
/* jitmath.S */
void JitFAdd(void), JitDAdd(void), JitFSub(void), JitDSub(void), JitFMul(void), JitDMul(void), JitFDiv(void), JitDDiv(void);
void JitI2F(void), JitI2D(void), JitF2I(void), JitF2D(void), JitD2I(void), JitD2F(void);
void JitFCmpL(void), JitFCmpG(void), JitDCmpL(void), JitDCmpG(void), JitSqrt(void);
long JitFpuEqual(void);			/* does the FPU find Infinity equal to Infinity? FS-UAE's does not */

/* System.arraycopy() for native code, which has the five arguments on the
   operand stack. Only the plain cases (no exception, no check of every
   element); returns 0 when the VM has to do it. */
long JitArrayCopy(unsigned long *args) {
	struct JavaHeapEntry *hs = (struct JavaHeapEntry *)args[0], *hd = (struct JavaHeapEntry *)args[2];
	struct ArrayObjectInfo *s, *d;
	struct ClassInfo *sc, *dc;
	long from = args[1], to = args[3], len = args[4];
	char *f, *t;

	if(!hs || !hd || !(hs->status & MEM_STATUS_ARRAY) || !(hd->status & MEM_STATUS_ARRAY)) return 0;
	s = (struct ArrayObjectInfo *)hs->address;
	d = (struct ArrayObjectInfo *)hd->address;
	sc = *(struct ClassInfo **)s->object.clazz;
	dc = *(struct ClassInfo **)d->object.clazz;
	if(sc != dc) {
		if(sc->arrayFlags != dc->arrayFlags) return 0;
		// String[] to String[] or to Object[] (the only class without a superclass)
		if(sc->elementClass != dc->elementClass &&
		   (!sc->elementClass || !dc->elementClass || (*(struct ClassInfo **)dc->elementClass)->superClass)) return 0;
	}
	if(len < 0 || from < 0 || to < 0 || from > s->arrayLength - len || to > d->arrayLength - len) return 0;
	switch(sc->arrayFlags) {
		case ARRAY_TYPE_BOOLEAN: case ARRAY_TYPE_BYTE: break;
		case ARRAY_TYPE_CHAR: case ARRAY_TYPE_SHORT: from <<= 1; to <<= 1; len <<= 1; break;
		case ARRAY_TYPE_LONG: case ARRAY_TYPE_DOUBLE: from <<= 3; to <<= 3; len <<= 3; break;
		default: from <<= 2; to <<= 2; len <<= 2; break;
	}
	f = (char *)s + sizeof(struct ArrayObjectInfo) + from;
	t = (char *)d + sizeof(struct ArrayObjectInfo) + to;
	if(len <= 32 && !(len & 1) && !(((unsigned long)f | (unsigned long)t) & 1) && (t <= f || t >= f + len)) {
		// a few characters, the usual case: faster than calling memmove
		unsigned short *a = (unsigned short *)f, *b = (unsigned short *)t;
		for(len >>= 1; len > 0; len--) *b++ = *a++;
	}
	else memmove(t, f, len);
	return 1;
}

/* new, newarray, anewarray for native code. Only what needs neither the GC
   nor an exception nor a class to be loaded; NULL when JitSlowOp() has to do
   it. what: the class entry in the constant pool, or the type code */
HEAPHANDLE JitNew(JNIEnv *env, struct ConstPoolClassContent *what) {
	HEAPHANDLE clazz = (HEAPHANDLE)what->classHandle;
	struct ClassInfo *clInfo;

	if(!clazz) return NULL;
	clInfo = *(struct ClassInfo **)clazz;
	if(!(clInfo->status & CLASS_STATUS_INITIALIZED)) return NULL;
	return FastHeapObject(*(JavaVM *)(*env)->reserved0, clazz, clInfo->instanceVarEnd, MEM_STATUS_OBJECT);
}

HEAPHANDLE JitNewArray(JNIEnv *env, long what, long length) {
	struct PrimitiveArray *a = &primitiveArrays[what];

	if(!a->clazz) return NULL;
	return NewArrayObject((JavaVM *)(*env)->reserved0, a->clazz, length, a->shift, 1);
}

HEAPHANDLE JitAnewArray(JNIEnv *env, struct ConstPoolClassContent *what, long length) {
	HEAPHANDLE clazz = (HEAPHANDLE)what->classHandle;
	struct ClassInfo *clInfo;

	if(!clazz) return NULL;
	clInfo = *(struct ClassInfo **)clazz;
	if(!clInfo->arrayClass) return NULL;
	return NewArrayObject((JavaVM *)(*env)->reserved0, clInfo->arrayClass, length, 2, 1);
}

/* A task switch became due while it was forbidden: exec does it */
void JitReschedule(void) {
	Forbid();
	Permit();
}

#define JSTR2(x) #x
#define JSTR(x) JSTR2(x)
#define F_PREV    JSTR(JIT_FRAME_PREV) "(a4)"
#define F_PC      JSTR(JIT_FRAME_PC) "(a4)"
#define F_SP      JSTR(JIT_FRAME_STACKPTR) "(a4)"
#define F_LOCALS  JSTR(JIT_FRAME_LOCALS) "(a4)"
#define F_STACK   JSTR(JIT_FRAME_STACK) "(a4)"
#define T_FRAME   JSTR(JIT_THREAD_FRAME) "(a6)"
#define H_LOCK    JSTR(JIT_HANDLE_LOCK) "(a0)"
#define T_LOCK    JSTR(JIT_THREAD_LOCK) "(a6)"
#define X_FORBID  JSTR(JIT_EXEC_FORBID) "(a1)"
#define X_RESCHED JSTR(JIT_EXEC_RESCHED) "(a1)"

/* frame->stackPointer = A3 (changes D1) */
#define SAVE_SP \
	"	move.l	a3,d1\n" \
	"	sub.l	" F_STACK ",d1\n" \
	"	asr.l	#2,d1\n" \
	"	move.l	d1," F_SP "\n"

__asm__(
	"	.text\n"
	"	.even\n"
	"	.globl	_JitEnterStub, _JitExitStub, _JitOpStub, _JitNoRoomStub\n"
	"	.globl	_JitCallVirtual, _JitCallSpecial, _JitCallStatic\n"
	"	.globl	_JitCastStub, _JitInstanceStub, _JitStoreStub\n"
	"	.globl	_JitNewStub, _JitNewArrayStub, _JitAnewArrayStub, _JitEmptyStub\n"
	"	.globl	_JitSyncStub, _JitEnterMonitor, _JitExitMonitor, _JitCopyStub, _JitThreadStub, _JitHashStub\n"
	"	.globl	_JitNativeStub, _JitJniStub\n"

/* C calls native code: 11 registers saved (44 bytes) + return address */
	"_JitEnterStub:\n"
	"	movem.l	d2-d7/a2-a6,-(sp)\n"
	"	move.l	48(sp),a0\n"
	"	move.l	52(sp),a2\n"
	"	move.l	56(sp),a3\n"
	"	move.l	60(sp),a4\n"
	"	move.l	64(sp),a5\n"
	"	move.l	(a5),a6\n"
	"	move.l	" JSTR(JIT_ENV_THREAD) "(a6),a6\n"
	"	tst.l	_jitFpu\n"
	"	beq	.Lje3\n"
/* fmove.l #$80,fpcr: results rounded to double, to nearest, no traps. Each
   task has its own FPCR */
	"	.short	0xF23C,0x9000,0x0000,0x0080\n"
	".Lje3:\n"
	"	jsr	(a0)\n"
	"	tst.l	d0\n"
	"	bmi	.Lje2\n"		/* frame is up to date */
	"	beq	.Lje1\n"
	"	move.l	d1,(a3)+\n"		/* the result, as the interpreter's return expects it */
	"	subq.l	#1,d0\n"
	"	beq	.Lje0\n"
	"	move.l	d2,(a3)+\n"
	".Lje0:	moveq	#0,d0\n"
	".Lje1:\n"
	SAVE_SP
	".Lje2:	movem.l	(sp)+,d2-d7/a2-a6\n"
	"	rts\n"

/* D0.W = pc: to the interpreter */
	"_JitExitStub:\n"
	"	ext.l	d0\n"
	"	move.l	d0," F_PC "\n"
	SAVE_SP
	"	moveq	#-1,d0\n"
	"	rts\n"

	"	.globl	_JitFpuEqual, _JitFpCompare\n"
	"_JitFpuEqual:\n"
	"	.short	0xF23C,0x4400,0x7F80,0x0000\n"	/* fmove.s #Infinity,fp0 */
	"	.short	0xF23C,0x4438,0x7F80,0x0000\n"	/* fcmp.s #Infinity,fp0 */
	"	moveq	#1,d0\n"
	"	.short	0xF281,0x0004\n"		/* fbeq.w */
	"	moveq	#0,d0\n"
	"	rts\n"
/* See JitFpuTest(). A0 = two doubles, A1 = struct FpuResult */
	"	.globl	_JitFpuCalc\n"
	"_JitFpuCalc:\n"
	"	move.l	4(sp),a0\n"
	"	move.l	8(sp),a1\n"
	"	.short	0xF201,0xB000\n"		/* fmove.l fpcr,d1 */
	"	.short	0xF23C,0x9000,0x0000,0x0080\n"
	"	.short	0xF210,0x5400,0xF228,0x5422,0x0008,0xF219,0x7400\n"	/* a + b */
	"	.short	0xF210,0x5400,0xF228,0x5428,0x0008,0xF219,0x7400\n"	/* a - b */
	"	.short	0xF210,0x5400,0xF228,0x5423,0x0008,0xF219,0x7400\n"	/* a * b */
	"	.short	0xF210,0x5400,0xF228,0x5420,0x0008,0xF219,0x7400\n"	/* a / b */
	"	.short	0xF200,0x6400\n"		/* fmove.s fp0,d0 */
	"	.short	0xF210,0x5404,0xF219,0x7400\n"	/* fsqrt */
	"	move.l	d0,(a1)+\n"
	"	.short	0xF210,0x5400,0xF228,0x5438,0x0008\n"	/* fcmp.d b,a */
	"	moveq	#1,d0\n"
	"	.short	0xF282,18\n"			/* fbogt.w */
	"	moveq	#0,d0\n"
	"	.short	0xF281,12\n"			/* fbeq.w */
	"	moveq	#-1,d0\n"
	"	.short	0xF284,6\n"			/* fbolt.w */
	"	moveq	#2,d0\n"
	"	nop\n"
	"	move.l	d0,(a1)+\n"
	"	.short	0xF201,0x9000\n"		/* fmove.l d1,fpcr */
	"	rts\n"
/* See fpCompareStub in jitemit.h. Changes no data register */
	"_JitFpCompare:\n"
	"	move.l	d0,-(sp)\n"
	"	move.l	8(sp),d0\n"
	"	cmp.l	16(sp),d0\n"
	"	bne	.Ljfcmp\n"
	"	add.l	d0,d0\n"
	"	cmp.l	#0xFFE00000,d0\n"
	"	bne	.Ljfcmp\n"
	"	move.l	12(sp),d0\n"
	"	or.l	20(sp),d0\n"
	"	bne	.Ljfcmp\n"
	"	.short	0xF23C,0x443A,0x0000,0x0000\n"	/* ftst.s #0: equal */
	".Ljfcmp:\n"
	"	move.l	(sp)+,d0\n"
	"	move.l	(sp),16(sp)\n"		/* the return address */
	"	lea	16(sp),sp\n"
	"	rts\n"

/* checkcast, instanceof: A1 = the class entry. Null or the same class as
   last time needs no work */
	"_JitCastStub:\n"
	"	move.l	-4(a3),d1\n"
	"	beq	.Ljcast\n"
	"	move.l	d1,a0\n"
	"	move.l	(a0),a0\n"
	"	move.l	(a0),d1\n"			/* its class */
	"	cmp.l	" JSTR(JIT_CLASS_PASS) "(a1),d1\n"
	"	bne	_JitOpStub\n"
	".Ljcast:	rts\n"
	"_JitInstanceStub:\n"
	"	move.l	-4(a3),d1\n"
	"	beq	.Ljcast\n"
	"	move.l	d1,a0\n"
	"	move.l	(a0),a0\n"
	"	move.l	(a0),d1\n"
	"	cmp.l	" JSTR(JIT_CLASS_PASS) "(a1),d1\n"
	"	bne	.Ljinst\n"
	"	moveq	#1,d1\n"
	"	move.l	d1,-4(a3)\n"
	"	rts\n"
	".Ljinst:\n"
	"	cmp.l	" JSTR(JIT_CLASS_FAIL) "(a1),d1\n"
	"	bne	_JitOpStub\n"
	"	clr.l	-4(a3)\n"
	"	rts\n"

/* aastore of an object whose class is not storePass. On the stack: the
   class of the array (struct ClassInfo), the handle of the object's class.
   Changes no register; Z is set if the interpreter has to do it */
	"_JitStoreStub:\n"
	"	movem.l	d0-d1/a0-a1,-(sp)\n"
	"	move.l	20(sp),a0\n"
	"	move.l	24(sp),d1\n"
	"	moveq	#1,d0\n"
	"	lea	" JSTR(JIT_ARRAY_MORE) "(a0),a1\n"
	"	cmp.l	(a1)+,d1\n"
	"	beq	.Ljstore\n"
	"	cmp.l	(a1)+,d1\n"
	"	beq	.Ljstore\n"
	"	cmp.l	(a1),d1\n"
	"	beq	.Ljstore\n"
	"	move.l	d1,-(sp)\n"
	"	move.l	a0,-(sp)\n"
	"	move.l	a5,-(sp)\n"
	"	jsr	_JitStoreCheck\n"
	"	lea	12(sp),sp\n"
	".Ljstore:\n"
	"	tst.l	d0\n"
	"	movem.l	(sp)+,d0-d1/a0-a1\n"		/* (keeps the flags) */
	"	rts\n"

/* new, newarray, anewarray: A1 = the class entry or the type code */
	"_JitNewStub:\n"
	"	lea	_JitNew,a0\n"
	"	bsr	.Ljnew\n"
	"	move.l	d1,(a3)+\n"
	"	rts\n"
	"_JitNewArrayStub:\n"
	"	lea	_JitNewArray,a0\n"
	"	bra	.Ljnewa\n"
	"_JitAnewArrayStub:\n"
	"	lea	_JitAnewArray,a0\n"
	".Ljnewa:\n"
	"	bsr	.Ljnew\n"
	"	move.l	d1,-4(a3)\n"
	"	rts\n"
/* Calls the C function in A0, result in D1. If it has none, the VM does the
   byte code, instead of the stub above */
	".Ljnew:\n"
	"	move.l	d0,-(sp)\n"
	"	move.l	-4(a3),-(sp)\n"		/* the length of an array */
	"	move.l	a1,-(sp)\n"
	"	move.l	a5,-(sp)\n"
	"	jsr	(a0)\n"
	"	lea	12(sp),sp\n"
	"	move.l	d0,d1\n"
	"	movem.l	(sp)+,d0\n"			/* (keeps the flags) */
	"	beq	.Ljnew0\n"
	"	rts\n"
	".Ljnew0:\n"
	"	addq.l	#4,sp\n"
	"	bra	_JitOpStub\n"

/* The direct entry of a method that only returns and has one argument: the
   constructor of Object, which every new object calls. Needs no frame.
   Back to the native code that called the call stub */
	"_JitEmptyStub:\n"
	"	addq.l	#4,sp\n"
	"	subq.l	#4,a3\n"
	"	rts\n"

/* A byte code done by JitSlowOp() */
	"_JitOpStub:\n"
	"	ext.l	d0\n"
	SAVE_SP
	"	move.l	d0,-(sp)\n"
	"	move.l	a4,-(sp)\n"
	"	move.l	a5,-(sp)\n"
	"	jsr	_JitSlowOp\n"
	"	lea	12(sp),sp\n"
	"	tst.l	d0\n"
	"	bne	.Ljleave\n"
	"	move.l	" F_STACK ",a3\n"
	"	move.l	" F_SP ",d0\n"
	"	lsl.l	#2,d0\n"
	"	add.l	d0,a3\n"
	"	rts\n"
/* exception (or a call for the interpreter): the frame is up to date,
   return from the native code instead of to it */
	".Ljleave:\n"
	"	addq.l	#4,sp\n"
	"	moveq	#-1,d0\n"
	"	rts\n"

/* Locks A0 = the handle of the object. Changes D0, D1, A1 */
	".Ljlock:\n"
	"	move.l	_SysBase,a1\n"
	"	addq.b	#1," X_FORBID "\n"
	"	move.l	" H_LOCK ",d0\n"
	"	bne	.Ljlock1\n"
	"	move.l	" T_LOCK "," H_LOCK "\n"	/* the usual case: it was free */
	"	beq	.Ljlock2\n"			/* a thread without a number */
	".Ljlock0:\n"
	"	subq.b	#1," X_FORBID "\n"
	"	tst.w	" X_RESCHED "\n"
	"	bne	.Ljresched\n"
	"	rts\n"
	".Ljlock1:\n"
	"	btst	#0,d0\n"
	"	beq	.Ljlock2\n"			/* a semaphore */
	"	move.l	d0,d1\n"
	"	swap	d1\n"
	"	cmp.w	" T_LOCK ",d1\n"
	"	bne	.Ljlock2\n"
	"	addq.w	#2,d0\n"			/* once more */
	"	bcs	.Ljlock2\n"
	"	move.l	d0," H_LOCK "\n"
	"	bra	.Ljlock0\n"
	".Ljlock2:\n"
	"	subq.b	#1," X_FORBID "\n"		/* ObjectLock() looks for a due task switch */
	"	move.l	a0,-(sp)\n"
	"	move.l	a5,-(sp)\n"
	"	jsr	_ObjectLock\n"
	"	addq.l	#8,sp\n"
	"	rts\n"
	".Ljresched:\n"
	"	jmp	_JitReschedule\n"

/* Unlocks A0 = the handle of the object. Changes D3, D4, A0 and A1, keeps
   D0-D2 (results). D3 = 0 if this task has not locked it */
	".Ljunlock:\n"
	"	move.l	_SysBase,a1\n"
	"	move.l	" T_LOCK ",d3\n"
	"	addq.b	#1," X_FORBID "\n"
	"	cmp.l	" H_LOCK ",d3\n"
	"	bne	.Ljunl1\n"
	"	clr.l	" H_LOCK "\n"
	".Ljunl0:\n"
	"	subq.b	#1," X_FORBID "\n"
	"	tst.w	" X_RESCHED "\n"
	"	bne	.Ljunl3\n"
	"	moveq	#1,d3\n"
	"	rts\n"
	".Ljunl1:\n"
	"	move.l	" H_LOCK ",d4\n"
	"	btst	#0,d4\n"
	"	beq	.Ljunl2\n"
	"	eor.l	d4,d3\n"
	"	swap	d3\n"
	"	tst.w	d3\n"
	"	bne	.Ljunl2\n"
	"	subq.l	#2," H_LOCK "\n"
	"	bra	.Ljunl0\n"
	".Ljunl2:\n"
	"	subq.b	#1," X_FORBID "\n"
	"	movem.l	d0-d2,-(sp)\n"
	"	move.l	a0,-(sp)\n"
	"	move.l	a5,-(sp)\n"
	"	jsr	_ObjectUnlock\n"
	"	addq.l	#8,sp\n"
	"	moveq	#0,d3\n"
	"	tst.l	d0\n"
	"	bne	.Ljunl4\n"
	"	moveq	#1,d3\n"
	".Ljunl4:\n"
	"	movem.l	(sp)+,d0-d2\n"
	"	rts\n"
	".Ljunl3:\n"
	"	movem.l	d0-d2,-(sp)\n"
	"	jsr	_JitReschedule\n"
	"	movem.l	(sp)+,d0-d2\n"
	"	moveq	#1,d3\n"
	"	rts\n"

/* Runs a synchronized method, which starts at the return address. A0 = the
   handle to lock. If the native code stops in the middle, the lock stays:
   JitFinish() releases it with the frame */
	"_JitSyncStub:\n"
	"	move.l	(sp),a1\n"
	"	move.l	a0,(sp)\n"
	"	move.l	a1,-(sp)\n"
	"	bsr	.Ljlock\n"
	"	move.l	(sp)+,a1\n"
	"	jsr	(a1)\n"
	"	move.l	(sp)+,a0\n"
	"	tst.l	d0\n"
	"	bpl	.Ljunlock\n"
	"	rts\n"

/* D0.W = pc, the object is on the operand stack */
	"_JitEnterMonitor:\n"
	"	move.l	-4(a3),d1\n"
	"	beq	_JitOpStub\n"
	"	move.l	d1,a0\n"
	"	bsr	.Ljlock\n"
	"	subq.l	#4,a3\n"
	"	rts\n"
	"_JitExitMonitor:\n"
	"	move.l	-4(a3),d1\n"
	"	beq	_JitOpStub\n"
	"	move.l	d1,a0\n"
	"	bsr	.Ljunlock\n"
	"	tst.l	d3\n"
	"	beq	_JitOpStub\n"		/* not locked: an exception */
	"	subq.l	#4,a3\n"
	"	rts\n"

	"_JitCallVirtual:\n"
	"	tst.l	d1\n"
	"	beq	.Ljslow0\n"			/* null */
	"	ext.l	d0\n"
	"	move.l	d1,a0\n"
	"	move.l	(a0),a0\n"
	"	move.l	(a0),d1\n"			/* its class */
	"	cmp.l	" JSTR(JIT_REF_CACHECLASS) "(a1),d1\n"
	"	bne	.Ljmiss\n"
	"	move.l	" JSTR(JIT_REF_CACHEMETHOD) "(a1),a1\n"
/* A1 = the method. The stubs that are direct entries of native methods need
   it, generated code does not */
	".Ljcall:\n"
	"	move.l	" JSTR(JIT_METHOD_DIRECT) "(a1),d1\n"
	"	beq	.Ljslow\n"
	"	move.l	d1,a0\n"
	"	jsr	(a0)\n"
/* Back from a method; its frame is still in A4, its locals (A2) are where
   the caller's operand stack goes on */
	"	tst.l	d0\n"
	"	bmi	.Ljfinish\n"
	"	move.l	a2,a3\n"
	"	move.l	" F_PREV ",a4\n"
	"	move.l	" F_LOCALS ",a2\n"
	"	move.l	a4," T_FRAME "\n"
	"	rts\n"

	"_JitCallSpecial:\n"
	"	ext.l	d0\n"
	"	tst.l	d1\n"
	"	beq	.Ljslow\n"
	"	move.l	" JSTR(JIT_REF_SPECIAL) "(a1),d1\n"
	"	beq	.Ljslow\n"
	"	move.l	d1,a1\n"
	"	bra	.Ljcall\n"

	"_JitCallStatic:\n"
	"	ext.l	d0\n"
	"	move.l	" JSTR(JIT_REF_REFERENCE) "(a1),d1\n"
	"	beq	.Ljslow\n"
	"	move.l	d1,a1\n"
	"	bra	.Ljcall\n"

/* Another class than the first one: jitMethodCache, see JitCacheSlot() */
	".Ljmiss:\n"
	"	move.l	a1,d2\n"
	"	add.l	d2,d2\n"
	"	move.l	d1,d3\n"
	"	lsr.l	#2,d3\n"
	"	eor.l	d3,d2\n"
	"	and.l	#4092,d2\n"
	"	lea	_jitMethodCache,a0\n"
	"	move.l	0(a0,d2.l),d2\n"
	".Ljentry:\n"
	"	beq	.Ljslow\n"
	"	move.l	d2,a0\n"
	"	cmp.l	(a0),d1\n"
	"	bne	.Ljnext\n"
	"	cmp.l	4(a0),a1\n"
	"	bne	.Ljnext\n"
	"	move.l	8(a0),a1\n"
	"	bra	.Ljcall\n"
	".Ljnext:\n"
	"	move.l	12(a0),d2\n"
	"	bra	.Ljentry\n"

/* The direct entry of System.arraycopy's native method: needs no frame.
   Back to the native code that called the call stub */
	"_JitCopyStub:\n"
	"	move.l	d0,-(sp)\n"
	"	pea	-20(a3)\n"
	"	jsr	_JitArrayCopy\n"
	"	addq.l	#4,sp\n"
	"	move.l	d0,d1\n"
	"	move.l	(sp)+,d0\n"
	"	tst.l	d1\n"
	"	beq	_JitNoRoomStub\n"
	"	lea	-20(a3),a3\n"
	"	addq.l	#4,sp\n"
	"	rts\n"

/* The same for VMThread.currentThread() and VMSystem.identityHashCode().
   The result goes back in D1 */
	"_JitThreadStub:\n"
	"	move.l	" JSTR(JIT_THREAD_JAVA) "(a6),d1\n"
	"	addq.l	#4,sp\n"
	"	rts\n"
	"_JitHashStub:\n"
	"	move.l	-(a3),d1\n"
	"	addq.l	#4,sp\n"
	"	rts\n"

/* The direct entries of native methods (A1 = the method): one for JAmiga's
   own calling convention, function(env, frame), one for JNI. The frame goes
   behind the arguments like that of a Java method, for stack traces and for
   Java methods that the C function calls. As RunMethod() does it, it has no
   prev. A2-A6 do not change: A3 is the new frame, A4 the caller's.
   Its operand stack has room for the result, 0 if the C function leaves
   none */
#define NATIVE_FRAME \
	"	tst.l	" JSTR(JIT_FRAME_HANDLE) "(a4)\n" \
	"	bne	_JitNoRoomStub\n" \
	"	cmpa.l	" JSTR(JIT_THREAD_STACK) "(a6),sp\n" \
	"	bcs	_JitNoRoomStub\n" \
	"	lea	64(a3),a0\n" \
	"	move.l	a0,d3\n" \
	"	cmpa.l	" JSTR(JIT_THREAD_LIMIT) "(a6),a0\n" \
	"	bhi	_JitNoRoomStub\n" \
	"	addq.l	#3,d0\n" \
	"	move.l	d0," F_PC "\n" \
	"	moveq	#0,d1\n" \
	"	moveq	#0,d2\n" \
	"	move.w	" JSTR(JIT_METHOD_ARGS) "(a1),d2\n" \
	"	move.l	d1,-(a0)\n"		/* two spare longs, two for the result */ \
	"	move.l	d1,-(a0)\n" \
	"	move.l	d1,-(a0)\n" \
	"	move.l	d1,-(a0)\n" \
	"	move.l	a0,d4\n" \
	"	move.l	d3,-(a0)\n"		/* end */ \
	"	move.l	a4,-(a0)\n"		/* caller */ \
	"	move.l	d4,-(a0)\n"		/* stack */ \
	"	move.l	a3,d0\n" \
	"	sub.l	d2,d0\n" \
	"	move.l	d0,-(a0)\n"		/* locals */ \
	"	move.l	d1,-(a0)\n"		/* stackPointer */ \
	"	moveq	#2,d0\n" \
	"	move.l	d0,-(a0)\n"		/* stackSize */ \
	"	lsr.w	#2,d2\n" \
	"	move.l	d2,-(a0)\n"		/* localSize */ \
	"	move.l	d1,-(a0)\n"		/* pc */ \
	"	moveq	#1,d0\n" \
	"	move.l	d0,-(a0)\n"		/* flags */ \
	"	move.l	d1,-(a0)\n"		/* ownHandle */ \
	"	move.l	d1,-(a0)\n"		/* prev */ \
	"	move.l	a1,-(a0)\n"		/* runningMethod */ \
	"	move.l	a3," T_FRAME "\n"

	"_JitNativeStub:\n"
	NATIVE_FRAME
	"	move.l	a3,-(sp)\n"
	"	move.l	a5,-(sp)\n"
	"	move.l	" JSTR(JIT_METHOD_ADDRESS) "(a1),a0\n"
	"	jsr	(a0)\n"
	"	addq.l	#8,sp\n"
	"	move.l	48(a3),d1\n"
	"	move.l	52(a3),d2\n"
/* Back to the native code that called the call stub, result in D1, D2 */
	".Ljnat1:\n"
	"	move.l	a4," T_FRAME "\n"
	"	move.l	(a3),a0\n"
	"	suba.w	" JSTR(JIT_METHOD_ARGS) "(a0),a3\n"
	"	addq.l	#4,sp\n"
	"	tst.l	" JSTR(JIT_THREAD_EXC) "(a6)\n"
	"	bne	.Ljnat2\n"
	"	rts\n"
	".Ljnat2:\n"
	SAVE_SP
	"	bra	.Ljleave\n"

	"_JitJniStub:\n"
	NATIVE_FRAME
	"	move.l	sp,d3\n"
	"	move.l	a3,a0\n"
	"	bra	.Ljjni2\n"
	".Ljjni1:\n"
	"	move.l	-(a0),-(sp)\n"
	".Ljjni2:\n"
	"	dbra	d2,.Ljjni1\n"
	"	btst	#3," JSTR(JIT_METHOD_FLAGS) "+1(a1)\n"
	"	beq	.Ljjni3\n"
	"	move.l	" JSTR(JIT_METHOD_CLASS) "(a1),-(sp)\n"
	".Ljjni3:\n"
	"	move.l	a5,-(sp)\n"
	"	move.l	" JSTR(JIT_METHOD_ADDRESS) "(a1),a0\n"
	"	jsr	(a0)\n"
	"	move.l	d3,sp\n"
	"	move.l	d1,d2\n"
	"	move.l	d0,d1\n"
	"	move.l	(a3),a0\n"
	"	move.w	" JSTR(JIT_METHOD_RESULT) "(a0),d0\n"
	"	beq	.Ljnat1\n"
	"	subq.w	#2,d0\n"
	"	bmi	.Ljjniz\n"
	"	beq	.Ljjnib\n"
	"	subq.w	#1,d0\n"
	"	beq	.Ljjnic\n"
	"	ext.l	d1\n"
	"	bra	.Ljnat1\n"
	".Ljjniz:\n"
	"	and.l	#255,d1\n"
	"	bra	.Ljnat1\n"
	".Ljjnib:\n"
	"	ext.w	d1\n"
	"	ext.l	d1\n"
	"	bra	.Ljnat1\n"
	".Ljjnic:\n"
	"	and.l	#65535,d1\n"
	"	bra	.Ljnat1\n"

/* From the direct entry of a method: no room in the frame area */
	"_JitNoRoomStub:\n"
	"	addq.l	#4,sp\n"
/* The VM makes the call. JitInvoke returns the slots of the result, which
   is on the operand stack, or -1 */
	".Ljslow0:\n"
	"	ext.l	d0\n"
	".Ljslow:\n"
	SAVE_SP
	"	move.l	d0,-(sp)\n"
	"	move.l	a4,-(sp)\n"
	"	move.l	a5,-(sp)\n"
	"	jsr	_JitInvoke\n"
	"	lea	12(sp),sp\n"
	".Ljdone:\n"
	"	move.l	d0,d3\n"
	"	bmi	.Ljleave\n"
	"	move.l	" F_STACK ",a3\n"
	"	move.l	" F_SP ",d0\n"
	"	lsl.l	#2,d0\n"
	"	add.l	d0,a3\n"
	"	subq.l	#1,d3\n"
	"	bmi	.Ljret\n"
	"	beq	.Ljone\n"
	"	move.l	-(a3),d2\n"
	".Ljone:	move.l	-(a3),d1\n"
	".Ljret:	rts\n"

/* The method's native code stopped (D0 = -1): the interpreter runs the
   rest of it, then as after JitInvoke */
	".Ljfinish:\n"
	"	move.l	" F_PREV ",-(sp)\n"
	"	move.l	a4,-(sp)\n"
	"	move.l	a5,-(sp)\n"
	"	jsr	_JitFinish\n"
	"	addq.l	#8,sp\n"
	"	move.l	(sp)+,a4\n"
	"	move.l	" F_LOCALS ",a2\n"
	"	bra	.Ljdone\n"
);

static int JitCacheSlot(void *ref, void *clazz) {
	return ((((unsigned long)ref << 1) ^ ((unsigned long)clazz >> 2)) & 4092) >> 2;
}

/* Remembers the method a virtual or interface call found */
static void JitCacheMethod(struct MethodInfo *method, int index, struct MethodFrame *newFrame) {
	struct ClassInfo *clInfo = (struct ClassInfo *)GetHeapAddress(NULL, method->clazz);
	struct ConstPoolRefContent *ref = (struct ConstPoolRefContent *)clInfo->constPool[index].content;
	struct ObjectInfo *obj = (struct ObjectInfo *)GetHeapAddress(NULL, (HEAPHANDLE)newFrame->locals[0]);
	struct JitCacheEntry *e, **slot;

	if(!obj || ref->cacheClass == (void *)obj->clazz) return;
	if(!ref->cacheClass) {
		Forbid();
		if(!ref->cacheClass) {
			ref->cacheMethod = newFrame->runningMethod;
			ref->cacheClass = (void *)obj->clazz;
		}
		Permit();
		return;
	}
	slot = &jitMethodCache[JitCacheSlot(ref, obj->clazz)];
	for(e = *slot; e; e = e->next)
		if(e->clazz == (void *)obj->clazz && e->ref == (void *)ref) return;
	if(jitCacheEntries >= JIT_CACHE_ENTRIES) return;
	e = ClassMemAlloc(sizeof(struct JitCacheEntry));
	if(!e) return;
	e->clazz = (void *)obj->clazz;
	e->ref = (void *)ref;
	e->method = newFrame->runningMethod;
	// (two threads can add the same method, that does no harm)
	Forbid();
	e->next = *slot;
	*slot = e;
	jitCacheEntries++;
	Permit();
}

/* 68000: division helpers called by the generated code (divisor != 0) */
static long JitIDiv(long a, long b) {
	if(b == -1) return (long)(0UL - (unsigned long)a);
	return a / b;
}

static long JitIRem(long a, long b) {
	if(b == -1) return 0;
	return a % b;
}

/* Takes a finished callee's frame away and puts its result onto the
   caller's operand stack. Returns the slots of the result, or -1 if an
   exception is pending. */
static long JitReturn(JNIEnv *env, struct VMThread *thrd, struct MethodFrame *frame,
                      struct MethodFrame *newFrame) {
	int slots = newFrame->runningMethod->returnType;
	unsigned long v1 = 0, v2 = 0;

	if(thrd->exception)
		slots = -1;
	else if(slots) {
		v1 = newFrame->stack[newFrame->stackPointer - slots];
		if(slots == 2) v2 = newFrame->stack[newFrame->stackPointer - 1];
	}
	RemoveAndPrev(env, newFrame);
	if(slots > 0) {
		frame->stack[frame->stackPointer++] = v1;
		if(slots == 2) frame->stack[frame->stackPointer++] = v2;
	}
	thrd->currentFrame = frame;
	return slots;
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
	else stub = (method->flags & METHOD_FLAG_NATIVEJAMIGA) ? JitNativeStub : JitJniStub;
	method->address = address;		// before jitDirect: another thread may call it at once
	method->jitDirect = stub;
}

/*
 * The native code of a method called from native code left to the
 * interpreter: runs the rest. The arguments were on the caller's operand
 * stack, where the callee's locals are.
 */
long JitFinish(JNIEnv *env, struct MethodFrame *frame) {
	struct VMThread *thrd = (struct VMThread *)(*env)->reserved1;
	struct MethodFrame *caller = frame->prev;

	thrd->jitDepth++;
	InterpretMethodAt(env, frame->runningMethod, frame, 1);
	thrd->jitDepth--;
	caller->stackPointer = frame->locals - caller->stack;
	return JitReturn(env, thrd, caller, frame);
}

/*
 * Method call from native code that the stubs cannot make. Does what
 * the interpreter does for the invoke byte code, then runs a Java callee to
 * its return in a nested interpreter (which enters the callee's native code
 * where there is some) and pushes the result. The callee frame carries
 * METHODFRAME_FLAG_RETURN, so the nested interpreter stops at its return
 * or at an exception it does not catch, and the frame chain stays intact
 * for stack walks.
 * Returns the slots of the result, or -1 when the interpreter continues at
 * frame->pc (exception pending, or the call was left to the interpreter).
 */
long JitInvoke(JNIEnv *env, struct MethodFrame *frame, long pc) {
	struct VMThread *thrd = (struct VMThread *)(*env)->reserved1;
	struct MethodInfo *method = frame->runningMethod;
	struct MethodFrame *newFrame;
	struct MethodInfo *newMethod;
	unsigned char *ip = method->code + pc;
	int index = (ip[1] << 8) | ip[2];
	char here;

	if(debug & DEBUG_POLL) {	// recursion without a loop, see ctrlc.h
		frame->pc = pc;
		JaPoll(env);
		if(thrd->exception) {		// Thread.stop()
			frame->pc = pc + 1;
			return -1;
		}
	}
	if(thrd->jitDepth >= JIT_MAXDEPTH || &here < thrd->nativeStackLimit) {
		frame->pc = pc;			// let the interpreter make the call
		return -1;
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
	if(!newFrame || newFrame == frame) return -1;

	newMethod = newFrame->runningMethod;
	if(!newMethod) {
		RemoveFrame(env, newFrame);
		thrd->currentFrame = frame;
		if(!thrd->exception) RaiseException(env, "java/lang/NoSuchMethodException", NULL);
		return -1;
	}
	if(thrd->exception) {
		RemoveAndPrev(env, newFrame);
		thrd->currentFrame = frame;
		return -1;
	}

	if(ip[0] == 0xB6 || ip[0] == 0xB9) JitCacheMethod(method, index, newFrame);

	thrd->currentFrame = newFrame;
	if(newMethod->flags & METHOD_FLAG_NATIVE) {
		RunMethod(env, newMethod, newFrame);
	}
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

	return JitReturn(env, thrd, frame, newFrame);
}

/* Remembers the result of checkcast/instanceof for JitCastStub (-1: none) */
static void JitCacheCast(JavaVM vm, struct MethodInfo *method, int index, unsigned long object, int result) {
	struct ConstPoolClassContent *cl = JitConstPool(method, index, CONSTPOOL_TYPE_CLASS);
	struct ObjectInfo *obj = (struct ObjectInfo *)GetHeapAddress(vm, (HEAPHANDLE)object);

	if(!cl || !obj || result < 0) return;
	if(result) cl->castPass = (void *)obj->clazz;
	else cl->castFail = (void *)obj->clazz;
}

/*
 * Byte codes the native code hands over (JitOpStub, see IsHelperOp
 * in jitemit.c). Does exactly what the interpreter does for them and sets
 * frame->pc behind the byte code. Returns 1 if an exception is pending.
 */
#define S(i)  (frame->stack[frame->stackPointer - (i)])
#define SF(i) (((float *)&frame->stack[frame->stackPointer - (i)])[0])
#define SD(i) (((double *)&frame->stack[frame->stackPointer - (i)])[0])
#define SL(i) (((signed long long *)&frame->stack[frame->stackPointer - (i)])[0])

long JitSlowOp(JNIEnv *env, struct MethodFrame *frame, long pc) {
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

		case 0x69: SL(4) *= SL(2); frame->stackPointer -= 2; break;
		case 0x6D:	/* ldiv */
			if(!SL(2)) RaiseException(env, "java/lang/ArithmeticException", "/ by zero");
			else {
				SL(4) /= SL(2);
				frame->stackPointer -= 2;
			}
			break;
		case 0x71:	/* lrem */
			if(!SL(2)) RaiseException(env, "java/lang/ArithmeticException", "/ by zero");
			else {
				SL(4) %= SL(2);
				frame->stackPointer -= 2;
			}
			break;
		case 0x72: SF(2) = Jop_Frem(env, SF(2), SF(1)); frame->stackPointer--; break;
		case 0x73: SD(4) = Jop_Drem(env, SD(4), SD(2)); frame->stackPointer -= 2; break;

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

		case 0x89: SF(2) = JaL2F(SL(2)); frame->stackPointer--; break;
		case 0x8A: SD(2) = JaL2D(SL(2)); break;
		case 0x8C:	/* f2l */
			{ float f = SF(1); SL(1) = JaF2L(f); }
			frame->stackPointer++;
			break;
		case 0x8F: SL(2) = JaD2L(SD(2)); break;

		case 0xB2:	/* getstatic, putstatic, getfield, putfield: field not resolved
		      	   when the method was translated */
			frame->pc = pc + 3;
			Jop_GetStatic(env, method, frame, index);
			break;
		case 0xB3:
			frame->pc = pc + 3;
			Jop_PutStatic(env, method, frame, index);
			break;
		case 0xB4:
			frame->pc = pc + 3;
			Jop_GetField(env, method, frame, index);
			break;
		case 0xB5:
			frame->pc = pc + 3;
			Jop_PutField(env, method, frame, index);
			break;

		case 0xC5:	/* multianewarray */
			frame->pc = pc + 4;
			Jop_MultiANewArray(env, method, frame, index, ip[3]);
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
				RaiseNumber(env, "java/lang/NegativeArraySizeException", (long)a);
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
			a = frame->stack[--frame->stackPointer];
			if(a) thrd->exception = (HEAPHANDLE)a;
			else RaiseException(env, "java/lang/NullPointerException", NULL);
			break;
		case 0xC0:	/* checkcast */
			frame->pc = pc + 3;
			a = S(1);
			if(a) {
				if(Jop_CheckCast(env, method, index, (jobject)a))
					JitCacheCast(*vm, method, index, a, thrd->exception ? -1 : 1);
				else
					RaiseCastError(env, method, index, (jobject)a);
			}
			break;
		case 0xC1:	/* instanceof */
			frame->pc = pc + 3;
			a = S(1);
			if(a) {
				S(1) = Jop_CheckCast(env, method, index, (jobject)a);
				JitCacheCast(*vm, method, index, a, thrd->exception ? -1 : (int)S(1));
			}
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
 * Constant pool access for the code generator. Translating never loads or
 * initializes a class: entries that would need it are not resolved here,
 * the generated code then calls the VM (JitSlowOp).
 */
static void *JitConstPool(void *ctx, int cpIndex, int type) {
	struct MethodInfo *method = (struct MethodInfo *)ctx;
	struct ClassInfo *clInfo = (struct ClassInfo *)GetHeapAddress(NULL, method->clazz);

	if(!clInfo || cpIndex <= 0 || cpIndex >= clInfo->constPoolCount ||
	   clInfo->constPool[cpIndex].type != type)
		return NULL;
	return clInfo->constPool[cpIndex].content;
}

/* The class loader of the class whose code is translated */
static void *JitLoader(void *ctx) {
	return ((struct ClassInfo *)GetHeapAddress(NULL, ((struct MethodInfo *)ctx)->clazz))->loader;
}

/* Finds a field of a class that is already loaded (and initialized) */
static struct FieldInfo *JitFindField(void *ctx, struct ConstPoolRefContent *ref, int isStatic) {
	struct ConstPoolClassContent *classCP = JitConstPool(ctx, ref->classIndex, CONSTPOOL_TYPE_CLASS);
	struct ConstPoolNameAndTypeContent *nt = JitConstPool(ctx, ref->nameAndTypeIndex, CONSTPOOL_TYPE_NAMEANDTYPE);
	JavaVM *vm = (JavaVM *)(*jitEnv)->reserved0;
	char *className, *name, *type;
	struct ClassInfo *cl;
	int i;

	if(!classCP || !nt) return NULL;
	if(classCP->classHandle)
		cl = (struct ClassInfo *)GetHeapAddress(NULL, classCP->classHandle);
	else {
		className = JitConstPool(ctx, classCP->nameIndex, CONSTPOOL_TYPE_UTF8);
		if(!className) return NULL;
		cl = (struct ClassInfo *)GetHeapAddress(NULL, FindHeapClass(*vm, className, JitLoader(ctx)));
	}
	if(!cl) return NULL;
	if(nt->entityID < 0) {
		name = JitConstPool(ctx, nt->nameIndex, CONSTPOOL_TYPE_UTF8);
		type = JitConstPool(ctx, nt->descriptorIndex, CONSTPOOL_TYPE_UTF8);
		if(!name || !type) return NULL;
		nt->entityID = NumberEntity(vm, name, type);
		if(nt->entityID < 0) return NULL;
	}
	for(; cl; cl = (struct ClassInfo *)GetHeapAddress(NULL, cl->superClass)) {
		struct FieldInfo *f = isStatic ? cl->classVars : cl->instanceVars;
		int n = isStatic ? cl->classVarCount : cl->instanceVarCount;
		if(!(cl->status & CLASS_STATUS_NUMBERED)) return NULL;
		if(isStatic && !(cl->status & CLASS_STATUS_INITIALIZED)) return NULL;
		for(i = 0; i < n; i++)
			if(f[i].entityID == nt->entityID) return &f[i];
	}
	return NULL;
}

static int JitResolveField(void *ctx, int cpIndex, int isStatic, struct JitField *field) {
	struct ConstPoolRefContent *ref = JitConstPool(ctx, cpIndex, CONSTPOOL_TYPE_FIELDREF);
	struct FieldInfo *fi;

	if(!ref) return 0;
	fi = (struct FieldInfo *)ref->reference;
	if(!fi) fi = JitFindField(ctx, ref, isStatic);
	if(!fi || !fi->type) return 0;
	field->type = fi->type[0];
	if(isStatic)
		field->addr = (unsigned long)&fi->value;
	else
		field->addr = fi->position;
	return 1;
}

static int JitResolveConst(void *ctx, int cpIndex, unsigned long *value) {
	void *c;

	if((c = JitConstPool(ctx, cpIndex, CONSTPOOL_TYPE_INTEGER)) != NULL ||
	   (c = JitConstPool(ctx, cpIndex, CONSTPOOL_TYPE_FLOAT)) != NULL) {
		value[0] = ((struct ConstPoolIntegerContent *)c)->intValue;
		return 1;
	}
	if((c = JitConstPool(ctx, cpIndex, CONSTPOOL_TYPE_LONG)) != NULL ||
	   (c = JitConstPool(ctx, cpIndex, CONSTPOOL_TYPE_DOUBLE)) != NULL) {
		value[0] = (unsigned long)(((struct ConstPoolLongContent *)c)->longValue >> 32);
		value[1] = (unsigned long)((struct ConstPoolLongContent *)c)->longValue;
		return 2;
	}
	// a literal the method already used: interned Strings stay forever
	if((c = JitConstPool(ctx, cpIndex, CONSTPOOL_TYPE_STRING)) != NULL &&
	   ((struct ConstPoolStringContent *)c)->string) {
		value[0] = (unsigned long)((struct ConstPoolStringContent *)c)->string;
		return 1;
	}
	return 0;
}

/* The entry of a class, for JitCastStub */
static unsigned long JitResolveClass(void *ctx, int cpIndex) {
	return (unsigned long)JitConstPool(ctx, cpIndex, CONSTPOOL_TYPE_CLASS);
}

/* Math.sqrt() and StrictMath.sqrt(): fsqrt and JitSqrt round as they do */
static int JitIsSqrt(void *ctx, struct ConstPoolRefContent *ref, struct ConstPoolNameAndTypeContent *nt) {
	struct ConstPoolClassContent *cl = JitConstPool(ctx, ref->classIndex, CONSTPOOL_TYPE_CLASS);
	char *clazz = cl ? JitConstPool(ctx, cl->nameIndex, CONSTPOOL_TYPE_UTF8) : NULL;
	char *name = JitConstPool(ctx, nt->nameIndex, CONSTPOOL_TYPE_UTF8);

	return clazz && name && !strcmp(name, "sqrt") &&
	       (!strcmp(clazz, "java/lang/Math") || !strcmp(clazz, "java/lang/StrictMath"));
}

/* Slots of the arguments and the result of a call */
static int JitResolveCall(void *ctx, int cpIndex, struct JitCall *call) {
	struct ConstPoolRefContent *ref = JitConstPool(ctx, cpIndex, CONSTPOOL_TYPE_METHODREF);
	struct ConstPoolNameAndTypeContent *nt;
	char *p;

	if(!ref) ref = JitConstPool(ctx, cpIndex, CONSTPOOL_TYPE_INTERFACEMETHODREF);
	if(!ref) return 0;
	nt = JitConstPool(ctx, ref->nameAndTypeIndex, CONSTPOOL_TYPE_NAMEANDTYPE);
	p = nt ? JitConstPool(ctx, nt->descriptorIndex, CONSTPOOL_TYPE_UTF8) : NULL;
	if(!p || *p != '(') return 0;
	call->ref = (unsigned long)ref;
	call->args = 0;
	call->intrinsic = 0;
	if(!strcmp(p, "(D)D") && JitIsSqrt(ctx, ref, nt)) call->intrinsic = JIT_SQRT;
	for(p++; *p && *p != ')'; p++) {
		call->args += (*p == 'J' || *p == 'D') ? 2 : 1;
		while(*p == '[') p++;
		if(*p == 'L') while(*p && *p != ';') p++;
		if(!*p) return 0;
	}
	if(!*p) return 0;
	p++;
	call->result = (*p == 'V') ? 0 : (*p == 'J' || *p == 'D') ? 2 : 1;
	return 1;
}

/* Is every object that the call can have one of the class of the method or
   of a subclass that cannot have its own? */
static int JitOnlyMethod(void *ctx, struct ConstPoolRefContent *ref, struct MethodInfo *m) {
	struct ConstPoolClassContent *classCP = JitConstPool(ctx, ref->classIndex, CONSTPOOL_TYPE_CLASS);
	struct ClassInfo *cl;
	HEAPHANDLE h = classCP ? (HEAPHANDLE)classCP->classHandle : NULL;
	char *name;

	if(!classCP) return 0;
	if(!h) {
		name = JitConstPool(ctx, classCP->nameIndex, CONSTPOOL_TYPE_UTF8);
		if(name) h = FindHeapClass(*(JavaVM *)(*jitEnv)->reserved0, name, JitLoader(ctx));
	}
	if(!h) return 0;
	cl = (struct ClassInfo *)GetHeapAddress(NULL, h);
	if(cl->accessFlags & CLASS_FLAG_FINAL) return 1;
	if(!(m->flags & (METHOD_FLAG_FINAL | METHOD_FLAG_PRIVATE))) return 0;
	// the class named in the call has or inherits this method
	while(h && h != m->clazz) h = ((struct ClassInfo *)GetHeapAddress(NULL, h))->superClass;
	return h != NULL;
}

/*
 * The method a call runs, for inlining. Like the call stubs it relies on
 * what the VM remembered in the constant pool when it made the call.
 */
static int JitResolveInline(void *ctx, int op, int cpIndex, struct JitInline *in) {
	struct ConstPoolRefContent *ref = JitConstPool(ctx, cpIndex, CONSTPOOL_TYPE_METHODREF);
	struct MethodInfo *m;
	struct ClassInfo *cl;

	if(!ref) ref = JitConstPool(ctx, cpIndex, CONSTPOOL_TYPE_INTERFACEMETHODREF);
	if(!ref) return 0;
	in->guard = 0;
	if(op == 0xB8) m = (struct MethodInfo *)ref->reference;
	else if(op == 0xB7) m = (struct MethodInfo *)ref->specialMethod;
	else {
		in->guard = (unsigned long)ref->cacheClass;
		m = in->guard ? (struct MethodInfo *)ref->cacheMethod : NULL;
	}
	if(!m) return -1;
	if((m->flags & (METHOD_FLAG_NATIVE | METHOD_FLAG_ABSTRACT | METHOD_FLAG_SYNCHRONIZED)) || !m->code || m->jitNeverInline >= JIT_INLINE_NEVER) return 0;
	// not worth the time where the caller seldom gets
	if(!m->jitState && m->jitCount < JIT_THRESHOLD / 2) return -1;
	cl = (struct ClassInfo *)GetHeapAddress(NULL, m->clazz);
	if(!cl || !(cl->status & CLASS_STATUS_NUMBERED)) return -1;
	if(op == 0xB8 && !(cl->status & CLASS_STATUS_INITIALIZED)) return -1;
	if(op == 0xB6 && JitOnlyMethod(ctx, ref, m)) in->guard = 0;
	in->code = m->code;
	in->codeLength = m->codeLength;
	in->maxLocals = m->maxLocals;
	in->args = m->parameterCount + (op == 0xB8 ? 0 : 1);
	in->result = m->returnType;
	in->ctx = m;
	in->never = &m->jitNeverInline;
	return 1;
}

/* What jitmath.S does for a byte code */
static const struct { unsigned char op; void (*stub)(void); } jitMath[] = {
	{ 0x62, JitFAdd }, { 0x63, JitDAdd }, { 0x66, JitFSub }, { 0x67, JitDSub },
	{ 0x6A, JitFMul }, { 0x6B, JitDMul }, { 0x6E, JitFDiv }, { 0x6F, JitDDiv },
	{ 0x86, JitI2F }, { 0x87, JitI2D }, { 0x8B, JitF2I }, { 0x8D, JitF2D }, { 0x8E, JitD2I }, { 0x90, JitD2F },
	{ 0x95, JitFCmpL }, { 0x96, JitFCmpG }, { 0x97, JitDCmpL }, { 0x98, JitDCmpG }
};

struct FpuResult { double add, sub, mul, div, sqrt; float quot; long cmp; };
void JitFpuCalc(const double *ab, struct FpuResult *r);

/* Calculates as Java wants it? Emulations (MorphOS, AmigaOS 4, emulators)
   may have an FPU that rounds in another way; then our own routines work */
static long JitFpuTest(void) {
	static const double v[][2] = {
		{ 1.0 / 3, 0.1 }, { 1e10, -2.5 }, { 0.1, 0.1 }, { 123456789.125, 1e-7 }, { 3.0, 7.0 }, { 1e200, 3e90 }
	};
	static const unsigned long nan[4] = { 0x7FF80000, 0, 0x3FF00000, 0 };
	struct FpuResult f, m;
	unsigned int i;

	for(i = 0; i < sizeof(v) / sizeof(v[0]); i++) {
		JitFpuCalc(v[i], &f);
		m.add = JaDAdd(v[i][0], v[i][1]);
		m.sub = JaDSub(v[i][0], v[i][1]);
		m.mul = JaDMul(v[i][0], v[i][1]);
		m.div = JaDDiv(v[i][0], v[i][1]);
		m.sqrt = JaSqrt(v[i][0]);
		m.quot = JaD2F(m.div);
		m.cmp = JaDCmp(v[i][0], v[i][1], 2);
		if(memcmp(&f, &m, sizeof(f))) return 0;
	}
	JitFpuCalc((const double *)nan, &f);
	return f.cmp == 2;
}

void JitInit(void) {
	char *var = getenv("JAMIGAJIT");
	int force000 = 0, poll = 0, noFpu = 0, noInvoke = 0, noOps = 0, noInline = 0;
	char *p;
	unsigned int i;

	// (the interpreter needs this without the JIT, too)
	JaMathInit((SysBase->AttnFlags & (AFF_68020 | 1 << 7)) == AFF_68020);

	// comma separated options, e.g. JAMIGAJIT=68000,64,v
	for(p = var; p && *p; ) {
		if(!strncmp(p, "off", 3) || (p[0] == '0' && (p[1] == 0 || p[1] == ','))) return;
		if(!strncmp(p, "68000", 5))
			force000 = 1;
		else if(!strncmp(p, "poll", 4))		// as on MorphOS and AmigaOS 4
			poll = 1;
		else if(!strncmp(p, "noinv", 5))	// no calls (and helper ops) in native code
			noInvoke = 1;
		else if(!strncmp(p, "noinl", 5))	// every call with a frame of its own
			noInline = 1;
		else if(!strncmp(p, "nofpu", 5))	// as if there was no FPU
			noFpu = 1;
		else if(!strncmp(p, "noop", 4))		// no helper ops in native code
			noOps = 1;
		else if(*p == 'v')
			jitVerbose = 1;
		else if(*p == 't' && atoi(p + 1) > 0)	// translate after so many calls and loops
			jitThreshold = atoi(p + 1);
		else if(atoi(p) > 0)
			jitCacheMax = (long)atoi(p) * 1024;
		while(*p && *p != ',') p++;
		if(*p == ',') p++;
	}

	InitSemaphore(&jitSem);
	jitTarget.cpu020 = (!force000 && (SysBase->AttnFlags & AFF_68020)) ? 1 : 0;
	// the 68060 has no 32x32 -> 64 bit multiplication
	jitTarget.mul64 = (jitTarget.cpu020 && !(SysBase->AttnFlags & (1 << 7))) ? 1 : 0;
	// a 68881, 68882 (bits 4, 5) or the FPU of a 68040, 68060 (bit 6)
	if(jitTarget.cpu020 && !noFpu && !noOps && (SysBase->AttnFlags & 0x70)) jitFpu = JitFpuTest();
	jitTarget.fpu = jitFpu;
	jitTarget.fpCompareStub = (jitFpu && !JitFpuEqual()) ? (unsigned long)JitFpCompare : 0;
	jitTarget.idivHelper = (unsigned long)&JitIDiv;
	jitTarget.iremHelper = (unsigned long)&JitIRem;
	jitTarget.arrayLengthOffset = offsetof(struct ArrayObjectInfo, arrayLength);
	jitTarget.arrayDataOffset = sizeof(struct ArrayObjectInfo);
	jitTarget.storeStub = (unsigned long)JitStoreStub;
	jitTarget.storeAnyOffset = offsetof(struct ClassInfo, storeAny);
	jitTarget.storePassOffset = offsetof(struct ClassInfo, storePass);
	// MorphOS and AmigaOS 4 run 68k code in translated form. If the code of a
	// loop is changed while a thread is in it, MorphOS now and then goes on at
	// a wrong address, or never notices (for(;;) ;)
	if(poll || FindResident((CONST_STRPTR)"MorphOS") || FindResident((CONST_STRPTR)"petunia.library"))
		jitTarget.pollFlag = (unsigned long)&jitPoll;
	jitTarget.resolveField = JitResolveField;
	jitTarget.resolveConst = JitResolveConst;
	jitTarget.resolveCall = JitResolveCall;
	jitTarget.exitStub = (unsigned long)JitExitStub;
	jitTarget.noRoomStub = (unsigned long)JitNoRoomStub;
	if(!noInvoke) {
		jitTarget.callStub[0] = jitTarget.callStub[3] = (unsigned long)JitCallVirtual;
		jitTarget.callStub[1] = (unsigned long)JitCallSpecial;
		jitTarget.callStub[2] = (unsigned long)JitCallStatic;
		if(!noInline) jitTarget.resolveInline = JitResolveInline;
		if(!noOps) {
			jitTarget.opStub = (unsigned long)JitOpStub;
			for(i = 0; i < sizeof(jitMath) / sizeof(jitMath[0]); i++)
				jitTarget.mathStub[jitMath[i].op - JIT_MATH_FIRST] = (unsigned long)jitMath[i].stub;
			jitTarget.sqrtStub = (unsigned long)JitSqrt;
			jitTarget.castStub[0] = (unsigned long)JitCastStub;
			jitTarget.castStub[1] = (unsigned long)JitInstanceStub;
			jitTarget.resolveClass = JitResolveClass;
			jitTarget.monitorStub[0] = (unsigned long)JitEnterMonitor;
			jitTarget.monitorStub[1] = (unsigned long)JitExitMonitor;
			jitTarget.newStub[0] = (unsigned long)JitNewStub;
			jitTarget.newStub[1] = (unsigned long)JitNewArrayStub;
			jitTarget.newStub[2] = (unsigned long)JitAnewArrayStub;
		}
	}
	if(jitVerbose) printf("JIT: FPU %s\n", jitFpu ? "used" : "not used");
	if(jitCacheMax <= 0) {
		// 1/8 of the free memory, 96 KB to 1 MB; with much memory 1/16 of it,
		// at most 8 MB (NetBeans needs more than 1 MB). Only used as needed
		long available = AvailMem(MEMF_ANY);
		jitCacheMax = available / 8;
		if(jitCacheMax < 96 * 1024) jitCacheMax = 96 * 1024;
		if(jitCacheMax > 1024 * 1024) jitCacheMax = 1024 * 1024;
		if(available / 16 > jitCacheMax) jitCacheMax = available / 16;
		if(jitCacheMax > 8 * 1024 * 1024) jitCacheMax = 8 * 1024 * 1024;
	}
	jitEnabled = 1;
}

/*
 * The buffer that methods are translated in. It is kept for the next one,
 * because translations come in rows and AllocVec() of so much memory took
 * a tenth of their time; only one for a very long method is given back.
 */
#define JIT_BUFFER_MIN	(16 * 1024)
#define JIT_BUFFER_KEEP	(32 * 1024)
static unsigned char *jitBuffer = NULL;
static long jitBufferSize = 0;

static unsigned char *JitGetBuffer(long size) {
	if(size > jitBufferSize) {
		if(jitBuffer) FreeVec(jitBuffer);
		if(size < JIT_BUFFER_MIN) size = JIT_BUFFER_MIN;
		jitBuffer = AllocVec(size, MEMF_ANY);
		jitBufferSize = jitBuffer ? size : 0;
	}
	return jitBuffer;
}

/* (also at the end of the VM) */
void JitFreeBuffer(void) {
	if(jitBuffer) FreeVec(jitBuffer);
	jitBuffer = NULL;
	jitBufferSize = 0;
}

/*
 * Makes new code visible to the processor: writes back the data cache (68040,
 * 68060) and empties the instruction cache. Only for this code: MorphOS
 * translates 68k code itself, and CacheClearU() makes it start again with the
 * whole program. In whole cache lines (16 bytes), because the code can begin
 * in the middle of one; then nothing depends on how CacheClearE() rounds.
 */
static void JitClearCache(unsigned char *code, unsigned long size) {
	unsigned long start = (unsigned long)code & ~15UL;
	unsigned long end = ((unsigned long)code + size + 15) & ~15UL;

	if(SysBase->LibNode.lib_Version >= 37)
		CacheClearE((APTR)start, end - start, CACRF_ClearI | CACRF_ClearD);
}

/*
 * Translates a method. Called by the interpreter once the method reached
 * jitThreshold; any thread may call it, the semaphore makes it happen once.
 */
void JitCompile(void *env, struct MethodInfo *method) {
	unsigned char *buf, *code;
	unsigned short *entry;
	struct JitStats stats;
	struct JitLoops *loops;
	int est, scr, size, i, enter, isStatic = method->flags & METHOD_FLAG_STATIC;

	SemObtain(&jitSem);
	if(method->jitState != 0 || jitLoopsOpen) {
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
	buf = JitGetBuffer(est + scr);
	entry = OSAllocMemory(method->codeLength * sizeof(unsigned short));
	if(!buf || !entry) {
		if(entry) OSFreeMemory(entry);
		ReleaseSemaphore(&jitSem);
		return;
	}

	jitEnv = (JNIEnv *)env;
	jitTarget.ctx = method;
	// No direct entry and no inlining when the profiler counts the calls
	jitTarget.method = vmProfMethods ? 0 : (unsigned long)method;
	if(vmProfMethods) jitTarget.resolveInline = NULL;
	jitTarget.syncStub = (method->flags & METHOD_FLAG_SYNCHRONIZED) ? (unsigned long)JitSyncStub : 0;
	jitTarget.syncClass = isStatic ? (unsigned long)method->clazz : 0;
	jitTarget.argSlots = method->parameterCount + (isStatic ? 0 : 1);
	jitTarget.maxLocals = method->maxLocals;
	jitTarget.maxStack = method->maxStack;
	jitTarget.isInstance = isStatic ? 0 : 1;
	size = JitEmit(method->code, method->codeLength, &jitTarget, buf, est, entry, buf + est, &stats);

	// Only keep code that can be entered somewhere
	enter = 0;
	if(size > 0)
		for(i = 0; i < method->codeLength && !enter; i++)
			if(!(entry[i] & JIT_NOENTER)) enter++;

	code = NULL;
	if(size > 0 && enter > 0 && jitCacheUsed + size + method->codeLength * 2 <= jitCacheMax)
		code = OSAllocMemory(size);
	if(code && stats.loopCount > 0) {
		loops = OSAllocMemory(sizeof(struct JitLoops) + (stats.loopCount - 1) * sizeof(struct JitLoop));
		if(loops) {
			loops->code = code;
			loops->count = stats.loopCount;
			for(i = 0; i < stats.loopCount; i++) loops->loops[i] = stats.loops[i];
			loops->next = jitLoops;
			jitLoops = loops;
		}
		else {
			OSFreeMemory(code);
			code = NULL;
		}
	}

	if(code) {
		CopyMem(buf, code, size);
		JitClearCache(code, size);
		jitCacheUsed += size + method->codeLength * 2;
		if(jitCacheUsed > jitCacheMax / 4 * 3) jitThreshold = JIT_THRESHOLD_LATE;
		method->jitEntry = entry;
		method->jitState = 1;
		method->jitReturnPc = stats.returnPc < 0 ? 0 : stats.returnPc;
		method->jitCode = code;		// last: the interpreter tests jitCode
		if(stats.directEntry >= 0 && jitTarget.callStub[0]) {
			method->jitDirect = code + stats.directEntry;
			if(method->code[0] == 0xB1 && jitTarget.argSlots == 1 && !jitTarget.syncStub)
				method->jitDirect = JitEmptyStub;
		}
		if((debug & DEBUG_TRACE) || jitVerbose) {
			Printf("JIT: %s%s: %ld bytes byte code -> %ld bytes, %ld native, %ld exits, cache %ld\n",
			       method->name, method->type, (long)method->codeLength, (long)size,
			       (long)stats.nativeOps, (long)stats.exitOps, (long)jitCacheUsed);
		}
	}
	else
		OSFreeMemory(entry);

	if(jitBufferSize > JIT_BUFFER_KEEP) JitFreeBuffer();
	ReleaseSemaphore(&jitSem);
}

/*
 * Exchanges the branches backwards of all native code, see struct JitLoop
 */
void JitOpenLoops(int open) {
	struct JitLoops *l;
	unsigned short *p, word;
	long i;

	if(!jitEnabled) return;
	SemObtain(&jitSem);
	if(open != jitLoopsOpen) {
		jitLoopsOpen = open;
		jitPoll = open;
		for(l = jitLoops; l; l = l->next)
			for(i = 0; i < l->count; i++) {
				p = (unsigned short *)(l->code + l->loops[i].pos);
				word = *p;
				*p = l->loops[i].other;
				l->loops[i].other = word;
			}
		if(jitLoops && SysBase->LibNode.lib_Version >= 37) CacheClearU();
	}
	ReleaseSemaphore(&jitSem);
}

/*
 * Runs native code from frame->pc on; updates frame->pc and
 * frame->stackPointer. When the method returned, frame->pc is at a return
 * byte code with the result on the operand stack.
 */
void JitRun(void *env, struct MethodInfo *method, struct MethodFrame *frame) {
	unsigned char *code = (unsigned char *)method->jitCode;

	if(JitEnterStub(code + JIT_OFFSET(method->jitEntry[frame->pc]), frame->locals,
	                frame->stack + frame->stackPointer, frame, (JNIEnv *)env) >= 0)
		frame->pc = method->jitReturnPc;
}

#endif
