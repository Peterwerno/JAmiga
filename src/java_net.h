/*
 * File: java_net.h
 *
 * Header-file for the defines for java_net.cpp
 */

#ifndef JAVA_NET_H
#define JAVA_NET_H

#include "Java.h"
#include "Stack.h"

class JNETDatagramPacket : public Java {
protected:
	virtual unsigned long j_init(Frame *callerFrame);
	
public:
	JNETDatagramPacket();
	virtual ~JNETDatagramPacket();
	
	virtual unsigned long runMethod(char *methodName, Frame *callerFrame);
};

class JNETInetAddress : public Java {
protected:
	virtual unsigned long j_init(Frame *callerFrame);
	
public:
	JNETInetAddress();
	virtual ~JNETInetAddress();
	
	virtual unsigned long runMethod(char *methodName, Frame *callerFrame);
};

class JNETInetAddressImpl : public Java {
protected:
	virtual unsigned long j_getLocalHostName(Frame *callerFrame);
	virtual unsigned long j_makeAnyLocalAddressL(Frame *callerFrame);
	virtual unsigned long j_lookupAllHostAddrL(Frame *callerFrame);
	virtual unsigned long j_getHostByAddrI(Frame *callerFrame);
	virtual unsigned long j_getInetFamily(Frame *callerFrame);
	
public:
	JNETInetAddressImpl();
	virtual ~JNETInetAddressImpl();
	
	virtual unsigned long runMethod(char *methodName, Frame *callerFrame);
};

class JNETPlainDatagramSocketImpl : public Java {
protected:
	virtual unsigned long j_bindIL(Frame *callerFrame);
	virtual unsigned long j_sendL(Frame *callerFrame);
	virtual unsigned long j_peekL(Frame *callerFrame);
	virtual unsigned long j_receiveL(Frame *callerFrame);
	virtual unsigned long j_setTimeToLiveI(Frame *callerFrame);
	virtual unsigned long j_getTimeToLive(Frame *callerFrame);
	virtual unsigned long j_setTTLB(Frame *callerFrame);
	virtual unsigned long j_getTTL(Frame *callerFrame);
	virtual unsigned long j_joinL(Frame *callerFrame);
	virtual unsigned long j_leaveL(Frame *callerFrame);
	virtual unsigned long j_datagramSocketCreate(Frame *callerFrame);
	virtual unsigned long j_datagramSocketClose(Frame *callerFrame);
	virtual unsigned long j_socketSetOptionIL(Frame *callerFrame);
	virtual unsigned long j_socketGetOptionI(Frame *callerFrame);
	virtual unsigned long j_init(Frame *callerFrame);
	
public:
	JNETPlainDatagramSocketImpl();
	virtual ~JNETPlainDatagramSocketImpl();
	
	virtual unsigned long runMethod(char *methodName, Frame *callerFrame);
};

class JNETPlainSocketImpl : public Java {
protected:
	virtual unsigned long j_socketCreateZ(Frame *callerFrame);
	virtual unsigned long j_socketConnectLI(Frame *callerFrame);
	virtual unsigned long j_socketBindLI(Frame *callerFrame);
	virtual unsigned long j_socketListenI(Frame *callerFrame);
	virtual unsigned long j_socketAcceptL(Frame *callerFrame);
	virtual unsigned long j_socketAvailable(Frame *callerFrame);
	virtual unsigned long j_socketCloseZ(Frame *callerFrame);
	virtual unsigned long j_socketShutdownI(Frame *callerFrame);
	virtual unsigned long j_initProto(Frame *callerFrame);
	virtual unsigned long j_socketSetOptionIZL(Frame *callerFrame);
	virtual unsigned long j_socketGetOptionI(Frame *callerFrame);

public:
	JNETPlainSocketImpl();
	virtual ~JNETPlainSocketImpl();
	
	virtual unsigned long runMethod(char *methodName, Frame *callerFrame);
};

class JNETSocketInputStream : public Java {
public:
	JNETSocketInputStream();
	virtual ~JNETSocketInputStream();
	
	virtual unsigned long runMethod(char *methodName, Frame *callerFrame);
};

class JNETSocketOutputStream : public Java {
public:
	JNETSocketOutputStream();
	virtual ~JNETSocketOutputStream();
	
	virtual unsigned long runMethod(char *methodName, Frame *callerFrame);
};

class JavaNetLoader : public PackageLoader {
public:
	JavaNetLoader();
	virtual ~JavaNetLoader();
	
	virtual int handleClass(char *className);
	virtual Java *loadClass(char *className);
};

#endif