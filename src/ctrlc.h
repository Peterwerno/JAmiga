/*
 * File:    src/ctrlc.h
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
 * Ctrl-C, and getting threads out of loops.
 *
 * A small process looks a few times per second whether the Shell's process
 * (main) got a CTRL-C. Main itself has no time to look: it may be in an
 * endless loop of native code. So nothing in the interpreter or in the
 * JIT's code tests for a break; instead JaOpenLoops() changes both until
 * they do:
 *  - the interpreter: "debug", which it tests before every byte code
 *    anyway, gets the bit DEBUG_POLL. JaPoll() is called then.
 *  - native code: the displacement of every branch backwards is replaced by
 *    one to an exit to the interpreter (JitOpenLoops(), jit68k.c).
 *  - calls from native code to native code find no room for the frame
 *    (frameLimit) and go through the interpreter, too.
 * JaCloseLoops() makes all of it as fast as before.
 */

#ifndef JAMIGA_CTRLC_H
#define JAMIGA_CTRLC_H

#include "config.h"
#include "jni.h"
#include "gc.h"

/* bits of debug */
#define DEBUG_TRACE	1	/* java -d1 */
#define DEBUG_POLL	2	/* call JaPoll() */
extern volatile int debug;	/* interpreter.c */

void JaStartWatcher(JNIEnv *env);
/* Before the VM ends; from here on JaCheckExitRequest() does nothing */
void JaStopWatcher(void);
/* After it ended: "***Break" and the reason for the Shell, if it was one */
void JaReportBreak(void);

void JaOpenLoops(JavaVM *vm);
void JaCloseLoops(JavaVM *vm);
/* The same for suspend() and stop(): both reasons have to be gone before
   the loops are closed */
void JaLoopsForThreads(JavaVM *vm, int open);
/* (locking.c, see JaObtainContended() there) */
void JaForgetBoost(void);
void JaChangePri(struct Task *task, int by);

void JaCheckExitRequest(void);

/* The VM ends and the other threads do not end by themselves */
void JaEndBusyThreads(JavaVM *vm);
/* Objects locked by threads that have ended (or by the calling one, if mine
   is set) are unlocked for the threads that wait for them */
void JaFreeLocks(JavaVM *vm, int mine);

/* In main: does the VM have to end (JaExitDue), and does it (JaCheckExitRequest) */
int JaExitDue(void);
int JaMainInterrupted(void);

/* In a thread at a point where it can end: ends it (does not return then) if
   the VM is about to end */
void JaPoll(JNIEnv *env);

/* Has the program set a Runtime.addShutdownHook()? */
int JaHasShutdownHooks(JNIEnv *env);

#endif
