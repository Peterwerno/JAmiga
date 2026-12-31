/*
 * File:    java-ssl/random.c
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
 * Random numbers for the keys of a connection. An Amiga has no source of
 * them, so everything that somebody else cannot know goes into a pool
 * (SHA-256):
 *
 * - the clock of the CIA (1.4 microseconds) together with the position of the
 *   beam at many moments: after waiting for the timer, after reading a
 *   file, and whenever data comes from the network;
 * - when and where the user has moved the mouse or pressed a key last;
 * - what the system has done so far (exec's counters, free memory) and what
 *   lies around in unused memory;
 * - the file SYS:Prefs/JAmiga/random.seed, which carries what was collected
 *   from one start of the computer to the next. It is replaced before its
 *   contents are used, so nothing is used twice.
 */

#include <string.h>

#include "config.h"

#include <exec/types.h>
#include <exec/memory.h>
#include <exec/execbase.h>
#include <devices/timer.h>
#include <dos/dos.h>
#include <dos/dosextens.h>
#include <intuition/intuitionbase.h>

#include <proto/exec.h>
#include <proto/dos.h>
#include <proto/timer.h>

#include "bearssl.h"
#include "random.h"

extern struct ExecBase *SysBase;
extern struct DosLibrary *DOSBase;

#ifdef JA_LINK_STATIC
#define TimerBase randomTimerBase	/* (all in one program) */
static
#endif
struct Device *TimerBase;

static struct timerequest timer;
static struct SignalSemaphore semaphore;
static br_sha256_context pool;
static int filled;
static ULONG counter;

static const char seedFile[] = "SYS:Prefs/JAmiga/random.seed";

void RandomInit(void) {
	InitSemaphore(&semaphore);
	br_sha256_init(&pool);
	if(!OpenDevice((STRPTR)TIMERNAME, UNIT_ECLOCK, (struct IORequest *)&timer, 0)) TimerBase = timer.tr_node.io_Device;
}

void RandomExit(void) {
	if(TimerBase) CloseDevice((struct IORequest *)&timer);
	TimerBase = NULL;
}

/* The time and the beam; the semaphore is held */
static void Stir(void) {
	struct {
		struct EClockVal clock;
		ULONG beam, count;
	} now;

	memset(&now, 0, sizeof(now));
	if(TimerBase) ReadEClock(&now.clock);
#ifdef JA_NATIVE_PPC
	// the processor's own clock
	__asm__ __volatile__("mftb %0" : "=r" (now.beam));
#else
	now.beam = *(volatile ULONG *)0xDFF004;
#endif
	now.count = counter++;
	br_sha256_update(&pool, &now, sizeof(now));
}

static void Mix(const void *data, size_t length) {
	br_sha256_update(&pool, data, length);
	Stir();
}

/* The state of the pool, without giving it away */
static void Extract(unsigned char out[32], char purpose) {
	br_sha256_context copy = pool;

	br_sha256_update(&copy, &purpose, 1);
	br_sha256_out(&copy, out);
}

static void MixSystem(void) {
	struct IntuitionBase *intuition = (struct IntuitionBase *)OpenLibrary((STRPTR)"intuition.library", 0);
	struct DateStamp date;
	struct Task *me = FindTask(NULL);
	ULONG values[6];
	UBYTE *memory;

	DateStamp(&date);
	Mix(&date, sizeof(date));
	if(intuition) {
		values[0] = intuition->Seconds;
		values[1] = intuition->Micros;
		values[2] = intuition->MouseX;
		values[3] = intuition->MouseY;
		values[4] = (ULONG)intuition->ActiveWindow;
		values[5] = (ULONG)intuition->ActiveScreen;
		Mix(values, sizeof(values));
		CloseLibrary((struct Library *)intuition);
	}
	values[0] = SysBase->IdleCount;
	values[1] = SysBase->DispCount;
	values[2] = AvailMem(MEMF_CHIP);
	values[3] = AvailMem(MEMF_FAST);
	values[4] = AvailMem(MEMF_LARGEST);
	values[5] = (ULONG)me;
	Mix(values, sizeof(values));
	// not cleared: what somebody has left there
	memory = AllocMem(4096, MEMF_PUBLIC);
	if(memory) {
		Mix(memory, 4096);
		FreeMem(memory, 4096);
	}
}

static void Fill(void) {
	struct Process *me = (struct Process *)FindTask(NULL);
	APTR window = me->pr_WindowPtr;
	unsigned char data[64];
	BPTR file, lock;
	LONG n;
	int i;

	MixSystem();
	for(i = 0; i < 4; i++) {
		Delay(1);
		Stir();
	}
	// no requesters
	me->pr_WindowPtr = (APTR)-1;
	file = Open((STRPTR)seedFile, MODE_OLDFILE);
	if(file) {
		n = Read(file, data, sizeof(data));
		if(n > 0) Mix(data, n);
		Close(file);
	} else {
		lock = CreateDir((STRPTR)"SYS:Prefs");
		if(lock) UnLock(lock);
		lock = CreateDir((STRPTR)"SYS:Prefs/JAmiga");
		if(lock) UnLock(lock);
	}
	Stir();
	Extract(data, 'f');
	file = Open((STRPTR)seedFile, MODE_NEWFILE);
	if(file) {
		Write(file, data, 32);
		Close(file);
	}
	me->pr_WindowPtr = window;
	Stir();
	memset(data, 0, sizeof(data));
	filled = 1;
}

void RandomSeed(unsigned char seed[32]) {
	ObtainSemaphore(&semaphore);
	if(!filled) Fill();
	else MixSystem();
	Extract(seed, 's');
	// whoever sees the pool later cannot go back
	Mix(seed, 32);
	{
		unsigned char next[32];

		Extract(next, 'n');
		br_sha256_init(&pool);
		br_sha256_update(&pool, next, 32);
		memset(next, 0, 32);
	}
	ReleaseSemaphore(&semaphore);
}

void RandomEvent(void) {
	ObtainSemaphore(&semaphore);
	Stir();
	ReleaseSemaphore(&semaphore);
}
