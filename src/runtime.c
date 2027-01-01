/*
 * File:    src/runtime.c
 * Project: JAmiga
 *
 * ATTENTION!!! PART OF THIS CODE IS TAKEN FROM THE JAMVM PROJECT
 * (http://sourceforge.net/projects/jamvm) AND ARE COPYRIGHT (C) BY
 * ROBERT LOUGHER. THE PARTS INVOLVED ARE MARKED SEPARATELY BELOW!
 *
 * Copyright (C) 2003-2004 Peter Werno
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
 * This file implements the java bytecode interpreter and the caller to
 * the natively implemented methods.
 */


#include <string.h>
#include "config.h"
#include "runtime.h"
#include "vmprof.h"
#include "jnienv.h"
#include "class.h"
#include "gc.h"
#include "locking.h"
#include "monitor.h"
#include "interpreter.h"
#include "libs.h"
#include "jit.h"

#if (JA_PROCESSOR == JA_M68000) || (JA_PROCESSOR == JA_M68020) || (JA_PROCESSOR == JA_M68040) || (JA_PROCESSOR == JA_M68060)
#define CALL_JNI_FUNCTION
unsigned long long CallJNIFunction(JNIEnv *env, jclass clazz, unsigned long *args, long size, void *function);
#endif

/* What the calls of a native method need to know about it, once */
static void PrepareNativeMethod(struct MethodInfo *method, void *address) {
	const char *p = method->type;

	method->nativeArgs = 4 * (method->parameterCount + ((method->flags & METHOD_FLAG_STATIC) ? 0 : 1));
	while(*p && *p != ')') p++;
	if(*p) p++;
	switch(*p) {
		case 'Z': method->nativeResult = NATIVE_RESULT_BOOLEAN; break;
		case 'B': method->nativeResult = NATIVE_RESULT_BYTE; break;
		case 'C': method->nativeResult = NATIVE_RESULT_CHAR; break;
		case 'S': method->nativeResult = NATIVE_RESULT_SHORT; break;
		default: method->nativeResult = NATIVE_RESULT_PLAIN; break;
	}
#ifdef JAMIGA_JIT
	JitNativeMethod(method, address);
#endif
}

/**
 * Notes how far the C stack of a new thread may fill up before the JIT's
 * code leaves its calls to the interpreter, and before RunMethod() throws a
 * StackOverflowError. thrd->systemTask must be set.
 */
void SetThreadStack(struct VMThread *thrd) {
	thrd->nativeStackLimit = NULL;
	thrd->internalStackBottom = NULL;
#if (JA_TARGETOS == JA_CLASSIC) || (JA_TARGETOS == JA_AROS) || defined(JA_NATIVE_PPC)
	{
		struct Task *task = thrd->systemTask;
		char here;
		char *lower = task ? JaStackLower(task) : NULL;
		// (else the stack is not the one of the task)
		if(lower && lower < &here) {
			thrd->nativeStackLimit = lower + VMTHREAD_STACK_RESERVE;
			thrd->internalStackBottom = lower + VMTHREAD_STACK_MINIMUM;
#if defined(JAMIGA_JDK17) && defined(__MORPHOS__)
			// A program that has ended may have left its code here. QEMU
			// slows down every write into a page with code that it once
			// ran, until all of that code is overwritten (drawing took up
			// to ten times as long). Memory with code is not separate here
			if(JaStackUpper(task) > &here && &here - lower > 8192) memset(lower + 4096, 0, &here - lower - 4096 - 1024);
#endif
		}
	}
#endif
#ifdef __HAVE_68881__
	// Results are rounded to double, as Java and the JIT want it
	__asm__ volatile("fmove.l #0x80,%fpcr");
#endif
}

/**
 * This method actually runs a method either interpreted or natively and
 * will also support JIT compiled methods. This function will NOT return
 * the result as a return value, but will place the result in the stack
 * of the frame. Additionally, it requires that all the PARAMETERS to the
 * method have already been placed in the frames locals variables!
 *
 * @param env (JNIEnv *) the environment
 * @param method (struct MethodInfo *) the method to run
 * @param frame (struct MethodFrame *) the frame that the method runs in
 */
