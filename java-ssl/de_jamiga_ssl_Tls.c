/*
 * File:    java-ssl/de_jamiga_ssl_Tls.c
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
 * The native methods of de.jamiga.ssl.Tls: tls.h for Java. A connection is
 * the address of its struct Tls. The Java class takes care that two threads
 * do not use the same one at the same time.
 */

#include <string.h>

#include <exec/types.h>
#include <exec/memory.h>
#include <proto/exec.h>
#ifdef JA_NATIVE_PPC
#undef Move		/* (graphics.library has one, too) */
#define Move TlsMove
#endif

#include "de_jamiga_ssl_Tls.h"
#include "tls.h"
#include "random.h"

extern struct ExecBase *SysBase;

/* Added to the states of BearSSL: TlsConnected() */
#define STATE_CONNECTED	0x100
#define STATE_TICKET	0x200		/* TlsTicket() has a new one */

/* All connections, to give back those of a program that has ended */
static struct Tls *connections;

/* The connection, or NULL if it is not (or no longer) one */
static struct Tls *Get(jint handle) {
	struct Tls *tls;

	Forbid();
	for(tls = connections; tls && tls != (struct Tls *)handle; tls = tls->next);
	Permit();
	return tls;
}

static void Remember(struct Tls *tls, void *owner) {
	tls->owner = owner;
	Forbid();
	tls->next = connections;
	connections = tls;
	Permit();
}

/* Takes one out of the list: this one, or one with this owner */
static struct Tls *Forget(jint handle, void *owner) {
	struct Tls **link, *tls;

	Forbid();
	for(link = &connections; (tls = *link); link = &tls->next)
		if(owner ? tls->owner == owner : tls == (struct Tls *)handle) {
			*link = tls->next;
			break;
		}
	Permit();
	return tls;
}

JNIEXPORT void JNICALL Java_de_jamiga_ssl_Tls_unload(JavaVM *vm, void *reserved) {
	struct Tls *tls;

	while((tls = Forget(0, (*vm)->reserved2))) TlsFree(tls);
}

JNIEXPORT jint JNICALL Java_de_jamiga_ssl_Tls_create(JNIEnv *env, jclass clazz, jstring host) {
	const char *name = host ? (*env)->GetStringUTFChars(env, host, NULL) : NULL;
	unsigned char seed[32];
	struct Tls *tls;

	RandomSeed(seed);
	tls = TlsCreate(name, seed, sizeof(seed));
	memset(seed, 0, sizeof(seed));
	if(name) (*env)->ReleaseStringUTFChars(env, host, name);
	if(tls) Remember(tls, (*(JavaVM *)(*env)->reserved0)->reserved2);
	return (jint)tls;
}

JNIEXPORT void JNICALL Java_de_jamiga_ssl_Tls_prepare(JNIEnv *env, jclass clazz, jint handle) {
	struct Tls *tls = Get(handle);

	if(tls) TlsPrepare(tls);
}

JNIEXPORT void JNICALL Java_de_jamiga_ssl_Tls_allCurves(JNIEnv *env, jclass clazz, jint handle) {
	struct Tls *tls = Get(handle);

	if(tls) TlsAllCurves(tls);
}

JNIEXPORT void JNICALL Java_de_jamiga_ssl_Tls_start(JNIEnv *env, jclass clazz, jint handle, jint versions, jbyteArray session, jbyteArray ticket) {
	struct Tls *tls = Get(handle);
	br_ssl_session_parameters parameters;
	int resume = session && (*env)->GetArrayLength(env, session) == sizeof(parameters);

	if(resume) (*env)->GetByteArrayRegion(env, session, 0, sizeof(parameters), (jbyte *)&parameters);
	if(tls) {
		jbyte *data = ticket ? (*env)->GetByteArrayElements(env, ticket, NULL) : NULL;

		TlsVersions(tls, versions);
		TlsStart(tls, resume ? &parameters : NULL, (unsigned char *)data, data ? (*env)->GetArrayLength(env, ticket) : 0);
		if(data) (*env)->ReleaseByteArrayElements(env, ticket, data, 0);
	}
	memset(&parameters, 0, sizeof(parameters));
}

