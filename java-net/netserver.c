/*
 * File:    java-net/netserver.c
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
 * The process that has all the sockets, see netserver.h
 */

#include <exec/types.h>
#include <exec/memory.h>
#include <exec/semaphores.h>
#include <dos/dos.h>
#include <dos/dosextens.h>
#include <dos/dostags.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <sys/ioctl.h>
#include <netinet/in.h>
#include <netinet/tcp.h>
#include <libraries/bsdsocket.h>

#include <proto/exec.h>
#include <proto/dos.h>
#include <proto/bsdsocket.h>

#include "config.h"
#include "netserver.h"

/* opened by the library */
extern struct ExecBase *SysBase;
extern struct DosLibrary *DOSBase;

#define SERVER_STACK	16384
#define MAX_SOCKETS	64	/* what every stack gives a program */

/* errno of the TCP/IP stacks (4.4BSD), whatever the compiler's headers say */
#define E_INTR		4
#define E_BADF		9
#define E_INVAL		22
#define E_MFILE		24
#define E_WOULDBLOCK	35
#define E_INPROGRESS	36
#define E_ALREADY	37
#define E_NOPROTOOPT	42
#define E_ISCONN	56
#define E_CONNREFUSED	61

/* A socket for the Java side is the number of the entry and, so that an old
   one is never taken for a new one, how often the entry was used */
struct Entry {
	LONG	descriptor;	/* -1: free */
	LONG	uses;
	APTR	owner;		/* the program */
};

/* A NET_WAKE that came before its NET_SELECT. Some are never fetched,
   because that thread has already seen it; new ones take their places */
#define MAX_WOKEN	64
struct Woken {
	APTR	owner;
	LONG	id;
};

/* What the process works with, in its stack */
struct Server {
	struct Library	*base;		/* bsdsocket.library */
	struct MsgPort	*port;
	struct MinList	waiting;	/* requests that cannot be done yet */
	LONG		error;		/* errno, written by the library */
	struct Entry	entries[MAX_SOCKETS];
	struct Woken	woken[MAX_WOKEN];
	LONG		nextWoken;
};

/* the calls below take the library from the variable "server" */
#define SocketBase (server->base)

static struct SignalSemaphore startLock;	/* for the three below */
static struct MsgPort *serverPort;		/* NULL: no process */
static struct Task *starter;
static LONG startSignal;

void NetInit(void) {
	InitSemaphore(&startLock);
	serverPort = NULL;
}

/* In 1/50 seconds */
static ULONG Ticks(void) {
	struct DateStamp now;

	DateStamp(&now);
	return ((ULONG)now.ds_Days * 1440 + now.ds_Minute) * 3000 + now.ds_Tick;
}

/* --- in the process --- */

static struct Entry *FindEntry(struct Server *server, LONG socket) {
	struct Entry *entry = &server->entries[socket & (MAX_SOCKETS - 1)];

	if(socket <= 0 || entry->descriptor < 0 || entry->uses != socket / MAX_SOCKETS) return NULL;
	return entry;
}

/* A new descriptor gets an entry. Nothing may ever wait in the stack */
static LONG AddEntry(struct Server *server, LONG descriptor, APTR owner) {
	LONG i, on = 1;

	for(i = 0; i < MAX_SOCKETS && server->entries[i].descriptor >= 0; i++);
	// (the sets of WaitSelect() have one bit for each)
	if(i == MAX_SOCKETS || descriptor >= MAX_SOCKETS) {
		CloseSocket(descriptor);
		return -E_MFILE;
	}
	IoctlSocket(descriptor, FIONBIO, (APTR)&on);
	server->entries[i].descriptor = descriptor;
	server->entries[i].owner = owner;
	server->entries[i].uses = (server->entries[i].uses & 0xFFFFFF) + 1;
	return server->entries[i].uses * MAX_SOCKETS + i;
}

static void SetAddress(struct sockaddr_in *name, ULONG address, LONG port) {
	UBYTE *p = (UBYTE *)name;
	int i;

	for(i = 0; i < (int)sizeof(*name); i++) p[i] = 0;
	name->sin_len = sizeof(*name);
	name->sin_family = AF_INET;
	name->sin_port = port;
	name->sin_addr.s_addr = address;
}