void RunMethod(JNIEnv *env, struct MethodInfo *method, struct MethodFrame *frame) {
	JavaVM *vm = (JavaVM *)(*env)->reserved0;
	HEAPHANDLE syncHdl = NULL;
	struct ClassInfo *clInfo;
	int nativeFlags;
        struct MethodFrame *prev = frame->prev;
	void (*nativeJAmigaMethod)(JNIEnv *env, struct MethodFrame *frame);
	struct VMThread *thrd = (struct VMThread *)(*env)->reserved1;

	// C functions and Java methods calling each other fill up the C stack
	if((char *)&prev < (char *)thrd->internalStackBottom) {
		void *bottom = thrd->internalStackBottom;

		// making the exception runs its constructor
		thrd->internalStackBottom = NULL;
		RaiseException(env, "java/lang/StackOverflowError", NULL);
		thrd->internalStackBottom = bottom;
		return;
	}

	// Check, if we need to synchronize
	if(method->flags & METHOD_FLAG_SYNCHRONIZED) {
		if(method->flags & METHOD_FLAG_STATIC)
			syncHdl = method->clazz;
		else
			syncHdl = (HEAPHANDLE)frame->locals[0];

		if(!syncHdl) return;		// COME BACK !!!! and throw some exception here
		ObjectLock(env, syncHdl);
	}

        frame->prev = NULL;
	if(method->flags & METHOD_FLAG_NATIVE) {
		unsigned long profStart = vmProfNatives ? VmProfTicks() : 0;
		// Obtain native method address on first run
		if(!method->address) {
			clInfo = GetHeapAddress(*vm, method->clazz);
			if(clInfo) {
				// Set the calling convention before the address: another
				// thread takes a non-NULL address as "ready to call"
				void *address = FindNativeMethod(vm, clInfo->className, method->name, method->type, &nativeFlags);
				if(nativeFlags) method->flags |= METHOD_FLAG_NATIVEJAMIGA;
				if(address) PrepareNativeMethod(method, address);
				method->address = address;
			}

			// If still null, raise exception here
			if(!method->address) {
JA_DEBUGTRACE("runtime.exception.1\n");
				RaiseException(env, "java/lang/UnsatisfiedLinkError", NULL);
//                                printf("Native method not found: %s %s%s\n", clInfo->className, method->name, method->type);
                                frame->prev = prev;
                                if(syncHdl) ObjectUnlock(env, syncHdl);
				return;
			}
		}

		// Run native function
		if(method->flags & METHOD_FLAG_NATIVEJAMIGA) {
			// Use the "easy calling convention" of JAmiga
//                        printf("Calling native method %s%s frame: %x, stackpointer: %i\n", method->name, method->type, (int)frame, frame->stackPointer);
//                        Delay(100);

			nativeJAmigaMethod = method->address;
                        frame->flags = METHODFRAME_FLAG_RETURN;
			nativeJAmigaMethod(env, frame);
//                        printf("Returned. Frame: %x, stackpointer: %i\n", (int)frame, frame->stackPointer);
		}
		else {
			// Use the mad JNI calling convention
			jclass clazz = (method->flags & METHOD_FLAG_STATIC) ? (jclass)method->clazz : NULL;
			unsigned long *result = &frame->stack[frame->stackPointer];
#ifdef CALL_JNI_FUNCTION
			unsigned long long value = CallJNIFunction(env, clazz, frame->locals, method->nativeArgs, method->address);

			if(method->returnType == 2)
				*(unsigned long long *)result = value;
			else if(method->returnType == 1) {
				// one register: D0
				unsigned long d0 = (unsigned long)(value >> 32);
				switch(method->nativeResult) {
					case NATIVE_RESULT_BOOLEAN: d0 &= 0xFF; break;
					case NATIVE_RESULT_BYTE: d0 = (long)(signed char)d0; break;
					case NATIVE_RESULT_CHAR: d0 &= 0xFFFF; break;
					case NATIVE_RESULT_SHORT: d0 = (long)(short)d0; break;
				}
				*result = d0;
			}
			frame->stackPointer += method->returnType;
#else
			CallJNIMethod(env, clazz, method->type, frame->locals, result, method->address, method->extraArgs, &frame->stackPointer);
#endif
		}
		if(vmProfNatives) {
			clInfo = GetHeapAddress(*vm, method->clazz);
			VmProfNativeDone(method, clInfo ? (char *)clInfo->className : "?", profStart);
		}
	}
	else {
		// Run interpreted
		InterpretMethod(env, method, frame);
	}

        frame->prev = prev;
	// Finally, if synchronized, release lock
	if(syncHdl) ObjectUnlock(env, syncHdl);
}

