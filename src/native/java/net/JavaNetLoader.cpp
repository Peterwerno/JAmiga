/*
 * File:    native/java/net/JavaNetLoader.cpp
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
 * Implement the loader class for the java.net - package
 */

#ifdef USE_NET
#include "native/java/net/JavaNetLoader.h"
#include "native/java/net/InetAddress.h"
#include "native/java/net/NetworkInterface.h"
#include "native/java/net/PlainDatagramSocketImpl.h"
#include "native/java/net/PlainSocketImpl.h"
#include "StringRepository.h"
#include "JAmiga.h"

#include <stdio.h>
#include <string.h>

#ifdef __AMIGA__
#include <proto/alib.h>
#include <proto/dos.h>
#include <proto/exec.h>
#include "inline/socket.h"
#include <exec/libraries.h>
#include <exec/types.h>
#include <dos/dosextens.h>
#include <dos/dostags.h>
#include <netdb.h>
#include <netinet/in.h>
#include <sys/types.h>
#include <sys/filio.h>
#endif

// Create a new Instance of JavaNetLoader

JavaNetLoader::JavaNetLoader() {
	addRef(refInetAddress = globalStringRepository->addString("java/net/InetAddress"));
	addRef(refNetworkInterface = globalStringRepository->addString("java/net/NetworkInterface"));
	addRef(refPlainDatagramSocketImpl = globalStringRepository->addString("java/net/PlainDatagramSocketImpl"));
	addRef(refPlainSocketImpl = globalStringRepository->addString("java/net/PlainSocketImpl"));
}

// Remove Loader from memory

JavaNetLoader::~JavaNetLoader() {
    // Do nothing (yet)
}

// loadClass: returns a new C-Classinstance reference

Java *JavaNetLoader::loadClass(int classRef) {
    if(classRef == refInetAddress) return new JInetAddress();
    if(classRef == refNetworkInterface) return new JNetworkInterface();
    if(classRef == refPlainDatagramSocketImpl) return new JPlainDatagramSocketImpl();
    if(classRef == refPlainSocketImpl) return new JPlainSocketImpl();

    return NULL;
}

/*
 * N   N EEEEE TTTTT TTTTT H   H RRRR  EEEEE  AAA  DDDD
 * NN  N E       T     T   H   H R   R E     A   A D   D
 * N N N EEE     T     T   HHHHH RRRR  EEE   AAAAA D   D
 * N  NN E       T     T   H   H R   R E     A   A D   D
 * N   N EEEEE   T     T   H   H R   R EEEEE A   A DDDD
 */

#ifdef __AMIGA__

MsgPort *netPort = NULL;
Library *SocketBase = NULL;
Process *socketProc = NULL;
Message **msgArray = NULL;
int msgCounter = 0;
int runSockets = 0;
struct timeval timeout;

// for open-for-read/accept sockets:

Message **readSockets = NULL;
Message **acceptSockets = NULL;
int readCount = 0;
int acceptCount = 0;
int readThreshold = 0;
int acceptThreshold = 0;
unsigned long *openSockets = NULL;
int socketCount = 0;
int socketThreshold = 0;

/* initNetThread
 *
 * Initializes the network-related variables and starts the networking-thread
 */

void initNetThread() {
	int i;
	if(runSockets) return;

	timeout.tv_secs = 1;
	timeout.tv_micro = 0;
	msgArray = new struct Message *[NET_MESSAGE_BUFFER_SIZE];
	if(!msgArray) return;
	readSockets = new struct Message *[NET_OPEN_SOCKET_COUNT];
	if(!readSockets) {
		delete[] msgArray;
		return;
	}
	acceptSockets = new struct Message *[NET_OPEN_SOCKET_COUNT];
	if(!acceptSockets) {
		delete[] readSockets;
		delete[] msgArray;
		return;
	}

	openSockets = new unsigned long [NET_OPEN_SOCKET_COUNT];
	if(!openSockets) {
		delete[] acceptSockets;
		delete[] readSockets;
		delete[] msgArray;
		return;
	}

	for(i=0; i<NET_MESSAGE_BUFFER_SIZE; msgArray[i++] = NULL);
	for(i=0; i<NET_OPEN_SOCKET_COUNT; i++) readSockets[i] = acceptSockets[i] = NULL;
	readThreshold = acceptThreshold = socketThreshold = NET_OPEN_SOCKET_COUNT;
	runSockets = 1;
	socketProc = CreateNewProcTags(NP_Entry, (unsigned long int)socketThread, NP_StackSize, 8192, NP_Name, (unsigned long int)"java_net_thread", TAG_END);
}

