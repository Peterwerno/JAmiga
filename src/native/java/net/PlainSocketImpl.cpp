/*
 * File: PlainSocketImpl.cpp
 *
 * Implements the native methods of the class
 * java.net.PlainSocketImpl
 *
 * Version: 1.0
 * Author: Peter Werno
 */

#include "native/java/net/PlainSocketImpl.h"
#include "JavaStream.h"
#include "monitor.h"

#include <clib/socket_protos.h>

#include <string.h>
#include <debug.h>

#ifdef DEBUG
#define D(x) x
#else
#define D(x)
#endif

JNETPlainSocketImpl::JNETPlainSocketImpl() {
	JavaStream *myStream = new JavaFileStream("java/net/PlainSocketImpl.class");
	load(myStream);
	delete myStream;
}

JNETPlainSocketImpl::~JNETPlainSocketImpl() {
	// Do nothing !!!
}

unsigned long JNETPlainSocketImpl::runMethod(char *methodName, Frame *callerFrame) {
	if(!(status & JAVA_STATUS_INITIALIZED)) initialize();
#ifdef JDEBUG
//	if(debug) {
		D( kprintf("Running JNETPlainSocketImpl::%s\n", methodName) );
//	}
#endif

	if(!strcmp(methodName, "accept(Ljava/net/SocketImpl;)V")) return j_acceptL(callerFrame);
	if(!strcmp(methodName, "available()I")) return j_available(callerFrame);
	if(!strcmp(methodName, "bind(Ljava/net/InetAddress;I)V")) return j_bindLI(callerFrame);
	if(!strcmp(methodName, "close()V")) return j_close(callerFrame);
	if(!strcmp(methodName, "connect(Ljava/net/InetAddress;I)V")) return j_connectLI(callerFrame);
	if(!strcmp(methodName, "create(Z)V")) return j_createZ(callerFrame);
	if(!strcmp(methodName, "listen(I)V")) return j_listenI(callerFrame);
	if(!strcmp(methodName, "read([BII)I")) return j_readABII(callerFrame);
	if(!strcmp(methodName, "write([BII)V")) return j_writeABII(callerFrame);
	if(!strcmp(methodName, "setOption(ILjava/lang/Object;)V")) return j_setOptionIL(callerFrame);
	if(!strcmp(methodName, "getOption(I)Ljava/lang/Object;")) return j_getOptionI(callerFrame);
	return Java::runMethod(methodName, callerFrame);
}

unsigned long JNETPlainSocketImpl::j_acceptL(Frame *callerFrame) {
	unsigned long impRef = callerFrame->pop();
	unsigned long me = callerFrame->pop();

	D( kprintf("running the accept-method\n") );
	ObjectInfo *objInf = globalObjectStack->getObjectInfo(me);
	ObjectInfo *impInf = globalObjectStack->getObjectInfo(impRef);
	if(!objInf || !impInf) return newException("java/lang/NullPointerException", callerFrame);
	ObjectField *field = objInf->getField("native_fd");
	if(!field) return newException("java/lang/VirtualMachineError", callerFrame);
	unsigned long serversocketid = field->getLong();
	field = impInf->getField("native_fd");
	if(!field) return newException("java/lang/VirtualMachineError", callerFrame);
	unsigned long clientsocketid = field->getLong();

	if(clientsocketid > 0) {
		void *result = sendMessage(MESSAGE_TYPE_BSDCLOSESOCKET, clientsocketid, NULL);
		field->setLong(-1L);
	}

	struct sockaddr_in *addr= new sockaddr_in;

	unsigned long *result = (unsigned long *)sendMessage(MESSAGE_TYPE_BSDSOCKETACCEPT, serversocketid, (char *)addr, sizeof(struct sockaddr_in));
	if(result) {
		D( kprintf("Successfully accepted a connection\n") );
		field->setLong(*result);
		impInf->addField("<sockaddr>", "G");
		field = impInf->getField("<sockaddr>");
		field->setGeneric((char *)addr);
	}
	else {
		D( kprintf("ERROR, NOTHING  ACCEPTED\n") );
		delete addr;
		return newException("java/io/IOException", callerFrame);
	}

	return 0L;
}

