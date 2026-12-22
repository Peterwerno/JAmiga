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
#include "class.h"

#include <stdlib.h>
#include <proto/exec.h>
#include <proto/dos.h>
#include <dos/dostags.h>
#include <exec/execbase.h>

int vmProfOn = 0;
int vmProfClasses = 0;
int vmProfNatives = 0;
int vmProfMethods = 0;

#if (JA_TARGETOS == JA_MACOSX) || (JA_TARGETOS == JA_LINUX)
void VmProfInit(void) {}
int VmProfSwitch(int category) { return 0; }
void VmProfReport(void) {}
void VmProfClassLog(const char *name) {}
long VmProfNow(void) { return 0; }
unsigned long VmProfTicks(void) { return 0; }
unsigned long VmProfMs(unsigned long ticks) { return 0; }
void VmProfNativeDone(struct MethodInfo *m, const char *cls, unsigned long startTicks) {}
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
static BPTR profOut = 0;	/* the main task's output: other tasks' Printf() output is lost */
static ULONG profStart;
static const char *ProfTaskName(void);

/*
 * Idle meter: a process at the lowest priority that only reads the E-clock.
 * It runs only when no other task wants the CPU, so the time it sees (in
 * small steps; a large step means it was pre-empted) is idle CPU time:
 * waiting for the disk, Delay(), timeouts, Intuition.
 */
static volatile int idleStop = 0, idleRunning = 0;
static volatile ULONG idleTicks = 0;

static void IdleMeter(void) {
	struct EClockVal ev;
	ULONG last, step = profFreq / 500;	// steps up to 2 ms count as idle
	idleRunning = 1;
	ReadEClock(&ev);
	last = ev.ev_lo;
	while(!idleStop) {
		ReadEClock(&ev);
		if(ev.ev_lo - last < step) idleTicks += ev.ev_lo - last;
		last = ev.ev_lo;
	}
	Forbid();
	idleRunning = 0;
}
/*
 * Task sampler (JAMIGAPROF=natives): a high-priority process wakes every
 * 10 ms and notes which task it interrupted (the head of the ready list).
 * The report shows how the CPU time was shared between the Java threads,
 * the idle meter (nothing to do) and system tasks.
 */
#define SAMPLE_TASKS 24
static struct Task *sampleTask[SAMPLE_TASKS];
static char sampleName[SAMPLE_TASKS][28];
static ULONG sampleCount[SAMPLE_TASKS];
static ULONG sampleOther = 0, sampleTotal = 0;
static volatile int samplerStop = 0, samplerRunning = 0;

static void SampleNow(void) {
	struct Task *t;
	const char *n;
	int i, j;
	Disable();
	t = (struct Task *)SysBase->TaskReady.lh_Head;
	if(!t->tc_Node.ln_Succ) t = NULL;
	for(i = 0; i < SAMPLE_TASKS && sampleTask[i] && sampleTask[i] != t; i++);
	if(i < SAMPLE_TASKS) {
		if(!sampleTask[i]) {
			sampleTask[i] = t;
			n = !t ? "(none ready)" : t == profTask ? "main" : (t->tc_Node.ln_Name ? t->tc_Node.ln_Name : "?");
			for(j = 0; j < 27 && n[j]; j++) sampleName[i][j] = n[j];
			sampleName[i][j] = 0;
		}
		sampleCount[i]++;
	} else sampleOther++;
	sampleTotal++;
	Enable();
}

static void TaskSampler(void) {
	struct MsgPort *port = CreateMsgPort();
	struct timerequest *req = port ? (struct timerequest *)CreateIORequest(port, sizeof(struct timerequest)) : NULL;
	if(req && !OpenDevice(TIMERNAME, UNIT_MICROHZ, (struct IORequest *)req, 0)) {
		samplerRunning = 1;
		while(!samplerStop) {
			req->tr_node.io_Command = TR_ADDREQUEST;
			req->tr_time.tv_secs = 0;
			req->tr_time.tv_micro = 10000;
			DoIO((struct IORequest *)req);
			SampleNow();
		}
		CloseDevice((struct IORequest *)req);
	}
	if(req) DeleteIORequest((struct IORequest *)req);
	if(port) DeleteMsgPort(port);
	Forbid();
	samplerRunning = 0;
}

static const char *profNames[PROF_COUNT] = {
	"run (interpreter, JIT, natives)", "read class files", "define classes",
	"number classes", "GC: mark", "GC: free", "GC: finalize() calls"
};

