/*
 * File:    java-ssl/tls.c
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
 * TLS connections, see tls.h
 */

#include <stddef.h>
#include <string.h>

#include "inner.h"
#include "tls.h"
#include "tls13.h"
#include "bignum.h"
#include "curves.h"
#include "cipher.h"

#if defined(__m68k__) || defined(__mc68000__) || defined(JA_NATIVE_PPC)

#include <exec/memory.h>
#include <proto/exec.h>

extern struct ExecBase *SysBase;

#define NewMemory(size)	AllocVec(size, MEMF_PUBLIC | MEMF_CLEAR)
#define FreeMemory(p)	FreeVec(p)
/* for the few bytes that all connections share */
#undef Lock
#define Lock()		Forbid()
#define Unlock()	Permit()

#else

#include <stdlib.h>

#define NewMemory(size)	calloc(1, size)
#define FreeMemory(p)	free(p)
#undef Lock
#define Lock()
#define Unlock()

#endif

void *TlsAllocate(size_t size) {
	return NewMemory(size ? size : 1);
}

void TlsRelease(void *memory) {
	if(memory) FreeMemory(memory);
}

/* What is offered to the server for TLS 1.2, the best for us first. ChaCha20 takes less
   time than AES here. Nothing with SHA-1: servers for TLS 1.2 that have
   nothing else are hardly to be found */
const uint16_t TlsSuites[] = {
	BR_TLS_ECDHE_ECDSA_WITH_CHACHA20_POLY1305_SHA256,
	BR_TLS_ECDHE_RSA_WITH_CHACHA20_POLY1305_SHA256,
	BR_TLS_ECDHE_ECDSA_WITH_AES_128_GCM_SHA256,
	BR_TLS_ECDHE_RSA_WITH_AES_128_GCM_SHA256,
	BR_TLS_ECDHE_ECDSA_WITH_AES_256_GCM_SHA384,
	BR_TLS_ECDHE_RSA_WITH_AES_256_GCM_SHA384,
	BR_TLS_ECDHE_ECDSA_WITH_AES_128_CBC_SHA256,
	BR_TLS_ECDHE_RSA_WITH_AES_128_CBC_SHA256,
	BR_TLS_ECDHE_ECDSA_WITH_AES_256_CBC_SHA384,
	BR_TLS_ECDHE_RSA_WITH_AES_256_CBC_SHA384,
	BR_TLS_RSA_WITH_AES_128_GCM_SHA256,
	BR_TLS_RSA_WITH_AES_256_GCM_SHA384,
	BR_TLS_RSA_WITH_AES_128_CBC_SHA256,
	BR_TLS_RSA_WITH_AES_256_CBC_SHA256
};
const int TlsSuiteCount = sizeof(TlsSuites) / sizeof(TlsSuites[0]);

/* The smallest RSA key of a certificate: 2048 bits */
#define RSA_MINIMUM	256

/* --- DER --- */

struct Der {
	const unsigned char *next, *end;
};

/* The next element: its tag, or -1 at the end or if something is wrong.
   content gets what is in it, whole (if not NULL) all of it */
static int DerNext(struct Der *in, struct Der *content, struct Der *whole) {
	const unsigned char *p = in->next;
	size_t length;
	int tag, n;

	if(in->end - p < 2) return -1;
	tag = *p++;
	length = *p++;
	if((tag & 0x1F) == 0x1F) return -1;
	if(length & 0x80) {
		n = length & 0x7F;
		if(n < 1 || n > 3 || in->end - p < n) return -1;
		for(length = 0; n > 0; n--) length = (length << 8) | *p++;
	}
	if(length > (size_t)(in->end - p)) return -1;
	content->next = p;
	content->end = p + length;
	if(whole) {
		whole->next = in->next;
		whole->end = content->end;
	}
	in->next = content->end;
	return tag;
}

