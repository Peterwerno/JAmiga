/*
 * File:    src/ctrlc.c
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
 * Ctrl-C: see ctrlc.h
 */

#include <string.h>
#include <stdlib.h>
#include <proto/exec.h>
#include <proto/dos.h>
#include <dos/dostags.h>
#include <devices/timer.h>

#include "ctrlc.h"
#include "class.h"
#include "jit.h"
#include "jnienv.h"
#include "locking.h"
#ifdef JAMIGA_JDK17
#include "fastsem.h"
#endif
#include "monitor.h"
#include "threads.h"

#define WATCH_MICROS	200000	/* how often the watcher looks */
#define WATCH_STACK	8192

/* If main does not react to a CTRL-C or a System.exit(), it waits for an object that another
   thread has locked: after this many looks the others must end first, ... */
#define WATCH_STOP	6
/* ... after this many also those that never wait */
#define WATCH_BUSY	10

static struct Task *watcher = NULL;
static volatile int watcherStop = 0;	/* 1: end, 2: has ended */
static volatile int breaks = 0;		/* CTRL-C so far */
static volatile int breaksDone = 0;	/* of these main has seen */
static volatile int loopsOpen = 0;	/* why, LOOPS_... */
#define LOOPS_END	1	/* the VM ends (or so it seems) */
#define LOOPS_THREADS	2	/* suspend() or stop() */
static struct SignalSemaphore loopSem;
static volatile int endBusy = 0;
static int exiting = 0;

/* Calls f for every thread of the VM (but the calling one, if others is set) */
static void ForThreads(JavaVM *vm, void (*f)(struct VMThread *thrd), int others) {
	struct JavaHeapDescriptor *heap = (struct JavaHeapDescriptor *)(*vm)->reserved0;
	struct Task *me = FindTask(NULL);
	struct VMThread *thrd;
	int i = 0;

	JAmigaLock(&(heap->lock));
	while((thrd = NextVMThread(heap, &i)) != NULL)
		if(thrd->systemTask && (!others || thrd->systemTask != me)) f(thrd);
	JAmigaUnlock(&(heap->lock));
}

static void OpenCalls(struct VMThread *thrd) {
	thrd->frameLimit = NULL;
}

static void CloseCalls(struct VMThread *thrd) {
	if(thrd->frameArea) thrd->frameLimit = thrd->frameArea + VMTHREAD_FRAME_AREA - VMTHREAD_FRAME_ROOM;
}

static void WakeThread(struct VMThread *thrd) {
	if(thrd->systemTask != jamigaMainTask) Signal(thrd->systemTask, SIGBREAKF_CTRL_E);
}

/*
 * Now every loop and every call gets to the interpreter, which calls
 * JaPoll(). Again for threads that were just starting.
 */
static void OpenLoops(JavaVM *vm, int why) {
	ObtainSemaphore(&loopSem);
	loopsOpen |= why;
	debug |= DEBUG_POLL;
#ifdef JAMIGA_JIT
	JitOpenLoops(1);
#endif
	ForThreads(vm, OpenCalls, 0);
	ReleaseSemaphore(&loopSem);
}

static void CloseLoops(JavaVM *vm, int why) {
	if(!(loopsOpen & why)) return;
	ObtainSemaphore(&loopSem);
	// (looked at in here: who leaves a note for a thread opens the loops
	// afterwards, so they never stay closed for a note that is not seen yet)
	if(why != LOOPS_THREADS || !JaUnseenRequests(vm)) loopsOpen &= ~why;
	if(!loopsOpen) {
		debug &= ~DEBUG_POLL;
#ifdef JAMIGA_JIT
		JitOpenLoops(0);
#endif
		ForThreads(vm, CloseCalls, 0);
	}
	ReleaseSemaphore(&loopSem);
}

void JaOpenLoops(JavaVM *vm) {
	OpenLoops(vm, LOOPS_END);
}

void JaCloseLoops(JavaVM *vm) {
	CloseLoops(vm, LOOPS_END);
}

