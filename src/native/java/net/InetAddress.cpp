/*
 * File:    native/java/net/InetAddress.cpp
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
 * Implementation if the native methods of the InetAddress class
 */

#ifdef USE_NET
#include "native/java/net/InetAddress.h"
#include "StringRepository.h"
#include "Stack.h"
#include "native/java/lang/VMString.h"
#include "native/java/lang/reflect.h"
#include "JAmiga.h"

#ifdef NET_DIRECT
#undef __AMIGA__
#endif

#include <netdb.h>
#include <netinet/in.h>
#ifndef __AMIGA__
#include <sys/socket.h>
#endif

// Create new Instance of JInetAddress

JInetAddress::JInetAddress() : Java() {
    load("java/net/InetAddress.class");

    ref_getLocalHostName = globalStringRepository->addString("getLocalHostName()Ljava/lang/String;");
    ref_lookupInaddrAny = globalStringRepository->addString("lookupInaddrAny()[B");
    ref_getHostByAddrAB = globalStringRepository->addString("getHostByAddr([B)Ljava/lang/String;");
    ref_getHostByNameL = globalStringRepository->addString("getHostByName(Ljava/lang/String;)[[B");

    refSize = globalStringRepository->addString("<size>");
    refLength = globalStringRepository->addString("<length>");
    refContent = globalStringRepository->addString("<content>");
}

// Remove JInetAddress from Memory

JInetAddress::~JInetAddress() {
    // Do nothing
}

// runMethod: filters out calls to native methods

unsigned long JInetAddress::runMethod(int methodNum, Frame *callerFrame) {
    if(!(status & JAVA_STATUS_INITIALIZED)) initialize();

    if(methodNum == ref_getLocalHostName) return j_getLocalHostName(callerFrame);
    if(methodNum == ref_lookupInaddrAny) return j_lookupInaddrAny(callerFrame);
    if(methodNum == ref_getHostByAddrAB) return j_getHostByAddrAB(callerFrame);
    if(methodNum == ref_getHostByNameL) return j_getHostByNameL(callerFrame);
    return Java::runMethod(methodNum, callerFrame);
}

// j_getLocalHostName: returns the local host name

unsigned long JInetAddress::j_getLocalHostName(Frame *callerFrame) {
    // static method

    // the native implementation of classpath would check the name,
    // but also alternatively returns the string "localhost"
    // which is what we do here!

    JString *strCl = (JString *)globalClassStack->loadClass("java/lang/String");
    unsigned long retVal = strCl->instantiate();

#ifdef __AMIGA__
    char *hostname = (char *)sendMessage(MESSAGE_TYPE_BSDLOCALHOSTNAME, 0L, NULL);
    if(hostname)
        strCl->initStringFromCString(retVal, hostname);
    else
        strCl->initStringFromCString(retVal, "127.0.0.1");
#else
    unsigned char addr[4];
    addr[0] = 127;
    addr[1] = addr[2] = 0;
    addr[3] = 1;
    struct hostent *host = gethostbyaddr((char *)addr, 4, AF_INET);
    strCl->initStringFromCString(retVal, host->h_name);
#endif

    callerFrame->push(retVal);
    return 0L;
}

// j_lookupInaddrAny: returns the value of the special address INADDR_ANY

unsigned long JInetAddress::j_lookupInaddrAny(Frame *callerFrame) {
    // static method

    JArray *arrCl = (JArray *)globalClassStack->loadClass("java/lang/reflect/Array");
    unsigned long arrRef = arrCl->create(JAVA_ARRAY_BYTE, 4);
    ObjectInfo *arrInf = globalObjectStack->getObjectInfo(arrRef);
    if(!arrInf) return newException("java/lang/OutOfMemoryError", callerFrame);
    ObjectField *field = arrInf->getField(refContent);
    if(!field) return newException("java/lang/OutOfMemoryError", callerFrame);
    unsigned char *content = (unsigned char *)field->getGeneric();

    unsigned long val = INADDR_ANY;
    content[0] = (val & 0xFF000000L) >> 24;
    content[1] = (val & 0x00FF0000L) >> 16;
    content[2] = (val & 0x0000FF00L) >> 8;
    content[3] = (val & 0x000000FFL);

    callerFrame->push(arrRef);
    return 0L;
}

