/*
 * File:    native/java/net/JavaNetLoader.h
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
 * Defining the loader class for the java.net - package's native functions
 */

#ifndef JAVANETLOADER_H
#define JAVANETLOADER_H

#include "PackageLoader.h"

#define NET_MESSAGE_BUFFER_SIZE	100
#define NET_OPEN_SOCKET_COUNT	32

class JavaNetLoader : public PackageLoader {
protected:
	int refInetAddress;
	int refNetworkInterface;
	int refPlainDatagramSocketImpl;
	int refPlainSocketImpl;
	
public:
	JavaNetLoader();
	virtual ~JavaNetLoader();
	
	virtual Java *loadClass(int classRef);
};

void initNetThread();
void closeNetThread();
void signalSockets(struct Message *msg);
void addReader(struct Message *msg);
void removeReader(struct Message *msg);
void addAcceptor(struct Message *msg);
void removeAcceptor(struct Message *msg);
int generateFDRead(fd_set *set);
void addMessage(struct Message *msg);
struct Message *getMessage();
void checkReaders();
void checkAcceptors();
void socketThread(void);

#endif