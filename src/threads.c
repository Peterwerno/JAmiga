/*
 * File:    src/threads.c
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
 * suspend(), resume(), stop(), yield() and priorities: see threads.h
 */

#include <string.h>
#include <proto/exec.h>
#include <proto/dos.h>
#include <exec/execbase.h>
#include <devices/timer.h>

#include "threads.h"
#include "class.h"
#include "interpreter.h"
#include "runtime.h"
#include "ctrlc.h"
#include "gc.h"
#include "locking.h"

extern struct ExecBase *SysBase;

int jamigaBasePri = 0;
static volatile int levelsUsed = 0;	/* has any thread another priority than main? */

void JaInitThread(struct VMThread *thrd) {
	thrd->requests = 0;
	thrd->stopWith = NULL;
	thrd->level = 0;
	thrd->lifted = 0;
	thrd->finalizing = 0;
}

/* Has the thread a note that it has not seen yet? */
static int Unseen(unsigned long requests) {
	if(requests & THREAD_STOP) return 1;
	return (requests & (THREAD_SUSPEND | THREAD_PARKED | THREAD_WAITS)) == THREAD_SUSPEND;
}

int JaUnseenRequests(JavaVM *vm) {
	struct JavaHeapDescriptor *heap = (struct JavaHeapDescriptor *)(*vm)->reserved0;
	struct VMThread *thrd;
	int i, unseen = 0;

	JAmigaLock(&(heap->lock));
	for(i = 0; i < heap->entryCount; i++) {
		if(HeapEntryAt(heap, i)->status & MEM_STATUS_THREAD) {
			thrd = (struct VMThread *)HeapEntryAt(heap, i)->address;
			if(thrd && Unseen(thrd->requests)) unseen = 1;
		}
	}
	JAmigaUnlock(&(heap->lock));
	return unseen;
}

void JaEndRequests(JavaVM *vm, struct VMThread *thrd) {
	unsigned long old;

	Forbid();
	old = thrd->requests;
	thrd->requests = THREAD_ENDING;
	thrd->stopWith = NULL;
	Permit();
	if(Unseen(old)) JaLoopsForThreads(vm, 0);
	JaForgetBoost();
}

/* Stands still until resume(). The VM's end takes it out of here, too */
static void Park(JNIEnv *env, struct VMThread *thrd) {
	JavaVM *vm = (JavaVM *)(*env)->reserved0;

	Forbid();
	thrd->requests |= THREAD_PARKED;
	Permit();
	JaLoopsForThreads(vm, 0);
	while((thrd->requests & THREAD_SUSPEND) && !jamigaStopping) {
		Wait(SIGBREAKF_CTRL_E);
		// main: CTRL-C or System.exit() in another thread
		if(env == jamigaMainEnv) JaCheckExitRequest();
	}
	Forbid();
	thrd->requests &= ~(THREAD_PARKED | THREAD_SUSPEND);
	// The signal was for this loop, but an interrupt() is still valid
	SetSignal(thrd->interrupted ? SIGBREAKF_CTRL_E : 0L, SIGBREAKF_CTRL_E);
	Permit();
	if(jamigaStopping) JaEndThread(env);
}

/*
 * Does the thread initialize a class of the library? If it ended there, no
 * thread could use the class any more; if it stood still, others would wait
 * for it. (What a program does in its own classes is its own business.)
 */
static int InSystemInit(struct VMThread *thrd) {
	struct MethodFrame *frame;
	struct ClassInfo *cl;
	const char *name;

	for(frame = thrd->currentFrame; frame; frame = frame->caller) {
		if(!frame->runningMethod || !frame->runningMethod->clazz || strcmp((const char *)frame->runningMethod->name, "<clinit>")) continue;
		cl = (struct ClassInfo *)GetHeapAddress(NULL, (HEAPHANDLE)frame->runningMethod->clazz);
		name = cl ? (const char *)cl->className : "";
		if(!strncmp(name, "java/", 5) || !strncmp(name, "javax/", 6) || !strncmp(name, "gnu/", 4) || !strncmp(name, "de/jamiga/", 10)) return 1;
	}
	return 0;
}

int JaRequests(JNIEnv *env) {
	struct VMThread *thrd = (struct VMThread *)(*env)->reserved1;
	struct MethodFrame *frame;
	struct ClassInfo *cl;
	int stopped = 0;

	if(!thrd || !(thrd->requests & (THREAD_SUSPEND | THREAD_STOP))) return 0;
	if(InSystemInit(thrd)) return 0;
	// RunFinalizers() catches everything: the exception would be lost
	if(thrd->finalizing) return 0;

	while(thrd->requests & THREAD_SUSPEND) Park(env, thrd);

	if(thrd->requests & THREAD_STOP) {
		// VMThread.run() has to tell that the thread has ended
		frame = thrd->currentFrame;
		cl = (frame && frame->runningMethod) ? (struct ClassInfo *)GetHeapAddress(NULL, (HEAPHANDLE)frame->runningMethod->clazz) : NULL;
		if(cl && !strcmp((const char *)cl->className, "java/lang/VMThread") && !(thrd->requests & THREAD_WAITS)) return 0;
		Forbid();
		if(thrd->requests & THREAD_STOP) {
			thrd->requests &= ~THREAD_STOP;
			thrd->exception = thrd->stopWith;
			thrd->stopWith = NULL;
			stopped = 1;
		}
		Permit();
		if(stopped) JaLoopsForThreads((JavaVM *)(*env)->reserved0, 0);
	}
	return stopped;
}

