/*
 * File:    srclib/locking.c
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
 * This file implements the locking mechanism. It makes locking generic and
 * usable vie either semaphores or pthread mutexes.
 */

#include <proto/exec.h>
#include <proto/dos.h>
#include <dos/dostags.h>

#include "config.h"
#include "locking.h"
#include "gc.h"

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
	int i;
	HEAPHANDLE h;
	//lock->semaphore = {0};

        if(init) {
            init = 0;
            InitSemaphore(&notifySemaphore);
        }


	lock->waitCount = 0;
	lock->arraySize = JAMIGA_INITIAL_WAITING_SIZE;
	InitSemaphore(&(lock->semaphore));
	h = RequestHeapMem(*vm, sizeof(struct Task *) * JAMIGA_INITIAL_WAITING_SIZE, MEM_STATUS_ALWAYSREACHED | MEM_STATUS_LOCKED | MEM_STATUS_DONOTLOCK);

	if(h)
		lock->taskList = GetHeapAddress(*vm, h);
	else
		lock->taskList = NULL;

        lock->taskListHandle = h;


	if(lock->taskList)
		for(i=0; i<JAMIGA_INITIAL_WAITING_SIZE; lock->taskList[i++] = NULL);
	else
		lock->arraySize = 0;

	if(!lock->taskList) return LOCK_INITERROR;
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
        ReleaseHeapMem(*vm, lock->taskListHandle);
#endif
	return LOCK_OK;
}

int lockCount = 0;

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
	ObtainSemaphore(&(lock->semaphore));
        Forbid();
        lockCount++;
        Permit();
//        Printf(">>Lock Count is: %ld\n", lockCount);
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
	ReleaseSemaphore(&(lock->semaphore));
        Forbid();
        lockCount--;
        Permit();
//        Printf(">>lock Count is: %ld\n", lockCount);
#endif
	return LOCK_OK;
}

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
#else
	// First check, if we have the lock at all ...
	int i,j,sig;
	struct Task *myTask = FindTask(NULL);
	struct Task **newArray;
	struct Task **help;

	if(myTask != lock->semaphore.ss_Owner) return LOCK_NOLOCKERROR;

	// When we get here, we DO have a lock, so create a MessagePort and
	// add it to the list of listening ports
	// FIRST: Make sure the array is large enough
	if(lock->waitCount >= lock->arraySize) {
                Printf("!!!!!!!!!!!!!!!!!!!! Should never get here !!!!!!!!!!!!!!\n");
		newArray = OSAllocMemory(sizeof(struct Task *) * (lock->arraySize + JAMIGA_INITIAL_WAITING_SIZE));
		if(!newArray) return LOCK_MEMERROR;
		for(i=0; i<lock->arraySize; i++)
			newArray[i] = lock->taskList[i];
		help = lock->taskList;
		lock->taskList = newArray;
		OSFreeMemory(help);
		lock->arraySize += JAMIGA_INITIAL_WAITING_SIZE;
	}

	// SECOND: Add this task to the list of ports, release the semaphore and WAIT
	lock->taskList[lock->waitCount++] = myTask;
//        Printf("Task %lx Wait untimed\n", (int)myTask);
        SetSignal(0L, SIGBREAKF_CTRL_F);
        SetSignal(0L, SIGBREAKF_CTRL_E);
	ReleaseSemaphore(&(lock->semaphore));
        sig = Wait(SIGBREAKF_CTRL_F | SIGBREAKF_CTRL_E);
	ObtainSemaphore(&(lock->semaphore));

	// Just in case, remove the task from the list again:
	for(i=0; i<lock->waitCount; i++) {
		if(lock->taskList[i] == myTask) {
			for(j=i; j<lock->waitCount-1; j++) {
				lock->taskList[j] = lock->taskList[j+1];
			}
			lock->waitCount--;
			lock->taskList[lock->waitCount] = NULL;
			break;
		}
	}

	// Now that we are sure the port is not known to anyone anymore, check
        // remove signal
        SetSignal(0L, SIGBREAKF_CTRL_F);
        if(sig & SIGBREAKF_CTRL_E) {
            SetSignal(0L, SIGBREAKF_CTRL_E);
            return LOCK_INTERRUPTED;
        }
