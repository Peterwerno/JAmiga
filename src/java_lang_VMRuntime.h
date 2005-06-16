/*
 * File:    src/java_lang_VMRuntime.h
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
 * This file contains structures and defines for the native methods
 * of the java.lang.VMRuntime class
 */

#ifndef JAMIGA_JAVA_LANG_VMRUNTIME_H
#define JAMIGA_JAVA_LANG_VMRUNTIME_H

#include "config.h"
#include "natives.h"
#include "jni.h"

void JAmiga_java_lang_VMRuntime_availableProcessors(JNIEnv *env, struct MethodFrame *frame);
void JAmiga_java_lang_VMRuntime_freeMemory(JNIEnv *env, struct MethodFrame *frame);
void JAmiga_java_lang_VMRuntime_totalMemory(JNIEnv *env, struct MethodFrame *frame);
void JAmiga_java_lang_VMRuntime_maxMemory(JNIEnv *env, struct MethodFrame *frame);
void JAmiga_java_lang_VMRuntime_gc(JNIEnv *env, struct MethodFrame *frame);
void JAmiga_java_lang_VMRuntime_runFinalization(JNIEnv *env, struct MethodFrame *frame);
void JAmiga_java_lang_VMRuntime_runFinalizationForExit(JNIEnv *env, struct MethodFrame *frame);
void JAmiga_java_lang_VMRuntime_traceInstructions(JNIEnv *env, struct MethodFrame *frame);
void JAmiga_java_lang_VMRuntime_traceMethodCalls(JNIEnv *env, struct MethodFrame *frame);
void JAmiga_java_lang_VMRuntime_runFinalizersOnExit(JNIEnv *env, struct MethodFrame *frame);
void JAmiga_java_lang_VMRuntime_exit(JNIEnv *env, struct MethodFrame *frame);
void JAmiga_java_lang_VMRuntime_nativeLoad(JNIEnv *env, struct MethodFrame *frame);
void JAmiga_java_lang_VMRuntime_nativeGetLibname(JNIEnv *env, struct MethodFrame *frame);
void JAmiga_java_lang_VMRuntime_insertSystemProperties(JNIEnv *env, struct MethodFrame *frame);

#endif /* JAMIGA_JAVA_LANG_VMRUNTIME_H */



