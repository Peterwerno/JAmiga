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
#include <dos/dosextens.h>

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
int Java17ModuleOption(const char *option, const char *next);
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
void Java17InitializerFailed(JNIEnv *env, HEAPHANDLE clazz);
void Java17WhyFailed(JNIEnv *env, HEAPHANDLE clazz);
void Java17ClassMade(JNIEnv *env, HEAPHANDLE clazz);
void Java17ClassesReady(JNIEnv *env);
char *Java17ClassName(const char *name, int dots);	/* free() it */

jclass Java17TypeClass(JNIEnv *env, HEAPHANDLE loader, const char *type);
jobjectArray Java17ParameterTypes(JNIEnv *env, struct ClassInfo *cl, const char *type);
void Java17Keep(jobject obj);
HEAPHANDLE Java17HandleOf(JNIEnv *env, HEAPHANDLE from, struct ClassInfo *cl);

jclass Java17NestHost(JNIEnv *env, jclass clazz);
void Java17SetDomain(jclass clazz, jobject domain);

/* fast.c */
void Java17FastInit(void);
void Java17FastMethods(struct ClassInfo *cl);

/* reflect.c */
void Java17FieldAttributes(JNIEnv *env, jobject field, struct ClassInfo *cl, struct FieldInfo *f);
void Java17MethodAttributes(JNIEnv *env, jobject method, struct ClassInfo *cl, struct MethodInfo *m);

/* gc.c */
long Java17MemoryUsed(void);
long Java17MemoryLeft(void);
int Java17FindReferences(JNIEnv *env);
void Java17CountBytes(JNIEnv *env, long size);
int Java17HasPending(void);
HEAPHANDLE Java17TakePending(void);
void Java17WaitForPending(void);

/* unsafe.c */
jlong Java17FieldOffset(struct ClassInfo *cl, struct FieldInfo *field);

/* invoke.c */
int Java17IsPolymorphic(HEAPHANDLE clazz, const char *name);
int Java17IsHidden(struct ClassInfo *cl);
int Java17HiddenFrame(struct MethodInfo *m);
unsigned long Java17Target(JNIEnv *env, jobject member);	/* the method in it */
int Java17SetMember(JNIEnv *env, jobject member, struct MethodInfo *m);	/* fills in a MemberName */
jobject Java17Constant(JNIEnv *env, HEAPHANDLE caller, int index);

/* thread.c */
void Java17ClearInterrupted(JNIEnv *env);

/* net.c: sockets and pipes have numbers, too, but none of a file */
int Java17IsNet(long number);
void Java17CloseNet(JNIEnv *env, long number);
void Java17EndNet(JNIEnv *env, long number);
long Java17MoveNet(JNIEnv *env, long number, void *data, long length, int writes);
long Java17MoveNetParts(JNIEnv *env, long number, unsigned long *parts, int count, int writes);

/* files.c */
char *Java17ClassPath(char *path);
int Java17Replace(char *from, char *to);	/* nio.c */
void Java17MissingPaths(const char *path);
char *Java17Path(char *path);
char *Java17FilePath(JNIEnv *env, jobject file);	/* of a java.io.File; free() it */
char *Java17JavaPath(const char *path);
#define AMIGA_EPOCH	252460800	/* 1978 instead of 1970, in seconds */
#define PENDING_DATE 1
#define PENDING_PROTECTION 2
#define PENDING_DELETE 4
struct OpenFile {
	BPTR file;		/* 0: a directory */
	char *name;		/* as it was opened */
	long beyond;		/* the position, if it is behind the end; or 0 */
	short users;		/* the number and the parts of the file in memory */
	char appends, closed;
	char random;	/* /dev/random */
	char pending;		/* what AmigaDOS only does when it is closed */
	struct DateStamp date;
	long protection;
	char reads;		/* open for reading only */
	short busy;		/* so many threads use it now; -1: it is being opened again */
	struct FileWindow *window;	/* see Java17ReadAt() */
};
int Java17NewNumber(BPTR file, const char *path, int appends);
long Java17ReadAt(struct OpenFile *f, void *data, long length, long position);
struct OpenFile *Java17File(int number);
void Java17Enter(struct OpenFile *f);
void Java17Leave(struct OpenFile *f);
struct OpenFile *Java17FileInUse(const char *path);
BPTR Java17Open(JNIEnv *env, const char *path, LONG mode);
void Java17Release(struct OpenFile *f);
void Java17CloseNumber(int number);
void Java17CloseFiles(void);
char *Java17FullName(const char *path);
int Java17Examine(const char *path, struct FileInfoBlock *fib);
long Java17Position(struct OpenFile *f);
long Java17Size(struct OpenFile *f);
int Java17Seek(struct OpenFile *f, long to);
long Java17Read(struct OpenFile *f, void *data, long length);
long Java17Write(struct OpenFile *f, const void *data, long length);
int Java17SetSize(struct OpenFile *f, long size);

/* random.c */
void Java17Random(void *data, long length);
int Java17IsRandom(const char *path);	/* files.c */

/* nio.c */
void Java17WriteMaps(void);
int Java17Delete(const char *path);	/* also what is open */

/* Does nothing, or gives 0 (thirty-two or sixty-four bits) */
NATIVE(J17_Nothing);
NATIVE(J17_Zero);
NATIVE(J17_ZeroLong);
NATIVE(J17_One);

extern struct JNINativeLibrary java17Invoke, java17Lang, java17Class, java17Unsafe, java17Thread, java17Files, java17Reflect, java17System, java17Nio, java17Net, java17Zip, java17Fast, java17Walk, java17Draw, java17Shape, java17Blit, java17Font, java17Window, java17Picture, java17Jpeg, java17Cmm, java17Manage;

#endif
