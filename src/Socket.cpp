/**
 * Program: Socket.c
 *
 * Function: This file provides Socket-Functionality
 *           for JAmiga. It will run a separate
 *           Process for Socket-Handling
 */

#include <stdio.h>
#include <string.h>
#include <debug.h>

#include <exec/libraries.h>
#include <exec/types.h>
#include <clib/alib_protos.h>
#include <clib/dos_protos.h>
#include <clib/exec_protos.h>
#include <dos/dosextens.h>
#include <dos/dostags.h>

#ifdef DEBUG
#define D(x) x
#else
#define D(x)
#endif

#ifndef NOSOCKETS
#include <clib/socket_protos.h>

#include <netdb.h>
//#include <netinet/in.h>
#include <sys/filio.h>
#endif

//#include <unistd.h>
//#include <sys/socket.h>
//#include <arpa/inet.h>

#include "monitor.h"
#include "Socket.h"

/**
 * initSockets
 *
 * Initializes the socket-methods
 */

Library *SocketBase;
Process *socketProc;
int runSockets;

void initSockets() {
	SocketBase = NULL;
	runSockets = 1;
	socketProc = CreateNewProcTags(NP_Entry, socketThread, NP_StackSize, 16382, NP_Name, "java_sockets", TAG_END);
}

/**
 * stopSockets()
 *
 * When closing down the VM, call this method to
 * Stop the Socket-Handler
 */

void stopSockets() {
	runSockets = 0;
	Signal((struct Task *)socketProc, SIGBREAKF_CTRL_C);
}

/**
 * signalSockets(msg)
 *
 * Sends a signal to the socket-processor indicating
 * that a new job is waiting
 */

void signalSockets(struct Message *msg) {
	addMessage(msg);
	Signal((struct Task *)socketProc, SIGBREAKF_CTRL_C);
}

// For now, use a flat array. This is faster!

struct Message **msgArray = new struct Message *[100];
int msgCounter = 0;

// List of observed sockets:

struct Message **readSockets   = new struct Message *[10];
struct Message **acceptSockets = new struct Message *[10];
int readCount = 0;
int readThreshold = 10;
int acceptCount = 0;
int acceptThreshold = 10;

/**
 * addReader
 *
 * Adds a message/socket to the read-wait
 */

void addReader(struct Message *msg) {
	Forbid();
	if(readCount >= readThreshold) {
		readThreshold+=10;
		struct Message **newPtr = new struct Message *[readThreshold];
		for(int i=0; i<readCount; i++) {
			newPtr[i] = readSockets[i];
		}
		delete[] readSockets;
		readSockets = newPtr;
	}

	readSockets[readCount++] = msg;
	Permit();
}

/**
 * removeReader
 *
 * Removes a message/socket from the read-wait
 */

void removeReader(struct Message *msg) {
	Forbid();
	for(int i=0; i<readCount; i++) {
		if(readSockets[i] == msg) {
			for(int j=i; j<readCount-1; j++) {
				readSockets[j] = readSockets[j+1];
			}
			readCount--;
			break;
		}
	}
	Permit();
}

/**
 * addAcceptor
 *
 * Adds a message/socket to the accept-wait
 */

void addAcceptor(struct Message *msg) {
	Forbid();
	if(acceptCount >= acceptThreshold) {
		acceptThreshold+=10;
		struct Message **newPtr = new struct Message *[acceptThreshold];
		for(int i=0; i<acceptCount; i++) {
			newPtr[i] = acceptSockets[i];
		}
		delete[] acceptSockets;
		acceptSockets = newPtr;
	}

	acceptSockets[acceptCount++] = msg;
	Permit();
}

/**
 * removeAcceptor
 *
 * Removes a message/socket from the accept-wait
 */

void removeAcceptor(struct Message *msg) {
	Forbid();
	for(int i=0; i<acceptCount; i++) {
		if(acceptSockets[i] == msg) {
			for(int j=i; j<acceptCount-1; j++) {
				acceptSockets[j] = acceptSockets[j+1];
			}
			acceptCount--;
			break;
		}
	}
	Permit();
}

/**
 * GenerateFDRead
 *
 * Generates the FD-List for read-waits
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

/**
 * addMessage
 *
 * Adds a message to the processor
 */

void addMessage(struct Message *msg) {
	Forbid();
	msgArray[msgCounter++] = msg;
	Permit();
}

/**
 * getMessage
 *
 * Retrieves a message for the processor
 */

struct Message *getMessage() {
	struct Message *retVal = NULL;
	Forbid();
	if(msgCounter > 0) retVal = msgArray[--msgCounter];
	Permit();
	return retVal;
}

/**
 * checkReaders
 *
 * Checks the read-wait(ing) sockets for data-
 * arrival
 */

void checkReaders() {
	int i=0;
	while(i<readCount) {
		struct java_message *myMsg = (struct java_message *)readSockets[i];

		int size     = myMsg->sizeRef;

		// Check for data availability on socket

		unsigned long *retVal = new unsigned long;
		*retVal = 0L;
#ifndef NOSOCKETS
		int success = IoctlSocket(myMsg->hashRef, FIONREAD, (char *)retVal);
#else
		int success = 0;
#endif
		if(*retVal > 0) {
			if(*retVal >= size) {
				// Able to read full data-set
				unsigned long *read = new unsigned long;
#ifndef NOSOCKETS
				*read = recv(myMsg->hashRef, myMsg->message, myMsg->sizeRef, 0);
#endif
				myMsg->message = (char *)read;
				ReplyMsg((struct Message *)myMsg);
				removeReader((struct Message *)myMsg);
			}
			else {
				// Only able to read partially!
#ifndef NOSOCKETS
				int read = recv(myMsg->hashRef, myMsg->message, *retVal, 0);
#else
				int read = 0;
#endif
				myMsg->message = &myMsg->message[*retVal];
				i++;
			}
		}
		else
			i++;
	}
}

