/*
 * File: PlainDatagramSocketImpl.cpp
 *
 * Implements the native methods of the class
 * java.net.PlainDatagramSocketImpt
 *
 * Version: 1.0
 * Author: Peter Werno
 */

#include "native/java/net/PlainDatagramSocketImpl.h"
#include "JavaStream.h"

#include <string.h>
#include <debug.h>

#ifdef DEBUG
#define D(x) x
#else
#define D(x)
#endif

JNETPlainDatagramSocketImpl::JNETPlainDatagramSocketImpl() {
	JavaStream *myStream = new JavaFileStream("java/net/PlainDatagramSocketImpl.class");
	load(myStream);
	delete myStream;
}

JNETPlainDatagramSocketImpl::~JNETPlainDatagramSocketImpl() {
	// Do nothing !!!
}

unsigned long JNETPlainDatagramSocketImpl::runMethod(char *methodName, Frame *callerFrame) {
	if(!(status & JAVA_STATUS_INITIALIZED)) initialize();
#ifdef JDEBUG
	if(debug) {
		D( kprintf("Running JNETPLainDatagramSocketImpl::%s\n", methodName) );
	}
#endif

	if(!strcmp(methodName, "create()V")) return j_create(callerFrame);
	if(!strcmp(methodName, "close()V")) return j_close(callerFrame);
	if(!strcmp(methodName, "bind(ILjava/net/InetAddress;)V")) return j_bindIL(callerFrame);
	if(!strcmp(methodName, "sendTo(Ljava/net/InetAddress;I[BI)V")) return j_sendToLIABI(callerFrame);
	if(!strcmp(methodName, "receive(Ljava/net/DatagramPacket;)V")) return j_receiveL(callerFrame);
	if(!strcmp(methodName, "join(Ljava/net/InetAddress;)V")) return j_joinL(callerFrame);
	if(!strcmp(methodName, "leave(Ljava/net/InetAddress;)V")) return j_leaveL(callerFrame);
	if(!strcmp(methodName, "getOption(I)Ljava/lang/Object;")) return j_getOptionI(callerFrame);
	if(!strcmp(methodName, "setOption(ILjava/lang/Object;)V")) return j_setOptionIL(callerFrame);
	return Java::runMethod(methodName, callerFrame);
}

unsigned long JNETPlainDatagramSocketImpl::j_create(Frame *callerFrame) {
	unsigned long me = callerFrame->pop();
	// COME BACK !!!!
	return 0L;
}

unsigned long JNETPlainDatagramSocketImpl::j_close(Frame *callerFrame) {
	unsigned long me = callerFrame->pop();
	// COME BACK !!!!
	return 0L;
}

unsigned long JNETPlainDatagramSocketImpl::j_bindIL(Frame *callerFrame) {
	unsigned long addrRef = callerFrame->pop();
	unsigned long port = callerFrame->pop();
	unsigned long me = callerFrame->pop();
	// COME BACK !!!!
	return 0L;
}

unsigned long JNETPlainDatagramSocketImpl::j_sendToLIABI(Frame *callerFrame) {
	unsigned long length = callerFrame->pop();
	unsigned long arrRef = callerFrame->pop();
	unsigned long port   = callerFrame->pop();
	unsigned long addrRef= callerFrame->pop();
	unsigned long me = callerFrame->pop();
	// COME BACK !!!!
	return 0L;
}

unsigned long JNETPlainDatagramSocketImpl::j_receiveL(Frame *callerFrame) {
	unsigned long packRef = callerFrame->pop();
	unsigned long me = callerFrame->pop();
	// COME BACK !!!!
	return 0L;
}

unsigned long JNETPlainDatagramSocketImpl::j_joinL(Frame *callerFrame) {
	unsigned long addrRef = callerFrame->pop();
	unsigned long me = callerFrame->pop();
	// COME BACK !!!!
	return 0L;
}

unsigned long JNETPlainDatagramSocketImpl::j_leaveL(Frame *callerFrame) {
	unsigned long addrRef = callerFrame->pop();
	unsigned long me = callerFrame->pop();
	// COME BACK !!!!
	return 0L;
}

unsigned long JNETPlainDatagramSocketImpl::j_getOptionI(Frame *callerFrame) {
	unsigned long optID = callerFrame->pop();
	unsigned long me = callerFrame->pop();
	// COME BACK !!!!
	callerFrame->push(0xFF000000L);
	return 0L;
}

unsigned long JNETPlainDatagramSocketImpl::j_setOptionIL(Frame *callerFrame) {
	unsigned long objRef = callerFrame->pop();
	unsigned long optID  = callerFrame->pop();
	unsigned long me = callerFrame->pop();
	// COME BACK !!!!
	return 0L;
}

