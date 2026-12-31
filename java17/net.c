/*
 * File:    java17/net.c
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
 * The network: java.net and the channels of java.nio. The sockets are in the
 * process of java-net/netserver.c, the same as in the version for Java 1.4.
 * OpenJDK wants numbers for them (as for files), pipes and epoll. The last
 * two are made here: they need no TCP/IP stack.
 */

#include "java17.h"
#include "threads.h"
#include <stdio.h>
#include <strings.h>
#include "java-net/netserver.h"
#include "java-net/de_jamiga_io_Net.h"

/* IOStatus */
#define IO_EOF (-1)
#define IO_UNAVAILABLE (-2)
#define IO_INTERRUPTED (-3)
#define IO_THROWN (-5)

/* as in <poll.h>, and the same for epoll */
#define P_IN 1
#define P_OUT 4
#define P_ERROR 8
#define P_HANGUP 16
#define P_INVALID 32
#define P_ONCE 0x40000000

/* errno of the TCP/IP stacks (4.4BSD) */
#define E_PIPE 32
#define E_NETUNREACH 51
#define E_CONNRESET 54
#define E_NOTCONN 57
#define E_TIMEDOUT 60
#define E_CONNREFUSED 61
#define E_HOSTUNREACH 65

/* What a number stands for (those of files are small) */
#define IS_SOCKET 0x40000000		/* with the place in sockets[] and, * 64, how often it was used */
#define IS_PIPE 0x20000000		/* with the place in pipes[] * 2, + 1: the end for writing */
#define IS_POLL 0x10000000		/* with the place in polls[] */

#define SOCKETS 64
static struct Socket {
	long number;			/* for Java, 0: free */
	long net;			/* for the network process */
	long uses;
	char waits;			/* read() and so on wait until there is something */
	char connects;
	char listens;
} sockets[SOCKETS];

#define PIPES 128
#define PIPE_SIZE 4096
static struct Pipe {
	char *data;			/* NULL: free */
	short from, count;
	char reads, writes;		/* the ends that are open; 2: about to be closed */
	char event;			/* one end only, for EventFD */
	char whole;			/* write() waits until there was room for all */
} pipes[PIPES];

#define POLLS 32
#define POLL_LIMIT 128		/* 64 sockets and some pipes */
static struct Poll {
	struct Wish {
		long number, events, ready;
	} *wishes;
	short count, size;
	char open;
} polls[POLLS];

/* The threads in Poll(): all look again when a pipe or a list has changed */
static struct Waiter {
	struct Waiter *next;
	struct Task *task;
} *waiters;

static void Changed(void) {
	struct Waiter *w;

	Forbid();
	for(w = waiters; w; w = w->next) Signal(w->task, SIGBREAKF_CTRL_E);
	Permit();
}

/* --- errors --- */

static const struct Problem {
	short number;
	const char *text, *exception;
} problems[] = {
	{ 9, "Bad file descriptor", NULL },
	{ 13, "Permission denied", "java/net/BindException" },
	{ 22, "Invalid argument", NULL },
	{ 24, "Too many open files", NULL },
	{ E_PIPE, "Broken pipe", NULL },
	{ 40, "Message too long", NULL },
	{ 42, "Protocol not available", NULL },
	{ 45, "Operation not supported", NULL },
	{ 47, "Protocol family unavailable", NULL },
	{ 48, "Address already in use", "java/net/BindException" },
	{ 49, "Cannot assign requested address", "java/net/BindException" },
	{ 50, "Network is down", NULL },
	{ E_NETUNREACH, "Network is unreachable", NULL },
	{ 53, "Software caused connection abort", NULL },
	{ E_CONNRESET, "Connection reset by peer", NULL },
	{ 55, "No buffer space available", NULL },
	{ 56, "Transport endpoint is already connected", NULL },
	{ E_NOTCONN, "Transport endpoint is not connected", "java/net/ConnectException" },
	{ E_TIMEDOUT, "Connection timed out", "java/net/ConnectException" },
	{ E_CONNREFUSED, "Connection refused", "java/net/ConnectException" },
	{ 64, "Host is down", "java/net/NoRouteToHostException" },
	{ E_HOSTUNREACH, "No route to host", "java/net/NoRouteToHostException" },
};

static const char noStack[] = "no TCP/IP stack (bsdsocket.library)";

/* result: of NetCall(). data: reading and writing throw IOExceptions */
static void Fail(JNIEnv *env, long result, int data) {
	const char *exception = data ? "java/io/IOException" : "java/net/SocketException", *text = NULL;
	char number[30];
	int i;

	if(result == NET_ERROR_NOSTACK) text = noStack;
	else if(result == NET_ERROR_MEMORY) text = "Cannot allocate memory";
	else if(result == NET_ERROR_CLOSED) text = "Socket closed";
	else if(result == NET_ERROR_TIMEOUT) text = "Connection timed out";
	for(i = 0; i < COUNT(problems); i++) if(problems[i].number == -result) {
		text = problems[i].text;
		if(problems[i].exception && !data) exception = problems[i].exception;
	}
	if(!text) {
		sprintf(number, "Error %ld", -result);
		text = number;
	}
	RaiseException(env, exception, text);
}

/* --- the network process --- */

/* What the VM does at its end: NetForget() and NetStop() */
static void Prepare(JNIEnv *env) {
	static int done;

	if(done) return;
	RegisterLibrary((JavaVM *)(*env)->reserved0, "javanet");
	done = 1;
}

static void AddWaiter(struct Waiter *w) {
	Forbid();
	w->next = waiters;
	waiters = w;
	Permit();
}

/* The one of this thread, NULL: it has none */
static struct Waiter *RemoveWaiter(void) {
	struct Task *me = FindTask(NULL);
	struct Waiter **w, *found;

	Forbid();
	for(w = &waiters; *w && (*w)->task != me; w = &(*w)->next) ;
	found = *w;
	if(found) *w = found->next;
	Permit();
	return found;
}

/* A thread that waits here can be ended by the VM (then this does not return) */
static void Poll(void *data) {
	JNIEnv *env = (JNIEnv *)data;
	void (*poll)(JNIEnv *) = (void (*)(JNIEnv *))(*env)->reserved2;
	struct Waiter *waiter;

	if(!poll) return;
	waiter = RemoveWaiter();
	poll(env);
	if(waiter) AddWaiter(waiter);
}

static long Call(JNIEnv *env, struct NetRequest *request, long command, long socket, long timeout) {
	Prepare(env);
	request->command = command;
	request->socket = socket;
	request->timeout = timeout;
	request->owner = (*(JavaVM *)(*env)->reserved0)->reserved2;
	return NetCall(request, Poll, env);
}

/* The entry of a number, NULL: it is no socket, or closed */
static struct Socket *FindSocket(long number) {
	struct Socket *s = &sockets[number & (SOCKETS - 1)];

	if(number < 0 || !(number & IS_SOCKET) || s->number != number) return NULL;
	return s;
}

static struct Pipe *FindPipe(long number) {
	struct Pipe *p = &pipes[(number >> 1) & (PIPES - 1)];

	if(number < 0 || (number & IS_SOCKET) || !(number & IS_PIPE) || !p->data) return NULL;
	return (number & 1 ? p->writes : p->reads) ? p : NULL;
}

int Java17IsNet(long number) { return number >= IS_POLL; }

