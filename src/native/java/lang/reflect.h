/*
 * File: reflect.h
 *
 * Declaration of classes/methods that need native
 * implementation within the java.lang.reflect - package
 *
 * Version: 1.0
 * Author: Peter Werno
 */

#ifndef JAVA_LANG_REFLECT_H
#define JAVA_LANG_REFLECT_H

#define JAVA_ARRAY_REF		3
#define JAVA_ARRAY_BOOLEAN	4
#define JAVA_ARRAY_CHAR		5
#define JAVA_ARRAY_FLOAT	6
#define JAVA_ARRAY_DOUBLE	7
#define JAVA_ARRAY_BYTE		8
#define JAVA_ARRAY_SHORT	9
#define JAVA_ARRAY_INT		10
#define JAVA_ARRAY_LONG		11

#include "Java.h"
#include "Stack.h"

class JArray : public Java {
protected:
	virtual unsigned long j_clinit(Frame *callerFrame);
	virtual unsigned long j_createObjectArrayLI(Frame *callerFrame);
	
public:
	JArray();
	virtual ~JArray();
	
/*	virtual int getType();
	virtual void setType();
	virtual int getDimensions();
	virtual unsigned long getSize(int dimension);
	virtual unsigned long getSize();*/
	
	virtual unsigned long create(int type, unsigned long size);
	virtual unsigned long aCreate(char *className, unsigned long size);
	
	virtual unsigned long multiCreate(char *className, unsigned long dimensions, Frame *dimensionFrame);
	
	virtual unsigned long runMethod(char *methodName, Frame *callerFrame);
};

class JProxy : public Java {
protected:
	virtual unsigned long j_getProxyClass0LAL(Frame *callerFrame);
	virtual unsigned long j_getProxyData0LAL(Frame *callerFrame);
	virtual unsigned long j_generateProxyClass0LL(Frame *callerFrame);
	
public:
	JProxy();
	virtual ~JProxy();
	
	virtual unsigned long runMethod(char *methodName, Frame *callerFrame);
};

class JConstructor : public Java {
protected:
	virtual unsigned long j_getModifiers(Frame *callerFrame);
	virtual unsigned long j_constructNativeALLI(Frame *callerFrame);

public:
	JConstructor();
	virtual ~JConstructor();
	
	virtual unsigned long runMethod(char *methodName, Frame *callerFrame);
};

class JField : public Java {
protected:
	virtual unsigned long j_getModifiers(Frame *callerFrame);
	virtual unsigned long j_getType(Frame *callerFrame);
	virtual unsigned long j_getL(Frame *callerFrame);
	virtual unsigned long j_getBooleanL(Frame *callerFrame);
	virtual unsigned long j_getByteL(Frame *callerFrame);
	virtual unsigned long j_getCharL(Frame *callerFrame);
	virtual unsigned long j_getShortL(Frame *callerFrame);
	virtual unsigned long j_getIntL(Frame *callerFrame);
	virtual unsigned long j_getLongL(Frame *callerFrame);
	virtual unsigned long j_getFloatL(Frame *callerFrame);
	virtual unsigned long j_getDoubleL(Frame *callerFrame);
	virtual unsigned long j_setLL(Frame *callerFrame);
	virtual unsigned long j_setBooleanLZ(Frame *callerFrame);
	virtual unsigned long j_setByteLB(Frame *callerFrame);
	virtual unsigned long j_setCharLC(Frame *callerFrame);
	virtual unsigned long j_setShortLS(Frame *callerFrame);
	virtual unsigned long j_setIntLI(Frame *callerFrame);
	virtual unsigned long j_setLongLJ(Frame *callerFrame);
	virtual unsigned long j_setFloatLF(Frame *callerFrame);
	virtual unsigned long j_setDoubleLD(Frame *callerFrame);

public:
	JField();
	virtual ~JField();
	
	virtual unsigned long runMethod(char *methodName, Frame *callerFrame);
};

class JMethod : public Java {
protected:
	virtual unsigned long j_getModifiers(Frame *callerFrame);
	virtual unsigned long j_getReturnType(Frame *callerFrame);
	virtual unsigned long j_getParameterTypes(Frame *callerFrame);
	virtual unsigned long j_getExceptionTypes(Frame *callerFrame);
	virtual unsigned long j_invokeNativeLALLI(Frame *callerFrame);
	
public:
	JMethod();
	virtual ~JMethod();
	
	virtual unsigned long runMethod(char *methodName, Frame *callerFrame);
};

#endif