/*
 * File:    native/java/lang/VMSecurityManager.cpp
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
 * Implementation of the VMSecurityManager class
 */

#include "VMSecurityManager.h"
#include "StringRepository.h"
#include "Stack.h"
#include "native/java/lang/reflect.h"

// Create a new instance of VMSecurityManager

JVMSecurityManager::JVMSecurityManager() : Java() {
    load("java/lang/VMSecurityManager.class");

    ref_getClassContext = globalStringRepository->addString("getClassContext()[Ljava/lang/Class;");
    ref_currentClassLoader = globalStringRepository->addString("currentClassLoader()Ljava/lang/ClassLoader;");
    refSize    = globalStringRepository->addString("<size>");
    refContent = globalStringRepository->addString("<content>");
}

// Remove JVMSecurityManager from memory

JVMSecurityManager::~JVMSecurityManager() {
    // Do nothing (yet)
}

// runMethod: search, if a native method has been requested

unsigned long JVMSecurityManager::runMethod(int methodNum, Frame *callerFrame) {
    if(!(status & JAVA_STATUS_INITIALIZED)) initialize();

    if(methodNum == ref_getClassContext) return j_getClassContext(callerFrame);
    if(methodNum == ref_currentClassLoader) return j_currentClassLoader(callerFrame);
    return Java::runMethod(methodNum, callerFrame);
}

// j_getClassContext: returns class context off stack

unsigned long JVMSecurityManager::j_getClassContext(Frame *callerFrame) {
    // static method

    // count classes back first
    int counter = 0;
    Frame *currFrame = callerFrame->getParent();
    while(currFrame) {
        if(currFrame->getClassRef()) counter++;
        currFrame = currFrame->getParent();
    }

    // now create an array with these classes:
    JArray *arrCl = (JArray *)globalClassStack->loadClass("java/lang/reflect/Array");
    if(!arrCl) return newException("java/lang/NullPointerException", callerFrame);

    unsigned long arrRef = arrCl->aCreate("Ljava/lang/Class;", counter);
    ObjectInfo *arrInf = globalObjectStack->getObjectInfo(arrRef);
    if(!arrInf) return newException("java/lang/OutOfMemoryError", callerFrame);
    ObjectField *field = arrInf->getField(refContent);
    unsigned long *arrContent = (unsigned long *)field->getGeneric();

    currFrame = callerFrame->getParent();
    counter = 0;
    while(currFrame) {
        Java *clRef = currFrame->getClassRef();
        if(clRef) {
            arrContent[counter++] = clRef->getClassObject();
        }
        currFrame = currFrame->getParent();
    }

    callerFrame->push(arrRef);
    return 0L;
}

// j_currentClassLoader: returns the current ClassLoader

unsigned long JVMSecurityManager::j_currentClassLoader(Frame *callerFrame) {
    // static method
    Java *clRef = globalClassStack->loadClass("java/lang/ClassLoader");
    callerFrame->push(clRef->instantiate());
    return 0L;
}