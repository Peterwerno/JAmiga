/*
 * File:    src/monitor.h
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
 * The locks of objects (synchronized, wait, notify).
 *
 * Every object used to carry a semaphore and the list of the threads that
 * wait for it: 58 of 82 bytes in front of the fields, though hardly any
 * object is ever locked, and nearly all others only by one thread at a time.
 * Now the handle has one long, the lock word:
 *
 *   0       not locked, never needed a monitor
 *   odd     locked: bits 16-31 = number of the thread (from its lockWord),
 *           bits 1-15 = how many times
 *   even    address of a struct JAmigaSemaphore (locking.h)
 *
 * The lock becomes a semaphore when a second thread wants it, by wait(), and
 * for threads without a number. It stays one until the object is freed.
 * The lock word is only changed under Forbid(). The JIT's stubs (jit68k.c,
 * jitstub.S) do the usual cases themselves, on the PowerPC with lwarx and
 * stwcx.; this fits together as long as Amigas use one processor.
 */

#ifndef JAMIGA_MONITOR_H
#define JAMIGA_MONITOR_H

#include "config.h"
#include "jni.h"
#include "gc.h"
#include "locking.h"
#include "jnienv.h"

#define LOCK_ONCE	2	/* added for each time the thread locks it */
#define LOCK_IS_THIN(word)	((word) & 1)
/* Is the lock word that of the thread with this lockWord? */
#define LOCK_IS_MINE(word, mine)	(LOCK_IS_THIN(word) && (mine) && !(((word) ^ (mine)) >> 16))

/* All return LOCK_OK, or LOCK_NOLOCKERROR if the thread does not have the lock */
int ObjectLock(JNIEnv *env, HEAPHANDLE obj);
int ObjectUnlock(JNIEnv *env, HEAPHANDLE obj);
/* milliseconds < 0: no timeout. Also LOCK_INTERRUPTED, LOCK_MEMERROR */
int ObjectWait(JNIEnv *env, HEAPHANDLE obj, int milliseconds, int nanosecs);
int ObjectNotify(JNIEnv *env, HEAPHANDLE obj, int all);

/* Does the calling thread have the lock? (1/0) */
int ObjectOwned(JNIEnv *env, HEAPHANDLE obj);

/* A new thread gets its number (thrd->lockWord), a finished one returns it */
void AddLockOwner(struct VMThread *thrd);
void RemoveLockOwner(struct VMThread *thrd);

/* The object of this handle is freed */
void FreeMonitor(JavaVM *vm, struct JavaHeapEntry *e);

#endif