/* closeNetThreas
 *
 * Ends the networking stuff
 */

void closeNetThread() {
	if(!runSockets) return;
	runSockets = 0;
	Signal((struct Task *)socketProc, SIGBREAKF_CTRL_C);
	if(acceptSockets) delete[] acceptSockets;
	if(readSockets) delete[] readSockets;
	if(msgArray) delete[] msgArray;
}

/* signalSockets
 *
 * Sends a new Network-request to the network thread
 */

void signalSockets(struct Message *msg) {
	if(!runSockets) return;
	addMessage(msg);
	Signal((struct Task *)socketProc, SIGBREAKF_CTRL_C);
}

/* addReader
 *
 * Adds a message to the list of sockets that are waiting for
 * incoming data
 */

void addReader(struct Message *msg) {
	Forbid();
	int i;
	if(readCount >= readThreshold) {
		Message **newPtr = new struct Message *[readThreshold + NET_OPEN_SOCKET_COUNT];
		for(i=0; i<readCount; i++) newPtr[i] = readSockets[i];
		for(i=readCount; i<(readThreshold+NET_OPEN_SOCKET_COUNT); i++) newPtr[i] = NULL;
		Message **help = readSockets;
		readSockets = newPtr;
		delete[] help;
	}

	readSockets[readCount++] = msg;
	Permit();
}

/* removeReader
 *
 * removes a message from the list of waiting sockets
 */

void removeReader(struct Message *msg) {
	Forbid();
	for(int i=0; i<readCount; i++) {
		if(readSockets[i] == msg) {
			for(int j=i; j<readCount-1; j++) readSockets[j] = readSockets[j+1];
			readCount--;
			break;
		}
	}
	Permit();
}

/* addAcceptor
 *
 * Adds a message to the list of messages/sockets that are waiting
 * for an incoming CONNECTION
 */

void addAcceptor(struct Message *msg) {
	Forbid();
	if(acceptCount >= acceptThreshold) {
		Message **newPtr = new struct Message *[acceptThreshold + NET_OPEN_SOCKET_COUNT];
		for(int i=0; i<acceptCount; i++) newPtr[i] = acceptSockets[i];
		Message **help = acceptSockets;
		acceptSockets = newPtr;
		delete[] help;
	}

	acceptSockets[acceptCount++] = msg;
	Permit();
}

/* removeAcceptor
 *
 * Removes a message/socket from the list of "waiting for incoming
 * connections" - sockets.
 */

void removeAcceptor(struct Message *msg) {
	Forbid();
	for(int i=0; i<acceptCount; i++) {
		if(acceptSockets[i] == msg) {
			for(int j=i; j<acceptCount-1; j++) acceptSockets[j] = acceptSockets[j+1];
			acceptCount--;
			break;
		}
	}
	Permit();
}

/* generateFDRead
 *
 * generates the FD-list for read-wait
 */

int generateFDRead(fd_set *set) {
	int i;

	FD_ZERO(set);
	// Add all READ-WAITS
	for(i=0; i<readCount; i++) {
		struct java_message *myMsg = (struct java_message *)readSockets[i];
		FD_SET(myMsg->hashRef, set);
	}

	// Add all ACCEPT-WAITS
	for(i=0; i<acceptCount; i++) {
		struct java_message *myMsg = (struct java_message *)acceptSockets[i];
		FD_SET(myMsg->hashRef, set);
	}

	return readCount + acceptCount;
}

/* addNessage
 *
 * Adds a message to the processor
 */

void addMessage(struct Message *msg) {
	Forbid();
	msgArray[msgCounter++] = msg;
	Permit();
}

/* getMessage
 *
 * returns a message for the processor
 */

struct Message *getMessage() {
	struct Message *retVal = NULL;
	Forbid();
	if(msgCounter > 0) retVal = msgArray[--msgCounter];
	Permit();
	return retVal;
}

/* checkReaders
 *
 * Checks the read-wait(ing) sockets for data-arrival
 */