static void GetAddress(struct sockaddr_in *name, struct NetRequest *r) {
	r->address = name->sin_addr.s_addr;
	r->port = name->sin_port;
}

/* The options of java.net.SocketOptions */
static int FindOption(LONG option, LONG *level, LONG *name) {
	*level = SOL_SOCKET;
	switch(option) {
		case 0x0001: *level = IPPROTO_TCP; *name = TCP_NODELAY; return 1;
		case 0x0003: *level = IPPROTO_IP; *name = IP_TOS; return 1;
		case 0x0004: *name = SO_REUSEADDR; return 1;
		case 0x0008: *name = SO_KEEPALIVE; return 1;
		case 0x0010: *level = IPPROTO_IP; *name = IP_MULTICAST_IF; return 1;
		case 0x0012: *level = IPPROTO_IP; *name = IP_MULTICAST_LOOP; return 1;
		case 0x0020: *name = SO_BROADCAST; return 1;
		case 0x0080: *name = SO_LINGER; return 1;
		case 0x1001: *name = SO_SNDBUF; return 1;
		case 0x1002: *name = SO_RCVBUF; return 1;
		case 0x1003: *name = SO_OOBINLINE; return 1;
		case 0x1E61: *level = IPPROTO_IP; *name = IP_MULTICAST_TTL; return 1;
	}
	return 0;
}

/* value: a number; for SO_LINGER the seconds or -1 for "off" */
static LONG Option(struct Server *server, LONG descriptor, struct NetRequest *r) {
	LONG level, name, value = 0, rc;
	struct linger linger;
	UBYTE byte;
	void *data = &value;
	socklen_t size = sizeof(value);
	int set = (r->command == NET_SETOPTION);

	if(!FindOption(r->option, &level, &name)) return -E_NOPROTOOPT;
	value = r->value;
	linger.l_onoff = r->value >= 0;
	linger.l_linger = r->value >= 0 ? r->value : 0;
	byte = r->value;
	if(name == SO_LINGER && level == SOL_SOCKET) {
		data = &linger;
		size = sizeof(linger);
	}
	else if(level == IPPROTO_IP && (name == IP_MULTICAST_TTL || name == IP_MULTICAST_LOOP)) {
		data = &byte;
		size = sizeof(byte);
	}
	rc = set ? setsockopt(descriptor, level, name, data, size) : getsockopt(descriptor, level, name, data, &size);
	if(rc < 0) return -server->error;
	if(!set) {
		if(data == &linger) value = linger.l_onoff ? linger.l_linger : -1;
		else if(data == &byte) value = byte;
		r->value = value;
	}
	return 0;
}

/* Has a connect() ended, well or not? */
static int ConnectEnded(struct Server *server, LONG descriptor) {
	ULONG sets[2][MAX_SOCKETS / 32];
	struct timeval timeout;
	int i;

	for(i = 0; i < MAX_SOCKETS / 32; i++) sets[0][i] = sets[1][i] = 0;
	sets[0][descriptor >> 5] = sets[1][descriptor >> 5] = 1UL << (descriptor & 31);
	timeout.tv_sec = timeout.tv_usec = 0;
	return WaitSelect(descriptor + 1, NULL, (APTR)sets[0], (APTR)sets[1], (APTR)&timeout, NULL) > 0;
}

/**
 * Does what a request asks for, as far as that is possible now
 *
 * @param ready the socket was waited for and is ready
 * @return 1: done, r->result is set; 0: the socket is not ready
 */
