/*
 * File:    native/java/net/PlainSocketImpl.cpp
 * Project: JAmiga
 *
 * Copyright (C) 2003-2004 Peter Werno
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program; if not, write to the Free Software
 * Foundation, Inc., 59 Temple Place, Suite 330, Boston, MA  02111-1307  USA
 *
 * Peter Werno
 * Alpenroderstr. 26
 * 65936 Frankfurt
 * Germany
 *
 * info -at- jamiga -dot- org
 */

/*
 * Implementation of native methods of PlainSocketImpl class
 */

#ifdef USE_NET
#include "native/java/net/PlainSocketImpl.h"
#include "StringRepository.h"
#include "Stack.h"
#include "JAmiga.h"

#include <string.h>
#include <netinet/in.h>
#include <sys/socket.h>

#ifdef NET_DIRECT
#undef __AMIGA__
#endif

#ifndef __AMIGA__
#include <sys/types.h>
#include <sys/ioctl.h>
#endif

// Create a new instance of JPlainSocketImpl:

JPlainSocketImpl::JPlainSocketImpl() : Java() {
    load("java/net/PlainSocketImpl.class");

    ref_setOptionIL = globalStringRepository->addString("setOption(ILjava/lang/Object;)V");
    ref_getOptionI = globalStringRepository->addString("getOption(I)Ljava/lang/Object;");
    ref_createZ = globalStringRepository->addString("create(Z)V");
    ref_connectLI = globalStringRepository->addString("connect(Ljava/net/InetAddress;I)V");
    ref_bindLI = globalStringRepository->addString("bind(Ljava/net/InetAddress;I)V");
    ref_listenI = globalStringRepository->addString("listen(I)V");
    ref_acceptL = globalStringRepository->addString("accept(Ljava/net/SocketImpl;)V");
    ref_available = globalStringRepository->addString("available()I");
    ref_close = globalStringRepository->addString("close()V");
    ref_readABII = globalStringRepository->addString("read([BII)I");
    ref_writeABII = globalStringRepository->addString("write([BII)V");
    refNativeFD = globalStringRepository->addString("native_fd");
    refSockAddrIn = globalStringRepository->addString("<sockaddr_in>");
    refSize = globalStringRepository->addString("<size>");
    refContent = globalStringRepository->addString("<content>");
    ref_getAddress = globalStringRepository->addString("getAddress()[B");
}

// Remove JPlainSocketImpl from Memory

JPlainSocketImpl::~JPlainSocketImpl() {
    // Do nothing
}

// runMethod: filter any native method calls

unsigned long JPlainSocketImpl::runMethod(int methodNum, Frame *callerFrame) {
    if(!(status & JAVA_STATUS_INITIALIZED)) initialize();

    if(methodNum == ref_setOptionIL) return j_setOptionIL(callerFrame);
    if(methodNum == ref_getOptionI) return j_getOptionI(callerFrame);
    if(methodNum == ref_createZ) return j_createZ(callerFrame);
    if(methodNum == ref_connectLI) return j_connectLI(callerFrame);
    if(methodNum == ref_bindLI) return j_bindLI(callerFrame);
    if(methodNum == ref_listenI) return j_listenI(callerFrame);
    if(methodNum == ref_acceptL) return j_acceptL(callerFrame);
    if(methodNum == ref_available) return j_available(callerFrame);
    if(methodNum == ref_close) return j_close(callerFrame);
    if(methodNum == ref_readABII) return j_readABII(callerFrame);
    if(methodNum == ref_writeABII) return j_writeABII(callerFrame);
    return Java::runMethod(methodNum, callerFrame);
}

// j_setOptionIL: Network Operation

unsigned long JPlainSocketImpl::j_setOptionIL(Frame *callerFrame) {
    /*unsigned long objRef = */callerFrame->pop();
    /*unsigned long option = */callerFrame->pop();
    /*unsigned long me = */callerFrame->pop();

    // COME BACK !!!!
//    return newException("java/net/SocketException", callerFrame);
    return 0L;
}

// j_getOptionI: Network Operation

unsigned long JPlainSocketImpl::j_getOptionI(Frame *callerFrame) {
    /*unsigned long option = */callerFrame->pop();
    /*unsigned long me = */callerFrame->pop();

    // COME BACK !!!!
    callerFrame->push(JAVA_NULL);
    return 0L;
//    return newException("java/net/SocketException", callerFrame);
}

// j_createZ: Network Operation

