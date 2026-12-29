/*
 * File:    src/java_lang_VMThread.h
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

#ifndef JAMIGA_JAVA_LANG_VMTHREAD_H
#define JAMIGA_JAVA_LANG_VMTHREAD_H

#define NATIVESTACKSIZE 65536
/* Limits for what Thread(group, target, name, stackSize) asks for */
#define MINSTACKSIZE 32768
#define MAXSTACKSIZE 1048576

#include "config.h"
#include "natives.h"
#include "jnienv.h"

void JAmiga_java_lang_VMThread_start(JNIEnv *env, struct MethodFrame *frame);
void JAmiga_java_lang_VMThread_interrupt(JNIEnv *env, struct MethodFrame *frame);
void JAmiga_java_lang_VMThread_isInterrupted(JNIEnv *env, struct MethodFrame *frame);
void JAmiga_java_lang_VMThread_suspend(JNIEnv *env, struct MethodFrame *frame);
void JAmiga_java_lang_VMThread_resume(JNIEnv *env, struct MethodFrame *frame);
void JAmiga_java_lang_VMThread_nativeSetPriority(JNIEnv *env, struct MethodFrame *frame);
void JAmiga_java_lang_VMThread_nativeStop(JNIEnv *env, struct MethodFrame *frame);
void JAmiga_java_lang_VMThread_currentThread(JNIEnv *env, struct MethodFrame *frame);
void JAmiga_java_lang_VMThread_holdsLock(JNIEnv *env, struct MethodFrame *frame);
void JAmiga_java_lang_VMThread_yield(JNIEnv *env, struct MethodFrame *frame);
void JAmiga_java_lang_VMThread_sleep(JNIEnv *env, struct MethodFrame *frame);
void JAmiga_java_lang_VMThread_interrupted(JNIEnv *env, struct MethodFrame *frame);

#endif /* JAMIGA_JAVA_LANG_VMTHREAD_H */