static int Try(struct Server *server, struct NetRequest *r, int ready) {
	struct Entry *entry = NULL;
	struct sockaddr_in name;
	socklen_t size = sizeof(name);
	LONG s = -1, rc = 0, value = 0;

	if(r->command != NET_SOCKET) {
		entry = FindEntry(server, r->socket);
		if(!entry) {
			r->result = NET_ERROR_CLOSED;
			return 1;
		}
		s = entry->descriptor;
	}

	// (some stacks look at the old number)
	server->error = 0;
	switch(r->command) {
		case NET_SOCKET:
			rc = socket(AF_INET, r->value ? SOCK_STREAM : SOCK_DGRAM, 0);
			if(rc >= 0) {
				r->result = AddEntry(server, rc, r->owner);
				return 1;
			}
			break;

		case NET_FINISH:
			r->done = 1;
			if(!ready) ready = ConnectEnded(server, s);
			/* fall through */
		case NET_CONNECT:
			if(!r->done) {
				SetAddress(&name, r->address, r->port);
				rc = connect(s, (struct sockaddr *)&name, sizeof(name));
				if(rc < 0 && (server->error == E_INPROGRESS || server->error == E_WOULDBLOCK || server->error == E_ALREADY)) {
					r->done = 1;
					return 0;
				}
				if(rc < 0 && server->error == E_ISCONN) rc = 0;
			}
			else {
				if(!ready) return 0;
				size = sizeof(value);
				rc = getsockopt(s, SOL_SOCKET, SO_ERROR, (void *)&value, &size);
				if(rc >= 0 && value) {
					r->result = -value;
					return 1;
				}
				// Not every stack tells the error there
				size = sizeof(name);
				if(getpeername(s, (struct sockaddr *)&name, &size) < 0) {
					r->result = -E_CONNREFUSED;
					return 1;
				}
				rc = 0;
			}
			break;

		case NET_BIND:
			SetAddress(&name, r->address, r->port);
			rc = bind(s, (struct sockaddr *)&name, sizeof(name));
			break;

		case NET_LISTEN:
			rc = listen(s, r->value);
			break;

		case NET_ACCEPT:
			SetAddress(&name, 0, 0);
			rc = accept(s, (struct sockaddr *)&name, &size);
			if(rc >= 0) {
				GetAddress(&name, r);
				r->result = AddEntry(server, rc, r->owner);
				return 1;
			}
			break;

		case NET_READ:
			rc = recv(s, r->data, r->length, 0);
			break;

		case NET_WRITE:
			while(r->done < r->length) {
				rc = send(s, r->data + r->done, r->length - r->done, 0);
				if(rc < 0) break;
				if(rc == 0) return 0;
				r->done += rc;
			}
			if(rc >= 0) rc = r->done;
			break;

		case NET_SENDTO:
			SetAddress(&name, r->address, r->port);
			rc = sendto(s, r->data, r->length, 0, (struct sockaddr *)&name, sizeof(name));
			break;

		case NET_RECEIVE:
			SetAddress(&name, 0, 0);
			rc = recvfrom(s, r->data, r->length, r->value ? MSG_PEEK : 0, (struct sockaddr *)&name, &size);
			if(rc >= 0) GetAddress(&name, r);
			break;

		case NET_AVAILABLE:
			rc = IoctlSocket(s, FIONREAD, (APTR)&value);
			if(rc >= 0) rc = value;
			break;

		case NET_CLOSE:
			entry->descriptor = -1;
			CloseSocket(s);
			rc = 0;
			break;

		case NET_SHUTDOWN:
			rc = shutdown(s, r->value);
			break;

		case NET_GETOPTION:
		case NET_SETOPTION:
			r->result = Option(server, s, r);
			return 1;

		case NET_NAME:
			SetAddress(&name, 0, 0);
			rc = r->value ? getpeername(s, (struct sockaddr *)&name, &size) : getsockname(s, (struct sockaddr *)&name, &size);
			if(rc >= 0) GetAddress(&name, r);
			break;

		case NET_GROUP: {
			struct ip_mreq group;
			group.imr_multiaddr.s_addr = r->address;
			group.imr_interface.s_addr = r->value;
			rc = setsockopt(s, IPPROTO_IP, r->option ? IP_ADD_MEMBERSHIP : IP_DROP_MEMBERSHIP, (void *)&group, sizeof(group));
			break;
		}
	}
	if(rc < 0) {
		if(server->error == E_WOULDBLOCK || server->error == E_INTR) return 0;
		rc = server->error ? -server->error : -E_INVAL;
	}
	r->result = rc;
	return 1;
}

