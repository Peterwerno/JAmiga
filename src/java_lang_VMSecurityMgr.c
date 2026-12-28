/*
 * File:    src/java_lang_VMSecurityMgr.c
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
 * This file implements the native methods of the
 * java.lang.VMSecurityManager class
 */

#include <string.h>
#include "config.h"
#include "java_lang_VMSecurityMgr.h"
#include "natives.h"

/**
 * This method returns the context of all classes currently
 * executing methods on the stack
 *
 * Class:   java.lang.VMSecurityManager
 * Method:  getClassContext
 * Type:    ()[Ljava/lang/Class;
 * STATICMETHOD
 *
 * @param env (JNIEnv *) the environment
 * @param frame (struct MethodFrame *)
 */
void JAmiga_java_lang_VMSecurityManager_getClassContext(JNIEnv *env, struct MethodFrame *frame) {
    JavaVM *vm = (JavaVM *)(*env)->reserved0;
    struct MethodFrame *currFrame = frame->caller;
    struct ClassInfo *clInfo;
    struct MethodFrame *start;
    int count = 0;
    jobjectArray retVal = NULL;
    jclass clCls;

    // Entry 0 is the method that asked. frame is this native method, the one
    // before it is the caller: java.lang.Class and others call directly,
    // programs through SecurityManager.getClassContext(), which is skipped.
    // (prev is no use here: RunMethod() clears it.)
    if(currFrame && currFrame->runningMethod && currFrame->runningMethod->clazz) {
        clInfo = (struct ClassInfo *)GetHeapAddress(*vm, (HEAPHANDLE)currFrame->runningMethod->clazz);
        if(clInfo && !strcmp((char *)clInfo->className, "java/lang/SecurityManager")) currFrame = currFrame->caller;
    }

    start = currFrame;
    while(start) {
        if(start->runningMethod) {
            if(start->runningMethod->clazz) count++;
        }
        start = start->caller;
    }

    clCls = (*env)->FindClass(env, "java/lang/Class");
    retVal = (*env)->NewObjectArray(env, count, clCls, NULL);

    start = currFrame;
    count = 0;
    while(start) {
        if(start->runningMethod) {
            if(start->runningMethod->clazz) {
                (*env)->SetObjectArrayElement(env, retVal, count++, start->runningMethod->clazz);
            }
        }
        start = start->caller;
    }

    // Return result
    frame->stack[frame->stackPointer++] = (unsigned long)retVal;
}

/**
 * This method returns the class loader of the program's class that called
 * last, NULL if there are only classes of the VM's own loader
 *
 * Class:   java.lang.VMSecurityManager
 * Method:  currentClassLoader
 * Type:    ()Ljava/lang/ClassLoader;
 * STATICMETHOD
 *
 * @param env (JNIEnv *) the environment
 * @param frame (struct MethodFrame *)
 */
void JAmiga_java_lang_VMSecurityManager_currentClassLoader(JNIEnv *env, struct MethodFrame *frame) {
    JavaVM *vm = (JavaVM *)(*env)->reserved0;
    struct MethodFrame *start = frame;
    struct ClassInfo *clInfo;

    while(start) {
        if(start->runningMethod) {
            if(start->runningMethod->clazz) {
                clInfo = (struct ClassInfo *)GetHeapAddress(*vm, (HEAPHANDLE)start->runningMethod->clazz);
                if(clInfo->loader) {
                    frame->stack[frame->stackPointer++] = (unsigned long)clInfo->loader;
                    return;
                }
            }
        }
        start = start->caller;	// (not prev: RunMethod() clears it)
    }

    // If execution gets here, there is no real classloader
    frame->stack[frame->stackPointer++] = 0;
}

