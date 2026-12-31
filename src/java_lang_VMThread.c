/*
 * File:    src/java_lang_VMThread.c
 * Project: JAmiga
 *
 * Copyright (C) 2003-2004 Peter Werno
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
 * This file implements the native methods of the
 * java.lang.VMThread class
 */

#include <setjmp.h>
#include <string.h>
#include <proto/exec.h>
#include <proto/dos.h>
#include <dos/dostags.h>
#include <devices/timer.h>

#include "config.h"
#include "java_lang_VMThread.h"
#include "natives.h"
#include "locking.h"
#include "monitor.h"
#include "gc.h"
#include "jnienv.h"
#include "ctrlc.h"
#include "threads.h"

jobject nextThread = NULL;
JavaVM *nextThreadVM = NULL;
static jobject nextJavaThread = NULL;
/* Of the thread that is being started: 1 = it runs, 2 = no memory for it */
static volatile int nextThreadState;

/* Tells the thread that waits in VMThread.start() */
static void ThreadStarted(struct JavaHeapDescriptor *jhd, int state) {
    JAmigaLock(&(jhd->lock));
    nextThreadState = state;
    JAmigaNotifyAll(&(jhd->lock));
    JAmigaUnlock(&(jhd->lock));
}

/**
 * This method handles the starting of a new thread
 */
void
#if (JA_TARGETOS == JA_CLASSIC)
__saveds
#endif
startThread(void) {
    JavaVM *vm = nextThreadVM;
    jobject vmThread = nextThread;
    struct JavaHeapDescriptor *jhd = (struct JavaHeapDescriptor *)((*vm)->reserved0);
    struct VMThread *thrd = NULL;
    jmethodID methodID;
    jfieldID fieldID;
    jclass vmThrdCl;
    HEAPHANDLE h;
    JNIEnv *env;

    // Create new environment & new thread structures
    h = RequestHeapMem(*vm, sizeof(struct JNINativeInterface), MEM_STATUS_LOCKED | MEM_STATUS_ALWAYSREACHED);
    env = (struct JNINativeInterface **)h;
    if(!h || !(*env)) {
        ThreadStarted(jhd, 2);
        return;
    }

    // Initialize libraries and register the vm-linked-in natives
    InitializeNativeInterface(vm, *env);

    // Create new Thread structure
    h = RequestHeapMem(*vm, sizeof(struct VMThread), MEM_STATUS_LOCKED | MEM_STATUS_ALWAYSREACHED | MEM_STATUS_THREAD);
    thrd = h ? GetHeapAddress(*vm, h) : NULL;
    if(!thrd) {
        ReleaseHeapMem(*vm, (HEAPHANDLE)env);
        ThreadStarted(jhd, 2);
        return;
    }

    // Fill Thread structure
    JaInitThread(thrd);
    // (known from the start: stop() and others may come at once)
    thrd->javaThread = nextJavaThread;
    thrd->env = env;
    thrd->systemTask = FindTask(NULL);
    thrd->exception = NULL;
    thrd->currentFrame = NULL;
    SetThreadStack(thrd);
    thrd->jitDepth = 0;
    thrd->interrupted = JNI_FALSE;
    thrd->next = NULL;
    thrd->currentLock = NULL;
    thrd->frameCacheCount = 0;
    thrd->exitJump = NULL;
    InitFrameArea(vm, thrd);
    AddLockOwner(thrd);

    (*env)->reserved1 = (void *)thrd;

    // The calling thread goes on (nextThread is not valid any more then)
    ThreadStarted(jhd, 1);

#ifdef JAMIGA_JDK17
    // Thread itself is all there is
    vmThrdCl = (*env)->GetObjectClass(env, vmThread);
#else
    vmThrdCl = (*env)->FindClass(env, "java/lang/VMThread");
    fieldID  = (*env)->GetFieldID(env, vmThrdCl, "thread", "Ljava/lang/Thread;");

    while(!thrd->javaThread) {
        thrd->javaThread = (*env)->GetObjectField(env, vmThread, fieldID);
        if(!thrd->javaThread) Delay(1);
    }
#endif

    // start "run" method
    methodID = (*env)->GetMethodID(env, vmThrdCl, "run", "()V");

    {
        // System.exit() in this thread jumps back here (see VMRuntime.exit)
        jmp_buf exitJump;
        thrd->exitJump = &exitJump;
        if(!setjmp(exitJump))
#ifdef JAMIGA_JDK17
        {
            (*env)->CallVoidMethod(env, vmThread, methodID);
            Java17EndThread(env, vmThread);
        }
#else
            (*env)->CallVoidMethod(env, vmThread, methodID);
#endif
        thrd->exitJump = NULL;
    }

    // Finally, thread has finished, so remove thread from list
    JaEndRequests(vm, thrd);
#ifdef JAMIGA_JDK17
    Java17CloseTimer(thrd);
#endif
    FreeFrameCache(env);
    RemoveLockOwner(thrd);
    thrd->env = NULL;
    ReleaseHeapMem(*vm, (HEAPHANDLE)env);

    // At exit main goes on as soon as this entry is gone: it frees all memory
    // and the program itself. Forbid() lasts until this process has ended, so
    // that it no longer runs any code of the VM by then.
    Forbid();
    ReleaseHeapMem(*vm, h);
}

