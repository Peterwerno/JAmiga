/*
 * File: Runtime.h
 *
 * Defines the methods that need to be implemented
 * natively for java.lang.Runtime
 *
 * Version: 1.0
 * Author: Peter Werno
 */

#ifndef JAVA_LANG_RUNTIME_H
#define JAVA_LANG_RUNTIME_H

#include "Java.h"
#include "Stack.h"

class JRuntime : public Java {
protected:
	virtual unsigned long j_availableProcessors(Frame *callerFrame);
	virtual unsigned long j_freeMemory(Frame *callerFrame);
	virtual unsigned long j_totalMemory(Frame *callerFrame);
	virtual unsigned long j_maxMemory(Frame *callerFrame);
	virtual unsigned long j_gc(Frame *callerFrame);
	virtual unsigned long j_runFinalization(Frame *callerFrame);
	virtual unsigned long j_traceInstructionsZ(Frame *callerFrame);
	virtual unsigned long j_traceMethodCallsZ(Frame *callerFrame);
	virtual unsigned long j_runFinalizersOnExitInternalZ(Frame *callerFrame);
	virtual unsigned long j_exitInternalI(Frame *callerFrame);
	virtual unsigned long j_nativeLoadL(Frame *callerFrame);
	virtual unsigned long j_nativeGetLibnameLL(Frame *callerFrame);
	virtual unsigned long j_execInternalALALL(Frame *callerFrame);
	virtual unsigned long j_insertSystemPropertiesL(Frame *callerFrame);
	
	virtual unsigned long addProperty(Frame *callerFrame, unsigned long propHash, char *key, char *val);
	
public:
	JRuntime();
	~JRuntime();
	
	virtual unsigned long runMethod(char *methodName, Frame *callerFrame);
};

#endif