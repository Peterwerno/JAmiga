/*
 * File:    native/java/lang/Thread.cpp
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
 * Implements the native method of the gnu classpath java.lang.Thread class
 */

#include <stdlib.h>
#include <time.h>

#include "Thread.h"
#include "StringRepository.h"
#include "JAmiga.h"
#include "Stack.h"

#ifdef __AMIGA__
#include <proto/dos.h>
//#include <clib/dos_protos.h>
#endif

// Create a new instance of the JThread class

JThread::JThread() : Java() {
    JavaStream *myStream = new JavaFileStream("java/lang/Thread.class");
    load(myStream);
    delete myStream;

    ref_currentThread = globalStringRepository->addString("currentThread()Ljava/lang/Thread;");
    ref_yield = globalStringRepository->addString("yield()V");
    ref_sleepJI = globalStringRepository->addString("sleep(JI)V");
    ref_start = globalStringRepository->addString("start()V");
    ref_interrupted = globalStringRepository->addString("interrupted()Z");
    ref_isInterrupted = globalStringRepository->addString("isInterrupted()Z");
    ref_isAlive = globalStringRepository->addString("isAlive()Z");
    ref_countStackFrames = globalStringRepository->addString("countStackFrames()I");
    ref_holdsLockL = globalStringRepository->addString("holdsLock(Ljava/lang/Object;)Z");
    ref_nativeInitJ = globalStringRepository->addString("nativeInit(J)V");
    ref_nativeStopL = globalStringRepository->addString("nativeStop(Ljava/lang/Throwable;)V");
    ref_nativeInterrupt = globalStringRepository->addString("nativeInterrupt()V");
    ref_nativeSuspend = globalStringRepository->addString("nativeSuspend()V");
    ref_nativeResume = globalStringRepository->addString("nativeResume()V");
    ref_nativeSetPriorityI = globalStringRepository->addString("nativeSetPriority(I)V");

    refThreadSignal = globalStringRepository->addString("<threadSignal>");
}

// Remove instance from memory

JThread::~JThread() {
    // Do nothing
}

// runMethod: runs a method (identified by methodNum) or calls Java to run non-native method

unsigned long JThread::runMethod(int methodNum, Frame *callerFrame) {
    if(!(status & JAVA_STATUS_INITIALIZED)) initialize();

#ifdef JDEBUG
    if(debug) {
        printf("Running JThread::%s\n", globalStringRepository->getEntry(methodNum)->getCString());
    }
#endif

    if(methodNum == ref_currentThread) return j_currentThread(callerFrame);
    if(methodNum == ref_yield) return j_yield(callerFrame);
    if(methodNum == ref_sleepJI) return j_sleepJI(callerFrame);
    if(methodNum == ref_start) return j_start(callerFrame);
    if(methodNum == ref_interrupted) return j_interrupted(callerFrame);
    if(methodNum == ref_isInterrupted) return j_isInterrupted(callerFrame);
    if(methodNum == ref_isAlive) return j_isAlive(callerFrame);
    if(methodNum == ref_countStackFrames) return j_countStackFrames(callerFrame);
    if(methodNum == ref_holdsLockL) return j_holdsLockL(callerFrame);
    if(methodNum == ref_nativeInitJ) return j_nativeInitJ(callerFrame);
    if(methodNum == ref_nativeStopL) return j_nativeStopL(callerFrame);
    if(methodNum == ref_nativeInterrupt) return j_nativeInterrupt(callerFrame);
    if(methodNum == ref_nativeSuspend) return j_nativeSuspend(callerFrame);
    if(methodNum == ref_nativeResume) return j_nativeResume(callerFrame);
    if(methodNum == ref_nativeSetPriorityI) return j_nativeSetPriorityI(callerFrame);
    return Java::runMethod(methodNum, callerFrame);
}

// addObjectFields: Adds the natively necessary object-fields

void JThread::addObjectFields(ObjectInfo *objInstance) {
    Java::addObjectFields(objInstance);
    ObjectField *field = objInstance->getField(refThreadSignal);
    if(!field) {
        ObjectField *field = objInstance->addField(refThreadSignal, "G");
        if(field) {
            unsigned long *tsPtr = new unsigned long;
            if(tsPtr) *tsPtr = THREAD_SIGNAL_NONE;
            if(!field->getGeneric())
                field->setGeneric((char *)tsPtr);
            else
                delete tsPtr;
        }
    }
}

