/*
 * File:    src/java_lang_VMObject.c
 * Project: JAmiga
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
 * Implements native methods of the class
 * java.lang.VMObject
 */

#include <string.h>
#include "config.h"
#include "java_lang_VMObject.h"
#include "natives.h"
#include "jnienv.h"
#include "gc.h"
#include "locking.h"
#include "monitor.h"
#include "threads.h"
#include "class.h"
#include "interpreter.h"

/**
 * this method clones an object into a new object
 *
 * Class:   java.lang.VMObject
 * Method:  clone
 * Type:    (Ljava/lang/Cloneable;)Ljava/lang/Object;
 * STATICMETHOD
 *
 * @param env (JNIEnv *) the environment
 * @param frame (struct MethodFrame *)
 */
void JAmiga_java_lang_VMObject_clone(JNIEnv *env, struct MethodFrame *frame) {
    JavaVM *vm = (JavaVM *)(*env)->reserved0;
    jobject obj = (jobject)frame->locals[0];
    jclass cls = (*env)->GetObjectClass(env, obj);
    jobject newObj = NULL;
    struct ObjectInfo *oiSrc;
    struct ObjectInfo *oiDest;
    struct JavaHeapEntry *jhe = (struct JavaHeapEntry *)obj;
    int i, shift;
    unsigned long *ptrSrc;
    unsigned long *ptrDest;
    struct ArrayObjectInfo *aoiSrc;
    struct ArrayObjectInfo *aoiDest;

    if(jhe->status & MEM_STATUS_ARRAY) {
        aoiSrc = LockHeapMem(*vm, (HEAPHANDLE)obj);
        switch (ARRAY_FLAGS(aoiSrc)) {
            case ARRAY_TYPE_BOOLEAN: case ARRAY_TYPE_BYTE: shift = 0; break;
            case ARRAY_TYPE_CHAR: case ARRAY_TYPE_SHORT: shift = 1; break;
            case ARRAY_TYPE_LONG: case ARRAY_TYPE_DOUBLE: shift = 3; break;
            default: shift = 2; break;
        }
        newObj = (jobject)NewArrayObject(vm, aoiSrc->object.clazz, aoiSrc->arrayLength, shift, 0);
        if(newObj) {
            aoiDest = GetHeapAddress(*vm, (HEAPHANDLE)newObj);
            CopySmall((char *)aoiDest + sizeof(struct ArrayObjectInfo), (char *)aoiSrc + sizeof(struct ArrayObjectInfo), aoiSrc->arrayLength << shift);
        }
        else RaiseException(env, "java/lang/OutOfMemoryError", NULL);
    }
    else {
        newObj = (*env)->AllocObject(env, cls);

        // Lock objects
        oiSrc = LockHeapMem(*vm, (HEAPHANDLE)obj);
        oiDest= LockHeapMem(*vm, (HEAPHANDLE)newObj);
        // Copy data
        if(oiSrc && oiDest) {
            ptrSrc  = (unsigned long *)oiSrc;
            ptrDest = (unsigned long *)oiDest;
            // (the first long is the class)
            for(i=1; i<((struct JavaHeapEntry *)newObj)->size/4; i++) {
                ptrDest[i] = ptrSrc[i];
            }
        }
    }

    // Return new object
    frame->stack[frame->stackPointer++] = (unsigned long)newObj;

    UnlockHeapMem(*vm, (HEAPHANDLE)newObj);
    UnlockHeapMem(*vm, (HEAPHANDLE)obj);
}

/**
 * This method notifies a waiting thread
 *
 * Class:   java.lang.VMObject
 * Method:  notify
 * Type:    (Ljava/lang/Object;)V
 * Throws:  IllegalMonitorStateException
 * STATICMETHOD
 *
 * @param env (JNIEnv *) the environment
 * @param frame (struct MethodFrame *)
 */
void JAmiga_java_lang_VMObject_notify(JNIEnv *env, struct MethodFrame *frame) {
    jobject obj = (jobject)frame->locals[0];
    int result = LOCK_MEMERROR;
    jclass excCl;
    jmethodID methodID;

    if(obj) result = ObjectNotify(env, (HEAPHANDLE)obj, 0);

    if(result != LOCK_OK) {
JA_DEBUGTRACE("java.lang.VMObject.exception.1\n");
        excCl = (*env)->FindClass(env, "java/lang/IllegalMonitorStateException");
        methodID = (*env)->GetMethodID(env, excCl, "<init>", "()V");
        obj = (*env)->NewObject(env, excCl, methodID);
        (*env)->Throw(env, obj);
    }
}

