/*
 * File: java/lang/ThreadMain.h
 *
 * Headerfile for the definition of the Thread-class
 * that gets started by the VM as the first class.
 *
 * Author: Peter Werno
 * Version: 1.0
 */

#ifndef JAVA_LANG_JTHREADMAIN_H
#define JAVA_LANG_JTHREADMAIN

#include "Java.h"
#include "Stack.h"
#include "java_lang.h"
#include "native/java/lang/others.h"

class JThreadMain : public JThread {
protected:
	char *mainClassName;
	int mainClassArgC;
	char **mainClassArgV;
	
	virtual unsigned long j_clinit(Frame *callerFrame);
	virtual unsigned long j_run(Frame *callerFrame);
	
public:
	JThreadMain();
	virtual ~JThreadMain();
	
	virtual void setMainClass(char *className, int argc, char* argv[]);
	
	virtual unsigned long runMethod(char *methodName, Frame *callerFrame);
};

#endif