void checkReaders() {
	int i=0;
	unsigned long *retVal = new unsigned long;
	while(i<readCount) {
		struct java_message *myMsg = (struct java_message *)readSockets[i];
		unsigned long size = myMsg->sizeRef;

		// Check for data availability on socket
		*retVal = 0L;
		int success = IoctlSocket(myMsg->hashRef, FIONREAD, (char *)retVal);

//		if(*retVal > 0) {
			if(*retVal >= size) {
				// Able to read full data-set
				unsigned long *read = new unsigned long;
				*read = recv(myMsg->hashRef, (unsigned char *)myMsg->message, myMsg->sizeRef, 0);
				myMsg->message = (char *)read;
				removeReader((struct Message *)myMsg);
				ReplyMsg((struct Message *)myMsg);
			}
			else {
				// only able to read partially
				unsigned long *read = new unsigned long;
				*read = recv(myMsg->hashRef, (unsigned char *)myMsg->message, 1, MSG_PEEK);
				if(*read == 0) {
					*read = (unsigned long)-1;
					myMsg->message = (char *)read;
					removeReader((struct Message *)myMsg);
					ReplyMsg((struct Message *)myMsg);
				}
				else {
					delete read;
					i++;
				}
			}
//		}
//		else i++;
	}
	delete retVal;
}

/* checkAcceptors
 *
 * Checks the accept-wait(ing) sockets for incoming connections
 */

void checkAcceptors() {
	int i=0;
	while(i<acceptCount) {
		struct java_message *myMsg = (struct java_message *)acceptSockets[i];
		// Switch to non-blocking mode first
		unsigned long noblock = 1L;
		IoctlSocket(myMsg->hashRef, FIONBIO, (char *)&noblock);
		int result = accept(myMsg->hashRef, (struct sockaddr *)myMsg->message, (LONG *)&myMsg->sizeRef);
		// switch back to blocking mode
		noblock = 0L;
		IoctlSocket(myMsg->hashRef, FIONBIO, (char *)&noblock);
		if(result > 0) {
			// Connection has arrived
			unsigned long *clientid = new unsigned long;
			*clientid = result;
			myMsg->message = (char *)clientid;
			ReplyMsg((struct Message *)myMsg);
			removeAcceptor((struct Message *)myMsg);
		}
		else i++;
	}
}

/* socketThread
 *
 * This Thread looks after sockets.
 * The extra-Thread is necessary because Amiga cannot share sockets across
 * processes.
 */