void JaLoopsForThreads(JavaVM *vm, int open) {
	if(open) OpenLoops(vm, LOOPS_THREADS);
	else CloseLoops(vm, LOOPS_THREADS);
}

void JaEndBusyThreads(JavaVM *vm) {
	endBusy = 1;
	JaOpenLoops(vm);
}

static int IsThread(struct JavaHeapDescriptor *heap, struct Task *task) {
	struct VMThread *thrd;
	int i = 0;

	while((thrd = NextVMThread(heap, &i)) != NULL) if(thrd->systemTask == task) return 1;
	return 0;
}

void JaFreeLocks(JavaVM *vm, int mine) {
	struct JavaHeapDescriptor *heap = (struct JavaHeapDescriptor *)(*vm)->reserved0;
	struct Task *me = FindTask(NULL), *owner;
	struct SignalSemaphore *s;
	unsigned long word;
	int i, n;

	JAmigaLock(&(heap->lock));
	for(i = 0; i < heap->entryCount; i++) {
		// Objects with a semaphore, see monitor.h
		word = HeapEntryAt(heap, i)->lockWord;
		if(!word || LOCK_IS_THIN(word)) continue;
		if(!(HeapEntryAt(heap, i)->status & (MEM_STATUS_OBJECT | MEM_STATUS_CLASS | MEM_STATUS_ARRAY))) continue;
		s = &((JAMIGALOCK *)word)->semaphore;
		// somebody waits for it?
		owner = s->ss_Owner;
#ifdef JAMIGA_JDK17
		if(!owner || !s->ss_WaitQueue.mlh_Head->mln_Succ) continue;
#else
		if(!owner || s->ss_QueueCount < s->ss_NestCount) continue;
#endif
		if(owner == me ? !mine : IsThread(heap, owner)) continue;
		Forbid();
		if(s->ss_Owner == owner) {
			s->ss_Owner = me;
#ifdef JAMIGA_JDK17
			for(n = s->ss_NestCount; n > 0; n--) SemRelease(s);
#else
			for(n = s->ss_NestCount; n > 0; n--) ReleaseSemaphore(s);
#endif
		}
		Permit();
	}
	JAmigaUnlock(&(heap->lock));
}

#ifdef JAMIGA_JDK17
/* The console sends CTRL-C to the process that has used it last. This may be
   any thread that has printed something, and not main */
static int ThreadBreak(JavaVM *vm) {
	struct JavaHeapDescriptor *heap = (struct JavaHeapDescriptor *)(*vm)->reserved0;
	struct VMThread *thrd;
	int i = 0, got = 0;

	// (A thread leaves the list itself before its process ends)
	Disable();
	while((thrd = NextVMThread(heap, &i)) != NULL) {
		if(!thrd->systemTask || !(thrd->systemTask->tc_SigRecvd & SIGBREAKF_CTRL_C)) continue;
		thrd->systemTask->tc_SigRecvd &= ~SIGBREAKF_CTRL_C;
		got = 1;
	}
	Enable();
	return got;
}
#endif

/*
 * The process that looks for CTRL-C
 */
