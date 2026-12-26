/*
 * File:    java-io/java_io_VMObjectInputStr.c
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
 * java.io.VMObjectInputStream
 */

#include "java_io_VMObjectInputStr.h"
#include "jni.h"

/**
 * This method makes an object that is read from an ObjectInputStream: only
 * the constructor of the first class above it that is not Serializable runs.
 *
 * Class:   java_io_VMObjectInputStream
 * Method:  allocateObject
 * Type:    (Ljava/lang/Class;Ljava/lang/Class;)Ljava/lang/Object;
 *
 * @param env (JNIEnv *) the environment
 * @param self (jclass) static method, therefore the class
 * @param clazz (jclass) the class of the to-create object
 * @param constrClass (jclass) the class whose default constructor is called
 * @return a new object of class <clazz> (jobject)
 */
JNIEXPORT jobject JNICALL Java_java_io_VMObjectInputStream_allocateObject(JNIEnv *env, jclass self __attribute__ ((__unused__)), jclass clazz, jclass constrClass) {
    jobject obj = (*env)->AllocObject(env, clazz);
    jmethodID id = obj ? (*env)->GetMethodID(env, constrClass, "<init>", "()V") : 0;

    if(id) (*env)->CallNonvirtualVoidMethod(env, obj, constrClass, id);
    return obj;
}
