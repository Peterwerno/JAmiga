/*
 * File:    native/java/lang/VMClassLoader.cpp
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
 * native implementation of the VMClassLoader - class
 */

#include "VMClassLoader.h"
#include "StringRepository.h"

// Create a new instance of JVMClassLoader

JVMClassLoader::JVMClassLoader() : Java() {
    load("java/lang/VMClassLoader.class");

    ref_defineClassLLABII =  globalStringRepository->addString("defineClass(Ljava/lang/ClassLoader;Ljava/lang/String;[BII)Ljava/lang/Class;");
    ref_resolveClassL = globalStringRepository->addString("resolveClass(Ljava/lang/Class;)V");
    ref_getPrimitiveClassL = globalStringRepository->addString("getPrimitiveClass(Ljava/lang/String;)Ljava/lang/Class;");
}

// Remove VMClassLoader from memory

JVMClassLoader::~JVMClassLoader() {
    // Do nothing (yet)
}

// runMethod: handle native method requests

unsigned long JVMClassLoader::runMethod(int methodNum, Frame *callerFrame) {
    if(!(status & JAVA_STATUS_INITIALIZED)) initialize();

    if(methodNum == ref_defineClassLLABII) return j_defineClassLLABII(callerFrame);
    if(methodNum == ref_resolveClassL) return j_resolveClassL(callerFrame);
    if(methodNum == ref_getPrimitiveClassL) return j_getPrimitiveClassL(callerFrame);
    return Java::runMethod(methodNum, callerFrame);
}

// j_defineClassLLABII: If only I knew ...

unsigned long JVMClassLoader::j_defineClassLLABII(Frame *callerFrame) {
    // static method
    callerFrame->pop(); // COME BACK !!!!
    callerFrame->pop();
    callerFrame->pop();
    callerFrame->pop();
    callerFrame->pop();

    callerFrame->push(JAVA_NULL);
    return 0L;
}

// j_resolveClassL:

unsigned long JVMClassLoader::j_resolveClassL(Frame *callerFrame) {
    // static method
    callerFrame->pop(); // COME BACK !!!!
    return 0L;
}

// j_getPrimitiveClassL: returns a primitive Class

unsigned long JVMClassLoader::j_getPrimitiveClassL(Frame *callerFrame) {
    // static method
    /*unsigned long strRef =*/ callerFrame->pop();

    callerFrame->push(JAVA_NULL); // COME BACK !!!!
    return 0L;
}