void VmProfInit(void) {
	struct EClockVal ev;
	char *var = getenv("JAMIGAPROF");
	if(!var) return;
	vmProfNatives = (var[0] == 'n');	// JAMIGAPROF=natives: slow native calls too
	vmProfClasses = (var[0] == 'c') || vmProfNatives;	// JAMIGAPROF=classes: list loaded classes
	vmProfMethods = (var[0] == 'm');
	if(OpenDevice(TIMERNAME, UNIT_ECLOCK, (struct IORequest *)&profReq, 0)) return;
	TimerBase = profReq.tr_node.io_Device;
	profFreq = ReadEClock(&ev);
	profLast = profStart = ev.ev_lo;
	profTask = FindTask(NULL);
	profOut = Output();
	if(CreateNewProcTags(NP_Entry, (ULONG)IdleMeter, NP_Priority, -127, NP_Name, (ULONG)"JAmiga idle meter", TAG_END)) {
		while(!idleRunning) Delay(1);
	}
	if(vmProfNatives && CreateNewProcTags(NP_Entry, (ULONG)TaskSampler, NP_Priority, 50, NP_Name, (ULONG)"JAmiga task sampler", TAG_END)) {
		int n = 50;
		while(!samplerRunning && n--) Delay(1);
	}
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

/*
 * JAMIGAPROF=classes: one line per class read, with the time since the
 * VM started and the task that loaded it (all tasks, written to the main
 * task's output)
 */
void VmProfClassLog(const char *name) {
	if(!vmProfOn || !profOut) return;
	FPrintf(profOut, "%6ld ms (idle %5ld) %s: class %s\n", VmProfNow(), (LONG)(idleTicks / (profFreq / 1000)), (LONG)ProfTaskName(), (LONG)name);
}

long VmProfNow(void) {
	struct EClockVal ev;
	if(!vmProfOn) return 0;
	ReadEClock(&ev);
	return (long)((ev.ev_lo - profStart) / (profFreq / 1000));
}

static const char *ProfTaskName(void) {
	struct Task *t = FindTask(NULL);
	return t == profTask ? "main" : (t->tc_Node.ln_Name ? t->tc_Node.ln_Name : "?");
}

unsigned long VmProfTicks(void) {
	struct EClockVal ev;
	if(!vmProfOn) return 0;
	ReadEClock(&ev);
	return ev.ev_lo;
}

unsigned long VmProfMs(unsigned long ticks) {
	return profFreq ? ticks / (profFreq / 1000) : 0;
}

/*
 * JAMIGAPROF=natives: adds up calls and time per native method (all
 * tasks; wall time, so it includes time other tasks ran) and logs each
 * call of 20 ms or more
 */
void VmProfNativeDone(struct MethodInfo *m, const char *cls, unsigned long startTicks) {
	unsigned long d;
	if(!vmProfOn) return;
	d = VmProfTicks() - startTicks;
	m->profCalls++;
	m->profTime += d;
	if(profOut && d >= profFreq / 50)
		FPrintf(profOut, "%6ld ms %s: native %s.%s %ld ms\n", (LONG)VmProfMs(startTicks - profStart), (LONG)ProfTaskName(),
			(LONG)cls, (LONG)m->name, (LONG)VmProfMs(d));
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
	{
		extern unsigned long zipReads, zipSeeks, zipReadBytes;
		Printf("  ZIP: %ld reads, %ld seeks, %ld KB\n", (LONG)zipReads, (LONG)zipSeeks, (LONG)(zipReadBytes >> 10));
	}
	Printf("  %-32s %7ld\n", (LONG)"CPU idle (all tasks)", (LONG)(idleTicks / (profFreq / 1000)));
	idleStop = 1;
	while(idleRunning) Delay(1);
	if(samplerRunning) {
		int i;
		samplerStop = 1;
		while(samplerRunning) Delay(1);
		Printf("CPU samples by task (10 ms, all tasks; %ld samples):\n", (LONG)sampleTotal);
		for(i = 0; i < SAMPLE_TASKS && sampleTask[i]; i++)
			if(sampleCount[i] * 200 >= sampleTotal)	// 0.5 % or more
				Printf("  %6ld  %s\n", (LONG)sampleCount[i], (LONG)sampleName[i]);
		if(sampleOther) Printf("  %6ld  (other)\n", (LONG)sampleOther);
	}
	CloseDevice((struct IORequest *)&profReq);
}
#endif
