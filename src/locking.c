/*
 * File:    srclib/locking.c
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
 * This file implements the locking mechanism. It makes locking generic and
 * usable vie either semaphores or pthread mutexes.
 */

#include <proto/exec.h>
#include <proto/dos.h>
#include <dos/dostags.h>
#include <devices/timer.h>

#include "config.h"
#include "locking.h"
#include "fastsem.h"
#include "gc.h"
#include "jnienv.h"
#include "threads.h"

int init = 1;
struct SignalSemaphore notifySemaphore;

/**
 * Initializes a lock
 *
 * @param lock (JAMIGALOCK *) the generic lock
 */
int InitializeLock(JavaVM *vm, JAMIGALOCK *lock) {
#ifdef LOCK_PTHREAD
	pthread_mutex_init(&(lock->mutex), NULL);
	pthread_cond_init(&(lock->cond_var), NULL);
#else

        if(init) {
            init = 0;
            InitSemaphore(&notifySemaphore);
        }


	// The list of waiting tasks is only allocated by the first wait():
	// most objects are never waited on, and a heap block per object
	// doubled the work of allocating and freeing objects
	lock->waitCount = 0;
	lock->arraySize = 0;
	lock->taskList = NULL;
	InitSemaphore(&(lock->semaphore));
#endif
	return LOCK_OK;
}

/**
 * This method releases a semaphore from memory
 *
 * @param lock (JAMIGALOCK *) the generic lock
 */
int ReleaseLock(JavaVM *vm, JAMIGALOCK *lock) {
#ifdef LOCK_PTHREAD
	pthread_mutex_destroy(&(lock->mutex));
	pthread_cond_destroy(&(lock->cond_var));
#else
        int i;
        struct Task *task;
	if(lock->waitCount) {
            for(i=0; i<lock->waitCount; i++) {
                task = lock->taskList[i];
                lock->taskList[i] = NULL;
                if(task) Signal(task, SIGBREAKF_CTRL_F);
            }
        }
        if(lock->taskList) OSFreeMemory(lock->taskList);
        lock->taskList = NULL;
        lock->arraySize = 0;
#endif
	return LOCK_OK;
}

#ifndef LOCK_PTHREAD
/*
 * Exec runs no process as long as one with a higher priority wants to run. A
 * thread with a low priority that has locked something would then keep the
 * others waiting for as long as a third one works. So whoever has to wait for
 * a semaphore lends its own priority to the thread that has it.
 */
#define MAX_BOOSTS 16
static struct Boost {
	struct Task *task;
	int raised;		/* by so much */
	int waiting;		/* tasks that did that */
} boosts[MAX_BOOSTS];

static struct Boost *BoostOf(struct Task *task) {
	int i;

	for(i = 0; i < MAX_BOOSTS; i++) if(boosts[i].task == task) return &boosts[i];
	return NULL;
}

void JaObtainContended(struct SignalSemaphore *s) {
	struct Task *me = FindTask(NULL), *owner;
	struct Boost *b = NULL;
	int by;

	Forbid();
	owner = s->ss_Owner;
	if(owner && owner != me && (by = me->tc_Node.ln_Pri - owner->tc_Node.ln_Pri) > 0) {
		b = BoostOf(owner);
		if(!b && (b = BoostOf(NULL)) != NULL) {
			b->task = owner;
			b->raised = b->waiting = 0;
		}
		if(b) {
			b->waiting++;
			b->raised += by;
			SetTaskPri(owner, me->tc_Node.ln_Pri);
		}
	}
	if(b) {
		// (Forbid() ends while it waits)
		ObtainSemaphore(s);
		// The owner may have ended: then JaForgetBoost() was called
		if(b->task == owner && --b->waiting == 0) {
			b->task = NULL;
			SetTaskPri(owner, owner->tc_Node.ln_Pri - b->raised);
		}
		Permit();
		return;
	}
	Permit();
	ObtainSemaphore(s);
}

/* The calling thread ends */
void JaForgetBoost(void) {
	struct Task *me = FindTask(NULL);
	struct Boost *b;

	Forbid();
	b = BoostOf(me);
	if(b) {
		b->task = NULL;
		SetTaskPri(me, me->tc_Node.ln_Pri - b->raised);
	}
	Permit();
}