#endif
	return LOCK_OK;
}

#ifndef LOCK_PTHREAD
/** Required to transfer data over to the subtask */
struct Task *initTask;
int initTicks;

/**
 * This method is required when on an Amiga OS for sending a message if a
 * certain waiting-period has passed.
 *
 * @param port (struct MsgPort *) the port to send a message to
 * @param ticks (int) the number of "ticks" to wait
 */
#if JA_TARGETOS == JA_CLASSIC
void __saveds JAmigaNotifyProcess() {
#else
void JAmigaNotifyProcess() {
#endif
	struct Task *task = initTask;
	int ticks = initTicks;

	// Send init OK message
        Signal(task, SIGBREAKF_CTRL_D);
	Delay(ticks);
        Signal(task, SIGBREAKF_CTRL_F);
	// Once this is done, wait forever, to be removed
	Wait(0L);
}

#endif

/**
 * This method Waits for a signal on a lock/semaphore
 *
 * @param lock (JAMIGALOCK *) the generic lock
 * @param milliseconds (int) the number of milliseconds
 * @oaran nanosecs (int) additional number of nanosecs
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
#else
	// First check, if we have the lock at all ...
	int i,j, sig;
	struct Task *myTask = FindTask(NULL);
	struct Process *subProc = NULL;
	struct Task **newArray;
	struct Task **help;

	if(myTask != lock->semaphore.ss_Owner) return LOCK_NOLOCKERROR;

	// When we get here, we DO have a lock, so create a MessagePort and
	// add it to the list of listening ports
	// FIRST: Make sure the array is large enough
	if(lock->waitCount >= lock->arraySize) {
                Printf("!!!!!!!!!!!!!!!!!!!! Should never get here !!!!!!!!!!!!!!\n");
		newArray = OSAllocMemory(sizeof(struct Task *) * (lock->arraySize + JAMIGA_INITIAL_WAITING_SIZE));
		if(!newArray) return LOCK_MEMERROR;
		for(i=0; i<lock->arraySize; i++)
			newArray[i] = lock->taskList[i];
		help = lock->taskList;
		lock->taskList = newArray;
		OSFreeMemory(help);
		lock->arraySize += JAMIGA_INITIAL_WAITING_SIZE;
	}

	// SECOND: Add this task to the list of tasks, release the semaphore and WAIT
	lock->taskList[lock->waitCount++] = myTask;
        ObtainSemaphore(&notifySemaphore);
	initTask = myTask;
	initTicks = milliseconds / 20;
	subProc = CreateNewProcTags(NP_Entry, (int)&JAmigaNotifyProcess);
	// Wait for OKmessage from subtask
	if(subProc) {
            Wait(SIGBREAKF_CTRL_D | SIGBREAKF_CTRL_E);
	}
        ReleaseSemaphore(&notifySemaphore);
        SetSignal(0L, SIGBREAKF_CTRL_D);
//        SetSignal(0L, SIGBREAKF_CTRL_E);
        SetSignal(0L, SIGBREAKF_CTRL_F);
//        Printf("Task %lx now Waiting timed !!\n", (int)myTask);
	// Okay, now wait for anything ...
	ReleaseSemaphore(&(lock->semaphore));
        sig = Wait(SIGBREAKF_CTRL_E | SIGBREAKF_CTRL_F);

	ObtainSemaphore(&(lock->semaphore));
	// Just in case, remove the port from the list again:
	for(i=0; i<lock->waitCount; i++) {
		if(lock->taskList[i] == myTask) {
			for(j=i; j<lock->waitCount-1; j++) {
				lock->taskList[j] = lock->taskList[j+1];
			}
			lock->waitCount--;
			lock->taskList[lock->waitCount] = NULL;
			break;
		}
	}

	// Remove child process:
	if(subProc) {
		Forbid();
		RemTask(&(subProc->pr_Task));
		Permit();
	}

	// Now that we are sure the port is not known to anyone anymore, check
        // clear signal
        SetSignal(0L, SIGBREAKF_CTRL_F);
        if(sig & SIGBREAKF_CTRL_E) {
            SetSignal(0L, SIGBREAKF_CTRL_E);
            return LOCK_INTERRUPTED;
        }
#endif

	return LOCK_OK;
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


