/*
 * File: VMThrowable.cpp
 *
 * Implements the methods for the VMThrowable-Class
 *
 * Version: 1.0
 * Author: Peter Werno
 */

#include "native/java/lang/VMThrowable.h"
#include <string.h>
#include <clib/exec_protos.h>

JVMThrowable::JVMThrowable() {
	JavaStream *myStream = new JavaFileStream("java/lang/VMThrowable.class");
	load(myStream);
	delete myStream;
}

JVMThrowable::~JVMThrowable() {
	// Do nothing
}

unsigned long JVMThrowable::runMethod(char *methodName, Frame *callerFrame) {
	if(!(status & JAVA_STATUS_INITIALIZED)) initialize();
#ifdef JDEBUG
	if(debug) {
		Forbid();
		printf("Running VMThrowable::%s\n", methodName);
		Permit();
	}
#endif
	if(!strcmp(methodName, "<init>()V")) return j_init(callerFrame);
	if(!strcmp(methodName, "fillInStackTrace(Ljava/lang/Throwable;)Ljava/lang/VMThrowable;")) return j_fillInStackTraceL(callerFrame);
	if(!strcmp(methodName, "getStackTrace(Ljava/lang/Throwable;)[Ljava/lang/StackTraceElement;")) return j_getStackTrace(callerFrame);
	return Java::runMethod(methodName, callerFrame);
}