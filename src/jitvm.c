/*
 * File:    src/jitvm.c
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
 * What the JIT compilers for 68k (m68k/jit68k.c) and PowerPC (ppc/jitppc.c)
 * have in common: calls and byte codes that the native code hands over to
 * the VM, and the constant pool for the code generators.
 */

#include "jit.h"

#ifdef JAMIGA_JIT

#include <stddef.h>
#include <stdlib.h>
#include <string.h>
#include <exec/memory.h>
#include <proto/exec.h>
#include <proto/dos.h>

#include "jitvm.h"
#include "jconv.h"
#include "ctrlc.h"
#include "fastsem.h"

/* Offsets in the generated code and the stubs (JIT_... in jitcode.h).
   A wrong one stops the compiler here. */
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
JIT_CHECK(ThrEnv, offsetof(struct VMThread, env) == JIT_THREAD_ENV);
JIT_CHECK(ThrLimit, offsetof(struct VMThread, frameLimit) == JIT_THREAD_LIMIT);
JIT_CHECK(Handle, offsetof(struct JavaHeapEntry, address) == 0);
JIT_CHECK(Class, offsetof(struct ObjectInfo, clazz) == 0);

JNIEnv *jitEnv;			// of the thread that translates a method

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

/* Methods of virtual and interface calls by class and constant pool entry,
   for calls that see more than one class: a hash table, new entries come
   first in their slot. The entries never change once they are in the table
   (another thread may be reading them). A Swing program needs a few
   thousand of them. */
#define JIT_CACHE_ENTRIES 8192
struct JitCacheEntry *jitMethodCache[JIT_CACHE_SLOTS];
static int jitCacheEntries = 0;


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

static int JitCacheSlot(void *ref, void *clazz) {
	return ((((unsigned long)ref << 1) ^ ((unsigned long)clazz >> 2)) & 4092) >> 2;
}

/* Remembers the method a virtual or interface call found */
static void JitCacheMethod(struct MethodInfo *method, int index, struct MethodFrame *newFrame) {
	struct ClassInfo *clInfo = (struct ClassInfo *)GetHeapAddress(NULL, method->clazz);
	struct ConstPoolRefContent *ref = (struct ConstPoolRefContent *)clInfo->constPool[index].content;
	struct ObjectInfo *obj = (struct ObjectInfo *)GetHeapAddress(NULL, (HEAPHANDLE)newFrame->locals[0]);
	struct JitCacheEntry *e, **slot;

#ifdef JAMIGA_JDK17
	if(!ref->reference) return;	// (java17/invoke.c)
#endif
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
#ifdef JAMIGA_JDK17
		case 0xBA:
			frame->pc = pc + 5;
			newFrame = Java17InvokeDynamic(env, method, frame, index);
			break;
#endif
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
		if(newMethod->jitCode && JIT_CAN_RUN(newFrame))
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
void *JitConstPool(void *ctx, int cpIndex, int type) {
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

int JitResolveField(void *ctx, int cpIndex, int isStatic, struct JitField *field) {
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

int JitResolveConst(void *ctx, int cpIndex, unsigned long *value) {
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
	// a class that is loaded
	if((c = JitConstPool(ctx, cpIndex, CONSTPOOL_TYPE_CLASS)) != NULL &&
	   ((struct ConstPoolClassContent *)c)->classHandle) {
		value[0] = (unsigned long)((struct ConstPoolClassContent *)c)->classHandle;
		return 1;
	}
	return 0;
}

/* The entry of a class, for JitCastStub */
unsigned long JitResolveClass(void *ctx, int cpIndex) {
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
int JitResolveCall(void *ctx, int cpIndex, struct JitCall *call) {
	struct ConstPoolRefContent *ref = JitConstPool(ctx, cpIndex, CONSTPOOL_TYPE_METHODREF);
	struct ConstPoolNameAndTypeContent *nt;
	char *p;

	if(!ref) ref = JitConstPool(ctx, cpIndex, CONSTPOOL_TYPE_INTERFACEMETHODREF);
#ifdef JAMIGA_JDK17
	if(!ref) ref = JitConstPool(ctx, cpIndex, CONSTPOOL_TYPE_INVOKEDYNAMIC);
#endif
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
	call->type = *p;
	call->result = (*p == 'V') ? 0 : (*p == 'J' || *p == 'D') ? 2 : 1;
	return 1;
}

/* Is every object that the call can have one of the class of the method or
   of a subclass that cannot have its own? */
int JitOnlyMethod(void *ctx, struct ConstPoolRefContent *ref, struct MethodInfo *m) {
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
int JitResolveInline(void *ctx, int op, int cpIndex, struct JitInline *in) {
	struct ConstPoolRefContent *ref = JitConstPool(ctx, cpIndex, CONSTPOOL_TYPE_METHODREF);
	struct MethodInfo *m;
	struct ClassInfo *cl;

	if(!ref) ref = JitConstPool(ctx, cpIndex, CONSTPOOL_TYPE_INTERFACEMETHODREF);
	if(!ref) return 0;
	in->guard = 0;
#ifdef JAMIGA_JDK17
	if(op != 0xB7 && !ref->reference && ref->specialMethod) return 0;	// (java17/invoke.c)
#endif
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

/*
 * The buffer that methods are translated in. It is kept for the next one,
 * because translations come in rows and AllocVec() of so much memory took
 * a tenth of their time; only one for a very long method is given back.
 */
#define JIT_BUFFER_MIN	(16 * 1024)
static unsigned char *jitBuffer = NULL;
long jitBufferSize = 0;

unsigned char *JitGetBuffer(long size) {
	if(size > jitBufferSize) {
		if(jitBuffer) FreeVec(jitBuffer);
		if(size < JIT_BUFFER_MIN) size = JIT_BUFFER_MIN;
		jitBuffer = AllocVec(size, MEMF_ANY);
		jitBufferSize = jitBuffer ? size : 0;
	}
	return jitBuffer;
}

void JitFreeBuffer(void) {
	if(jitBuffer) FreeVec(jitBuffer);
	jitBuffer = NULL;
	jitBufferSize = 0;
}

#endif