/**
 * This method starts a new thread
 *
 * Class:   java.lang.VMThread
 * Method:  start
 * Type:    (J)V
 *
 * @param env (JNIEnv *) the environment
 * @param frame (struct MethodFrame *)
 */
void JAmiga_java_lang_VMThread_start(JNIEnv *env, struct MethodFrame *frame) {
    JavaVM *vm = (JavaVM *)((*env)->reserved0);
    struct JavaHeapDescriptor *jhd = (struct JavaHeapDescriptor *)((*vm)->reserved0);
    jobject thread = (jobject)frame->locals[0];
    struct Process *proc = NULL;
#if (JA_TARGETOS != JA_MORPHOS) && (JA_TARGETOS != JA_CLASSIC) && (JA_TARGETOS != JA_AMIGAOS4) && (JA_TARGETOS != JA_AROS)
    jclass clazz;
    jmethodID methodID;
#endif
#ifdef JAMIGA_JDK17
    // What the program asks for (a long, usually 0)
    unsigned long *size = (unsigned long *)(*(char **)thread + (int)(*env)->GetFieldID(env, (*env)->GetObjectClass(env, thread), "stackSize", "J"));
    unsigned long wanted = size[0] ? MAXSTACKSIZE : size[1];
#else
    // What the program asks for (a long, usually 0)
    unsigned long wanted = frame->locals[1] ? MAXSTACKSIZE : frame->locals[2];
#endif
    unsigned long stackSize = NATIVESTACKSIZE;
    int attempt;
    jobject javaThread = NULL;

    if(wanted) stackSize = wanted < MINSTACKSIZE ? MINSTACKSIZE : wanted > MAXSTACKSIZE ? MAXSTACKSIZE : (wanted + 3) & ~3UL;

    // The process gets the Java thread's name (shown by task lists and by
    // JAMIGAPROF=classes); CreateNewProc() copies it
    char procName[48];
    strcpy(procName, "JAmiga thread");
    {
#ifdef JAMIGA_JDK17
        jobject jt = thread;
        // (isAlive() must be true as soon as start() returns)
        unsigned long *eetop = (unsigned long *)(*(char **)thread + (int)(*env)->GetFieldID(env, (*env)->GetObjectClass(env, thread), "eetop", "J"));
        eetop[1] = 1;
        *(unsigned long *)(*(char **)thread + (int)(*env)->GetFieldID(env, (*env)->GetObjectClass(env, thread), "threadStatus", "I")) = 5;
#else
        jclass vmtCls = (*env)->GetObjectClass(env, thread);
        jfieldID tf = vmtCls ? (*env)->GetFieldID(env, vmtCls, "thread", "Ljava/lang/Thread;") : 0;
        jobject jt = tf ? (*env)->GetObjectField(env, thread, tf) : NULL;
#endif
        javaThread = jt;
        jclass tCls = jt ? (*env)->GetObjectClass(env, jt) : NULL;
        jfieldID nf = tCls ? (*env)->GetFieldID(env, tCls, "name", "Ljava/lang/String;") : 0;
        jstring jn = nf ? (jstring)(*env)->GetObjectField(env, jt, nf) : NULL;
        if(jn) {
            const char *n = (*env)->GetStringUTFChars(env, jn, NULL);
            if(n) {
                strncpy(procName, n, sizeof(procName) - 1);
                procName[sizeof(procName) - 1] = 0;
                (*env)->ReleaseStringUTFChars(env, jn, n);
            }
        }
    }

    // The stack needs its memory in one piece: without that try the usual size,
    // and then collect garbage
    for(attempt = 0; !proc && attempt < 3; attempt++) {
        if(attempt == 1) {
            if(stackSize <= NATIVESTACKSIZE) continue;
            stackSize = NATIVESTACKSIZE;
        }
        if(attempt == 2) {
            RunGC(env);
            RunGC(env);
        }

        //lock complete vm
        JAmigaLock(&(jhd->lock));

        while(nextThreadVM) JAmigaWaitTime(&(jhd->lock), 500, 0);
        nextThread = thread;
        nextThreadVM = vm;
        nextJavaThread = javaThread;
        nextThreadState = 0;
#if defined(JA_AMIGA) || (JA_TARGETOS == JA_AROS)
        proc = CreateNewProcTags(JA_NP_NATIVE NP_Entry, startThread, JA_NP_STACK(stackSize), NP_Name, procName, TAG_END);
        // (not interruptible: the new process still needs nextThread)
        while(proc && !nextThreadState) JAmigaWaitNotify(&(jhd->lock));
        if(nextThreadState == 2) proc = NULL;
#else
        clazz = (*env)->FindClass(env, "java/lang/VMThread");
        methodID = (*env)->GetMethodID(env, clazz, "run", "()V");
        (*env)->CallVoidMethod(env, thread, methodID);
        attempt = 2;
#endif

        nextThread = nextJavaThread = NULL;
        nextThreadVM = NULL;

        JAmigaUnlock(&(jhd->lock));
    }

#if (JA_TARGETOS == JA_MORPHOS) || (JA_TARGETOS == JA_CLASSIC) || (JA_TARGETOS == JA_AMIGAOS4) || (JA_TARGETOS == JA_AROS)
    if(!proc) (*env)->ThrowNew(env, (*env)->FindClass(env, "java/lang/OutOfMemoryError"), "unable to create a process");
#endif
}