static unsigned long *NumberOf(JNIEnv *env, jobject descriptor) {
	static jfieldID id = 0;

	if(!id) id = (*env)->GetFieldID(env, (*env)->FindClass(env, "java/io/FileDescriptor"), "fd", "I");
	return &FIELD(descriptor, id);
}

/* The socket of a FileDescriptor, NULL: exception */
static struct Socket *SocketOf(JNIEnv *env, jobject descriptor) {
	struct Socket *s = FindSocket(*NumberOf(env, descriptor));

	if(!s) Fail(env, NET_ERROR_CLOSED, 0);
	return s;
}

/* A number for a new socket of the network process, or an error */
static long NewSocket(JNIEnv *env, long net) {
	struct NetRequest request;
	struct Socket *s = sockets;

	Forbid();
	while(s < sockets + SOCKETS && s->number) s++;
	if(s < sockets + SOCKETS) {
		s->uses = (s->uses & 0xFFFFF) + 1;
		s->number = IS_SOCKET | (s->uses * SOCKETS + (s - sockets));
		s->net = net;
		s->waits = 1;
		s->connects = s->listens = 0;
	}
	Permit();
	if(s < sockets + SOCKETS) return s->number;
	Call(env, &request, NET_CLOSE, net, 0);
	return -24;
}

/* The result of something that reads or writes */
static long Moved(JNIEnv *env, long result) {
	if(result >= 0) return result;
	if(result == NET_ERROR_WOULDBLOCK) return IO_UNAVAILABLE;
	// (another thread has closed it: the caller looks)
	if(result == NET_ERROR_CLOSED) return IO_INTERRUPTED;
	Fail(env, result, 1);
	return IO_THROWN;
}

/* --- pipes --- */

/* Numbers for a new pipe, or -1. The other end is the number + 1 */
static long NewPipe(JNIEnv *env, int event) {
	char *data = malloc(PIPE_SIZE);
	int i;

	Forbid();
	for(i = 0; data && i < PIPES; i++) if(!pipes[i].data) {
		memset(pipes + i, 0, sizeof(struct Pipe));
		pipes[i].data = data;
		pipes[i].reads = 1;
		pipes[i].writes = !event;
		pipes[i].event = event;
		break;
	}
	Permit();
	if(data && i < PIPES) return IS_PIPE | (i * 2);
	free(data);
	RaiseException(env, "java/io/IOException", data ? "Too many open files" : "Cannot allocate memory");
	return -1;
}

static void ClosePipe(long number) {
	struct Pipe *p = FindPipe(number);
	char *data = NULL;

	if(!p) return;
	Forbid();
	if(number & 1) p->writes = 0;
	else p->reads = 0;
	if(!p->reads && !p->writes) {
		data = p->data;
		p->data = NULL;
	}
	Permit();
	free(data);
	Changed();
}

static long ReadPipe(struct Pipe *p, char *to, long length) {
	long n = 0, part;

	Forbid();
	while(p->count && n < length) {
		part = PIPE_SIZE - p->from;
		if(part > p->count) part = p->count;
		if(part > length - n) part = length - n;
		memcpy(to + n, p->data + p->from, part);
		p->from = (p->from + part) % PIPE_SIZE;
		p->count -= part;
		n += part;
	}
	Permit();
	if(n) Changed();
	if(n || !length) return n;
	return p->writes || p->event ? IO_UNAVAILABLE : IO_EOF;
}

static long WritePipe(struct Pipe *p, const char *from, long length) {
	long n = 0, part, to;

	if(!p->reads) return -E_PIPE;
	Forbid();
	while(p->count < PIPE_SIZE && n < length) {
		to = (p->from + p->count) % PIPE_SIZE;
		part = to < p->from ? p->from - to : PIPE_SIZE - to;
		if(part > length - n) part = length - n;
		memcpy(p->data + to, from + n, part);
		p->count += part;
		n += part;
	}
	Permit();
	if(n) Changed();
	return n || !length ? n : IO_UNAVAILABLE;
}

/* What of this is possible now with a pipe */
static long PipeReady(long number, long events) {
	struct Pipe *p = FindPipe(number);

	if(!p) return P_INVALID;
	if((number & 1 ? p->writes : p->reads) == 2) return P_HANGUP;
	if(number & 1) return !p->reads ? P_ERROR : p->count < PIPE_SIZE ? events & P_OUT : 0;
	if(p->count) return events & P_IN;
	return p->writes || p->event ? 0 : P_HANGUP;
}

/* --- waiting --- */

/* In milliseconds, in steps of 20 */
static jlong Now(void) {
	struct DateStamp now;

	DateStamp(&now);
	return ((jlong)now.ds_Days * 1440 + now.ds_Minute) * 60000 + now.ds_Tick * 20;
}

/**
 * Waits until one of these is ready
 *
 * @param wishes number and events; ready becomes what is ready (poll() of Unix)
 * @param set the wishes come from here instead, and may change meanwhile
 * @param timeout milliseconds, 0: does not wait, -1: for ever
 * @return how many are ready, or an error of the network (less than 0)
 */
static long WaitFor(JNIEnv *env, struct Wish *wishes, int count, struct Poll *set, jlong timeout) {
	struct NetSelect select[SOCKETS];
	struct Wish *owner[SOCKETS];
	struct Waiter me;
	struct NetRequest request;
	struct Java17Timer timer;
	jlong end = timeout > 0 ? Now() + timeout : 0, left = timeout;
	ULONG signal;
	long ready = 0, rc;
	int i, n;

	me.task = FindTask(NULL);
	AddWaiter(&me);
	for(;;) {
		if(set) {
			// (epoll: the list of the caller is as long as the set can get)
			Forbid();
			count = set->open ? set->count : 0;
			if(count > POLL_LIMIT) count = POLL_LIMIT;
			memcpy(wishes, set->wishes, count * sizeof(struct Wish));
			Permit();
		}
		for(i = n = 0; i < count; i++) {
			struct Wish *wish = wishes + i;
			struct Socket *s;

			wish->ready = 0;
			if(set && !(wish->events & (P_IN | P_OUT))) continue;
			s = FindSocket(wish->number);
			if(!s) {
				// (a file is always ready)
				wish->ready = Java17IsNet(wish->number) ? PipeReady(wish->number, wish->events) :
					Java17File(wish->number) ? wish->events & (P_IN | P_OUT) : wish->number < 0 ? 0 : P_INVALID;
				if(set) wish->ready &= ~P_INVALID;
				if(wish->ready) ready++;
				continue;
			}
			if(n == SOCKETS || !(wish->events & (P_IN | P_OUT))) continue;
			select[n].socket = s->net;
			select[n].ops = (wish->events & P_IN ? NET_READY_READ : 0) |
				(wish->events & P_OUT ? NET_READY_WRITE | (s->connects ? NET_READY_CONNECT : 0) : 0);
			owner[n++] = wish;
		}
		if(n) {
			request.data = (UBYTE *)select;
			request.length = n;
			request.value = 0;
			rc = Call(env, &request, NET_SELECT, 0, ready || !timeout ? -1 : timeout < 0 ? 0 : left > 0x7FFFFFF ? 0x7FFFFFF : left);
			if(rc < 0) {
				ready = rc;
				break;
			}
			for(i = 0; rc && i < n; i++) {
				if(select[i].ops & NET_READY_READ) owner[i]->ready |= P_IN;
				if(select[i].ops & (NET_READY_WRITE | NET_READY_CONNECT)) owner[i]->ready |= P_OUT;
				if(owner[i]->ready) ready++;
			}
		}
		if(ready || !timeout) break;
		if(timeout > 0) {
			left = end - Now();
			if(left <= 0) break;
		}
		if(n) continue;

		// Only pipes: a signal or the time
		signal = timeout > 0 ? Java17StartTimer(&timer, (struct VMThread *)(*env)->reserved1, left * 1000) : 0;
		if(signal || timeout < 0) Wait(SIGBREAKF_CTRL_E | signal);
		if(signal) Java17StopTimer(&timer);
		Poll(env);
	}
	RemoveWaiter();
	return ready;
}

