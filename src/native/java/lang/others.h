/*
 * File: others.h
 *
 * Definitions for all other classes that the
 * GNU classpath REQUIRES Native implemented methods
 *
 * Version: 1.0
 * Author: Peter Werno
 */

#ifndef JAVA_LANG_OTHERS_H
#define JAVA_LANG_OTHERS_H

#include "Java.h"
#include "Stack.h"

class JThread : public Java {
protected:
	virtual unsigned long j_currentThread(Frame *callerFrame);
	virtual unsigned long j_yield(Frame *callerFrame);
	virtual unsigned long j_sleepJI(Frame *callerFrame);
	virtual unsigned long j_start(Frame *callerFrame);
	virtual unsigned long j_interrupted(Frame *callerFrame);
	virtual unsigned long j_isInterrupted(Frame *callerFrame);
	virtual unsigned long j_isAlive(Frame *callerFrame);
	virtual unsigned long j_countStackFrames(Frame *callerFrame);
	virtual unsigned long j_holdsLockL(Frame *callerFrame);
	virtual unsigned long j_nativeInitJ(Frame *callerFrame);
	virtual unsigned long j_nativeStopL(Frame *callerFrame);
	virtual unsigned long j_nativeInterrupt(Frame *callerFrame);
	virtual unsigned long j_nativeSuspend(Frame *callerFrame);
	virtual unsigned long j_nativeResume(Frame *callerFrame);
	virtual unsigned long j_nativeSetPriorityI(Frame *callerFrame);
	
public:
	JThread();
	JThread(int noLoad);
	virtual ~JThread();
	
	virtual unsigned long runMethod(char *methodName, Frame *callerFrame);
};

class JClassLoader : public Java {
protected:
	virtual unsigned long j_getSystemClassLoader(Frame *callerFrame);

public:
	JClassLoader();
	virtual ~JClassLoader();
	
	virtual unsigned long runMethod(char *methodName, Frame *callerFrame);
};

class JClass : public Java {
	virtual unsigned long j_forNameL(Frame *callerFrame);
	virtual unsigned long j_isInstanceL(Frame *callerFrame);
	virtual unsigned long j_isAssignableFromL(Frame *callerFrame);
	virtual unsigned long j_isInterface(Frame *callerFrame);
	virtual unsigned long j_isPrimitive(Frame *callerFrame);
	virtual unsigned long j_getName(Frame *callerFrame);
	virtual unsigned long j_getSuperclass(Frame *callerFrame);
	virtual unsigned long j_getInterfaces(Frame *callerFrame);
	virtual unsigned long j_getModifiers(Frame *callerFrame);
	virtual unsigned long j_getDeclaringClass(Frame *callerFrame);
	virtual unsigned long j_getClasses(Frame *callerFrame);
	virtual unsigned long j_getFields(Frame *callerFrame);
	virtual unsigned long j_getMethods(Frame *callerFrame);
	virtual unsigned long j_getConstructors(Frame *callerFrame);
	virtual unsigned long j_getFieldL(Frame *callerFrame);
	virtual unsigned long j_getMethodLAL(Frame *callerFrame);
	virtual unsigned long j_getConstructorAL(Frame *callerFrame);
	virtual unsigned long j_getDeclaredClasses(Frame *callerFrame);
	virtual unsigned long j_getDeclaredFields(Frame *callerFrame);
	virtual unsigned long j_getDeclaredMethods(Frame *callerFrame);
	virtual unsigned long j_getDeclaredConstructors(Frame *callerFrame);
	virtual unsigned long j_getDeclaredFieldL(Frame *callerFrame);
	virtual unsigned long j_getDeclaredMethodLAL(Frame *callerFrame);
	virtual unsigned long j_getDeclaredConstructorAL(Frame *callerFrame);
	virtual unsigned long j_getClassLoader0(Frame *callerFrame);
	
public:
	JClass();
	virtual ~JClass();
	
	virtual unsigned long runMethod(char *methodName, Frame *callerFrame);
};

#endif