/*
 * File:    native/java/net/NetworkInterface.cpp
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
 * Implements the native methods of the NetworkInterface class
 */


#ifdef USE_NET
#include "native/java/net/NetworkInterface.h"
#include "native/java/lang/VMString.h"
#include "StringRepository.h"
#include "Stack.h"
#include "AmigaSpec.h"

// Create a new Instance of JNetworkInterface

JNetworkInterface::JNetworkInterface() : Java() {
	load("java/net/NetworkInterface.class");

	ref_getRealNetworkInterfaces = globalStringRepository->addString("getRealNetworkInterfaces()Ljava/util/Vector;");
	ref_init = globalStringRepository->addString("<init>()V");
	ref_initLL = globalStringRepository->addString("<init>(Ljava/lang/String;Ljava/net/InetAddress;)V");
	ref_addL = globalStringRepository->addString("add(Ljava/lang/Object;)Z");
	ref_getLocalHost = globalStringRepository->addString("getLocalHost()Ljava/net/InetAddress;");
}

// Remove JNetworkInterface from Memory<

JNetworkInterface::~JNetworkInterface() {
	// Nothing to do here
}

// runMethod: filter native method calls

unsigned long JNetworkInterface::runMethod(int methodNum, Frame *callerFrame) {
	if(!(status & JAVA_STATUS_INITIALIZED)) initialize();

	if(methodNum == ref_getRealNetworkInterfaces) return j_getRealNetworkInterfaces(callerFrame);
	return Java::runMethod(methodNum, callerFrame);
}

// j_getRealNetworkInterfaces: Not exactly sure what this should return

unsigned long JNetworkInterface::j_getRealNetworkInterfaces(Frame *callerFrame) {
	// static method
	Java *vecCl = globalClassStack->loadClass("java/util/Vector");
	Java *inaCl = globalClassStack->loadClass("java/net/InetAddress");
	JString *strCl = (JString *)globalClassStack->loadClass("java/lang/String");
	if(!vecCl || !inaCl || !strCl) return newException("java/lang/VirtualMachineError", callerFrame);
	unsigned long vecRef = vecCl->instantiate();

	// Generate a new Vector Object
	callerFrame->push(vecRef);
	unsigned long exc = vecCl->runMethod(ref_init, callerFrame);
	if(exc != 0L) return exc;

#ifdef USE_NET_V4
	// Fill Vector Object with stuff
	// ATTENTION! As the ObtainInterfaceList - method is NOT present in all
	// bsdsocket.library - Versions, this call must be done with extreme
	// caution!!

	struct List *list = sendMessage(MESSAGE_TYPE_BSDOBTAININTERFACELIST, NULL, 0);

	if(!list) return newException("java/net/SocketException", callerFrame);
	// Okay, a list was returned: Browse it:

	// COME BACK !!!!

	void *help = sendMessage(MESSAGE_TYPE_BSDRELEASEINTERFACELIST, list, 0);
	callerFrame->push(vecRef);

	return 0L;

#else
	unsigned long interfRef = instantiate();
	unsigned long nameRef = strCl->instantiate();

	strCl->initStringFromCString(nameRef, "eth0");

	exc = inaCl->runMethod(ref_getLocalHost, callerFrame);
	if(exc != 0L) return exc;
	unsigned long inaRef = callerFrame->pop();

	callerFrame->push(interfRef);
	callerFrame->push(nameRef);
	callerFrame->push(inaRef);
	exc = runMethod(ref_initLL, callerFrame);
	if(exc != 0L) return exc;

	// Add interface to Vector

	callerFrame->push(vecRef);
	callerFrame->push(interfRef);
	exc = vecCl->runMethod(ref_addL, callerFrame);
	if(exc != 0L) return exc;
	callerFrame->pop();	// Boolean result off the stack

	// Return Vector

	callerFrame->push(vecRef);
	return 0L;
#endif
}

#endif