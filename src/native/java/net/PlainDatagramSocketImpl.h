/*
 * File: PlainDatagramSocketImpl.h
 *
 * Definition of class/methods that need to be
 * implemented natively from the clas
 * java.net.PlainDatagramSocketImpl
 *
 * Version: 1.0
 * Author: Peter Werno
 */

#ifndef JAVA_NET_PLAINDATAGRAMSOCKETIMPL_H
#define JAVA_NET_PLAINDATAGRAMSOCKETIMPL_H

#include "Java.h"
#include "Stack.h"

class JNETPlainDatagramSocketImpl : public Java {
protected:
	virtual unsigned long j_create(Frame *callerFrame);
	virtual unsigned long j_close(Frame *callerFrame);
	virtual unsigned long j_bindIL(Frame *callerFrame);
	virtual unsigned long j_sendToLIABI(Frame *callerFrame);
	virtual unsigned long j_receiveL(Frame *callerFrame);
	virtual unsigned long j_joinL(Frame *callerFrame);
	virtual unsigned long j_leaveL(Frame *callerFrame);
	virtual unsigned long j_getOptionI(Frame *callerFrame);
	virtual unsigned long j_setOptionIL(Frame *callerFrame);
	
public:
	JNETPlainDatagramSocketImpl();
	virtual ~JNETPlainDatagramSocketImpl();
	
	virtual unsigned long runMethod(char *methodName, Frame *callerFrame);
};

#endif