/* The java.lang.Thread of the VMThread whose method was called */
static jobject ThreadOf(JNIEnv *env, struct MethodFrame *frame) {
#ifdef JAMIGA_JDK17
    return (jobject)frame->locals[0];
#endif
    static jfieldID fieldID = 0;    // the event thread asks after every event
    jobject vmThread = (jobject)frame->locals[0];

    if(!fieldID) fieldID = (*env)->GetFieldID(env, (*env)->GetObjectClass(env, vmThread), "thread", "Ljava/lang/Thread;");
    return (*env)->GetObjectField(env, vmThread, fieldID);
}

/**
 * This method interrupts a thread
 *
 * Class:   java.lang.VMThread
 * Method:  interrupt
 * Type:    ()V
 *
 * @param env (JNIEnv *) the environment
 * @param frame (struct MethodFrame *)
 */
void JAmiga_java_lang_VMThread_interrupt(JNIEnv *env, struct MethodFrame *frame) {
    JavaVM *vm = (JavaVM *)(*env)->reserved0;
    struct JavaHeapDescriptor *jhd = (struct JavaHeapDescriptor *)((*vm)->reserved0);
    jobject thread = ThreadOf(env, frame);
    struct VMThread *thrd;

    // (locked, so that the thread does not end meanwhile)
    JAmigaLock(&(jhd->lock));
    thrd = FindThreadMem(*vm, thread);
    if(thrd) {
        thrd->interrupted = 1;
        // Wake the thread if it waits on a lock or a message port:
        // CTRL-E is JAmiga's interrupt signal
        if(thrd->systemTask) Signal(thrd->systemTask, SIGBREAKF_CTRL_E);
    }
    JAmigaUnlock(&(jhd->lock));
}

/**
 * Checks, if a thread has been interrupted
 *
 * Class:   java.lang.VMThread
 * Method:  isInterrupted
 * Type:    ()Z
 *
 * @param env (JNIEnv *) the environment
 * @param frame (struct MethodFrame *)
 */
void JAmiga_java_lang_VMThread_isInterrupted(JNIEnv *env, struct MethodFrame *frame) {
    JavaVM *vm = (JavaVM *)(*env)->reserved0;
    struct VMThread *thrd;
    jobject thread = ThreadOf(env, frame);

    // find thread (usually the one that asks) and return interrupted flag
    thrd = (struct VMThread *)(*env)->reserved1;
    if(thrd->javaThread != thread) thrd = FindThreadMem(*vm, thread);
    frame->stack[frame->stackPointer++] = (thrd)?thrd->interrupted:JNI_TRUE;
}

