/*
 * java_net.cpp
 *
 * This implements the native methods of the
 * Java-Package java.net.*
 * Some of the more frequently used classes will
 * actually be COMPLETELY natively coded **
 *
 * Author: Peter Werno
 * Version: 1.0
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <clib/exec_protos.h>
#include <clib/alib_protos.h>
#include <clib/dos_protos.h>
#include <dos/dostags.h>

#include <clib/socket_protos.h>

#include <netdb.h>
//#include <netinet/in.h>
#include <sys/filio.h>

//#include <unistd.h>
//#include <sys/socket.h>
//#include <arpa/inet.h>

#include "java_lang.h"
#include "java_net.h"
#include "JavaStream.h"
#include "monitor.h"

int lockThreadSocketBase(unsigned long threadHashRef) {
	Library *sockbase = NULL;
	ObjectInfo *objInf = globalObjectStack->getObjectInfo(threadHashRef);
	if(!objInf) return 0;
	ObjectField *field = objInf->getField("<socketbase>");
	if(field) {
		// Obtain Lock
		ObtainSemaphore(SocketBaseLock);

		// Swap socketbase - variable
		sockbase = (Library *)field->getGeneric();
		field->setGeneric((char *)SocketBase);
		SocketBase = sockbase;
		return 1;
	}
	return 0;
}

int unlockThreadSocketBase(unsigned long threadHashRef) {
	Library *sockbase = NULL;
	ObjectInfo *objInf = globalObjectStack->getObjectInfo(threadHashRef);
	if(!objInf) return 0;
	ObjectField *field = objInf->getField("<socketbase>");
	if(field) {
		// Swap back socketbase - variable
		sockbase = (Library *)field->getGeneric();
		field->setGeneric((char *)SocketBase);
		SocketBase = sockbase;

		// Release Lock
		ReleaseSemaphore(SocketBaseLock);
		return 1;
	}
	return 0;
}



/*
 * JJJJJ  AAA  V   V  AAA  N   N EEEEE TTTTT L      OOO   AAA  DDDD  EEEEE RRRR
 *     J A   A V   V A   A NN  N E       T   L     O   O A   A D   D E     R   R
 *     J AAAAA V   V AAAAA N N N EEE     T   L     O   O AAAAA D   D EEE   RRRR
 * J   J A   A  V V  A   A N  NN E       T   L     O   O A   A D   D E     R   R
 *  JJJ  A   A   V   A   A N   N EEEEE   T   LLLLL  OOO  A   A DDDD  EEEEE R   R
 */
//<

JavaNetLoader::JavaNetLoader() {
	// Dont't do nothing
}

JavaNetLoader::~JavaNetLoader() {
	// Don't do nothing
}

int JavaNetLoader::handleClass(char *className) {
#ifdef JDEBUG
	if(debug) {
		Forbid();
		printf("Requesting class: %s\n", className);
		Permit();
	}
#endif
	if(!strcmp(className, "java/net/DatagramPacket")) return 1;
	if(!strcmp(className, "java/net/InetAddress")) return 1;
	if(!strcmp(className, "java/net/InetAddressImpl")) return 1;
	if(!strcmp(className, "java/net/PlainDatagramSocketImpl")) return 1;
	if(!strcmp(className, "java/net/PlainSocketImpl")) return 1;
	if(!strcmp(className, "java/net/SocketInputStream")) return 1;
	if(!strcmp(className, "java/net/SocketOutputStream")) return 1;
	return 0;
}

Java *JavaNetLoader::loadClass(char *className) {
#ifdef JDEBUG
	if(debug) {
		Forbid();
		printf("Requesting Class From NET Package: %s\n", className);
		Permit();
	}
#endif
	if(!strcmp(className, "java/net/DatagramPacket")) return new JNETDatagramPacket();
	if(!strcmp(className, "java/net/InetAddress")) return new JNETInetAddress();
	if(!strcmp(className, "java/net/InetAddressImpl")) return new JNETInetAddressImpl();
	if(!strcmp(className, "java/net/PlainDatagramSocketImpl")) return new JNETPlainDatagramSocketImpl();
	if(!strcmp(className, "java/net/PlainSocketImpl")) return new JNETPlainSocketImpl();
	if(!strcmp(className, "java/net/SocketInputStream")) return new JNETSocketInputStream();
	if(!strcmp(className, "java/net/SocketOutputStream")) return new JNETSocketOutputStream();
	return NULL;
}

//>
/*
 * JJJJJ N   N EEEEE TTTTT DDDD   AAA  TTTTT  AAA   GGGG RRRR   AAA  M   M PPPP   AAA   CCCC K   K EEEEE TTTTT
 *     J NN  N E       T   D   D A   A   T   A   A G     R   R A   A MM MM P   P A   A C     K  K  E       T
 *     J N N N EEE     T   D   D AAAAA   T   AAAAA G GGG RRRR  AAAAA M M M PPPP  AAAAA C     KKK   EEE     T
 * J   J N  NN E       T   D   D A   A   T   A   A G   G R   R A   A M   M P     A   A C     K  K  E       T
 *  JJJ  N   N EEEEE   T   DDDD  A   A   T   A   A  GGGG R   R A   A M   M P     A   A  CCCC K   K EEEEE   T
 */
//<

JNETDatagramPacket::JNETDatagramPacket() {
	JavaStream *myStream = new JavaFileStream("java/net/DatagramPacket.class");
	load(myStream);
	delete myStream;
}

JNETDatagramPacket::~JNETDatagramPacket() {
	// Do nothing ?!
}

unsigned long JNETDatagramPacket::runMethod(char *methodName, Frame *callerFrame) {
	if((status & JAVA_STATUS_INITIALIZED)==0) initialize();
#ifdef JDEBUG
	if(debug) {
		Forbid();
		printf("Running DatagramPacket::%s\n", methodName);
		Permit();
	}
#endif
	if(!strcmp(methodName, "init()V")) return j_init(callerFrame);
	return Java::runMethod(methodName, callerFrame);
}

/* j_init
 *
 * ATTENTION, THIS IS NOT THE CONSTRUCTOR!!!
 * It is a native static method but its use is
 * unknown so far.
 */

unsigned long JNETDatagramPacket::j_init(Frame *callerFrame) {
	return 0L;
}

//>
/*
 * JJJJJ N   N EEEEE TTTTT III N   N EEEEE TTTTT  AAA  DDDD  DDDD  RRRR  EEEEE  SSSS  SSSS
 *     J NN  N E       T    I  NN  N E       T   A   A D   D D   D R   R E     S     S
 *     J N N N EEE     T    I  N N N EEE     T   AAAAA D   D D   D RRRR  EEE    SSS   SSS
 * J   J N  NN E       T    I  N  NN E       T   A   A D   D D   D R   R E         S     S
 *  JJJ  N   N EEEEE   T   III N   N EEEEE   T   A   A DDDD  DDDD  R   R EEEEE SSSS  SSSS
 */
//<

JNETInetAddress::JNETInetAddress() {
	JavaStream *myStream = new JavaFileStream("java/net/InetAddress.class");
	load(myStream);
	delete myStream;
}

JNETInetAddress::~JNETInetAddress() {
	// Do nothing ?!
}

