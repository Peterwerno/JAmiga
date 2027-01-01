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
#include "gc.h"
#include "locking.h"
#include "runtime.h"

#include <stdlib.h>
#include <string.h>
#include <proto/exec.h>
#include <proto/dos.h>
#include <dos/dostags.h>
#include <exec/execbase.h>
#include <exec/resident.h>

int vmProfOn = 0;
int vmProfClasses = 0;
int vmProfNatives = 0;
int vmProfMethods = 0;
int vmProfObjects = 0;
int vmProfSamples = 0;

#if (JA_TARGETOS == JA_MACOSX) || (JA_TARGETOS == JA_LINUX)
void VmProfInit(void) {}
int VmProfSwitch(int category) { return 0; }
void VmProfReport(void) {}
void VmProfClassLog(const char *name) {}
long VmProfNow(void) { return 0; }
unsigned long VmProfTicks(void) { return 0; }
unsigned long VmProfMs(unsigned long ticks) { return 0; }
void VmProfNativeDone(struct MethodInfo *m, const char *cls, unsigned long startTicks) {}
void VmProfSampling(int on) {}
void VmProfReportSamples(void *javaVM) {}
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
BPTR profOut = 0;	/* the main task's output: other tasks' Printf() output is lost */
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

/*
 * JAMIGAPROF=samples: between Runtime.traceMethodCalls(true) and (false) a
 * high-priority process notes every 3 ms which task has the CPU, at which
 * address, and in which Java method. VmProfReportSamples() prints the raw
 * samples; ci/samples.py adds them up.
 *
 * JAMIGAPROF=tree: the same every 10 ms, with the methods that led there,
 * so that ci/samples.py can print a tree.
 */
#define SAMPLES_MAX 16384
#define SAMPLES_MICROS 3000
#define CHAINS_MAX 4096
#define CHAINS_MICROS 10000
#define CHAIN_DEPTH 64
/* Is this an address in the code of the VM? */
#ifdef JAMIGA_JDK17
static long samplesDelay = 0;	/* JAMIGAPROF=samples20, tree20: starts after 20 seconds */
#endif
#if defined(JAMIGA_JDK17) && defined(__mc68000__)
extern char _stext[], _etext[];
#define IN_VM(v) ((v) - (unsigned long)_stext < (unsigned long)(_etext - _stext))
#else
#define IN_VM(v) ((v) - vm + 0x40000 < 0x80000)
#endif
struct ProfSample {
	struct Task *task;
	unsigned long pc;
	unsigned long from;	/* which code of the VM called the ROM or a library */
	struct MethodInfo *method;
	struct MethodInfo *caller;
};
static struct ProfSample *samples = NULL;
static struct MethodInfo *(*chains)[CHAIN_DEPTH] = NULL;	/* for each sample: the callers of its caller */
static long samplesMax = SAMPLES_MAX;
static volatile long samplesUsed = 0;
static volatile int samplesOn = 0;
static struct Task *sampleThreadTask[SAMPLE_TASKS];
static struct VMThread *sampleThread[SAMPLE_TASKS];
static char sampleThreadName[SAMPLE_TASKS][28];

void VmProfSampling(int on) {
	struct JavaHeapDescriptor *heap;
	extern JNIEnv *jamigaMainEnv;
	JavaVM *vm;
	int i, n = 0;
	if(!vmProfSamples || !samples || !jamigaMainEnv) return;
	samplesOn = 0;
	if(!on) return;
	// the threads that exist now
	vm = (JavaVM *)(*jamigaMainEnv)->reserved0;
	heap = (struct JavaHeapDescriptor *)(*vm)->reserved0;
	JAmigaLock(&heap->lock);
	for(i = 0; i < heap->entryCount && n < SAMPLE_TASKS; i++) {
		if(!(HeapEntryAt(heap, i)->status & MEM_STATUS_THREAD) || !HeapEntryAt(heap, i)->address) continue;
		sampleThread[n] = (struct VMThread *)HeapEntryAt(heap, i)->address;
#ifdef JAMIGA_JDK17
		// (one that does not run yet)
		if(!sampleThread[n]->systemTask || !((struct Task *)sampleThread[n]->systemTask)->tc_Node.ln_Name) continue;
#endif
		sampleThreadTask[n] = sampleThread[n]->systemTask;
		strncpy(sampleThreadName[n], sampleThreadTask[n] == profTask ? "main" : sampleThreadTask[n]->tc_Node.ln_Name, 27);
		n++;
	}
	while(n < SAMPLE_TASKS) sampleThreadTask[n++] = NULL;
	JAmigaUnlock(&heap->lock);
	samplesOn = 1;
}

