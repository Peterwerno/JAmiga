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

#include "java_lang.h"
#include "java_net.h"
#include "JavaStream.h"
#include "monitor.h"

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
	if(!strcmp(methodName, "init()V")) return j_init(callerFrame);
	return Java::runMethod(methodName, callerFrame);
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
//	if(debug) {
		Forbid();
		printf("Running PlainSocketImpl::%s\n", methodName);
		Permit();
//	}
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
	return Java::runMethod(methodName, callerFrame);
}

/* j_socketCreateZ
 *
 * Create a socket
 */

unsigned long JNETPlainSocketImpl::j_socketCreateZ(Frame *callerFrame) {
	unsigned long boolVal = callerFrame->pop();
	unsigned long me = callerFrame->pop();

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

	return newException("java/net/SocketException", callerFrame);
}

/* j_socketListenI
 *
 * Listen on a port
 */

unsigned long JNETPlainSocketImpl::j_socketListenI(Frame *callerFrame) {
	unsigned long port = callerFrame->pop();
	unsigned long me = callerFrame->pop();

	return newException("java/net/SocketException", callerFrame);
}

/* j_socketAcceptL
 *
 * Accept a connection
 */

unsigned long JNETPlainSocketImpl::j_socketAcceptL(Frame *callerFrame) {
	unsigned long impRef = callerFrame->pop();
	unsigned long me = callerFrame->pop();

	return newException("java/net/SocketException", callerFrame);
}

/* j_socketAvailable
 *
 * NO IDEA !!! ????
 */

unsigned long JNETPlainSocketImpl::j_socketAvailable(Frame *callerFrame) {
	unsigned long me = callerFrame->pop();

	return newException("java/net/SocketException", callerFrame);
}

/* j_socketCloseZ
 *
 * Close the socket
 */

unsigned long JNETPlainSocketImpl::j_socketCloseZ(Frame *callerFrame) {
	unsigned long boolVal = callerFrame->pop();
	unsigned long me = callerFrame->pop();

	return newException("java/net/SocketException", callerFrame);
}

/* j_socketShutdownI
 *
 * Shut socket down ?!?!?!
 */

unsigned long JNETPlainSocketImpl::j_socketShutdownI(Frame *callerFrame) {
	unsigned long intVal = callerFrame->pop();
	unsigned long me = callerFrame->pop();

	return newException("java/net/SocketException", callerFrame);
}

/* j_initProto
 *
 * Initialize Protokoll ?!? (Maybe :-) )
 */

unsigned long JNETPlainSocketImpl::j_initProto(Frame *callerFrame) {
	return newException("java/net/SocketException", callerFrame);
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

	return newException("java/net/SocketException", callerFrame);
}

/* j_socketGetOptionI
 *
 * Get a Socket Option
 */

unsigned long JNETPlainSocketImpl::j_socketGetOptionI(Frame *callerFrame) {
	unsigned long intVal = callerFrame->pop();
	unsigned long me = callerFrame->pop();

	return newException("java/net/SocketException", callerFrame);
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
//	if(debug) {
		Forbid();
		printf("Running SocketInputStream::%s\n", methodName);
		Permit();
//	}
#endif
	return newException("java/net/SocketException", callerFrame);
//	return Java::runMethod(methodName, callerFrame);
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
	JavaStream *myStream = new JavaFileStream("java/net/SocketInputStream.class");
	load(myStream);
	delete myStream;
}

JNETSocketOutputStream::~JNETSocketOutputStream() {
	// Do nothing ?!
}

unsigned long JNETSocketOutputStream::runMethod(char *methodName, Frame *callerFrame) {
	if((status & JAVA_STATUS_INITIALIZED) == 0) initialize();
#ifdef JDEBUG
//	if(debug) {
		Forbid();
		printf("Running SocketOutputStream::%s\n", methodName);
		Permit();
//	}
#endif
	return newException("java/net/SocketException", callerFrame);
//	return Java::runMethod(methodName, callerFrame);
}

//>