/* From the start of a certificate to the parts we need; 0 if it is broken */
static int Dissect(const struct TlsCertificate *certificate, struct Der *issuer, struct Der *subject, struct Der *rest) {
	struct Der in, tbs, part;
	int tag;

	in.next = certificate->data;
	in.end = in.next + certificate->length;
	if(DerNext(&in, &part, NULL) != 0x30) return 0;
	if(DerNext(&part, &tbs, NULL) != 0x30) return 0;
	tag = DerNext(&tbs, &part, NULL);
	if(tag == 0xA0) tag = DerNext(&tbs, &part, NULL);		/* version */
	if(tag != 0x02) return 0;					/* number */
	if(DerNext(&tbs, &part, NULL) != 0x30) return 0;		/* algorithm */
	if(DerNext(&tbs, &part, issuer) != 0x30) return 0;
	if(DerNext(&tbs, &part, NULL) != 0x30) return 0;		/* dates */
	if(DerNext(&tbs, &part, subject) != 0x30) return 0;
	if(DerNext(&tbs, &part, NULL) != 0x30) return 0;		/* key */
	*rest = tbs;
	return 1;
}

static uint32_t NameHash(const unsigned char *name, size_t length) {
	br_sha256_context sha;
	unsigned char hash[br_sha256_SIZE];

	br_sha256_init(&sha);
	br_sha256_update(&sha, name, length);
	br_sha256_out(&sha, hash);
	return ((uint32_t)hash[0] << 24) | ((uint32_t)hash[1] << 16) | ((uint32_t)hash[2] << 8) | hash[3];
}

/* --- keys --- */

/* Copies a key with its data, 0 if there is no room */
static int CopyKey(br_x509_pkey *to, unsigned char *data, size_t max, const br_x509_pkey *from) {
	to->key_type = from->key_type;
	if(from->key_type == BR_KEYTYPE_RSA) {
		size_t n = from->key.rsa.nlen, e = from->key.rsa.elen;

		if(n > max || e > max - n) return 0;
		memcpy(data, from->key.rsa.n, n);
		memcpy(data + n, from->key.rsa.e, e);
		to->key.rsa.n = data;
		to->key.rsa.nlen = n;
		to->key.rsa.e = data + n;
		to->key.rsa.elen = e;
		return 1;
	}
	if(from->key_type != BR_KEYTYPE_EC || from->key.ec.qlen > max) return 0;
	memcpy(data, from->key.ec.q, from->key.ec.qlen);
	to->key.ec.curve = from->key.ec.curve;
	to->key.ec.q = data;
	to->key.ec.qlen = from->key.ec.qlen;
	return 1;
}

/*
 * Authorities that have been checked, so that the next certificate signed by
 * one of them needs only one signature to be checked, not two or three. The
 * library mostly stays in memory when a program ends, and so do these.
 */
#define KNOWN_MAX	6

struct Known {
	uint32_t	issuer;		/* NameHash() */
	uint32_t	until;		/* day */
	size_t		nameLength;	/* 0: free */
	unsigned char	name[256];
	br_x509_pkey	key;
	unsigned char	keyData[BR_X509_BUFSIZE_KEY];
};

static struct Known known[KNOWN_MAX];
static int nextKnown;

static int FindKnown(struct Known *to, uint32_t issuer, uint32_t days) {
	int i, found = 0;

	Lock();
	for(i = 0; i < KNOWN_MAX && !found; i++)
		if(known[i].nameLength && known[i].issuer == issuer && known[i].until > days) {
			if(to) {
				*to = known[i];
				CopyKey(&to->key, to->keyData, sizeof(to->keyData), &known[i].key);
			}
			found = 1;
		}
	Unlock();
	return found;
}

static void Learn(const struct TlsCertificate *certificate) {
	br_x509_decoder_context *decoder;
	struct Der issuer, subject, rest;
	const br_x509_pkey *key;
	struct Known *entry;
	uint32_t hash;
	size_t length;

	if(!Dissect(certificate, &issuer, &subject, &rest)) return;
	length = subject.end - subject.next;
	if(length > sizeof(entry->name)) return;
	hash = NameHash(subject.next, length);
	decoder = NewMemory(sizeof(*decoder));
	if(!decoder) return;
	br_x509_decoder_init(decoder, 0, 0);
	br_x509_decoder_push(decoder, certificate->data, certificate->length);
	key = br_x509_decoder_get_pkey(decoder);
	if(key && decoder->isCA) {
		Lock();
		entry = &known[nextKnown];
		nextKnown = nextKnown < KNOWN_MAX - 1 ? nextKnown + 1 : 0;
		entry->issuer = hash;
		entry->until = decoder->notafter_days;
		memcpy(entry->name, subject.next, length);
		entry->nameLength = CopyKey(&entry->key, entry->keyData, sizeof(entry->keyData), key) ? length : 0;
		Unlock();
	}
	FreeMemory(decoder);
}

