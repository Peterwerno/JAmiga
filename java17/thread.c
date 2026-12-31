/*
 * File:    java17/thread.c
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
 * java.lang.Thread, and the waiting of java.util.concurrent (park, unpark).
 * Starting, sleeping and so on is in src/java_lang_VMThread.c.
 */

#include "java17.h"
#include "java_lang_VMThread.h"
#include "java_lang_VMSystem.h"
#include "threads.h"
#include "ctrlc.h"
#include <devices/timer.h>

/* An InterruptedException takes the note away that Thread keeps itself, too */
void Java17ClearInterrupted(JNIEnv *env) {
	static jfieldID id = 0;
	struct VMThread *thrd = (struct VMThread *)(*env)->reserved1;

	if(!thrd || !thrd->javaThread) return;
	if(!id) id = (*env)->GetFieldID(env, (*env)->FindClass(env, "java/lang/Thread"), "interrupted", "Z");
	FIELD(thrd->javaThread, id) = 0;
}

static NATIVE(ClearInterruptEvent) {
	((struct VMThread *)(*env)->reserved1)->interrupted = JNI_FALSE;
}

/*
 * Starts a timer. Returns its signal for Wait(); without one a moment has
 * passed and the result is 0. The timer of a thread stays open for the next
 * time: that is much faster than to open timer.device for every wait.
 */
unsigned long Java17StartTimer(struct Java17Timer *t, struct VMThread *thrd, long long micros) {
	struct timerequest *req = NULL;

	// (at the end of main nothing would close it)
	if(thrd && (thrd->systemTask == jamigaMainTask || thrd->timerUsed)) thrd = NULL;
	t->thrd = thrd;
	if(thrd && thrd->timer) {
		t->port = thrd->timerPort;
		t->request = thrd->timer;
		req = (struct timerequest *)t->request;
		SetSignal(0, 1UL << t->port->mp_SigBit);
	}
	else {
		t->port = CreateMsgPort();
		if(t->port) req = (struct timerequest *)CreateIORequest(t->port, sizeof(struct timerequest));
		if(req && OpenDevice((STRPTR)TIMERNAME, UNIT_MICROHZ, (struct IORequest *)req, 0)) {
			DeleteIORequest((struct IORequest *)req);
			req = NULL;
		}
		t->request = (struct IORequest *)req;
		if(!req) {
			if(t->port) DeleteMsgPort(t->port);
			Delay(1);
			return 0;
		}
		if(thrd) {
			thrd->timerPort = t->port;
			thrd->timer = t->request;
		}
	}
	if(thrd) thrd->timerUsed = 1;
	req->tr_node.io_Command = TR_ADDREQUEST;
	req->tr_time.tv_secs = micros / 1000000 > 100000000 ? 100000000 : (ULONG)(micros / 1000000);
	req->tr_time.tv_micro = (ULONG)(micros % 1000000);
	if(!req->tr_time.tv_secs && !req->tr_time.tv_micro) req->tr_time.tv_micro = 1;
	SendIO((struct IORequest *)req);
	return 1UL << t->port->mp_SigBit;
}

/* (only if there was a signal) */
void Java17StopTimer(struct Java17Timer *t) {
	if(!CheckIO(t->request)) AbortIO(t->request);
	WaitIO(t->request);
	if(t->thrd) {
		t->thrd->timerUsed = 0;
		return;
	}
	CloseDevice(t->request);
	DeleteIORequest(t->request);
	DeleteMsgPort(t->port);
}

/* The calling thread ends */
void Java17CloseTimer(struct VMThread *thrd) {
	if(!thrd->timer) return;
	if(thrd->timerUsed) {
		if(!CheckIO(thrd->timer)) AbortIO(thrd->timer);
		WaitIO(thrd->timer);
	}
	CloseDevice(thrd->timer);
	DeleteIORequest(thrd->timer);
	DeleteMsgPort(thrd->timerPort);
	thrd->timer = NULL;
}

/*
 * park(boolean absolute, long time): waits until another thread calls
 * unpark(), or has done so since the last time; until an interrupt; or until
 * the time is over (nanoseconds, or a date in milliseconds). It may return
 * without a reason, too.
 */
static NATIVE(Park) {
	struct VMThread *thrd = (struct VMThread *)(*env)->reserved1;
	jlong time = ARGLONG(2), micros = time / 1000;
	struct Java17Timer timer;
	ULONG timerSig = 0;
	int go;

	if(ARG(1)) {
		unsigned long stack[2];
		struct MethodFrame help = *frame;

		help.stack = stack;
		help.stackPointer = 0;
		JAmiga_java_lang_VMSystem_currentTimeMillis(env, &help);
		micros = (time - (((jlong)stack[0] << 32) | stack[1])) * 1000;
		if(micros <= 0) time = 0;
	}
	if(ARG(1) || time) {
		if(time <= 0) {
			thrd->parkPermit = 0;
			return;
		}
		timerSig = Java17StartTimer(&timer, thrd, micros);
	}

	JaWaitBegins(env);
	Forbid();
	thrd->parked = 1;
	go = thrd->parkPermit || thrd->interrupted || (thrd->requests & THREAD_STOP) || (time && !timerSig);
	// (Wait() lets the others run in spite of the Forbid())
	if(!go) Wait(SIGBREAKF_CTRL_E | timerSig);
	thrd->parked = 0;
	thrd->parkPermit = 0;
	Permit();
	if(!thrd->interrupted) SetSignal(0L, SIGBREAKF_CTRL_E);

	if(timerSig) Java17StopTimer(&timer);
	if(JaWaitEnds(env)) return;
	JaCheckExitRequest();
	if(JaEndsHere(env, frame)) JaEndThread(env);
}

