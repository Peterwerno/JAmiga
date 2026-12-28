/*
 * File:    java-ssl/tls.h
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
 * TLS connections (https) for JAmiga, on top of BearSSL (TLS 1.2) and
 * picotls (TLS 1.3, see tls13.h). This part knows
 * neither Java nor sockets: bytes from the network go in and bytes for the
 * network come out. So it can be tested on other machines (ci/tlstest.c).
 *
 * To save time while the server waits, the handshake is done first and the
 * certificates are checked after it. Until TlsVerify() has said yes,
 * nothing is passed on in either direction.
 */

#ifndef JAMIGA_TLS_H
#define JAMIGA_TLS_H

#include "bearssl.h"

#define TLS_CERTIFICATES	10	/* the most that a server may send */
#define TLS_CERTIFICATE_SIZE	16384

/* What Tls... functions return below 0: minus an error of BearSSL, or: */
#define TLS_ERROR_ROOT		(-1001)	/* no root certificate for this server */
#define TLS_ERROR_ORDER		(-1002)	/* called too early or too late */
#define TLS_ERROR_MEMORY	(-1003)
#define TLS_ERROR_USAGE		(-1004)	/* the certificate is not meant for this */

/* What TlsError() returns besides the errors of BearSSL: */
#define TLS_MODERN_ERROR	1024	/* and an alert or an error of picotls */
#define TLS_DOWNGRADED		2048	/* somebody wants less than TLS 1.3 */

/* For TlsVersions() */
#define TLS_VERSION_12	1
#define TLS_VERSION_13	2

/* A certificate as it came */
struct TlsCertificate {
	unsigned char	*data;
	size_t		length;
};

struct Tls {
	br_ssl_client_context client;	/* must be first */
	const br_x509_class *x509;
	br_x509_minimal_context minimal;
	br_ec_impl	curves;		/* for the exchange of keys */
	struct Tls	*next;		/* for the user of this module */
	void		*owner;

	struct TlsCertificate certificates[TLS_CERTIFICATES];
	int		count;		/* certificates */
	int		problem;	/* with the certificates, an error of BearSSL */
	int		checked;	/* certificates given to minimal */
	int		verified;
	int		started;	/* TlsStart() was called */
	int		offline;	/* certificates came from TlsAdd() */
	int		resuming;	/* TlsStart() got a session with this ID: */
	unsigned char	sessionId[32];
	br_x509_pkey	key;		/* of the server */
	unsigned char	keyData[BR_X509_BUFSIZE_KEY];

	struct Modern	*modern;	/* TLS 1.3 (tls13.c), or NULL */
	int		versions;	/* that are offered */
	int		both;		/* both were, but the server knows only 1.2 */
	int		newTicket;	/* set when one has come, see TlsTicket() */
	int		pss;		/* its signature, see TlsSignatureByte() */

	/* A pair of keys for Curve25519, made before the connection */
	int		prepared;
	unsigned char	privateKey[32], publicKey[32];

	char		name[256];	/* of the server, for SNI */
	unsigned char	buffer[BR_SSL_BUFSIZE_INPUT + 2048 + 85];
};

/* fast: 68020 or better. Once, before anything else */
void TlsInit(int fast);

/* name: of the server, or NULL. seed: random bytes */
struct Tls *TlsCreate(const char *name, const unsigned char *seed, size_t length);
void TlsFree(struct Tls *tls);
/* Before TlsStart(), if the server has answered without this that nothing
   fits (alert 40): it may have a certificate for the curve P-384 */
void TlsAllCurves(struct Tls *tls);
/* Before TlsStart(): TLS_VERSION_..., both if this is not called */
void TlsVersions(struct Tls *tls, int versions);
/* Computes the keys. Not needed, but saves the server from waiting */
void TlsPrepare(struct Tls *tls);
/* Begins the handshake, if possible with the keys of an older connection to
   the same server: session for TLS 1.2 or a ticket for TLS 1.3 (or NULL) */
void TlsStart(struct Tls *tls, const br_ssl_session_parameters *session, const unsigned char *ticket, size_t length);

/* 0, or an error */
int TlsError(struct Tls *tls);
/* BR_SSL_CLOSED, BR_SSL_SENDREC, BR_SSL_RECVREC; BR_SSL_SENDAPP and
   BR_SSL_RECVAPP only when the server is verified */
unsigned TlsState(struct Tls *tls);
/* The handshake is done, TlsVerify() has to follow */
int TlsConnected(struct Tls *tls);
/* The number of bytes taken from data */
size_t TlsReceived(struct Tls *tls, const unsigned char *data, size_t length);
/* The number of bytes put into data, which have to be sent */
size_t TlsToSend(struct Tls *tls, unsigned char *data, size_t length);
size_t TlsRead(struct Tls *tls, unsigned char *data, size_t length);
size_t TlsWrite(struct Tls *tls, const unsigned char *data, size_t length);
void TlsFlush(struct Tls *tls);
void TlsClose(struct Tls *tls);

/*
 * Checks one more certificate; the first call begins with that of the
 * server. days and seconds are the time, days since the year 0. roots has
 * root certificates in the format of ci/cacerts.py, at least all with the
 * name that TlsIssuer() has. shared: these are the usual ones, so the
 * results may be kept for other connections.
 * Returns 1: verified, 0: go on with the next one, or an error.
 */
int TlsVerify(struct Tls *tls, unsigned long days, unsigned long seconds, const unsigned char *roots, size_t length, int shared);
/* Instead: whoever calls this has checked the certificates, or there are
   none as it is an older session */
int TlsTrust(struct Tls *tls);
/* If the server took the older session */
int TlsResumed(struct Tls *tls);
/* TLS 1.3: what the server has sent for later connections. It comes at any
   time after the handshake, also more than once; NULL: nothing yet */
const unsigned char *TlsTicket(struct Tls *tls, size_t *length);
/* 1 if an earlier connection has shown that the certificate of the server
   can be checked without roots */
int TlsKnown(struct Tls *tls);
/* The first four bytes of the SHA-256 of the name of who has signed the
   certificate that TlsVerify() checks next; 0 if there is none */
unsigned long TlsIssuer(struct Tls *tls);

/* Adds a certificate as if the server had sent it: to check some without a
   connection (no TlsStart()), or to ask TlsMatches() after TlsTrust() for an
   older session, which has none. 0: not possible */
int TlsAdd(struct Tls *tls, const unsigned char *certificate, size_t length);

/* If the certificate of the server is for this name (or address, "1.2.3.4") */
int TlsMatches(struct Tls *tls, const char *name);

/* A certificate (DER) as a root for TlsVerify(); returns the length or 0 */
size_t TlsMakeRoot(const unsigned char *certificate, size_t length, unsigned char *root, size_t max);

/* For tls13.c: what is offered for TLS 1.2 */
extern const uint16_t TlsSuites[];
extern const int TlsSuiteCount;

/* For ssl_hs_client.c of BearSSL, which does not know signatures with PSS.
   A server that knows TLS 1.3 may take them with TLS 1.2, too */
int TlsSignatureByte(br_ssl_client_context *client, int byte);
void TlsSignatureNext(br_ssl_client_context *client);
int TlsUsesPss(br_ssl_client_context *client);
/* id: of the hash (BearSSL) */
int TlsCheckPss(int id, const unsigned char *hash, const br_rsa_public_key *key, const unsigned char *signature, size_t length);

#endif /* JAMIGA_TLS_H */
