/*
 * File:    java-lang/java_lang_VMClass.h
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
 * Structures and defnitions for the native methods of class
 * java.lang.VMClass
 */

#ifndef JAMIGA_JAVA_LANG_VMCLASS_H
#define JAMIGA_JAVA_LANG_VMCLASS_H

#include "config.h"
#include "natives.h"
#include "jni.h"

void JAmiga_java_lang_VMClass_isInstance(JNIEnv *env, struct MethodFrame *frame);
void JAmiga_java_lang_VMClass_isAssignableFrom(JNIEnv *env, struct MethodFrame *frame);
void JAmiga_java_lang_VMClass_isInterface(JNIEnv *env, struct MethodFrame *frame);
void JAmiga_java_lang_VMClass_isPrimitive(JNIEnv *env, struct MethodFrame *frame);
void JAmiga_java_lang_VMClass_getName(JNIEnv *env, struct MethodFrame *frame);
void JAmiga_java_lang_VMClass_getSuperclass(JNIEnv *env, struct MethodFrame *frame);
void JAmiga_java_lang_VMClass_getInterfaces(JNIEnv *env, struct MethodFrame *frame);
void JAmiga_java_lang_VMClass_getComponentType(JNIEnv *env, struct MethodFrame *frame);
void JAmiga_java_lang_VMClass_getModifiers(JNIEnv *env, struct MethodFrame *frame);
void JAmiga_java_lang_VMClass_getDeclaringClass(JNIEnv *env, struct MethodFrame *frame);
void JAmiga_java_lang_VMClass_getDeclaredClasses(JNIEnv *env, struct MethodFrame *frame);
void JAmiga_java_lang_VMClass_getDeclaredFields(JNIEnv *env, struct MethodFrame *frame);
void JAmiga_java_lang_VMClass_getDeclaredMethods(JNIEnv *env, struct MethodFrame *frame);
void JAmiga_java_lang_VMClass_getDeclaredConstructors(JNIEnv *env, struct MethodFrame *frame);
void JAmiga_java_lang_VMClass_getClassLoader(JNIEnv *env, struct MethodFrame *frame);
void JAmiga_java_lang_VMClass_forName(JNIEnv *env, struct MethodFrame *frame);
void JAmiga_java_lang_VMClass_isArray(JNIEnv *env, struct MethodFrame *frame);
void JAmiga_java_lang_VMClass_initialize(JNIEnv *env, struct MethodFrame *frame);
void JAmiga_java_lang_VMClass_loadArrayClass(JNIEnv *env, struct MethodFrame *frame);
void JAmiga_java_lang_VMClass_throwException(JNIEnv *env, struct MethodFrame *frame);

#endif /* JAMIGA_JAVA_LANG_VMCLASS_H */