/* The method with this name and type that the class itself has, or NULL */
static struct MethodInfo *OwnMethod(struct ClassInfo *clInfo, struct MethodInfo *nameAndType, int id) {
	int i, lo = 0, hi = clInfo->methodCount - 1, mid;

	if((id >= 0) && (clInfo->status & CLASS_STATUS_NUMBERED)) {
		// numbered classes keep their methods sorted by entity ID
		while(lo <= hi) {
			mid = (lo + hi) >> 1;
			if(clInfo->methods[mid].entityID == id) return &(clInfo->methods[mid]);
			if(clInfo->methods[mid].entityID < id) lo = mid + 1;
			else hi = mid - 1;
		}
		return NULL;
	}
	for(i=0; i<clInfo->methodCount; i++) {
		if(!strcmp(clInfo->methods[i].name, nameAndType->name) && !strcmp(clInfo->methods[i].type, nameAndType->type))
			return &(clInfo->methods[i]);
	}
	return NULL;
}

static int SamePackage(struct ClassInfo *a, struct ClassInfo *b) {
	char *nameA = (char *)a->className, *nameB = (char *)b->className;
	char *endA = strrchr(nameA, '/'), *endB = strrchr(nameB, '/');
	int lengthA = endA ? endA - nameA : 0, lengthB = endB ? endB - nameB : 0;

	return a->loader == b->loader && lengthA == lengthB && !memcmp(nameA, nameB, lengthA);
}

/**
 * A method without "public", "protected" or "private" is overridden only by
 * methods of its own package. In another package a method with the same
 * name and type is a different one, and a private one always is.
 *
 * @param vm (JavaVM *) the VM
 * @param clazz (struct ClassInfo *) the class of the object
 * @param method (struct MethodInfo *) the method named in the call
 * @param found (struct MethodInfo *) what the object has under this name and
 *        type, or NULL
 * @return the method to execute (struct MethodInfo *)
 */
struct MethodInfo *PackageMethod(JavaVM *vm, struct ClassInfo *clazz, struct MethodInfo *method, struct MethodInfo *found) {
	struct ClassInfo *top, *below, *super;
	struct MethodInfo *own;
	int id;

	if(!found || found == method || (method->flags & (METHOD_FLAG_PUBLIC | METHOD_FLAG_PROTECTED | METHOD_FLAG_PRIVATE | METHOD_FLAG_STATIC))) return found;
	top = (struct ClassInfo *)GetHeapAddress(*vm, method->clazz);
	if(!(found->flags & (METHOD_FLAG_PRIVATE | METHOD_FLAG_STATIC)) &&
			SamePackage(top, (struct ClassInfo *)GetHeapAddress(*vm, found->clazz))) return found;

	// From the class of the method down to the one of the object: a class
	// of the same package may have made the method public
	id = (top->status & CLASS_STATUS_NUMBERED) ? method->entityID : -1;
	found = method;
	while(top != clazz) {
		for(below = clazz; ; below = super) {
			super = below->superClass ? (struct ClassInfo *)GetHeapAddress(*vm, below->superClass) : NULL;
			if(!super) return found;
			if(super == top) break;
		}
		top = below;
		own = OwnMethod(top, method, id);
		if(own && !(own->flags & (METHOD_FLAG_PRIVATE | METHOD_FLAG_STATIC)) &&
				((found->flags & (METHOD_FLAG_PUBLIC | METHOD_FLAG_PROTECTED)) ||
				SamePackage(top, (struct ClassInfo *)GetHeapAddress(*vm, found->clazz)))) found = own;
	}
	return found;
}

/**
 * This method finds a virtual method's actual representation in an
 * object.
 *
 * @param env (JNIEnv *) the environment
 * @param nameAndType (struct MethodInfo *) the method's description
 * @param obj (HEAPHANDLE) the object that the method should be found in
 * @return the method to execute (struct MethodInfo *)
 */
struct MethodInfo *FindVirtualMethod(JNIEnv *env, struct MethodInfo *nameAndType, HEAPHANDLE obj) {
	JavaVM *vm = (JavaVM *)(*env)->reserved0;
	struct ObjectInfo *objInf = (struct ObjectInfo *)GetHeapAddress(*vm, obj);
	struct ClassInfo *clInfo, *objClass;
	struct ClassInfo *ntClass = (struct ClassInfo *)GetHeapAddress(*vm, nameAndType->clazz);
	struct MethodInfo *found;
	int id = -1;