static struct Poll *FindPoll(long number) {
	struct Poll *p = &polls[number & (POLLS - 1)];

	return number >= IS_POLL && number < IS_PIPE && p->open ? p : NULL;
}

/* close() of Unix takes a file out of the lists */
static void Forget(long number) {
	int i, k;

	Forbid();
	for(i = 0; i < POLLS; i++) if(polls[i].open)
		for(k = 0; k < polls[i].count; k++) if(polls[i].wishes[k].number == number) polls[i].wishes[k--] = polls[i].wishes[--polls[i].count];
	Permit();
}

void Java17CloseNet(JNIEnv *env, long number) {
	struct Socket *s = FindSocket(number);
	struct Poll *p = FindPoll(number);
	struct NetRequest request;
	struct Wish *wishes = NULL;

	if(p) {
		Forbid();
		p->open = 0;
		wishes = p->wishes;
		memset(p, 0, sizeof(*p));
		Permit();
		free(wishes);
		Changed();
		return;
	}
	Forget(number);
	if(!s) ClosePipe(number);
	else {
		Call(env, &request, NET_CLOSE, s->net, 0);
		// Then its place is free. (Another thread may have been faster, and
		// there is a new one now)
		Forbid();
		if(s->number == number) s->number = 0;
		Permit();
	}
}

/* Another thread may be waiting for it, and has to come back. (A socket is
   closed then: its number does not come again) */
void Java17EndNet(JNIEnv *env, long number) {
	struct Pipe *p = FindPipe(number);

	if(!p) {
		Java17CloseNet(env, number);
		return;
	}
	if(number & 1) p->writes = 2;
	else p->reads = 2;
	Changed();
}

/* Channels: read(), write() of sun.nio.ch for what is no file */
long Java17MoveNet(JNIEnv *env, long number, void *data, long length, int writes) {
	struct Socket *s = FindSocket(number);
	struct Pipe *p = FindPipe(number);
	struct NetRequest request;
	long n;

	if(p) {
		if(!writes) return ReadPipe(p, data, length);
		n = WritePipe(p, data, length);
		while(p->whole && n >= 0 && n < length) {
			struct Wish room = { number, P_OUT };
			long more;

			WaitFor(env, &room, 1, NULL, -1);
			if(FindPipe(number) != p || p->writes == 2) break;
			more = WritePipe(p, (char *)data + n, length - n);
			if(more == -E_PIPE) n = more;
			else if(more > 0) n += more;
		}
		return n == -E_PIPE ? Moved(env, n) : n;
	}
	if(!s) return Moved(env, NET_ERROR_CLOSED);
	// (0 would be the end)
	if(!length) return 0;
	request.data = data;
	request.length = length;
	n = Call(env, &request, writes ? NET_WRITE : NET_READ, s->net, s->waits ? 0 : -1);
	if(!writes && n == -E_CONNRESET) {
		RaiseException(env, "sun/net/ConnectionResetException", "Connection reset");
		return IO_THROWN;
	}
	return !writes && !n ? IO_EOF : Moved(env, n);
}

static long MoveParts(JNIEnv *env, long number, unsigned long *part, int count, int writes) {
	long n = 0, all = 0;
	int i;

	for(i = 0; i < count; i++, part += 2) {
		if(!part[1]) continue;
		// Only the first part may wait
		if(all && !writes) {
			struct Wish more = { number, P_IN };
			if(WaitFor(env, &more, 1, NULL, 0) <= 0) break;
		}
		n = Java17MoveNet(env, number, (void *)part[0], part[1], writes);
		if(n > 0) all += n;
		if(n != (long)part[1]) break;
	}
	return all ? all : n;
}

long Java17MoveNetParts(JNIEnv *env, long number, unsigned long *parts, int count, int writes) { return MoveParts(env, number, parts, count, writes); }

/* read0(FileDescriptor, long address, int length) */
static NATIVE(SocketRead) { RESULT(Java17MoveNet(env, *NumberOf(env, OBJ(0)), (void *)ARG(2), ARG(3), 0)); }
static NATIVE(SocketReadAll) { RESULTLONG(MoveParts(env, *NumberOf(env, OBJ(0)), (unsigned long *)ARG(2), ARG(3), 0)); }

/* Packets: all parts are one of them */
static void Packet(JNIEnv *env, struct MethodFrame *frame, int writes) {
	struct Socket *s = SocketOf(env, OBJ(0));
	unsigned long *part = (unsigned long *)ARG(2);
	struct NetRequest request;
	long n, left, length = 0;
	int i, count = ARG(3);
	char *data, *p;

	if(!s) return;
	for(i = 0; i < count; i++) length += part[i * 2 + 1];
	if(length > 65536) length = 65536;
	p = data = malloc(length ? length : 1);
	if(!data) {
		RaiseException(env, "java/lang/OutOfMemoryError", NULL);
		return;
	}
	for(i = 0; writes && i < count; p += part[i * 2 + 1], i++) {
		if(p + part[i * 2 + 1] > data + length) break;
		memcpy(p, (void *)part[i * 2], part[i * 2 + 1]);
	}
	request.data = (UBYTE *)data;
	request.length = length;
	n = Call(env, &request, writes ? NET_WRITE : NET_READ, s->net, s->waits ? 0 : -1);
	for(i = 0, left = n; !writes && left > 0 && i < count; i++) {
		long size = left < (long)part[i * 2 + 1] ? left : (long)part[i * 2 + 1];
		memcpy((void *)part[i * 2], p, size);
		p += size;
		left -= size;
	}
	free(data);
	if(n == -E_CONNREFUSED) RaiseException(env, "java/net/PortUnreachableException", NULL);
	else RESULTLONG(Moved(env, n));
}

static void OnePacket(JNIEnv *env, struct MethodFrame *frame, int writes) {
	struct Socket *s = SocketOf(env, OBJ(0));
	struct NetRequest request;
	long n;

	if(!s) return;
	request.data = (UBYTE *)ARG(2);
	request.length = ARG(3);
	n = Call(env, &request, writes ? NET_WRITE : NET_READ, s->net, s->waits ? 0 : -1);
	if(n == -E_CONNREFUSED) RaiseException(env, "java/net/PortUnreachableException", NULL);
	else RESULT(Moved(env, n));
}

static NATIVE(PacketRead) { OnePacket(env, frame, 0); }
static NATIVE(PacketWrite) { OnePacket(env, frame, 1); }
static NATIVE(PacketReadAll) { Packet(env, frame, 0); }
static NATIVE(PacketWriteAll) { Packet(env, frame, 1); }

/* FileDispatcherImpl.dup0(FileDescriptor new, FileDescriptor): the second gets
   the socket of the first. They change places, the caller closes the first */
static NATIVE(Replace) {
	struct Socket *a = SocketOf(env, OBJ(0)), *b = a ? SocketOf(env, OBJ(1)) : NULL;
	long net;

	if(!b) return;
	Forbid();
	net = a->net;
	a->net = b->net;
	b->net = net;
	Permit();
}

