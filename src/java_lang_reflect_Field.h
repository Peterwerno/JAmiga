/*
 * File:    java-lang/java_lang_reflect_Field.h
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
 * This file contains definitions for the native implementations of
 * the class java.lang.reflect.Field
 */

#ifndef JAMIGA_JAVA_LANG_REFLECT_FIELD_H
#define JAMIGA_JAVA_LANG_REFLECT_FIELD_H

#include "config.h"
#include "natives.h"

// Field Information methods
void JAmiga_java_lang_reflect_Field_getModifiers(JNIEnv *env, struct MethodFrame *frame);
void JAmiga_java_lang_reflect_Field_getType(JNIEnv *env, struct MethodFrame *frame);

// Obtaining field content
void JAmiga_java_lang_reflect_Field_get(JNIEnv *env, struct MethodFrame *frame);
void JAmiga_java_lang_reflect_Field_getBoolean(JNIEnv *env, struct MethodFrame *frame);
void JAmiga_java_lang_reflect_Field_getByte(JNIEnv *env, struct MethodFrame *frame);
void JAmiga_java_lang_reflect_Field_getChar(JNIEnv *env, struct MethodFrame *frame);
void JAmiga_java_lang_reflect_Field_getShort(JNIEnv *env, struct MethodFrame *frame);
void JAmiga_java_lang_reflect_Field_getInt(JNIEnv *env, struct MethodFrame *frame);
void JAmiga_java_lang_reflect_Field_getLong(JNIEnv *env, struct MethodFrame *frame);
void JAmiga_java_lang_reflect_Field_getFloat(JNIEnv *env, struct MethodFrame *frame);
void JAmiga_java_lang_reflect_Field_getDouble(JNIEnv *env, struct MethodFrame *frame);

// Setting a field content
void JAmiga_java_lang_reflect_Field_set(JNIEnv *env, struct MethodFrame *frame);
void JAmiga_java_lang_reflect_Field_setBoolean(JNIEnv *env, struct MethodFrame *frame);
void JAmiga_java_lang_reflect_Field_setByte(JNIEnv *env, struct MethodFrame *frame);
void JAmiga_java_lang_reflect_Field_setChar(JNIEnv *env, struct MethodFrame *frame);
void JAmiga_java_lang_reflect_Field_setShort(JNIEnv *env, struct MethodFrame *frame);
void JAmiga_java_lang_reflect_Field_setInt(JNIEnv *env, struct MethodFrame *frame);
void JAmiga_java_lang_reflect_Field_setLong(JNIEnv *env, struct MethodFrame *frame);
void JAmiga_java_lang_reflect_Field_setFloat(JNIEnv *env, struct MethodFrame *frame);
void JAmiga_java_lang_reflect_Field_setDouble(JNIEnv *env, struct MethodFrame *frame);

#endif /* JAMIGA_JAVA_LANG_REFLECT_FIELD_H */



