/*
 * File: VMSecurityManager.h
 * 
 * Definitions for the VMSecurityManager-classes'
 * native implementations
 *
 * Version: 1.0
 * Author: Peter Werno
 */

#ifndef JAVA_LANG_VMSECURITYMANAGER_H
#define JAVA_LANG_VMSECURITYMANAGER_H

#include "Java.h"
#include "Stack.h"

class JVMSecurityManager : public Java {
protected:
	virtual unsigned long j_getClassContext(Frame *callerFrame);
	virtual unsigned long j_currentClassLoader(Frame *callerFrame);

public:
	JVMSecurityManager();
	virtual ~JVMSecurityManager();
	
	virtual unsigned long runMethod(char *methodName, Frame *callerFrame);
};

#endif