/* Changes a task's own priority (not what it has borrowed) */
void JaChangePri(struct Task *task, int by) {
	struct Boost *b;
	int lent;

	Forbid();
	b = BoostOf(task);
	if(b) {
		lent = by > b->raised ? b->raised : by;
		b->raised -= lent;
		by -= lent;
	}
	SetTaskPri(task, task->tc_Node.ln_Pri + by);
	Permit();
}

/*
 * vamos, which runs the tests on Linux, ignores ObtainSemaphore() if another
 * task has the semaphore: then try again until it is free. (With a real exec
 * the task is always the owner afterwards.)
 */
static void ObtainLock(struct SignalSemaphore *s) {
	SemObtain(s);
	while(s->ss_Owner != FindTask(NULL)) {
		Delay(1);
		SemObtain(s);
	}
}
#endif

/**
 * This method locks on a semaphore/mutex
 *
 * @param lock (JAMIGALOCK *) the generic lock
 */
int JAmigaLock(JAMIGALOCK *lock) {
#ifdef LOCK_PTHREAD
	int retVal = pthread_mutex_lock(&(lock->mutex));
	if(retVal) return LOCK_MEMERROR;
#else
/*        if(lock->semaphore.ss_Owner && (lock->semaphore.ss_Owner != FindTask(NULL))) {
            Printf("Trying to obtain Semaphore that is held by different Process\n");
        }
*/
	ObtainLock(&(lock->semaphore));
#endif
	return LOCK_OK;
}

/**
 * This method unlocks a semaphore/mutex
 *
 * @param lock (JAMIGALOCK *) the generic lock
 */
int JAmigaUnlock(JAMIGALOCK *lock) {
#ifdef LOCK_PTHREAD
	int retVal = pthread_mutex_unlock(&(lock->mutex));
	if(retVal) return LOCK_NOLOCKERROR;
#else
	SemRelease(&(lock->semaphore));
#endif
	return LOCK_OK;
}

#ifndef LOCK_PTHREAD
int JaExitDue(void);              /* ctrlc.c */
void JaCheckExitRequest(void);
int JaMainInterrupted(void);

/**
 * Waits on a lock until JAmigaNotify/NotifyAll, an interrupt (CTRL-E) or,
 * if milliseconds >= 0, a timeout from timer.device. The calling task
 * must own the lock. All nesting levels of the semaphore are released
 * while waiting (Object.wait() inside nested synchronized blocks) and
 * taken again afterwards.
 *
 * The timeout used to be a helper process per wait that was removed with
 * RemTask() afterwards, which leaked it and could crash the system.
 *
 * @param lock (JAMIGALOCK *) the generic lock
 * @param milliseconds (int) the timeout, or -1 to wait without timeout
 * @param nanosecs (int) additional nanoseconds
 * @param interruptible (int) 0: only a notify or the timeout end the wait
 * @param thrd (struct VMThread *) of the calling thread: ends at once if it was interrupted or stopped before; or NULL
 * @return LOCK_OK, LOCK_INTERRUPTED, LOCK_NOLOCKERROR or LOCK_MEMERROR
 */
