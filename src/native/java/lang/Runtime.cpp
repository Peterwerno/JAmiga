/*
 * File:    native/java/lang/Runtime.cpp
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
 * Implementation of native methods in the java.lang.Runtime - class
 */

#include "Runtime.h"
#include "StringRepository.h"
#include "Stack.h"
#include "VMString.h"
#include "JAmiga.h"

// Create a new instance of JRuntime

JRuntime::JRuntime() : Java() {
    load("java/lang/Runtime.class");

    ref_availableProcessors = globalStringRepository->addString("availableProcessors()I");
    ref_freeMemory = globalStringRepository->addString("freeMemory()J");
    ref_totalMemory = globalStringRepository->addString("totalMemory()J");
    ref_maxMemory = globalStringRepository->addString("maxMemory()J");
    ref_gc = globalStringRepository->addString("gc()V");
    ref_runFinalization = globalStringRepository->addString("runFinalization()V");
    ref_traceInstructionsZ = globalStringRepository->addString("traceInstructions(Z)V");
    ref_traceMethodCallsZ = globalStringRepository->addString("traceMethodCalls(Z)V");
    ref_runFinalizersOnExitInternalZ = globalStringRepository->addString("runFinalizersOnExitInternal(Z)V");
    ref_exitInternalI = globalStringRepository->addString("exitInternal(I)V");
    ref_nativeLoadL = globalStringRepository->addString("nativeLoad(Ljava/lang/String;)I");
    ref_nativeGetLibnameLL = globalStringRepository->addString("nativeGetLibname(Ljava/lang/String;Ljava/lang/String;)Ljava/lang/String;");
    ref_execInternalALALL = globalStringRepository->addString("execInternal([Ljava/lang/String;[Ljava/lang/String;Ljava/io/File;)Ljava/lang/Process;");
    ref_insertSystemPropertiesL = globalStringRepository->addString("insertSystemProperties(Ljava/util/Properties;)V");
    ref_loadLibraryL = globalStringRepository->addString("loadLibrary(Ljava/lang/String;)V");
}

// Remove JRuntime from memory

JRuntime::~JRuntime() {
    // Do nothing (yet)
}

// runMethod: runs a method

unsigned long JRuntime::runMethod(int methodNum, Frame *callerFrame) {
    if(!(status & JAVA_STATUS_INITIALIZED)) initialize();

    if(methodNum == ref_availableProcessors) return j_availableProcessors(callerFrame);
    if(methodNum == ref_freeMemory) return j_freeMemory(callerFrame);
    if(methodNum == ref_totalMemory) return j_totalMemory(callerFrame);
    if(methodNum == ref_maxMemory) return j_maxMemory(callerFrame);
    if(methodNum == ref_gc) return j_gc(callerFrame);
    if(methodNum == ref_runFinalization) return j_runFinalization(callerFrame);
    if(methodNum == ref_traceInstructionsZ) return j_traceInstructionsZ(callerFrame);
    if(methodNum == ref_traceMethodCallsZ) return j_traceMethodCallsZ(callerFrame);
    if(methodNum == ref_runFinalizersOnExitInternalZ) return j_runFinalizersOnExitInternalZ(callerFrame);
    if(methodNum == ref_exitInternalI) return j_exitInternalI(callerFrame);
    if(methodNum == ref_nativeLoadL) return j_nativeLoadL(callerFrame);
    if(methodNum == ref_nativeGetLibnameLL) return j_nativeGetLibnameLL(callerFrame);
    if(methodNum == ref_execInternalALALL) return j_execInternalALALL(callerFrame);
    if(methodNum == ref_insertSystemPropertiesL) return j_insertSystemPropertiesL(callerFrame);
    if(methodNum == ref_loadLibraryL) return j_loadLibraryL(callerFrame);
    return Java::runMethod(methodNum, callerFrame);
}

// addProperty: Add a property to a properties - class