JNIEXPORT jint JNICALL Java_de_jamiga_ssl_Tls_state(JNIEnv *env, jclass clazz, jint handle) {
	struct Tls *tls = Get(handle);

	if(!tls) return BR_SSL_CLOSED;
	return TlsState(tls) | (TlsConnected(tls) ? STATE_CONNECTED : 0) | (tls->newTicket ? STATE_TICKET : 0);
}

JNIEXPORT jint JNICALL Java_de_jamiga_ssl_Tls_error(JNIEnv *env, jclass clazz, jint handle) {
	struct Tls *tls = Get(handle);

	return tls ? TlsError(tls) : 0;
}

/* One of the functions that move bytes, with a part of an array */
static jint Move(JNIEnv *env, struct Tls *tls, jbyteArray array, jint offset, jint length, int what) {
	jbyte *data;
	size_t n = 0;

	if(!tls || length <= 0) return 0;
	data = (*env)->GetByteArrayElements(env, array, NULL);
	if(!data) return 0;
	switch(what) {
	case 0: n = TlsReceived(tls, (unsigned char *)data + offset, length); break;
	case 1: n = TlsToSend(tls, (unsigned char *)data + offset, length); break;
	case 2: n = TlsRead(tls, (unsigned char *)data + offset, length); break;
	case 3: n = TlsWrite(tls, (unsigned char *)data + offset, length); break;
	}
	(*env)->ReleaseByteArrayElements(env, array, data, 0);
	return n;
}

JNIEXPORT jint JNICALL Java_de_jamiga_ssl_Tls_received(JNIEnv *env, jclass clazz, jint handle, jbyteArray data, jint offset, jint length) {
	RandomEvent();
	return Move(env, Get(handle), data, offset, length, 0);
}

JNIEXPORT jint JNICALL Java_de_jamiga_ssl_Tls_toSend(JNIEnv *env, jclass clazz, jint handle, jbyteArray data) {
	return Move(env, Get(handle), data, 0, (*env)->GetArrayLength(env, data), 1);
}

JNIEXPORT jint JNICALL Java_de_jamiga_ssl_Tls_read(JNIEnv *env, jclass clazz, jint handle, jbyteArray data, jint offset, jint length) {
	return Move(env, Get(handle), data, offset, length, 2);
}

JNIEXPORT jint JNICALL Java_de_jamiga_ssl_Tls_write(JNIEnv *env, jclass clazz, jint handle, jbyteArray data, jint offset, jint length) {
	return Move(env, Get(handle), data, offset, length, 3);
}

JNIEXPORT void JNICALL Java_de_jamiga_ssl_Tls_flush(JNIEnv *env, jclass clazz, jint handle) {
	struct Tls *tls = Get(handle);

	if(tls) TlsFlush(tls);
}

JNIEXPORT void JNICALL Java_de_jamiga_ssl_Tls_close(JNIEnv *env, jclass clazz, jint handle) {
	struct Tls *tls = Get(handle);

	if(tls) TlsClose(tls);
}

JNIEXPORT void JNICALL Java_de_jamiga_ssl_Tls_free(JNIEnv *env, jclass clazz, jint handle) {
	TlsFree(Forget(handle, NULL));
}

JNIEXPORT jint JNICALL Java_de_jamiga_ssl_Tls_issuer(JNIEnv *env, jclass clazz, jint handle) {
	struct Tls *tls = Get(handle);

	return tls ? TlsIssuer(tls) : 0;
}

JNIEXPORT jboolean JNICALL Java_de_jamiga_ssl_Tls_known(JNIEnv *env, jclass clazz, jint handle) {
	struct Tls *tls = Get(handle);

	return tls && TlsKnown(tls);
}