unsigned long JNETInetAddress::runMethod(char *methodName, Frame *callerFrame) {
	if((status & JAVA_STATUS_INITIALIZED)==0) initialize();
#ifdef JDEBUG
	if(debug) {
		Forbid();
		printf("Running InetAddress::%s\n", methodName);
		Permit();
	}
#endif
	if(!strcmp(methodName, "<init>(Ljava/lang/String;[B)V")) return j_initLAB(callerFrame);
	if(!strcmp(methodName, "<clinit>()V")) return j_clinit(callerFrame);
	if(!strcmp(methodName, "init()V")) return j_init(callerFrame);
	if(!strcmp(methodName, "isMulticastAddress()Z")) return j_isMulticastAddress(callerFrame);
	if(!strcmp(methodName, "getHostName()Ljava/lang/String;")) return j_getHostName(callerFrame);
	if(!strcmp(methodName, "getHostName(Z)Ljava/lang/String;")) return j_getHostNameZ(callerFrame);
	if(!strcmp(methodName, "getAddress()[B")) return j_getAddress(callerFrame);
	if(!strcmp(methodName, "getHostAddress()Ljava/lang/String;")) return j_getHostAddress(callerFrame);
	if(!strcmp(methodName, "hashCode()I")) return j_hashCode(callerFrame);
	if(!strcmp(methodName, "equals(Ljava/lang/Object;)Z")) return j_equalsL(callerFrame);
	if(!strcmp(methodName, "toString()Ljava/lang/String;")) return j_toString(callerFrame);
	if(!strcmp(methodName, "cacheAddress(Ljava/lang/String;Ljava/lang/Object;)V")) return j_cacheAddressLL(callerFrame);
	if(!strcmp(methodName, "cacheAddress(Ljava/lang/String;Ljava/lang/Object;J)V")) return j_cacheAddressLLJ(callerFrame);
	if(!strcmp(methodName, "getCachedAddress(Ljava/lang/String;)Ljava/lang/Object;")) return j_getCachedAddressL(callerFrame);
	if(!strcmp(methodName, "getByName(Ljava/lang/String;)Ljava/net/InetAddress;")) return j_getByNameL(callerFrame);
	if(!strcmp(methodName, "getAllByName(Ljava/lang/String;)[Ljava/net/InetAddress;")) return j_getAllByNameL(callerFrame);
	if(!strcmp(methodName, "getAllByName0(Ljava/lang/String;)[Ljava/net/InetAddress;")) return j_getAllByName0L(callerFrame);
	if(!strcmp(methodName, "getAllByName0(Ljava/lang/String;Z)[Ljava/net/InetAddress;")) return j_getAllByName0LZ(callerFrame);
	if(!strcmp(methodName, "getAddressFromNameService(Ljava/lang/String;)Ljava/lang/Object;")) return j_getAddressFromNameServiceL(callerFrame);
	if(!strcmp(methodName, "checkLookupTable(Ljava/lang/String;)Ljava/lang/Object;")) return j_checkLookupTableL(callerFrame);
	if(!strcmp(methodName, "updateLookupTable(Ljava/lang/String;)V")) return j_updateLookupTableL(callerFrame);
	if(!strcmp(methodName, "getLocalHost()Ljava/net/InetAddress;")) return j_getLocalHost(callerFrame);
	return Java::runMethod(methodName, callerFrame);
}

int JNETInetAddress::isIPAddress(char *hostName) {
	int pointCount = 0;
	char lastOne = '.';
	while(*hostName) {
		if(*hostName == '.') pointCount++;
		else if((*hostName < '0') || (*hostName > '9')) return 0;
		lastOne = *hostName;
		hostName++;
	}

	if((pointCount == 3) && (lastOne != '.')) return 1;
	return 0L;
}

void JNETInetAddress::getIPAddress(char *hostName, char *ipAddr) {
	int ipPos = 0;
	int i=0;
	for(i=0; i<4; ipAddr[i++] = 0);
	while(*hostName) {
		if(*hostName == '.') ipPos++;
		else {
			ipAddr[ipPos] *= 10;
			ipAddr[ipPos] += (*hostName - '0');
		}
		hostName++;
	}
}

/* j_initLAB
 *
 * Initialize this object
 */

unsigned long JNETInetAddress::j_initLAB(Frame *callerFrame) {
	unsigned long arrRef = callerFrame->pop();
	unsigned long strRef = callerFrame->pop();
	unsigned long me = callerFrame->pop();
	ObjectInfo *objInf = globalObjectStack->getObjectInfo(me);
	ObjectInfo *arrInf = globalObjectStack->getObjectInfo(arrRef);
	if(objInf && arrInf) {
		objInf->addField("<hostAddr>", "[B");
		ObjectField *field = objInf->getField("hostName");
		if(field) field->setLong(strRef);
		field = objInf->getField("<hostAddr>");
		if(field) field->setLong(arrRef);
		field = objInf->getField("family");
		if(field) field->setLong(0L);
		field = objInf->getField("address");
		if(field) {
			unsigned long intAddress = 0L;
			unsigned long arrSize = 0L;
			unsigned char *arrContent = NULL;
			ObjectField *arrField = arrInf->getField("<size>");
			if(arrField) arrSize = arrField->getLong();
			arrField = arrInf->getField("<content>");
			if(arrField) arrContent = (unsigned char *)arrField->getGeneric();

			if(arrContent && (arrSize >= 4)) {
				intAddress = (((unsigned long)arrContent[0]) << 24) + (((unsigned long)arrContent[1]) << 16) + (((unsigned long)arrContent[2]) << 8) + ((unsigned long)arrContent[3]);
			}

			field->setLong(intAddress);
		}
		return 0L;
	}
	else
		return newException("java/lang/NullPointerException", callerFrame);
}

/* j_init
 *
 * ATTENTION, THIS IS NOT THE CONSTRUCTOR!!!
 * It is a native static method but its use is
 * unknown so far.
 */

unsigned long JNETInetAddress::j_init(Frame *callerFrame) {
	ObjectInfo *objInf = globalObjectStack->getObjectInfo(classHashRef);
	if(objInf) {
		ObjectField *field = objInf->getField("impl");
		if(field) {
			Java *implCl = globalClassStack->getClass("java/net/InetAddressImpl");
			if(implCl) {
				unsigned long implRef = implCl->instantiate();
				callerFrame->push(implRef);
				implCl->runMethod("<init>()V", callerFrame);
				field->setLong(implRef);
			}
		}
	}
	return 0L;
}

/* j_clinit
 *
 * Initialize the CLASS
 */

unsigned long JNETInetAddress::j_clinit(Frame *callerFrame) {
	ObjectInfo *objInf = globalObjectStack->getObjectInfo(classHashRef);
	if(objInf) {
		// Do nothing now !!!
		return 0L;
	}
	else
		return newException("java/lang/NullPointerException", callerFrame);
}

/* j_isMulticastAddress
 *
 * returns true if this address is a multicast-one
 */

unsigned long JNETInetAddress::j_isMulticastAddress(Frame *callerFrame) {
	unsigned long me = callerFrame->pop();
	callerFrame->push(0L);	// COME BACK !!!!
	return 0L;
}

/* j_getHostName
 *
 * Returns the host-name
 */

unsigned long JNETInetAddress::j_getHostName(Frame *callerFrame) {
	unsigned long me = callerFrame->pop();
	ObjectInfo *objInf = globalObjectStack->getObjectInfo(me);
	if(objInf) {
		ObjectField *field = objInf->getField("hostName");
		if(field)
			callerFrame->push(field->getLong());
		else
			callerFrame->push(0xFF000000L);
		return 0L;
	}
	else
		return newException("java/lang/NullPointerException", callerFrame);
}

/* j_getHostNameZ
 *
 * Returns the host-name
 */

unsigned long JNETInetAddress::j_getHostNameZ(Frame *callerFrame) {
	unsigned long boolVal = callerFrame->pop();
	return j_getHostName(callerFrame);
}

/* j_getAddress
 *
 * Returns the address as an array of bytes
 */

unsigned long JNETInetAddress::j_getAddress(Frame *callerFrame) {
	unsigned long me = callerFrame->pop();
	ObjectInfo *objInf = globalObjectStack->getObjectInfo(me);
	if(objInf) {
		ObjectField *field = objInf->getField("<hostAddr>");
		if(field)
			callerFrame->push(field->getLong());
		else
			callerFrame->push(0xFF000000L);
		return 0L;
	}
	else
		return newException("java/lang/NullPointerException", callerFrame);
}

/* j_getHostAddress
 *
 * Returns the IP-Address as a String!
 */

