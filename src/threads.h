/*
 * File:    src/threads.h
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
 * What one thread asks of another: suspend(), resume(), stop(), and the
 * priorities.
 *
 * suspend() and stop() only leave a note in the other thread's struct
 * VMThread. The thread itself looks at it in JaPoll() (see ctrlc.h: loops
 * and calls get there only while they are "open"), and after a wait() or a
 * sleep(). It never happens in the middle of a byte code or while a
 * function of the VM works.
 */

#ifndef JAMIGA_THREADS_H
#define JAMIGA_THREADS_H

#include "config.h"
#include "jni.h"
#include "jnienv.h"

/* bits of VMThread.requests */
#define THREAD_SUSPEND	1	/* suspend() was called ... */
#define THREAD_PARKED	2	/* ... and the thread has stopped */
#define THREAD_STOP	4	/* throw VMThread.stopWith */
#define THREAD_ENDING	8	/* stop() has no effect any more */
#define THREAD_WAITS	16	/* in wait() or sleep(), looks when it wakes up */

/* The process that looks for CTRL-C and lifts starving threads, above the base */
#define WATCHER_PRI 4

/* In a new struct VMThread */
void JaInitThread(struct VMThread *thrd);
/* Is there a note that a thread has not seen yet? (the loops stay open) */
int JaUnseenRequests(JavaVM *vm);
/* The thread ends */
void JaEndRequests(JavaVM *vm, struct VMThread *thrd);

/*
 * The thread itself: does what others have asked it to do. Afterwards an
 * exception may be pending (then the result is 1).
 */
int JaRequests(JNIEnv *env);
/* Around a wait that a stop() ends; JaWaitEnds() is JaRequests(), too */
void JaWaitBegins(JNIEnv *env);
int JaWaitEnds(JNIEnv *env);

/* Calling thread -> thread with this java.lang.Thread */
void JaSuspend(JNIEnv *env, HEAPHANDLE thread);
void JaResume(JNIEnv *env, HEAPHANDLE thread);
void JaStop(JNIEnv *env, HEAPHANDLE thread, HEAPHANDLE throwable);

/* Priorities: Java's 1 to 3 is one below main's process, 4 to 6 the same,
   7 to 10 one above */
int JaThreadLevel(int priority);
extern int jamigaBasePri;
void JaSetPriority(JNIEnv *env, HEAPHANDLE thread, int priority);

/*
 * Exec does not run a process at all while one with a higher priority works.
 * The process of ctrlc.c calls this a few times per second: threads that
 * wait for the processor behind others of this VM come first for a moment.
 * Returns if there are any; then JaLowerLifted() has to follow.
 */
int JaLiftStarving(JavaVM *vm);
void JaLowerLifted(JavaVM *vm);

void JaYield(void);

#endif
