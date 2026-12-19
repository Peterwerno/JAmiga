/*
 * File:    src/vmprof.c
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


#include "config.h"
#include "vmprof.h"

#include <stdlib.h>
#include <proto/exec.h>
#include <proto/dos.h>

int vmProfOn = 0;
int vmProfClasses = 0;
int vmProfMethods = 0;

#if (JA_TARGETOS == JA_MACOSX) || (JA_TARGETOS == JA_LINUX)
void VmProfInit(void) {}
int VmProfSwitch(int category) { return 0; }
void VmProfReport(void) {}
#else
#include <devices/timer.h>
#include <proto/timer.h>

struct Device *TimerBase = NULL;
static struct timerequest profReq;
static ULONG profFreq;
static ULONG profLast;
static int profCurrent = PROF_RUN;
static ULONG profTicks[PROF_COUNT];
static ULONG profSwitches[PROF_COUNT];
static struct Task *profTask = NULL;
static const char *profNames[PROF_COUNT] = {
	"run (interpreter, JIT, natives)", "read class files", "define classes",
	"number classes", "GC: mark", "GC: free", "GC: finalize() calls"
};

void VmProfInit(void) {
	struct EClockVal ev;
	char *var = getenv("JAMIGAPROF");
	if(!var) return;
	vmProfClasses = (var[0] == 'c');	// JAMIGAPROF=classes: list loaded classes
	vmProfMethods = (var[0] == 'm');
	if(OpenDevice(TIMERNAME, UNIT_ECLOCK, (struct IORequest *)&profReq, 0)) return;
	TimerBase = profReq.tr_node.io_Device;
	profFreq = ReadEClock(&ev);
	profLast = ev.ev_lo;
	profTask = FindTask(NULL);	// only the main thread is measured
	vmProfOn = 1;
}

int VmProfSwitch(int category) {
	struct EClockVal ev;
	int prev = profCurrent;
	if(FindTask(NULL) != profTask) return prev;
	ReadEClock(&ev);
	profTicks[profCurrent] += ev.ev_lo - profLast;
	profLast = ev.ev_lo;
	profCurrent = category;
	profSwitches[category]++;
	return prev;
}

void VmProfReport(void) {
	int i;
	ULONG total = 0;
	if(!vmProfOn) return;
	VmProfSwitch(profCurrent);
	vmProfOn = 0;
	for(i = 0; i < PROF_COUNT; i++) total += profTicks[i];
	Printf("JAmiga profile (main thread, ms):\n");
	for(i = 0; i < PROF_COUNT; i++)
		Printf("  %-32s %7ld  (%ld)\n", (LONG)profNames[i],
		       (LONG)(profTicks[i] / (profFreq / 1000)), (LONG)profSwitches[i]);
	Printf("  %-32s %7ld\n", (LONG)"total", (LONG)(total / (profFreq / 1000)));
	CloseDevice((struct IORequest *)&profReq);
}
#endif
