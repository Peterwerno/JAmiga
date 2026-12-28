/*
 * File:    src/vmprof.h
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
 * Start-up profile: with JAMIGAPROF set, the VM measures how much time
 * goes into reading classes, defining (parsing) them, numbering them,
 * garbage collection and everything else (running Java code), and prints
 * it when the VM ends. Uses the E-clock of timer.device.
 */

#ifndef JAMIGA_VMPROF_H
#define JAMIGA_VMPROF_H

#define PROF_RUN	0	/* everything else: interpreter, JIT, natives */
#define PROF_READ	1	/* reading class files (ZIP index + entries) */
#define PROF_DEFINE	2	/* parsing and linking a class file */
#define PROF_NUMBER	3	/* numbering fields and methods */
#define PROF_GC		4	/* garbage collection: marking */
#define PROF_GCSWEEP	5	/* garbage collection: finalizing and freeing */
#define PROF_GCFINAL	6	/* garbage collection: Java finalize() calls */
#define PROF_COUNT	7

extern int vmProfOn;
extern int vmProfClasses;
/* JAMIGAPROF=natives: classes, native calls and static initializers of
   20 ms or more, time per native method, and CPU samples per task */
extern int vmProfNatives;
long VmProfNow(void);		/* ms since the VM started (profiling on) */
unsigned long VmProfTicks(void);	/* E-clock now */
unsigned long VmProfMs(unsigned long ticks);
struct MethodInfo;
void VmProfNativeDone(struct MethodInfo *m, const char *cls, unsigned long startTicks);
extern int vmProfMethods;	/* JAMIGAPROF=methods: count calls per method */
extern long profOut;	/* (BPTR) the output of the main task */
extern int vmProfObjects;	/* JAMIGAPROF=objects: what is in the memory, see ProfObjects() */
void VmProfReportMethods(void *javaVM);
void VmProfResetMethods(void *javaVM);	/* in gc.c */

extern int vmProfSamples;	/* JAMIGAPROF=samples, tree: see SampleAddress() */
void VmProfSampling(int on);
void VmProfReportSamples(void *javaVM);

void VmProfInit(void);
int VmProfSwitch(int category);		/* returns the previous category */
void VmProfReport(void);
void VmProfClassLog(const char *name);	/* JAMIGAPROF=classes: time, task, class */

/* Cheap when profiling is off: one test of a global */
#define PROF_ENTER(cat, save) int save = vmProfOn ? VmProfSwitch(cat) : 0
#define PROF_LEAVE(save) do { if(vmProfOn) VmProfSwitch(save); } while(0)

#endif
