/*
 * File: VMSystem.cpp
 *
 * Implements the native methods of
 * java.lang.VMSystem
 *
 * Author: Peter Werno
 * Version: 1.0
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <time.h>

#include <clib/exec_protos.h>
#include <clib/alib_protos.h>
#include <clib/dos_protos.h>
#include <dos/dostags.h>

#include "JavaStream.h"
#include "monitor.h"

#include "native/java/lang/VMSystem.h"

JVMSystem::JVMSystem() {
	JavaStream *myStream = new JavaFileStream("java/lang/VMSystem.class");
	load(myStream);
	delete myStream;
}

JVMSystem::~JVMSystem() {
	// Do nothing !!
}

unsigned long JVMSystem::runMethod(char *methodName, Frame *callerFrame) {
	if((status & JAVA_STATUS_INITIALIZED)==0) initialize();
#ifdef JDEBUG
	if(debug) {
		Forbid();
		printf("Running VMSystem::%s\n", methodName);
		Permit();
	}
#endif
	if(!strcmp(methodName, "arraycopy(Ljava/lang/Object;ILjava/lang/Object;II)V")) return j_arraycopyLILII(callerFrame);
	if(!strcmp(methodName, "identityHashCode(Ljava/lang/Object;)I")) return j_identityHashCodeL(callerFrame);
	if(!strcmp(methodName, "isWordsBigEndian()Z")) return j_isWordsBigEndian(callerFrame);
	if(!strcmp(methodName, "setIn(Ljava/io/InputStream;)V")) return j_setInL(callerFrame);
	if(!strcmp(methodName, "setOut(Ljava/io/PrintStream;)V")) return j_setOutL(callerFrame);
	if(!strcmp(methodName, "setErr(Ljava/io/PrintStream;)V")) return j_setErrL(callerFrame);
	if(!strcmp(methodName, "currentTimeMillis()J")) return j_currentTimeMillis(callerFrame);
	if(!strcmp(methodName, "makeStandardInputStream()Ljava/io/InputStream;")) return j_makeStandardInputStream(callerFrame);
	if(!strcmp(methodName, "makeStandardOutputStream()Ljava/io/PrintStream;")) return j_makeStandardOutputStream(callerFrame);
	if(!strcmp(methodName, "makeStandardErrorStream()Ljava/io/PrintStream;")) return j_makeStandardErrorStream(callerFrame);
	return Java::runMethod(methodName, callerFrame);
}

/**
 * arraycopy
 *
 * Copies contents of an array to another array
 */

unsigned long JVMSystem::j_arraycopyLILII(Frame *callerFrame) {
	unsigned long len 	= callerFrame->pop();
	unsigned long destPos= callerFrame->pop();
	unsigned long dest   = callerFrame->pop();
	unsigned long srcPos = callerFrame->pop();
	unsigned long src		= callerFrame->pop();

	return 0L;
}

/**
 * identityHashCode
 *
 * returns the VM-dependant hash-code of the
 * object
 */

unsigned long JVMSystem::j_identityHashCodeL(Frame *callerFrame) {
	// just go right back, this will return the
	// hashcode :-)
	return 0L;
}

/**
 * isWordsBigEndian
 *
 * this system IS big endian ...
 */

unsigned long JVMSystem::j_isWordsBigEndian(Frame *callerFrame) {
	callerFrame->push(1L);
	return 0L;
}

/**
 * setIn
 *
 * Set the standard input
  */

unsigned long JVMSystem::j_setInL(Frame *callerFrame) {
	unsigned long inRef = callerFrame->pop();
	return 0L;
}

/**
 * setOut
 *
 * Set the standard input
 */

unsigned long JVMSystem::j_setOutL(Frame *callerFrame) {
	unsigned long outRef = callerFrame->pop();
	return 0L;
}

/**
 * setErr
 *
 * Set the standard input
 */

unsigned long JVMSystem::j_setErrL(Frame *callerFrame) {
	unsigned long errRef = callerFrame->pop();
	return 0L;
}

/**
 * currentTimeMillis
 *
 * returns the current time in milliseconds
 */

unsigned long JVMSystem::j_currentTimeMillis(Frame *callerFrame) {
	unsigned long currTime = time(NULL);

	// turn into a java-LONG
	double dbVal = (double)currTime;
	dbVal *= 1000.0;

	double dbHelp = dbVal / 65536.0;
	dbHelp /= 65536.0;

	signed long hiVal = (signed long)dbHelp;
	dbHelp = (double)hiVal;
	dbHelp *= 65536.0;
	dbHelp *= 65536.0;

	dbVal -= dbHelp;

	unsigned long loVal = (unsigned long)dbVal;

	callerFrame->push(hiVal);
	callerFrame->push(loVal);

	return 0L;
}

/**
 * makeStandardInputStream
 *
 * create an object that represents the StdIO
 */

unsigned long JVMSystem::j_makeStandardInputStream(Frame *callerFrame) {
	callerFrame->push(0xFF000000L);
	return 0L;
}

/**
 * makeStandardOutputStream
 *
 * create an object that represents the StdIO
 */

unsigned long JVMSystem::j_makeStandardOutputStream(Frame *callerFrame) {
	Java *out = globalClassStack->getClass("java/lang/JSystem_PrintStream");
	unsigned long hash = out->instantiate();
	callerFrame->push(hash);
	return 0L;
}

/**
 * makeStandardErrorStream
 *
 * create an object that represents the StdIO
 */

unsigned long JVMSystem::j_makeStandardErrorStream(Frame *callerFrame) {
	callerFrame->push(0xFF000000L);
	return 0L;
}