static void Answer(struct NetRequest *r) {
	ReplyMsg(&r->message);
}

/* Ends a NET_SELECT with nothing ready */
static void AnswerNothing(struct NetRequest *r) {
	struct NetSelect *item = (struct NetSelect *)r->data;
	LONG i;

	for(i = 0; i < r->length; i++) item[i].ops = 0;
	r->result = 0;
	Answer(r);
}

/* Does a NET_SELECT wait for this socket? */
static int Selects(struct NetRequest *r, LONG socket) {
	struct NetSelect *item = (struct NetSelect *)r->data;
	LONG i;

	if(r->command != NET_SELECT) return 0;
	for(i = 0; i < r->length; i++) if(item[i].socket == socket) return 1;
	return 0;
}

/* NET_WAKE */
static void Wake(struct Server *server, struct NetRequest *r) {
	struct NetRequest *w, *next;
	struct Woken *woken;

	r->result = 0;
	for(w = (struct NetRequest *)server->waiting.mlh_Head; (next = (struct NetRequest *)w->message.mn_Node.ln_Succ) != NULL; w = next) {
		if(w->command != NET_SELECT || w->owner != r->owner || w->value != r->value) continue;
		Remove((struct Node *)w);
		AnswerNothing(w);
		return;
	}
	woken = &server->woken[server->nextWoken];
	server->nextWoken = (server->nextWoken + 1) % MAX_WOKEN;
	woken->owner = r->owner;
	woken->id = r->value;
}

/* Was there a NET_WAKE for this NET_SELECT before? */
static int WasWoken(struct Server *server, struct NetRequest *r) {
	int i, found = 0;

	for(i = 0; i < MAX_WOKEN; i++) {
		if(server->woken[i].id != r->value || server->woken[i].owner != r->owner) continue;
		server->woken[i].id = 0;
		found = 1;
	}
	return found;
}

/* A new request. Returns 1 for NET_QUIT */
static int Take(struct Server *server, struct NetRequest *r) {
	struct NetRequest *w, *next;

	if(r->command == NET_QUIT) return 1;
	if(r->command == NET_FORGET) {
		// (its threads have ended, so nothing waits for these)
		LONG i;

		for(i = 0; i < MAX_SOCKETS; i++) {
			struct Entry *entry = &server->entries[i];

			if(entry->descriptor < 0 || entry->owner != r->owner) continue;
			CloseSocket(entry->descriptor);
			entry->descriptor = -1;
		}
		r->result = 0;
		Answer(r);
		return 0;
	}
	if(r->command == NET_CANCEL || r->command == NET_CLOSE) {
		// (if the cancelled one is no longer here, it was answered before)
		for(w = (struct NetRequest *)server->waiting.mlh_Head; (next = (struct NetRequest *)w->message.mn_Node.ln_Succ) != NULL; w = next) {
			if(r->command == NET_CLOSE && Selects(w, r->socket)) {
				Remove((struct Node *)w);
				AnswerNothing(w);
				continue;
			}
			if(r->command == NET_CANCEL ? (UBYTE *)w != r->data : w->command == NET_SELECT || w->socket != r->socket) continue;
			Remove((struct Node *)w);
			w->result = r->command == NET_CANCEL ? NET_ERROR_CANCELLED : NET_ERROR_CLOSED;
			Answer(w);
		}
		if(r->command == NET_CANCEL) {
			r->result = 0;
			Answer(r);
			return 0;
		}
	}
	if(r->command == NET_WAKE) {
		Wake(server, r);
		Answer(r);
		return 0;
	}
	if(r->command == NET_SELECT && WasWoken(server, r)) {
		AnswerNothing(r);
		return 0;
	}
	if(r->command != NET_SELECT && Try(server, r, 0)) Answer(r);
	else if(r->command != NET_SELECT && r->timeout < 0) {
		r->result = r->command == NET_WRITE && r->done ? r->done : NET_ERROR_WOULDBLOCK;
		Answer(r);
	}
	else {
		if(r->timeout > 0 && !r->hasDeadline) {
			r->deadline = Ticks() + (r->timeout + 19) / 20;
			r->hasDeadline = 1;
		}
		AddTail((struct List *)&server->waiting, (struct Node *)r);
	}
	return 0;
}