// j_getHostByAddrAB: returns the NAME of a host (by address)

unsigned long JInetAddress::j_getHostByAddrAB(Frame *callerFrame) {
    // static method
    unsigned long arrRef = callerFrame->pop();

    ObjectInfo *objInf = globalObjectStack->getObjectInfo(arrRef);
    if(!objInf) return newException("java/lang/NullPointerException", callerFrame);
    ObjectField *field = objInf->getField(refSize);
    if(!field) return newException("java/lang/NullPointerException", callerFrame);
    unsigned long arrSize = field->getLong();
    if(arrSize < 4) return newException("java/lang/ArrayIndexOutOfBoundsException", callerFrame);
    field = objInf->getField(refContent);
    if(!field) return newException("java/lang/NullPointerException", callerFrame);
    unsigned char *arrContent = (unsigned char *)field->getGeneric();
    JString *strCl = (JString *)globalClassStack->loadClass("java/lang/String");
    unsigned long strRef = strCl->instantiate();
#ifdef __AMIGA__
    struct hostent *host = (struct hostent *)sendMessage(MESSAGE_TYPE_BSDHOSTBYADDR, 0L, (char *)arrContent);
#else
    struct hostent *host = gethostbyaddr((char *)arrContent, 4, AF_INET);
#endif
    if(!host) return newException("java/net/UnknownHostException", callerFrame);
    strCl->initStringFromCString(strRef, host->h_name);

    callerFrame->push(strRef);
    return 0L;
}

// j_getHostByNameL: returns the IP Address(es) of a given Host Name

unsigned long JInetAddress::j_getHostByNameL(Frame *callerFrame) {
    // static method
    unsigned long strRef = callerFrame->pop();

    ObjectInfo *strInf = globalObjectStack->getObjectInfo(strRef);
    if(!strInf) return newException("java/lang/NullPointerException", callerFrame);
    ObjectField *field = strInf->getField(refLength);
    if(!field) return newException("java/lang/NullPointerException", callerFrame);
    unsigned long strLength = field->getLong();
    field = strInf->getField(refContent);
    if(!field) return newException("java/lang/NullPointerException", callerFrame);
    unsigned short *strContent = (unsigned short *)field->getGeneric();

    // initialize outer array
    JArray *arrCl = (JArray *)globalClassStack->loadClass("java/lang/reflect/Array");
    if(!arrCl) return newException("java/lang/VirtualMachineError", callerFrame);
    unsigned long outerArrRef = arrCl->aCreate("[B", 1);
    unsigned long innerArrRef = arrCl->create(JAVA_ARRAY_BYTE, 4);		// Only IPv4 supported anyway
    ObjectInfo *arrInf = globalObjectStack->getObjectInfo(outerArrRef);
    if(!arrInf) return newException("java/lang/OutOfMemoryError", callerFrame);
    field = arrInf->getField(refContent);
    if(!field) return newException("java/lang/VirtualMachineError", callerFrame);
    unsigned long *outerArrContent = (unsigned long *)field->getGeneric();
    outerArrContent[0] = innerArrRef;

    // initialize inner array
    arrInf = globalObjectStack->getObjectInfo(innerArrRef);
    if(!arrInf) return newException("java/lang/OutOfMemoryError", callerFrame);
    field = arrInf->getField(refContent);
    if(!field) return newException("java/lang/VirtualMachineError", callerFrame);
    unsigned char *arrContent = (unsigned char *)field->getGeneric();

    // copy url to a "C String"
    char *url = new char [strLength+1];
    for(unsigned long i=0; i<strLength; i++) url[i] = (char)strContent[i];
    url[strLength] = 0;

#ifdef __AMIGA__
    struct hostent *host = (struct hostent *)sendMessage(MESSAGE_TYPE_BSDHOSTBYNAME, 0L, url);
#else
    struct hostent *host = gethostbyname(url);
#endif
    
    if(host) {
        for(int h=0; h<4; h++) arrContent[h] = host->h_addr[h];
    }
    delete[] url;
    if(!host) return newException("java/net/UnknownHostException", callerFrame);
    callerFrame->push(outerArrRef);
    return 0L;
}

#endif
