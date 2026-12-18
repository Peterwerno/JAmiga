/*
 * File:    src/java_lang_Object.c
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
 * Peter Werno
 * Alpenroderstr. 26
 * 65936 Frankfurt
 * Germany
 *
 * info -at- jamiga -dot- org
 */

/*
 * Implements native methods of the class
 * java.lang.Object
 */

#include "config.h"
#include "java_lang_Object.h"
#include "natives.h"
#include "jni.h"

/**
 * This method returns the Class object for a given object
 *
 * Class:   java.lang.Object
 * Method:  getClass
 * Type:    ()Ljava/lang/Class;
 *
 * @param env (JNIEnv *) the environment
 * @param obj (jobject) the "this" object
 * @return the class of obj (jclass)
 */
/*JNIEXPORT jclass JNICALL Java_java_lang_Object_getClass(JNIEnv *env, jobject obj) {
    jclass clazz = (*env)->GetObjectClass(env, obj);
    printf(">>> in Object.getClass(%x) result: %x <<<\n", (int)obj, (int)clazz);
    return clazz;
//    return (*env)->GetObjectClass(env, obj);
} */
void Java_java_lang_Object_getClass(JNIEnv *env, struct MethodFrame *frame) {
    jobject obj = (jobject)frame->locals[0];
    jclass clazz = (*env)->GetObjectClass(env, obj);

//    printf(">>> in Object.getClass(%x) result: %x <<<\n", (int)obj, (int) clazz);

    frame->stack[frame->stackPointer++] = (unsigned long)clazz;
}




