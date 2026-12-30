/*
 * File:    src/monitor.c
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
 * This file implements the locks of objects, see monitor.h
 */

#include <proto/exec.h>
#include <proto/dos.h>

#include "monitor.h"
#include "fastsem.h"

/* The threads by their numbers (0 is not used). Threads beyond that work,
   too, but each object they lock needs a semaphore. */
#define MAX_LOCK_OWNERS 256
static struct Task *lockOwners[MAX_LOCK_OWNERS];

void AddLockOwner(struct VMThread *thrd) {
	int i;

	Forbid();
	for(i = 1; i < MAX_LOCK_OWNERS && lockOwners[i]; i++);
	if(i < MAX_LOCK_OWNERS) {
		lockOwners[i] = thrd->systemTask;
		thrd->lockWord = ((unsigned long)i << 16) | LOCK_ONCE | 1;
	}
	else thrd->lockWord = 0;
	Permit();
}

void RemoveLockOwner(struct VMThread *thrd) {
	Forbid();
	if(thrd->lockWord) lockOwners[thrd->lockWord >> 16] = NULL;
	thrd->lockWord = 0;
	Permit();
}

static __inline__ unsigned long MyLockWord(JNIEnv *env) {
	struct VMThread *thrd = (struct VMThread *)(*env)->reserved1;

	// (none while the VM is being created)
	return thrd ? thrd->lockWord : 0;
}

/*
 * The semaphore of an object. If it has none yet, it gets one, which is
 * locked by the same thread as often as the lock word says. NULL: no memory.
 */
static JAMIGALOCK *Monitor(struct JavaHeapEntry *e) {
	JAMIGALOCK *m;
	unsigned long word = e->lockWord;
	struct Task *owner;
	int count;

	if(word && !LOCK_IS_THIN(word)) return (JAMIGALOCK *)word;

	// before Forbid(): this may have to wait
	m = (JAMIGALOCK *)OSAllocMemory(sizeof(JAMIGALOCK));
	if(!m) return NULL;
	InitializeLock(NULL, m);

	FastForbid();
	word = e->lockWord;
	if(word && !LOCK_IS_THIN(word)) {
		// another thread was faster
		FastPermit();
		OSFreeMemory(m);
		return (JAMIGALOCK *)word;
	}
	if(word && (owner = lockOwners[word >> 16]) != NULL) {
		count = (word & 0xFFFF) / LOCK_ONCE;
		m->semaphore.ss_Owner = owner;
		m->semaphore.ss_NestCount = count;
		m->semaphore.ss_QueueCount = count - 1;
	}
	e->lockWord = (unsigned long)m;
	FastPermit();
	return m;
}

int ObjectLock(JNIEnv *env, HEAPHANDLE obj) {
	struct JavaHeapEntry *e = (struct JavaHeapEntry *)obj;
	unsigned long mine = MyLockWord(env), word;
	JAMIGALOCK *m;

	for(;;) {
		FastForbid();
		word = e->lockWord;
		if(!word && mine) {
			e->lockWord = mine;
			FastPermit();
			return LOCK_OK;
		}
		if(LOCK_IS_MINE(word, mine) && (word & 0xFFFF) != 0xFFFF) {
			e->lockWord = word + LOCK_ONCE;
			FastPermit();
			return LOCK_OK;
		}
		FastPermit();
		m = Monitor(e);
		if(m) return JAmigaLock(m);
		// No memory for a semaphore: the other thread may unlock the
		// object, or there may be some again
		Delay(1);
	}
}

int ObjectUnlock(JNIEnv *env, HEAPHANDLE obj) {
	struct JavaHeapEntry *e = (struct JavaHeapEntry *)obj;
	unsigned long mine = MyLockWord(env), word;
	JAMIGALOCK *m;

	FastForbid();
	word = e->lockWord;
	if(LOCK_IS_MINE(word, mine)) {
		e->lockWord = (word == mine) ? 0 : word - LOCK_ONCE;
		FastPermit();
		return LOCK_OK;
	}
	FastPermit();
	if(!word || LOCK_IS_THIN(word)) return LOCK_NOLOCKERROR;
	m = (JAMIGALOCK *)word;
	if(m->semaphore.ss_Owner != FindTask(NULL)) return LOCK_NOLOCKERROR;
	return JAmigaUnlock(m);
}

int ObjectOwned(JNIEnv *env, HEAPHANDLE obj) {
	unsigned long word = ((struct JavaHeapEntry *)obj)->lockWord;

	if(!word) return 0;
	if(LOCK_IS_THIN(word)) return LOCK_IS_MINE(word, MyLockWord(env)) ? 1 : 0;
	return ((JAMIGALOCK *)word)->semaphore.ss_Owner == FindTask(NULL);
}

int ObjectWait(JNIEnv *env, HEAPHANDLE obj, int milliseconds, int nanosecs) {
	JAMIGALOCK *m;

	if(!ObjectOwned(env, obj)) return LOCK_NOLOCKERROR;
	m = Monitor((struct JavaHeapEntry *)obj);
	if(!m) return LOCK_MEMERROR;
	return JAmigaWaitThread(m, milliseconds < 0 ? -1 : milliseconds, nanosecs, (struct VMThread *)(*env)->reserved1);
}

int ObjectNotify(JNIEnv *env, HEAPHANDLE obj, int all) {
	struct VMThread *thrd = (struct VMThread *)(*env)->reserved1;
	unsigned long word;

	if(!ObjectOwned(env, obj)) return LOCK_NOLOCKERROR;
	// This thread itself is about to wait for the object, see
	// JAmiga_java_lang_VMObject_wait()
	if(thrd && thrd->currentLock == obj) {
		thrd->currentLock = NULL;
		if(!all) return LOCK_OK;
	}
	word = ((struct JavaHeapEntry *)obj)->lockWord;
	// Without a semaphore nobody waits. (One that another thread makes just
	// now is only for the lock: wait() needs that first.)
	if(LOCK_IS_THIN(word)) return LOCK_OK;
	return all ? JAmigaNotifyAll((JAMIGALOCK *)word) : JAmigaNotify((JAMIGALOCK *)word);
}

void FreeMonitor(JavaVM *vm, struct JavaHeapEntry *e) {
	unsigned long word = e->lockWord;

	e->lockWord = 0;
	if(!word || LOCK_IS_THIN(word)) return;
	ReleaseLock(vm, (JAMIGALOCK *)word);
	OSFreeMemory((JAMIGALOCK *)word);
}
