/*
 * File:    src/jit.h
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
 * JIT compiler: for 68k (m68k/, classic AmigaOS, 68000 and 68020+ in one
 * binary) and for PowerPC (ppc/, AmigaOS 4 and MorphOS).
 *
 * The interpreter counts method calls and backward branches per method.
 * At jitThreshold the method is translated (jitemit.c); afterwards the
 * interpreter enters the native code wherever it is about to execute a
 * byte code that has native code, and the native code returns to the
 * interpreter at the first byte code it does not translate.
 *
 * Environment variable JAMIGAJIT, comma separated options:
 *   off or 0   JIT disabled
 *   68000      68k: generate 68000 code even on a 68020+ (for testing)
 *   <n>        code cache size in KB (default: a part of the free memory, see
 *              JitInit())
 *   nofpu      68k: do not use the FPU, if there is one
 *   noreg      68k: do not keep local variables in registers during a whole loop
 *   noinv      leave method calls (and the byte codes of noop) to the interpreter
 *   noop       leave float/double, some long operations, new, type
 *              checks, monitors, athrow and ldc of strings to the interpreter
 *   t<n>       translate a method after n calls and loops (default: 6)
 *   v          print every translated method
 */

#ifndef JAMIGA_JIT_H
#define JAMIGA_JIT_H

#include "config.h"

#if defined(JA_USE_JIT) && (((JA_TARGETOS == JA_CLASSIC) && defined(__mc68000__)) || defined(JA_NATIVE_PPC))
#define JAMIGA_JIT 1
#endif

#ifdef JAMIGA_JIT

#include "jitemit.h"

struct MethodInfo;
struct MethodFrame;

/*
 * Calls + backward branches before a method is translated: a few only, so
 * that the first clicks in a window are fast too. With more than half of the
 * code cache in use the rest is kept for the methods that run often.
 */
#ifdef JA_NATIVE_PPC
/* (The interpreter is fast here, translating a method costs as much as
   running it a hundred times) */
#define JIT_THRESHOLD 100
#define JIT_THRESHOLD_LATE 400
#else
#define JIT_THRESHOLD 6
#define JIT_THRESHOLD_LATE 40
#endif
extern long jitCacheUsed;	/* bytes, for JAMIGAPROF */

extern int jitEnabled;
extern int jitThreshold;

#ifdef JA_NATIVE_PPC
/* The native code relies on the memory behind its frame, see jitppc.c */
#define JIT_CAN_RUN(frame) (!(frame)->ownHandle)
#else
#define JIT_CAN_RUN(frame) 1
#endif

void JitInit(void);
void JitCompile(void *env, struct MethodInfo *method);
void JitNativeMethod(struct MethodInfo *method, void *address);
/* 1: loops in native code go on in the interpreter from now on, 0: no longer.
   Nothing is translated meanwhile. */
void JitOpenLoops(int open);
void JitFreeBuffer(void);
void JitFreeCode(void);		/* everything, at the end of the VM */
void JitRun(void *env, struct MethodInfo *method, struct MethodFrame *frame);

#endif

#endif