static int WaitOnLock(JAMIGALOCK *lock, int milliseconds, int nanosecs, int interruptible, struct VMThread *thrd) {
	int i, j, nest, waiting, leave = 0;
	ULONG interrupt = interruptible ? SIGBREAKF_CTRL_E : 0;
	ULONG sig, waitMask = SIGBREAKF_CTRL_F | interrupt;
	struct Task *myTask = FindTask(NULL);
	struct Task **newArray;
	struct Task **help;
	struct MsgPort *timerPort = NULL;
	struct timerequest *timerReq = NULL;
	int timerOpen = 0;

	if(myTask != lock->semaphore.ss_Owner) return LOCK_NOLOCKERROR;

	// Make sure the list of waiting tasks is large enough
	if(lock->waitCount >= lock->arraySize) {
		newArray = OSAllocMemory(sizeof(struct Task *) * (lock->arraySize + JAMIGA_INITIAL_WAITING_SIZE));
		if(!newArray) return LOCK_MEMERROR;
		for(i=0; i<lock->arraySize; i++)
			newArray[i] = lock->taskList[i];
		help = lock->taskList;
		lock->taskList = newArray;
		if(help) OSFreeMemory(help);
		lock->arraySize += JAMIGA_INITIAL_WAITING_SIZE;
	}

	// Timer for timed waits (zero means: just yield to waiting tasks)
	if(milliseconds >= 0) {
		timerPort = CreateMsgPort();
		if(timerPort) timerReq = (struct timerequest *)CreateIORequest(timerPort, sizeof(struct timerequest));
		if(timerReq && !OpenDevice(TIMERNAME, UNIT_MICROHZ, (struct IORequest *)timerReq, 0)) {
			timerOpen = 1;
			timerReq->tr_node.io_Command = TR_ADDREQUEST;
			timerReq->tr_time.tv_secs = milliseconds / 1000;
			timerReq->tr_time.tv_micro = (milliseconds % 1000) * 1000 + nanosecs / 1000;
			if(!timerReq->tr_time.tv_secs && !timerReq->tr_time.tv_micro) timerReq->tr_time.tv_micro = 1;
			waitMask |= 1L << timerPort->mp_SigBit;
		}
	}

	// Register as waiting, release the lock completely and wait
	lock->taskList[lock->waitCount++] = myTask;
	SetSignal(0L, SIGBREAKF_CTRL_F | interrupt);
	if(thrd && (thrd->interrupted || (thrd->requests & THREAD_STOP))) Signal(myTask, SIGBREAKF_CTRL_E);
	if(timerOpen) SendIO((struct IORequest *)timerReq);
	nest = lock->semaphore.ss_NestCount;
	for(i=0; i<nest; i++) SemRelease(&(lock->semaphore));

	if(milliseconds >= 0 && !timerOpen) {
		// No timer: at least do not block forever
		Delay(milliseconds / 20 + 1);
		sig = SetSignal(0L, 0L) & waitMask;
	}
	else for(;;) {
		sig = Wait(waitMask);
		// Main is also woken by a CTRL-C and by System.exit() in another
		// thread. If the program goes on (shutdown hooks), so does the wait
		if(sig != SIGBREAKF_CTRL_E || JaMainInterrupted()) break;
		if((leave = JaExitDue()) != 0) break;
		// The hooks' thread was started meanwhile, which waits, too, and
		// clears CTRL-F
		Forbid();
		for(i=0, waiting=0; i<lock->waitCount; i++)
			if(lock->taskList[i] == myTask) waiting = 1;
		Permit();
		if(!waiting) {
			sig = SIGBREAKF_CTRL_F;
			break;
		}
	}

	if(!leave) for(i=0; i<nest; i++) ObtainLock(&(lock->semaphore));

	// Remove this task from the list again (if nobody else did)
	for(i=0; !leave && i<lock->waitCount; i++) {
		if(lock->taskList[i] == myTask) {
			for(j=i; j<lock->waitCount-1; j++) {
				lock->taskList[j] = lock->taskList[j+1];
			}
			lock->waitCount--;
			lock->taskList[lock->waitCount] = NULL;
			break;
		}
	}

	if(timerOpen) {
		if(!CheckIO((struct IORequest *)timerReq)) AbortIO((struct IORequest *)timerReq);
		WaitIO((struct IORequest *)timerReq);
		CloseDevice((struct IORequest *)timerReq);
	}
	if(timerReq) DeleteIORequest((struct IORequest *)timerReq);
	if(timerPort) DeleteMsgPort(timerPort);

	SetSignal(0L, SIGBREAKF_CTRL_F);
	// The VM ends, which main can do without the lock
	if(leave) JaCheckExitRequest();
	if(sig & SIGBREAKF_CTRL_E) {
		SetSignal(0L, SIGBREAKF_CTRL_E);
		return LOCK_INTERRUPTED;
	}
	return LOCK_OK;
}
#endif

/**
 * This method waits for a signal on a lock/semaphore
 *
 * @param lock (JAMIGALOCK *) the generic lock
 */
int JAmigaWait(JAMIGALOCK *lock) {
#ifdef LOCK_PTHREAD
	int retVal = pthread_cond_wait(&(lock->cond_var), &(lock->mutex));
	if(retVal) {
		switch(retVal) {
			case ETIMEDOUT:
				return LOCK_TIMEOUT;
			case EINVAL:
				return LOCK_NOLOCKERROR;
		}
	}
	return LOCK_OK;
#else
	return WaitOnLock(lock, -1, 0, 1, NULL);
#endif
}