/* --- certificates during the handshake: they are only collected --- */

#define THIS(ctx)	((struct Tls *)((char *)(ctx) - offsetof(struct Tls, x509)))

static void StartChain(const br_x509_class **ctx, const char *name) {
	(void)ctx;
	(void)name;
}

static void StartCertificate(const br_x509_class **ctx, uint32_t length) {
	struct Tls *tls = THIS(ctx);
	struct TlsCertificate *certificate = &tls->certificates[tls->count];

	if(tls->problem) return;
	if(tls->count >= TLS_CERTIFICATES || length > TLS_CERTIFICATE_SIZE) {
		tls->problem = BR_ERR_X509_LIMIT_EXCEEDED;
		return;
	}
	certificate->length = 0;
	certificate->data = NewMemory(length + 1);
	if(!certificate->data) tls->problem = BR_ERR_X509_LIMIT_EXCEEDED;
}

/* BearSSL has checked that this is not more than announced */
static void AppendCertificate(const br_x509_class **ctx, const unsigned char *data, size_t length) {
	struct Tls *tls = THIS(ctx);
	struct TlsCertificate *certificate = &tls->certificates[tls->count];

	if(tls->problem) return;
	memcpy(certificate->data + certificate->length, data, length);
	certificate->length += length;
}

static void EndCertificate(const br_x509_class **ctx) {
	struct Tls *tls = THIS(ctx);

	if(!tls->problem) tls->count++;
}

/* The key of the server is needed now */
static unsigned EndChain(const br_x509_class **ctx) {
	struct Tls *tls = THIS(ctx);
	br_x509_decoder_context *decoder;
	const br_x509_pkey *key;

	if(tls->problem) return tls->problem;
	if(!tls->count) return tls->problem = BR_ERR_X509_EMPTY_CHAIN;
	decoder = NewMemory(sizeof(*decoder));
	if(!decoder) return tls->problem = BR_ERR_X509_LIMIT_EXCEEDED;
	br_x509_decoder_init(decoder, 0, 0);
	br_x509_decoder_push(decoder, tls->certificates[0].data, tls->certificates[0].length);
	key = br_x509_decoder_get_pkey(decoder);
	if(!key) {
		tls->problem = br_x509_decoder_last_error(decoder);
		if(!tls->problem) tls->problem = BR_ERR_X509_UNSUPPORTED;
	} else if(!CopyKey(&tls->key, tls->keyData, sizeof(tls->keyData), key)) {
		tls->problem = BR_ERR_X509_UNSUPPORTED;
	}
	FreeMemory(decoder);
	return tls->problem;
}

static const br_x509_pkey *GetKey(const br_x509_class *const *ctx, unsigned *usages) {
	struct Tls *tls = THIS(ctx);

	// TlsVerify() looks at what the certificate says about this
	if(usages) *usages = BR_KEYTYPE_KEYX | BR_KEYTYPE_SIGN;
	return tls->count && !tls->problem ? &tls->key : NULL;
}

static const br_x509_class collector = {
	sizeof(const br_x509_class *),
	StartChain, StartCertificate, AppendCertificate, EndCertificate, EndChain, GetKey
};

/* --- connections --- */

void TlsInit(int fast) {
	BigInit(fast);
	CipherInit(fast);
}

struct Tls *TlsCreate(const char *name, const unsigned char *seed, size_t length) {
	struct Tls *tls = NewMemory(sizeof(struct Tls));
	br_ssl_engine_context *engine;

	if(!tls) return NULL;
	if(name && strlen(name) >= sizeof(tls->name)) name = NULL;
	if(name) strcpy(tls->name, name);

	br_ssl_client_zero(&tls->client);
	engine = &tls->client.eng;
	br_ssl_engine_set_versions(engine, BR_TLS12, BR_TLS12);
	br_ssl_engine_set_suites(engine, TlsSuites, TlsSuiteCount);
	// The server must not come with another certificate later
	br_ssl_engine_add_flags(engine, BR_OPT_NO_RENEGOTIATION);

	br_ssl_engine_set_hash(engine, br_sha256_ID, &br_sha256_vtable);
	br_ssl_engine_set_hash(engine, br_sha384_ID, &br_sha384_vtable);
	br_ssl_engine_set_hash(engine, br_sha512_ID, &br_sha512_vtable);
	br_ssl_engine_set_prf_sha256(engine, &br_tls12_sha256_prf);
	br_ssl_engine_set_prf_sha384(engine, &br_tls12_sha384_prf);