static void SampleAddress(void) {
	struct ProfSample *s;
	struct Task *t;
	struct MethodFrame *f;
	unsigned short *p, *end;
	unsigned long v, vm = (unsigned long)VmProfInit;
	int i;
	if(!samplesOn || samplesUsed >= samplesMax) return;
	s = &samples[samplesUsed];
	Disable();
	t = (struct Task *)SysBase->TaskReady.lh_Head;
	if(!t->tc_Node.ln_Succ) t = NULL;
	s->task = t;
	// exec saves PC, SR, D0-D7, A0-A6 on the stack of a task
	s->pc = t ? *(unsigned long *)t->tc_SPReg : 0;
	s->method = s->caller = NULL;
	s->from = 0;
	if(t && !IN_VM(s->pc)) {
		// the first return address into the VM on the stack
		p = (unsigned short *)((char *)t->tc_SPReg + 66);
		end = (unsigned short *)t->tc_SPUpper - 2;
		for(i = 0; i < 100 && p < end && !s->from; i++, p++) {
			v = *(unsigned long *)p;
			// after a jsr d16(An), jsr (An) or jsr xxx.l
			if(!(v & 1) && IN_VM(v) &&
			   ((((unsigned short *)v)[-2] & 0xFFF8) == 0x4EA8 || (((unsigned short *)v)[-1] & 0xFFF8) == 0x4E90 ||
			    ((unsigned short *)v)[-3] == 0x4EB9)) s->from = v;
		}
	}
	for(i = 0; t && i < SAMPLE_TASKS && sampleThreadTask[i]; i++) {
		if(sampleThreadTask[i] != t) continue;
		f = sampleThread[i]->currentFrame;
		if(f) {
			s->method = f->runningMethod;
			if(f->caller) s->caller = f->caller->runningMethod;
			if(chains && (f = f->caller)) {
				int d = 0;
				while((f = f->caller) && d < CHAIN_DEPTH) chains[samplesUsed][d++] = f->runningMethod;
			}
		}
		break;
	}
	Enable();
	samplesUsed++;
}