/**
 * This method Waits for a signal on a lock/semaphore
 *
 * @param lock (JAMIGALOCK *) the generic lock
 * @param milliseconds (int) the number of milliseconds
 * @param nanosecs (int) additional number of nanosecs
 */
int JAmigaWaitTime(JAMIGALOCK *lock, int milliseconds, int nanosecs) {
#ifdef LOCK_PTHREAD
	struct timespec timeSpec;
	int retVal;

	timeSpec.seconds = milliseconds / 1000;
	timeSpec.nanoseconds = nanosecs + ((milliseconds % 1000) * 1000);

	retVal = pthread_cond_timedwait(&(lock->cond_var), &(lock->mutex), timeSpec);

	if(retVal) {
		switch(retVal) {
			case ETIMEDOUT:
				return LOCK_TIMEOUT;
			case EINVAL:
				return LOCK_NOLOCKERROR;
		}
	}
	return LOCK_OK;
#else
	if(milliseconds < 0) milliseconds = 0;
	return WaitOnLock(lock, milliseconds, nanosecs, 1, NULL);
#endif
}

/**
 * Object.wait(): like JAmigaWait() or, if milliseconds >= 0, JAmigaWaitTime()
 *
 * @param lock (JAMIGALOCK *) the generic lock
 * @param milliseconds (int) the number of milliseconds
 * @param nanosecs (int) additional number of nanosecs
 * @param thrd (struct VMThread *) the calling thread
 */
int JAmigaWaitThread(JAMIGALOCK *lock, int milliseconds, int nanosecs, struct VMThread *thrd) {
#ifdef LOCK_PTHREAD
	return milliseconds < 0 ? JAmigaWait(lock) : JAmigaWaitTime(lock, milliseconds, nanosecs);
#else
	return WaitOnLock(lock, milliseconds, nanosecs, 1, thrd);
#endif
}

/**
 * Like JAmigaWait(), but only JAmigaNotify() ends it: for the VM's own locks
 *
 * @param lock (JAMIGALOCK *) the generic lock
 */
int JAmigaWaitNotify(JAMIGALOCK *lock) {
#ifdef LOCK_PTHREAD
	return JAmigaWait(lock);
#else
	return WaitOnLock(lock, -1, 0, 0, NULL);
#endif
}

/**
 * This method notifies one of the waiting threads. Generally, it will
 * notify the one that has been waiting the longest time by notifying the
 * first entry in the queue.
 *
 * @param lock (JAMIGALOCK *) the generic lock
 */
int JAmigaNotify(JAMIGALOCK *lock) {
#ifdef LOCK_PTHREAD
	int retVal = pthread_cond_signal(&(lock->cond_var));
	if(retVal) return LOCK_NOLOCKERROR;
#else
	// First check, if we actually own the semaphore!
	struct Task *myTask = FindTask(NULL);
	struct Task *waitTask = NULL;
	int i;

	if(myTask != lock->semaphore.ss_Owner) return LOCK_NOLOCKERROR;

	// Determine destination task and remove it from the list !!!
	if(lock->waitCount > 0) {
		waitTask = lock->taskList[0];
		for(i=0; i<lock->waitCount-1; i++) {
			lock->taskList[i] = lock->taskList[i+1];
		}
		lock->waitCount--;
		lock->taskList[lock->waitCount] = NULL;

		// send off notification:
//                Printf(">> Task %lx now signalling to task %lx\n", (int)FindTask(NULL), (int)waitTask);
                if(waitTask) Signal(waitTask, SIGBREAKF_CTRL_F);
	}
#endif
	return LOCK_OK;
}

/**
 * This method notifies all the waiting threads.
 *
 * @param lock (JAMIGALOCK *) the generic lock
 */
int JAmigaNotifyAll(JAMIGALOCK *lock) {
#ifdef LOCK_PTHREAD
	int retVal = pthread_cond_broadcast(&(lock->cond_var));
	if(retVal) return LOCK_NOLOCKERROR;
#else
	struct Task *myTask = FindTask(NULL);
	int retVal = 0;

	if(myTask != lock->semaphore.ss_Owner) return LOCK_NOLOCKERROR;

	while(lock->waitCount > 0) {
		retVal = JAmigaNotify(lock);
		if(retVal != LOCK_OK) return retVal;
	}

#endif
	return LOCK_OK;
}


