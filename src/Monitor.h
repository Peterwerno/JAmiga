/*
 * File:    Monitor.h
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
 * Definition of the Monitor class.
 */

#ifndef MONITOR_H
#define MONITOR_H

#define MONITOR_NO_ERR		0
#define MONITOR_ERR_NOLOCK	1
#define MONITOR_ERR_NOMEM	2
#define MONITOR_ERR_INTERRUPT	16

#define MONITOR_INITIAL_WAIT_THRESHOLD	8

#ifdef __AMIGA__
#include <clib/exec_protos.h>
#else
#include <pthread.h>
#endif

class Monitor {
protected:
#ifdef __AMIGA__
	struct SignalSemaphore *mySem;
	struct Message **waiting;
	int waitThreshold;
	int waitCount;
#else
	pthread_mutex_t mutex;
	pthread_cond_t cond_var;
#endif
	unsigned long holdLock;
	int lockCount;

public:
	Monitor();
	virtual ~Monitor();
	
	int monitorEnter(unsigned long threadID);
	int monitorExit(unsigned long threadID);
	int wait(unsigned long threadID);
	int wait(unsigned long threadID, unsigned long ticks);
	int notify(unsigned long threadID);
	int notifyAll(unsigned long threadID);
	
	void addMessage(struct Message *msg);
	
	void releaseAllLocks();
};

#endif