unsigned long JRuntime::addProperty(Frame *callerFrame, unsigned long propHash, char *key, char *val) {
    JString *strCl = (JString *)globalClassStack->loadClass("java/lang/String");
    Java *propCl = globalClassStack->loadClass("java/util/Properties");

    unsigned long keyRef;
    unsigned long valRef;

    keyRef = strCl->instantiate();
    valRef = strCl->instantiate();

    strCl->initStringFromCString(keyRef, key);
    strCl->initStringFromCString(valRef, val);

    callerFrame->push(propHash);
    callerFrame->push(keyRef);
    callerFrame->push(valRef);
    unsigned long retVal = propCl->runMethod("setProperty(Ljava/lang/String;Ljava/lang/String;)Ljava/lang/Object;", callerFrame);
    callerFrame->pop();	// Pop return value

    return retVal;
}



// j_availableProcessors: returns the number of processors

unsigned long JRuntime::j_availableProcessors(Frame *callerFrame) {
    // COME BACK !!!! (If I ever wanted to implement this ...)
    callerFrame->pop();
    callerFrame->push(1L);
    return 0L;
}

// j_freeMemory: returns the free memory

unsigned long JRuntime::j_freeMemory(Frame *callerFrame) {
    // COME BACK !!!!
    callerFrame->pop();
    callerFrame->push(0L);	// HI
    callerFrame->push(1000000L);	// LO
    return 0L;
}

// j_totalMemory: returns the total memory for objects

unsigned long JRuntime::j_totalMemory(Frame *callerFrame) {
    // COME BACK !!!!
    callerFrame->pop();
    callerFrame->push(0L);	// HI
    callerFrame->push(1000000L);	// LO
    return 0L;
}

// j_maxMemory: returns the max memory that the vm will allocate

unsigned long JRuntime::j_maxMemory(Frame *callerFrame) {
    // COME BACK !!!!
    callerFrame->pop();
    callerFrame->push(0L);	// HI
    callerFrame->push(1000000L);	// LO
    return 0L;
}

// j_gc: run garbage collector

unsigned long JRuntime::j_gc(Frame *callerFrame) {
    // COME BACK !!!!
    callerFrame->pop();
    return 0L;
}

// j_runFinalization: run finalizers

unsigned long JRuntime::j_runFinalization(Frame *callerFrame) {
    // NOT done here. Finalization is done AFTER everything is finished!
    callerFrame->pop();
    return 0L;
}

// j_traceInstructionsZ: debugging stuff

unsigned long JRuntime::j_traceInstructionsZ(Frame *callerFrame) {
    // COME BACK !!!!
    callerFrame->pop();	// bool
    callerFrame->pop();	// me
    return 0L;
}

// j_traceMethodCallsZ: debugging stuff

unsigned long JRuntime::j_traceMethodCallsZ(Frame *callerFrame) {
    // COME BACK !!!!
    callerFrame->pop();	// bool
    callerFrame->pop();	// me
    return 0L;
}

// j_runFinalizersOnExitInternalZ: read the name

unsigned long JRuntime::j_runFinalizersOnExitInternalZ(Frame *callerFrame) {
    // static method
    // COME BACK !!!!
    callerFrame->pop();	// bool
    return 0L;
}

// j_exitInternalI: the "exit" method

unsigned long JRuntime::j_exitInternalI(Frame *callerFrame) {
    unsigned long status = callerFrame->pop();
    /*unsigned long me = */callerFrame->pop();

    sendMessage(MESSAGE_TYPE_EXIT, status, NULL);

    return 0L;
}

// j_nativeLoadL: Load a Library

unsigned long JRuntime::j_nativeLoadL(Frame *callerFrame) {
    // COME BACK !!!!
    callerFrame->pop();	// String
    callerFrame->pop();	// me
    return 0L;
}

// j_nativeGetLibnameLL: return the library name

unsigned long JRuntime::j_nativeGetLibnameLL(Frame *callerFrame) {
    // COME BACK !!!!
    unsigned long retVal = callerFrame->pop();
    callerFrame->pop();	// path String
    callerFrame->pop();	// me
    callerFrame->push(retVal);
    return 0L;
}

// j_execInternalALALL: Execute a (shell)process

unsigned long JRuntime::j_execInternalALALL(Frame *callerFrame) {
    // COME BACK !!!!
    callerFrame->pop();	// File
    callerFrame->pop();	// Array String (env)
    callerFrame->pop();	// Array String (command)
    callerFrame->pop();	// me
    callerFrame->push(JAVA_NULL);
    return 0L;
}