/**
 * suspends a thread, until it gets resumed
 *
 * Class:   java.lang.VMThread
 * Method:  suspend
 * Type:    ()V
 *
 * @param env (JNIEnv *) the environment
 * @param frame (struct MethodFrame *)
 */
void JAmiga_java_lang_VMThread_suspend(JNIEnv *env, struct MethodFrame *frame) {
    JaSuspend(env, (HEAPHANDLE)ThreadOf(env, frame));
}

/**
 * resumes a thread that had been suspended previously
 *
 * Class:   java.lang.VMThread
 * Method:  resume
 * Type:    ()V
 *
 * @param env (JNIEnv *) the environment
 * @param frame (struct MethodFrame *)
 */
void JAmiga_java_lang_VMThread_resume(JNIEnv *env, struct MethodFrame *frame) {
    JaResume(env, (HEAPHANDLE)ThreadOf(env, frame));
}

/**
 * sets a thread's priority
 *
 * Class:   java.lang.VMThread
 * Method:  nativeSetPriority
 * Type:    (I)V
 *
 * @param env (JNIEnv *) the environment
 * @param frame (struct MethodFrame *)
 */
void JAmiga_java_lang_VMThread_nativeSetPriority(JNIEnv *env, struct MethodFrame *frame) {
    // Thread keeps the number; it has no effect, see threads.h
}

/**
 * stops a thread by throwing an exception into it
 *
 * Class:   java.lang.VMThread
 * Method:  nativeStop
 * Type:    (Ljava/lang/Throwable;)V   (null: the calling thread is about to end, stop() does nothing any more)
 *
 * @param env (JNIEnv *) the environment
 * @param frame (struct MethodFrame *)
 */
void JAmiga_java_lang_VMThread_nativeStop(JNIEnv *env, struct MethodFrame *frame) {
    JaStop(env, (HEAPHANDLE)ThreadOf(env, frame), (HEAPHANDLE)frame->locals[1]);
}

/**
 * returns the currently executing thread object
 *
 * Class:   java.lang.VMThread
 * Method:  currentThread
 * Type:    ()Ljava/lang/Thread;
 * STATICMETHOD
 *
 * @param env (JNIEnv *) the environment
 * @param frame (struct MethodFrame *)
 */
void JAmiga_java_lang_VMThread_currentThread(JNIEnv *env, struct MethodFrame *frame) {
    struct VMThread *thrd = (*env)->reserved1;

    frame->stack[frame->stackPointer++] = (unsigned long)thrd->javaThread;
}

/**
 * Tells if the current thread holds the lock of an object
 *
 * Class:   java.lang.VMThread
 * Method:  holdsLock
 * Type:    (Ljava/lang/Object;)Z
 * STATICMETHOD
 *
 * @param env (JNIEnv *) the environment
 * @param frame (struct MethodFrame *)
 */
void JAmiga_java_lang_VMThread_holdsLock(JNIEnv *env, struct MethodFrame *frame) {
    HEAPHANDLE obj = (HEAPHANDLE)frame->locals[0];
    unsigned long result = 0;

    if(!obj) (*env)->ThrowNew(env, (*env)->FindClass(env, "java/lang/NullPointerException"), NULL);
    else if(ObjectOwned(env, obj)) result = 1;
    frame->stack[frame->stackPointer++] = result;
}

/**
 * "yields" the current thread to allow others to run
 *
 * Class:   java.lang.VMThread
 * Method:  yield
 * Type:    ()V
 * STATICMETHOD
 *
 * @param env (JNIEnv *) the environment
 * @param frame (struct MethodFrame *)
 */
void JAmiga_java_lang_VMThread_yield(JNIEnv *env, struct MethodFrame *frame) {
    JaYield();
    JaRequests(env);
}

/**
 * sleeps for a number of milli-/nano-seconds
 *
 * Class:   java.lang.VMThread
 * Method:  sleep
 * Type:    (JI)V
 * STATICMETHOD
 *
 * @param env (JNIEnv *) the environment
 * @param frame (struct MethodFrame *)
 */
