/*
 * File: VMThrowable.h
 *
 * Defines the VMThrowable-native methods
 *
 * Version: 1.0
 * Author: Peter Werno
 */

#ifndef JAVA_LANG_VMTHROWABLE_H
#define JAVA_LANG_VMTHROWABLE_H

#include "Java.h"
#include "Stack.h"

class JVMThrowable : public Java {
protected:
	virtual unsigned long j_init(Frame *callerFrame);
	virtual unsigned long j_fillInStackTraceL(Frame *callerFrame);
	virtual unsigned long j_getStackTrace(Frame *callerFrame);

public:
	JVMThrowable();
	virtual ~JVMThrowable();
	
	virtual unsigned long runMethod(char *methodName, Frame *callerFrame);
};

#endif