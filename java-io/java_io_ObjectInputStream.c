/*
 * File:    java-io/java_io_ObjectInputStream.c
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
 * This file implements the native methods of the class
 * java.io.ObjectInputStream
 */

#include "java_io_ObjectInputStream.h"
#include "jni.h"

/**
 * This method returns the current classloader
 *
 * Class:   java_io_ObjectInputStream
 * Method:  currentClassLoader
 * Type:    (Ljava/lang/SecurityManager;)Ljava/lang/ClassLoader;

 * @param env (JNIEnv *) the environment
 * @param clazz (jclass) static method, therefore the class
 * @param loader (jobject) some object
 * @return the current class loader (jobject)
 */
JNIEXPORT jobject JNICALL Java_java_io_ObjectInputStream_currentClassLoader(JNIEnv *env, jclass clazz, jobject loader) {
    jmethodID id = (*env)->GetMethodID(env, (*env)->GetObjectClass(env, loader), "currentClassLoader", "()Ljava/lang/ClassLoader;");

    if(!id) return NULL;

    return (*env)->CallObjectMethod(env, loader, id, clazz);
}

/**
 * This method allocates an object which is loaded from an
 * ObjectInputStream.
 *
 * Class:   java_io_ObjectInputStream
 * Method:  allocateObject
 * Type:    (Ljava/lang/Class;)Ljava/lang/Object;
 *
 * @param env (JNIEnv *) the environment
 * @param self (jobject) the "this" object (no static method)
 * @param clazz (jclass) the class of the to-create object
 * @return a new object of class <clazz> (jobject)
 */
JNIEXPORT jobject JNICALL Java_java_io_ObjectInputStream_allocateObject(JNIEnv *env, jobject self __attribute__ ((__unused__)), jclass clazz) {
    return (*env)->AllocObject(env, clazz);
}

/**
 * This method calls a class-constructor on a certain object
 *
 * Class:   java_io_ObjectInputStream
 * Method:  callConstructor
 * Type:    (Ljava/lang/Class;Ljava/lang/Object;)V
 *
 * @param env (JNIEnv *) the environment
 * @param self (jobject) the "this" object (no static method)
 * @param clazz (jclass) the class of the object
 * @param obj (jobject) the object that the default constructor will
 *            be called upon
 */
JNIEXPORT void JNICALL Java_java_io_ObjectInputStream_callConstructor(JNIEnv *env, jobject self __attribute__ ((__unused__)), jclass constr_class, jobject obj) {
    jmethodID id = (*env)->GetMethodID(env, constr_class, "<init>", "()V");

    if(!id) return;

    (*env)->CallNonvirtualVoidMethod(env, obj, constr_class, id);
}