unsigned long JPlainSocketImpl::j_createZ(Frame *callerFrame) {
    unsigned long stream = callerFrame->pop();
    unsigned long me = callerFrame->pop();
    ObjectInfo *objInf = globalObjectStack->getObjectInfo(me);
    if(!objInf) return newException("java/lang/NullPointerException", callerFrame);
    ObjectField *field = objInf->getField(refNativeFD);
    if(!field) return newException("java/lang/VirtualMachineError", callerFrame);

#ifdef __AMIGA__
    int sockType = MESSAGE_SOCKET_TYPE_UDP;
    if(stream) sockType = MESSAGE_SOCKET_TYPE_TCP;
    unsigned long *fd = (unsigned long *)sendMessage(MESSAGE_TYPE_BSDOPENSOCKET, sockType, NULL);
    if(!fd) return newException("java/io/IOException", callerFrame);

    field->setLong(*fd);
    delete fd;
#else
    int sockType = SOCK_DGRAM;
    if(stream) sockType = SOCK_STREAM;
    unsigned long fd = socket(PF_INET, sockType, 0);
    if(fd < 0) return newException("java/io/IOException", callerFrame);
    field->setLong(fd);
#endif
    return 0L;
}

// j_connectLI: Network Operation

unsigned long JPlainSocketImpl::j_connectLI(Frame *callerFrame) {
    unsigned long port = callerFrame->pop();
    unsigned long addrRef = callerFrame->pop();
    unsigned long me = callerFrame->pop();

    // Get Socket Information
    ObjectInfo *objInf = globalObjectStack->getObjectInfo(me);
    ObjectInfo *inaInf = globalObjectStack->getObjectInfo(addrRef);
    if(!objInf || !inaInf) return newException("java/lang/NullPointerException", callerFrame);
    ObjectField *field = objInf->getField(refNativeFD);
    if(!field) return newException("java/lang/NullPointerException", callerFrame);
    unsigned long socketid = field->getLong();

    // Get Address Information
    Java *inaCl = inaInf->getClassHandler();
    if(!inaCl) return newException("java/lang/NullPointerException", callerFrame);
    callerFrame->push(addrRef);
    unsigned long exc = inaCl->runMethod(ref_getAddress, callerFrame);
    if(exc != 0L) return exc;
    unsigned long arrRef = callerFrame->pop();
    ObjectInfo *arrInf = globalObjectStack->getObjectInfo(arrRef);
    if(!arrInf) return newException("java/lang/NullPointerException", callerFrame);
    field = arrInf->getField(refContent);
    if(!field) return newException("java/lang/NullPointerException", callerFrame);
    unsigned char *addrArrContent = (unsigned char *)field->getGeneric();
    unsigned long inetaddr = 0L;

    inetaddr = (((unsigned long)addrArrContent[0]) << 24) + (((unsigned long)addrArrContent[1]) << 16) + (((unsigned long)addrArrContent[2]) << 8) + ((unsigned long)addrArrContent[3]);

    // Now generate sockaddr and connect to it
    struct sockaddr_in *addr = new struct sockaddr_in;
    if(!addr) return newException("java/lang/OutOfMemoryError", callerFrame);
    field = objInf->addField(refSockAddrIn, "G");
    if(field) field->setGeneric((char *)addr);
    
    bzero(addr, sizeof(struct sockaddr_in));
    addr->sin_family = AF_INET;
    addr->sin_port   = htons(port);
    addr->sin_addr.s_addr = inetaddr;

#ifdef __AMIGA__
    void *checker = sendMessage(MESSAGE_TYPE_BSDSOCKETCONNECT, socketid, (char *)addr);
    if(!checker) return newException("java/io/IOException", callerFrame);
#else
    int result = connect(socketid, (sockaddr *)addr, sizeof(struct sockaddr_in));
    if(result != 0) return newException("java/io/IOException", callerFrame);
#endif
    return 0L;
}

// j_bindLI: Network Operation