static NATIVE(Unpark) {
	JavaVM *vm = (JavaVM *)(*env)->reserved0;
	struct JavaHeapDescriptor *jhd = (struct JavaHeapDescriptor *)(*vm)->reserved0;
	struct VMThread *thrd;

	if(!ARG(1)) return;
	JAmigaLock(&(jhd->lock));
	thrd = FindThreadMem(*vm, (HEAPHANDLE)ARG(1));
	if(thrd) {
		Forbid();
		thrd->parkPermit = 1;
		if(thrd->parked && thrd->systemTask) Signal(thrd->systemTask, SIGBREAKF_CTRL_E);
		Permit();
	}
	JAmigaUnlock(&(jhd->lock));
}

/* All threads that run */
static NATIVE(GetThreads) {
	JavaVM *vm = (JavaVM *)(*env)->reserved0;
	struct JavaHeapDescriptor *heap = (struct JavaHeapDescriptor *)(*vm)->reserved0;
	HEAPHANDLE threads[256];
	struct VMThread *thrd;
	int i = 0, n = 0;
	jobjectArray result;

	JAmigaLock(&(heap->lock));
	while(n < 256 && (thrd = NextVMThread(heap, &i)) != NULL) if(thrd->javaThread) threads[n++] = thrd->javaThread;
	JAmigaUnlock(&(heap->lock));
	result = (*env)->NewObjectArray(env, n, (*env)->FindClass(env, "java/lang/Thread"), NULL);
	if(!result) return;
	memcpy(ELEMENTS(result), threads, n * sizeof(HEAPHANDLE));
	RESULT(result);
}

/* dumpThreads(Thread[]): nobody may look at the stack of a thread that runs,
   so all of them are empty */
static NATIVE(DumpThreads) {
	jclass element = (*env)->FindClass(env, "java/lang/StackTraceElement"), array = (*env)->FindClass(env, "[Ljava/lang/StackTraceElement;");
	int count = LENGTH(ARG(0)), i;
	jobjectArray result, stack;

	result = array ? (*env)->NewObjectArray(env, count, array, NULL) : NULL;
	for(i = 0; result && i < count; i++) {
		stack = (*env)->NewObjectArray(env, 0, element, NULL);
		if(!stack) return;
		((jobject *)ELEMENTS(result))[i] = stack;
	}
	if(result) RESULT(result);
}

#define THREAD(name, type, function) { "java/lang/Thread", name, type, function, SPECIAL }

static struct JNINativeMethod methods[] = {
	THREAD("registerNatives", "()V", J17_Nothing),
	THREAD("currentThread", "()Ljava/lang/Thread;", JAmiga_java_lang_VMThread_currentThread),
	THREAD("yield", "()V", JAmiga_java_lang_VMThread_yield),
	THREAD("sleep", "(J)V", JAmiga_java_lang_VMThread_sleep),
	THREAD("start0", "()V", JAmiga_java_lang_VMThread_start),
	THREAD("holdsLock", "(Ljava/lang/Object;)Z", JAmiga_java_lang_VMThread_holdsLock),
	THREAD("dumpThreads", "([Ljava/lang/Thread;)[[Ljava/lang/StackTraceElement;", DumpThreads),
	THREAD("getThreads", "()[Ljava/lang/Thread;", GetThreads),
	THREAD("setPriority0", "(I)V", J17_Nothing),
	THREAD("suspend0", "()V", JAmiga_java_lang_VMThread_suspend),
	THREAD("resume0", "()V", JAmiga_java_lang_VMThread_resume),
	THREAD("stop0", "(Ljava/lang/Object;)V", JAmiga_java_lang_VMThread_nativeStop),
	THREAD("interrupt0", "()V", JAmiga_java_lang_VMThread_interrupt),
	THREAD("clearInterruptEvent", "()V", ClearInterruptEvent),
	THREAD("setNativeName", "(Ljava/lang/String;)V", J17_Nothing),
	{ "jdk/internal/misc/Unsafe", "park", "(ZJ)V", Park, SPECIAL },
	{ "jdk/internal/misc/Unsafe", "unpark", "(Ljava/lang/Object;)V", Unpark, SPECIAL },
};

struct JNINativeLibrary java17Thread = { "java17Thread", 1, COUNT(methods), methods };