JNIEXPORT jint JNICALL Java_de_jamiga_ssl_Tls_verify(JNIEnv *env, jclass clazz, jint handle, jint days, jint seconds, jbyteArray roots, jint length, jboolean shared) {
	struct Tls *tls = Get(handle);
	jbyte *data = NULL;
	jint result;

	if(!tls) return TLS_ERROR_ORDER;
	if(roots && length > 0) {
		data = (*env)->GetByteArrayElements(env, roots, NULL);
		if(!data) return TLS_ERROR_MEMORY;
	}
	result = TlsVerify(tls, days, seconds, (unsigned char *)data, data ? length : 0, shared);
	if(data) (*env)->ReleaseByteArrayElements(env, roots, data, 0);
	return result;
}

JNIEXPORT jint JNICALL Java_de_jamiga_ssl_Tls_trust(JNIEnv *env, jclass clazz, jint handle) {
	struct Tls *tls = Get(handle);

	return tls ? TlsTrust(tls) : TLS_ERROR_ORDER;
}

JNIEXPORT jboolean JNICALL Java_de_jamiga_ssl_Tls_resumed(JNIEnv *env, jclass clazz, jint handle) {
	struct Tls *tls = Get(handle);

	return tls && TlsResumed(tls);
}

JNIEXPORT jboolean JNICALL Java_de_jamiga_ssl_Tls_add(JNIEnv *env, jclass clazz, jint handle, jbyteArray certificate) {
	struct Tls *tls = Get(handle);
	jbyte *data = (*env)->GetByteArrayElements(env, certificate, NULL);
	int result;

	if(!data) return 0;
	result = tls && TlsAdd(tls, (unsigned char *)data, (*env)->GetArrayLength(env, certificate));
	(*env)->ReleaseByteArrayElements(env, certificate, data, 0);
	return result;
}

JNIEXPORT jboolean JNICALL Java_de_jamiga_ssl_Tls_matches(JNIEnv *env, jclass clazz, jint handle, jstring host) {
	struct Tls *tls = Get(handle);
	const char *name = (*env)->GetStringUTFChars(env, host, NULL);
	int result;

	if(!name) return 0;
	result = tls && TlsMatches(tls, name);
	(*env)->ReleaseStringUTFChars(env, host, name);
	return result;
}

static jbyteArray Bytes(JNIEnv *env, const void *data, size_t length) {
	jbyteArray array = (*env)->NewByteArray(env, length);

	if(array) (*env)->SetByteArrayRegion(env, array, 0, length, (jbyte *)data);
	return array;
}

JNIEXPORT jbyteArray JNICALL Java_de_jamiga_ssl_Tls_certificate(JNIEnv *env, jclass clazz, jint handle, jint number) {
	struct Tls *tls = Get(handle);

	if(!tls || number < 0 || number >= tls->count) return NULL;
	return Bytes(env, tls->certificates[number].data, tls->certificates[number].length);
}

JNIEXPORT jbyteArray JNICALL Java_de_jamiga_ssl_Tls_session(JNIEnv *env, jclass clazz, jint handle) {
	struct Tls *tls = Get(handle);

	return tls ? Bytes(env, &tls->client.eng.session, sizeof(br_ssl_session_parameters)) : NULL;
}

JNIEXPORT jbyteArray JNICALL Java_de_jamiga_ssl_Tls_ticket(JNIEnv *env, jclass clazz, jint handle) {
	struct Tls *tls = Get(handle);
	size_t length;
	const unsigned char *ticket = tls ? TlsTicket(tls, &length) : NULL;

	if(!ticket) return NULL;
	tls->newTicket = 0;
	return Bytes(env, ticket, length);
}

JNIEXPORT jbyteArray JNICALL Java_de_jamiga_ssl_Tls_makeRoot(JNIEnv *env, jclass clazz, jbyteArray certificate) {
	jsize length = (*env)->GetArrayLength(env, certificate);
	jbyte *data = (*env)->GetByteArrayElements(env, certificate, NULL);
	unsigned char *root = AllocVec(4096, MEMF_PUBLIC);
	jbyteArray result = NULL;
	size_t n = 0;

	if(data && root) n = TlsMakeRoot((unsigned char *)data, length, root, 4096);
	if(data) (*env)->ReleaseByteArrayElements(env, certificate, data, 0);
	if(n) result = Bytes(env, root, n);
	if(root) FreeVec(root);
	return result;
}
