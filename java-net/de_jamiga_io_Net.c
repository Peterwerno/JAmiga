/*
 * File:    java-net/de_jamiga_io_Net.c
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
 * The native methods of de.jamiga.io.Net. All that has to do with sockets
 * goes to the network process (netserver.c). Names of computers are looked
 * up in the thread that asks, with a bsdsocket.library of its own: that can
 * take a minute, and the other threads must not wait for it.
 *
 * Addresses are ints with the first of the four numbers on top.
 */

#include <string.h>

#include <exec/types.h>
#include <dos/dosextens.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <netdb.h>
#include <libraries/bsdsocket.h>

#include <proto/exec.h>
#include <proto/bsdsocket.h>

#include "de_jamiga_io_Net.h"
#include "netserver.h"

/* opened by the library */
extern struct ExecBase *SysBase;

#define E_INTR		4

/* What tells the programs apart that use this library at the same time */
static APTR Owner(JavaVM *vm) {
	return (*vm)->reserved2;
}

JNIEXPORT void JNICALL Java_de_jamiga_io_Net_unload(JavaVM *vm, void *reserved) {
	NetForget(Owner(vm));
}

/* A thread that waits here can be ended by the VM */
static void Poll(void *data) {
	JNIEnv *env = (JNIEnv *)data;
	void (*poll)(JNIEnv *) = (void (*)(JNIEnv *))(*env)->reserved2;

	if(poll) poll(env);
}

static LONG Call(JNIEnv *env, struct NetRequest *request, LONG command, LONG socket) {
	request->command = command;
	request->socket = socket;
	request->owner = Owner((JavaVM *)(*env)->reserved0);
	return NetCall(request, Poll, env);
}

/* A request with a part of a byte array */
static LONG CallData(JNIEnv *env, struct NetRequest *request, LONG command, LONG socket, jbyteArray buffer, jint offset, jint length) {
	jbyte *data = (*env)->GetByteArrayElements(env, buffer, NULL);
	LONG result;

	if(!data) return NET_ERROR_MEMORY;
	request->data = (UBYTE *)data + offset;
	request->length = length;
	result = Call(env, request, command, socket);
	(*env)->ReleaseByteArrayElements(env, buffer, data, 0);
	return result;
}

/* The address and the port of the other end go to an int[2] */
static void StoreAddress(JNIEnv *env, struct NetRequest *request, jintArray from) {
	jint values[2];

	if(!from) return;
	values[0] = request->address;
	values[1] = request->port & 0xFFFF;
	(*env)->SetIntArrayRegion(env, from, 0, 2, values);
}

JNIEXPORT jint JNICALL Java_de_jamiga_io_Net_socket(JNIEnv *env, jclass clazz, jboolean stream) {
	struct NetRequest request;

	request.timeout = 0;
	request.value = stream;
	return Call(env, &request, NET_SOCKET, 0);
}

JNIEXPORT jint JNICALL Java_de_jamiga_io_Net_connect(JNIEnv *env, jclass clazz, jint socket, jint address, jint port, jint timeout) {
	struct NetRequest request;

	request.timeout = timeout;
	request.address = address;
	request.port = port;
	return Call(env, &request, NET_CONNECT, socket);
}

JNIEXPORT jint JNICALL Java_de_jamiga_io_Net_finishConnect(JNIEnv *env, jclass clazz, jint socket, jint timeout) {
	struct NetRequest request;

	request.timeout = timeout;
	return Call(env, &request, NET_FINISH, socket);
}

JNIEXPORT jint JNICALL Java_de_jamiga_io_Net_writeSome(JNIEnv *env, jclass clazz, jint socket, jbyteArray buffer, jint offset, jint length) {
	struct NetRequest request;

	request.timeout = -1;
	return CallData(env, &request, NET_WRITE, socket, buffer, offset, length);
}

/* An int[] is an array of struct NetSelect */
JNIEXPORT jint JNICALL Java_de_jamiga_io_Net_select(JNIEnv *env, jclass clazz, jint id, jintArray sockets, jint count, jint timeout) {
	struct NetRequest request;
	jint *data = (*env)->GetIntArrayElements(env, sockets, NULL);
	LONG result;

	if(!data) return NET_ERROR_MEMORY;
	request.timeout = timeout;
	request.data = (UBYTE *)data;
	request.length = count;
	request.value = id;
	result = Call(env, &request, NET_SELECT, 0);
	(*env)->ReleaseIntArrayElements(env, sockets, data, 0);
	return result;
}

JNIEXPORT jint JNICALL Java_de_jamiga_io_Net_wake(JNIEnv *env, jclass clazz, jint id) {
	struct NetRequest request;

	request.timeout = 0;
	request.value = id;
	return Call(env, &request, NET_WAKE, 0);
}

