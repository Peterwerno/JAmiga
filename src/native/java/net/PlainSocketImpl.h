/*
 * File:    native/java/net/PlainSocketImpl.h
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
 * Definitions of native Methods in PlainSocketImpl class
 */

#ifdef USE_NET
#ifndef JAVA_NET_PLAINSOCKETIMPL_H
#define JAVA_NET_PLAINSOCKETIMPL_H

#include "Java.h"

class JPlainSocketImpl : public Java {
protected:
	int ref_setOptionIL;
	int ref_getOptionI;
	int ref_createZ;
	int ref_connectLI;
	int ref_bindLI;
	int ref_listenI;
	int ref_acceptL;
	int ref_available;
	int ref_close;
	int ref_readABII;
	int ref_writeABII;
	int refNativeFD;
	int refSockAddrIn;
	int refSize;
	int refContent;
	int ref_getAddress;
	
	virtual unsigned long j_setOptionIL(Frame *callerFrame);
	virtual unsigned long j_getOptionI(Frame *callerFrame);
	virtual unsigned long j_createZ(Frame *callerFrame);
	virtual unsigned long j_connectLI(Frame *callerFrame);
	virtual unsigned long j_bindLI(Frame *callerFrame);
	virtual unsigned long j_listenI(Frame *callerFrame);
	virtual unsigned long j_acceptL(Frame *callerFrame);
	virtual unsigned long j_available(Frame *callerFrame);
	virtual unsigned long j_close(Frame *callerFrame);
	virtual unsigned long j_readABII(Frame *callerFrame);
	virtual unsigned long j_writeABII(Frame *callerFrame);
	
public:
	JPlainSocketImpl();
	virtual ~JPlainSocketImpl();
	
	virtual unsigned long runMethod(int methodNum, Frame *callerFrame);
};

#endif
#endif