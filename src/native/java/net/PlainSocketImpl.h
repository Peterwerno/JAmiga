/*
 * File: PlainSocketImpl.h
 *
 * Definition of the class/methods that need to be
 * implemented natively for the class
 * java.net.PlainSocketImpl
 *
 * Version: 1.0
 * Author: Peter Werno
 */

#ifndef JAVA_NET_PLAINSOCKETIMPL_H
#define JAVA_NET_PLAINSOCKETIMPL_H

#include "Java.h"
#include "Stack.h"

class JNETPlainSocketImpl : public Java {
protected:
	virtual unsigned long j_acceptL(Frame *callerFrame);
	virtual unsigned long j_available(Frame *callerFrame);
	virtual unsigned long j_bindLI(Frame *callerFrame);
	virtual unsigned long j_close(Frame *callerFrame);
	virtual unsigned long j_connectLI(Frame *callerFrame);
	virtual unsigned long j_createZ(Frame *callerFrame);
	virtual unsigned long j_listenI(Frame *callerFrame);
	virtual unsigned long j_readABII(Frame *callerFrame);
	virtual unsigned long j_writeABII(Frame *callerFrame);
	virtual unsigned long j_setOptionIL(Frame *callerFrame);
	virtual unsigned long j_getOptionI(Frame *callerFrame);
	
public:
	JNETPlainSocketImpl();
	virtual ~JNETPlainSocketImpl();
	
	virtual unsigned long runMethod(char *methodName, Frame *callerFrame);
};

#endif