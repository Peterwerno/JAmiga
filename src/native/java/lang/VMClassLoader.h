/*
 * File: java/lang/VMClassLoader.h
 *
 * Definition of the java.lang.VMClassLoader-class
 */

#ifndef JAVA_LANG_VMCLASSLOADER_H
#define JAVA_LANG_VMCLASSLOADER_H

#include "Java.h"
#include "Stack.h"

class JVMClassLoader : public Java {
protected:
	unsigned long j_defineClassLLABII(Frame *callerFrame);
	unsigned long j_defineClassLLABIIL(Frame *callerFrame);
	unsigned long j_resolveClassL(Frame *callerFrame);
	unsigned long j_getPrimitiveClassL(Frame *callerFrame);

public:
	JVMClassLoader();
	~JVMClassLoader();
	
	unsigned long runMethod(char *className, Frame *callerFrame);
};



#endif