// j_currentThread: returns the hashref of the currently running thread

unsigned long JThread::j_currentThread(Frame *callerFrame) {
    // static method
    callerFrame->push(callerFrame->getThreadHash());
    return 0L;
}

// j_yield: Switches to next thread

unsigned long JThread::j_yield(Frame *callerFrame) {
    // Do nothing (static method)
    return 0L;
}

// j_sleepJI: sleep for a given number of milli/nanoseconds

unsigned long JThread::j_sleepJI(Frame *callerFrame) {
    // static method
    /*unsigned long nanos =*/ callerFrame->pop();
    unsigned long millisLo = callerFrame->pop();
    /*unsigned long millisHi =*/ callerFrame->pop();

    millisLo /= 20L;
    Delay(millisLo);
    return 0L;
}

// j_start: start a new thread !!!

unsigned long JThread::j_start(Frame *callerFrame) {
    // static method
    unsigned long me = callerFrame->pop();
    void *result = sendMessage(MESSAGE_TYPE_NEWTHREAD, me, NULL);
    if(result) return 0L;
    return 0L;
}

// j_interrupted: returns, if there is an interruption somewhere

unsigned long JThread::j_interrupted(Frame *callerFrame) {
    // static method ???? (COME BACK !!!!)
    callerFrame->push(0L);
    return 0L;
}

// j_isInterrupted: returns, if this thread has been interrupted

unsigned long JThread::j_isInterrupted(Frame *callerFrame) {
    // COME BACK !!!!
    callerFrame->pop();		// get "me"
    callerFrame->push(0L); 	// push "false"
    return 0L;
}

// j_isAlive: returns, if this thread is alive

unsigned long JThread::j_isAlive(Frame *callerFrame) {
    // COME BACK !!!!
    callerFrame->pop();		// get "me"
    callerFrame->push(1L);	// push "true"
    return 0L;
}

// j_countStackFrames: returns the number of stack frames

unsigned long JThread::j_countStackFrames(Frame *callerFrame) {
    // COME BACK !!!!
    callerFrame->pop();		// get "me"
    callerFrame->push(2L);	// push "2"
    return 0L;
}

// j_holdsLockL: returns, if there is a loch´k on an object ...

unsigned long JThread::j_holdsLockL(Frame *callerFrame) {
    // static method
    callerFrame->pop();		// get object
    callerFrame->push(0L);	// push "false"
    return 0L;
}

// j_nativeInitJ: native initialization

unsigned long JThread::j_nativeInitJ(Frame *callerFrame) {
    // COME BACK !!!!
    /*unsigned long valLo =*/ callerFrame->pop();
    /*unsigned long valHi =*/ callerFrame->pop();
    /*unsigned long me    =*/ callerFrame->pop();
    return 0L;
}

// j_nativeStopL: native stop thread

unsigned long JThread::j_nativeStopL(Frame *callerFrame) {
    // COME BACK !!!!
    /*unsigned long exc =*/ callerFrame->pop();
    /*unsigned long me  =*/ callerFrame->pop();
    return 0L;
}

// j_nativeInterrupt: native interrupt thread

unsigned long JThread::j_nativeInterrupt(Frame *callerFrame) {
    // COME BACK !!!!
    /*unsigned long me =*/ callerFrame->pop();
    return 0L;
}

// j_nativeSuspend: natively suspend thread

unsigned long JThread::j_nativeSuspend(Frame *callerFrame) {
    // COME BACK !!!!
    /*unsigned long me =*/ callerFrame->pop();
    return 0L;
}

// j_nativeResume: natively resume thread

unsigned long JThread::j_nativeResume(Frame *callerFrame) {
    // COME BACK !!!!
    /*unsigned long me =*/ callerFrame->pop();
    return 0L;
}

// j_nativeSetPriority: natively changes a thread's priority

unsigned long JThread::j_nativeSetPriorityI(Frame *callerFrame) {
    // COME BACK !!!!
    /*unsigned long priority =*/ callerFrame->pop();
    /*unsigned long me       =*/ callerFrame->pop();
    return 0L;
}