/**
 * This method notifies ALL waiting threads
 *
 * Class:   java.lang.VMObject
 * Method:  notifyAll
 * Type:    (Ljava/lang/Object;)V
 * Throws:  IllegalMonitorStateException
 * STATICMETHOD
 *
 * @param env (JNIEnv *) the environment
 * @param frame (struct MethodFrame *)
 */
void JAmiga_java_lang_VMObject_notifyAll(JNIEnv *env, struct MethodFrame *frame) {
    jobject obj = (jobject)frame->locals[0];
    int result = LOCK_MEMERROR;
    jclass excCl;
    jmethodID methodID;

    if(obj) result = ObjectNotify(env, (HEAPHANDLE)obj, 1);

    if(result != LOCK_OK) {
JA_DEBUGTRACE("java.lang.VMObject.exception.2\n");
        excCl = (*env)->FindClass(env, "java/lang/IllegalMonitorStateException");
        methodID = (*env)->GetMethodID(env, excCl, "<init>", "()V");
        obj = (*env)->NewObject(env, excCl, methodID);
        (*env)->Throw(env, obj);
    }
}

/**
 * This method waits on an object until it gets notified or
 * until it times out
 *
 * Class:   java.lang.VMObject
 * Method:  wait
 * Type:    (Ljava/lang/Object;JI)V
 * STATICMETHOD
 *
 * @param env (JNIEnv *) the environment
 * @param frame (struct MethodFrame *)
 */
void JAmiga_java_lang_VMObject_wait(JNIEnv *env, struct MethodFrame *frame) {
    struct VMThread *thrd = (struct VMThread *)((*env)->reserved1);
    jobject obj = (jobject)frame->locals[0];
    signed int ms = frame->locals[2];
#ifdef JAMIGA_JDK17
    signed int ns = 0;		// (wait(long) here)
#else
    signed int ns = frame->locals[3];
#endif
    HEAPHANDLE outerLock;
    int result = LOCK_MEMERROR;
    jclass excCl;
    jmethodID methodID;

    // A finalizer or a ReferenceQueue may notify this object in here, before
    // the thread is on the list of the waiting ones: ObjectNotify() takes
    // currentLock away then, and the wait is over
    outerLock = thrd->currentLock;
    thrd->currentLock = (HEAPHANDLE)obj;
    if(obj && ObjectOwned(env, (HEAPHANDLE)obj)) IdleGC(env);
    if(obj && !thrd->currentLock) {
        thrd->currentLock = outerLock;
        return;
    }
//    Printf(">>>>>>Now entering WAIT on %lx process: %lx<<<<<\n", (int)obj, (int)FindTask(NULL));
    if(obj) {
        JaWaitBegins(env);
        if((ms <= 0) && (ns <= 0)) result = ObjectWait(env, (HEAPHANDLE)obj, -1, 0);
        else result = ObjectWait(env, (HEAPHANDLE)obj, ms, ns);
    }
    thrd->currentLock = outerLock;
    // suspend() or stop() meanwhile
    if(obj && JaWaitEnds(env)) return;
//    Printf(">>>>>Leaving wait on %lx process: %lx<<<<<\n", (int)obj, FindTask(NULL));

    if(result == LOCK_INTERRUPTED) {
        if(JaEndsHere(env, frame)) {
            // the others must be able to end, too
            while(ObjectOwned(env, (HEAPHANDLE)obj)) ObjectUnlock(env, (HEAPHANDLE)obj);
            JaEndThread(env);
        }
        thrd->interrupted = JNI_FALSE;
#ifdef JAMIGA_JDK17
        Java17ClearInterrupted(env);
#endif
JA_DEBUGTRACE("java.lang.VMObject.exception.3\n");
        excCl = (*env)->FindClass(env, "java/lang/InterruptedException");
        methodID = (*env)->GetMethodID(env, excCl, "<init>", "()V");
        obj = (*env)->NewObject(env, excCl, methodID);
        (*env)->Throw(env, obj);
        return;
    }
    if(result != LOCK_OK) {
JA_DEBUGTRACE("java.lang.VMObject.exception.4\n");
        excCl = (*env)->FindClass(env, "java/lang/IllegalMonitorStateException");
        methodID = (*env)->GetMethodID(env, excCl, "<init>", "()V");
        obj = (*env)->NewObject(env, excCl, methodID);
        (*env)->Throw(env, obj);
    }
}






