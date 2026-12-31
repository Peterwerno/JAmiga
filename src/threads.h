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
 * What one thread asks of another: suspend(), resume(), stop().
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

/*
 * Java's priorities have no effect, as with the JDK on Linux. Exec does not
 * run a process at all while one with a higher priority works. So a thread
 * above the others stops all programs, even the Shell window on MorphOS, and
 * one below them hardly ever ends: a program with threads of both kinds
 * (NetBeans) took much longer, whatever was done against it (lending
 * priorities to the owners of locks, raising those that wait for long).
 */
void JaYield(void);
#ifdef JAMIGA_JDK17

/* java17/ */
void Java17ClearInterrupted(JNIEnv *env);
void Java17EndThread(JNIEnv *env, jobject thread);
/* A timer for Wait(). thrd is the calling thread or NULL */
struct Java17Timer {
	struct MsgPort *port;
	struct IORequest *request;
	struct VMThread *thrd;
};
unsigned long Java17StartTimer(struct Java17Timer *t, struct VMThread *thrd, long long micros);
void Java17StopTimer(struct Java17Timer *t);
void Java17CloseTimer(struct VMThread *thrd);
/* CTRL-E has come: is it an interrupt()? It may also be left over from an
   unpark(), which must not end a sleep() or wait() */
int Java17Interrupted(struct VMThread *thrd);
#endif

#endif
