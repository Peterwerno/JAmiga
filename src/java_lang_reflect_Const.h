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
 * Peter Werno <pwerno@gmx.de>
 *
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

// The class of Constructor, Method or Field objects
struct ReflectMember {
	const char *className;
	const char *classField;		// its field with the class that has the member
	jfieldID classID, slotID;	// NULL until the first call
};
struct ClassInfo *FindReflected(JNIEnv *env, jobject obj, struct ReflectMember *member, int *slot, struct MethodFrame *frame);
void ThrowException(JNIEnv *env, struct MethodFrame *frame, char *exceptionClass, char *message);
int WrapTargetException(JNIEnv *env, struct MethodFrame *frame);

jobject BoxPrimitive(JNIEnv *env, char type, jvalue *value);
int WidenPrimitive(jvalue *value, char from, char to);
int UnboxPrimitive(JNIEnv *env, jobject obj, jvalue *dest, char type);
int TransferPrimitive(JNIEnv *env, int index, jobjectArray source, jvalue *dest, char type);

void JAmiga_java_lang_reflect_Constructor_getModifiers(JNIEnv *env, struct MethodFrame *frame);
void JAmiga_java_lang_reflect_Constructor_constructNative(JNIEnv *env, struct MethodFrame *frame);

#endif /* JAMIGA_JAVA_LANG_REFLECT_CONSTRUCTOR_H */