void JaWaitBegins(JNIEnv *env) {
	struct VMThread *thrd = (struct VMThread *)(*env)->reserved1;

	Forbid();
	thrd->requests |= THREAD_WAITS;
	Permit();
}

int JaWaitEnds(JNIEnv *env) {
	struct VMThread *thrd = (struct VMThread *)(*env)->reserved1;
	int stopped = JaRequests(env);

	Forbid();
	thrd->requests &= ~THREAD_WAITS;
	Permit();
	return stopped;
}

/*
 * Leaves a note for a thread. The heap's lock keeps the thread from ending
 * meanwhile. Returns its task (NULL: no such thread)
 */
static struct VMThread *Ask(JNIEnv *env, HEAPHANDLE thread, unsigned long set, unsigned long clear, HEAPHANDLE throwable) {
	JavaVM *vm = (JavaVM *)(*env)->reserved0;
	struct JavaHeapDescriptor *heap = (struct JavaHeapDescriptor *)(*vm)->reserved0;
	struct VMThread *thrd;
	unsigned long old;

	JAmigaLock(&(heap->lock));
	thrd = FindThreadMem(*vm, thread);
	if(thrd && thrd->requests & THREAD_ENDING) thrd = NULL;
	if(thrd) {
		Forbid();
		old = thrd->requests;
		if(set & THREAD_STOP) thrd->stopWith = throwable;
		thrd->requests = (old & ~clear) | set;
		if((set & THREAD_STOP) || (old & clear & THREAD_SUSPEND && old & THREAD_PARKED))
			Signal(thrd->systemTask, SIGBREAKF_CTRL_E);
		Permit();
	}
	JAmigaUnlock(&(heap->lock));
	return thrd;
}

void JaSuspend(JNIEnv *env, HEAPHANDLE thread) {
	JavaVM *vm = (JavaVM *)(*env)->reserved0;
	struct JavaHeapDescriptor *heap = (struct JavaHeapDescriptor *)(*vm)->reserved0;
	struct VMThread *me = (struct VMThread *)(*env)->reserved1, *thrd;
	int i, idle = 0, done = 0;

	if(!Ask(env, thread, THREAD_SUSPEND, 0, NULL)) return;
	if(me->javaThread == thread) {
		JaRequests(env);
		return;
	}
	JaLoopsForThreads(vm, 1);
	// Until it stands still. A thread that waits for something (a lock, a
	// key in the Shell) is as good as that
	for(i = 0; i < 50 && !done; i++) {
		JAmigaLock(&(heap->lock));
		thrd = FindThreadMem(*vm, thread);
		if(!thrd || !Unseen(thrd->requests)) done = 1;
		else {
			idle = thrd->systemTask->tc_State == TS_WAIT ? idle + 1 : 0;
			if(idle >= 3) done = 1;
		}
		JAmigaUnlock(&(heap->lock));
		if(!done) Delay(1);
	}
}

void JaResume(JNIEnv *env, HEAPHANDLE thread) {
	if(Ask(env, thread, 0, THREAD_SUSPEND, NULL)) JaLoopsForThreads((JavaVM *)(*env)->reserved0, 0);
}

void JaStop(JNIEnv *env, HEAPHANDLE thread, HEAPHANDLE throwable) {
	struct VMThread *me = (struct VMThread *)(*env)->reserved1;

	if(!throwable) {
		// the thread itself: from here on it ends
		Forbid();
		me->requests |= THREAD_ENDING;
		Permit();
		JaEndRequests((JavaVM *)(*env)->reserved0, me);
	}
	else if(me->javaThread == thread) me->exception = throwable;
	else if(Ask(env, thread, THREAD_STOP, THREAD_SUSPEND, throwable))
		JaLoopsForThreads((JavaVM *)(*env)->reserved0, 1);
}

int JaThreadLevel(int priority) {
	if(priority <= 0 || (priority >= 4 && priority <= 6)) return 0;		// (0: not known)
	levelsUsed = 1;
	return priority <= 3 ? -1 : 1;
}

void JaSetPriority(JNIEnv *env, HEAPHANDLE thread, int priority) {
	JavaVM *vm = (JavaVM *)(*env)->reserved0;
	struct JavaHeapDescriptor *heap = (struct JavaHeapDescriptor *)(*vm)->reserved0;
	struct VMThread *thrd;
	int level = JaThreadLevel(priority);

	JAmigaLock(&(heap->lock));
	thrd = FindThreadMem(*vm, thread);
	if(thrd && level != thrd->level) {
		// (relative: the MIDI synthesizer raises its process by itself)
		JaChangePri(thrd->systemTask, level - thrd->level);
		thrd->level = level;
	}
	JAmigaUnlock(&(heap->lock));
}