	if(!objInf) return NULL;
	if(nameAndType->flags & METHOD_FLAG_PRIVATE) return nameAndType;	// nothing overrides it
	// Same entity ID = same name and type (see NumberEntity). Only classes
	// that are completely loaded have their methods numbered; for the
	// others compare the strings.
	if(ntClass && (ntClass->status & CLASS_STATUS_NUMBERED)) id = nameAndType->entityID;
	objClass = clInfo = (struct ClassInfo *)GetHeapAddress(*vm, objInf->clazz);
	while(clInfo) {
		found = OwnMethod(clInfo, nameAndType, id);
		if(found) return PackageMethod(vm, objClass, nameAndType, found);
		if(clInfo->superClass)
			clInfo = (struct ClassInfo *)GetHeapAddress(*vm, clInfo->superClass);
		else
			clInfo = NULL;
	}

	return id >= 0 ? FindDefaultMethod(vm, objClass, id, NULL) : NULL;
}

/**
 * This method creates a new method frame for a method and makes it the
 * thread's current frame.
 *
 * Frames come from the thread's frame area, right behind the current frame:
 * calls return in the reverse order, so that is a stack. When the area is
 * full (deep recursion), frames are heap blocks as they always were; such
 * a frame remembers where the area ends (end) for the frames behind it.
 *
 * @param env (JNIEnv *) the environment
 * @param methodInfo (struct MethodInfo *) the method descriptor
 * @return the new frame (struct MethodFrame *)
 */
struct MethodFrame *CreateNewFrame(JNIEnv *env, struct MethodInfo *methodInfo) {
    JavaVM *vm = (JavaVM *)(*env)->reserved0;
    struct VMThread *thrd = (struct VMThread *)(*env)->reserved1;
    // Native methods have no maxLocals/maxStack: their arguments and result
    // use the 10 spare slots. Byte code needs only a small reserve (the
    // interpreter's overflow check runs after a push).
    int pad = (methodInfo->flags & METHOD_FLAG_NATIVE) ? 10 : 2;
    int slots = methodInfo->maxStack + methodInfo->maxLocals + 2 * pad;
#ifdef JAMIGA_JIT
    // Not cleared and not part of the stack: native code keeps values of
    // inlined methods there
    int inlined = (methodInfo->flags & METHOD_FLAG_NATIVE) ? 0 : JIT_INLINE_SLOTS;
#else
    int inlined = 0;
#endif
    int size = sizeof(struct MethodFrame) + (slots + inlined) * 4;
    struct MethodFrame *current = thrd->currentFrame;
    char *top = current ? current->end : thrd->frameFloor;
    HEAPHANDLE h = NULL;
    struct MethodFrame *retVal;
    int i;

    if(vmProfMethods) MethodProfile(methodInfo)->calls++;

    if(top && thrd->frameLimit - top >= size) {
        retVal = (struct MethodFrame *)top;
        top += size;
    }
    else {
        if(thrd->heapFrames >= VMTHREAD_MAX_FRAMES) return NULL;
        // Reuse a released heap frame of this thread if one is big enough
        for(i = thrd->frameCacheCount - 1; i >= 0; i--) {
            struct MethodFrame *f = thrd->frameCache[i];
            if(((struct JavaHeapEntry *)f->ownHandle)->size >= size) {
                h = f->ownHandle;
                thrd->frameCache[i] = thrd->frameCache[--thrd->frameCacheCount];
                break;
            }
        }
        if(!h) h = RequestHeapMem(*vm, size, MEM_STATUS_LOCKED | MEM_STATUS_ALWAYSREACHED | MEM_STATUS_FRAME);
        if(!h) return NULL;
        retVal = (struct MethodFrame *)GetHeapAddress(*vm, h);
        if(!retVal) return NULL;
        thrd->heapFrames++;
    }

    retVal->ownHandle = h;
    retVal->runningMethod = methodInfo;
    retVal->prev = current;
    retVal->caller = current;
    retVal->end = top;
    retVal->flags = 0;
    retVal->pc = 0;
    retVal->stackPointer = 0;
    retVal->locals = (unsigned long *)((int)retVal + sizeof(struct MethodFrame));
    retVal->stack = retVal->locals + methodInfo->maxLocals + pad;

    // locals and stack are contiguous. A plain loop: gcc would turn
    // "for(...) p[i] = 0" into a memset call, which costs more than the
    // clearing itself for the few longs of a frame
    {
        unsigned long *p = retVal->locals;
        while(slots-- > 0) {
            *p++ = 0;
#if defined(__mc68000__)
            __asm__ __volatile__("" : "+a"(p));
#else
            __asm__ __volatile__("" : "+r"(p));
#endif
        }
    }