	br_ssl_client_set_rsapub(&tls->client, FastRsaPublic);
	br_ssl_engine_set_rsavrfy(engine, FastRsaVerify);
	// Some servers would choose P-384 from all curves, which takes longer.
	// Those with a key for P-384 need it, see TlsAllCurves()
	tls->curves = CurvesEC;
	tls->curves.supported_curves &= ~((uint32_t)1 << BR_EC_secp384r1);
	br_ssl_engine_set_ec(engine, &tls->curves);
	br_ssl_engine_set_ecdsa(engine, CurvesVerify);

	br_ssl_engine_set_aes_cbc(engine, &br_aes_big_cbcenc_vtable, &br_aes_big_cbcdec_vtable);
	br_ssl_engine_set_aes_ctr(engine, &br_aes_big_ctr_vtable);
	br_ssl_engine_set_ghash(engine, &FastGhash);
	br_ssl_engine_set_chacha20(engine, &br_chacha20_ct_run);
	br_ssl_engine_set_poly1305(engine, &FastPoly1305);
	br_ssl_engine_set_cbc(engine, &br_sslrec_in_cbc_vtable, &br_sslrec_out_cbc_vtable);
	br_ssl_engine_set_gcm(engine, &br_sslrec_in_gcm_vtable, &br_sslrec_out_gcm_vtable);
	br_ssl_engine_set_chapol(engine, &br_sslrec_in_chapol_vtable, &br_sslrec_out_chapol_vtable);

	tls->x509 = &collector;
	br_ssl_engine_set_x509(engine, &tls->x509);
	br_ssl_engine_set_buffer(engine, tls->buffer, sizeof(tls->buffer), 1);
	br_ssl_engine_inject_entropy(engine, seed, length);
	ModernSeed(seed, length);
	tls->versions = TLS_VERSION_12 | TLS_VERSION_13;
	return tls;
}

void TlsFree(struct Tls *tls) {
	int i;

	if(!tls) return;
	ModernFree(tls);
	for(i = 0; i < TLS_CERTIFICATES; i++) if(tls->certificates[i].data) FreeMemory(tls->certificates[i].data);
	// keys and contents
	memset(tls, 0, sizeof(*tls));
	FreeMemory(tls);
}

void TlsAllCurves(struct Tls *tls) {
	tls->curves = CurvesEC;
}

void TlsVersions(struct Tls *tls, int versions) {
	tls->versions = versions;
}

void TlsPrepare(struct Tls *tls) {
	br_ssl_engine_context *engine = &tls->client.eng;

	if(tls->prepared || engine->rng_init_done != 2) return;
	br_hmac_drbg_generate(&engine->rng, tls->privateKey, 32);
	tls->prepared = CurvesEC.mulgen(tls->publicKey, tls->privateKey, 32, BR_EC_curve25519) == 32;
}

/* For BearSSL. A key is used once */
const unsigned char *TlsPreparedKey(br_ssl_client_context *ctx, int curve, unsigned char *key) {
	struct Tls *tls = (struct Tls *)ctx;

	if(curve != BR_EC_curve25519 || !tls->prepared) return NULL;
	memcpy(key, tls->privateKey, 32);
	memset(tls->privateKey, 0, 32);
	tls->prepared = 0;
	return tls->publicKey;
}

/*
 * The signature of the server with TLS 1.2 begins with two bytes: hash (4 to
 * 6) and kind (1: RSA). Since we also offer TLS 1.3, it can be 8 (PSS) and
 * the hash instead, which BearSSL gets the usual way round.
 */
void TlsSignatureNext(br_ssl_client_context *client) {
	struct Tls *tls = (struct Tls *)client;

	tls->pss = tls->both ? 1 : 0;
}

int TlsSignatureByte(br_ssl_client_context *client, int byte) {
	struct Tls *tls = (struct Tls *)client;
	int next = client->eng.hlen_in > 0 ? *client->eng.hbuf_in : 0;

	switch(tls->pss) {
	case 1:
		tls->pss = 0;
		if(byte != 8 || next < br_sha256_ID || next > br_sha512_ID) return byte;
		tls->pss = 2;
		return next;
	case 2:
		tls->pss = 3;
		return 1;
	}
	return byte;
}

int TlsUsesPss(br_ssl_client_context *client) {
	return ((struct Tls *)client)->pss == 3;
}

