/*
 * File: java_others.h
 *
 * This is the header-file for java_others.cpp
 * Those two files implement all java.* - packages
 * that contain native methods which are NOT
 * coded in a generic package-file like java_net.cpp
 * etc.
 */

#ifndef JAVA_OTHERS_H
#define JAVA_OTHERS_H


#include "Java.h"
#include "Stack.h"

class JSECAccessController : public Java {
protected:
	virtual unsigned long j_doPrivilegedL(Frame *callerFrame);
	virtual unsigned long j_doPrivilegedLL(Frame *callerFrame);
	virtual unsigned long j_doPrivilegedL2(Frame *callerFrame);
	virtual unsigned long j_doPrivilegedLL2(Frame *callerFrame);
	virtual unsigned long j_getStackAccessControlContext(Frame *callerFrame);
	virtual unsigned long j_getInheritedAccessControlContext(Frame *callerFrame);

public:
	JSECAccessController();
	virtual ~JSECAccessController();
	
	virtual unsigned long runMethod(char *methodName, Frame *callerFrame);
};

class JavaOthersLoader : public PackageLoader {
public:
	JavaOthersLoader();
	virtual ~JavaOthersLoader();
	
	virtual int handleClass(char *className);
	virtual Java *loadClass(char *className);
};

#endif