/*
 * File:    native/java/net/PlainDatagramSocketImpl.h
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
 * Definition of the native methods of the PlainDatagramSocketImpl class
 */

#ifdef USE_NET
#ifndef JAVA_NET_PLAINDATAGRAMSOCKETIMPL_H
#define JAVA_NET_PLAINDATAGRAMSOCKETIMPL_H

#include "Java.h"

class JPlainDatagramSocketImpl : public Java {
protected:
	int ref_bindIL;
	int ref_create;
	int ref_sendToLIABI;
	int ref_receiveL;
	int ref_setOptionIL;
	int ref_getOptionI;
	int ref_close;
	int ref_joinL;
	int ref_leaveL;
	int refNativeFD;
	int refSockAddrIn;
	int refSize;
	int refContent;
	int ref_getAddress;
	
	virtual unsigned long j_bindIL(Frame *callerFrame);
	virtual unsigned long j_create(Frame *callerFrame);
	virtual unsigned long j_sendToLIABI(Frame *callerFrame);
	virtual unsigned long j_receiveL(Frame *callerFrame);
	virtual unsigned long j_setOptionIL(Frame *callerFrame);
	virtual unsigned long j_getOptionI(Frame *callerFrame);
	virtual unsigned long j_close(Frame *callerFrame);
	virtual unsigned long j_joinL(Frame *callerFrame);
	virtual unsigned long j_leaveL(Frame *callerFrame);
	
public:
	JPlainDatagramSocketImpl();
	virtual ~JPlainDatagramSocketImpl();
	
	virtual unsigned long runMethod(int methodNum, Frame *callerFrame);
};

#endif
#endif