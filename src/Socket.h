/**
 * File:		Socket.h
 *
 * Function: Declaration of methods and vars for
 *				 Socket.cpp
 */

#ifndef JAVA_SOCKET_H
#define JAVA_SOCKET_H

void initSockets();
void stopSockets();

extern int runSockets;
extern Library *SocketBase;

void addMessage(struct Message *);

void signalSockets(struct Message *);

void socketThread(void);

#endif