static void Watcher(void) {
	JavaVM *vm = (JavaVM *)(*jamigaMainEnv)->reserved0;
	struct Task *me = FindTask(NULL);
	struct MsgPort *port = CreateMsgPort();
	struct timerequest *timer = NULL;
	struct DateStamp before, now;
	int got, open = 0, looks = 0;

	if(port) timer = (struct timerequest *)CreateIORequest(port, sizeof(struct timerequest));
	if(timer && !OpenDevice((STRPTR)TIMERNAME, UNIT_VBLANK, (struct IORequest *)timer, 0)) open = 1;

	// CTRL-F: the VM ends
	while(open && !watcherStop) {
		timer->tr_node.io_Command = TR_ADDREQUEST;
		timer->tr_time.tv_secs = 0;
		timer->tr_time.tv_micro = WATCH_MICROS;
		DateStamp(&before);
		SendIO((struct IORequest *)timer);
		Wait((1L << port->mp_SigBit) | SIGBREAKF_CTRL_F);
		if(watcherStop) {
			AbortIO((struct IORequest *)timer);
			// (vamos, which runs the tests on Linux, may not answer)
			if(CheckIO((struct IORequest *)timer)) WaitIO((struct IORequest *)timer);
			break;
		}
		WaitIO((struct IORequest *)timer);
		// ... or it answers at once: this process would take all the time
		DateStamp(&now);
		if(now.ds_Tick == before.ds_Tick && now.ds_Minute == before.ds_Minute) break;

		Disable();
		got = (jamigaMainTask->tc_SigRecvd & SIGBREAKF_CTRL_C) != 0;
		jamigaMainTask->tc_SigRecvd &= ~SIGBREAKF_CTRL_C;
		Enable();
#ifdef JAMIGA_JDK17
		if(!got) got = ThreadBreak(vm);
#endif
		if(me->tc_SigRecvd & SIGBREAKF_CTRL_C) SetSignal(0L, SIGBREAKF_CTRL_C);
		if(got) {
			looks = 0;
			breaks++;
			JaOpenLoops(vm);
		}

		if(breaks == breaksDone && !jamigaExitRequested) continue;
		looks++;
		if(looks >= WATCH_STOP) {
			jamigaStopping = 1;
			if(looks >= WATCH_BUSY) endBusy = 1;
			ForThreads(vm, WakeThread, 1);
			JaFreeLocks(vm, 0);
		}
		// main in a wait() or sleep()
		Signal(jamigaMainTask, SIGBREAKF_CTRL_E);
	}

	if(open) CloseDevice((struct IORequest *)timer);
	if(timer) DeleteIORequest((struct IORequest *)timer);
	if(port) DeleteMsgPort(port);

	// Main goes on when this process no longer runs any code of the VM
	Forbid();
	watcherStop = 2;
	Signal(jamigaMainTask, SIGBREAKF_CTRL_F);
}

void JaStartWatcher(JNIEnv *env) {
	InitSemaphore(&loopSem);
#if defined(JA_AMIGA) || (JA_TARGETOS == JA_AROS)
	watcher = (struct Task *)CreateNewProcTags(JA_NP_NATIVE NP_Entry, (ULONG)Watcher, JA_NP_STACK(WATCH_STACK),
	                                           NP_Name, (ULONG)"JAmiga Ctrl-C",
	                                           NP_Priority, jamigaMainTask->tc_Node.ln_Pri + 1, TAG_END);
	// (without it the program cannot be stopped, but it runs)
	if(watcher) (*env)->reserved2 = (void *)JaPoll;
#endif
}

void JaStopWatcher(void) {
	exiting = 1;
	if(!watcher) return;
	Forbid();
	if(!watcherStop) {
		watcherStop = 1;
		Signal(watcher, SIGBREAKF_CTRL_F);
	}
	Permit();
	while(watcherStop != 2) Wait(SIGBREAKF_CTRL_F);
	watcher = NULL;
	SetSignal(0L, SIGBREAKF_CTRL_C | SIGBREAKF_CTRL_E);
}

static void SetBreakError(void) {
	SetIoErr(ERROR_BREAK);
}

void JaReportBreak(void) {
	if(!breaks) return;
	PrintFault(ERROR_BREAK, NULL);
	atexit(SetBreakError);
}

int JaHasShutdownHooks(JNIEnv *env) {
#ifdef JAMIGA_JDK17
	return 0;	// COME BACK !!!! (CTRL-C does not run them)
#endif
	jclass cls = (*env)->FindClass(env, "java/lang/Runtime");
	jfieldID current = cls ? (*env)->GetStaticFieldID(env, cls, "current", "Ljava/lang/Runtime;") : 0;
	jfieldID hooks = cls ? (*env)->GetFieldID(env, cls, "shutdownHooks", "Ljava/util/Set;") : 0;
	jobject runtime = (current && hooks) ? (*env)->GetStaticObjectField(env, cls, current) : NULL;
	jobject set = runtime ? (*env)->GetObjectField(env, runtime, hooks) : NULL;

	(*env)->ExceptionClear(env);
	return set != NULL;
}