/* The sockets of a NET_SELECT go into the sets, or their bits in the sets
   are what is ready. Returns 0 if one of them is closed */
static int AddSelect(struct Server *server, struct NetRequest *r, ULONG sets[3][MAX_SOCKETS / 32], LONG *count) {
	struct NetSelect *item = (struct NetSelect *)r->data;
	struct Entry *entry;
	LONG i, d;
	ULONG bit;

	for(i = 0; i < r->length; i++) {
		entry = FindEntry(server, item[i].socket);
		if(!entry) return 0;
		d = entry->descriptor;
		bit = 1UL << (d & 31);
		if(item[i].ops & NET_READY_READ) sets[0][d >> 5] |= bit;
		if(item[i].ops & (NET_READY_WRITE | NET_READY_CONNECT)) sets[1][d >> 5] |= bit;
		if(item[i].ops & NET_READY_CONNECT) sets[2][d >> 5] |= bit;
		if(d >= *count) *count = d + 1;
	}
	return 1;
}

/* Returns whether something is ready, only then ops of all are changed */
static int CheckSelect(struct Server *server, struct NetRequest *r, ULONG sets[3][MAX_SOCKETS / 32]) {
	struct NetSelect *item = (struct NetSelect *)r->data;
	struct Entry *entry;
	LONG i, d, ready, pass, found = 0;
	ULONG bit;

	for(pass = 0; pass < 2; pass++) {
		for(i = 0; i < r->length; i++) {
			ready = 0;
			entry = FindEntry(server, item[i].socket);
			if(entry) {
				d = entry->descriptor;
				bit = 1UL << (d & 31);
				if(sets[0][d >> 5] & bit) ready |= NET_READY_READ;
				if(sets[1][d >> 5] & bit) ready |= NET_READY_WRITE | NET_READY_CONNECT;
				if(sets[2][d >> 5] & bit) ready |= NET_READY_CONNECT;
				ready &= item[i].ops;
			}
			if(pass) item[i].ops = ready;
			else if(ready) found++;
		}
		if(!found) return 0;
	}
	r->result = found;
	return 1;
}