void TlsStart(struct Tls *tls, const br_ssl_session_parameters *session, const unsigned char *ticket, size_t length) {
	int classic = tls->versions & TLS_VERSION_12;

	if(session && session->session_id_len == 32 && classic) {
		br_ssl_engine_set_session_parameters(&tls->client.eng, session);
		memcpy(tls->sessionId, session->session_id, 32);
		tls->resuming = 1;
	}
	if(tls->offline) return;
	tls->started = 1;
	// A server that has an older session with TLS 1.2 does not know more
	if(!tls->resuming && (tls->versions & TLS_VERSION_13)) {
		if(!ModernStart(tls, classic, ticket, length)) br_ssl_engine_fail(&tls->client.eng, BR_ERR_BAD_STATE);
		return;
	}
	br_ssl_client_reset(&tls->client, tls->name[0] ? tls->name : NULL, tls->resuming);
}

const unsigned char *TlsTicket(struct Tls *tls, size_t *length) {
	return ModernTicket(tls, length);
}

int TlsResumed(struct Tls *tls) {
	const br_ssl_session_parameters *now = &tls->client.eng.session;

	if(tls->modern) return ModernResumed(tls);
	return tls->resuming && !tls->count && now->session_id_len == 32 && !memcmp(now->session_id, tls->sessionId, 32);
}

int TlsError(struct Tls *tls) {
	if(tls->modern) return ModernError(tls);
	return br_ssl_engine_last_error(&tls->client.eng);
}

unsigned TlsState(struct Tls *tls) {
	unsigned state;

	if(tls->modern) return ModernState(tls);
	state = br_ssl_engine_current_state(&tls->client.eng);
	if(!tls->verified) state &= ~(unsigned)(BR_SSL_SENDAPP | BR_SSL_RECVAPP);
	return state;
}

int TlsConnected(struct Tls *tls) {
	if(tls->modern) return ModernConnected(tls);
	return (br_ssl_engine_current_state(&tls->client.eng) & (BR_SSL_SENDAPP | BR_SSL_RECVAPP)) != 0;
}

size_t TlsReceived(struct Tls *tls, const unsigned char *data, size_t length) {
	size_t done = 0;

	if(tls->modern) return ModernReceived(tls, data, length);
	while(done < length) {
		size_t n;
		unsigned char *to = br_ssl_engine_recvrec_buf(&tls->client.eng, &n);

		if(!to) break;
		if(n > length - done) n = length - done;
		memcpy(to, data + done, n);
		br_ssl_engine_recvrec_ack(&tls->client.eng, n);
		done += n;
	}
	return done;
}

size_t TlsToSend(struct Tls *tls, unsigned char *data, size_t length) {
	size_t done = 0;

	if(tls->modern) return ModernToSend(tls, data, length);
	while(done < length) {
		size_t n;
		unsigned char *from = br_ssl_engine_sendrec_buf(&tls->client.eng, &n);

		if(!from) break;
		if(n > length - done) n = length - done;
		memcpy(data + done, from, n);
		br_ssl_engine_sendrec_ack(&tls->client.eng, n);
		done += n;
	}
	return done;
}

size_t TlsRead(struct Tls *tls, unsigned char *data, size_t length) {
	size_t n;
	unsigned char *from;

	if(!tls->verified) return 0;
	if(tls->modern) return ModernRead(tls, data, length);
	from = br_ssl_engine_recvapp_buf(&tls->client.eng, &n);
	if(!from) return 0;
	if(n > length) n = length;
	memcpy(data, from, n);
	if(n) br_ssl_engine_recvapp_ack(&tls->client.eng, n);
	return n;
}

size_t TlsWrite(struct Tls *tls, const unsigned char *data, size_t length) {
	size_t n;
	unsigned char *to;

	if(!tls->verified) return 0;
	if(tls->modern) return ModernWrite(tls, data, length);
	to = br_ssl_engine_sendapp_buf(&tls->client.eng, &n);
	if(!to) return 0;
	if(n > length) n = length;
	memcpy(to, data, n);
	if(n) br_ssl_engine_sendapp_ack(&tls->client.eng, n);
	return n;
}

void TlsFlush(struct Tls *tls) {
	if(!tls->modern) br_ssl_engine_flush(&tls->client.eng, 0);
}

