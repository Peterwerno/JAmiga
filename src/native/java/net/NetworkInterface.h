/*
 * File:    native/java/net/NetworkInterface.h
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
 * Definition of the native method in the NetworkInterface class
 */

#ifdef USE_NET
#ifndef JAVA_NET_NETWORKINTERFACE_H
#define JAVA_NET_NETWORKINTERFACE_H

#include "Java.h"

class JNetworkInterface : public Java {
protected:
	int ref_getRealNetworkInterfaces;
	int ref_init;
	int ref_initLL;
	int ref_addL;
	int ref_getLocalHost;
	
	virtual unsigned long j_getRealNetworkInterfaces(Frame *callerFrame);
public:
	JNetworkInterface();
	virtual ~JNetworkInterface();
	
	virtual unsigned long runMethod(int methodNum, Frame *callerFrame);
};

#endif
#endif