/*
 * File: InetAddress.h
 *
 * Declaration of class/methods that require native
 * implementation in the class
 * java.net.InetAddress
 *
 * Version: 1.0
 * Author: Peter Werno
 */

#ifndef JAVA_NET_INETADDRESS_H
#define JAVA_NET_INETADDRESS_H

#include "Java.h"
#include "Stack.h"

class JNETInetAddress : public Java {
protected:
	virtual unsigned long j_getLocalHostName(Frame *callerFrame);
	virtual unsigned long j_lookupInaddrAny(Frame *callerFrame);
	virtual unsigned long j_getHostByAddrAB(Frame *callerFrame);
	virtual unsigned long j_getHostByNameL(Frame *callerFrame);
	
public:
	JNETInetAddress();
	virtual ~JNETInetAddress();
	
	virtual unsigned long runMethod(char *methodName, Frame *callerFrame);
};

#endif