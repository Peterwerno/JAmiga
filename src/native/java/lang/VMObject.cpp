/*
 * File:    native/java/lang/VMObject.cpp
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
 * native implementation of the VMObject class
 */

#include <string.h>

#include "VMObject.h"
#include "StringRepository.h"
#include "Stack.h"
#include "Monitor.h"

// Create a new Instance of JVMObject

JVMObject::JVMObject() : Java() {
    load("java/lang/VMObject.class");

    ref_cloneL = globalStringRepository->addString("clone(Ljava/lang/Cloneable;)Ljava/lang/Object;");
    ref_notifyL = globalStringRepository->addString("notify(Ljava/lang/Object;)V");
    ref_notifyAllL = globalStringRepository->addString("notifyAll(Ljava/lang/Object;)V");
    ref_waitLJI = globalStringRepository->addString("wait(Ljava/lang/Object;JI)V");
}


// remove JVMObject from memory

JVMObject::~JVMObject() {
    // Do nothing
}

// runMethod: run any of the native methods

unsigned long JVMObject::runMethod(int methodNum, Frame *callerFrame) {
    if(methodNum == ref_cloneL) return j_cloneL(callerFrame);
    if(methodNum == ref_notifyL) return j_notifyL(callerFrame);
    if(methodNum == ref_notifyAllL) return j_notifyAllL(callerFrame);
    if(methodNum == ref_waitLJI) return j_waitLJI(callerFrame);
    return Java::runMethod(methodNum, callerFrame);
}

// j_cloneL: Clone this object....

unsigned long JVMObject::j_cloneL(Frame *callerFrame) {
    unsigned long objRef = callerFrame->pop();
    ObjectInfo *objInf = globalObjectStack->getObjectInfo(objRef);
    if(!objInf) return newException("java/lang/NullPointerException", callerFrame);

    Java *clRef = objInf->getClassHandler();
    if(!clRef) return newException("java/lang/NullPointerException", callerFrame);
    unsigned long newRef = clRef->instantiate();
    ObjectInfo *newInf = globalObjectStack->getObjectInfo(newRef);
    if(!newInf) return newException("java/lang/OutOfMemoryError", callerFrame);

    int fcnt = objInf->getFieldCount();
    for(int i=0; i<fcnt; i++) {
        ObjectField *field = objInf->getFieldByPos(i);
        if(field) {
            ObjectField *newField = newInf->addField(field->getFieldNum(), field->getType());
            if(newField) {
                newField->setGeneric(field->getGeneric());
                newField->setLong(field->getLong());
                newField->setQWord(field->getQWordHi(), field->getQWordLo());
            }
        }
    }

    callerFrame->push(newRef);

    return 0L;
}

// j_notifyL: messaging procedure

unsigned long JVMObject::j_notifyL(Frame *callerFrame) {
    unsigned long objRef = callerFrame->pop();
    ObjectInfo *objInf = globalObjectStack->getObjectInfo(objRef);
    unsigned long success = objInf->monitor->notify(callerFrame->getThreadHash());
    if(success) return newException("java/lang/IllegalMonitorStateException", callerFrame);

    return 0L;
}

// j_notifyAllL: messaging procedure

unsigned long JVMObject::j_notifyAllL(Frame *callerFrame) {
    unsigned long objRef = callerFrame->pop();
    ObjectInfo *objInf = globalObjectStack->getObjectInfo(objRef);
    unsigned long success = objInf->monitor->notifyAll(callerFrame->getThreadHash());
    if(success) return newException("java/lang/IllegalMonitorStateException", callerFrame);

    return 0L;
}

// j_waitLJI: messaging procedure

unsigned long JVMObject::j_waitLJI(Frame *callerFrame) {
    /*unsigned long nanosecs = */callerFrame->pop();	// Integer param (ns)
    unsigned long loVal = callerFrame->pop();	// Long param (ms) lo
    /*unsigned long hiVal = */callerFrame->pop();	// Long param (ms) hi
    unsigned long objRef = callerFrame->pop();	// object -> COME BACK !!!!
    ObjectInfo *objInf = globalObjectStack->getObjectInfo(objRef);
    int success;

    if(loVal == 0L)
        success = objInf->monitor->wait(callerFrame->getThreadHash());
    else
        success = objInf->monitor->wait(callerFrame->getThreadHash(), loVal / 20L);

    if(success == MONITOR_ERR_INTERRUPT)
        return newException("java/lang/InterruptedException", callerFrame);
    if(success) return newException("java/lang/IllegalMonitorStateException", callerFrame);
    return 0L;
}