unsigned long JNETPlainSocketImpl::j_available(Frame *callerFrame) {
	unsigned long me = callerFrame->pop();
	// get Socket-ID and array-pointer
	ObjectInfo *objInf = globalObjectStack->getObjectInfo(me);
	if(!objInf) return newException("java/lang/NullPointerException", callerFrame);
	ObjectField *field = objInf->getField("native_fd");
	if(!field) return newException("java/lang/VirtualMachineError", callerFrame);
	unsigned long socketid = field->getLong();

	unsigned long *avail = (unsigned long *)sendMessage(MESSAGE_TYPE_BSDSOCKETAVAIL, socketid, NULL);
	if(avail) {
		callerFrame->push(*avail);
		delete avail;
	}
	else return newException("java/io/IOException", callerFrame);
	return 0L;
}

unsigned long JNETPlainSocketImpl::j_bindLI(Frame *callerFrame) {
	unsigned long port = callerFrame->pop();
	unsigned long addrRef = callerFrame->pop();
	unsigned long me = callerFrame->pop();

	D( kprintf("in the BIND method\n") );
	if(addrRef == 0xFF000000L) D( kprintf("ADDR is NULL!!!\n") );
	// get Socket-ID and array-pointer
	ObjectInfo *objInf = globalObjectStack->getObjectInfo(me);
	ObjectInfo *addrInf= globalObjectStack->getObjectInfo(addrRef);
	if(!objInf) return newException("java/lang/NullPointerException", callerFrame);
	D( kprintf("Line 1\n") );
	ObjectField *field = objInf->getField("native_fd");
	D( kprintf("Line 2\n") );
	if(!field) return newException("java/lang/VirtualMachineError", callerFrame);
	D( kprintf("Line 3\n") );
	unsigned long socketid = field->getLong();
	D( kprintf("own socket is %ld\n", (int)socketid) );

	// Obtain IP Address first!
	unsigned long ipSize = 0;
	unsigned long *ipAddr = NULL;
	unsigned long ipAny = INADDR_ANY;
	if(addrInf) {
		Java *addrCl = addrInf->getClassHandler();
		if(!addrCl) return newException("java/lang/VirtualMachineError", callerFrame);
		callerFrame->push(addrRef);
		unsigned long exc = addrCl->runMethod("getAddress()[B", callerFrame);
		if(exc != 0L) return exc;
		exc = callerFrame->pop();
		addrInf = globalObjectStack->getObjectInfo(exc);
		if(!addrInf) return newException("java/lang/NullPointerException", callerFrame);
		field = addrInf->getField("<size>");
		if(!field) return newException("java/lang/VirtualMachineError", callerFrame);
		ipSize = field->getLong();
		field = addrInf->getField("<content>");
		if(!field) return newException("java/lang/VirtualMachineError", callerFrame);
		ipAddr = (unsigned long *)field->getGeneric();
	}
	else {
		ipSize = 4;
		ipAddr = &ipAny;
	}

	if(ipSize < 4) return newException("java/io/IOException", callerFrame);
	D(
		unsigned char *addrHelp = (char *)ipAddr;
		kprintf("Binding to IP: %ld.%ld.%ld.%ld\n", (int)addrHelp[0], (int)addrHelp[1], (int)addrHelp[2], (int)addrHelp[3]);
	)

	objInf->addField("<sockaddrbind>", "G");
	field = objInf->getField("<sockaddrbind>");
	struct sockaddr_in *addr = new sockaddr_in;
	if(!addr) return newException("java/lang/OutOfMemoryError", callerFrame);
	if(field) field->setGeneric((char *)addr);
	field = objInf->getField("native_fd");
	if(!field) return newException("java/lang/VirtualMachineError", callerFrame);

	bzero(addr, sizeof(struct sockaddr_in));
	addr->sin_family = AF_INET;
	addr->sin_port   = htons((int)port);
	addr->sin_addr.s_addr = *ipAddr;

	D( kprintf("Now sending request (port: %ld)\n", (int)port) );
	void *checker = sendMessage(MESSAGE_TYPE_BSDSOCKETBIND, socketid, (char *)addr);
	if(checker) {
		unsigned char *help = (unsigned char *)ipAddr;
		D( kprintf("Socket successfully bound to %ld.%ld.%ld.%ld port %ld\n", (int)help[0], (int)help[1], (int)help[2], (int)help[3], (int)port) );
		return 0L;
	}
	else
		D( kprintf("Error !!!\n") );
	return newException("java/net/SocketException", callerFrame);

}

