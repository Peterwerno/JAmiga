/*
 * File: java/lang/VMSystem.h
 *
 * Definition of the java.lang.VMSystem - class
 * for the GNU classpath
 */

#ifndef JAVA_LANG_VMSYSTEM_H
#define JAVA_LANG_VMSYSTEM_H

#include "Java.h"
#include "Stack.h"

class JVMSystem : public Java {
protected:
	unsigned long j_arraycopyLILII(Frame *callerFrame);
	unsigned long j_identityHashCodeL(Frame *callerFrame);
	unsigned long j_isWordsBigEndian(Frame *callerFrame);
	unsigned long j_setInL(Frame *callerFrame);
	unsigned long j_setOutL(Frame *callerFrame);
	unsigned long j_setErrL(Frame *callerFrame);
	unsigned long j_currentTimeMillis(Frame *callerFrame);
	unsigned long j_makeStandardInputStream(Frame *callerFrame);
	unsigned long j_makeStandardOutputStream(Frame *callerFrame);
	unsigned long j_makeStandardErrorStream(Frame *callerFrame);
	
public:
	JVMSystem();
	virtual ~JVMSystem();
	
	virtual unsigned long runMethod(char *methodName, Frame *callerFrame);
};

#endif