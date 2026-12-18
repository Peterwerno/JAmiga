/*
 * File:    java-lang/java_lang_reflect_Constructor.h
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
 * This file contains definitions for the implementation of native methods
 * of the class java.lang.reflect.Constructor
 */

#ifndef JAMIGA_JAVA_LANG_REFLECT_CONSTRUCTOR_H
#define JAMIGA_JAVA_LANG_REFLECT_CONSTRUCTOR_H

#include "config.h"
#include "natives.h"

// Support methods that might be used by others, too
void ThrowException(JNIEnv *env, struct MethodFrame *frame, char *exceptionClass, char *message);
int TransferPrimitive(JNIEnv *env, int index, jobjectArray source, jvalue *dest, char type);

void JAmiga_java_lang_reflect_Constructor_getModifiers(JNIEnv *env, struct MethodFrame *frame);
void JAmiga_java_lang_reflect_Constructor_constructNative(JNIEnv *env, struct MethodFrame *frame);

#endif /* JAMIGA_JAVA_LANG_REFLECT_CONSTRUCTOR_H */