/* Waits for a request or a socket, and does what is possible then */
static void WaitForWork(struct Server *server) {
	ULONG sets[3][MAX_SOCKETS / 32];
	ULONG signals = 1L << server->port->mp_SigBit, now = 0;
	struct NetRequest *w, *next;
	struct Entry *entry;
	struct timeval timeout;
	LONG rc, d, count = 0, left, least = -1;
	int i, reading, ready, poll = 0;

	for(i = 0; i < MAX_SOCKETS / 32; i++) sets[0][i] = sets[1][i] = sets[2][i] = 0;
	for(w = (struct NetRequest *)server->waiting.mlh_Head; (next = (struct NetRequest *)w->message.mn_Node.ln_Succ) != NULL; w = next) {
		if(w->command == NET_SELECT) {
			if(!AddSelect(server, w, sets, &count)) {
				Remove((struct Node *)w);
				AnswerNothing(w);
				continue;
			}
			// (selectNow())
			if(w->timeout < 0) poll = 1;
			if(!w->hasDeadline) continue;
			if(!now) now = Ticks();
			left = w->deadline - now;
			if(left < 0) left = 0;
			if(least < 0 || left < least) least = left;
			continue;
		}
		entry = FindEntry(server, w->socket);
		if(!entry) continue;
		d = entry->descriptor;
		reading = w->command == NET_READ || w->command == NET_ACCEPT || w->command == NET_RECEIVE;
		sets[reading ? 0 : 1][d >> 5] |= 1UL << (d & 31);
		// (some stacks report a connect() that failed only here)
		if(w->command == NET_CONNECT || w->command == NET_FINISH) sets[2][d >> 5] |= 1UL << (d & 31);
		if(d >= count) count = d + 1;
		if(w->hasDeadline) {
			if(!now) now = Ticks();
			left = w->deadline - now;
			if(left < 0) left = 0;
			if(least < 0 || left < least) least = left;
		}
	}
	if(!count) {
		Wait(signals);
		return;
	}

	if(least >= 0) {
		timeout.tv_sec = least / 50;
		timeout.tv_usec = (least % 50) * 20000;
		// not 0: the time is over only when the clock has moved on
		if(!least) timeout.tv_usec = 1000;
	}
	if(poll) {
		least = 0;
		timeout.tv_sec = timeout.tv_usec = 0;
	}
	server->error = 0;
	rc = WaitSelect(count, (APTR)sets[0], (APTR)sets[1], (APTR)sets[2], least >= 0 ? (APTR)&timeout : NULL, &signals);
	// After an error the sets say nothing: try all, one has a bad socket
	now = Ticks();
	for(w = (struct NetRequest *)server->waiting.mlh_Head; (next = (struct NetRequest *)w->message.mn_Node.ln_Succ) != NULL; w = next) {
		if(w->command == NET_SELECT) {
			if(rc > 0 && CheckSelect(server, w, sets)) {
				Remove((struct Node *)w);
				Answer(w);
			}
			// (after an error the program finds the bad socket itself)
			else if((rc < 0 && server->error != E_INTR) || w->timeout < 0 || (w->hasDeadline && (LONG)(now - w->deadline) >= 0)) {
				Remove((struct Node *)w);
				AnswerNothing(w);
			}
			continue;
		}
		entry = FindEntry(server, w->socket);
		ready = rc < 0 && server->error != E_INTR;
		if(rc > 0 && entry) {
			d = entry->descriptor;
			for(i = 0; i < 3; i++) if(sets[i][d >> 5] & (1UL << (d & 31))) ready = 1;
		}
		if(ready || !entry) {
			LONG error = server->error;
			if(Try(server, w, 1)) {
				Remove((struct Node *)w);
				Answer(w);
				server->error = error;
				continue;
			}
			server->error = error;
		}
		if(w->hasDeadline && (LONG)(now - w->deadline) >= 0) {
			Remove((struct Node *)w);
			w->result = NET_ERROR_TIMEOUT;
			Answer(w);
		}
	}
	// (without a pause an error that stays would take all the time)
	if(rc < 0) Delay(1);
}

static void ServerProcess(void) {
	struct Server data, *server = &data;
	struct NetRequest *r, *quit = NULL;
	int i;

	// No "please insert volume" if the library is not there
	((struct Process *)FindTask(NULL))->pr_WindowPtr = (APTR)-1;
	server->error = 0;
	server->waiting.mlh_Head = (struct MinNode *)&server->waiting.mlh_Tail;
	server->waiting.mlh_Tail = NULL;
	server->waiting.mlh_TailPred = (struct MinNode *)&server->waiting.mlh_Head;
	for(i = 0; i < MAX_SOCKETS; i++) {
		server->entries[i].descriptor = -1;
		server->entries[i].uses = 0;
	}
	for(i = 0; i < MAX_WOKEN; i++) server->woken[i].id = 0;
	server->nextWoken = 0;
	server->base = OpenLibrary((STRPTR)"bsdsocket.library", 3);
	server->port = server->base ? CreateMsgPort() : NULL;

	if(server->port) {
		// The errno comes to our variable, and CTRL-C does not end a call
		SocketBaseTags(SBTM_SETVAL(SBTC_ERRNOPTR(sizeof(server->error))), (ULONG)&server->error,
		               SBTM_SETVAL(SBTC_BREAKMASK), 0, TAG_END);
	}
	else if(server->base) CloseLibrary(server->base);

	// Without a stack the process ends, and the next call tries it again
	i = server->port != NULL;
	Forbid();
	serverPort = server->port;
	Signal(starter, startSignal);
	if(!i) return;
	Permit();

	while(!quit) {
		WaitForWork(server);
		while((r = (struct NetRequest *)GetMsg(server->port)) != NULL)
			if(Take(server, r)) quit = r;
	}

	for(i = 0; i < MAX_SOCKETS; i++)
		if(server->entries[i].descriptor >= 0) CloseSocket(server->entries[i].descriptor);
	CloseLibrary(server->base);
	DeleteMsgPort(server->port);
	// The library may be gone from memory as soon as this process is
	Forbid();
	Answer(quit);
}