static void TaskSampler(void) {
	struct MsgPort *port = CreateMsgPort();
	struct timerequest *req = port ? (struct timerequest *)CreateIORequest(port, sizeof(struct timerequest)) : NULL;
	if(req && !OpenDevice(TIMERNAME, UNIT_MICROHZ, (struct IORequest *)req, 0)) {
		samplerRunning = 1;
		while(!samplerStop) {
			req->tr_node.io_Command = TR_ADDREQUEST;
			req->tr_time.tv_secs = 0;
#ifdef JAMIGA_JDK17
			if(vmProfSamples && !samplesOn && samplesDelay) req->tr_time.tv_secs = 1;
#endif
			req->tr_time.tv_micro = chains ? CHAINS_MICROS : vmProfSamples ? SAMPLES_MICROS : 10000;
			DoIO((struct IORequest *)req);
#ifdef JAMIGA_JDK17
			if(vmProfSamples && !samplesOn && samplesDelay && VmProfNow() > samplesDelay * 1000) VmProfSampling(1);
#endif
			if(vmProfSamples) SampleAddress();
			else SampleNow();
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
	vmProfObjects = (var[0] == 'o');
	vmProfSamples = (var[0] == 's' || var[0] == 't');
	if(var[0] == 't') {
		chains = AllocVec(CHAINS_MAX * sizeof(*chains), MEMF_PUBLIC | MEMF_CLEAR);
		samplesMax = CHAINS_MAX;
	}
#ifdef JAMIGA_JDK17
	if(vmProfSamples) samplesDelay = atoi(var + (var[0] == 't' ? 4 : 7));
#endif
	if(vmProfSamples) samples = AllocVec(samplesMax * sizeof(struct ProfSample), MEMF_PUBLIC);
	if(OpenDevice(TIMERNAME, UNIT_ECLOCK, (struct IORequest *)&profReq, 0)) return;
	TimerBase = profReq.tr_node.io_Device;
	profFreq = ReadEClock(&ev);
	profLast = profStart = ev.ev_lo;
	profTask = FindTask(NULL);
	profOut = Output();
	if(CreateNewProcTags(NP_Entry, (ULONG)IdleMeter, NP_Priority, -127, NP_Name, (ULONG)"JAmiga idle meter", TAG_END)) {
		while(!idleRunning) Delay(1);
	}
	if((vmProfNatives || samples) && CreateNewProcTags(NP_Entry, (ULONG)TaskSampler, NP_Priority, 50, NP_Name, (ULONG)"JAmiga task sampler", TAG_END)) {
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
	MethodProfile(m)->calls++;
	MethodProfile(m)->time += d;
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
	if(samplerRunning && vmProfSamples) {
		samplerStop = 1;
		while(samplerRunning) Delay(1);
	}
	else if(samplerRunning) {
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

/* Must run while the classes still exist, after VmProfReport() */
void VmProfReportSamples(void *javaVM) {
	struct JavaHeapDescriptor *heap = (struct JavaHeapDescriptor *)((struct JNIInvokeInterface *)javaVM)->reserved0;
	long i, j, n = samplesUsed;
	struct Library *lib;
	struct Resident *res;
	unsigned long *mod;
	if(!samples) return;
	Printf("SAMPLES %ld\nbase %lx VmProfInit\n", n, (ULONG)VmProfInit);
	for(i = 0; i < SAMPLE_TASKS && sampleThreadTask[i]; i++)
		Printf("task %lx %s\n", (ULONG)sampleThreadTask[i], (ULONG)sampleThreadName[i]);
	for(mod = (unsigned long *)SysBase->ResModules; mod && *mod; mod++) {
		if(*mod & 0x80000000UL) { mod = (unsigned long *)(*mod & 0x7FFFFFFFUL) - 1; continue; }
		res = (struct Resident *)*mod;
		Printf("rom %lx %s\n", (ULONG)res, (ULONG)res->rt_Name);
	}
	for(lib = (struct Library *)SysBase->LibList.lh_Head; lib->lib_Node.ln_Succ; lib = (struct Library *)lib->lib_Node.ln_Succ)
		Printf("lib %lx %s %lx\n", (ULONG)lib, (ULONG)lib->lib_Node.ln_Name, *(unsigned long *)((char *)lib - 28));
	for(i = 0; i < n; i++) {
		// (their names follow below)
		if(samples[i].method) MethodProfile(samples[i].method)->calls = 1;
		if(samples[i].caller) MethodProfile(samples[i].caller)->calls = 1;
		Printf("s %lx %lx %lx %lx %lx\n", (ULONG)samples[i].task, samples[i].pc, samples[i].from, (ULONG)samples[i].method, (ULONG)samples[i].caller);
		if(chains) {
			Printf("c");
			for(j = 0; j < CHAIN_DEPTH && chains[i][j]; j++) {
				MethodProfile(chains[i][j])->calls = 1;
				Printf(" %lx", (ULONG)chains[i][j]);
			}
			Printf("\n");
		}
	}
	for(i = 0; i < heap->entryCount; i++) {
		struct ClassInfo *cl = (struct ClassInfo *)HeapEntryAt(heap, i)->address;
		if(!(HeapEntryAt(heap, i)->status & MEM_STATUS_CLASS) || !cl) continue;
		for(j = 0; cl->profile && j < cl->methodCount; j++) {
			if(cl->profile[j].calls) Printf("method %lx %s.%s%s\n", (ULONG)&cl->methods[j], (ULONG)cl->className, (ULONG)cl->methods[j].name, (ULONG)cl->methods[j].type);
		}
	}
	Printf("END\n");
	FreeVec(samples);
	samples = NULL;
	FreeVec(chains);
	chains = NULL;
}
#endif
