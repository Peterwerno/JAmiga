/*
 * File:    native/java/net/InetAddress.h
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
 * Definition of the native InetAddress - methods
 */

#ifdef USE_NET
#ifndef JAVA_NET_INETADDRESS_H
#define JAVA_NET_INETADDRESS_H

#include "Java.h"

class JInetAddress : public Java {
protected:
	int ref_getLocalHostName;
	int ref_lookupInaddrAny;
	int ref_getHostByAddrAB;
	int ref_getHostByNameL;
	
	int refSize;
	int refLength;
	int refContent;
	
	virtual unsigned long j_getLocalHostName(Frame *callerFrame);
	virtual unsigned long j_lookupInaddrAny(Frame *callerFrame);
	virtual unsigned long j_getHostByAddrAB(Frame *callerFrame);
	virtual unsigned long j_getHostByNameL(Frame *callerFrame);
	
public:
	JInetAddress();
	virtual ~JInetAddress();
	
	virtual unsigned long runMethod(int methodNum, Frame *callerFrame);
};

#endif
#endif