#undef SocketBase

/* --- in the threads --- */

/* Starts the process if there is none */
static LONG Start(void) {
	LONG bit;

	if(serverPort) return 0;
	bit = AllocSignal(-1);
	if(bit < 0) return NET_ERROR_MEMORY;
	ObtainSemaphore(&startLock);
	if(!serverPort) {
		starter = FindTask(NULL);
		startSignal = 1L << bit;
		if(CreateNewProcTags(JA_NP_NATIVE NP_Entry, (ULONG)ServerProcess, JA_NP_STACK(SERVER_STACK),
		                     NP_Name, (ULONG)"JAmiga network", NP_Priority, 1, TAG_END))
			Wait(startSignal);
	}
	ReleaseSemaphore(&startLock);
	FreeSignal(bit);
	return serverPort ? 0 : NET_ERROR_NOSTACK;
}

static void Send(struct NetRequest *r, struct MsgPort *port) {
	r->message.mn_Node.ln_Type = NT_MESSAGE;
	r->message.mn_ReplyPort = port;
	r->message.mn_Length = sizeof(*r);
	PutMsg(serverPort, &r->message);
}

static void InitPort(struct MsgPort *port, LONG bit) {
	port->mp_Node.ln_Type = NT_MSGPORT;
	port->mp_Node.ln_Name = NULL;
	port->mp_Node.ln_Pri = 0;
	port->mp_Flags = PA_SIGNAL;
	port->mp_SigBit = bit;
	port->mp_SigTask = FindTask(NULL);
	port->mp_MsgList.lh_Head = (struct Node *)&port->mp_MsgList.lh_Tail;
	port->mp_MsgList.lh_Tail = NULL;
	port->mp_MsgList.lh_TailPred = (struct Node *)&port->mp_MsgList.lh_Head;
}

LONG NetCall(struct NetRequest *r, void (*poll)(void *), void *data) {
	struct NetRequest cancel;
	struct MsgPort port;
	LONG bit, rc = Start();
	ULONG signals;

	if(rc < 0) return rc;
	r->done = 0;
	r->hasDeadline = 0;

	for(;;) {
		bit = AllocSignal(-1);
		if(bit < 0) return NET_ERROR_MEMORY;
		InitPort(&port, bit);
		Send(r, &port);
		signals = 0;
		while(!GetMsg(&port)) {
			signals = Wait((1L << bit) | SIGBREAKF_CTRL_E);
			if(!(signals & SIGBREAKF_CTRL_E)) continue;
			// CTRL-E: the VM may want to end this thread, which must not
			// leave a request behind. Take it back
			cancel.command = NET_CANCEL;
			cancel.data = (UBYTE *)r;
			Send(&cancel, &port);
			// both come back
			for(rc = 0; rc < 2; rc++) {
				while(!GetMsg(&port)) Wait(1L << bit);
			}
			break;
		}
		FreeSignal(bit);
		if((signals & SIGBREAKF_CTRL_E) && poll) poll(data);
		if(r->result != NET_ERROR_CANCELLED) return r->result;
		// (perhaps Thread.interrupt(): SelectorImpl looks and comes back)
		if(r->command == NET_SELECT) return 0;
	}
}

void NetForget(APTR owner) {
	struct NetRequest request;

	// Without the process there are no sockets
	if(!serverPort) return;
	request.command = NET_FORGET;
	request.owner = owner;
	request.timeout = 0;
	NetCall(&request, NULL, NULL);
}

void NetStop(void) {
	struct NetRequest quit;
	struct MsgPort port;
	LONG bit;

	ObtainSemaphore(&startLock);
	if(serverPort) {
		bit = AllocSignal(-1);
		InitPort(&port, bit < 0 ? SIGB_SINGLE : bit);
		quit.command = NET_QUIT;
		Send(&quit, &port);
		serverPort = NULL;
		while(!GetMsg(&port)) Wait(1L << port.mp_SigBit);
		if(bit >= 0) FreeSignal(bit);
	}
	ReleaseSemaphore(&startLock);
}
