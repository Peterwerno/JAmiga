/*
 * File:    native/java/net/PlainDatagramSocketImpl.cpp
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
 * Implementation of the native methods of the PlainDatagramSocketImpl class
 */

#ifdef USE_NET
#include "native/java/net/PlainDatagramSocketImpl.h"
#include "Stack.h"
#include "JAmiga.h"
#include "StringRepository.h"

#ifdef NET_DIRECT
#undef __AMIGA__
#endif

#include <string.h>
#include <netinet/in.h>
#include <sys/socket.h>

// Create a new Instance of JPlainDatagramSocketImpl

JPlainDatagramSocketImpl::JPlainDatagramSocketImpl() : Java() {
    load("java/net/PlainDatagramSocketImpl.class");

    ref_bindIL = globalStringRepository->addString("bind(ILjava/net/InetAddress;)V");
    ref_create = globalStringRepository->addString("create()V");
    ref_sendToLIABI = globalStringRepository->addString("sendTo(Ljava/net/InetAddress;I[BI)V");
    ref_receiveL = globalStringRepository->addString("receive(Ljava/net/DatagramPacket;)V");
    ref_setOptionIL = globalStringRepository->addString("setOption(ILjava/lang/Object;)V");
    ref_getOptionI = globalStringRepository->addString("getOption(I)Ljava/lang/Object;");
    ref_close = globalStringRepository->addString("close()V");
    ref_joinL = globalStringRepository->addString("join(Ljava/net/InetAddress;)V");
    ref_leaveL = globalStringRepository->addString("leave(Ljava/net/InetAddress;)V");

    refNativeFD = globalStringRepository->addString("native_fd");
    refSockAddrIn = globalStringRepository->addString("<sockaddr_in>");
    refSize = globalStringRepository->addString("<size>");
    refContent = globalStringRepository->addString("<content>");
    ref_getAddress = globalStringRepository->addString("getAddress()[B");
}

// Remove JPlainDatagramSocketImpl from memory

JPlainDatagramSocketImpl::~JPlainDatagramSocketImpl() {
    // Do nothing here !!
}

// runMethod: filter native Method Calls

unsigned long JPlainDatagramSocketImpl::runMethod(int methodNum, Frame *callerFrame) {
    if(!(status & JAVA_STATUS_INITIALIZED)) initialize();

    if(methodNum == ref_bindIL) return j_bindIL(callerFrame);
    if(methodNum == ref_create) return j_create(callerFrame);
    if(methodNum == ref_sendToLIABI) return j_sendToLIABI(callerFrame);
    if(methodNum == ref_receiveL) return j_receiveL(callerFrame);
    if(methodNum == ref_setOptionIL) return j_setOptionIL(callerFrame);
    if(methodNum == ref_getOptionI) return j_getOptionI(callerFrame);
    if(methodNum == ref_close) return j_close(callerFrame);
    if(methodNum == ref_joinL) return j_joinL(callerFrame);
    if(methodNum == ref_leaveL) return j_leaveL(callerFrame);
    return Java::runMethod(methodNum, callerFrame);
}

// j_bindIL: Network Operation

unsigned long JPlainDatagramSocketImpl::j_bindIL(Frame *callerFrame) {
    unsigned long addrRef = callerFrame->pop();
    unsigned long port = callerFrame->pop();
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
    int result = bind(socketid, (struct sockaddr *)addr, sizeof(struct sockaddr_in));
    if(result != 0) return newException("java/io/IOException", callerFrame);
#endif
    return 0L;
}

// j_create: Network Operation

unsigned long JPlainDatagramSocketImpl::j_create(Frame *callerFrame) {
    unsigned long me = callerFrame->pop();

    ObjectInfo *objInf = globalObjectStack->getObjectInfo(me);
    if(!objInf) return newException("java/lang/NullPointerException", callerFrame);
    ObjectField *field = objInf->getField(refNativeFD);
    if(!field) return newException("java/lang/VirtualMachineError", callerFrame);

#ifdef __AMIGA__
    unsigned long *fd = (unsigned long *)sendMessage(MESSAGE_TYPE_BSDOPENSOCKET, MESSAGE_SOCKET_TYPE_UDP, NULL);
    if(!fd) return newException("java/io/IOException", callerFrame);

    field->setLong(*fd);
    delete fd;
#else
    int result = socket(PF_INET, SOCK_DGRAM, 0);
    if(result < 0) return newException("java/io/IOException", callerFrame);
    field->setLong(result);
#endif

    return 0L;
}

// j_sendToLIABI: Network Operation

