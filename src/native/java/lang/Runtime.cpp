/*
 * File: Runtime.cpp
 *
 * Implements the native methods of the Runtime-
 * Class.
 *
 * Version: 1.0
 * Author: Peter Werno
 */

#include "native/java/lang/Runtime.h"

#include "java_lang.h"

#include <string.h>
#include <clib/exec_protos.h>
#include <clib/dos_protos.h>

JRuntime::JRuntime() {
	JavaStream *myStream = new JavaFileStream("java/lang/Runtime.class");
	load(myStream);
	delete myStream;
}

JRuntime::~JRuntime() {
	// Do nothing !!
}

unsigned long JRuntime::runMethod(char *methodName, Frame *callerFrame) {
	if(!(status & JAVA_STATUS_INITIALIZED)) initialize();
#ifdef JDEBUG
	if(debug) {
		Forbid();
		printf("Running Runtime::%s\n", methodName);
		Permit();
	}
#endif
	if(!strcmp(methodName, "availableProcessors()I")) return j_availableProcessors(callerFrame);
	if(!strcmp(methodName, "freeMemory()J")) return j_freeMemory(callerFrame);
	if(!strcmp(methodName, "totalMemory()J")) return j_totalMemory(callerFrame);
	if(!strcmp(methodName, "maxMemory()J")) return j_maxMemory(callerFrame);
	if(!strcmp(methodName, "gc()V")) return j_gc(callerFrame);
	if(!strcmp(methodName, "runFinalization()V")) return j_runFinalization(callerFrame);
	if(!strcmp(methodName, "traceInstructions(Z)V")) return j_traceInstructionsZ(callerFrame);
	if(!strcmp(methodName, "traceMethodCalls(Z)V")) return j_traceMethodCallsZ(callerFrame);
	if(!strcmp(methodName, "runFinalizersOnExitInternal(Z)V")) return j_runFinalizersOnExitInternalZ(callerFrame);
	if(!strcmp(methodName, "exitInternal(I)V")) return j_exitInternalI(callerFrame);
	if(!strcmp(methodName, "nativeLoad(Ljava/lang/String;)I")) return j_nativeLoadL(callerFrame);
	if(!strcmp(methodName, "nativeGetLibname(Ljava/lang/String;Ljava/lang/String;)Ljava/lang/String;")) return j_nativeGetLibnameLL(callerFrame);
	if(!strcmp(methodName, "execInternal([Ljava/lang/String;[Ljava/lang/String;Ljava/io/File)Ljava/lang/Process;")) return j_execInternalALALL(callerFrame);
	if(!strcmp(methodName, "insertSystemProperties(Ljava/util/Properties;)V")) return j_insertSystemPropertiesL(callerFrame);
	return Java::runMethod(methodName, callerFrame);
}

unsigned long JRuntime::j_availableProcessors(Frame *callerFrame) {
	unsigned long objRef = callerFrame->pop();
	callerFrame->push(1L);	// Only 1 Processor available
	return 0L;
}

unsigned long JRuntime::j_freeMemory(Frame *callerFrame) {
	unsigned long objRef = callerFrame->pop();
	callerFrame->push(0x0L);	// COME BACK !!!!
	callerFrame->push(0x00100000L);
	return 0L;
}

unsigned long JRuntime::j_totalMemory(Frame *callerFrame) {
	return j_freeMemory(callerFrame);	// COME BACK !!!!
}

unsigned long JRuntime::j_maxMemory(Frame *callerFrame) {
	return j_freeMemory(callerFrame);	// COME BACK !!!!
}

unsigned long JRuntime::j_gc(Frame *callerFrame) {
	unsigned long objRef = callerFrame->pop();
	return 0L;	// COME BACK !!!!
}

unsigned long JRuntime::j_runFinalization(Frame *callerFrame) {
	unsigned long objRef = callerFrame->pop();
	return 0L;	// COME BACK !!!!
}

unsigned long JRuntime::j_traceInstructionsZ(Frame *callerFrame) {
	unsigned long boolFl = callerFrame->pop();
	unsigned long objRef = callerFrame->pop();
	return 0L;	// COME BACK !!!!
}

unsigned long JRuntime::j_traceMethodCallsZ(Frame *callerFrame) {
	unsigned long boolFl = callerFrame->pop();
	unsigned long objRef = callerFrame->pop();
	return 0L;	// COME BACK !!!!
}

unsigned long JRuntime::j_runFinalizersOnExitInternalZ(Frame *callerFrame) {
	unsigned long boolFl = callerFrame->pop();
	return 0L;	// COME BACK !!!!
}

unsigned long JRuntime::j_exitInternalI(Frame *callerFrame) {
	unsigned long intVal = callerFrame->pop();
	unsigned long objRef = callerFrame->pop();
	return 0L;	// COME BACK !!!!
}