unsigned long JNETPlainSocketImpl::j_close(Frame *callerFrame) {
	unsigned long me = callerFrame->pop();
	ObjectInfo *objInf = globalObjectStack->getObjectInfo(me);
	if(!objInf) return newException("java/lang/NullPointerException", callerFrame);
	ObjectField *field = objInf->getField("native_fd");
	if(!field) return newException("java/lang/VirtualMachineError", callerFrame);
	void *result = sendMessage(MESSAGE_TYPE_BSDCLOSESOCKET, field->getLong(), NULL);
	D( kprintf("Successfully closed socket %ld\n", (int)field->getLong()) );
	return 0L;
}

unsigned long JNETPlainSocketImpl::j_connectLI(Frame *callerFrame) {
	unsigned long port = callerFrame->pop();
	unsigned long addrRef = callerFrame->pop();
	unsigned long me = callerFrame->pop();
	ObjectInfo *objInf = globalObjectStack->getObjectInfo(me);
	ObjectInfo *addrInf= globalObjectStack->getObjectInfo(addrRef);
	if(!addrInf || !objInf) return newException("java/lang/NullPointerException", callerFrame);

	// Obtain IP Address first!
	Java *addrCl = addrInf->getClassHandler();
	if(!addrCl) return newException("java/lang/VirtualMachineError", callerFrame);
	callerFrame->push(addrRef);
	unsigned long exc = addrCl->runMethod("getAddress()[B", callerFrame);
	if(exc != 0L) return exc;
	exc = callerFrame->pop();
	addrInf = globalObjectStack->getObjectInfo(exc);
	if(!addrInf) return newException("java/lang/NullPointerException", callerFrame);
	ObjectField *field = addrInf->getField("<size>");
	if(!field) return newException("java/lang/VirtualMachineError", callerFrame);
	unsigned long ipSize = field->getLong();
	field = addrInf->getField("<content>");
	if(!field) return newException("java/lang/VirtualMachineError", callerFrame);
	unsigned long *ipAddr = (unsigned long *)field->getGeneric();

	if(ipSize < 4) return newException("java/io/IOException", callerFrame);
	objInf->addField("<sockaddr>", "G");
	field = objInf->getField("<sockaddr>");
	struct sockaddr_in *addr = new sockaddr_in;
	if(!addr) return newException("java/lang/OutOfMemoryError", callerFrame);
	if(field) field->setGeneric((char *)addr);
	field = objInf->getField("native_fd");
	if(!field) return newException("java/lang/VirtualMachineError", callerFrame);

	bzero(addr, sizeof(struct sockaddr_in));
	addr->sin_family = AF_INET;
	addr->sin_port   = htons((int)port);
	addr->sin_addr.s_addr = *ipAddr;

	void *checker = sendMessage(MESSAGE_TYPE_BSDSOCKETCONNECT, field->getLong(), (char *)addr);
	if(checker) {
		unsigned char *help = (unsigned char *)ipAddr;
		D( kprintf("Socket successfully connected to %ld.%ld.%ld.%ld port %ld\n", (int)help[0], (int)help[1], (int)help[2], (int)help[3], (int)port) );
		return 0L;
	}
	return newException("java/net/SocketException", callerFrame);
}

unsigned long JNETPlainSocketImpl::j_createZ(Frame *callerFrame) {
	unsigned long flag = callerFrame->pop();
	unsigned long me = callerFrame->pop();
	ObjectInfo *objInf = globalObjectStack->getObjectInfo(me);
	if(!objInf) return newException("java/lang/NullPointerException", callerFrame);
	ObjectField *field = objInf->getField("native_fd");
	if(!field) return newException("java/io/IOException", callerFrame);

	unsigned long *result = (unsigned long *)sendMessage(MESSAGE_TYPE_BSDOPENSOCKET, flag?MESSAGE_SOCKET_TYPE_TCP:MESSAGE_SOCKET_TYPE_UDP, NULL);

	if(result) {
		field->setLong(*result);
		D( kprintf("Socket opened: %ld\n", (int)*result) );
		delete result;
	}
	else return newException("java/io/IOException", callerFrame);

	return 0L;
}

unsigned long JNETPlainSocketImpl::j_listenI(Frame *callerFrame) {
	unsigned long queueLen = callerFrame->pop();
	unsigned long me = callerFrame->pop();

	// get Socket-ID and array-pointer
	ObjectInfo *objInf = globalObjectStack->getObjectInfo(me);
	if(!objInf) return newException("java/lang/NullPointerException", callerFrame);
	ObjectField *field = objInf->getField("native_fd");
	if(!field) return newException("java/lang/VirtualMachineError", callerFrame);
	unsigned long socketid = field->getLong();

	void *result = sendMessage(MESSAGE_TYPE_BSDSOCKETLISTEN, socketid, NULL, queueLen);
	if(result)
		return 0L;
	else
		return newException("java/io/IOException", callerFrame);
}