/* An address in memory, see NativeSocketAddress: 2 bytes AF_INET, 2 the port, 4 the address */
#define ADDRESS_SIZE 16
#define FAMILY_IP4 2

/* receive0(FileDescriptor, long address, int length, long sender, boolean connected) */
static NATIVE(PacketReceive) {
	struct Socket *s = SocketOf(env, OBJ(0));
	struct NetRequest request;
	unsigned short *from = (unsigned short *)ARG(5);
	long n;

	if(!s) return;
	request.data = (UBYTE *)ARG(2);
	request.length = ARG(3);
	request.value = 0;
	n = Call(env, &request, NET_RECEIVE, s->net, s->waits ? 0 : -1);
	if(n == -E_CONNREFUSED) {
		if(ARG(6)) {
			RaiseException(env, "java/net/PortUnreachableException", NULL);
			return;
		}
		n = NET_ERROR_WOULDBLOCK;
	}
	if(n >= 0) {
		from[0] = FAMILY_IP4;
		from[1] = request.port;
		*(ULONG *)(from + 2) = request.address;
	}
	RESULT(Moved(env, n));
}

/* send0(FileDescriptor, long address, int length, long target, int its length) */
static NATIVE(PacketSend) {
	struct Socket *s = SocketOf(env, OBJ(0));
	struct NetRequest request;
	unsigned short *to = (unsigned short *)ARG(5);
	long n;

	if(!s) return;
	request.data = (UBYTE *)ARG(2);
	request.length = ARG(3);
	request.port = to[1];
	request.address = *(ULONG *)(to + 2);
	n = Call(env, &request, NET_SENDTO, s->net, s->waits ? 0 : -1);
	if(n == -E_CONNREFUSED) RaiseException(env, "java/net/PortUnreachableException", NULL);
	else RESULT(Moved(env, n));
}

/* BSD forgets the other end first, and then has nothing to say about 0.0.0.0 */
static NATIVE(PacketDisconnect) {
	struct Socket *s = SocketOf(env, OBJ(0));
	struct NetRequest request;

	if(!s) return;
	request.address = request.port = 0;
	Call(env, &request, NET_CONNECT, s->net, -1);
}

static NATIVE(FamilyIP4) { RESULT(FAMILY_IP4); }
static NATIVE(FamilyIP6) { RESULT(24); }
static NATIVE(Two) { RESULT(2); }
static NATIVE(Four) { RESULT(4); }
static NATIVE(Eight) { RESULT(8); }
static NATIVE(SixteenBytes) { RESULT(ADDRESS_SIZE); }
static NATIVE(TwentyFour) { RESULT(24); }
static NATIVE(TwentyEight) { RESULT(28); }

/* --- addresses --- */

/* The number in an InetAddress; 0 with an exception for one of IPv6 */
static int AddressOf(JNIEnv *env, jobject address, struct NetRequest *request) {
	static jfieldID holderID = 0, addressID, familyID;
	jobject holder;

	if(!address) {
		RaiseException(env, "java/lang/NullPointerException", "inet addr argument");
		return 0;
	}
	if(!holderID) {
		jclass clazz = (*env)->FindClass(env, "java/net/InetAddress$InetAddressHolder");
		addressID = (*env)->GetFieldID(env, clazz, "address", "I");
		familyID = (*env)->GetFieldID(env, clazz, "family", "I");
		holderID = (*env)->GetFieldID(env, (*env)->FindClass(env, "java/net/InetAddress"), "holder", "Ljava/net/InetAddress$InetAddressHolder;");
	}
	holder = (jobject)FIELD(address, holderID);
	if(FIELD(holder, familyID) != 1) {
		Fail(env, -47, 0);
		return 0;
	}
	request->address = FIELD(holder, addressID);
	return 1;
}

static jobject NewAddress(JNIEnv *env, jstring host, ULONG address) {
	jclass clazz = (*env)->FindClass(env, "java/net/Inet4Address");

	if(!clazz) return NULL;
	if(!(CLASS(clazz)->status & CLASS_STATUS_INITIALIZED)) InitializeClass(env, (HEAPHANDLE)clazz);
	return (*env)->NewObject(env, clazz, (*env)->GetMethodID(env, clazz, "<init>", "(Ljava/lang/String;I)V"), host, (jint)address);
}

static ULONG ArrayAddress(jobject bytes) { return bytes && LENGTH(bytes) == 4 ? *(ULONG *)ELEMENTS(bytes) : 0; }

/* getLocalHostName() */
static NATIVE(LocalName) {
	jstring name;

	Prepare(env);
	name = Java_de_jamiga_io_Net_hostName(env, NULL);
	RESULT(name ? name : (*env)->NewStringUTF(env, "localhost"));
}

static ULONG OwnAddress(JNIEnv *env) {
	ULONG address = Java_de_jamiga_io_Net_hostAddress(env, NULL);

	return address ? address : 0x7F000001;
}

/* lookupAllHostAddr(String): one that does not know its own name still finds itself */
static NATIVE(LookUp) {
	jclass clazz = (*env)->FindClass(env, "java/net/InetAddress");
	jintArray found;
	jobjectArray result;
	jstring own;
	const char *name, *ownName;
	char text[300];
	long i, n = 0;

	if(!OBJ(1)) {
		RaiseException(env, "java/lang/NullPointerException", "host argument is null");
		return;
	}
	Prepare(env);
	found = (*env)->NewIntArray(env, 16);
	name = (*env)->GetStringUTFChars(env, OBJ(1), NULL);
	if(!found || !name) return;
	if(!strcasecmp(name, "localhost")) {
		((ULONG *)ELEMENTS(found))[0] = 0x7F000001;
		n = 1;
	}
	else n = Java_de_jamiga_io_Net_lookup(env, NULL, OBJ(1), found);
	if(n == 0 && (own = Java_de_jamiga_io_Net_hostName(env, NULL)) != NULL) {
		ownName = (*env)->GetStringUTFChars(env, own, NULL);
		if(ownName && !strcasecmp(name, ownName)) {
			((ULONG *)ELEMENTS(found))[0] = OwnAddress(env);
			n = 1;
		}
		if(ownName) (*env)->ReleaseStringUTFChars(env, own, ownName);
	}
	if(n <= 0) {
		text[0] = 0;
		strncat(text, name, 200);
		strcat(text, ": ");
		strcat(text, n ? noStack : "Name or service not known");
	}
	(*env)->ReleaseStringUTFChars(env, OBJ(1), name);
	if(n <= 0) {
		RaiseException(env, "java/net/UnknownHostException", text);
		return;
	}
	result = (*env)->NewObjectArray(env, n, clazz, NULL);
	if(!result) return;
	for(i = 0; i < n; i++) ((jobject *)ELEMENTS(result))[i] = NewAddress(env, OBJ(1), ((ULONG *)ELEMENTS(found))[i]);
	RESULT(result);
}

/* getHostByAddr(byte[]) */
static NATIVE(NameOfAddress) {
	jstring name;

	Prepare(env);
	name = Java_de_jamiga_io_Net_lookupName(env, NULL, ArrayAddress(OBJ(1)));
	if(name) RESULT(name);
	else RaiseException(env, "java/net/UnknownHostException", NULL);
}

/* isReachable0(byte[] address, int timeout, byte[] interface, int ttl): the
   port "echo" answers or says that nobody is there */