/*
 * The shutdown hooks run in a thread of their own, as in the JDK: they
 * often wait for main, and main may have locked what they need. That thread
 * calls Runtime.exit(). Returns 0 if there are none.
 */
static int RunShutdownHooks(JNIEnv *env, int code) {
	jclass cls;
	jmethodID method;

	if(!JaHasShutdownHooks(env)) return 0;
	cls = (*env)->FindClass(env, "de/jamiga/io/ExitThread");
	method = cls ? (*env)->GetStaticMethodID(env, cls, "exit", "(I)V") : 0;
	if(method) (*env)->CallStaticVoidMethod(env, cls, method, code);
	if(!method || (*env)->ExceptionOccurred(env)) {
		(*env)->ExceptionClear(env);
		return 0;
	}
	return 1;
}

/**
 * In main: must the VM end now, after a CTRL-C or because another thread
 * called System.exit()? Then JaCheckExitRequest() does it. Always 0 in other
 * threads.
 */
int JaExitDue(void) {
	static int hooksTried = 0;

	if(exiting || !jamigaMainEnv || FindTask(NULL) != jamigaMainTask) return 0;
	if(jamigaExitRequested) return 1;
	if(breaks == breaksDone) return 0;

	// A second CTRL-C does not wait for the hooks
	if(breaks == 1 && !jamigaStopping && !hooksTried) {
		hooksTried = 1;
		breaksDone = 1;
		JaCloseLoops((JavaVM *)(*jamigaMainEnv)->reserved0);
		if(RunShutdownHooks(jamigaMainEnv, RETURN_WARN)) return 0;
		breaksDone = 0;
	}
	return 1;
}

void JaCheckExitRequest(void) {
	if(JaExitDue()) JaExitVM(jamigaMainEnv, jamigaExitRequested ? jamigaExitCode : RETURN_WARN);
}

/* Is a CTRL-E that woke this thread a Thread.interrupt() (or for a thread
   other than main: a reason to end)? */
int JaMainInterrupted(void) {
	if(!jamigaMainEnv || FindTask(NULL) != jamigaMainTask) return 1;
	return ((struct VMThread *)(*jamigaMainEnv)->reserved1)->interrupted ||
	       (((struct VMThread *)(*jamigaMainEnv)->reserved1)->requests & THREAD_STOP);
}

#ifdef JAMIGA_JDK17
int Java17Interrupted(struct VMThread *thrd) {
	if(!thrd || thrd->interrupted || (thrd->requests & THREAD_STOP)) return 1;
	// The end of the VM (main: JaExitDue())
	return (jamigaEnding || jamigaStopping) && thrd->systemTask != jamigaMainTask;
}
#endif

/* Threads that own a window close it when the VM ends. They must not end
   before that, and they never loop. */
static int OwnsWindow(JNIEnv *env, struct VMThread *thrd) {
	struct ClassInfo *cl;

	if(!thrd->javaThread) return 1;		// just starting
	cl = (struct ClassInfo *)GetHeapAddress(NULL, (*env)->GetObjectClass(env, (jobject)thrd->javaThread));
	return cl && cl->className && !strcmp((char *)cl->className, "de/jamiga/intuition/peer/IntuiWindowPeer$WindowPortListener");
}

void JaPoll(JNIEnv *env) {
	struct VMThread *thrd;

	if(FindTask(NULL) == jamigaMainTask) {
		// (not in a finalizer, which the GC runs with its own environment)
		if(env == jamigaMainEnv) {
			JaCheckExitRequest();
			JaRequests(env);
		}
		return;
	}
	JaRequests(env);
	if(!jamigaStopping) return;
	thrd = (struct VMThread *)(*env)->reserved1;
	if(endBusy && thrd && thrd->exitJump && !OwnsWindow(env, thrd)) JaEndThread(env);
}
