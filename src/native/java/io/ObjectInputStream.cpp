/*
 * File:    native/java/io/ObjectInputStream.cpp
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
 * Implementation of native methods in the java.io.ObjectInputStream class
 */

#include "ObjectInputStream.h"
#include "StringRepository.h"
#include "Stack.h"

// Create a new instance of JObjectInputStream

JObjectInputStream::JObjectInputStream() : Java() {
    load("java/io/ObjectInputStream.class");

    ref_currentClassLoaderL = globalStringRepository->addString("currentClassLoader(Ljava/lang/SecurityManager;)Ljava/lang/ClassLoader;");
    ref_allocateObjectL = globalStringRepository->addString("allocateObject(Ljava/lang/Class;)Ljava/lang/Object;");
    ref_callConstructorLL = globalStringRepository->addString("callConstructor(Ljava/lang/Class;Ljava/lang/Object;)V");
    refInit = globalStringRepository->addString("<init>()V");
}

// Remove JObjectInputStream from memory

JObjectInputStream::~JObjectInputStream() {
    // Do nothing (yet)
}

// runMethod: redirects to internal methods if native methods are requested

unsigned long JObjectInputStream::runMethod(int methodNum, Frame *callerFrame) {
    if(!(status & JAVA_STATUS_INITIALIZED)) initialize();

    if(methodNum == ref_currentClassLoaderL) return j_currentClassLoaderL(callerFrame);
    if(methodNum == ref_allocateObjectL) return j_allocateObjectL(callerFrame);
    if(methodNum == ref_callConstructorLL) return j_callConstructorLL(callerFrame);
    return Java::runMethod(methodNum, callerFrame);
}

// j_currentClassLoaderL: Returns the current classLoader ...

unsigned long JObjectInputStream::j_currentClassLoaderL(Frame *callerFrame) {
    // static method !!!
    /*unsigned long smRef = */callerFrame->pop();
    callerFrame->push(JAVA_NULL);	// COME BACK !!!!
    return 0L;
}


// j_allocateObjectL: Not sure

unsigned long JObjectInputStream::j_allocateObjectL(Frame *callerFrame) {
    /* unsigned long clsRef = */callerFrame->pop();
    /* unsigned long me = */callerFrame->pop();

    callerFrame->push(JAVA_NULL);	// COME BACK !!!!
    return 0L;
}

// j_callConstructorLL: Obvious

unsigned long JObjectInputStream::j_callConstructorLL(Frame *callerFrame) {
    unsigned long objRef = callerFrame->pop();
    /* unsigned long clsRef = */callerFrame->pop();
    /* unsigned long me = */callerFrame->pop();

    ObjectInfo *objInf = globalObjectStack->getObjectInfo(objRef);
    if(!objInf) return newException("java/lang/NullPointerException", callerFrame);
    Java *clPtr = objInf->getClassHandler();
    if(!clPtr) return newException("java/lang/NullPointerException", callerFrame);
    callerFrame->push(objRef);
    return clPtr->runMethod(refInit, callerFrame);
}