static NATIVE(Reachable) {
	struct NetRequest request;
	long s, rc;

	request.value = 1;
	s = Call(env, &request, NET_SOCKET, 0, 0);
	if(s < 0) {
		RESULT(0);
		return;
	}
	request.address = ArrayAddress(OBJ(1));
	request.port = 7;
	rc = Call(env, &request, NET_CONNECT, s, (long)ARG(2) > 0 ? ARG(2) : -1);
	Call(env, &request, NET_CLOSE, s, 0);
	RESULT(rc >= 0 || rc == -E_CONNREFUSED);
}

/* --- NetworkInterface: the computer itself and, if it has one, the way out --- */

static jobject NewInterface(JNIEnv *env, int index) {
	jclass clazz = (*env)->FindClass(env, "java/net/NetworkInterface");
	ULONG own = OwnAddress(env);
	jobject result;
	jobjectArray list;
	jstring name;

	if(index < 1 || index > (own == 0x7F000001 ? 1 : 2)) return NULL;
	list = (*env)->NewObjectArray(env, 1, (*env)->FindClass(env, "java/net/InetAddress"), NULL);
	if(!list) return NULL;
	((jobject *)ELEMENTS(list))[0] = NewAddress(env, NULL, index == 1 ? 0x7F000001 : own);
	name = (*env)->NewStringUTF(env, index == 1 ? "lo0" : "net0");
	result = (*env)->NewObject(env, clazz, (*env)->GetMethodID(env, clazz, "<init>", "(Ljava/lang/String;I[Ljava/net/InetAddress;)V"), name, (jint)index, list);
	if(!result) return NULL;
	(*env)->SetObjectField(env, result, (*env)->GetFieldID(env, clazz, "displayName", "Ljava/lang/String;"), name);
	list = (*env)->NewObjectArray(env, 0, (*env)->FindClass(env, "java/net/InterfaceAddress"), NULL);
	(*env)->SetObjectField(env, result, (*env)->GetFieldID(env, clazz, "bindings", "[Ljava/net/InterfaceAddress;"), list);
	list = (*env)->NewObjectArray(env, 0, clazz, NULL);
	(*env)->SetObjectField(env, result, (*env)->GetFieldID(env, clazz, "childs", "[Ljava/net/NetworkInterface;"), list);
	return result;
}

static NATIVE(AllInterfaces) {
	jobject found[2];
	jobjectArray result;
	jstring name;
	int n;

	Prepare(env);
	// (without a stack there are none)
	name = Java_de_jamiga_io_Net_hostName(env, NULL);
	if(!name) {
		RESULT(0);
		return;
	}
	for(n = 0; n < 2 && (found[n] = NewInterface(env, n + 1)) != NULL; n++) ;
	result = (*env)->NewObjectArray(env, n, (*env)->FindClass(env, "java/net/NetworkInterface"), NULL);
	if(!result) return;
	while(n--) ((jobject *)ELEMENTS(result))[n] = found[n];
	RESULT(result);
}

static NATIVE(InterfaceByName) {
	const char *name = (*env)->GetStringUTFChars(env, OBJ(0), NULL);
	int index = !name ? 0 : !strcmp(name, "lo0") ? 1 : !strcmp(name, "net0") ? 2 : 0;

	if(name) (*env)->ReleaseStringUTFChars(env, OBJ(0), name);
	Prepare(env);
	RESULT(NewInterface(env, index));
}

static NATIVE(InterfaceByIndex) {
	Prepare(env);
	RESULT(NewInterface(env, ARG(0)));
}

static int IndexOf(JNIEnv *env, jobject address) {
	struct NetRequest request;

	if(!address || !AddressOf(env, address, &request)) {
		(*env)->ExceptionClear(env);
		return 0;
	}
	Prepare(env);
	return request.address == 0x7F000001 ? 1 : request.address == OwnAddress(env) ? 2 : 0;
}

static NATIVE(InterfaceOfAddress) { RESULT(NewInterface(env, IndexOf(env, OBJ(0)))); }
static NATIVE(IsOwnAddress) { RESULT(IndexOf(env, OBJ(0)) != 0); }
static NATIVE(IsLoopback) { RESULT(ARG(1) == 1); }
static NATIVE(PacketLimit) { RESULT(1500); }

/* --- sun.nio.ch.Net --- */

static NATIVE(MinusOne) { RESULT(-1); }
static NATIVE(NotAvailable) { RESULT(IO_UNAVAILABLE); }
static NATIVE(EventIn) { RESULT(P_IN); }
static NATIVE(EventOut) { RESULT(P_OUT); }
static NATIVE(EventError) { RESULT(P_ERROR); }
static NATIVE(EventHangup) { RESULT(P_HANGUP); }
static NATIVE(EventInvalid) { RESULT(P_INVALID); }

/* socket0(boolean preferIPv6, boolean stream, boolean reuse, boolean fastLoopback) */
static NATIVE(SocketNew) {
	struct NetRequest request;
	long s, on;

	request.value = ARG(1) != 0;
	s = Call(env, &request, NET_SOCKET, 0, 0);
	if(s < 0) {
		Fail(env, s, 0);
		return;
	}
	if(ARG(2)) {
		// (a server can start again at once)
		request.option = 4;
		request.value = on = 1;
		Call(env, &request, NET_SETOPTION, s, 0);
	}
	s = NewSocket(env, s);
	if(s < 0) Fail(env, s, 0);
	else RESULT(s);
}

/* The end of a method without a result */
static void Done(JNIEnv *env, long result) { if(result < 0) Fail(env, result, 0); }

static NATIVE(SocketBind) {
	struct Socket *s = SocketOf(env, OBJ(0));
	struct NetRequest request;

	if(!s || !AddressOf(env, OBJ(3), &request)) return;
	request.port = ARG(4);
	Done(env, Call(env, &request, NET_BIND, s->net, 0));
}

static NATIVE(SocketListen) {
	struct Socket *s = SocketOf(env, OBJ(0));
	struct NetRequest request;

	if(!s) return;
	s->listens = 1;
	request.value = ARG(1);
	Done(env, Call(env, &request, NET_LISTEN, s->net, 0));
}

/* connect0(boolean preferIPv6, FileDescriptor, InetAddress, int port) */
static NATIVE(SocketConnect) {
	struct Socket *s = SocketOf(env, OBJ(1));
	struct NetRequest request;
	long rc;

	if(!s || !AddressOf(env, OBJ(2), &request)) return;
	// (nobody can be there, but BSD means itself)
	if(!request.address) request.address = 0x7F000001;
	request.port = ARG(3);
	s->connects = 1;
	rc = Call(env, &request, NET_CONNECT, s->net, s->waits ? 0 : -1);
	if(rc == NET_ERROR_WOULDBLOCK) RESULT(IO_UNAVAILABLE);
	else if(rc == NET_ERROR_CLOSED) RESULT(IO_INTERRUPTED);
	else {
		s->connects = 0;
		if(rc < 0) Fail(env, rc, 0);
		else RESULT(1);
	}
}

/* The end of a connect() that did not wait: 1, 0 (not yet) or an exception */
static long Connected(JNIEnv *env, struct Socket *s, jlong timeout) {
	struct NetRequest request;
	long rc = Call(env, &request, NET_FINISH, s->net, !timeout ? -1 : timeout < 0 ? 0 : (long)timeout);

	if(rc == NET_ERROR_WOULDBLOCK || rc == NET_ERROR_TIMEOUT || rc == NET_ERROR_CLOSED) return 0;
	s->connects = 0;
	if(rc < 0) Fail(env, rc, 0);
	return rc >= 0;
}