unsigned long JRuntime::j_nativeLoadL(Frame *callerFrame) {
	unsigned long strRef = callerFrame->pop();
	unsigned long objRef = callerFrame->pop();
	callerFrame->push(-1L);
	return 0L;	// COME BACK !!!!
}

unsigned long JRuntime::j_nativeGetLibnameLL(Frame *callerFrame) {
	unsigned long strRef2= callerFrame->pop();
	unsigned long strRef1= callerFrame->pop();
	callerFrame->push(strRef2);
	return 0L;	// COME BACK !!!!
}

unsigned long JRuntime::j_execInternalALALL(Frame *callerFrame) {
	unsigned long fileRf = callerFrame->pop();
	unsigned long arrRef2= callerFrame->pop();
	unsigned long arrRef1= callerFrame->pop();
	unsigned long objRef = callerFrame->pop();
	callerFrame->push(0xFF000000L);
	return 0L;	// COME BACK !!!!
}

unsigned long JRuntime::addProperty(Frame *callerFrame, unsigned long propHash, char *key, char *val) {
	JString *strCl = (JString *)globalClassStack->getClass("java/lang/String");
	Java *propCl = globalClassStack->getClass("java/util/Properties");

	unsigned long keyRef;
	unsigned long valRef;

	keyRef = strCl->instantiate();
	valRef = strCl->instantiate();

	strCl->initStringFromCString(keyRef, key);
	strCl->initStringFromCString(valRef, val);

	callerFrame->push(propHash);
	callerFrame->push(keyRef);
	callerFrame->push(valRef);
	unsigned long retVal = propCl->runMethod("setProperty(Ljava/lang/String;Ljava/lang/String;)Ljava/lang/Object;", callerFrame);
	callerFrame->pop();	// Pop return value

	return retVal;
}

extern char *VERSION;

unsigned long JRuntime::j_insertSystemPropertiesL(Frame *callerFrame) {
	unsigned long objRef = callerFrame->pop();
	ObjectInfo *objInf = globalObjectStack->getObjectInfo(objRef);
	if(!objInf) return newException("java/lang/NullPointerException", callerFrame);
	Printf("Okay, object is OK !!!\n");

#ifdef JDEBUG
			int oldDebug = debug;
			debug = 0;
#endif

/*	addProperty(callerFrame, objRef, "java.version", "1.4.1");
	addProperty(callerFrame, objRef, "java.vendor", "www.jamiga.org Java for Amiga");
	addProperty(callerFrame, objRef, "java.vendor.url", "http://www.jamiga.org");
	addProperty(callerFrame, objRef, "java.home", "/");
	addProperty(callerFrame, objRef, "java.vm.specification.version", "1.4.1");
	addProperty(callerFrame, objRef, "java.vm.specification.vendor", "www.jamiga.org Java for Amiga");
	addProperty(callerFrame, objRef, "java.vm.specification.name", "some Java");
	addProperty(callerFrame, objRef, "java.vm.version", VERSION);
	addProperty(callerFrame, objRef, "java.vm.vendor", "JAmiga.org - Java for the Amiga"); */
	addProperty(callerFrame, objRef, "java.vm.name", "JAmiga");
/*	addProperty(callerFrame, objRef, "java.specification.version", "1.4.1");
	addProperty(callerFrame, objRef, "java.specification.vendor", "Sun Microsystems");
	addProperty(callerFrame, objRef, "java.specification.name", "Some Java");
	addProperty(callerFrame, objRef, "java.class.version", "47.0");
	addProperty(callerFrame, objRef, "java.class.path", globalClassStack->getClassPath());
	addProperty(callerFrame, objRef, "java.library.path", "lib:"); */
	addProperty(callerFrame, objRef, "java.io.tmpdir", "T:");
/*	addProperty(callerFrame, objRef, "java.compiler", "NONE");
	addProperty(callerFrame, objRef, "java.ext.dirs", "");
	addProperty(callerFrame, objRef, "os.name", "Amiga OS");
	addProperty(callerFrame, objRef, "os.arch", "Amiga 68K, PPC");
	addProperty(callerFrame, objRef, "os.version", "3.9");	// How can I determine this??
	addProperty(callerFrame, objRef, "file.separator", "/");
	addProperty(callerFrame, objRef, "path.separator", ",");
	addProperty(callerFrame, objRef, "line.separator", "\n");
	addProperty(callerFrame, objRef, "user.name", "anonymous");
	addProperty(callerFrame, objRef, "user.home", "S:");
	addProperty(callerFrame, objRef, "user.dir", "");*/

#ifdef JDEBUG
			debug = oldDebug;
#endif

	return 0L;	// COME BACK !!!!
}