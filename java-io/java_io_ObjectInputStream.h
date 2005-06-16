/*
 * File:    java-io/java_io_ObjectInputStream.h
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
 * This file contains structures and definitions for native methods
 * in the class java.io.ObjectInputStream
 */

#ifndef JAMIGA_JAVA_IO_OBJECTINPUTSTREAM_H
#define JAMIGA_JAVA_IO_OBJECTINPUTSTREAM_H

#include "jni.h"

JNIEXPORT jobject JNICALL Java_java_io_ObjectInputStream_currentClassLoader(JNIEnv *env, jclass clazz, jobject loader);
JNIEXPORT jobject JNICALL Java_java_io_ObjectInputStream_allocateObject(JNIEnv *env, jobject self __attribute__ ((__unused__)), jclass clazz);
JNIEXPORT void JNICALL Java_java_io_ObjectInputStream_callConstructor(JNIEnv *env, jobject self __attribute__ ((__unused__)), jclass constr_class, jobject obj);

#endif /* JAMIGA_JAVA_IO_OBJECTINPUTSTREAM_H */