    // Sizes last: the GC scans locals and stack of every heap frame
    retVal->localSize = methodInfo->maxLocals + pad;
    retVal->stackSize = methodInfo->maxStack + pad;

    thrd->currentFrame = retVal;
    return retVal;
}

/**
 * This method removes a frame again; its caller becomes the current frame.
 *
 * @param env (JNIEnv *) the environment
 * @param frame (struct MethodFrame *) the frame to remove
 */
void RemoveFrame(JNIEnv *env, struct MethodFrame *frame) {
    JavaVM *vm = (JavaVM *)(*env)->reserved0;
    struct VMThread *thrd = (struct VMThread *)(*env)->reserved1;

    thrd->currentFrame = frame->prev;
    if(!frame->ownHandle) return;           // in the frame area
    thrd->heapFrames--;

    if(thrd->frameCacheCount < VMTHREAD_FRAME_CACHE) {
        // The GC must not see old references in a cached frame
        frame->localSize = 0;
        frame->stackSize = 0;
        thrd->frameCache[thrd->frameCacheCount++] = frame;
    }
    else {
        ReleaseHeapMem(*vm, frame->ownHandle);
    }
}

/**
 * Allocates the frame area of a new thread. Without memory for it all
 * frames come from the heap.
 */
void InitFrameArea(JavaVM *vm, struct VMThread *thrd) {
    HEAPHANDLE h = RequestHeapMem(*vm, VMTHREAD_FRAME_AREA, MEM_STATUS_LOCKED | MEM_STATUS_ALWAYSREACHED);
    char *area = h ? (char *)GetHeapAddress(*vm, h) : NULL;

    thrd->heapFrames = 0;
    thrd->frameAreaHandle = h;
    thrd->frameFloor = area;
    thrd->frameLimit = area ? area + VMTHREAD_FRAME_AREA - VMTHREAD_FRAME_ROOM : NULL;
    thrd->frameArea = area;                 // last: the GC scans from here
}

/**
 * Releases the frame area and the heap frames a thread kept for reuse
 * (when the thread ends)
 *
 * @param env (JNIEnv *) the environment of the thread
 */
void FreeFrameCache(JNIEnv *env) {
    JavaVM *vm = (JavaVM *)(*env)->reserved0;
    struct VMThread *thrd = (struct VMThread *)(*env)->reserved1;
    HEAPHANDLE h = thrd->frameAreaHandle;

    while(thrd->frameCacheCount > 0) {
        ReleaseHeapMem(*vm, thrd->frameCache[--thrd->frameCacheCount]->ownHandle);
    }
    thrd->currentFrame = NULL;
    thrd->frameArea = thrd->frameFloor = thrd->frameLimit = NULL;
    thrd->frameAreaHandle = NULL;
    if(h) ReleaseHeapMem(*vm, h);           // waits for a running GC
}

/*****************************************************************
 *
 * JJJJJ N   N III  CCCC  AAA  L     L
 *     J NN  N  I  C     A   A L     L
 *     J N N N  I  C     AAAAA L     L
 * J   J N  NN  I  C     A   A L     L
 *  JJJ  N   N III  CCCC A   A LLLLL LLLLL
 *
 ****************************************************************/

/*
 * The following code will implement a mechanism to call the
 * "real" JNI Methods. This must be done depending on the
 * processor and in some cases even the operating system.
 */

#if (JA_PROCESSOR == JA_M68000) || (JA_PROCESSOR == JA_M68020) || (JA_PROCESSOR == JA_M68040) || (JA_PROCESSOR == JA_M68060)
/* unsigned long long CallJNIFunction(JNIEnv *env, jclass clazz, unsigned long *args, long size, void *function)
 *
 * Calls a C function that follows JNI: env, the class (of a static method,
 * else NULL) and "size" bytes of arguments go onto the stack. The arguments
 * have the same order and the same size there as in the frame, so nobody
 * needs to know their types. Returns D0 and D1 as they are.
 */