JNIEXPORT jint JNICALL Java_de_jamiga_io_Net_bind(JNIEnv *env, jclass clazz, jint socket, jint address, jint port) {
	struct NetRequest request;

	request.timeout = 0;
	request.address = address;
	request.port = port;
	return Call(env, &request, NET_BIND, socket);
}

JNIEXPORT jint JNICALL Java_de_jamiga_io_Net_listen(JNIEnv *env, jclass clazz, jint socket, jint backlog) {
	struct NetRequest request;

	request.timeout = 0;
	request.value = backlog;
	return Call(env, &request, NET_LISTEN, socket);
}

JNIEXPORT jint JNICALL Java_de_jamiga_io_Net_accept(JNIEnv *env, jclass clazz, jint socket, jint timeout, jintArray from) {
	struct NetRequest request;
	LONG result;

	request.timeout = timeout;
	result = Call(env, &request, NET_ACCEPT, socket);
	if(result >= 0) StoreAddress(env, &request, from);
	return result;
}

JNIEXPORT jint JNICALL Java_de_jamiga_io_Net_read(JNIEnv *env, jclass clazz, jint socket, jbyteArray buffer, jint offset, jint length, jint timeout) {
	struct NetRequest request;

	request.timeout = timeout;
	return CallData(env, &request, NET_READ, socket, buffer, offset, length);
}

JNIEXPORT jint JNICALL Java_de_jamiga_io_Net_write(JNIEnv *env, jclass clazz, jint socket, jbyteArray buffer, jint offset, jint length) {
	struct NetRequest request;

	request.timeout = 0;
	return CallData(env, &request, NET_WRITE, socket, buffer, offset, length);
}

JNIEXPORT jint JNICALL Java_de_jamiga_io_Net_sendTo(JNIEnv *env, jclass clazz, jint socket, jbyteArray buffer, jint offset, jint length, jint address, jint port) {
	struct NetRequest request;

	request.timeout = 0;
	request.address = address;
	request.port = port;
	return CallData(env, &request, NET_SENDTO, socket, buffer, offset, length);
}

JNIEXPORT jint JNICALL Java_de_jamiga_io_Net_receive(JNIEnv *env, jclass clazz, jint socket, jbyteArray buffer, jint offset, jint length, jint timeout, jboolean peek, jintArray from) {
	struct NetRequest request;
	LONG result;

	request.timeout = timeout;
	request.value = peek;
	result = CallData(env, &request, NET_RECEIVE, socket, buffer, offset, length);
	if(result >= 0) StoreAddress(env, &request, from);
	return result;
}

JNIEXPORT jint JNICALL Java_de_jamiga_io_Net_available(JNIEnv *env, jclass clazz, jint socket) {
	struct NetRequest request;

	request.timeout = 0;
	return Call(env, &request, NET_AVAILABLE, socket);
}

JNIEXPORT jint JNICALL Java_de_jamiga_io_Net_close(JNIEnv *env, jclass clazz, jint socket) {
	struct NetRequest request;

	request.timeout = 0;
	return Call(env, &request, NET_CLOSE, socket);
}

JNIEXPORT jint JNICALL Java_de_jamiga_io_Net_shutdown(JNIEnv *env, jclass clazz, jint socket, jboolean output) {
	struct NetRequest request;

	request.timeout = 0;
	request.value = output ? 1 : 0;
	return Call(env, &request, NET_SHUTDOWN, socket);
}

JNIEXPORT jint JNICALL Java_de_jamiga_io_Net_getOption(JNIEnv *env, jclass clazz, jint socket, jint option, jintArray value) {
	struct NetRequest request;
	jint number;
	LONG result;

	request.timeout = 0;
	request.option = option;
	request.value = 0;
	result = Call(env, &request, NET_GETOPTION, socket);
	number = request.value;
	if(result >= 0) (*env)->SetIntArrayRegion(env, value, 0, 1, &number);
	return result;
}

JNIEXPORT jint JNICALL Java_de_jamiga_io_Net_setOption(JNIEnv *env, jclass clazz, jint socket, jint option, jint value) {
	struct NetRequest request;

	request.timeout = 0;
	request.option = option;
	request.value = value;
	return Call(env, &request, NET_SETOPTION, socket);
}

JNIEXPORT jint JNICALL Java_de_jamiga_io_Net_name(JNIEnv *env, jclass clazz, jint socket, jboolean other, jintArray from) {
	struct NetRequest request;
	LONG result;

	request.timeout = 0;
	request.value = other;
	result = Call(env, &request, NET_NAME, socket);
	if(result >= 0) StoreAddress(env, &request, from);
	return result;
}

