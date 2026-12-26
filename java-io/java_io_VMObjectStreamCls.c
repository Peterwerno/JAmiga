/*
 * File:    java-io/java_io_VMObjectStreamClass.c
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
 * This file implements the native methods of the class
 * java.io.VMObjectStreamClass
 */

#include "java_io_VMObjectStreamCls.h"
#include "jni.h"

/**
 * This method returns, if a certain class has a class initializer
 *
 * Class:   java_io_VMObjectStreamClass
 * Method:  hasClassInitializer
 * Type:    (Ljava/lang/Class;)Z
 *
 * @param env (JNIEnv *) the environment
 * @param clazz (jclass) the method class (static method)
 * @param refCl (jclass) the class in question
 * @return if the class has an initializer (jboolean)
 */
JNIEXPORT jboolean JNICALL Java_java_io_VMObjectStreamClass_hasClassInitializer(JNIEnv *env, jclass clazz, jclass refCl) {
    jmethodID id = (*env)->GetStaticMethodID(env, refCl, "<clinit>", "()V");
    jclass superCl;

    if(!id) {
        (*env)->ExceptionClear(env);
        return JNI_FALSE;
    }

    // GetStaticMethodID also finds the one of a superclass
    superCl = (*env)->GetSuperclass(env, refCl);
    if(superCl && (*env)->GetStaticMethodID(env, superCl, "<clinit>", "()V") == id) return JNI_FALSE;
    (*env)->ExceptionClear(env);

    return JNI_TRUE;
}