unsigned long JNETPlainSocketImpl::j_readABII(Frame *callerFrame) {
	unsigned long length = callerFrame->pop();
	unsigned long offset = callerFrame->pop();
	unsigned long arrRef = callerFrame->pop();
	unsigned long me = callerFrame->pop();

	// get Socket-ID and array-pointer
	ObjectInfo *objInf = globalObjectStack->getObjectInfo(me);
	ObjectInfo *arrInf = globalObjectStack->getObjectInfo(arrRef);
	if(!objInf || !arrInf) return newException("java/lang/NullPointerException", callerFrame);
	ObjectField *field = objInf->getField("native_fd");
	if(!field) return newException("java/lang/VirtualMachineError", callerFrame);
	unsigned long socketid = field->getLong();
	field = arrInf->getField("<size>");
	if(!field) return newException("java/lang/VirtualMachineError", callerFrame);
	unsigned long arrSize = field->getLong();
	field = arrInf->getField("<content>");
	if(!field) return newException("java/lang/VirtualMachineError", callerFrame);
	unsigned char *content = (unsigned char *)field->getGeneric();

	// now check boundaries!
	if((offset >= arrSize) || ((offset+length) > arrSize)) return newException("java/lang/ArrayIndexOutOfBoundsException", callerFrame);

	// Everything seems fine, so read bytes:

	unsigned long *result = (unsigned long *)sendMessage(MESSAGE_TYPE_BSDSOCKETREAD, socketid, &content[offset], length);
	if(result) {
		D( kprintf("Successfully received %ld bytes through socket %ld\n", (int)*result, (int)socketid) );
		if(*result == 0)
			callerFrame->push(-1L);
		else
			callerFrame->push(*result);
		delete result
	}
	else return newException("java/io/IOException", callerFrame);
	return 0L;
}

unsigned long JNETPlainSocketImpl::j_writeABII(Frame *callerFrame) {
	unsigned long length = callerFrame->pop();
	unsigned long offset = callerFrame->pop();
	unsigned long arrRef = callerFrame->pop();
	unsigned long me = callerFrame->pop();

	// get Socket-ID and array-pointer
	ObjectInfo *objInf = globalObjectStack->getObjectInfo(me);
	ObjectInfo *arrInf = globalObjectStack->getObjectInfo(arrRef);
	if(!objInf || !arrInf) return newException("java/lang/NullPointerException", callerFrame);
	ObjectField *field = objInf->getField("native_fd");
	if(!field) return newException("java/lang/VirtualMachineError", callerFrame);
	unsigned long socketid = field->getLong();
	field = arrInf->getField("<size>");
	if(!field) return newException("java/lang/VirtualMachineError", callerFrame);
	unsigned long arrSize = field->getLong();
	field = arrInf->getField("<content>");
	if(!field) return newException("java/lang/VirtualMachineError", callerFrame);
	unsigned char *content = (unsigned char *)field->getGeneric();

	// now check boundaries!
	if((offset >= arrSize) || ((offset+length) > arrSize)) return newException("java/lang/ArrayIndexOutOfBoundsException", callerFrame);

	// Everything seems fine, so read bytes:

	unsigned long *result = (unsigned long *)sendMessage(MESSAGE_TYPE_BSDSOCKETWRITE, socketid, &content[offset], length);
	if(result) {
		D( kprintf("Successfully sent %ld bytes through socket %ld\n", (int)length, (int)socketid) );
	}
	else return newException("java/io/IOException", callerFrame);
	return 0L;
}

unsigned long JNETPlainSocketImpl::j_setOptionIL(Frame *callerFrame) {
	unsigned long objRef = callerFrame->pop();
	unsigned long optID  = callerFrame->pop();
	unsigned long me = callerFrame->pop();
	// COME BACK !!!!
	return 0L;
}

unsigned long JNETPlainSocketImpl::j_getOptionI(Frame *callerFrame) {
	unsigned long optID = callerFrame->pop();
	unsigned long me = callerFrame->pop();
	// COME BACK !!!!
	callerFrame->push(0xFF000000L);
	return 0L;
}