void JAmiga_java_lang_VMThread_sleep(JNIEnv *env, struct MethodFrame *frame) {
    jlong ms = ((jlong *)&frame->locals[0])[0];
#ifdef JAMIGA_JDK17
    jint ns = 0;
#else
    jint ns = frame->locals[2];
#endif

#if JA_TARGETOS == JA_LINUX || JA_TARGETOS == JA_MACOSX
    // COME BACK !!!!
#else
    // Interruptible (Thread.interrupt() and the VM's exit send CTRL-E):
    // a program whose thread sleeps in a loop could not be ended before
    struct VMThread *thrd = (struct VMThread *)(*env)->reserved1;
#ifndef JAMIGA_JDK17
    struct MsgPort *port;
    struct timerequest *req = NULL;
#endif
    ULONG sig = 0;
    jclass excCl;

    JaWaitBegins(env);
    if(thrd && (thrd->interrupted || (thrd->requests & THREAD_STOP))) sig = SIGBREAKF_CTRL_E;
    else if(ms > 0 || ns > 0) {
#ifdef JAMIGA_JDK17
        struct Java17Timer timer;
        ULONG timerSig = Java17StartTimer(&timer, thrd, ms * 1000);

        // (without a timer it has slept for a moment)
        while(timerSig) {
            sig = Wait(timerSig | SIGBREAKF_CTRL_E);
            // Main is also woken by a CTRL-C and by System.exit() in
            // another thread; with shutdown hooks it goes on sleeping
            if((sig & SIGBREAKF_CTRL_E) && !Java17Interrupted(thrd) && !JaExitDue()) sig &= ~SIGBREAKF_CTRL_E;
            if(sig) break;
        }
        if(timerSig) Java17StopTimer(&timer);
        else Delay((int)(ms / 20L));
        sig &= SIGBREAKF_CTRL_E;
#else
        port = CreateMsgPort();
        if(port) req = (struct timerequest *)CreateIORequest(port, sizeof(struct timerequest));
        if(req && !OpenDevice(TIMERNAME, UNIT_MICROHZ, (struct IORequest *)req, 0)) {
            req->tr_node.io_Command = TR_ADDREQUEST;
            req->tr_time.tv_secs = (ULONG)(ms / 1000L);
            req->tr_time.tv_micro = (ULONG)(ms % 1000L) * 1000 + ns / 1000;
            if(!req->tr_time.tv_secs && !req->tr_time.tv_micro) req->tr_time.tv_micro = 1;
            SendIO((struct IORequest *)req);
            for(;;) {
                sig = Wait((1L << port->mp_SigBit) | SIGBREAKF_CTRL_E);
                // Main is also woken by a CTRL-C and by System.exit() in
                // another thread; with shutdown hooks it goes on sleeping
                if(sig != SIGBREAKF_CTRL_E || JaMainInterrupted() || JaExitDue()) break;
            }
            sig &= SIGBREAKF_CTRL_E;
            if(!CheckIO((struct IORequest *)req)) AbortIO((struct IORequest *)req);
            WaitIO((struct IORequest *)req);
            CloseDevice((struct IORequest *)req);
        }
        else Delay((int)(ms / 20L) + 1);     // no timer: at least sleep
        if(req) DeleteIORequest((struct IORequest *)req);
        if(port) DeleteMsgPort(port);
#endif
    }
    if(sig) SetSignal(0L, SIGBREAKF_CTRL_E);
    if(JaWaitEnds(env)) return;     // stop()
    if(sig) {
        JaCheckExitRequest();   // main: CTRL-C, System.exit() in another thread
        if(thrd) thrd->interrupted = JNI_FALSE;
#ifdef JAMIGA_JDK17
        Java17ClearInterrupted(env);
#endif
        if(JaEndsHere(env, frame)) JaEndThread(env);
        excCl = (*env)->FindClass(env, "java/lang/InterruptedException");
        if(excCl) (*env)->ThrowNew(env, excCl, "sleep interrupted");
    }
#endif
}

/**
 * Checks, if the curren thread has been interrupted. If this was
 * the case, JNI_TRUE is returned and the interruption flag cleared.
 * Otherwise, JNI_FALSE is returned.
 *
 * Class:   java.lang.VMThread
 * Method:  interrupted
 * Type:    ()Z
 * STATICMETHOD
 *
 * @param env (JNIEnv *) the environment
 * @param frame (struct MethodFrame*)
 */
void JAmiga_java_lang_VMThread_interrupted(JNIEnv *env, struct MethodFrame *frame) {
    struct VMThread *thrd = (*env)->reserved1;

    frame->stack[frame->stackPointer++] = thrd->interrupted;
    thrd->interrupted = JNI_FALSE;
}






