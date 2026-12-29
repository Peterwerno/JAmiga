/*
 * File:    java-net/netserver.h
 * Project: JAmiga
 *
 * Copyright (C) 2026 Peter Werno
 *
 * This library is free software; you can redistribute it and/or
 * modify it under the terms of the GNU Lesser General Public
 * License as published by the Free Software Foundation; either
 * version 2.1 of the License, or (at your option) any later version.
 *
 * This library is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 * Lesser General Public License for more details.
 *
 * You should have received a copy of the GNU Lesser General Public
 * License along with this library; if not, see
 * <https://www.gnu.org/licenses/>.
 *
 * Peter Werno <pwerno@gmx.de>
 *
 */

/*
 * The network process.
 *
 * A socket of bsdsocket.library belongs to the process that made it, but
 * the threads of a Java program share theirs: one accepts connections,
 * others read from them, and a third one closes them. So a process of its
 * own has all sockets. The threads send it requests (struct NetRequest),
 * and it does what is possible at once. What has to wait goes on a list
 * until WaitSelect() tells that the socket is ready, so no request holds up
 * another one.
 */

#ifndef JAMIGA_NETSERVER_H
#define JAMIGA_NETSERVER_H

#include <exec/types.h>
#include <exec/ports.h>

#define NET_SOCKET	1	/* value: 1 = TCP, 0 = UDP; result: the socket */
#define NET_CONNECT	2	/* address, port */
#define NET_BIND	3	/* address, port */
#define NET_LISTEN	4	/* value: backlog */
#define NET_ACCEPT	5	/* result: the new socket; address, port are filled in */
#define NET_READ	6	/* data, length; result: bytes, 0 = end */
#define NET_WRITE	7	/* data, length: all of it */
#define NET_SENDTO	8	/* data, length, address, port */
#define NET_RECEIVE	9	/* data, length; value: 1 = the packet stays; address, port are filled in */
#define NET_AVAILABLE	10
#define NET_CLOSE	11
#define NET_SHUTDOWN	12	/* value: 0 = reading, 1 = writing */
#define NET_GETOPTION	13	/* option; value is filled in */
#define NET_SETOPTION	14	/* option, value */
#define NET_NAME	15	/* value: 0 = own, 1 = other end; address, port are filled in */
#define NET_GROUP	16	/* address (group), port: unused, option: 1 = join, 0 = leave, value: address of the interface */
#define NET_CANCEL	17	/* data: a request that has to come back at once */
#define NET_FINISH	20	/* the end of a NET_CONNECT that did not wait */
#define NET_SELECT	21	/* data: struct NetSelect[length], value: id; result: how many are ready */
#define NET_WAKE	22	/* value: id; that NET_SELECT ends, or the next one of this id */
#define NET_QUIT	18
#define NET_FORGET	19	/* closes all sockets of the owner */

/* results: these or minus the errno of the TCP/IP stack
   (numbers known to de.jamiga.io.Net, too) */
#define NET_ERROR_TIMEOUT	(-1000)
#define NET_ERROR_NOSTACK	(-1001)
#define NET_ERROR_MEMORY	(-1002)
#define NET_ERROR_CLOSED	(-1003)
#define NET_ERROR_WOULDBLOCK	(-1005)	/* timeout -1 */
/* only inside of the library */
#define NET_ERROR_CANCELLED	(-1004)

/* What NET_SELECT waits for (numbers known to de.jamiga.io.Net) */
#define NET_READY_READ		1	/* also: a connection for NET_ACCEPT */
#define NET_READY_WRITE		2
#define NET_READY_CONNECT	4	/* NET_CONNECT has ended, or failed */

struct NetSelect {
	LONG		socket;
	LONG		ops;		/* becomes what is possible */
};

struct NetRequest {
	struct Message	message;	/* must be first */
	LONG		command;
	LONG		socket;
	APTR		owner;		/* the program (VM) that asks */
	UBYTE		*data;
	LONG		length;
	ULONG		address;
	LONG		port;
	LONG		option;
	LONG		value;
	LONG		timeout;	/* milliseconds, 0: none, -1: do not wait. NET_WRITE writes a part then */
	LONG		result;
	/* for the process; these stay when a request is cancelled and sent again */
	LONG		done;		/* bytes written so far, or: connect() was called */
	ULONG		deadline;	/* in ticks, if timeout */
	LONG		hasDeadline;
};

/* Sends a request and waits for the answer. poll(data) is called when a
   CTRL-E arrives (it does not return when the thread has to end) */
LONG NetCall(struct NetRequest *request, void (*poll)(void *), void *data);

/* The program has ended: closes what it has left open */
void NetForget(APTR owner);

/* Before the last user closes the library */
void NetInit(void);
void NetStop(void);

#endif /* JAMIGA_NETSERVER_H */