unsigned long JNETInetAddress::j_getHostAddress(Frame *callerFrame) {
	unsigned long me = callerFrame->pop();
	ObjectInfo *objInf = globalObjectStack->getObjectInfo(me);
	JString *strCl = (JString *)globalClassStack->getClass("java/lang/String");
	if(objInf && strCl) {
		unsigned long intAddr = 0L;
		ObjectField *field = objInf->getField("address");
		if(field) intAddr = field->getLong();

		char *helper = new char[16];
		if(helper) {
			unsigned char p1 = (intAddr & 0xFF000000L) >> 24;
			unsigned char p2 = (intAddr & 0x00FF0000L) >> 16;
			unsigned char p3 = (intAddr & 0x0000FF00L) >> 8;
			unsigned char p4 = (intAddr & 0x000000FFL);
			Forbid();
			sprintf(helper, "%i.%i.%i.%i", (int)p1, (int)p2, (int)p3, (int)p4);
#ifdef JDEBUG
			if(debug) printf("Result: %s\n", helper);
#endif
			Permit();

			unsigned long strRef = strCl->instantiate();
			strCl->initStringFromCString(strRef, helper);
			delete[] helper;

			callerFrame->push(strRef);
			return 0L;
		}
		else
			return newException("java/lang/NullPointerException", callerFrame);
	}
	else
		return newException("java/lang/NullPointerException", callerFrame);
}

/* j_hashCode
 *
 * Return itself ...
 */

unsigned long JNETInetAddress::j_hashCode(Frame *callerFrame) {
	return 0L;
}

/* j_equalsL
 *
 * Compares this object with another object
 */

unsigned long JNETInetAddress::j_equalsL(Frame *callerFrame) {
	unsigned long othRef = callerFrame->pop();
	unsigned long me = callerFrame->pop();
	ObjectInfo *objInf = globalObjectStack->getObjectInfo(me);
	ObjectInfo *othInf = globalObjectStack->getObjectInfo(othRef);
	if(objInf && othInf) {
		Java *othCl = othInf->getClassHandler();
		if(othCl) {
			if(othCl->checkCast("java/net/InetAddress")) {
				callerFrame->push(othRef);
				unsigned long exc = othCl->runMethod("getAddress()[B", callerFrame);
				if(exc != 0L) return exc;

				exc = callerFrame->pop();
				ObjectInfo *arrInf = globalObjectStack->getObjectInfo(exc);
				if(arrInf) {
					unsigned long arrSize = 0L;
					unsigned char *arrContent = NULL;
					unsigned long othIP = 0L;
					unsigned long ownIP = 0L;
					ObjectField *field = arrInf->getField("<size>");
					if(field) arrSize = field->getLong();
					field = arrInf->getField("<content>");
					if(field) arrContent = (unsigned char *)field->getGeneric();
					field = objInf->getField("<hostAddr>");
					if(field) ownIP = field->getLong();

					if(arrContent && (arrSize >= 4)) {
						othIP = (((unsigned long)arrContent[0])<<24) + (((unsigned long)arrContent[1])<<16) + (((unsigned long)arrContent[2])<<8) + ((unsigned long)arrContent[3]);

						if(ownIP == othIP)
							callerFrame->push(1L);
						else
							callerFrame->push(0L);
						return 0L;
					}
					else
						return newException("java/lang/NullPointerException", callerFrame);
				}
				else
					return newException("java/lang/NullPointerException", callerFrame);
			}
			else
				return newException("java/lang/ClassCastException", callerFrame);
		}
		else
			return newException("java/lang/NullPointerException", callerFrame);
	}
	else
		return newException("java/lang/NullPointerException", callerFrame);
}

/* j_toString
 *
 * Returns the address as a string like this:
 * hostname/ip.ad.dr.ess
 */

unsigned long JNETInetAddress::j_toString(Frame *callerFrame) {
	unsigned long me = callerFrame->pop();
	ObjectInfo *objInf = globalObjectStack->getObjectInfo(me);
	Java *stbCl = globalClassStack->getClass("java/lang/StringBuffer");
	if(objInf && stbCl) {
		Java *ownCl = objInf->getClassHandler();
		if(!ownCl) return newException("java/lang/NullPointerException", callerFrame);

		unsigned long stbRef = stbCl->instantiate();
		callerFrame->push(me);
		unsigned long exc = ownCl->runMethod("getHostName()Ljava/lang/String;", callerFrame);
		if(exc != 0L) return exc;
		exc = callerFrame->pop();
		callerFrame->push(stbRef);
		callerFrame->push(exc);

		exc = stbCl->runMethod("<init>(Ljava/lang/String;)V", callerFrame);
		if(exc != 0L) return exc;

		callerFrame->push(stbRef);
		callerFrame->push('/');
		exc = stbCl->runMethod("append(C)Ljava/lang/StringBuffer;", callerFrame);
		if(exc != 0L) return exc;
		callerFrame->pop();

		callerFrame->push(me);
		exc = ownCl->runMethod("getHostAddress()Ljava/lang/String;", callerFrame);
		if(exc != 0L) return exc;
		exc = callerFrame->pop();

		callerFrame->push(stbRef);
		callerFrame->push(exc);
		exc = stbCl->runMethod("append(Ljava/lang/String;)Ljava/lang/StringBuffer;", callerFrame);
		if(exc != 0L) return exc;

		return stbCl->runMethod("toString()Ljava/lang/String;", callerFrame);
	}
	else
		return newException("java/lang/NullPointerException", callerFrame);
}

/* j_cacheAddressLL
 *
 * if necessary, COME BACK !!!!
 */

unsigned long JNETInetAddress::j_cacheAddressLL(Frame *callerFrame) {
	unsigned long objRef = callerFrame->pop();
	unsigned long strRef = callerFrame->pop();

	return 0L;
}

/* j_cacheAddressLLJ
 *
 * no idea ... COME BACK !!!!
 */

unsigned long JNETInetAddress::j_cacheAddressLLJ(Frame *callerFrame) {
	unsigned long loVal = callerFrame->pop();
	unsigned long hiVal = callerFrame->pop();
	unsigned long objRef = callerFrame->pop();
	unsigned long strRef = callerFrame->pop();

	return 0L;
}

/* j_getCachedAddressL
 *
 * no idea ... COME BACK !!!!
 */

unsigned long JNETInetAddress::j_getCachedAddressL(Frame *callerFrame) {
	unsigned long strRef = callerFrame->pop();

	return 0L;
}

/* j_getByNameL
 *
 * Single initializer ...
 * This will create a new InetAddress object with
 * the string taken as host....
 */

extern Library *SocketBase;

unsigned long JNETInetAddress::j_getByNameL(Frame *callerFrame) {
	unsigned long strRef = callerFrame->pop();
	int i = 0;

	JArray *arrCl = (JArray *)globalClassStack->getClass("java/lang/reflect/Array");
	ObjectInfo *strInf = globalObjectStack->getObjectInfo(strRef);
	if(!strInf || !arrCl) return newException("java/lang/NullPointerException", callerFrame);

	unsigned long arrRef = arrCl->create(JAVA_ARRAY_BYTE, 4);
	ObjectInfo *arrInf = globalObjectStack->getObjectInfo(arrRef);
	if(!arrInf) return newException("java/lang/NullPointerException", callerFrame);

	unsigned long length = 0L;
	unsigned short *content = NULL;
	char *cString = NULL;
	ObjectField *field = strInf->getField("<length>");
	if(field) length = field->getLong();
	field = strInf->getField("<content>");
	if(field) content = (unsigned short *)field->getGeneric();
	if(!content) return newException("java/lang/NullPointerException", callerFrame);
	cString = new char[length+1];
	if(!cString) return newException("java/lang/OutOfMemoryError", callerFrame);
	for(i=0; i<length; i++) cString[i] = (char)content[i];
	cString[length] = 0x00;
	unsigned char *ipAddr = new unsigned char[4];
	if(!ipAddr) { delete[] cString; return newException("java/lang/OutOfMemoryError", callerFrame); }

	if(isIPAddress(cString)) {
		getIPAddress(cString, (char *)ipAddr);
	}
	else {
		if(lockThreadSocketBase(callerFrame->getThreadHash())) {
			struct hostent *host = gethostbyname(cString);
			if(host) {
				for(i=0; i<4; i++) ipAddr[i] = host->h_addr[i];
			}
			unlockThreadSocketBase(callerFrame->getThreadHash());
		}
	}
	delete[] cString;

	field = arrInf->getField("<size>");
	if(field) field->setLong(4);
	field = arrInf->getField("<content>");
	if(field) field->setGeneric((char *)ipAddr);

	unsigned long ownRef = instantiate();
	callerFrame->push(ownRef);
	callerFrame->push(strRef);
	callerFrame->push(arrRef);
	unsigned long exc = j_initLAB(callerFrame);
	if(exc != 0L) return exc;

	callerFrame->push(ownRef);
	return 0L;
}

