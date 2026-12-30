/*
 * File:    srclib/locking.h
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
 * This file defines methods and structures that are required for locking
 */

#ifndef JAMIGA_LOCKING_H
#define JAMIGA_LOCKING_H

#include "config.h"
#include "jni.h"

#define LOCK_OK				0
#define LOCK_INITERROR		1
#define LOCK_NOLOCKERROR	2
#define LOCK_MEMERROR		3
#define LOCK_TIMEOUT			4
#define LOCK_INTERRUPTED        5

#if (JA_TARGETOS == MACOSX) || (JA_TARGETOS == LINUX) || defined(JA_USE_THREADS)
#include <pthread.h>
#define JAMIGALOCK	struct JAmigaLock
#define LOCK_PTHREAD

struct JAmigaLock {
	pthread_mutex_t mutex;
	pthread_cond_t cond_var;
};

#else
#include <proto/exec.h>
#include <proto/dos.h>
#define JAMIGALOCK	struct JAmigaSemaphore
#undef LOCK_PTHREAD

#define JAMIGA_INITIAL_WAITING_SIZE	4

struct JAmigaSemaphore {
	struct SignalSemaphore semaphore;
	int waitCount;
	int arraySize;
	struct Task **taskList;	    // NULL until the first wait()
};

#endif

int InitializeLock(JavaVM *vm, JAMIGALOCK *);
int ReleaseLock(JavaVM *vm, JAMIGALOCK *);
int JAmigaLock(JAMIGALOCK *);
int JAmigaUnlock(JAMIGALOCK *);
int JAmigaWait(JAMIGALOCK *);
struct VMThread;
int JAmigaWaitThread(JAMIGALOCK *lock, int milliseconds, int nanosecs, struct VMThread *thrd);
int JAmigaWaitTime(JAMIGALOCK *, int, int);
int JAmigaWaitNotify(JAMIGALOCK *);
int JAmigaNotify(JAMIGALOCK *);
int JAmigaNotifyAll(JAMIGALOCK *);

#endif /* JAMIGA_LOCKING_H */