unsigned long JPlainDatagramSocketImpl::j_sendToLIABI(Frame *callerFrame) {
    unsigned long len = callerFrame->pop();
    unsigned long arrRef = callerFrame->pop();
    unsigned long port = callerFrame->pop();
    unsigned long addrRef = callerFrame->pop();
    unsigned long me = callerFrame->pop();

    // Get Socket ID
    ObjectInfo *objInf = globalObjectStack->getObjectInfo(me);
    ObjectInfo *arrInf = globalObjectStack->getObjectInfo(arrRef);
    ObjectInfo *inaInf = globalObjectStack->getObjectInfo(addrRef);
    if(!objInf || !arrInf || !inaInf) return newException("java/lang/NullPointerException", callerFrame);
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

    if(len > arrSize) return newException("java/lang/ArrayIndexOutOfBoundsException", callerFrame);

    // Get Address Info
    Java *inaCl = inaInf->getClassHandler();
    if(!inaCl) return newException("java/lang/NullPointerException", callerFrame);
    callerFrame->push(addrRef);
    unsigned long exc = inaCl->runMethod(ref_getAddress, callerFrame);
    if(exc != 0L) return exc;
    unsigned long addrArrRef = callerFrame->pop();
    ObjectInfo *addrArrInf = globalObjectStack->getObjectInfo(addrArrRef);
	
    if(!addrArrInf) return newException("java/lang/NullPointerException", callerFrame);
    field = addrArrInf->getField(refContent);
    if(!field) return newException("java/lang/NullPointerException", callerFrame);
    unsigned char *addrArrContent = (unsigned char *)field->getGeneric();
    unsigned long inetaddr = 0L;

    inetaddr = (((unsigned long)addrArrContent[0]) << 24) + (((unsigned long)addrArrContent[1]) << 16) + (((unsigned long)addrArrContent[2]) << 8) + ((unsigned long)addrArrContent[3]);

    struct sockaddr_in *addr = new struct sockaddr_in;
    if(!addr) return newException("java/lang/OutOfMemoryError", callerFrame);

    bzero(addr, sizeof(struct sockaddr_in));
    addr->sin_family = AF_INET;
    addr->sin_port   = htons(port);
    addr->sin_addr.s_addr = inetaddr;

#ifdef __AMIGA__
    void **messagePtr = new void *[2];
    if(!messagePtr) { delete addr; return newException("java/lang/OutOfMemoryError", callerFrame); }
    messagePtr[0] = (void *)arrContent;
    messagePtr[1] = (void *)addr;

    void *result = sendMessage(MESSAGE_TYPE_BSDSOCKETSENDTO, socketid, (char *)messagePtr, len);
    delete addr;
    delete[] messagePtr;

    if(!result) return newException("java/io/IOException", callerFrame);
#else
    int result = sendto(socketid, arrContent, len, 0, (struct sockaddr *)addr, sizeof(struct sockaddr_in));
    if(result < 0) return newException("java/io/IOException", callerFrame);
#endif
    return 0L;
}

// j_receiveL: Network Operation

unsigned long JPlainDatagramSocketImpl::j_receiveL(Frame *callerFrame) {
    unsigned long pckRef = callerFrame->pop();
    unsigned long me = callerFrame->pop();

    // COME BACK !!!!
    return newException("java/io/IOException", callerFrame);
}

// j_setOptionIL: Networl Operation

unsigned long JPlainDatagramSocketImpl::j_setOptionIL(Frame *callerFrame) {
    unsigned long objRef = callerFrame->pop();
    unsigned long option = callerFrame->pop();
    unsigned long me = callerFrame->pop();

    // COME BACK !!!!
    return 0L;
}

// j_getOptionI: Network Operation

unsigned long JPlainDatagramSocketImpl::j_getOptionI(Frame *callerFrame) {
    unsigned long option = callerFrame->pop();
    unsigned long me = callerFrame->pop();

    // COME BACK !!!!
    callerFrame->push(JAVA_NULL);
    return 0L;
}

// j_close: Network Operation

unsigned long JPlainDatagramSocketImpl::j_close(Frame *callerFrame) {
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

// j_joinL: Network Operation

unsigned long JPlainDatagramSocketImpl::j_joinL(Frame *callerFrame) {
    unsigned long addrRef = callerFrame->pop();
    unsigned long me = callerFrame->pop();

    // COME BACK !!!!
    return newException("java/io/IOException", callerFrame);
}

// j_leaveL: Network Operation

unsigned long JPlainDatagramSocketImpl::j_leaveL(Frame *callerFrame) {
    unsigned long addrRef = callerFrame->pop();
    unsigned long me = callerFrame->pop();

    // COME BACK !!!!
    return newException("java/io/IOException", callerFrame);
}

#endif
