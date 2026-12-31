/*
 * File:    src/jitvm.h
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
 * Between jitvm.c and the JIT compilers for 68k and PowerPC (m68k/jit68k.c,
 * ppc/jitppc.c); jit.h is what the rest of the VM uses.
 */

#ifndef JAMIGA_JITVM_H
#define JAMIGA_JITVM_H

#include "class.h"
#include "runtime.h"
#include "gc.h"
#include "monitor.h"
#include "jnienv.h"
#include "interpreter.h"
#include "vmprof.h"

/* A wrong offset in jitcode.h or the stubs stops the compiler */
#define JIT_CHECK(name, cond) typedef char jitCheck##name[(cond) ? 1 : -1]

/* Nested calls from native code use the C stack (JitInvoke, InterpretMethod,
   jitEnter per level): VMTHREAD_STACK_RESERVE bytes stay free, and they nest
   at most JIT_MAXDEPTH deep */
#define JIT_MAXDEPTH      200

struct JitCacheEntry {
	void *clazz;
	void *ref;
	struct MethodInfo *method;
	struct JitCacheEntry *next;
};

#define JIT_CACHE_SLOTS   1024
extern struct JitCacheEntry *jitMethodCache[JIT_CACHE_SLOTS];

extern JNIEnv *jitEnv;

/* Called by the stubs */
long JitArrayCopy(unsigned long *args);
HEAPHANDLE JitNew(JNIEnv *env, struct ConstPoolClassContent *what);
HEAPHANDLE JitNewArray(JNIEnv *env, long what, long length);
HEAPHANDLE JitAnewArray(JNIEnv *env, struct ConstPoolClassContent *what, long length);
long JitInvoke(JNIEnv *env, struct MethodFrame *frame, long pc);
long JitFinish(JNIEnv *env, struct MethodFrame *frame);
long JitSlowOp(JNIEnv *env, struct MethodFrame *frame, long pc);
long JitStoreCheck(JNIEnv *env, struct ClassInfo *arrayClass, HEAPHANDLE clazz);	/* interpreter.c */

/* For the code generators */
void *JitConstPool(void *ctx, int cpIndex, int type);
int JitResolveField(void *ctx, int cpIndex, int isStatic, struct JitField *field);
int JitResolveConst(void *ctx, int cpIndex, unsigned long *value);
unsigned long JitResolveClass(void *ctx, int cpIndex);
int JitResolveCall(void *ctx, int cpIndex, struct JitCall *call);
int JitResolveInline(void *ctx, int op, int cpIndex, struct JitInline *in);
int JitOnlyMethod(void *ctx, struct ConstPoolRefContent *ref, struct MethodInfo *m);

/* The memory that methods are translated in; more than JIT_BUFFER_KEEP bytes
   are given back at once (JitFreeBuffer) */
#define JIT_BUFFER_KEEP	(32 * 1024)
extern long jitBufferSize;
unsigned char *JitGetBuffer(long size);

#endif