static NATIVE(SocketFinish) {
	struct Socket *s = SocketOf(env, OBJ(0));

	if(s) RESULT(Connected(env, s, ARGLONG(1)));
}

/* UnixAsynchronousSocketChannelImpl.checkConnect(int) */
static NATIVE(CheckConnect) {
	struct Socket *s = FindSocket(ARG(0));

	if(!s) Fail(env, NET_ERROR_CLOSED, 0);
	else Connected(env, s, 0);
}

/* accept(FileDescriptor, FileDescriptor new, InetSocketAddress[]) */
static NATIVE(SocketAccept) {
	struct Socket *s = SocketOf(env, OBJ(0));
	jclass clazz = (*env)->FindClass(env, "java/net/InetSocketAddress");
	struct NetRequest request;
	jobject address;
	long n;

	if(!s) return;
	n = Call(env, &request, NET_ACCEPT, s->net, s->waits ? 0 : -1);
	if(n < 0) {
		RESULT(Moved(env, n));
		return;
	}
	n = NewSocket(env, n);
	if(n < 0) {
		Fail(env, n, 0);
		return;
	}
	*NumberOf(env, OBJ(1)) = n;
	address = NewAddress(env, NULL, request.address);
	if(!(CLASS(clazz)->status & CLASS_STATUS_INITIALIZED)) InitializeClass(env, (HEAPHANDLE)clazz);
	if(address) address = (*env)->NewObject(env, clazz, (*env)->GetMethodID(env, clazz, "<init>", "(Ljava/net/InetAddress;I)V"), address, (jint)(request.port & 0xFFFF));
	((jobject *)ELEMENTS(OBJ(2)))[0] = address;
	RESULT(1);
}

static NATIVE(SocketShutdown) {
	struct Socket *s = SocketOf(env, OBJ(0));
	struct NetRequest request;
	long rc;

	// (nothing on Linux, but the socket of a server is of no use any more
	// after that on BSD: accept() never ends then with MorphOS)
	if(!s || s->listens) return;
	request.value = ARG(1);
	rc = Call(env, &request, NET_SHUTDOWN, s->net, 0);
	if(rc != -E_NOTCONN) Done(env, rc);
}

static int NameOf(JNIEnv *env, jobject descriptor, int other, struct NetRequest *request) {
	struct Socket *s = SocketOf(env, descriptor);
	long rc;

	if(!s) return 0;
	request->value = other;
	rc = Call(env, request, NET_NAME, s->net, 0);
	Done(env, rc);
	return rc >= 0;
}

static void PortOf(JNIEnv *env, struct MethodFrame *frame, int other) {
	struct NetRequest request;

	if(NameOf(env, OBJ(0), other, &request)) RESULT(request.port & 0xFFFF);
}

static void InetOf(JNIEnv *env, struct MethodFrame *frame, int other) {
	struct NetRequest request;

	if(NameOf(env, OBJ(0), other, &request)) RESULT(NewAddress(env, NULL, request.address));
}

static NATIVE(LocalPort) { PortOf(env, frame, 0); }
static NATIVE(RemotePort) { PortOf(env, frame, 1); }
static NATIVE(LocalAddress) { InetOf(env, frame, 0); }
static NATIVE(RemoteAddress) { InetOf(env, frame, 1); }

/* The options of Linux in the numbers of java.net.SocketOptions */
static long OptionOf(long level, long option) {
	static const struct { short level, option, number; } known[] = {
		{ 6, 1, 0x0001 }, { 0, 1, 0x0003 }, { 1, 2, 0x0004 }, { 1, 9, 0x0008 }, { 0, 32, 0x0010 }, { 0, 34, 0x0012 },
		{ 1, 6, 0x0020 }, { 1, 13, 0x0080 }, { 1, 7, 0x1001 }, { 1, 8, 0x1002 }, { 1, 10, 0x1003 }, { 0, 33, 0x1E61 },
	};
	int i;

	for(i = 0; i < COUNT(known); i++) if(known[i].level == level && known[i].option == option) return known[i].number;
	return 0;
}

static void Option(JNIEnv *env, struct MethodFrame *frame, jobject descriptor, long option, long value, int get) {
	struct Socket *s = SocketOf(env, descriptor);
	struct NetRequest request;
	long rc;

	if(!s) return;
	request.option = option;
	request.value = value;
	rc = Call(env, &request, get ? NET_GETOPTION : NET_SETOPTION, s->net, 0);
	if(rc < 0) Fail(env, rc, 0);
	else if(get) RESULT(request.value);
}

/* getIntOption0(FileDescriptor, boolean, int level, int option) */
static NATIVE(GetOption) { Option(env, frame, OBJ(0), OptionOf(ARG(2), ARG(3)), 0, 1); }
static NATIVE(SetOption) { Option(env, frame, OBJ(0), OptionOf(ARG(2), ARG(3)), ARG(4), 0); }
static NATIVE(GetGroupInterface) { Option(env, frame, OBJ(0), 0x10, 0, 1); }
static NATIVE(SetGroupInterface) { Option(env, frame, OBJ(0), 0x10, ARG(1), 0); }

/* poll(FileDescriptor, int events, long timeout) */
static NATIVE(SocketPoll) {
	struct Wish wish;
	long rc;

	wish.number = *NumberOf(env, OBJ(0));
	wish.events = ARG(1);
	rc = WaitFor(env, &wish, 1, NULL, ARGLONG(2));
	if(rc < 0) Fail(env, rc, 1);
	else RESULT(rc ? wish.ready : 0);
}

static NATIVE(SocketAvailable) {
	struct Socket *s = SocketOf(env, OBJ(0));
	struct NetRequest request;
	long rc;

	if(!s) return;
	rc = Call(env, &request, NET_AVAILABLE, s->net, 0);
	if(rc < 0) Fail(env, rc, 0);
	else RESULT(rc);
}

static NATIVE(NoUrgentData) { RaiseException(env, "java/net/SocketException", "Urgent data not supported"); }

/* joinOrDrop4(boolean join, FileDescriptor, int group, int interface, int source) */
static NATIVE(JoinGroup) {
	struct Socket *s = SocketOf(env, OBJ(1));
	struct NetRequest request;
	long rc;

	if(!s) return;
	if(ARG(4)) {
		RESULT(IO_UNAVAILABLE);
		return;
	}
	request.address = ARG(2);
	request.value = ARG(3);
	request.option = ARG(0) != 0;
	rc = Call(env, &request, NET_GROUP, s->net, 0);
	if(rc < 0) Fail(env, rc, 0);
	else RESULT(0);
}

/* --- IOUtil, EventFD and EPoll --- */

static NATIVE(SetBlocking) {
	struct Socket *s = FindSocket(*NumberOf(env, OBJ(0)));

	struct Pipe *p = FindPipe(*NumberOf(env, OBJ(0)));

	if(s) s->waits = ARG(1) != 0;
	// (otherwise a pipe never waits, the caller does it with poll())
	if(p && (*NumberOf(env, OBJ(0)) & 1)) p->whole = ARG(1) != 0;
}

static NATIVE(MakePipe) {
	jlong number = NewPipe(env, 0);

	if(number < 0) return;
	pipes[(number >> 1) & (PIPES - 1)].whole = ARG(0) != 0;
	RESULTLONG((number << 32) | (number + 1));
}