JNIEXPORT jint JNICALL Java_de_jamiga_io_Net_group(JNIEnv *env, jclass clazz, jint socket, jint address, jint device, jboolean join) {
	struct NetRequest request;

	request.timeout = 0;
	request.address = address;
	request.value = device;
	request.option = join;
	return Call(env, &request, NET_GROUP, socket);
}

/* --- names --- */

/* bsdsocket.library for this thread. The calls below use the variable
   SocketBase */
static struct Library *OpenStack(LONG *error) {
	struct Process *me = (struct Process *)FindTask(NULL);
	APTR window = me->pr_WindowPtr;
	struct Library *SocketBase;

	me->pr_WindowPtr = (APTR)-1;
	SocketBase = OpenLibrary((STRPTR)"bsdsocket.library", 3);
	me->pr_WindowPtr = window;
	if(!SocketBase) return NULL;
	*error = 0;
	// CTRL-E: the VM wants to end this thread (CTRL-C: see src/ctrlc.c)
	SocketBaseTags(SBTM_SETVAL(SBTC_ERRNOPTR(sizeof(*error))), (ULONG)error,
	               SBTM_SETVAL(SBTC_BREAKMASK), SIGBREAKF_CTRL_E | SIGBREAKF_CTRL_C, TAG_END);
	return SocketBase;
}

/* CTRL-E is also how the VM wakes a thread, for the garbage collector for
   example, and it may still be set from then. It would end a lookup at once,
   so it is taken away first. Poll() sees whether the thread has to end */
static void ClearWakeUp(JNIEnv *env) {
	SetSignal(0L, SIGBREAKF_CTRL_E);
	Poll(env);
}

/* Was a lookup without a result only stopped by such a signal? AmiTCP says
   EINTR. Roadshow (AmigaOS 4.1) says "try again" in h_errno and nothing in
   errno, and the signal is still set */
static BOOL WokenUp(LONG error) {
	return error == E_INTR || (SetSignal(0L, 0L) & SIGBREAKF_CTRL_E);
}

JNIEXPORT jint JNICALL Java_de_jamiga_io_Net_lookup(JNIEnv *env, jclass clazz, jstring host, jintArray addresses) {
	struct Library *SocketBase;
	struct hostent *entry;
	const char *name;
	jint found[16];
	LONG error, count, max = (*env)->GetArrayLength(env, addresses);

	for(;;) {
		ClearWakeUp(env);
		SocketBase = OpenStack(&error);
		if(!SocketBase) return NET_ERROR_NOSTACK;
		name = (*env)->GetStringUTFChars(env, host, NULL);
		entry = name ? gethostbyname((STRPTR)name) : NULL;
		count = 0;
		if(entry && entry->h_addrtype == AF_INET && entry->h_length == 4)
			for(; count < 16 && count < max && entry->h_addr_list[count]; count++)
				memcpy(&found[count], entry->h_addr_list[count], 4);
		if(name) (*env)->ReleaseStringUTFChars(env, host, name);
		CloseLibrary(SocketBase);
		if(count || !WokenUp(error)) break;
	}
	if(count) (*env)->SetIntArrayRegion(env, addresses, 0, count, found);
	return count;
}

JNIEXPORT jstring JNICALL Java_de_jamiga_io_Net_lookupName(JNIEnv *env, jclass clazz, jint address) {
	struct Library *SocketBase;
	struct hostent *entry;
	char name[256];
	LONG error;

	for(;;) {
		ClearWakeUp(env);
		SocketBase = OpenStack(&error);
		if(!SocketBase) return NULL;
		entry = gethostbyaddr((APTR)&address, 4, AF_INET);
		name[0] = 0;
		if(entry && entry->h_name) {
			strncpy(name, (char *)entry->h_name, sizeof(name) - 1);
			name[sizeof(name) - 1] = 0;
		}
		CloseLibrary(SocketBase);
		if(name[0] || !WokenUp(error)) break;
	}
	return name[0] ? (*env)->NewStringUTF(env, name) : NULL;
}

JNIEXPORT jstring JNICALL Java_de_jamiga_io_Net_hostName(JNIEnv *env, jclass clazz) {
	struct Library *SocketBase;
	char name[256];
	LONG error;

	SocketBase = OpenStack(&error);
	if(!SocketBase) return NULL;
	name[0] = 0;
	if(gethostname((APTR)name, sizeof(name) - 1) < 0) name[0] = 0;
	name[sizeof(name) - 1] = 0;
	CloseLibrary(SocketBase);
	return name[0] ? (*env)->NewStringUTF(env, name) : NULL;
}

JNIEXPORT jint JNICALL Java_de_jamiga_io_Net_hostAddress(JNIEnv *env, jclass clazz) {
	struct Library *SocketBase;
	LONG error;
	jint address;

	SocketBase = OpenStack(&error);
	if(!SocketBase) return 0;
	address = gethostid();
	CloseLibrary(SocketBase);
	return address;
}