/**
 * checkAcceptors
 *
 * Checks the accept-wait(ing) sockets for
 * pending connections
 */

void checkAcceptors() {
	int i=0;
	while(i<acceptCount) {
		struct java_message *myMsg = (struct java_message *)acceptSockets[i];

#ifndef NOSOCKETS
		unsigned long blockFlag = 1L;
		IoctlSocket(myMsg->hashRef, FIONBIO, (char *)&blockFlag);
		int result = accept((int)myMsg->hashRef, (struct sockaddr *)myMsg->message, (int *)&myMsg->sizeRef);
		blockFlag = 0L;
		IoctlSocket(myMsg->hashRef, FIONBIO, (char *)&blockFlag);
#else
		int result = 0;
#endif
		if(result > 0) {
			unsigned long *clientid = new unsigned long;
			*clientid = result;
			myMsg->message = (char *)clientid;
			ReplyMsg((struct Message *)myMsg);
			removeAcceptor((struct Message *)myMsg);
		}
		else i++;
	}
}

/**
 * socketThread()
 *
 * This implements the new Process that handles
 * Sockets
 */

//__saveds
void socketThread(void) {

#ifndef NOSOCKETS
	SocketBase = OpenLibrary("bsdsocket.library", 0L);
	struct java_message *msg;
	fd_set readWaits; //, writeWaits;

	if(SocketBase) {
		while(runSockets) {
			int fdwait = generateFDRead(&readWaits);
			if(fdwait > 0) {
				// If there are sockets pending, wait for them
				ULONG signals = 0L;
				D( kprintf("Now waiting for %ld socket(s)\n", (int)fdwait) );
				int nfds = WaitSelect(fdwait, &readWaits, NULL, NULL, NULL, &signals);
				D( kprintf("Waiting ended ... have %ld sockets waiting\n", (int)nfds) );
				if(nfds > 0) {
					checkReaders();
					checkAcceptors();
				}
			}
			else {
				// Otherwise, wait for signal
				int signals = Wait(SIGBREAKF_CTRL_C);
			}
			SetSignal(0L, SIGBREAKF_CTRL_C);
			while(msg = (struct java_message *)getMessage()) {
				// Loop through all messages!
				switch(msg->messageType) {
					case MESSAGE_TYPE_BSDHOSTBYNAME:
						{
							struct hostent *host = gethostbyname(msg->message);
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
								long tmp = 1;
								result = new unsigned long;
								*result = sd;
							}

							msg->message = (char *)result;
							ReplyMsg((struct Message *)msg);
						}
						break;
					case MESSAGE_TYPE_BSDCLOSESOCKET:
						CloseSocket(msg->hashRef);
						ReplyMsg((struct Message *)msg);
						break;
					case MESSAGE_TYPE_BSDSOCKETCONNECT:
						{
							int result = connect((int)msg->hashRef, (struct sockaddr *)msg->message, (int)sizeof(struct sockaddr_in));
							if(result != 0) msg->message = NULL;
							ReplyMsg((struct Message *)msg);
						}
						break;
					case MESSAGE_TYPE_BSDSOCKETWRITE:
						{
							int result = send((int)msg->hashRef, (unsigned char *)msg->message, (int)1, (int)0);
							if(result < 0) msg->message = NULL;
							ReplyMsg((struct Message *)msg);
						}
						break;
					case MESSAGE_TYPE_BSDSOCKETREAD:
						{
							addReader((struct Message *)msg);
							// THIS IS A BLOCKING FUNCTION
/*							unsigned long *result = new unsigned long;
							*result = recv(msg->hashRef, msg->message, msg->sizeRef, 0);
							msg->message = (char *)result;
							ReplyMsg((struct Message *)msg);*/
						}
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
					case MESSAGE_TYPE_BSDSOCKETLISTEN:
						{
							int result = listen((int)msg->hashRef, (int)msg->sizeRef);
							if(result) msg->message = NULL; else msg->message = (char *)SocketBase;
							ReplyMsg((struct Message *)msg);
						}
						break;
					case MESSAGE_TYPE_BSDSOCKETACCEPT:
						{
							// Switch to non-blocking mode
							unsigned long noblock = 1L;
//							IoctlSocket(msg->hashRef, FIONBIO, (char *)&noblock);
							// Then add to list
							addAcceptor((struct Message *)msg);
							// THIS IS A BLOCKING FUNCTION
/*							int result = accept((int)msg->hashRef, (struct sockaddr *)msg->message, (int *)&msg->sizeRef);
							if(result >= 0) {
								unsigned long *clientid = new unsigned long;
								*clientid = result;
								msg->message = (char *)clientid;
							}
							else
								msg->message = NULL;
							ReplyMsg((struct Message *)msg);*/
						}
						break;
					case MESSAGE_TYPE_BSDSOCKETBIND:
						{
							int result = bind((int)msg->hashRef, (struct sockaddr *)msg->message, (size_t)sizeof(struct sockaddr_in));
							if(result) msg->message = NULL;
							ReplyMsg((struct Message *)msg);
						}
						break;
				}
			}
		}

		CloseLibrary(SocketBase);
	}
#endif
	runSockets = 0;
}


/**
 *
 */

