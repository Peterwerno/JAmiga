/*
 * File:    src/java_lang_VMSystem.h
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
 * This file contains structures and definitions for the native
 * methods of the java.lang.VMSystem class
 */

#ifndef JAMIGA_JAVA_LANG_VMSYSTEM_H
#define JAMIGA_JAVA_LANG_VMSYSTEM_H

#include "config.h"
#include "natives.h"
#include "jnienv.h"

void JAmiga_java_lang_VMSystem_arraycopy(JNIEnv *env, struct MethodFrame *frame);
void JAmiga_java_lang_VMSystem_identityHashCode(JNIEnv *env, struct MethodFrame *frame);
void JAmiga_java_lang_VMSystem_isWordsBigEndian(JNIEnv *env, struct MethodFrame *frame);
void JAmiga_java_lang_VMSystem_setIn(JNIEnv *env, struct MethodFrame *frame);
void JAmiga_java_lang_VMSystem_setOut(JNIEnv *env, struct MethodFrame *frame);
void JAmiga_java_lang_VMSystem_setErr(JNIEnv *env, struct MethodFrame *frame);
void JAmiga_java_lang_VMSystem_currentTimeMillis(JNIEnv *env, struct MethodFrame *frame);
void JAmiga_java_lang_VMSystem_getenv(JNIEnv *env, struct MethodFrame *frame);
void JAmiga_java_lang_VMString_intern(JNIEnv *env, struct MethodFrame *frame);
void JAmiga_java_lang_VMThrowable_frames(JNIEnv *env, struct MethodFrame *frame);
void JAmiga_java_lang_VMThrowable_describe(JNIEnv *env, struct MethodFrame *frame);

/* String literals and String.intern() */
jstring InternString(JNIEnv *env, const char *utf, jstring str);
void InternFreeAll(void);

#endif /* JAMIGA_JAVA_LANG_VMSYSTEM_H */

