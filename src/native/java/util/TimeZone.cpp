/*
 * File TimeZone.cpp
 *
 * Implements the native methos of the class
 * java.util.TimeZone
 *
 * Version: 1.0
 * Author: Peter Werno
 */

#include "TimeZone.h"
#include "JavaStream.h"
#include "java_lang.h"
#include <string.h>
#include <debug.h>

#ifdef DEBUG
#define D(x) x
#else
#define D(x)
#endif

JUTILTimeZone::JUTILTimeZone() {
	JavaStream *myStream = new JavaFileStream("java/util/TimeZone.class");
	load(myStream);
	delete myStream;
}

JUTILTimeZone::~JUTILTimeZone() {
	// Do nothing
}

unsigned long JUTILTimeZone::runMethod(char *methodName, Frame *callerFrame) {
	if(!(status & JAVA_STATUS_INITIALIZED)) initialize();
#ifdef JDEBUG
	if(debug) {
		D( kprintf("Running JThread::%s\n", methodName) );
	}
#endif

	if(!strcmp(methodName, "getDefaultTimeZoneId()Ljava/lang/String;")) return j_getDefaultTimeZoneId(callerFrame);
	return Java::runMethod(methodName, callerFrame);
}

unsigned long JUTILTimeZone::j_getDefaultTimeZoneId(Frame *callerFrame) {
	// COME BACK !!!! How to get the TimeZone stuff????
	JString *strCl = (JString *)globalClassStack->getClass("java/lang/String");
	unsigned long strRef = strCl->instantiate();
	strCl->initStringFromCString(strRef, "");
	callerFrame->push(strRef);
	return 0L;
}