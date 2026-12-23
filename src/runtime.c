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
#include "interpreter.h"
#include "libs.h"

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
	struct ObjectInfo *syncObj = NULL;
	struct ClassInfo *clInfo;
	int nativeFlags;
        struct MethodFrame *prev = frame->prev;
	void (*nativeJAmigaMethod)(JNIEnv *env, struct MethodFrame *frame);

	// Check, if we need to synchronize
	if(method->flags & METHOD_FLAG_SYNCHRONIZED) {
		if(method->flags & METHOD_FLAG_STATIC)
			syncHdl = method->clazz;
		else
			syncHdl = (HEAPHANDLE)frame->locals[0];

		if(!syncHdl) return;		// COME BACK !!!! and throw some exception here
		syncObj = (struct ObjectInfo *)LockHeapMem(*vm, syncHdl);
		JAmigaLock(&(syncObj->lock));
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
				method->address = address;
			}

			// If still null, raise exception here
			if(!method->address) {
JA_DEBUGTRACE("runtime.exception.1\n");
				RaiseException(env, "java/lang/UnsatisfiedLinkError", NULL);
//                                printf("Native method not found: %s %s%s\n", clInfo->className, method->name, method->type);
                                frame->prev = prev;
                                if(syncObj) {
                                    JAmigaUnlock(&(syncObj->lock));
                                    UnlockHeapMem(*vm, syncHdl);
                                }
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
			if(method->flags & METHOD_FLAG_STATIC) {
                            CallJNIMethod(env, method->clazz, method->type, frame->locals, &frame->stack[frame->stackPointer], method->address, method->extraArgs, &frame->stackPointer);
			}
			else {
			    CallJNIMethod(env, NULL, method->type, frame->locals, &frame->stack[frame->stackPointer], method->address, method->extraArgs, &frame->stackPointer);
			}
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
	if(syncObj) {
		JAmigaUnlock(&(syncObj->lock));
		UnlockHeapMem(*vm, syncHdl);
	}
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
extern int debug;
struct MethodInfo *FindVirtualMethod(JNIEnv *env, struct MethodInfo *nameAndType, HEAPHANDLE obj) {
	JavaVM *vm = (JavaVM *)(*env)->reserved0;
	struct ObjectInfo *objInf = (struct ObjectInfo *)GetHeapAddress(*vm, obj);
	struct ClassInfo *clInfo;
	struct ClassInfo *ntClass = (struct ClassInfo *)GetHeapAddress(*vm, nameAndType->clazz);
	int i, id = -1;

	if(!objInf) return NULL;
	// Same entity ID = same name and type (see NumberEntity). Only classes
	// that are completely loaded have their methods numbered; for the
	// others compare the strings.
	if(ntClass && (ntClass->status & CLASS_STATUS_NUMBERED)) id = nameAndType->entityID;
	clInfo = (struct ClassInfo *)GetHeapAddress(*vm, objInf->clazz);
	while(clInfo) {
		if((id >= 0) && (clInfo->status & CLASS_STATUS_NUMBERED)) {
			// numbered classes keep their methods sorted by entity ID
			int lo = 0, hi = clInfo->methodCount - 1;
			while(lo <= hi) {
				int mid = (lo + hi) >> 1;
				int mid_id = clInfo->methods[mid].entityID;
				if(mid_id == id) return &(clInfo->methods[mid]);
				if(mid_id < id) lo = mid + 1;
				else hi = mid - 1;
			}
		}
		else {
			for(i=0; i<clInfo->methodCount; i++) {
				if(!strcmp(clInfo->methods[i].name, nameAndType->name) && !strcmp(clInfo->methods[i].type, nameAndType->type)) {
					return &(clInfo->methods[i]);
				}
			}
		}
		if(clInfo->superClass)
			clInfo = (struct ClassInfo *)GetHeapAddress(*vm, clInfo->superClass);
		else
			clInfo = NULL;
	}

	return NULL;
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
    int size = sizeof(struct MethodFrame) + slots * 4;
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
            __asm__ __volatile__("" : "+a"(p));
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
    thrd->frameLimit = area ? area + VMTHREAD_FRAME_AREA : NULL;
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
/**
 * Call a real JNI Method on Classic Motorola 68K processors
 *
 */
//void CallJNIMethod(JNIEnv *env, jclass clazz, char *sig, unsigned long *args, unsigned long *stack, void *funcPtr, int extraArgs);

/* PARAMTERS:
 * 36(A5) -> stackPointer
 * 32(A5) -> extraArgs (not used)
 * 28(A5) -> funcPtr
 * 24(A5) -> stack
 * 20(A5) -> args
 * 16(A5) -> signature
 * 12(A5) -> clazz
 *  8(A5) -> env
 */
asm (
    "_CallJNIMethod:     ;\n"
    "   LINK A5, #-32       ;\n"
    "   MOVE.L D1, -4(A5)   ;\n"
    "   MOVE.L A1, -8(A5)   ;\n"
    "   MOVE.L A2, -12(A5)  ;\n"    // save A2 which will later contain function pointer
    "   MOVE.L D7, -16(A5)  ;\n"
    "   MOVE.L D6, -20(A5)  ;\n"
    "   MOVE.L A3, -24(A5)  ;\n"

    // Count number of parameters
    "   MOVE.L 16(A5), A2   ;\n"
    "   MOVE.L #0, D1       ;\n"
    "   ADDA #1, A2         ;\n"    // skip opening brackets
    "CJNIMnext:         ;\n"
    "   MOVE.B (A2)+, D0    ;\n"
    "   CMPI.B #')', D0     ;\n"
    "   BEQ CJNIMcallmethod ;\n"
    "   CMPI.B #'D', D0     ;\n"
    "   BNE CJNIMnotdouble  ;\n"
    "   ADDI #2, D1         ;\n"
    "   JMP CJNIMnext       ;\n"
    "CJNIMnotdouble:    ;\n"
    "   CMPI.B #'J', D0     ;\n"
    "   BNE CJNIMnotlong    ;\n"
    "   ADDI #2, D1         ;\n"
    "   JMP CJNIMnext       ;\n"
    "CJNIMnotlong:      ;\n"
    "   ADDI #1, D1         ;\n"
    "CJNIMlooparray:    ;\n"
    "   CMPI.B #'[', D0     ;\n"
    "   BNE CJNIMloopclass  ;\n"
    "   MOVE.B (A2)+, D0    ;\n"
    "   JMP CJNIMlooparray  ;\n"
    "CJNIMloopclass:    ;\n"
    "   CMPI.B #'L', D0     ;\n"
    "   BNE CJNIMnext       ;\n"
    "CJNIMloopclassend: ;\n"
    "   MOVE.B (A2)+, D0    ;\n"
    "   CMPI.B #';', D0     ;\n"
    "   BNE CJNIMloopclassend   ;\n"
    "   JMP CJNIMnext       ;\n"
    // now the parameters are counted, so push them on the stack and call method
    "CJNIMcallmethod:   ;\n"
    "   MOVE.L 20(A5), A3   ;\n"
    "   MOVE.L D1, D0       ;\n"
    "   MOVE.L A7, A1		    ;\n"
    "   ROL #2, D0          ;\n"
    "   MOVE.L 12(A5), D7   ;\n"
    "   CMPI.L #0, D7       ;\n"
    "   BEQ CJNIMstaticnoobj;\n"
    "   ADDI #4, D0			    ;\n"
    "CJNIMstaticnoobj:      ;\n"
    "   SUBA D0, A1         ;\n"
    "   MOVE.L A1, A7       ;\n"
    "   MOVE.L 16(A5), A2   ;\n"
    "   MOVE.L #0, D1       ;\n"
    "   ADDA #1, A2         ;\n"
    "   CMPI.L #0, D7       ;\n"
    "   BNE CJNIMstaticnoobj2;\n"
    "   MOVE.L (A3)+, D6    ;\n"
    "   MOVE.L D6, (A1)+    ;\n"
    "CJNIMstaticnoobj2:     ;\n"
    "   MOVE.L #0, D7       ;\n"
    "CJNIMnextpush:         ;\n"
    "   MOVE.B (A2)+, D0    ;\n"
    "   CMPI.B #')', D0     ;\n"
    "   BEQ CJNIMcall       ;\n"
    "   CMPI.B #'D', D0     ;\n"
    "   BNE CJNIMnotdblpush ;\n"
    // When it gets here, push a double value (reversed)
    "CJNIMpush64:           ;\n"
    "   MOVE.L (A3)+, D6    ;\n"
    "   MOVE.L D6, (A1)    ;\n"
    "   MOVE.L (A3)+, D6    ;\n"
    "   MOVE.L D6, 4(A1)     ;\n"
    "   ADDA #8, A1         ;\n"
    "   JMP CJNIMnextpush   ;\n"
    "CJNIMnotdblpush:       ;\n"
    "   CMPI.B #'J', D0     ;\n"
    "   BEQ CJNIMpush64     ;\n"
    // When it gets here, push a single value
    "   MOVE.L (A3)+, D6    ;\n"
    "   MOVE.L D6, (A1)+    ;\n"
    // Eventually check for arrays and objects
    "CJNIMlooparrpush:      ;\n"
    "   CMPI.B #'[', D0     ;\n"
    "   BNE CJNIMlooparrcls ;\n"
    "   MOVE.B (A2)+, D0    ;\n"
    "   JMP CJNIMlooparrpush;\n"
    "CJNIMlooparrcls:       ;\n"
    "   CMPI.B #'L', D0     ;\n"
    "   BNE CJNIMnextpush   ;\n"
    "CJNIMlooparrclsend:    ;\n"
    "   MOVE.B (A2)+, D0    ;\n"
    "   CMPI.B #';', D0     ;\n"
    "   BNE CJNIMlooparrclsend;\n"
    "   JMP CJNIMnextpush   ;\n"
    // Here, the method is called (finally)
    "CJNIMcall:             ;\n"
    "   MOVE.L 12(A5), D0   ;\n"
    "   CMPI.L #0, D0       ;\n"
    "   BEQ CJNIMcallnostatic;\n"
    "   MOVE.L D0, -(A7)    ;\n"
    "CJNIMcallnostatic:     ;\n"
    "   MOVE.L 8(A5), D0   ;\n"
    "   MOVE.L D0, -(A7)    ;\n"
    "   MOVE.L 28(A5), A1   ;\n"
    "   JSR (A1)            ;\n"
    // Now make sure that return value is correctly put in stack.
    // A2 points to the return type character: read a byte. A long read
    // compared the wrong character, and on a 68000 it is an address error
    // whenever A2 is odd.
    "   MOVE.B (A2), D6     ;\n"
    "   CMPI.B #'V', D6     ;\n"
    "   BEQ CJNIMreturn     ;\n"
    "   CMPI.B #'D', D6     ;\n"
    "   BEQ CJNIMres64      ;\n"
    "   CMPI.B #'J', D6     ;\n"
    "   BEQ CJNIMres64      ;\n"
    // C functions returning jboolean/jbyte/jchar/jshort leave the upper
    // bits of D0 undefined: extend to the 32 bit Java stack slot
    "   CMPI.B #'Z', D6     ;\n"
    "   BEQ CJNIMzero8      ;\n"
    "   CMPI.B #'B', D6     ;\n"
    "   BEQ CJNIMsign8      ;\n"
    "   CMPI.B #'C', D6     ;\n"
    "   BEQ CJNIMzero16     ;\n"
    "   CMPI.B #'S', D6     ;\n"
    "   BNE CJNIMres32      ;\n"
    "   EXT.L D0            ;\n"
    "   JMP CJNIMres32      ;\n"
    "CJNIMsign8:            ;\n"
    "   EXT.W D0            ;\n"
    "   EXT.L D0            ;\n"
    "   JMP CJNIMres32      ;\n"
    "CJNIMzero8:            ;\n"
    "   ANDI.L #255, D0     ;\n"
    "   JMP CJNIMres32      ;\n"
    "CJNIMzero16:           ;\n"
    "   ANDI.L #65535, D0   ;\n"
    "CJNIMres32:            ;\n"
    "   MOVE.L 24(A5), A1   ;\n"
    "   MOVE.L D0, (A1)     ;\n"
    "   MOVE.L 36(A5), A1   ;\n"
    "   ADDI.L #1, (A1)       ;\n"
    "   JMP CJNIMreturn     ;\n"
    "CJNIMres64:            ;\n"
    "   MOVE.L 24(A5), A1   ;\n"
    "   MOVE.L D0, (A1)     ;\n"
    "   MOVE.L D1, 4(A1)    ;\n"
    "   MOVE.L 36(A5), A1   ;\n"
    "   ADDI.L #2, (A1)       ;\n"
    "CJNIMreturn:           ;\n"
    "   MOVE.L -4(A5), D1   ;\n"
    "   MOVE.L -8(A5), A1   ;\n"
    "   MOVE.L -12(A5), A2  ;\n"    // save A2 which will later contain function pointer
    "   MOVE.L -16(A5), D7  ;\n"
    "   MOVE.L -20(A5), D6  ;\n"
    "   MOVE.L -24(A5), A3  ;\n"
    "   UNLK A5             ;\n"
    "   RTS                 ;\n"
);

#elif (JA_PROCESSOR == JA_PPC) || (JA_PROCESSOR == JA_PPC_ALTIVEC)

#if (JA_TARGETOS == JA_MORPHOS) || (JA_TARGETOS == JA_AMIGAOS4)

/*
 * ATTENTION !!!!! The following assembly code is taken from the JamVM Project
 * (http://sourceforge.net/projects/jamvm) and is Copyright (C) by Robert Lougher.
 */

//void CallJNIMethod(JNIEnv *env, jclass clazz, char *sig, unsigned long *args, unsigned long *stack, void *funcPtr, int extraArgs, unsigned long *stackPointer)
asm(
    "CallJNIMethod:     ;\n"
        "stwu 1, -64(1) ;\n"
        "mflr 0         ;\n"
        "stw 0,68(1)    ;\n"
        "stw 14,60(1)   ;\n"
        "stw 15,56(1)   ;\n"
        "stw 16,52(1)   ;\n"
        "stw 17,48(1)   ;\n"
        "stw 18,44(1)   ;\n"
        "stw 19,40(1)   ;\n"
        "stw 20,36(1)   ;\n"

        // Set lr to function pointer for calling later
        "mtlr 8         ;\n"

        // Setup signature and stack pointers
        "mr 14,5        ;\n"
        "addi 15,6,-4   ;\n"

        // save pointer to first stack arg for return value
        "mr 16,7        ;\n"

        // save pointer to stack pointer, to increase according to return type
        "mr 20,10       ;\n"

        // If instance method set r4 to object pntr
        "cmpi 0,4,0     ;\n"
        "bne CJNIMstatic     ;\n"
        "lwzu 4,4(15)   ;\n"

        // Calc bytes for extra args, round up to 16 bytes
        // and adjust stack pointer
    "CJNIMstatic:        ;\n"
        "cmpi 0,6,0     ;\n"
        "beq CJNIMnone       ;\n"

        "addi 9,9,3     ;\n"
        "lwz 0,0(1)     ;\n"
        "rlwinm 9,9,2,0,27  ;\n"
        "neg 9,9        ;\n"
        "stwux 0,1,9    ;\n"
        "addi 12,1,4    ;\n"

    "CJNIMnone:          ;\n"
        "lis 17,CJNIMother0@ha   ;\n"
        "la 17,CJNIMother0@l(17) ;\n"
        "lis 18,CJNIMfloat0@ha   ;\n"
        "la 18,CJNIMfloat0@l(18) ;\n"
        "lis 19,CJNIMlong0@ha    ;\n"
        "la 19,CJNIMlong0@l(19)  ;\n"

    "CJNIMnext:          ;\n"
        "mtctr 17       ;\n"
        "lbzu 0,1(14)   ;\n"

        "cmpi 0,0,')'   ;\n"
        "cmpi 1,0,'D'   ;\n"
        "cmpi 5,0,'F'   ;\n"
        "cmpi 6,0,'J'   ;\n"

        "beq 0,CJNIMfinish   ;\n"
        "beq 1,CJNIMdo_double    ;\n"
        "beq 5,CJNIMdo_float ;\n"
        "beq 6,CJNIMdo_long  ;\n"

    "CJNIMskip_brackets: ;\n"
        "cmpi 0,0,'['   ;\n"
        "bne CJNIMout        ;\n"
        "lbzu 0,1(14)   ;\n"
        "beq CJNIMskip_brackets  ;\n"

    "CJNIMout:           ;\n"
        "cmpi 0,0,'L'   ;\n"
        "bne CJNIMout2       ;\n"

    "CJNIMskip_ref:      ;\n"
        "lbzu 0,1(14)   ;\n"
        "cmpi 0,0,';'   ;\n"
        "bne CJNIMskip_ref   ;\n"

    "CJNIMout2:          ;\n"
        "addi 17,17,8   ;\n"
        "addi 19,19,12  ;\n"
        "lwzu 0,4(15)   ;\n"
        "bctr           ;\n"

    "CJNIMdo_long:       ;\n"
        "mtctr 19       ;\n"
        "lwzu 0,4(15)   ;\n"
        "addi 17,17,16  ;\n"
        "addi 19,19,24  ;\n"
        "lwzu 11,4(15)  ;\n"
        "bctr           ;\n"

    "CJNIMdo_double:     ;\n"
        "mtctr 18       ;\n"
        "lfdu 0,4(15)   ;\n"
        "addi 18,18,8   ;\n"
        "addi 15,15,4   ;\n"
        "bctr           ;\n"

    "CJNIMdo_float:      ;\n"
        "mtctr 18       ;\n"
        "lfsu 0,4(15)   ;\n"
        "addi 18,18,8   ;\n"
        "bctr           ;\n"

    "CJNIMother0:        ;\n"
        "mr 5,0         ;\n"
        "b CJNIMnext         ;\n"
        "mr 6,0         ;\n"
        "b CJNIMnext         ;\n"
        "mr 7,0         ;\n"
        "b CJNIMnext         ;\n"
        "mr 8,0         ;\n"
        "b CJNIMnext         ;\n"
        "mr 9,0         ;\n"
        "b CJNIMnext         ;\n"
        "mr 10,0        ;\n"
        "b CJNIMnext         ;\n"

        "addi 17,17,-8  ;\n"
        "addi 19,19,-12 ;\n"
        "stwu 0,4(12)   ;\n"
        "b CJNIMnext         ;\n"

    "CJNIMlong0:         ;\n"
        "mr 5,0         ;\n"
        "mr 6,11        ;\n"
        "b CJNIMnext         ;\n"
        "addi 17,17,8   ;\n"
        "addi 19,19,12  ;\n"
        "nop            ;\n"
        "mr 7,0         ;\n"
        "mr 8,11        ;\n"
        "b CJNIMnext         ;\n"
        "addi 17,17,8   ;\n"
        "addi 19,19,12  ;\n"
        "nop            ;\n"
        "mr 9,0         ;\n"
        "mr 10,11       ;\n"
        "b CJNIMnext         ;\n"
        "addi 17,17,8   ;\n"
        "addi 19,19,12  ;\n"
        "nop            ;\n"

        "addi 17,17,-16 ;\n"
        "addi 19,19,-24 ;\n"
        "ori 12,12,4    ;\n"
        "stwu 0,4(12)   ;\n"
        "stwu 11,4(12)  ;\n"
        "b CJNIMnext         ;\n"

    "CJNIMfloat0:        ;\n"
        "fmr 1,0        ;\n"
        "b CJNIMnext         ;\n"
        "fmr 2,0        ;\n"
        "b CJNIMnext         ;\n"
        "fmr 3,0        ;\n"
        "b CJNIMnext         ;\n"
        "fmr 4,0        ;\n"
        "b CJNIMnext         ;\n"
        "fmr 5,0        ;\n"
        "b CJNIMnext         ;\n"
        "fmr 6,0        ;\n"
        "b CJNIMnext         ;\n"
        "fmr 7,0        ;\n"
        "b CJNIMnext         ;\n"
        "fmr 8,0        ;\n"
        "b CJNIMnext         ;\n"

        "addi 18,18,-8  ;\n"
        "cmpi 0,0,'F'   ;\n"
        "bne CJNIMstore_double   ;\n"
        "stfsu 0,4(12)  ;\n"
        "b CJNIMnext         ;\n"

    "CJNIMstore_double:  ;\n"
        "ori 12,12,4    ;\n"
        "stfdu 0,4(12)  ;\n"
        "addi 12,12,4   ;\n"
        "b CJNIMnext         ;\n"

        // We've set up the args, so now call the function
    "CJNIMfinish:        ;\n"
        "blrl           ;\n"

        // Handle return value
        "lbz 0,1(14)    ;\n"

        "cmpi 0,0,'V'   ;\n"
        "cmpi 1,0,'D'   ;\n"
        "cmpi 5,0,'F'   ;\n"
        "cmpi 6,0,'J'   ;\n"

        "beq 0, CJNIMreturn  ;\n"

        "beq 1, CJNIMret_double  ;\n"
        "beq 5, CJNIMret_float   ;\n"

        "stwu 3, 0(16)  ;\n"
        "lwz 3,0(20)    ;\n"
        "addi 3,3,1     ;\n"
        "stw 3,0(20)    ;\n"
        "bne 6, CJNIMreturn  ;\n"

        "stwu 4, 4(16)  ;\n"
        "lwz 3,0(20)    ;\n"
        "addi 3,3,1     ;\n"
        "stw 3,0(20)    ;\n"
        "b CJNIMreturn       ;\n"

    "CJNIMret_double:    ;\n"
        "stfdu 1,0(16)  ;\n"
        "addi 16,16,4   ;\n"
        "lwz 3,0(20)    ;\n"
        "addi 3,3,2     ;\n"
        "stw 3,0(20)    ;\n"
        "b CJNIMreturn       ;\n"

    "CJNIMret_float:     ;\n"
        "stfsu 1,0(16)  ;\n"
        "lwz 3,0(20)    ;\n"
        "addi 3,3,1     ;\n"
        "stw 3,0(20)    ;\n"

    "CJNIMreturn:        ;\n"
        "addi 3,16,4    ;\n"
        "lwz 11,0(1)    ;\n"
        "lwz 0,4(11)    ;\n"
        "mtlr 0         ;\n"

        "lwz 14,-4(11)  ;\n"
        "lwz 15,-8(11)  ;\n"
        "lwz 16,-12(11) ;\n"
        "lwz 17,-16(11) ;\n"
        "lwz 18,-20(11) ;\n"
        "lwz 19,-24(11) ;\n"
        "lwz 20,-28(11) ;\n"

        "mr 1,11        ;\n"
        "blr            ;\n"
    );


#elif (JA_TARGETOS == JA_MACOSX)
#elif (JA_TARGETOS == JA_LINUX)
#endif

#elif (JA_PROCESSOR == JA_INTEL)

#endif
