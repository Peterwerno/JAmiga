/*
 * File: VMClassLoader.cpp
 *
 * Implements the native methods of
 * java.lang.VMClassLoader
 *
 * Author: Peter Werno
 * Version: 1.0
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

#include <clib/exec_protos.h>
#include <clib/alib_protos.h>
#include <clib/dos_protos.h>
#include <dos/dostags.h>

#include "JavaStream.h"
#include "monitor.h"

#include "native/java/lang/VMClassLoader.h"

JVMClassLoader::JVMClassLoader() {
	JavaStream *myStream = new JavaFileStream("java/lang/VMClassLoader.class");
	load(myStream);
	delete myStream;
}

JVMClassLoader::~JVMClassLoader() {
	// Do nothing !!
}

unsigned long JVMClassLoader::runMethod(char *methodName, Frame *callerFrame) {
	if((status & JAVA_STATUS_INITIALIZED)==0) initialize();
#ifdef JDEBUG
//	if(debug) {
		Forbid();
		printf("Running VMClassLoader::%s\n", methodName);
		Permit();
//	}
#endif
	if(!strcmp(methodName, "defineClass(Ljava/lang/ClassLoader;Ljava/lang/String;[BII)Ljava/lang/Class;")) return j_defineClassLLABII(callerFrame);
	if(!strcmp(methodName, "defineClass(Ljava/lang/ClassLoader;Ljava/lang/String;[BIILjava/security/ProtectionDomain;)Ljava/lang/Class;")) return j_defineClassLLABIIL(callerFrame);
	if(!strcmp(methodName, "resolveClass(Ljava/lang/Class;)V")) return j_resolveClassL(callerFrame);
	if(!strcmp(methodName, "getPrimitiveClass(Ljava/lang/String;)Ljava/lang/Class;")) return j_getPrimitiveClassL(callerFrame);
	return Java::runMethod(methodName, callerFrame);
}

/**
 * defineClassLLABII
 */

unsigned long JVMClassLoader::j_defineClassLLABII(Frame *callerFrame) {
	unsigned long len    = callerFrame->pop();
	unsigned long offset = callerFrame->pop();
	unsigned long dataArr= callerFrame->pop();
	unsigned long nameRef= callerFrame->pop();
	unsigned long cldRef = callerFrame->pop();

	callerFrame->push(0xFF000000L);	// COME BACK !!!!
	return 0L;
}

/**
 * defineClassLLABIIL
 */

unsigned long JVMClassLoader::j_defineClassLLABIIL(Frame *callerFrame) {
	unsigned long pdRef  = callerFrame->pop();
	unsigned long len    = callerFrame->pop();
	unsigned long offset = callerFrame->pop();
	unsigned long dataArr= callerFrame->pop();
	unsigned long nameRef= callerFrame->pop();
	unsigned long cldRef = callerFrame->pop();

	callerFrame->push(0xFF000000L);	// COME BACK !!!!
	return 0L;
}

/**
 * resolveClassL
 */

unsigned long JVMClassLoader::j_resolveClassL(Frame *callerFrame) {
	unsigned long clRef = callerFrame->pop();
	return 0L;	// COME BACK !!!!
}

/**
 * getPrimitiveClassL
 */

unsigned long JVMClassLoader::j_getPrimitiveClassL(Frame *callerFrame) {
	unsigned long strRef = callerFrame->pop();

	callerFrame->push(0xFF000000L);
	return 0L;	// COME BACK !!!!
}