// j_insertSystemPropertiesL: insert the system properties

unsigned long JRuntime::j_insertSystemPropertiesL(Frame *callerFrame) {
    // static method
    unsigned long propRef = callerFrame->pop();

    addProperty(callerFrame, propRef, "java.io.tmpdir", "T:");
    addProperty(callerFrame, propRef, "java.runtime.name", "Java(TM) 2 Runtime Environment");
    addProperty(callerFrame, propRef, "java.vm.version", "1.3.1_01-prealpha");
    addProperty(callerFrame, propRef, "java.vm.vendor", "Peter Werno");
    addProperty(callerFrame, propRef, "path.separator", "/");
    addProperty(callerFrame, propRef, "java.vm.name", "JAmiga Client VM");
    addProperty(callerFrame, propRef, "user.country", "DE");	// COME BACK !!!!
    addProperty(callerFrame, propRef, "java.vm.specification.name", "Java Virtual Machine Specification");
    addProperty(callerFrame, propRef, "user.dir", "Work:"); // COME BACK !!!!
    addProperty(callerFrame, propRef, "java.runtime.version", "1.3.1_01-prealpha");
    addProperty(callerFrame, propRef, "java.awt.graphicsenv", "org.jamiga.awt.JAmigaGraphicsEnvironment");	// COME BACK !!!!
// COME BACK !!!! Put in a define here for PPC
    addProperty(callerFrame, propRef, "os.arch", "Motorola 68040");
    addProperty(callerFrame, propRef, "line.separator", "\n");
    addProperty(callerFrame, propRef, "java.vm.specification.vendor", "Sun Microsystems Inc.");
    addProperty(callerFrame, propRef, "os.name", "Amiga OS 3.9");	// COME BACK !!!!
    addProperty(callerFrame, propRef, "java.specification.name", "Java Platform API Specification");
    addProperty(callerFrame, propRef, "java.class.version", "47.0");
    addProperty(callerFrame, propRef, "os.version", "3.9"); // COME BACK !!!!
    addProperty(callerFrame, propRef, "user.home", "Work:"); // COME BACK !!!!
    addProperty(callerFrame, propRef, "user.timezone", ""); // COME BACK !!!!
    addProperty(callerFrame, propRef, "file.encoding", "Cp1252");
    addProperty(callerFrame, propRef, "java.specification.version", "1.3.1");
    addProperty(callerFrame, propRef, "user.name", "");	// COME BACK !!!!
    addProperty(callerFrame, propRef, "java.class.path", ".");	// COME BACK !!!!
    addProperty(callerFrame, propRef, "java.vm.specification.version", "1.0");
    addProperty(callerFrame, propRef, "sun.arch.data.model", "32");
    addProperty(callerFrame, propRef, "java.home", ""); // COME BACK !!!!
    addProperty(callerFrame, propRef, "java.specification.vendor", "Sub Microsystems Inc.");
    addProperty(callerFrame, propRef, "user.language", "de");	// COME BACK !!!!
    addProperty(callerFrame, propRef, "awt.toolkit", "org.jamiga.awt.JAmigaToolkit");
    addProperty(callerFrame, propRef, "java.vm.info", "mixed mode");
    addProperty(callerFrame, propRef, "java.version", "1.4.1");
    addProperty(callerFrame, propRef, "java.vendor", "Sun Microsystems Inc.");
    addProperty(callerFrame, propRef, "sun.cpu.endian", "big");
    addProperty(callerFrame, propRef, "sun.io.unicode.encoding", "UnicodeLittle");
    addProperty(callerFrame, propRef, "sun.cpu.isalist", "68000 68K 68020 68030 68040 68060 PPC");
    addProperty(callerFrame, propRef, "java.system.class.loader", "org.jamiga.startup.JAmigaClassLoader");
    addProperty(callerFrame, propRef, "file.separator", "/");
    return 0L;
}

// j_loadLibraryL: Load a library (for now, do nothing !!)

unsigned long JRuntime::j_loadLibraryL(Frame *callerFrame) {
    callerFrame->pop();	// String parameter
    callerFrame->pop();	// "me"
    return 0L;
}