/*
 * File. VMSecurityManager.cpp
 *
 * Implements the native methods of the
 * VMSecurityManager-class
 *
 * Version: 1.0
 * Author: Peter Werno
 */

#include "native/java/lang/VMSecurityManager.h"
#include <string.h>
#include <clib/exec_protos.h>

JVMSecurityManager::JVMSecurityManager() {
	JavaStream *myStream = new JavaFileStream("java/lang/VMSecurityManager.class");
	load(myStream);
	delete myStream;
}

JVMSecurityManager::~JVMSecurityManager() {
	// Do nothing
}

unsigned long JVMSecurityManager::runMethod(char *methodName, Frame *callerFrame) {
	if(!(status & JAVA_STATUS_INITIALIZED)) initialize();
#ifdef JDEBUG
	if(debug) {
		Forbid();
		printf("Running VMSecurityManager::%s\n", methodName);
		Permit();
	}
#endif
	if(!strcmp(methodName, "getClassContext()[Ljava/lang/Class;")) return j_getClassContext(callerFrame);
	if(!strcmp(methodName, "currentClassLoader()Ljava/lang/ClassLoader;")) return j_currentClassLoader(callerFrame);
	return Java::runMethod(methodName, callerFrame);
}

unsigned long JVMSecurityManager::j_getClassContext(Frame *callerFrame) {
	callerFrame->push(0xFF000000L); // COME BACK !!!!
	return 0L;
}

unsigned long JVMSecurityManager::j_currentClassLoader(Frame *callerFrame) {
	callerFrame->push(0xFF000000L); // COME BACK !!!!
	return 0L;
}