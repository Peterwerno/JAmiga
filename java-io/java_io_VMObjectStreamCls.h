/*
 * File:    java-io/java_io_VMObjectStreamCls.h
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
 * This file contains structures and definitions for the native
 * methods of the class java.io.VMObjectStreamClass
 */

#ifndef JAMIGA_JAVA_IO_VMOBJECTSTREAMCLASS_H
#define JAMIGA_JAVA_IO_VMOBJECTSTREAMCLASS_H

#include "jni.h"

JNIEXPORT jboolean JNICALL Java_java_io_VMObjectStreamClass_hasClassInitializer(JNIEnv *env, jclass clazz, jclass refCl);
JNIEXPORT void JNICALL Java_java_io_VMObjectStreamClass_setBooleanNative(JNIEnv *env, jclass clazz, jobject field, jobject obj, jboolean val);
JNIEXPORT void JNICALL Java_java_io_VMObjectStreamClass_setByteNative(JNIEnv *env, jclass clazz, jobject field, jobject obj, jbyte val);
JNIEXPORT void JNICALL Java_java_io_VMObjectStreamClass_setCharNative(JNIEnv *env, jclass clazz, jobject field, jobject obj, jchar val);
JNIEXPORT void JNICALL Java_java_io_VMObjectStreamClass_setShortNative(JNIEnv *env, jclass clazz, jobject field, jobject obj, jshort val);
JNIEXPORT void JNICALL Java_java_io_VMObjectStreamClass_setIntNative(JNIEnv *env, jclass clazz, jobject field, jobject obj, jint val);
JNIEXPORT void JNICALL Java_java_io_VMObjectStreamClass_setLongNative(JNIEnv *env, jclass clazz, jobject field, jobject obj, jlong val);
JNIEXPORT void JNICALL Java_java_io_VMObjectStreamClass_setFloatNative(JNIEnv *env, jclass clazz, jobject field, jobject obj, jfloat val);
JNIEXPORT void JNICALL Java_java_io_VMObjectStreamClass_setDoubleNative(JNIEnv *env, jclass clazz, jobject field, jobject obj, jdouble val);
JNIEXPORT void JNICALL Java_java_io_VMObjectStreamClass_setObjectNative(JNIEnv *env, jclass clazz, jobject field, jobject obj, jobject val);

#endif /* JAMIGA_JAVA_IO_VMOBJECTSTREAMCLASS_H */


