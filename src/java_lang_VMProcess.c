/*
 * File:    src/java_lang_VMProcess.c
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
 * java.lang.VMProcess
 */

#include "config.h"
#include "java_lang_VMProcess.h"
#include "natives.h"

/**
 * This method creates a new System Process and starts an application
 * in this process.
 *
 * Class:   java.lang.VMProcess
 * Method:  nativeSpawn
 * Type:    ([Ljava/lang/String;[Ljava/lang/String;Ljava/io/File;)V
 * STATICMETHOD
 *
 * @param env (JNIEnv *) the environment
 * @param frame (struct MethodFrame *)
 */
void JAmiga_java_lang_VMProcess_nativeSpawn(JNIEnv *env, struct MethodFrame *frame) {
    // COME BACK !!!!

    jclass excCl = (*env)->FindClass(env, "java/io/IOException");
    jmethodID methodID = (*env)->GetMethodID(env, excCl, "<init>", "()V");
    jthrowable exc = (*env)->NewObject(env, excCl, methodID);

Printf("java.lang.VMProcess.exception.1\n");
    (*env)->Throw(env, exc);
}

/**
 * This method reaps a child process
 *
 * Class:   java.lang.VMProcess
 * Method:  nativeReap
 * Type:    ()Z
 * STATICMETHOD
 *
 * @param env (JNIEnv *) the environment
 * @param frame (struct MethodFrame *)
 */
void JAmiga_java_lang_VMProcess_nativeReap(JNIEnv *env, struct MethodFrame *frame) {
    // COME BACK !!!!

    frame->stack[frame->stackPointer++] = JNI_FALSE;
}

/**
 * This method kills a child process
 *
 * Class:   java.lang.VMProcess
 * Method:  nativeKill
 * Type:    (J)V
 * STATICMETHOD
 *
 * @param env (JNIEnv *) the environment
 * @param frame (struct MethodFrame *)
 */
void JAmiga_java_lang_VMProcess_nativeKill(JNIEnv *env, struct MethodFrame *frame) {
    // COME BACK !!!!
}