/* j_getAllByNameL
 *
 * COME BACK !!!!
 */

unsigned long JNETInetAddress::j_getAllByNameL(Frame *callerFrame) {
	unsigned long strRef = callerFrame->pop();

	callerFrame->push(0xFF000000L);
	return 0L;
}

/* j_getAllByName0L
 *
 * COME BACK !!!!
 */

unsigned long JNETInetAddress::j_getAllByName0L(Frame *callerFrame) {
	unsigned long strRef = callerFrame->pop();

	callerFrame->push(0xFF000000L);
	return 0L;
}

/* j_getAllByName0LZ
 *
 * COME BACK !!!!
 */

unsigned long JNETInetAddress::j_getAllByName0LZ(Frame *callerFrame) {
	unsigned long boolVal = callerFrame->pop();
	unsigned long strRef = callerFrame->pop();

	callerFrame->push(0xFF000000L);
	return 0L;
}

/* j_getAddressFromNameServiceL
 *
 * COME BACK !!!!
 */

unsigned long JNETInetAddress::j_getAddressFromNameServiceL(Frame *callerFrame) {
	unsigned long strRef = callerFrame->pop();

	callerFrame->push(0xFF000000L);
	return 0L;
}

/* j_checkLookupTableL
 *
 * COME BACK !!!!
 */

unsigned long JNETInetAddress::j_checkLookupTableL(Frame *callerFrame) {
	unsigned long strRef = callerFrame->pop();

	callerFrame->push(0xFF000000L);
	return 0L;
}

/* j_updateLookupTableL
 *
 * COME BACK !!!!
 */

unsigned long JNETInetAddress::j_updateLookupTableL(Frame *callerFrame) {
	unsigned long strRef = callerFrame->pop();

	return 0L;
}

/* j_getLocalHost
 *
 * Returns the Local Host
 */

unsigned long JNETInetAddress::j_getLocalHost(Frame *callerFrame) {
	JString *strCl = (JString *)globalClassStack->getClass("java/lang/String");
	if(!strCl) return newException("java/lang/NullPointerException", callerFrame);

	unsigned long strRef = strCl->instantiate();
	strCl->initStringFromCString(strRef, "127.0.0.1");

	callerFrame->push(strRef);
	return j_getByNameL(callerFrame);
}

//>
/*
 * JJJJJ N   N EEEEE TTTTT III N   N EEEEE TTTTT  AAA  DDDD  DDDD  RRRR  EEEEE  SSSS  SSSS III M   M PPPP  L
 *     J NN  N E       T    I  NN  N E       T   A   A D   D D   D R   R E     S     S      I  MM MM P   P L
 *     J N N N EEE     T    I  N N N EEE     T   AAAAA D   D D   D RRRR  EEE    SSS   SSS   I  M M M PPPP  L
 * J   J N  NN E       T    I  N  NN E       T   A   A D   D D   D R   R E         S     S  I  M   M P     L
 *  JJJ  N   N EEEEE   T   III N   N EEEEE   T   A   A DDDD  DDDD  R   R EEEEE SSSS  SSSS  III M   M P     LLLLL
 */
//<

JNETInetAddressImpl::JNETInetAddressImpl() {
	JavaStream *myStream = new JavaFileStream("java/net/InetAddressImpl.class");
	load(myStream);
	delete myStream;
}

JNETInetAddressImpl::~JNETInetAddressImpl() {
	// Do nothing ?!
}

unsigned long JNETInetAddressImpl::runMethod(char *methodName, Frame *callerFrame) {
	if((status & JAVA_STATUS_INITIALIZED)==0) initialize();
#ifdef JDEBUG
	if(debug) {
		Forbid();
		printf("Running InetAddressImpl::%s\n", methodName);
		Permit();
	}
#endif
	if(!strcmp(methodName, "getLocalHostName()Ljava/lang/String;")) return j_getLocalHostName(callerFrame);
	if(!strcmp(methodName, "makeAnyLocalAddress(Ljava/net/InetAddress;)V")) return j_makeAnyLocalAddressL(callerFrame);
	if(!strcmp(methodName, "lookupAllHostAddr(Ljava/lang/String;)[[B")) return j_lookupAllHostAddrL(callerFrame);
	if(!strcmp(methodName, "getHostByAddr(I)Ljava/lang/String;")) return j_getHostByAddrI(callerFrame);
	if(!strcmp(methodName, "getInetFamily()I")) return j_getInetFamily(callerFrame);
	return Java::runMethod(methodName, callerFrame);
}

/* j_getLocalHostName
 *
 * This should probably return the localhost-name
 * COME BACK !!!! later to change this to the
 * "external" IP Address
 */

unsigned long JNETInetAddressImpl::j_getLocalHostName(Frame *callerFrame) {
	unsigned long me = callerFrame->pop();
	JString *strCl = (JString *)globalClassStack->getClass("java/lang/String");
	if(strCl) {
		unsigned long strRef = strCl->instantiate();
		strCl->initStringFromCString(strRef, "127.0.0.1");
		callerFrame->push(strRef);
		return 0L;
	}
	else
		return newException("java/lang/NullPointerException", callerFrame);
}

/* j_makeAnyLocalAddressL
 *
 * NO IDEA what this should be good for!
 */

unsigned long JNETInetAddressImpl::j_makeAnyLocalAddressL(Frame *callerFrame) {
	unsigned long inetRef = callerFrame->pop();
	unsigned long me = callerFrame->pop();
	Forbid();
	printf("Got here !!!!\n");
	Permit();

	ObjectInfo *inetInf = globalObjectStack->getObjectInfo(inetRef);
	if(!inetInf) return newException("java/lang/NullPointerException", callerFrame);
	Java *clInet = inetInf->getClassHandler();
	if(!clInet) return newException("java/lang/NullPointerException", callerFrame);
	unsigned long classHash = clInet->getClassObject();

	ObjectInfo *clInf = globalObjectStack->getObjectInfo(classHash);
	if(!clInf) return newException("java/lang/NullPointerException", callerFrame);

	Forbid();
	printf("Got here 2 !!!!\n");
	Permit();

	// COME BACK !!!!

	return 0L;
}

/* j_lookupAllHostAddrL
 *
 * again, NO IDEA what this should be good for!
 */

unsigned long JNETInetAddressImpl::j_lookupAllHostAddrL(Frame *callerFrame) {
	unsigned long strRef = callerFrame->pop();
	unsigned long me = callerFrame->pop();

	// COME BACK !!!!

	callerFrame->push(0xFF000000L);
	return 0L;
}

/* j_getHostByAddrI
 *
 * Return the host-name
 * Eventually, COME BACK !!!! to change the IP-
 * Address to a real NAME
 */