void TlsClose(struct Tls *tls) {
	if(tls->modern) ModernClose(tls);
	else br_ssl_engine_close(&tls->client.eng);
}

/* --- checking the certificates --- */

/* One of ours: see ci/cacerts.py. Returns its length, 0 at the end */
static size_t ReadRoot(const unsigned char *p, size_t length, uint32_t *hash, br_x509_trust_anchor *anchor) {
	size_t total, n;

	if(length < 10) return 0;
	total = br_dec16be(p);
	if(total < 10 || total > length) return 0;
	*hash = br_dec32be(p + 2);
	anchor->flags = p[6] & 1 ? BR_X509_TA_CA : 0;
	n = br_dec16be(p + 7);
	length = total - 9;
	p += 9;
	if(n + 1 > length) return 0;
	anchor->dn.data = (unsigned char *)p;
	anchor->dn.len = n;
	p += n;
	length -= n + 1;
	if(*p) {
		anchor->pkey.key_type = BR_KEYTYPE_EC;
		anchor->pkey.key.ec.curve = *p;
		anchor->pkey.key.ec.q = (unsigned char *)p + 1;
		anchor->pkey.key.ec.qlen = length;
	} else {
		if(length < 3) return 0;
		n = br_dec16be(p + 1);
		p += 3;
		length -= 2;
		if(n >= length) return 0;
		anchor->pkey.key_type = BR_KEYTYPE_RSA;
		anchor->pkey.key.rsa.n = (unsigned char *)p;
		anchor->pkey.key.rsa.nlen = n;
		anchor->pkey.key.rsa.e = (unsigned char *)p + n;
		anchor->pkey.key.rsa.elen = length - n;
	}
	return total;
}

unsigned long TlsIssuer(struct Tls *tls) {
	struct Der issuer, subject, rest;

	if(tls->checked >= tls->count) return 0;
	if(!Dissect(&tls->certificates[tls->checked], &issuer, &subject, &rest)) return 0;
	return NameHash(issuer.next, issuer.end - issuer.next);
}

int TlsKnown(struct Tls *tls) {
	uint32_t issuer = TlsIssuer(tls);

	return !tls->checked && issuer && FindKnown(NULL, issuer, 0);
}

int TlsTrust(struct Tls *tls) {
	if(!TlsConnected(tls)) return TLS_ERROR_ORDER;
	if(!tls->count && !TlsResumed(tls)) return TLS_ERROR_ORDER;
	tls->verified = 1;
	return 1;
}

int TlsAdd(struct Tls *tls, const unsigned char *data, size_t length) {
	struct TlsCertificate *certificate = &tls->certificates[tls->count];

	if(tls->started && !(tls->verified && (tls->offline || TlsResumed(tls)))) return 0;
	if(tls->count >= TLS_CERTIFICATES || !length || length > TLS_CERTIFICATE_SIZE) return 0;
	certificate->data = NewMemory(length);
	if(!certificate->data) return 0;
	memcpy(certificate->data, data, length);
	certificate->length = length;
	tls->count++;
	tls->offline = 1;
	return 1;
}

/* Looks for an extension that is a list, content gets what is in it. The oid
   has three bytes. Returns 1, 0: there is none, -1: something is wrong */
static int FindExtension(const struct TlsCertificate *certificate, const unsigned char *oid, struct Der *content) {
	struct Der issuer, subject, rest, list, extension, part, value;
	int tag;

	if(!Dissect(certificate, &issuer, &subject, &rest)) return -1;
	while((tag = DerNext(&rest, &list, NULL)) != 0xA3) if(tag < 0) return 0;
	if(DerNext(&list, &part, NULL) != 0x30) return -1;
	list = part;
	while(DerNext(&list, &extension, NULL) == 0x30) {
		if(DerNext(&extension, &part, NULL) != 0x06) return -1;
		if(part.end - part.next != 3 || memcmp(part.next, oid, 3)) continue;
		tag = DerNext(&extension, &value, NULL);
		if(tag == 0x01) tag = DerNext(&extension, &value, NULL);	/* critical */
		return tag == 0x04 && DerNext(&value, content, NULL) == 0x30 ? 1 : -1;
	}
	return 0;
}

