/*
 * File: InetAddress.cpp
 *
 * Implements the native methods of the class
 * java.net.InetAddress
 *
 * Version: 1.0
 * Author: Peter Werno
 */

#include "native/java/net/InetAddress.h"
#include "native/java/lang/reflect.h"
#include "JavaStream.h"
#include "monitor.h"

#include "java_lang.h"

#include <string.h>
#include <debug.h>

#include <netdb.h>

#ifdef DEBUG
#define D(x) x
#else
#define D(x)
#endif

JNETInetAddress::JNETInetAddress() {
	JavaStream *myStream = new JavaFileStream("java/net/InetAddress.class");
	load(myStream);
	delete myStream;
}

JNETInetAddress::~JNETInetAddress() {
	// Do nothing !!!
}

unsigned long JNETInetAddress::runMethod(char *methodName, Frame *callerFrame) {
	if(!(status & JAVA_STATUS_INITIALIZED)) initialize();
#ifdef JDEBUG
//	if(debug) {
		D( kprintf("Running JNETInetAddress::%s\n", methodName) );
//	}
#endif

	if(!strcmp(methodName, "getLocalHostName()Ljava/lang/String;")) return j_getLocalHostName(callerFrame);
	if(!strcmp(methodName, "lookupInaddrAny()[B")) return j_lookupInaddrAny(callerFrame);
	if(!strcmp(methodName, "getHostByAddr([B)Ljava/lang/String;")) return j_getHostByAddrAB(callerFrame);
	if(!strcmp(methodName, "getHostByName(Ljava/lang/String;)[[B")) return j_getHostByNameL(callerFrame);
	return Java::runMethod(methodName, callerFrame);
}

unsigned long JNETInetAddress::j_getLocalHostName(Frame *callerFrame) {
	// COME BACK !!!!
	JString *strCl = (JString *)globalClassStack->getClass("java/lang/String");
	unsigned long strRef = strCl->instantiate();
	strCl->initStringFromCString(strRef, "127.0.0.1");
	callerFrame->push(strRef);
	return 0L;
}

unsigned long JNETInetAddress::j_lookupInaddrAny(Frame *callerFrame) {
	// on Amiga implementation, ANY = 0x00000000
	JArray *arrCl = (JArray *)globalClassStack->getClass("java/lang/reflect/Array");
	unsigned long arrRef = arrCl->create(JAVA_ARRAY_BYTE, 4);
	ObjectInfo *objInf = globalObjectStack->getObjectInfo(arrRef);
	if(!objInf) return newException("java/net/UnknownHostException", callerFrame);
	ObjectField *field = objInf->getField("<content>");
	if(!field) return newException("java/lang/VirtualMachineError", callerFrame);
	unsigned char *ipAddr = (unsigned char *)field->getGeneric();

	for(int i=0; i<4; ipAddr[i++] = 0);

	callerFrame->push(arrRef);
	return 0L;
}

unsigned long JNETInetAddress::j_getHostByAddrAB(Frame *callerFrame) {
	// COME BACK !!!!
	unsigned long arrRef = callerFrame->pop();
	ObjectInfo *arrInf = globalObjectStack->getObjectInfo(arrRef);
	if(!arrInf) return newException("java/lang/NullPointerException", callerFrame);
	ObjectField *field = arrInf->getField("<size>");
	if(!field) return newException("java/lang/NullPointerException", callerFrame);
	unsigned long size = field->getLong();
	field = arrInf->getField("<content>");
	if(!field) return newException("java/lang/NullPointerException", callerFrame);
	unsigned char *ipAddr = (unsigned char *)field->getGeneric();
	JString *strCl = (JString *)globalClassStack->getClass("java/lang/String");

	char *result = new char[200];
	if(!result) return newException("java/lang/OutOfMemoryError", callerFrame);

	sprintf(result, "%i.%i.%i.%i", (int)ipAddr[0], (int)ipAddr[1], (int)ipAddr[2], (int)ipAddr[3]);

	unsigned long strRef = strCl->instantiate();
	strCl->initStringFromCString(strRef, result);

	callerFrame->push(strRef);
	return 0L;
}

unsigned long JNETInetAddress::j_getHostByNameL(Frame *callerFrame) {
	unsigned long strRef = callerFrame->pop();
	char *theStr = turnToCString(strRef);
	if(!theStr) return newException("java/lang/NullPointerException", callerFrame);
	JArray *arrCl = (JArray *)globalClassStack->getClass("java/lang/reflect/Array");
	if(!arrCl) return newException("java/lang/VirtualMachineError", callerFrame);

	struct hostent *host = (struct hostent *)sendMessage(MESSAGE_TYPE_BSDHOSTBYNAME, 0L, theStr);
	delete[] theStr;
	if(host) {
		unsigned long arrRef = arrCl->create(JAVA_ARRAY_REF, 1);
		ObjectInfo *arrInf = globalObjectStack->getObjectInfo(arrRef);
		if(!arrInf) return newException("java/lang/VirtualMachineError", callerFrame);
		ObjectField *field = arrInf->getField("<content>");
		if(!field) return newException("java/lang/VirtualMachineError", callerFrame);
		unsigned long *content = (unsigned long *)field->getGeneric();

		// Now generate sub-array:
		*content = arrCl->create(JAVA_ARRAY_BYTE, 4);

		arrInf = globalObjectStack->getObjectInfo(*content);
		if(!arrInf) return newException("java/lang/VirtualMachineError", callerFrame);
		field = arrInf->getField("<content>");
		if(!field) return newException("java/lang/VirtualMachineError", callerFrame);
		unsigned char *ipAddr = (unsigned char *)field->getGeneric();

		// Copy bytes to sub-array:
		for(int i=0; i<4; i++) ipAddr[i] = host->h_addr[i];

		callerFrame->push(arrRef);
	}
	else
		return newException("java/net/UnknownHostException", callerFrame);

	return 0L;
}