/*
 *  reflect.h
 *  JAmiga
 *
 *  Created by Peter Werno on Sat Nov 01 2003.
 *  Copyright (c) 2003 __MyCompanyName__. All rights reserved.
 *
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
        int refDim;
        int refSize;
        int refType;
        int refContent;

        int ref_clinit;
        int ref_createObjectArrayLI;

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
	
	virtual unsigned long runMethod(int methodNum, Frame *callerFrame);
	
	virtual int checkCast(char *className);
};

class JProxy : public Java {
protected:
        int ref_getProxyClass0LAL;
        int ref_getProxyData0LAL;
        int ref_generateProxyClass0LL;

	virtual unsigned long j_getProxyClass0LAL(Frame *callerFrame);
	virtual unsigned long j_getProxyData0LAL(Frame *callerFrame);
	virtual unsigned long j_generateProxyClass0LL(Frame *callerFrame);
	
public:
	JProxy();
	virtual ~JProxy();
	
	virtual unsigned long runMethod(int methodNum, Frame *callerFrame);
};

class JField : public Java {
protected:
        int ref_getModifiers;
        int ref_getType;
        int ref_getL;
        int ref_getBooleanL;
        int ref_getByteL;
        int ref_getCharL;
        int ref_getShortL;
        int ref_getIntL;
        int ref_getLongL;
        int ref_getFloatL;
        int ref_getDoubleL;
        int ref_setLL;
        int ref_setBooleanLZ;
        int ref_setByteLB;
        int ref_setCharLC;
        int ref_setShortLS;
        int ref_setIntLI;
        int ref_setLongLJ;
        int ref_setFloatLF;
        int ref_setDoubleLD;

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
	
	virtual unsigned long runMethod(int methodNum, Frame *callerFrame);
};

class JMethod : public Java {
protected:
        int ref_getModifiers;
        int ref_getReturnType;
        int ref_getParameterTypes;
        int ref_getExceptionTypes;
        int ref_invokeNativeLALLI;

	virtual unsigned long j_getModifiers(Frame *callerFrame);
	virtual unsigned long j_getReturnType(Frame *callerFrame);
	virtual unsigned long j_getParameterTypes(Frame *callerFrame);
	virtual unsigned long j_getExceptionTypes(Frame *callerFrame);
	virtual unsigned long j_invokeNativeLALLI(Frame *callerFrame);
	
public:
	JMethod();
	virtual ~JMethod();
	
	virtual unsigned long runMethod(int methodNum, Frame *callerFrame);
};

#endif