/* If the extension "extended key usage" allows a server, or is not there */
static int IsForServers(const struct TlsCertificate *certificate) {
	static const unsigned char extKeyUsage[] = { 0x55, 0x1D, 0x25 };
	static const unsigned char any[] = { 0x55, 0x1D, 0x25, 0x00 };
	static const unsigned char serverAuth[] = { 0x2B, 0x06, 0x01, 0x05, 0x05, 0x07, 0x03, 0x01 };
	struct Der list, part;
	int found = FindExtension(certificate, extKeyUsage, &list);

	if(found <= 0) return !found;
	while(DerNext(&list, &part, NULL) == 0x06) {
		size_t n = part.end - part.next;

		if(n == sizeof(any) && !memcmp(part.next, any, n)) return 1;
		if(n == sizeof(serverAuth) && !memcmp(part.next, serverAuth, n)) return 1;
	}
	return 0;
}

/* The certificate must allow what its key was used for */
static int CheckUsage(struct Tls *tls) {
	unsigned usages = 0, needed = BR_KEYTYPE_SIGN;
	const br_x509_class *const *x509 = (const br_x509_class *const *)&tls->minimal.vtable;

	switch(tls->client.eng.session.cipher_suite) {
	case BR_TLS_RSA_WITH_AES_128_GCM_SHA256:
	case BR_TLS_RSA_WITH_AES_256_GCM_SHA384:
	case BR_TLS_RSA_WITH_AES_128_CBC_SHA256:
	case BR_TLS_RSA_WITH_AES_256_CBC_SHA256:
		needed = BR_KEYTYPE_KEYX;
	}
	return (*x509)->get_pkey(x509, &usages) && (usages & needed) && IsForServers(&tls->certificates[0]);
}

int TlsVerify(struct Tls *tls, unsigned long days, unsigned long seconds, const unsigned char *roots, size_t length, int shared) {
	br_x509_trust_anchor anchors[4];
	br_x509_minimal_context *minimal = &tls->minimal;
	const br_x509_class **x509 = &minimal->vtable;
	struct TlsCertificate *certificate;
	struct Known *authority = NULL;
	uint32_t issuer, hash;
	size_t n;
	int count = 0, result;

	if(tls->verified) return 1;
	if(!(tls->offline || TlsConnected(tls)) || tls->checked >= tls->count) return TLS_ERROR_ORDER;
	certificate = &tls->certificates[tls->checked];
	issuer = TlsIssuer(tls);

	if(!tls->checked) {
		br_x509_minimal_init(minimal, &br_sha256_vtable, NULL, 0);
		br_x509_minimal_set_hash(minimal, br_sha256_ID, &br_sha256_vtable);
		br_x509_minimal_set_hash(minimal, br_sha384_ID, &br_sha384_vtable);
		br_x509_minimal_set_hash(minimal, br_sha512_ID, &br_sha512_vtable);
		br_x509_minimal_set_rsa(minimal, FastRsaVerify);
		br_x509_minimal_set_ecdsa(minimal, &CurvesEC, CurvesVerify);
		br_x509_minimal_set_minrsa(minimal, RSA_MINIMUM);
		br_x509_minimal_set_time(minimal, days, seconds);
		(*x509)->start_chain(x509, NULL);
		if(shared && issuer) {
			// An authority that was checked for another server
			authority = NewMemory(sizeof(*authority));
			if(authority && FindKnown(authority, issuer, days)) {
				anchors[0].flags = BR_X509_TA_CA;
				anchors[0].dn.data = authority->name;
				anchors[0].dn.len = authority->nameLength;
				anchors[0].pkey = authority->key;
				count = 1;
			}
		}
	}
	while(count < 4 && (n = ReadRoot(roots, length, &hash, &anchors[count]))) {
		if(hash == issuer) count++;
		roots += n;
		length -= n;
	}
	minimal->trust_anchors = anchors;
	minimal->trust_anchors_num = count;
	(*x509)->start_cert(x509, certificate->length);
	(*x509)->append(x509, certificate->data, certificate->length);
	(*x509)->end_cert(x509);
	minimal->trust_anchors = NULL;
	minimal->trust_anchors_num = 0;
	if(authority) FreeMemory(authority);
	tls->checked++;

	if(minimal->err == BR_ERR_X509_OK) {
		if(!CheckUsage(tls)) result = TLS_ERROR_USAGE;
		else {
			if(shared && tls->checked > 1) Learn(&tls->certificates[1]);
			tls->verified = 1;
			return 1;
		}
	} else if(minimal->err) result = -minimal->err;
	else if(tls->checked < tls->count) return 0;
	else result = TLS_ERROR_ROOT;
	tls->checked = tls->count;
	return result;
}