asm (
    "   .text                   ;\n"
    "   .even                   ;\n"
    "_CallJNIFunction:          ;\n"
    "   move.l a2,-(sp)         ;\n"
    "   move.l sp,a2            ;\n"
    "   move.l 16(a2),a0        ;\n"
    "   move.l 20(a2),d0        ;\n"
    "   add.l  d0,a0            ;\n"
    "   lsr.l  #2,d0            ;\n"
    "   bra    CJNIFnext        ;\n"
    "CJNIFpush:                 ;\n"
    "   move.l -(a0),-(sp)      ;\n"
    "CJNIFnext:                 ;\n"
    "   dbra   d0,CJNIFpush     ;\n"
    "   move.l 12(a2),d0        ;\n"
    "   beq    CJNIFcall        ;\n"
    "   move.l d0,-(sp)         ;\n"
    "CJNIFcall:                 ;\n"
    "   move.l 8(a2),-(sp)      ;\n"
    "   move.l 24(a2),a0        ;\n"
    "   jsr    (a0)             ;\n"
    "   move.l a2,sp            ;\n"
    "   move.l (sp)+,a2         ;\n"
    "   rts                     ;\n"
);

#elif (JA_PROCESSOR == JA_PPC) || (JA_PROCESSOR == JA_PPC_ALTIVEC)

#ifdef JA_NATIVE_PPC

/* ppc/call.S */
void JaCallNative(void *function, unsigned long *gpr, double *fpr, unsigned long *stack, long words, void *results);

/*
 * Calls a C function that follows JNI: env, the class (of a static method,
 * else NULL) and the arguments, as the System V ABI for the PowerPC wants
 * them. Longs, references and smaller numbers go into r3 to r10, a jlong into
 * two of them that begin with an odd one; float and double into f1 to f8.
 * What does not fit is on the stack, jlong and double at a multiple of 8.
 *
 * @param sig (char *) the type of the method, "(I)V"
 * @param args (unsigned long *) the arguments as in the frame
 * @param stack (unsigned long *) gets the result
 * @param extraArgs (int) not used
 * @param stackPointer (int *) grows by the size of the result
 */
void CallJNIMethod(JNIEnv *env, jclass clazz, char *sig, unsigned long *args, unsigned long *stack, void *funcPtr, int extraArgs, int *stackPointer) {
	unsigned long gpr[8];
	double fpr[8];
	// (a method has at most 255 longs; most have none on the stack)
	union { double align; unsigned long l[260]; } more;
	struct { unsigned long r[2]; double f; } result;
	union { float f; unsigned long l; } value;
	int g = 0, f = 0, m = 0;
	const char *p = sig + 1;

	gpr[g++] = (unsigned long)env;
	gpr[g++] = clazz ? (unsigned long)clazz : *args++;
	for(; *p != ')'; p++) {
		if(*p == 'D' || *p == 'F') {
			if(f < 8) {
				if(*p == 'D') fpr[f] = *(double *)args;
				else fpr[f] = *(float *)args;
				f++;
			}
			else {
				if(*p == 'D') {
					m = (m + 1) & ~1;
					more.l[m++] = args[0];
					more.l[m++] = args[1];
				}
				else more.l[m++] = args[0];
			}
			args += *p == 'D' ? 2 : 1;
			continue;
		}
		if(*p == 'J') {
			// r3 is gpr[0]: r5 and r6, r7 and r8, r9 and r10
			g = (g + 1) & ~1;
			if(g < 8) {
				gpr[g++] = args[0];
				gpr[g++] = args[1];
			}
			else {
				m = (m + 1) & ~1;
				more.l[m++] = args[0];
				more.l[m++] = args[1];
			}
			args += 2;
			continue;
		}
		while(*p == '[') p++;
		if(*p == 'L') while(*p != ';') p++;
		if(g < 8) gpr[g++] = *args++;
		else more.l[m++] = *args++;
	}

	JaCallNative(funcPtr, gpr, fpr, more.l, m, &result);

	switch(p[1]) {
		case 'V':
			return;
		case 'J':
			stack[0] = result.r[0];
			stack[1] = result.r[1];
			*stackPointer += 2;
			return;
		case 'D':
			*(double *)stack = result.f;
			*stackPointer += 2;
			return;
		case 'F':
			value.f = result.f;
			stack[0] = value.l;
			break;
		case 'Z': stack[0] = result.r[0] & 0xFF; break;
		case 'B': stack[0] = (long)(signed char)result.r[0]; break;
		case 'C': stack[0] = result.r[0] & 0xFFFF; break;
		case 'S': stack[0] = (long)(short)result.r[0]; break;
		default: stack[0] = result.r[0];
	}
	*stackPointer += 1;
}

#elif (JA_TARGETOS == JA_MACOSX)
#elif (JA_TARGETOS == JA_LINUX)
#endif

#elif (JA_PROCESSOR == JA_INTEL)

#endif
