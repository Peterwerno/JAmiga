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
 * JIT compiler for 68k (classic AmigaOS, 68000 and 68020+ in one binary).
 *
 * The interpreter counts method calls and backward branches per method.
 * At jitThreshold the method is translated (jitemit.c); afterwards the
 * interpreter enters the native code wherever it is about to execute a
 * byte code that has native code, and the native code returns to the
 * interpreter at the first byte code it does not translate.
 *
 * Environment variable JAMIGAJIT, comma separated options:
 *   off or 0   JIT disabled
 *   68000      generate 68000 code even on a 68020+ (for testing)
 *   <n>        code cache size in KB (default: 1/16 of the free memory, 96 to 512)
 *   nofpu      do not use the FPU, if there is one
 *   noinv      leave method calls (and the byte codes of noop) to the interpreter
 *   noop       leave float/double, some long operations, new, type
 *              checks, monitors, athrow and ldc of strings to the interpreter
 *   t<n>       translate a method after n calls and loops (default: 6)
 *   v          print every translated method
 */

#ifndef JAMIGA_JIT_H
#define JAMIGA_JIT_H

#include "config.h"

#if (JA_TARGETOS == JA_CLASSIC) && defined(JA_USE_JIT) && defined(__mc68000__)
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
#define JIT_THRESHOLD 6
#define JIT_THRESHOLD_LATE 40
extern long jitCacheUsed;	/* bytes, for JAMIGAPROF */

extern int jitEnabled;
extern int jitThreshold;

void JitInit(void);
void JitCompile(void *env, struct MethodInfo *method);
void JitNativeMethod(struct MethodInfo *method, void *address);
/* 1: loops in native code go on in the interpreter from now on, 0: no longer.
   Nothing is translated meanwhile. */
void JitOpenLoops(int open);
void JitFreeBuffer(void);
void JitRun(void *env, struct MethodInfo *method, struct MethodFrame *frame);

#endif

#endif