static NATIVE(PipeByte) {
	struct Pipe *p = FindPipe(ARG(0));
	char byte = ARG(1);

	long n = p ? WritePipe(p, &byte, 1) : -E_PIPE;

	RESULT(n == -E_PIPE ? Moved(env, n) : n);
}

static NATIVE(PipeDrain) {
	struct Pipe *p = FindPipe(ARG(0));
	int had = 0;

	if(p) {
		Forbid();
		had = p->count > 0;
		p->count = p->from = 0;
		Permit();
	}
	RESULT(had);
}

static NATIVE(PipeDrainOne) {
	struct Pipe *p = FindPipe(ARG(0));
	char byte;
	long n = p ? ReadPipe(p, &byte, 1) : 0;

	RESULT(n == IO_UNAVAILABLE ? 0 : n);
}

static NATIVE(NewEvent) {
	long number = NewPipe(env, 1);

	if(number >= 0) RESULT(number);
}

static NATIVE(SetEvent) {
	struct Pipe *p = FindPipe(ARG(0));

	if(p && !p->count) WritePipe(p, "", 1);
	RESULT(0);
}

static NATIVE(FillRandom) {
	Java17Random(ELEMENTS(OBJ(0)), LENGTH(OBJ(0)));
	RESULT(1);
}

static NATIVE(NewPoll) {
	int i;

	Forbid();
	for(i = 0; i < POLLS && polls[i].open; i++) ;
	if(i < POLLS) polls[i].open = 1;
	Permit();
	if(i < POLLS) RESULT(IS_POLL | i);
	else RaiseException(env, "java/io/IOException", "Too many open files");
}

/* ctl(int poll, int what, int number, int events): 1 adds, 2 deletes, 3 changes. The result is an errno of Linux */
static NATIVE(ChangePoll) {
	struct Poll *p = FindPoll(ARG(0));
	long what = ARG(1), number = ARG(2), rc = 0;
	struct Wish *more = NULL, *old = NULL;
	int i;

	if(p && what == 1 && p->count == p->size) more = malloc((p->size + 16) * sizeof(struct Wish));
	Forbid();
	for(i = 0; p && i < p->count && p->wishes[i].number != number; i++) ;
	if(!p) rc = 9;
	else if(what == 1) {
		if(i < p->count) rc = 17;
		else if(p->count == POLL_LIMIT) rc = 28;
		else {
			if(p->count == p->size && more) {
				old = p->wishes;
				if(old) memcpy(more, old, p->count * sizeof(struct Wish));
				p->wishes = more;
				p->size += 16;
				more = NULL;
			}
			if(p->count == p->size) rc = 12;
			else {
				p->wishes[p->count].number = number;
				p->wishes[p->count++].events = ARG(3);
			}
		}
	}
	else if(i == p->count) rc = 2;
	else if(what == 2) p->wishes[i] = p->wishes[--p->count];
	else p->wishes[i].events = ARG(3);
	Permit();
	free(more);
	free(old);
	if(!rc) Changed();
	RESULT(rc);
}

/* wait(int poll, long address, int limit, int timeout) */
static NATIVE(WaitPoll) {
	struct Poll *p = FindPoll(ARG(0));
	struct Wish wishes[POLL_LIMIT];
	long *to = (long *)ARG(2), rc, n = 0;
	int i, k;

	if(!p) {
		RaiseException(env, "java/io/IOException", "Bad file descriptor");
		return;
	}
	for(i = 0; i < POLL_LIMIT; i++) wishes[i].ready = 0;
	rc = WaitFor(env, wishes, 0, p, (long)ARG(4));
	if(rc < 0) {
		Fail(env, rc, 1);
		return;
	}
	for(i = 0; rc > 0 && i < POLL_LIMIT && n < (long)ARG(3); i++) {
		if(!wishes[i].ready) continue;
		to[n * 2] = wishes[i].ready;
		to[n * 2 + 1] = wishes[i].number;
		n++;
		if(!(wishes[i].events & P_ONCE)) continue;
		Forbid();
		for(k = 0; k < p->count; k++) if(p->wishes[k].number == wishes[i].number) p->wishes[k].events = 0;
		Permit();
	}
	RESULT(n);
}

/* --- the table --- */

#define NET(name, type, function) { "sun/nio/ch/Net", name, type, function, SPECIAL }
#define SOCKADDR(name, function) { "sun/nio/ch/NativeSocketAddress", name, "()I", function, SPECIAL }
#define PACKETS(name, type, function) { "sun/nio/ch/DatagramDispatcher", name, "(Ljava/io/FileDescriptor;" type, function, SPECIAL }
#define CHANNEL(name, type, function) { "sun/nio/ch/DatagramChannelImpl", name, "(Ljava/io/FileDescriptor;" type, function, SPECIAL }
#define IOUTIL(name, type, function) { "sun/nio/ch/IOUtil", name, type, function, SPECIAL }
#define EPOLL(name, type, function) { "sun/nio/ch/EPoll", name, type, function, SPECIAL }
#define INTERFACE(name, type, function) { "java/net/NetworkInterface", name, type, function, SPECIAL }
#define ADDRESSES(name, type, function) { "java/net/Inet4AddressImpl", name, type, function, SPECIAL }