unsigned long JNETInetAddressImpl::j_getHostByAddrI(Frame *callerFrame) {
	unsigned long inetAddr = callerFrame->pop();
	unsigned long me = callerFrame->pop();

	Java *sbfCl = globalClassStack->getClass("java/lang/StringBuffer");
	if(sbfCl) {
		unsigned long sbfRef = sbfCl->instantiate();
		callerFrame->push(sbfRef);
		unsigned long exc = sbfCl->runMethod("<init>()V", callerFrame);
		if(exc != 0L) return exc;
		callerFrame->push(sbfRef);
		callerFrame->push((inetAddr & 0xFF000000L) >> 24);
		exc = sbfCl->runMethod("append(I)Ljava/lang/StringBuffer;", callerFrame);
		if(exc != 0L) return exc;
		callerFrame->push('.');
		exc = sbfCl->runMethod("append(C)Ljava/lang/StringBuffer;", callerFrame);
		if(exc != 0L) return exc;
		callerFrame->push((inetAddr & 0x00FF0000L) >> 16);
		exc = sbfCl->runMethod("append(I)Ljava/lang/StringBuffer;", callerFrame);
		if(exc != 0L) return exc;
		callerFrame->push('.');
		exc = sbfCl->runMethod("append(C)Ljava/lang/StringBuffer;", callerFrame);
		if(exc != 0L) return exc;
		callerFrame->push((inetAddr & 0x0000FF00L) >> 8);
		exc = sbfCl->runMethod("append(I)Ljava/lang/StringBuffer;", callerFrame);
		if(exc != 0L) return exc;
		callerFrame->push('.');
		exc = sbfCl->runMethod("append(C)Ljava/lang/StringBuffer;", callerFrame);
		if(exc != 0L) return exc;
		callerFrame->push(inetAddr & 0x000000FFL);
		exc = sbfCl->runMethod("append(I)Ljava/lang/StringBuffer;", callerFrame);
		if(exc != 0L) return exc;
		exc = sbfCl->runMethod("toString()Ljava/lang/String;", callerFrame);
		if(exc != 0L) return exc;
		return 0L;
	}
	return newException("java/lang/NullPointerException", callerFrame);
}

/* j_getInetFamily
 *
 * and once more: NO IDEA !!!
 */

unsigned long JNETInetAddressImpl::j_getInetFamily(Frame *callerFrame) {
	unsigned long me = callerFrame->pop();
	callerFrame->push(1L);	// COME BACK !!!!
	return 0L;
}

//>
/*
 * JJJJJ N   N EEEEE TTTTT PPPP  L      AAA  III N   N DDDD   AAA  TTTTT  AAA   GGGG RRRR   AAA  M   M  SSSS  OOO   CCCC K   K EEEEE TTTTT III M   M PPPP  L
 *     J NN  N E       T   P   P L     A   A  I  NN  N D   D A   A   T   A   A G     R   R A   A MM MM S     O   O C     K  K  E       T    I  MM MM P   P L
 *     J N N N EEE     T   PPPP  L     AAAAA  I  N N N D   D AAAAA   T   AAAAA G GGG RRRR  AAAAA M M M  SSS  O   O C     KKK   EEE     T    I  M M M PPPP  L
 * J   J N  NN E       T   P     L     A   A  I  N  NN D   D A   A   T   A   A G   G R   R A   A M   M     S O   O C     K  K  E       T    I  M   M P     L
 *  JJJ  N   N EEEEE   T   P     LLLLL A   A III N   N DDDD  A   A   T   A   A  GGGG R   R A   A M   M SSSS   OOO   CCCC K   K EEEEE   T   III M   M P     LLLLL
 */
//<

JNETPlainDatagramSocketImpl::JNETPlainDatagramSocketImpl() {
	JavaStream *myStream = new JavaFileStream("java/net/PlainDatagramSocketImpl.class");
	load(myStream);
	delete myStream;
}

JNETPlainDatagramSocketImpl::~JNETPlainDatagramSocketImpl() {
	// Do nothing ?!
}

unsigned long JNETPlainDatagramSocketImpl::runMethod(char *methodName, Frame *callerFrame) {
	if((status & JAVA_STATUS_INITIALIZED) == 0) initialize();
#ifdef JDEBUG
	if(debug) {
		Forbid();
		printf("Running PlainDatagramSocketImpl::%s\n", methodName);
		Permit();
	}
#endif
	if(!strcmp(methodName, "bind(ILjava/net/InetAddress;)V")) return j_bindIL(callerFrame);
	if(!strcmp(methodName, "send(Ljava/net/DatagramPacket;)V")) return j_sendL(callerFrame);
	if(!strcmp(methodName, "peek(Ljava/net/InetAddress;)I")) return j_peekL(callerFrame);
	if(!strcmp(methodName, "receive(Ljava/net/DatagramPacket;)V")) return j_receiveL(callerFrame);
	if(!strcmp(methodName, "setTimeToLive(I)V")) return j_setTimeToLiveI(callerFrame);
	if(!strcmp(methodName, "getTimeToLive()I")) return j_getTimeToLive(callerFrame);
	if(!strcmp(methodName, "setTTL(B)V")) return j_setTTLB(callerFrame);
	if(!strcmp(methodName, "getTTL()B")) return j_getTTL(callerFrame);
	if(!strcmp(methodName, "join(Ljava/net/InetAddress;)V")) return j_joinL(callerFrame);
	if(!strcmp(methodName, "leave(Ljava/net/InetAddress;)V")) return j_leaveL(callerFrame);
	if(!strcmp(methodName, "datagramSocketCreate()V")) return j_datagramSocketCreate(callerFrame);
	if(!strcmp(methodName, "datagramSocketClose()V")) return j_datagramSocketClose(callerFrame);
	if(!strcmp(methodName, "socketSetOption(ILjava/lang/Object;)V")) return j_socketSetOptionIL(callerFrame);
	if(!strcmp(methodName, "socketGetOption(I)I")) return j_socketGetOptionI(callerFrame);
	if(!strcmp(methodName, "init()V")) return j_init(callerFrame);
	return Java::runMethod(methodName, callerFrame);
}

/* j_bindIL
 *
 * Binds a datagram socket to a local port and address
 */

unsigned long JNETPlainDatagramSocketImpl::j_bindIL(Frame *callerFrame) {
	unsigned long inaRef = callerFrame->pop();
	unsigned long port   = callerFrame->pop();
	unsigned long me = callerFrame->pop();

	return newException("java/net/SocketException", callerFrame);
}

/* j_sendL
 *
 * Sends a datagram packet
 */

unsigned long JNETPlainDatagramSocketImpl::j_sendL(Frame *callerFrame) {
	unsigned long packRef = callerFrame->pop();
	unsigned long me = callerFrame->pop();

	return newException("java/net/SocketException", callerFrame);
}

/* j_peekL
 *
 * Peek at the packet to see who it is from
 */

unsigned long JNETPlainDatagramSocketImpl::j_peekL(Frame *callerFrame) {
	unsigned long inaRef = callerFrame->pop();
	unsigned long me = callerFrame->pop();

	return newException("java/net/SocketException", callerFrame);
}

/* j_receiveL
 *
 * Receive the datagram packet
 */

unsigned long JNETPlainDatagramSocketImpl::j_receiveL(Frame *callerFrame) {
	unsigned long packRef = callerFrame->pop();
	unsigned long me = callerFrame->pop();

	return newException("java/net/SocketException", callerFrame);
}

/* j_setTimeToLiveI
 *
 * Set the TTL (time-to-live) option
 */

unsigned long JNETPlainDatagramSocketImpl::j_setTimeToLiveI(Frame *callerFrame) {
	unsigned long ttl = callerFrame->pop();
	unsigned long me = callerFrame->pop();

	return newException("java/net/SocketException", callerFrame);
}

/* j_getTimeToLive
 *
 * Get the TTL option
 */

unsigned long JNETPlainDatagramSocketImpl::j_getTimeToLive(Frame *callerFrame) {
	unsigned long me = callerFrame->pop();

	return newException("java/net/SocketException", callerFrame);
}

/* j_setTTLB
 *
 * twice ???
 */

unsigned long JNETPlainDatagramSocketImpl::j_setTTLB(Frame *callerFrame) {
	unsigned long ttl = callerFrame->pop();
	unsigned long me = callerFrame->pop();

	return newException("java/net/SocketException", callerFrame);
}

/* j_getTTL
 *
 * twice ???
 */

unsigned long JNETPlainDatagramSocketImpl::j_getTTL(Frame *callerFrame) {
	unsigned long me = callerFrame->pop();

	return newException("java/net/SocketException", callerFrame);
}

/* j_joinL
 *
 * Join the multicast group
 */

unsigned long JNETPlainDatagramSocketImpl::j_joinL(Frame *callerFrame) {
	unsigned long inaRef = callerFrame->pop();
	unsigned long me = callerFrame->pop();

	return newException("java/net/SocketException", callerFrame);
}

/* j_leaveL
 *
 * Leave the multicast group
 */

