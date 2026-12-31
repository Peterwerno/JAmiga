/*
 * File:    java17/java17.h
 * Project: JAmiga
 *
 * Copyright (C) 2026 Peter Werno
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
 * JAmiga with the class library of OpenJDK 17 (compiled with JAMIGA_JDK17).
 * The classes come from an unchanged java.base; everything that OpenJDK
 * writes in C is in this folder, made for JAmiga. The version with our own
 * class library (Java 1.4) does not contain anything from here.
 */

#ifndef JAMIGA_JAVA17_H
#define JAMIGA_JAVA17_H

#include <stdlib.h>
#include <string.h>
#include "config.h"
#include "jni.h"
#include "jnienv.h"
#include "gc.h"
#include "class.h"
#include "libs.h"
#include "interpreter.h"
#include "runtime.h"
#include "natives.h"
#include <proto/exec.h>
#include <proto/dos.h>

/* A native method in the convention of JAmiga: arguments in frame->locals
   (longs and doubles take two), the result goes onto frame->stack */
#define NATIVE(name) void name(JNIEnv *env, struct MethodFrame *frame)
#define ARG(n) (frame->locals[n])
#define OBJ(n) ((jobject)frame->locals[n])
#define ARGLONG(n) (((jlong)frame->locals[n] << 32) | frame->locals[(n) + 1])
#define RESULT(v) (frame->stack[frame->stackPointer++] = (unsigned long)(v))
#define RESULTLONG(v) do { jlong result_ = (v); \
	frame->stack[frame->stackPointer++] = (unsigned long)((unsigned long long)result_ >> 32); \
	frame->stack[frame->stackPointer++] = (unsigned long)result_; } while(0)

#define SPECIAL NATIVE_METHOD_JAMIGASPECIAL
#define COUNT(table) ((int)(sizeof(table) / sizeof(table[0])))

/* The content of a class, an object or an array (they never move) */
#define CLASS(h) (*(struct ClassInfo **)(h))
#define FIELD(h, offset) (*(unsigned long *)(*(char **)(h) + (offset)))
#define ELEMENTS(h) ((void *)(*(char **)(h) + sizeof(struct ArrayObjectInfo)))
#define LENGTH(h) ((*(struct ArrayObjectInfo **)(h))->arrayLength)

/* boot.c */
int Java17Boot(JavaVM *vm, JNIEnv *env, struct VMThread *thrd);
jclass Java17MainClass(JNIEnv *env, const char *name);
void Java17Shutdown(JNIEnv *env);
void Java17EndThread(JNIEnv *env, jobject thread);
extern char *java17Properties[];	/* -Dname=value */
extern int java17PropertyCount;
#define JAVA17_PROPERTIES 100
/* Thread.threadStatus */
#define JAVA17_RUNNABLE 5
#define JAVA17_TERMINATED 2
/* java_lang_VMSystem.c */
jstring InternString(JNIEnv *env, const char *utf, jstring str);

/* klass.c */
void Java17ClassMade(JNIEnv *env, HEAPHANDLE clazz);
void Java17ClassesReady(JNIEnv *env);
char *Java17ClassName(const char *name, int dots);	/* free() it */

jclass Java17TypeClass(JNIEnv *env, HEAPHANDLE loader, const char *type);
jobjectArray Java17ParameterTypes(JNIEnv *env, struct ClassInfo *cl, const char *type);
void Java17Keep(jobject obj);
HEAPHANDLE Java17HandleOf(JNIEnv *env, HEAPHANDLE from, struct ClassInfo *cl);

/* unsafe.c */
jlong Java17FieldOffset(struct ClassInfo *cl, struct FieldInfo *field);

/* invoke.c */
int Java17IsPolymorphic(HEAPHANDLE clazz, const char *name);
int Java17IsHidden(struct ClassInfo *cl);
int Java17HiddenFrame(struct MethodInfo *m);
jobject Java17Constant(JNIEnv *env, HEAPHANDLE caller, int index);

/* thread.c */
void Java17ClearInterrupted(JNIEnv *env);

/* files.c */
char *Java17Path(char *path);

/* Does nothing, or gives 0 (thirty-two or sixty-four bits) */
NATIVE(J17_Nothing);
NATIVE(J17_Zero);
NATIVE(J17_ZeroLong);

extern struct JNINativeLibrary java17Invoke, java17Lang, java17Class, java17Unsafe, java17Thread, java17Files, java17System;

#endif