void __saveds socketThread(void) {
	SocketBase = OpenLibrary("bsdsocket.library", 0L);
	struct java_message *msg;
	fd_set readWaits;	//, writeWaits;

	if(!SocketBase) {
		runSockets = 0;
		return;
	}

	// Socket-Loop
	while(runSockets) {
		int fdwait = generateFDRead(&readWaits);
		if(fdwait > 0) {
			// If there are sockets pending/waiting, then wait ...
			ULONG signals = 0L;
//			int nfds = WaitSelect(fdwait, &readWaits, NULL, NULL, NULL, &signals);
			 int nfds = WaitSelect(fdwait, &readWaits, NULL, NULL, &timeout, &signals);
//			if(nfds > 0) {
				checkReaders();
				checkAcceptors();
//			}
		}
		else {
			// Just wait for signal
			int signals = Wait(SIGBREAKF_CTRL_C);
		}
		SetSignal(0L, SIGBREAKF_CTRL_C);

		// Loop through all messages
		while((msg = (struct java_message *)getMessage())) {
			switch(msg->messageType) {
				case MESSAGE_TYPE_BSDLOCALHOSTNAME:
					{
						char help[4];
						help[0] = 127;
						help[1] = help[2] = 0;
						help[3] = 1;
						struct hostent *host = gethostbyaddr((const UBYTE *)(CONST_STRPTR)help, (LONG)4, (LONG)AF_INET);
						msg->message = (char *)host->h_name;
						ReplyMsg((struct Message *)msg);
					}
					break;
				case MESSAGE_TYPE_BSDHOSTBYNAME:
					{
						struct hostent *host = gethostbyname((const UBYTE *)msg->message);
						msg->message = (char *)host;
						ReplyMsg((struct Message *)msg);
					}
					break;
				case MESSAGE_TYPE_BSDHOSTBYADDR:
					{
						struct hostent *host = gethostbyaddr((const UBYTE *)(CONST_STRPTR)msg->message, (LONG)4, (LONG)AF_INET);
						msg->message = (char *)host;
						ReplyMsg((struct Message *)msg);
					}
					break;
				case MESSAGE_TYPE_BSDOPENSOCKET:
					{
						int sd = -1;
						switch(msg->hashRef) {
							case MESSAGE_SOCKET_TYPE_TCP:
								sd = socket(PF_INET, SOCK_STREAM, 0);
								break;
							case MESSAGE_SOCKET_TYPE_UDP:
								sd = socket(PF_INET, SOCK_DGRAM, 0);
								break;
						}
						unsigned long *result = NULL;
						if(sd != -1) {
							result = new unsigned long;
							*result = sd;
							Forbid();
							if(socketCount >= socketThreshold) {
								unsigned long *newPtr = new unsigned long[socketThreshold + NET_OPEN_SOCKET_COUNT];
								for(int i=0; i<socketCount; i++) newPtr[i] = openSockets[i];
								unsigned long *help = openSockets;
								openSockets = newPtr;
								delete[] openSockets;

								socketThreshold += NET_OPEN_SOCKET_COUNT;
							}

							openSockets[socketCount++] = sd;
							Permit();
						}
						msg->message = (char *)result;
						ReplyMsg((struct Message *)msg);
					}
					break;
				case MESSAGE_TYPE_BSDCLOSESOCKET:
					{
						CloseSocket(msg->hashRef);
						Forbid();
						for(int i=0; i<socketCount; i++) {
							if(openSockets[i] == msg->hashRef) {
								for(int j=0; j<socketCount-1; j++) openSockets[j] = openSockets[j+1];
								socketCount--;
								break;
							}
						}
						Permit();
						ReplyMsg((struct Message *)msg);
					}
					break;

				case MESSAGE_TYPE_BSDSOCKETCONNECT:
					{
						int result = connect((int)msg->hashRef, (struct sockaddr *)msg->message, (int)sizeof(struct sockaddr_in));
						if(result != 0) msg->message = NULL;
						ReplyMsg((struct Message *)msg);
					}
					break;
				case MESSAGE_TYPE_BSDSOCKETBIND:
					{
						int result = bind((int)msg->hashRef, (struct sockaddr *)msg->message, (size_t)sizeof(struct sockaddr_in));
						if(result) msg->message = NULL;
						ReplyMsg((struct Message *)msg);
					}
					break;
				case MESSAGE_TYPE_BSDSOCKETLISTEN:
					{
						int result = listen((int)msg->hashRef, (int)msg->sizeRef);
						if(result) msg->message = NULL; else msg->message = "OKAY";
						ReplyMsg((struct Message *)msg);
					}
					break;
				case MESSAGE_TYPE_BSDSOCKETACCEPT:
					addAcceptor((struct Message *)msg);
					break;
				case MESSAGE_TYPE_BSDSOCKETAVAIL:
					{
						unsigned long *retVal = new unsigned long;
						*retVal = 0L;
						int success = IoctlSocket(msg->hashRef, FIONREAD, (char *)retVal);
						msg->message = (char *)retVal;
						ReplyMsg((struct Message *)msg);
					}
					break;
				case MESSAGE_TYPE_BSDSOCKETREAD:
					addReader((struct Message *)msg);
/*					  {
						unsigned long *result = new unsigned long;
						*result = recv(msg->hashRef, (UBYTE *)msg->message, msg->sizeRef, 0);
						msg->message = (char *)result;
						ReplyMsg((struct Message *)msg);
					}*/
					break;
				case MESSAGE_TYPE_BSDSOCKETWRITE:
					{
						int result = send((int)msg->hashRef, (unsigned char *)msg->message, (int)msg->sizeRef, (int)0);
						if(result < 0) msg->message = NULL;
						ReplyMsg((struct Message *)msg);
					}
					break;
				case MESSAGE_TYPE_BSDSOCKETSENDTO:
					msg->message = NULL;
					ReplyMsg((struct Message *)msg);
					break;
				case MESSAGE_TYPE_BSDSOCKETRECEIVE:
					msg->message = NULL;
					ReplyMsg((struct Message *)msg);
					break;
				case MESSAGE_TYPE_BSDSOCKETJOIN:
					msg->message = NULL;
					ReplyMsg((struct Message *)msg);
					break;
				case MESSAGE_TYPE_BSDSOCKETLEAVE:
					msg->message = NULL;
					ReplyMsg((struct Message *)msg);
					break;
#ifdef USE_NET_V4
				case MESSAGE_TYPE_BSDOBTAININTERFACELIST:
					msg->message = (char *)ObtainInterfaceList();
					ReplyMsg((struct Message *)msg);
					break;
				case MESSAGE_TYPE_BSDRELEASEINTERFACELIST:
					if(msg->message) ReleaseInterfaceList((struct List *)msg->message);
					ReplyMsg((struct Message *)msg);
					break;
#endif
			}
		}
	}

	for(int i=0; i<socketCount; i++)
		CloseSocket(openSockets[i]);

	CloseLibrary(SocketBase);

	return;
}
#endif
#endif
