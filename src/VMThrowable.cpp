/*
 * File:    VMThrowable.cpp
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
 * Implementation of the VMThrowable class
 */

#include "VMThrowable.h"
#include "StringRepository.h"

// Create a new instance of VMThrowable

JVMThrowable::JVMThrowable() {
    JavaStream *myStream = new JavaFileStream("java/lang/VMThrowable.class");
    load(myStream);
    delete myStream;

    ref_init = globalStringRepository->addString("<init>()V");
    ref_fillInStackTraceL = globalStringRepository->addString("fillInStackTrace(Ljava/lang/Throwable;)Ljava/lang/VMThrowabl;");
    ref_getStackTrace = globalStringRepository->addString("getStackTrace(Ljava/lang/Throwanl;)[Ljava/lang/StackTraceElement;");
}

// Remove JVMThrowabl from memory

JVMThrowable::~JVMThrowable() {
    // Do nothing
}

// runMethod: runs a given method

unsigned long JVMThrowable::runMethod(int methodNum, Frame *callerFrame) {
    if(!(status & JAVA_STATUS_INITIALIZED)) initialize();
#ifdef JDEBUG
    if(debug) {
        Forbid();
        printf("Running VMThrowable::%s\n", methodName);
	Permit();
    }
#endif
    if(methodNum == ref_init) return j_init(callerFrame);
    if(methodNum == ref_fillInStackTraceL) return j_fillInStackTraceL(callerFrame);
    if(methodNum == ref_getStackTrace) return j_getStackTrace(callerFrame);
    return Java::runMethod(methodNum, callerFrame);
}

// j_init: initialize the class

unsigned long JVMThrowable::j_init(Frame *callerFrame) {
    // COME BACK !!!!
    callerFrame->pop();	// pop "me"
    return 0L;
}

// j_fillInStackTraceL: do whatever

unsigned long JVMThrowable::j_fillInStackTraceL(Frame *callerFrame) {
    // static method
    // COME BACK !!!!
    callerFrame->pop();	// get parameter off stack
    callerFrame->push(JAVA_NULL);
    return 0L;
}

// j_getStackTrace: do whatever

unsigned long JVMThrowable::j_getStackTrace(Frame *callerFrame) {
    // COME BACK !!!!
    callerFrame->pop();	// get parameter off stack
    callerFrame->pop(); // get "me" off stack
    callerFrame->push(JAVA_NULL);
    return 0L;
}
