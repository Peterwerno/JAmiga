/*
 * File: TimeZone.h
 *
 * Declaration of the methods of the java.util.TimeZone-
 * class that need to be implemented natively
 *
 * Version: 1.0
 * Author: Peter Werno
 */

#ifndef JAVA_UTIL_TIMEZONE_H
#define JAVA_UTIL_TIMEZONE_H

#include "Java.h"
#include "Stack.h"

class JUTILTimeZone : public Java {
protected:
	virtual unsigned long j_getDefaultTimeZoneId(Frame *callerFrame);
	
public:
	JUTILTimeZone();
	virtual ~JUTILTimeZone();
	
	virtual unsigned long runMethod(char *methodName, Frame *callerFrame);
};

#endif