unsigned long JNETPlainDatagramSocketImpl::j_leaveL(Frame *callerFrame) {
	unsigned long inaRef = callerFrame->pop();
	unsigned long me = callerFrame->pop();

	return newException("java/net/SocketException", callerFrame);
}

/* j_datagramSocketCreate
 *
 * hmmm. create the socket or something??
 */

unsigned long JNETPlainDatagramSocketImpl::j_datagramSocketCreate(Frame *callerFrame) {
	unsigned long me = callerFrame->pop();

	return newException("java/net/SocketException", callerFrame);
}

/* j_datagramSocketClose
 *
 * close the socket again ?!?!
 */

unsigned long JNETPlainDatagramSocketImpl::j_datagramSocketClose(Frame *callerFrame) {
	unsigned long me = callerFrame->pop();

	return newException("java/net/SocketException", callerFrame);
}

/* j_socketSetOptionIL
 *
 * Set some option
 */

unsigned long JNETPlainDatagramSocketImpl::j_socketSetOptionIL(Frame *callerFrame) {
	unsigned long objRef = callerFrame->pop();
	unsigned long val = callerFrame->pop();
	unsigned long me = callerFrame->pop();

	return newException("java/net/SocketException", callerFrame);
}

/* j_socketGetOptionI
 *
 * Retrieve some option
 */

unsigned long JNETPlainDatagramSocketImpl::j_socketGetOptionI(Frame *callerFrame) {
	unsigned long val = callerFrame->pop();
	unsigned long me = callerFrame->pop();

	return newException("java/net/SocketException", callerFrame);
}

/* j_init
 *
 * Initialize something ... NOT THE CONSTRUCTOR !!!
 */

unsigned long JNETPlainDatagramSocketImpl::j_init(Frame *callerFrame) {
	return newException("java/net/SocketException", callerFrame);
}

//>
/*
 * JJJJJ N   N EEEEE TTTTT PPPP  L      AAA  III N   N  SSSS  OOO   CCCC K   K EEEEE TTTTT III M   M PPPP  L
 *     J NN  N E       T   P   P L     A   A  I  NN  N S     O   O C     K  K  E       T    I  MM MM P   P L
 *     J N N N EEE     T   PPPP  L     AAAAA  I  N N N  SSS  O   O C     KKK   EEE     T    I  M M M PPPP  L
 * J   J N  NN E       T   P     L     A   A  I  N  NN     S O   O C     K  K  E       T    I  M   M P     L
 *  JJJ  N   N EEEEE   T   P     LLLLL A   A III N   N SSSS   OOO   CCCC K   K EEEEE   T   III M   M P     LLLLL
 */
//<

JNETPlainSocketImpl::JNETPlainSocketImpl() {
	JavaStream *myStream = new JavaFileStream("java/net/PlainSocketImpl.class");
	load(myStream);
	delete myStream;
}

JNETPlainSocketImpl::~JNETPlainSocketImpl() {
	// Do nothing ?!
}

unsigned long JNETPlainSocketImpl::runMethod(char *methodName, Frame *callerFrame) {
	if((status & JAVA_STATUS_INITIALIZED) == 0) initialize();
#ifdef JDEBUG
	if(debug) {
		Forbid();
		printf("Running PlainSocketImpl::%s\n", methodName);
		Permit();
	}
#endif
	if(!strcmp(methodName, "socketCreate(Z)V")) return j_socketCreateZ(callerFrame);
	if(!strcmp(methodName, "socketConnect(Ljava/net/InetAddress;I)V")) return j_socketConnectLI(callerFrame);
	if(!strcmp(methodName, "socketBind(Ljava/net/InetAddress;I)V")) return j_socketBindLI(callerFrame);
	if(!strcmp(methodName, "socketListen(I)V")) return j_socketListenI(callerFrame);
	if(!strcmp(methodName, "socketAccept(Ljava/net/SocketImpl;)V")) return j_socketAcceptL(callerFrame);
	if(!strcmp(methodName, "socketAvailable()I")) return j_socketAvailable(callerFrame);
	if(!strcmp(methodName, "socketClose(Z)V")) return j_socketCloseZ(callerFrame);
	if(!strcmp(methodName, "socketShutdown(I)V")) return j_socketShutdownI(callerFrame);
	if(!strcmp(methodName, "initProto()V")) return j_initProto(callerFrame);
	if(!strcmp(methodName, "socketSetOption(IZLjava/lang/Object;)V")) return j_socketSetOptionIZL(callerFrame);
	if(!strcmp(methodName, "socketGetOption(I)I")) return j_socketGetOptionI(callerFrame);
#ifdef JDEBUG
	if(debug) {
		Forbid();
		printf("This method is called from JAVA ...\n");
		Permit();
	}
#endif
	return Java::runMethod(methodName, callerFrame);
}

/* j_socketCreateZ
 *
 * Create a socket
 */

unsigned long JNETPlainSocketImpl::j_socketCreateZ(Frame *callerFrame) {
	unsigned long boolVal = callerFrame->pop();
	unsigned long me = callerFrame->pop();
	ObjectInfo *objInf = globalObjectStack->getObjectInfo(me);
	if(!objInf) return newException("java/lang/NullPointerException", callerFrame);
	objInf->addField("<socketid>", "I");
	ObjectField *field = objInf->getField("<socketid>");
	if(lockThreadSocketBase(callerFrame->getThreadHash())) {
		unsigned long socketnum = socket(PF_INET, SOCK_STREAM, 0);
		if(field) field->setLong(socketnum);
		unlockThreadSocketBase(callerFrame->getThreadHash());
		return 0L;
	}
	return newException("java/net/SocketException", callerFrame);
}

/* j_socketConnectLI
 *
 * Connect to server
 */

unsigned long JNETPlainSocketImpl::j_socketConnectLI(Frame *callerFrame) {
	unsigned long intVal = callerFrame->pop();
	unsigned long inaRef = callerFrame->pop();
	unsigned long me = callerFrame->pop();
	ObjectInfo *objInf = globalObjectStack->getObjectInfo(me);
	ObjectInfo *inaInf = globalObjectStack->getObjectInfo(inaRef);
	if(!objInf || !inaInf) return newException("java/lang/NullPointerException", callerFrame);
	ObjectField *field = objInf->getField("<socketid>");
	if(!field) return newException("java/lang/NullPointerException", callerFrame);
	unsigned long socketid = field->getLong();
	field = inaInf->getField("address");
	if(!field) return newException("java/lang/NullPointerException", callerFrame);
	unsigned long inetaddr = field->getLong();

	struct sockaddr_in *addr = new sockaddr_in;
	if(!addr) return newException("java/lang/OutOfMemoryError", callerFrame);
	objInf->addField("<sockaddr_in>", "G");
	field = objInf->getField("<sockaddr_in>");
	if(field) field->setGeneric((char *)addr);
	bzero(addr, sizeof(struct sockaddr_in));
	addr->sin_family = AF_INET;
	addr->sin_port   = htons(intVal);
	addr->sin_addr.s_addr = inetaddr;

	if(lockThreadSocketBase(callerFrame->getThreadHash())) {
		int result = connect((int)socketid, (struct sockaddr *)addr, (int)sizeof(struct sockaddr_in));
		unlockThreadSocketBase(callerFrame->getThreadHash());
		if(result != 0) return newException("java/net/SocketException", callerFrame);
		return 0L;
	}
	return newException("java/net/SocketException", callerFrame);
}

/* j_socketBindLI
 *
 * Bind socket
 */

