/*
 * File:    srclib/locking.h
 * Project: JAmiga
 *
 * Copyright (C) 2003-2004 Peter Werno
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program; if not, write to the Free Software
 * Foundation, Inc., 59 Temple Place, Suite 330, Boston, MA  02111-1307  USA
 *
 * Peter Werno
 * Alpenroderstr. 26
 * 65936 Frankfurt
 * Germany
 *
 * info -at- jamiga -dot- org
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
        void **taskListHandle;
	struct Task **taskList;
};

#endif

int InitializeLock(JavaVM *vm, JAMIGALOCK *);
int ReleaseLock(JavaVM *vm, JAMIGALOCK *);
int JAmigaLock(JAMIGALOCK *);
int JAmigaUnlock(JAMIGALOCK *);
int JAmigaWait(JAMIGALOCK *);
int JAmigaWaitTime(JAMIGALOCK *, int, int);
int JAmigaNotify(JAMIGALOCK *);
int JAmigaNotifyAll(JAMIGALOCK *);

#endif /* JAMIGA_LOCKING_H */