/* ready to run, but another process runs */
#define READY(thrd) ((thrd) && (thrd)->systemTask && (thrd)->systemTask->tc_State == TS_READY)

int JaLiftStarving(JavaVM *vm) {
	struct JavaHeapDescriptor *heap = (struct JavaHeapDescriptor *)(*vm)->reserved0;
	struct VMThread *thrd;
	int i, pri, top = -128, found = 0;

	if(!levelsUsed) return 0;
	JAmigaLock(&(heap->lock));
	for(i = 0; i < heap->entryCount; i++) {
		if(!(HeapEntryAt(heap, i)->status & MEM_STATUS_THREAD)) continue;
		thrd = (struct VMThread *)HeapEntryAt(heap, i)->address;
		if(READY(thrd) && thrd->systemTask->tc_Node.ln_Pri > top) top = thrd->systemTask->tc_Node.ln_Pri;
	}
	// The watcher, which calls this, must stay above all it lifts: it has to
	// take that back. (A thread may have borrowed the watcher's priority)
	if(top > jamigaBasePri + WATCHER_PRI - 2) top = jamigaBasePri + WATCHER_PRI - 2;
	for(i = 0; i < heap->entryCount; i++) {
		if(!(HeapEntryAt(heap, i)->status & MEM_STATUS_THREAD)) continue;
		thrd = (struct VMThread *)HeapEntryAt(heap, i)->address;
		if(!READY(thrd) || thrd->lifted || (pri = thrd->systemTask->tc_Node.ln_Pri) >= top) continue;
		thrd->lifted = top + 1 - pri;
		JaChangePri(thrd->systemTask, thrd->lifted);
		found = 1;
	}
	JAmigaUnlock(&(heap->lock));
	return found;
}

void JaLowerLifted(JavaVM *vm) {
	struct JavaHeapDescriptor *heap = (struct JavaHeapDescriptor *)(*vm)->reserved0;
	struct VMThread *thrd;
	int i;

	JAmigaLock(&(heap->lock));
	for(i = 0; i < heap->entryCount; i++) {
		if(!(HeapEntryAt(heap, i)->status & MEM_STATUS_THREAD)) continue;
		thrd = (struct VMThread *)HeapEntryAt(heap, i)->address;
		if(!thrd || !thrd->lifted) continue;
		JaChangePri(thrd->systemTask, -thrd->lifted);
		thrd->lifted = 0;
	}
	JAmigaUnlock(&(heap->lock));
}

/*
 * Exec shares the time only among processes of the same priority, so a
 * thread that calls yield() until another one has done something must really
 * wait: threads with a lower priority would never run.
 */
void JaYield(void) {
	struct MsgPort port;
	struct timerequest req;
	BYTE bit;
	struct Node *next;
	ULONG micros = levelsUsed ? 5000 : 200;

	// Nobody wants to run. (AmigaOS 4 and MorphOS keep other lists)
	if(SysBase->LibNode.lib_Version < 50) {
		Forbid();
		next = SysBase->TaskReady.lh_Head;
		// (a thread with a lower priority runs only while this one waits)
		if(!next->ln_Succ) next = NULL;
		else micros = next->ln_Pri < SysBase->ThisTask->tc_Node.ln_Pri ? 20000 : 200;
		Permit();
		if(!next) return;
	}

	bit = AllocSignal(-1);
	if(bit == -1) return;
	memset(&port, 0, sizeof(port));
	memset(&req, 0, sizeof(req));
	port.mp_Node.ln_Type = NT_MSGPORT;
	port.mp_Flags = PA_SIGNAL;
	port.mp_SigBit = bit;
	port.mp_SigTask = FindTask(NULL);
	port.mp_MsgList.lh_Head = (struct Node *)&port.mp_MsgList.lh_Tail;
	port.mp_MsgList.lh_TailPred = (struct Node *)&port.mp_MsgList.lh_Head;
	port.mp_MsgList.lh_Type = NT_MESSAGE;
	req.tr_node.io_Message.mn_Node.ln_Type = NT_REPLYMSG;
	req.tr_node.io_Message.mn_ReplyPort = &port;
	req.tr_node.io_Message.mn_Length = sizeof(req);
	if(!OpenDevice((STRPTR)TIMERNAME, UNIT_MICROHZ, (struct IORequest *)&req, 0)) {
		req.tr_node.io_Command = TR_ADDREQUEST;
		req.tr_time.tv_secs = 0;
		req.tr_time.tv_micro = micros;
		DoIO((struct IORequest *)&req);
		CloseDevice((struct IORequest *)&req);
	}
	FreeSignal(bit);
}