unsigned long JNETPlainSocketImpl::j_socketBindLI(Frame *callerFrame) {
	unsigned long intVal = callerFrame->pop();
	unsigned long inaRef = callerFrame->pop();
	unsigned long me = callerFrame->pop();

	ObjectInfo *objInf = globalObjectStack->getObjectInfo(me);
	ObjectInfo *inaInf = globalObjectStack->getObjectInfo(inaRef);
	if(!objInf) return newException("java/lang/NullPointerException", callerFrame);
	ObjectField *field = objInf->getField("<socketid>");

	if(!field) return newException("java/net/SocketException", callerFrame);
	unsigned long socketid = field->getLong();

	struct sockaddr_in *addr = new struct sockaddr_in;
	if(!addr) return newException("java/lang/OutOfMemoryError", callerFrame);

	bzero(addr, sizeof(struct sockaddr_in));
	addr->sin_family = AF_INET;
	addr->sin_port   = htons(intVal);
	addr->sin_addr.s_addr = INADDR_ANY;

	objInf->addField("<sockaddr_in>", "G");
	field = objInf->getField("<sockaddr_in>");
	if(field) field->setGeneric((char *)addr);

	if(lockThreadSocketBase(callerFrame->getThreadHash())) {
		int result = bind((int)socketid, (struct sockaddr *)addr, (size_t)sizeof(struct sockaddr_in));
		unlockThreadSocketBase(callerFrame->getThreadHash());
		if(result) return newException("java/net/SocketException", callerFrame);
		return 0L;
	}
	return newException("java/net/SocketException", callerFrame);
}

/* j_socketListenI
 *
 * Listen on a port
 */

unsigned long JNETPlainSocketImpl::j_socketListenI(Frame *callerFrame) {
	unsigned long intVal = callerFrame->pop();
	unsigned long me = callerFrame->pop();
	ObjectInfo *objInf = globalObjectStack->getObjectInfo(me);
	if(!objInf) return newException("java/lang/NullPointerException", callerFrame);
	ObjectField *field = objInf->getField("<socketid>");
	if(!field) return newException("java/net/SocketException", callerFrame);
	unsigned long socketid = field->getLong();

	if(lockThreadSocketBase(callerFrame->getThreadHash())) {
		int result = listen((int)socketid, (int)intVal);
		unlockThreadSocketBase(callerFrame->getThreadHash());
		if(result) return newException("java/net/SocketException", callerFrame);
		return 0L;
	}
	return newException("java/net/SocketException", callerFrame);
}

/* j_socketAcceptL
 *
 * Accept a connection
 */

unsigned long JNETPlainSocketImpl::j_socketAcceptL(Frame *callerFrame) {
	unsigned long impRef = callerFrame->pop();
	unsigned long me = callerFrame->pop();
	ObjectInfo *objInf = globalObjectStack->getObjectInfo(me);
	ObjectInfo *impInf = globalObjectStack->getObjectInfo(impRef);
	if(!objInf || !impInf) return newException("java/lang/NullPointerException", callerFrame);
	ObjectField *field = objInf->getField("<socketid>");
	if(!field) return newException("java/net/SocketException", callerFrame);

	unsigned long socketid = field->getLong();
	struct sockaddr_in *cliAddr = new struct sockaddr_in;
	if(!cliAddr) return newException("java/lang/OutOfMemoryError", callerFrame);
	unsigned long cliSize = sizeof(struct sockaddr_in);

	impInf->addField("<sockaddr_in>", "G");
	impInf->addField("<socketid>", "I");

	field = impInf->getField("<sockaddr_in>");
	if(field) field->setGeneric((char *)cliAddr);
	field = impInf->getField("<socketid>");
	if(field) field->setLong(0L);

	if(lockThreadSocketBase(callerFrame->getThreadHash())) {
		signed long clientid = accept((int)socketid, (struct sockaddr *)cliAddr, (int *)&cliSize);
//		signed long clientid = LOC_accept(SocketBase, (int)socketid, (struct sockaddr *)cliAddr, (int *)&cliSize);
		unlockThreadSocketBase(callerFrame->getThreadHash());

		if(clientid < 0) return newException("java/net/SocketException", callerFrame);

		if(field)field->setLong(clientid);
		return 0L;
	}

	return newException("java/net/SocketException", callerFrame);
}

/* j_socketAvailable
 *
 * Returns the number of bytes that have arrived at this
 * Socket so far.
 */

unsigned long JNETPlainSocketImpl::j_socketAvailable(Frame *callerFrame) {
	unsigned long me = callerFrame->pop();
	ObjectInfo *objInf = globalObjectStack->getObjectInfo(me);
	if(!objInf) return newException("java/lang/NullPointerException", callerFrame);
	ObjectField *field = objInf->getField("<socketid>");
	if(!field) return newException("java/net/SocketException", callerFrame);

	unsigned long socketid = field->getLong();
	unsigned long retVal = 0L;

	if(lockThreadSocketBase(callerFrame->getThreadHash())) {
		int success = IoctlSocket(socketid, FIONREAD, (char *)&retVal);
		unlockThreadSocketBase(callerFrame->getThreadHash());
	}

	callerFrame->push(retVal);
	return 0L;
}

/* j_socketCloseZ
 *
 * Close the socket
 */

unsigned long JNETPlainSocketImpl::j_socketCloseZ(Frame *callerFrame) {
	unsigned long boolVal = callerFrame->pop();
	unsigned long me = callerFrame->pop();
	ObjectInfo *objInf = globalObjectStack->getObjectInfo(me);
	if(!objInf) return newException("java/lang/NullPointerException", callerFrame);
	ObjectField *field = objInf->getField("<socketid>");
	if(!field) return newException("java/net/SocketException", callerFrame);
	unsigned long socketid = field->getLong();

	CloseSocket((int)socketid);

	return 0L;
}

/* j_socketShutdownI
 *
 * Shut socket down ?!?!?!
 */

unsigned long JNETPlainSocketImpl::j_socketShutdownI(Frame *callerFrame) {
	unsigned long intVal = callerFrame->pop();
	unsigned long me = callerFrame->pop();

	return 0L;
//	return newException("java/net/SocketException", callerFrame);
}

/* j_initProto
 *
 * Initialize Protokoll ?!? (Maybe :-) )
 */

unsigned long JNETPlainSocketImpl::j_initProto(Frame *callerFrame) {
	return 0L;
//	return newException("java/net/SocketException", callerFrame);
}

/* j_socketSetOptionIZL
 *
 * Set a socket option
 */

unsigned long JNETPlainSocketImpl::j_socketSetOptionIZL(Frame *callerFrame) {
	unsigned long objRef = callerFrame->pop();
	unsigned long boolVal= callerFrame->pop();
	unsigned long intVal = callerFrame->pop();
	unsigned long me = callerFrame->pop();

	return 0L;
//	return newException("java/net/SocketException", callerFrame);
}

/* j_socketGetOptionI
 *
 * Get a Socket Option
 */

unsigned long JNETPlainSocketImpl::j_socketGetOptionI(Frame *callerFrame) {
	unsigned long intVal = callerFrame->pop();
	unsigned long me = callerFrame->pop();

	callerFrame->push(0L);
	return 0L;
//	return newException("java/net/SocketException", callerFrame);
}

//>
/*
 * JJJJJ N   N EEEEE TTTTT  SSSS  OOO   CCCC K   K EEEEE TTTTT III N   N PPPP  U   U TTTTT  SSSS TTTTT RRRR  EEEEE  AAA  M   M
 *     J NN  N E       T   S     O   O C     K  K  E       T    I  NN  N P   P U   U   T   S       T   R   R E     A   A MM MM
 *     J N N N EEE     T    SSS  O   O C     KKK   EEE     T    I  N N N PPPP  U   U   T    SSS    T   RRRR  EEE   AAAAA M M M
 * J   J N  NN E       T       S O   O C     K  K  E       T    I  N  NN P     U   U   T       S   T   R   R E     A   A M   M
 *  JJJ  N   N EEEEE   T   SSSS   OOO   CCCC K   K EEEEE   T   III N   N P      UUU    T   SSSS    T   R   R EEEEE A   A M   M
 */
//<

JNETSocketInputStream::JNETSocketInputStream() {
	JavaStream *myStream = new JavaFileStream("java/net/SocketInputStream.class");
	load(myStream);
	delete myStream;
}

JNETSocketInputStream::~JNETSocketInputStream() {
	// Do nothing ?!
}

