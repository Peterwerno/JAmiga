/*
 * File:    src/java_lang_VMSecurityMgr.c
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
 * This file implements the native methods of the
 * java.lang.VMSecurityManager class
 */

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
    struct MethodFrame *currFrame = frame->prev;
    struct MethodFrame *start;
    int count = 0;
    jobjectArray retVal = NULL;
    jclass clCls;

    // First, skip over VMSecurityManager and SecurityManager
    if(currFrame) currFrame = currFrame->prev;
    if(currFrame) currFrame = currFrame->prev;

    start = currFrame;
    while(start) {
        if(start->runningMethod) {
            if(start->runningMethod->clazz) count++;
        }
        start = start->prev;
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
        start = start->prev;
    }

    // Return result
    frame->stack[frame->stackPointer++] = (unsigned long)retVal;
}

/**
 * This method returns the current class loader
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
        start = start->prev;
    }

    // If execution gets here, there is no real classloader
    frame->stack[frame->stackPointer++] = NULL;
}