unsigned long JPlainSocketImpl::j_bindLI(Frame *callerFrame) {
    unsigned long port = callerFrame->pop();
    unsigned long addrRef = callerFrame->pop();
    unsigned long me = callerFrame->pop();

    // Get Socket ID
    ObjectInfo *objInf = globalObjectStack->getObjectInfo(me);
    ObjectInfo *inaInf = globalObjectStack->getObjectInfo(addrRef);
    if(!objInf || !inaInf) return newException("java/lang/NullPointerException", callerFrame);
    ObjectField *field = objInf->getField(refNativeFD);
    if(!field) return newException("java/lang/NullPointerException", callerFrame);
    unsigned long socketid = field->getLong();

    // get IP Address:
    Java *inaCl = inaInf->getClassHandler();
    if(!inaCl) return newException("java/lang/NullPointerException", callerFrame);
    callerFrame->push(addrRef);
    unsigned long exc = inaCl->runMethod(ref_getAddress, callerFrame);
    if(exc != 0L) return exc;
    unsigned long arrRef = callerFrame->pop();
    ObjectInfo *arrInf = globalObjectStack->getObjectInfo(arrRef);
    if(!arrInf) return newException("java/lang/NullPointerException", callerFrame);
    field = arrInf->getField(refContent);
    if(!field) return newException("java/lang/NullPointerException", callerFrame);
    unsigned char *addrArrContent = (unsigned char *)field->getGeneric();
    unsigned long inetaddr = 0L;

    inetaddr = (((unsigned long)addrArrContent[0]) << 24) + (((unsigned long)addrArrContent[1]) << 16) + (((unsigned long)addrArrContent[2]) << 8) + ((unsigned long)addrArrContent[3]);

    struct sockaddr_in *addr = new struct sockaddr_in;
    if(!addr) return newException("java/lang/OutOfMemoryError", callerFrame);
    field = objInf->addField(refSockAddrIn, "G");
    if(field) field->setGeneric((char *)addr);

    bzero(addr, sizeof(struct sockaddr_in));
    addr->sin_family = AF_INET;
    addr->sin_port   = htons(port);
    addr->sin_addr.s_addr = inetaddr;

#ifdef __AMIGA__
    void *result = sendMessage(MESSAGE_TYPE_BSDSOCKETBIND, socketid, (char *)addr);
    if(!result) return newException("java/io/IOException", callerFrame);
#else
    int result = bind(socketid, (sockaddr *)addr, sizeof(struct sockaddr_in));
    if(result != 0) return newException("java/io/IOException", callerFrame);
#endif

    return 0L;
}

// j_listenI: Network Operation

unsigned long JPlainSocketImpl::j_listenI(Frame *callerFrame) {
    unsigned long queueLen = callerFrame->pop();
    unsigned long me = callerFrame->pop();

    // Get Socket ID
    ObjectInfo *objInf = globalObjectStack->getObjectInfo(me);
    if(!objInf) return newException("java/lang/NullPointerException", callerFrame);
    ObjectField *field = objInf->getField(refNativeFD);
    if(!field) return newException("java/lang/NullPointerException", callerFrame);
    unsigned long socketid = field->getLong();

#ifdef __AMIGA__
    void *result = sendMessage(MESSAGE_TYPE_BSDSOCKETLISTEN, socketid, NULL, queueLen);
    if(!result) return newException("java/io/IOException", callerFrame);
#else
    int result = listen(socketid, queueLen);
    if(result != 0) return newException("java/io/IOException", callerFrame);
#endif

    return 0L;
}

// j_acceptL: Network Operation

unsigned long JPlainSocketImpl::j_acceptL(Frame *callerFrame) {
    unsigned long implRef = callerFrame->pop();
    unsigned long me = callerFrame->pop();

    // Get Socket ID
    ObjectInfo *objInf = globalObjectStack->getObjectInfo(me);
    if(!objInf) return newException("java/lang/NullPointerException", callerFrame);
    ObjectField *field = objInf->getField(refNativeFD);
    if(!field) return newException("java/lang/NullPointerException", callerFrame);
    unsigned long socketid = field->getLong();

    // Get Implied field
    ObjectInfo *impInf = globalObjectStack->getObjectInfo(implRef);
    if(!impInf) return newException("java/lang/NullPointerException", callerFrame);
    field = impInf->getField(refNativeFD);
    if(!field) return newException("java/lang/NullPointerException", callerFrame);

#ifdef __AMIGA__
    unsigned long *result = (unsigned long *)sendMessage(MESSAGE_TYPE_BSDSOCKETACCEPT, socketid, NULL);

    if(!result) return newException("java/io/IOException", callerFrame);
    field->setLong(*result);
    delete result;
#else
    struct sockaddr_in *resultSock = new struct sockaddr_in;
    int addrLen = sizeof(struct sockaddr_in);
    int result = accept(socketid, (sockaddr *)resultSock, &addrLen);
    delete resultSock;
    if(result < 0) return newException("java/io/IOException", callerFrame);
    field->setLong(result);
#endif

    return 0L;
}

// j_available: Network Operation

unsigned long JPlainSocketImpl::j_available(Frame *callerFrame) {
    unsigned long me = callerFrame->pop();

    // Get Socket ID
    ObjectInfo *objInf = globalObjectStack->getObjectInfo(me);
    if(!objInf) return newException("java/lang/NullPointerException", callerFrame);
    ObjectField *field = objInf->getField(refNativeFD);
    if(!field) return newException("java/lang/NullPointerException", callerFrame);
    unsigned long socketid = field->getLong();

#ifdef __AMIGA__
    unsigned long *retVal = (unsigned long *)sendMessage(MESSAGE_TYPE_BSDSOCKETAVAIL, socketid, NULL);
    if(!retVal) return newException("java/io/IOException", callerFrame);

    callerFrame->push(*retVal);
    delete retVal;
#else
    int val = 0;
#ifndef NET_DIRECT
    int result = ioctl(socketid, FIONREAD, &val);
    if(result != 0) return newException("java/io/IOException", callerFrame);
#endif
    callerFrame->push(val);
#endif

    return 0L;
}