/* --- for whom a certificate is --- */

static int Lower(int c) {
	return c >= 'A' && c <= 'Z' ? c + 32 : c;
}

static int SameName(const unsigned char *a, const unsigned char *b, size_t length) {
	for(; length > 0; length--) if(Lower(*a++) != Lower(*b++)) return 0;
	return 1;
}

/* "*." stands for one part of the name, the first one */
static int NameFits(const unsigned char *pattern, size_t length, const unsigned char *name, size_t nameLength) {
	if(length == nameLength && SameName(pattern, name, length)) return 1;
	if(length < 3 || pattern[0] != '*' || pattern[1] != '.') return 0;
	pattern++;
	length--;
	// not for "*.com"
	if(!memchr(pattern + 1, '.', length - 1)) return 0;
	if(!nameLength || *name == '.') return 0;
	while(nameLength > 0 && *name != '.') {
		name++;
		nameLength--;
	}
	return length == nameLength && SameName(pattern, name, length);
}

/* "1.2.3.4" */
static int ReadAddress(const char *s, unsigned char *address) {
	int i, digits, value;

	for(i = 0; i < 4; i++) {
		for(value = digits = 0; *s >= '0' && *s <= '9' && digits < 3; digits++) value = value * 10 + *s++ - '0';
		if(!digits || value > 255) return 0;
		address[i] = value;
		if(*s++ != (i < 3 ? '.' : 0)) return 0;
	}
	return 1;
}

int TlsMatches(struct Tls *tls, const char *name) {
	static const unsigned char subjectAltName[] = { 0x55, 0x1D, 0x11 };
	struct Der part, names;
	unsigned char address[4];
	int tag, isAddress = ReadAddress(name, address);
	size_t length = strlen(name);

	if(length && name[length-1] == '.') length--;
	if(!length || !tls->count || FindExtension(&tls->certificates[0], subjectAltName, &names) != 1) return 0;
	while((tag = DerNext(&names, &part, NULL)) >= 0) {
		size_t n = part.end - part.next;

		if(isAddress) {
			if(tag == 0x87 && n == 4 && !memcmp(part.next, address, 4)) return 1;
		} else if(tag == 0x82 && NameFits(part.next, n, (const unsigned char *)name, length)) return 1;
	}
	return 0;
}

/* --- own roots --- */

size_t TlsMakeRoot(const unsigned char *data, size_t length, unsigned char *root, size_t max) {
	struct TlsCertificate certificate;
	struct Der issuer, subject, rest;
	br_x509_decoder_context *decoder;
	const br_x509_pkey *key;
	size_t total = 0, n;
	int i;

	certificate.data = (unsigned char *)data;
	certificate.length = length;
	if(length > TLS_CERTIFICATE_SIZE || !Dissect(&certificate, &issuer, &subject, &rest)) return 0;
	decoder = NewMemory(sizeof(*decoder));
	if(!decoder) return 0;
	br_x509_decoder_init(decoder, 0, 0);
	br_x509_decoder_push(decoder, data, length);
	key = br_x509_decoder_get_pkey(decoder);
	n = subject.end - subject.next;
	// Once as an authority, and once for a server that has this one itself
	for(i = key && decoder->isCA ? 1 : 0; key && i >= 0; i--) {
		size_t size = 10 + n + (key->key_type == BR_KEYTYPE_RSA ? 2 + key->key.rsa.nlen + key->key.rsa.elen : key->key.ec.qlen);
		unsigned char *p = root + total;

		if(size > max - total) {
			total = 0;
			break;
		}
		total += size;
		br_enc16be(p, size);
		br_enc32be(p + 2, NameHash(subject.next, n));
		p[6] = i;
		br_enc16be(p + 7, n);
		memcpy(p + 9, subject.next, n);
		p += 9 + n;
		if(key->key_type == BR_KEYTYPE_RSA) {
			*p = 0;
			br_enc16be(p + 1, key->key.rsa.nlen);
			memcpy(p + 3, key->key.rsa.n, key->key.rsa.nlen);
			memcpy(p + 3 + key->key.rsa.nlen, key->key.rsa.e, key->key.rsa.elen);
		} else {
			*p = key->key.ec.curve;
			memcpy(p + 1, key->key.ec.q, key->key.ec.qlen);
		}
	}
	FreeMemory(decoder);
	return total;
}
