/*
 * File:    Monitor.cpp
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
 * Implement the Monitor class. The Monitor Class is Amiga specific as
 * it has to reassemble the monitor available un unixish machines
 */

#include <stdio.h>
#include "Monitor.h"

#ifdef __AMIGA__
#include <proto/exec.h>
#include <proto/alib.h>
//#include <clib/exec_protos.h>
//#include <clib/alib_protos.h>

// Create a new instance of Monitor

Monitor::Monitor() {
	mySem = new struct SignalSemaphore;
	if(mySem) {
		InitSemaphore(mySem);
	}
	holdLock = 0L;
	lockCount = 0;

	waiting = new struct Message *[MONITOR_INITIAL_WAIT_THRESHOLD];
	if(!waiting) {
		delete mySem;
		mySem = NULL;
	}

	waitCount = 0;
	waitThreshold = MONITOR_INITIAL_WAIT_THRESHOLD;
}

// Remove Monitor from memory

Monitor::~Monitor() {
	if(holdLock != 0L) {
		Forbid();
		printf("Still a lock on this monitor !!!!\n");
		Permit();
	}
	if(waiting) {
		Forbid();
		printf("Remove waiting look\n");
		Permit();
		for(int i=0; i<waitCount; i++) {
			ReplyMsg(waiting[i]);
		}
		delete[] waiting;
	}
	Forbid();
	printf("Removing Semaphore\n");
	Permit();
	if(mySem) delete mySem;
	mySem = NULL;
}

// monitorEnter: Obtain a monitor

int Monitor::monitorEnter(unsigned long threadID) {
	ObtainSemaphore(mySem);
	holdLock = threadID;
	lockCount++;
	return MONITOR_NO_ERR;
}

// monitorExit: Release a monitor

int Monitor::monitorExit(unsigned long threadID) {
	if(threadID != holdLock) return MONITOR_ERR_NOLOCK;
	lockCount--;
	if(lockCount == 0) holdLock = 0L;
	ReleaseSemaphore(mySem);
	return MONITOR_NO_ERR;
}

// wait: wait for a signal

int Monitor::wait(unsigned long threadID) {
	if(threadID != holdLock) return MONITOR_ERR_NOLOCK;
	struct Message *waitMsg = new struct Message;
	if(!waitMsg) return MONITOR_ERR_NOMEM;
	MsgPort *myPort = CreatePort(NULL, 0);
	if(!myPort) {
		delete waitMsg;
		return MONITOR_ERR_NOMEM;
	}
	waitMsg->mn_Length = sizeof(struct Message);
	waitMsg->mn_ReplyPort = myPort;
	waitMsg->mn_Node.ln_Name = NULL;
	addMessage(waitMsg);

	int success = monitorExit(threadID);
	// COME BACK !!!! Add error checking !!!

	struct Message *reply = NULL;
	while(reply != waitMsg) {
		reply = WaitPort(myPort);
		if(reply != waitMsg)
			while((reply) && (reply != waitMsg)) reply = GetMsg(myPort);
	}
	while(GetMsg(myPort));
	DeletePort(myPort);
	delete waitMsg;

	// Okay, I was notified. Now wait for semaphore again!!!!
	return monitorEnter(threadID);
}

// wait with timeout: wait but only for a given amount of time!

int Monitor::wait(unsigned long threadID, unsigned long ticks) {
	return MONITOR_ERR_NOLOCK;	// COME BACK !!!!
}

// notify: notify the next waiting thread

int Monitor::notify(unsigned long threadID) {
	// Check if a semaphore is available
	if(threadID != holdLock) return MONITOR_ERR_NOLOCK;

	// Okay, we hold the semaphore :)
	if(waitCount > 0) {
		Forbid();
		struct Message *replyMsg = waiting[0];
		for(int i=0; i<waitCount-1; i++) waiting[i] = waiting[i+1];
		waitCount--;
		Permit();

		ReplyMsg(replyMsg);
	}

	return MONITOR_NO_ERR;
}

// notifyAll: notify all waiting threads

int Monitor::notifyAll(unsigned long threadID) {
	// Check if a semaphore is available
	if(threadID != holdLock) return MONITOR_ERR_NOLOCK;

	// Okay, signal all ...

	Forbid();
	for(int i=0; i<waitCount; i++) ReplyMsg(waiting[i]);
	waitCount = 0;
	Permit();
	return MONITOR_NO_ERR;
}

// addMessage: Add a message to the waiting list

void Monitor::addMessage(struct Message *msg) {
	Forbid();
	if(waitCount >= waitThreshold) {
		// Increase size
		struct Message **newPtr = new struct Message *[waitThreshold + MONITOR_INITIAL_WAIT_THRESHOLD];
		for(int i=0; i<waitCount; i++) newPtr[i] = waiting[i];
		struct Message **helper = waiting;
		waiting = newPtr;
		delete[] helper;
		waitThreshold += MONITOR_INITIAL_WAIT_THRESHOLD;
	}

	waiting[waitCount++] = msg;
	Permit();
}

// releaseAllLocks: Shutdown sequence makes sure no thread is waiting

void Monitor::releaseAllLocks() {
	for(int i=0; i<waitCount; i++) {
		ReplyMsg(waiting[i]);
	}
}

#else
/*
 * Implementation for Mac
 */

Monitor::Monitor() {
    pthread_mutex_init(&mutex, NULL);
    pthread_cond_init(&cond_var, NULL);
    holdLock = 0L;
    lockCount = 0;
}

Monitor::~Monitor() {
    // Do nothing
}

int Monitor::monitorEnter(unsigned long threadID) {
    if(holdLock == threadID) {
        lockCount++;
    }
    else {
        pthread_mutex_lock(&mutex);
        holdLock = threadID;
        lockCount = 1;
    }
    return MONITOR_NO_ERR;
}

int Monitor::monitorExit(unsigned long threadID) {
    if(threadID == holdLock) {
        if(!(--lockCount)) {
            holdLock = 0L;
            pthread_mutex_unlock(&mutex);
        }
    }
    else
        return MONITOR_ERR_NOLOCK;
    return MONITOR_NO_ERR;
}

int Monitor::wait(unsigned long threadID) {
    if(holdLock != threadID) return MONITOR_ERR_NOLOCK;
    return pthread_cond_wait(&cond_var, &mutex);
}

int Monitor::wait(unsigned long threadID, unsigned long timeout) {
    if(holdLock != threadID) return MONITOR_ERR_NOLOCK;
    return pthread_cond_wait(&cond_var, &mutex);
}

int Monitor::notify(unsigned long threadID) {
    if(holdLock != threadID) return MONITOR_ERR_NOLOCK;
    return pthread_cond_signal(&cond_var);
}

int Monitor::notifyAll(unsigned long threadID) {
    return notify(threadID);
}

void Monitor::releaseAllLocks() {
    // Do nothing
}

#endif