static struct JNINativeMethod methods[] = {
	NET("initIDs", "()V", J17_Nothing),
	NET("isIPv6Available0", "()Z", J17_Zero),
	NET("isReusePortAvailable0", "()Z", J17_Zero),
	NET("isExclusiveBindAvailable", "()I", MinusOne),
	NET("shouldShutdownWriteBeforeClose0", "()Z", J17_Zero),
	NET("shouldSetBothIPv4AndIPv6Options0", "()Z", J17_Zero),
	NET("canIPv6SocketJoinIPv4Group0", "()Z", J17_Zero),
	NET("canJoin6WithIPv4Group0", "()Z", J17_Zero),
	NET("canUseIPv6OptionsWithIPv4LocalAddress0", "()Z", J17_Zero),
	NET("socket0", "(ZZZZ)I", SocketNew),
	NET("bind0", "(Ljava/io/FileDescriptor;ZZLjava/net/InetAddress;I)V", SocketBind),
	NET("listen", "(Ljava/io/FileDescriptor;I)V", SocketListen),
	NET("connect0", "(ZLjava/io/FileDescriptor;Ljava/net/InetAddress;I)I", SocketConnect),
	NET("accept", "(Ljava/io/FileDescriptor;Ljava/io/FileDescriptor;[Ljava/net/InetSocketAddress;)I", SocketAccept),
	NET("shutdown", "(Ljava/io/FileDescriptor;I)V", SocketShutdown),
	NET("localPort", "(Ljava/io/FileDescriptor;)I", LocalPort),
	NET("localInetAddress", "(Ljava/io/FileDescriptor;)Ljava/net/InetAddress;", LocalAddress),
	NET("remotePort", "(Ljava/io/FileDescriptor;)I", RemotePort),
	NET("remoteInetAddress", "(Ljava/io/FileDescriptor;)Ljava/net/InetAddress;", RemoteAddress),
	NET("getIntOption0", "(Ljava/io/FileDescriptor;ZII)I", GetOption),
	NET("setIntOption0", "(Ljava/io/FileDescriptor;ZIIIZ)V", SetOption),
	NET("poll", "(Ljava/io/FileDescriptor;IJ)I", SocketPoll),
	NET("pollConnect", "(Ljava/io/FileDescriptor;J)Z", SocketFinish),
	NET("available", "(Ljava/io/FileDescriptor;)I", SocketAvailable),
	NET("sendOOB", "(Ljava/io/FileDescriptor;B)I", NoUrgentData),
	NET("discardOOB", "(Ljava/io/FileDescriptor;)Z", J17_Zero),
	NET("joinOrDrop4", "(ZLjava/io/FileDescriptor;III)I", JoinGroup),
	NET("blockOrUnblock4", "(ZLjava/io/FileDescriptor;III)I", NotAvailable),
	NET("joinOrDrop6", "(ZLjava/io/FileDescriptor;[BI[B)I", NotAvailable),
	NET("blockOrUnblock6", "(ZLjava/io/FileDescriptor;[BI[B)I", NotAvailable),
	NET("setInterface4", "(Ljava/io/FileDescriptor;I)V", SetGroupInterface),
	NET("getInterface4", "(Ljava/io/FileDescriptor;)I", GetGroupInterface),
	NET("pollinValue", "()S", EventIn),
	NET("polloutValue", "()S", EventOut),
	NET("pollerrValue", "()S", EventError),
	NET("pollhupValue", "()S", EventHangup),
	NET("pollnvalValue", "()S", EventInvalid),
	NET("pollconnValue", "()S", EventOut),
	{ "sun/nio/ch/SocketDispatcher", "read0", "(Ljava/io/FileDescriptor;JI)I", SocketRead, SPECIAL },
	{ "sun/nio/ch/SocketDispatcher", "readv0", "(Ljava/io/FileDescriptor;JI)J", SocketReadAll, SPECIAL },
	PACKETS("read0", "JI)I", PacketRead),
	PACKETS("readv0", "JI)J", PacketReadAll),
	PACKETS("write0", "JI)I", PacketWrite),
	PACKETS("writev0", "JI)J", PacketWriteAll),
	CHANNEL("disconnect0", "Z)V", PacketDisconnect),
	CHANNEL("receive0", "JIJZ)I", PacketReceive),
	CHANNEL("send0", "JIJI)I", PacketSend),
	{ "sun/nio/ch/FileDispatcherImpl", "dup0", "(Ljava/io/FileDescriptor;Ljava/io/FileDescriptor;)V", Replace, SPECIAL },
	{ "sun/nio/ch/UnixAsynchronousSocketChannelImpl", "checkConnect", "(I)V", CheckConnect, SPECIAL },
	{ "sun/nio/ch/UnixDomainSockets", "init", "()Z", J17_Zero, SPECIAL },
	SOCKADDR("AFINET", FamilyIP4),
	SOCKADDR("AFINET6", FamilyIP6),
	SOCKADDR("sizeofSockAddr4", SixteenBytes),
	SOCKADDR("sizeofSockAddr6", TwentyEight),
	SOCKADDR("sizeofFamily", Two),
	SOCKADDR("offsetFamily", J17_Zero),
	SOCKADDR("offsetSin4Port", Two),
	SOCKADDR("offsetSin4Addr", Four),
	SOCKADDR("offsetSin6Port", Two),
	SOCKADDR("offsetSin6Addr", Eight),
	SOCKADDR("offsetSin6ScopeId", TwentyFour),
	SOCKADDR("offsetSin6FlowInfo", Four),
	IOUTIL("makePipe", "(Z)J", MakePipe),
	IOUTIL("write1", "(IB)I", PipeByte),
	IOUTIL("drain", "(I)Z", PipeDrain),
	IOUTIL("drain1", "(I)I", PipeDrainOne),
	IOUTIL("configureBlocking", "(Ljava/io/FileDescriptor;Z)V", SetBlocking),
	IOUTIL("randomBytes", "([B)Z", FillRandom),
	{ "sun/nio/ch/EventFD", "eventfd0", "()I", NewEvent, SPECIAL },
	{ "sun/nio/ch/EventFD", "set0", "(I)I", SetEvent, SPECIAL },
	EPOLL("eventSize", "()I", Eight),
	EPOLL("eventsOffset", "()I", J17_Zero),
	EPOLL("dataOffset", "()I", Four),
	EPOLL("create", "()I", NewPoll),
	EPOLL("ctl", "(IIII)I", ChangePoll),
	EPOLL("wait", "(IJII)I", WaitPoll),
	{ "java/net/InetAddress", "init", "()V", J17_Nothing, SPECIAL },
	{ "java/net/Inet4Address", "init", "()V", J17_Nothing, SPECIAL },
	{ "java/net/Inet6Address", "init", "()V", J17_Nothing, SPECIAL },
	{ "java/net/InetAddressImplFactory", "isIPv6Supported", "()Z", J17_Zero, SPECIAL },
	{ "java/net/DatagramPacket", "init", "()V", J17_Nothing, SPECIAL },
	{ "java/net/AbstractPlainSocketImpl", "isReusePortAvailable0", "()Z", J17_Zero, SPECIAL },
	{ "java/net/AbstractPlainDatagramSocketImpl", "isReusePortAvailable0", "()Z", J17_Zero, SPECIAL },
	ADDRESSES("getLocalHostName", "()Ljava/lang/String;", LocalName),
	ADDRESSES("lookupAllHostAddr", "(Ljava/lang/String;)[Ljava/net/InetAddress;", LookUp),
	ADDRESSES("getHostByAddr", "([B)Ljava/lang/String;", NameOfAddress),
	ADDRESSES("isReachable0", "([BI[BI)Z", Reachable),
	INTERFACE("init", "()V", J17_Nothing),
	INTERFACE("getAll", "()[Ljava/net/NetworkInterface;", AllInterfaces),
	INTERFACE("getByName0", "(Ljava/lang/String;)Ljava/net/NetworkInterface;", InterfaceByName),
	INTERFACE("getByIndex0", "(I)Ljava/net/NetworkInterface;", InterfaceByIndex),
	INTERFACE("getByInetAddress0", "(Ljava/net/InetAddress;)Ljava/net/NetworkInterface;", InterfaceOfAddress),
	INTERFACE("boundInetAddress0", "(Ljava/net/InetAddress;)Z", IsOwnAddress),
	INTERFACE("isUp0", "(Ljava/lang/String;I)Z", J17_One),
	INTERFACE("isLoopback0", "(Ljava/lang/String;I)Z", IsLoopback),
	INTERFACE("supportsMulticast0", "(Ljava/lang/String;I)Z", J17_One),
	INTERFACE("isP2P0", "(Ljava/lang/String;I)Z", J17_Zero),
	INTERFACE("getMacAddr0", "([BLjava/lang/String;I)[B", J17_Zero),
	INTERFACE("getMTU0", "(Ljava/lang/String;I)I", PacketLimit),
	{ "sun/net/PortConfig", "getLower0", "()I", MinusOne, SPECIAL },
	{ "sun/net/PortConfig", "getUpper0", "()I", MinusOne, SPECIAL },
	{ "sun/net/dns/ResolverConfigurationImpl", "fallbackDomain0", "()Ljava/lang/String;", J17_Zero, SPECIAL },
	{ "sun/net/spi/DefaultProxySelector", "init", "()Z", J17_Zero, SPECIAL },
	{ "sun/net/spi/DefaultProxySelector", "getSystemProxies", "(Ljava/lang/String;Ljava/lang/String;)[Ljava/net/Proxy;", J17_Zero, SPECIAL },
};

struct JNINativeLibrary java17Net = { "java17Net", 1, COUNT(methods), methods };
