/*
 * File:    src/java_lang_VMObject.c
 * Project: JAmiga
 *
 * Copyright (C) 2003-2004 Peter Werno
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program; if not, write to the Free Software
 * Foundation, Inc., 59 Temple Place, Suite 330, Boston, MA  02111-1307  USA
 *
 * Peter Werno
 * Alpenroderstr. 26
 * 65936 Frankfurt
 * Germany
 *
 * info -at- jamiga -dot- org
 */

/*
 * Implements native methods of the class
 * java.lang.VMObject
 */

#include "config.h"
#include "java_lang_VMObject.h"
#include "natives.h"
#include "jnienv.h"
#include "gc.h"
#include "locking.h"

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
    int i;
    unsigned long *ptrSrc;
    unsigned long *ptrDest;
    struct ArrayObjectInfo *aoiSrc;
    struct ArrayObjectInfo *aoiDest = NULL;

    if(jhe->status & MEM_STATUS_ARRAY) {
        aoiSrc = LockHeapMem(*vm, (HEAPHANDLE)obj);
        switch (aoiSrc->flags) {
            case ARRAY_TYPE_REF:
            case ARRAY_TYPE_INT:
            case ARRAY_TYPE_FLOAT:
                newObj = (jobject)RequestHeapMem(*vm, sizeof(struct ArrayObjectInfo) + 20 + aoiSrc->arrayLength * 4, MEM_STATUS_OBJECT | MEM_STATUS_ARRAY);
                aoiDest = LockHeapMem(*vm, (HEAPHANDLE)newObj);

                aoiDest->object.clazz = aoiSrc->object.clazz;
                InitializeLock(vm, &(aoiDest->object.lock));
                aoiDest->object.isFinalized = 0;
                aoiDest->object.instanceVarStart = sizeof(struct ArrayObjectInfo);
                aoiDest->object.instanceVarCount = 20;
                aoiDest->flags = aoiSrc->flags;
                aoiDest->elementClass = aoiSrc->elementClass;
                aoiDest->arrayLength = aoiSrc->arrayLength;
                aoiDest->arrayStartOffset = sizeof(struct ArrayObjectInfo) + aoiDest->object.instanceVarCount;

                for(i=0; i<aoiDest->arrayLength; i++) {
                    ((unsigned long *)((int)aoiDest + aoiDest->arrayStartOffset))[i] = ((unsigned long *)((int)aoiSrc + aoiSrc->arrayStartOffset))[i];
                }
                break;

            case ARRAY_TYPE_BOOLEAN:
            case ARRAY_TYPE_BYTE:
                newObj = (jobject)RequestHeapMem(*vm, sizeof(struct ArrayObjectInfo) + 20 + aoiSrc->arrayLength, MEM_STATUS_OBJECT | MEM_STATUS_ARRAY);
                aoiDest = LockHeapMem(*vm, (HEAPHANDLE)newObj);

                aoiDest->object.clazz = aoiSrc->object.clazz;
                InitializeLock(vm, &(aoiDest->object.lock));
                aoiDest->object.isFinalized = 0;
                aoiDest->object.instanceVarStart = sizeof(struct ArrayObjectInfo);
                aoiDest->object.instanceVarCount = 20;
                aoiDest->flags = aoiSrc->flags;
                aoiDest->elementClass = aoiSrc->elementClass;
                aoiDest->arrayLength = aoiSrc->arrayLength;
                aoiDest->arrayStartOffset = sizeof(struct ArrayObjectInfo) + aoiDest->object.instanceVarCount;

                for(i=0; i<aoiDest->arrayLength; i++) {
                    ((unsigned char *)((int)aoiDest + aoiDest->arrayStartOffset))[i] = ((unsigned char *)((int)aoiSrc + aoiSrc->arrayStartOffset))[i];
                }
                break;

            case ARRAY_TYPE_SHORT:
            case ARRAY_TYPE_CHAR:
                newObj = (jobject)RequestHeapMem(*vm, sizeof(struct ArrayObjectInfo) + 20 + aoiSrc->arrayLength * 2, MEM_STATUS_OBJECT | MEM_STATUS_ARRAY);
                aoiDest = LockHeapMem(*vm, (HEAPHANDLE)newObj);

                aoiDest->object.clazz = aoiSrc->object.clazz;
                InitializeLock(vm, &(aoiDest->object.lock));
                aoiDest->object.isFinalized = 0;
                aoiDest->object.instanceVarStart = sizeof(struct ArrayObjectInfo);
                aoiDest->object.instanceVarCount = 20;
                aoiDest->flags = aoiSrc->flags;
                aoiDest->elementClass = aoiSrc->elementClass;
                aoiDest->arrayLength = aoiSrc->arrayLength;
                aoiDest->arrayStartOffset = sizeof(struct ArrayObjectInfo) + aoiDest->object.instanceVarCount;

                for(i=0; i<aoiDest->arrayLength; i++) {
                    ((unsigned short *)((int)aoiDest + aoiDest->arrayStartOffset))[i] = ((unsigned short *)((int)aoiSrc + aoiSrc->arrayStartOffset))[i];
                }
                break;

            case ARRAY_TYPE_LONG:
            case ARRAY_TYPE_DOUBLE:
                newObj = (jobject)RequestHeapMem(*vm, sizeof(struct ArrayObjectInfo) + 20 + aoiSrc->arrayLength * 8, MEM_STATUS_OBJECT | MEM_STATUS_ARRAY);
                aoiDest = LockHeapMem(*vm, (HEAPHANDLE)newObj);

                aoiDest->object.clazz = aoiSrc->object.clazz;
                InitializeLock(vm, &(aoiDest->object.lock));
                aoiDest->object.isFinalized = 0;
                aoiDest->object.instanceVarStart = sizeof(struct ArrayObjectInfo);
                aoiDest->object.instanceVarCount = 20;
                aoiDest->flags = aoiSrc->flags;
                aoiDest->elementClass = aoiSrc->elementClass;
                aoiDest->arrayLength = aoiSrc->arrayLength;
                aoiDest->arrayStartOffset = sizeof(struct ArrayObjectInfo) + aoiDest->object.instanceVarCount;

                for(i=0; i<(aoiDest->arrayLength*2); i++) {
                    ((unsigned long *)((int)aoiDest + aoiDest->arrayStartOffset))[i] = ((unsigned long *)((int)aoiSrc + aoiSrc->arrayStartOffset))[i];
                }
                break;
        }

        for(i=0; i<(aoiDest->object.instanceVarCount/4);i++) {
            ((unsigned long *)((int)aoiDest + aoiDest->object.instanceVarStart))[i] = ((unsigned long *)((int)aoiSrc + aoiSrc->object.instanceVarStart))[i];
        }

        oiSrc = (struct ObjectInfo *)aoiSrc;
        oiDest = (struct ObjectInfo *)aoiDest;
    }
    else {
        newObj = (*env)->AllocObject(env, cls);

        // Lock objects
        oiSrc = LockHeapMem(*vm, (HEAPHANDLE)obj);
        oiDest= LockHeapMem(*vm, (HEAPHANDLE)newObj);
        // Copy data
        if(oiSrc && oiDest) {
            ptrSrc  = (unsigned long *)((int)oiSrc + oiSrc->instanceVarStart);
            ptrDest = (unsigned long *)((int)oiDest+ oiDest->instanceVarStart);
            for(i=0; i<(oiDest->instanceVarCount/4);i++) {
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
    JavaVM *vm = (JavaVM *)(*env)->reserved0;
    jobject obj = (jobject)frame->locals[0];
    struct ObjectInfo *objInfo = (struct ObjectInfo *)LockHeapMem(*vm, (HEAPHANDLE)obj);
    int result = LOCK_MEMERROR;
    jclass excCl;
    jmethodID methodID;

    if(objInfo) {
        result=JAmigaNotify(&(objInfo->lock));
        UnlockHeapMem(*vm, (HEAPHANDLE)obj);
    }

    if(result != LOCK_OK) {
Printf("java.lang.VMObject.exception.1\n");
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
    JavaVM *vm = (JavaVM *)(*env)->reserved0;
    jobject obj = (jobject)frame->locals[0];
    struct ObjectInfo *objInfo = (struct ObjectInfo *)LockHeapMem(*vm, (HEAPHANDLE)obj);
    int result = LOCK_MEMERROR;
    jclass excCl;
    jmethodID methodID;

    if(objInfo) {
        result=JAmigaNotifyAll(&(objInfo->lock));
        UnlockHeapMem(*vm, (HEAPHANDLE)obj);
    }

    if(result != LOCK_OK) {
Printf("java.lang.VMObject.exception.2\n");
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
    JavaVM *vm = (JavaVM *)(*env)->reserved0;
    struct VMThread *thrd = (struct VMThread *)((*env)->reserved1);
    jobject obj = (jobject)frame->locals[0];
    signed int ms = frame->locals[2];
    signed int ns = frame->locals[3];
    struct ObjectInfo *objInfo = (struct ObjectInfo *)LockHeapMem(*vm, (HEAPHANDLE)obj);
    int result = LOCK_MEMERROR;
    jclass excCl;
    jmethodID methodID;

    thrd->currentLock = obj;
//    Printf(">>>>>>Now entering WAIT on %lx process: %lx<<<<<\n", (int)obj, (int)FindTask(NULL));
    if(objInfo) {
        if((ms <= 0) && (ns <= 0)) {
            result = JAmigaWait(&(objInfo->lock));
        }
        else {
            result = JAmigaWaitTime(&(objInfo->lock), ms, ns);
        }
        UnlockHeapMem(*vm, (HEAPHANDLE)obj);
    }
    thrd->currentLock = NULL;
//    Printf(">>>>>Leaving wait on %lx process: %lx<<<<<\n", (int)obj, FindTask(NULL));

    if(result == LOCK_INTERRUPTED) {
Printf("java.lang.VMObject.exception.3\n");
        excCl = (*env)->FindClass(env, "java/lang/InterruptedException");
        methodID = (*env)->GetMethodID(env, excCl, "<init>", "()V");
        obj = (*env)->NewObject(env, excCl, methodID);
        (*env)->Throw(env, obj);
        return;
    }
    if(result != LOCK_OK) {
Printf("java.lang.VMObject.exception.4\n");
        excCl = (*env)->FindClass(env, "java/lang/IllegalMonitorStateException");
        methodID = (*env)->GetMethodID(env, excCl, "<init>", "()V");
        obj = (*env)->NewObject(env, excCl, methodID);
        (*env)->Throw(env, obj);
    }
}






