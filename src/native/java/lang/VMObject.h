/*
 * File: VMObject.h
 *
 * Declaration for the VM-Object class
 *
 * Version: 1.0
 * Author: Peter Werno
 */

#ifndef JAVA_LANG_VMOBJECT_H
#define JAVA_LANG_VMOBJECT_H

#include "Java.h"
#include "Stack.h"

class JVMObject : public Java {
protected:
	virtual unsigned long j_cloneL(Frame *callerFrame);
	virtual unsigned long j_notifyL(Frame *callerFrame);
	virtual unsigned long j_notifyAllL(Frame *callerFrame);
	virtual unsigned long j_waitLJI(Frame *callerFrame);
	
public:
	JVMObject();
	virtual ~JVMObject();
	
	virtual unsigned long runMethod(char *methodName, Frame *callerFrame);
};

#endif