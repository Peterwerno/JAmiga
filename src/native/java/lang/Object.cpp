/*
 * File:    native/java/lang/Object.cpp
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
 * Implementation because of the native method getClass in the GNU classpath
 */

#include "Object.h"
#include "StringRepository.h"
#include "Stack.h"
#include "AmigaSpec.h"

// Create new instance of JObject

JObject::JObject() : Java() {
    load("java/lang/Object.class");

    ref_getClass = globalStringRepository->addString("getClass()Ljava/lang/Class;");
}

// Remobe JObject from memory

JObject::~JObject() {
    // Do nothing (for now)
}

// runMethod: checks, if a native method has been called

unsigned long JObject::runMethod(int methodNum, Frame *callerFrame) {
    if(!(status & JAVA_STATUS_INITIALIZED)) initialize();

    if(methodNum == ref_getClass) return j_getClass(callerFrame);
    return Java::runMethod(methodNum, callerFrame);
}

// j_getClass: native method implementation. This method should return the class object

unsigned long JObject::j_getClass(Frame *callerFrame) {
    unsigned long obj = callerFrame->pop();

    ObjectInfo *objInf = globalObjectStack->getObjectInfo(obj);
    if(!objInf) return newException("java/lang/NullPointerException", callerFrame);

    Java *clObj = objInf->getClassHandler();
    if(!clObj) return newException("java/lang/NullPointerException", callerFrame);

    callerFrame->push(clObj->getClassObject());
    return 0L;
}