unsigned long JNETSocketInputStream::runMethod(char *methodName, Frame *callerFrame) {
	if((status & JAVA_STATUS_INITIALIZED) == 0) initialize();
#ifdef JDEBUG
	if(debug) {
		Forbid();
		printf("Running SocketInputStream::%s\n", methodName);
		Permit();
	}
#endif
	if(!strcmp(methodName, "<init>(Ljava/net/PlainSocketImpl;)V")) return j_initL(callerFrame);
	if(!strcmp(methodName, "init()V")) return j_init(callerFrame);
	if(!strcmp(methodName, "socketRead([BII)I")) return j_socketReadABII(callerFrame);
	return Java::runMethod(methodName, callerFrame);
}

/* j_initL
 *
 * Initialize the Object
 */

unsigned long JNETSocketInputStream::j_initL(Frame *callerFrame) {
	unsigned long impRef = callerFrame->pop();
	unsigned long me     = callerFrame->pop();

	callerFrame->push(me);
	callerFrame->push(impRef);

	unsigned long exc = Java::runMethod("<init>(Ljava/net/PlainSocketImpl;)V", callerFrame);

	ObjectInfo *objInf = globalObjectStack->getObjectInfo(me);
	ObjectInfo *impInf = globalObjectStack->getObjectInfo(impRef);
	if(!objInf || !impRef) return exc;
	objInf->addField("<sockimpl>", "Ljava/lang/PlainSocketImpl;");
	objInf->addField("<socketid>", "I");
	ObjectField *field = objInf->getField("<sockimpl>");
	if(field) field->setLong(impRef);
	field = impInf->getField("<socketid>");
	unsigned long socketid = 0L;
	if(field) socketid = field->getLong();
	field = objInf->getField("<socketid>");
	if(field) field->setLong(socketid);

	return exc;
}

/* j_init
 *
 * ATTENTION, this is NOT the constructor of
 * the class !!!!
 */

unsigned long JNETSocketInputStream::j_init(Frame *callerFrame) {
	return 0L;
}

/* j_socketReadABII
 *
 * Reads bytes from a socket
 */

unsigned long JNETSocketInputStream::j_socketReadABII(Frame *callerFrame) {
	unsigned long intVal2 = callerFrame->pop();
	unsigned long intVal1 = callerFrame->pop();
	unsigned long arrRef  = callerFrame->pop();
	unsigned long me = callerFrame->pop();

	ObjectInfo *objInf = globalObjectStack->getObjectInfo(me);
	ObjectInfo *arrInf = globalObjectStack->getObjectInfo(arrRef);
	if(!objInf || !arrInf) return newException("java/lang/NullPointerException", callerFrame);
	ObjectField *field = objInf->getField("<socketid>");
	unsigned long socketid = 0L;
	if(field) socketid = field->getLong();
	unsigned long arrSize = 0L;
	unsigned char *arrContent = NULL;
	field = arrInf->getField("<size>");
	if(field) arrSize = field->getLong();
	field = arrInf->getField("<content>");
	if(field) arrContent = (unsigned char *)field->getGeneric();

	if((intVal1 + intVal2) > arrSize) return newException("java/lang/ArrayOutOfBoundsException", callerFrame);

	unsigned long bytesRead = 0L;
	if(lockThreadSocketBase(callerFrame->getThreadHash())) {
		bytesRead = recv((int)socketid, (void *)&arrContent[intVal1], (size_t)intVal2, (int)0);
		unlockThreadSocketBase(callerFrame->getThreadHash());
	}

	callerFrame->push(bytesRead);
	return 0L;
}

//>
/*
 * JJJJJ N   N EEEEE TTTTT  SSSS  OOO   CCCC K   K EEEEE TTTTT  OOO  U   U TTTTT PPPP  U   U TTTTT  SSSS TTTTT RRRR  EEEEE  AAA  M   M
 *     J NN  N E       T   S     O   O C     K  K  E       T   O   O U   U   T   P   P U   U   T   S       T   R   R E     A   A MM MM
 *     J N N N EEE     T    SSS  O   O C     KKK   EEE     T   O   O U   U   T   PPPP  U   U   T    SSS    T   RRRR  EEE   AAAAA M M M
 * J   J N  NN E       T       S O   O C     K  K  E       T   O   O U   U   T   P     U   U   T       S   T   R   R E     A   A M   M
 *  JJJ  N   N EEEEE   T   SSSS   OOO   CCCC K   K EEEEE   T    OOO   UUU    T   P      UUU    T   SSSS    T   R   R EEEEE A   A M   M
 */
//<

JNETSocketOutputStream::JNETSocketOutputStream() {
	JavaStream *myStream = new JavaFileStream("java/net/SocketOutputStream.class");
	load(myStream);
	delete myStream;
}

JNETSocketOutputStream::~JNETSocketOutputStream() {
	// Do nothing ?!
}

unsigned long JNETSocketOutputStream::runMethod(char *methodName, Frame *callerFrame) {
	if((status & JAVA_STATUS_INITIALIZED) == 0) initialize();
#ifdef JDEBUG
	if(debug) {
		Forbid();
		printf("Running SocketOutputStream::%s\n", methodName);
		Permit();
	}
#endif
	if(!strcmp(methodName, "<init>(Ljava/net/PlainSocketImpl;)V")) return j_initL(callerFrame);
	if(!strcmp(methodName, "init()V")) return j_init(callerFrame);
	if(!strcmp(methodName, "socketWrite(Ljava/io/FileDescriptor;[BII)V")) return j_socketWriteLABII(callerFrame);
	return Java::runMethod(methodName, callerFrame);
}

/* j_initL
 *
 * Initialize the object
 */

unsigned long JNETSocketOutputStream::j_initL(Frame *callerFrame) {
	unsigned long impRef = callerFrame->pop();
	unsigned long me     = callerFrame->pop();

	callerFrame->push(me);
	callerFrame->push(impRef);

	unsigned long exc = Java::runMethod("<init>(Ljava/net/PlainSocketImpl;)V", callerFrame);

	ObjectInfo *objInf = globalObjectStack->getObjectInfo(me);
	ObjectInfo *impInf = globalObjectStack->getObjectInfo(impRef);
	if(!objInf || !impRef) return exc;
	objInf->addField("<sockimpl>", "Ljava/lang/PlainSocketImpl;");
	objInf->addField("<socketid>", "I");
	ObjectField *field = objInf->getField("<sockimpl>");
	if(field) field->setLong(impRef);
	field = impInf->getField("<socketid>");
	unsigned long socketid = 0L;
	if(field) socketid = field->getLong();
	field = objInf->getField("<socketid>");
	if(field) field->setLong(socketid);

	return exc;
}

/* j_init
 *
 * ATTENTION, this is NOT the constructor of
 * the class !!!!
 */

unsigned long JNETSocketOutputStream::j_init(Frame *callerFrame) {
	return 0L;
}

/* j_socketWriteLABII
 *
 * Writes data to a Socket
 */

unsigned long JNETSocketOutputStream::j_socketWriteLABII(Frame *callerFrame) {
	unsigned long intVal2 = callerFrame->pop();
	unsigned long intVal1 = callerFrame->pop();
	unsigned long arrRef  = callerFrame->pop();
	unsigned long fdRef   = callerFrame->pop();
	unsigned long me      = callerFrame->pop();
	ObjectInfo *objInf = globalObjectStack->getObjectInfo(me);
	ObjectInfo *arrInf = globalObjectStack->getObjectInfo(arrRef);
	if(!objInf || !arrInf) return newException("java/lang/NullPointerException", callerFrame);
	ObjectField *field = objInf->getField("<socketid>");
	unsigned long socketid = 0L;
	if(field) socketid = field->getLong();
	unsigned long arrSize = 0L;
	unsigned char *arrContent = NULL;
	field = arrInf->getField("<size>");
	if(field) arrSize = field->getLong();
	field = arrInf->getField("<content>");
	if(field) arrContent = (unsigned char *)field->getGeneric();

	if((intVal1 + intVal2) > arrSize) return newException("java/lang/ArrayOutOfBoundsException", callerFrame);

	if(lockThreadSocketBase(callerFrame->getThreadHash())) {
		int result = send(socketid, &arrContent[intVal1], intVal2, 0);
		unlockThreadSocketBase(callerFrame->getThreadHash());
		if(result < 0) return newException("java/net/SocketException", callerFrame);
	}
	return 0L;
}

//>