// j_close: Network Operation

unsigned long JPlainSocketImpl::j_close(Frame *callerFrame) {
    unsigned long me = callerFrame->pop();
    ObjectInfo *objInf = globalObjectStack->getObjectInfo(me);
    if(!objInf) return newException("java/lang/NullPointerException", callerFrame);
    ObjectField *field = objInf->getField(refNativeFD);
    if(!field) return newException("java/lang/VirtualMachineError", callerFrame);

#ifdef __AMIGA__
    void *retVal = sendMessage(MESSAGE_TYPE_BSDCLOSESOCKET, field->getLong(), NULL);
#else
#ifndef NET_DIRECT
    close(field->getLong());
#endif
#endif

    field->setLong(0xFFFFFFFFL);
    return 0L;
}

// j_readABII: Network Operation

unsigned long JPlainSocketImpl::j_readABII(Frame *callerFrame) {
    unsigned long len = callerFrame->pop();
    unsigned long offset = callerFrame->pop();
    unsigned long arrRef = callerFrame->pop();
    unsigned long me = callerFrame->pop();

    // Get Socket ID
    ObjectInfo *objInf = globalObjectStack->getObjectInfo(me);
    ObjectInfo *arrInf = globalObjectStack->getObjectInfo(arrRef);
    if(!objInf || !arrInf) return newException("java/lang/NullPointerException", callerFrame);
    ObjectField *field = objInf->getField(refNativeFD);
    if(!field) return newException("java/lang/NullPointerException", callerFrame);
    unsigned long socketid = field->getLong();

    // Get Array Info
    field = arrInf->getField(refSize);
    if(!field) return newException("java/lang/NullPointerException", callerFrame);
    unsigned long arrSize = field->getLong();
    field = arrInf->getField(refContent);
    if(!field) return newException("java/lang/NullPointerException", callerFrame);
    unsigned char *arrContent = (unsigned char *)field->getGeneric();

    if(offset + len > arrSize) return newException("java/lang/ArrayIndexOutOfBoundsException", callerFrame);

#ifdef __AMIGA__
	 unsigned long *result = (unsigned long *)sendMessage(MESSAGE_TYPE_BSDSOCKETREAD, socketid, (char *)&arrContent[offset], len);
    if(!result) return newException("java/io/IOException", callerFrame);

    if(*result == 0L) *result = -1L;
    callerFrame->push(*result);
    delete result;
#else
    int result = recv(socketid, &arrContent[offset], len, 0);
    if(result < 0) return newException("java/io/IOException", callerFrame);
    if(result == 0L) result = -1L;
    callerFrame->push(result);
#endif

    return 0L;
}

// j_writeABII: Network Operation

unsigned long JPlainSocketImpl::j_writeABII(Frame *callerFrame) {
    unsigned long len = callerFrame->pop();
    unsigned long offset = callerFrame->pop();
    unsigned long arrRef = callerFrame->pop();
    unsigned long me = callerFrame->pop();

    // Get Socket ID
    ObjectInfo *objInf = globalObjectStack->getObjectInfo(me);
    ObjectInfo *arrInf = globalObjectStack->getObjectInfo(arrRef);
    if(!objInf || !arrInf) return newException("java/lang/NullPointerException", callerFrame);
    ObjectField *field = objInf->getField(refNativeFD);
    if(!field) return newException("java/lang/NullPointerException", callerFrame);
    unsigned long socketid = field->getLong();

    // Get Array Info
    field = arrInf->getField(refSize);
    if(!field) return newException("java/lang/NullPointerException", callerFrame);
    unsigned long arrSize = field->getLong();
    field = arrInf->getField(refContent);
    if(!field) return newException("java/lang/NullPointerException", callerFrame);
    unsigned char *arrContent = (unsigned char *)field->getGeneric();

    if(offset + len > arrSize) return newException("java/lang/ArrayIndexOutOfBoundsException", callerFrame);

#ifdef __AMIGA__
	 void *result = sendMessage(MESSAGE_TYPE_BSDSOCKETWRITE, socketid, (char *)&arrContent[offset], len);

    if(!result) return newException("java/io/IOException", callerFrame);
#else
    int result = send(socketid, &arrContent[offset], len, 0);
    if(result < 0) return newException("java/io/IOException", callerFrame);
#endif
    return 0L;
}

#endif
