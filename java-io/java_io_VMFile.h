/*
 * File:    java-io/java_io_VMFile.h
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
 * methods of the class java.io.ObjectInputStream
 */

#ifndef JAMIGA_JAVA_IO_VMFILE_H
#define JAMIGA_JAVA_IO_VMFILE_H

#include "jni.h"

JNIEXPORT jboolean JNICALL Java_java_io_VMFile_create(JNIEnv *env, jclass clazz, jstring name);
JNIEXPORT jboolean JNICALL Java_java_io_VMFile_canRead(JNIEnv *env, jclass clazz, jstring path);
JNIEXPORT jboolean JNICALL Java_java_io_VMFile_canWrite(JNIEnv *env, jclass clazz, jstring path);
JNIEXPORT jboolean JNICALL Java_java_io_VMFile_setReadOnly(JNIEnv *env, jclass clazz, jstring path);
JNIEXPORT jboolean JNICALL Java_java_io_VMFile_exists(JNIEnv *env, jclass clazz, jstring path);
JNIEXPORT jboolean JNICALL Java_java_io_VMFile_isFile(JNIEnv *env, jclass clazz, jstring path);
JNIEXPORT jboolean JNICALL Java_java_io_VMFile_isDirectory(JNIEnv *env, jclass clazz, jstring path);
JNIEXPORT jlong JNICALL Java_java_io_VMFile_length(JNIEnv *env, jclass clazz, jstring path);
JNIEXPORT jlong JNICALL Java_java_io_VMFile_lastModified(JNIEnv *env, jclass clazz, jstring path);
JNIEXPORT jboolean JNICALL Java_java_io_VMFile_setLastModified(JNIEnv *env, jclass clazz, jstring path, jlong newtime);
JNIEXPORT jboolean JNICALL Java_java_io_VMFile_delete(JNIEnv *env, jclass clazz, jstring path);
JNIEXPORT jboolean JNICALL Java_java_io_VMFile_mkdir(JNIEnv *env, jclass clazz, jstring path);
JNIEXPORT jboolean JNICALL Java_java_io_VMFile_renameTo(JNIEnv *env, jclass clazz, jstring target, jstring dest);
JNIEXPORT jobjectArray JNICALL Java_java_io_VMFile_list(JNIEnv *env, jclass clazz, jstring path);
JNIEXPORT jobjectArray JNICALL Java_java_io_VMFile_listRoots(JNIEnv *env, jclass clazz);
void ThrowException(JNIEnv *env, char *exc, char *msg);


#endif /* JAMIGA_JAVA_IO_VMFILE_H */





