/*
 * File:    java-ssl/tls13.c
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
 * TLS 1.3, see tls13.h
 */

#include <stddef.h>
#include <string.h>

#include "inner.h"
#include "tls.h"
#include "tls13.h"
#include "curves.h"
#include "cipher.h"
#include "picotls.h"

#if defined(__m68k__) || defined(__mc68000__) || defined(JA_NATIVE_PPC)

#include <dos/dos.h>
#include <proto/exec.h>
#include <proto/dos.h>
#ifdef JA_NATIVE_PPC
#undef Random		/* (utility.library has one, too) */
#define Random TlsRandom
#endif

extern struct ExecBase *SysBase;
extern struct DosLibrary *DOSBase;

#undef Lock
#define Lock()		Forbid()
#define Unlock()	Permit()

/* For picotls: milliseconds */
uint64_t TlsTime(void) {
	struct DateStamp now;

	DateStamp(&now);
	return ((uint64_t)now.ds_Days * 86400 + now.ds_Minute * 60UL) * 1000 + now.ds_Tick * 20UL;
}

#else

#include <sys/time.h>

#define Lock()
#define Unlock()

uint64_t TlsTime(void) {
	struct timeval now;

	gettimeofday(&now, NULL);
	return (uint64_t)now.tv_sec * 1000 + now.tv_usec / 1000;
}

#endif

/* The most that one ModernWrite() takes */
#define WRITE_MAX	4096

/* A session of an older connection, from the server and with our keys */
#define TICKET_MAX	4096

/* As much of the answer as tells the version */
#define FIRST_MAX	(5 + 4 + 2 + 32 + 1 + 32 + 2)

struct Modern {
	ptls_context_t	context;
	ptls_t		*tls;
	ptls_handshake_properties_t properties;
	ptls_raw_extension_t extensions[3];
	ptls_verify_certificate_t verify;
	ptls_save_ticket_t save;
	struct Tls	*owner;

	struct st_ptls_key_exchange_algorithm_t groups[3];
	ptls_key_exchange_algorithm_t *groupList[4];

	int		classic;	/* TLS 1.2 is offered, too */
	int		decided;	/* the server has chosen TLS 1.3 */
	int		connected;
	int		closed;		/* no more bytes from or for the program */
	int		result;		/* why, an error of picotls */
	int		downgraded;

	unsigned char	first[FIRST_MAX];	/* until it is decided */
	size_t		firstLength;

	ptls_buffer_t	out;		/* for the network */
	size_t		sent;
	ptls_buffer_t	plain;		/* from the server, in tls->buffer */
	size_t		taken;

	unsigned char	*ticket;	/* the latest from the server */
	size_t		ticketLength;
};

#define MODERN(pointer, member)	((struct Modern *)((char *)(pointer) - offsetof(struct Modern, member)))

/* --- random numbers --- */

/* picotls does not say for which connection it needs them, so this is one
   for all. A copy is used without a lock, as it takes a while */
static br_hmac_drbg_context pool;
static int poolReady;
static uint32_t poolCalls;

void ModernSeed(const unsigned char *seed, size_t length) {
	br_hmac_drbg_context copy;
	int ready;

	Lock();
	copy = pool;
	ready = poolReady;
	Unlock();
	if(ready) br_hmac_drbg_update(&copy, seed, length);
	else br_hmac_drbg_init(&copy, &br_sha256_vtable, seed, length);
	Lock();
	pool = copy;
	poolReady = 1;
	Unlock();
	memset(&copy, 0, sizeof(copy));
}

static void Random(void *to, size_t length) {
	br_hmac_drbg_context copy;
	uint32_t number;

	Lock();
	copy = pool;
	number = ++poolCalls;
	Unlock();
	// no two calls get the same
	br_hmac_drbg_update(&copy, &number, sizeof(number));
	br_hmac_drbg_generate(&copy, to, length);
	memset(&copy, 0, sizeof(copy));
}

/* --- checksums --- */

struct Hash {
	ptls_hash_context_t super;
	br_hash_compat_context br;
};

static ptls_hash_context_t *NewHash(const br_hash_class *type);

static void HashUpdate(ptls_hash_context_t *context, const void *data, size_t length) {
	struct Hash *hash = (struct Hash *)context;

	hash->br.vtable->update(&hash->br.vtable, data, length);
}

static void HashFinal(ptls_hash_context_t *context, void *result, ptls_hash_final_mode_t mode) {
	struct Hash *hash = (struct Hash *)context;

	if(result) hash->br.vtable->out(&hash->br.vtable, result);
	if(mode == PTLS_HASH_FINAL_MODE_FREE) {
		memset(hash, 0, sizeof(*hash));
		TlsRelease(hash);
	} else if(mode == PTLS_HASH_FINAL_MODE_RESET) hash->br.vtable->init(&hash->br.vtable);
}

static ptls_hash_context_t *HashClone(ptls_hash_context_t *context) {
	struct Hash *hash = TlsAllocate(sizeof(*hash));

	if(!hash) return NULL;
	*hash = *(struct Hash *)context;
	return &hash->super;
}

static ptls_hash_context_t *NewHash(const br_hash_class *type) {
	struct Hash *hash = TlsAllocate(sizeof(*hash));

	if(!hash) return NULL;
	hash->super.update = HashUpdate;
	hash->super.final = HashFinal;
	hash->super.clone_ = HashClone;
	type->init(&hash->br.vtable);
	return &hash->super;
}

static ptls_hash_context_t *NewSha256(void) {
	return NewHash(&br_sha256_vtable);
}

static ptls_hash_context_t *NewSha384(void) {
	return NewHash(&br_sha384_vtable);
}

static ptls_hash_algorithm_t sha256 = {
	"sha256", PTLS_SHA256_BLOCK_SIZE, PTLS_SHA256_DIGEST_SIZE, NewSha256, PTLS_ZERO_DIGEST_SHA256
};
static ptls_hash_algorithm_t sha384 = {
	"sha384", PTLS_SHA384_BLOCK_SIZE, PTLS_SHA384_DIGEST_SIZE, NewSha384, PTLS_ZERO_DIGEST_SHA384
};

/* --- encryption --- */

#define TAG	16

struct Aead {
	ptls_aead_context_t super;
	unsigned char	iv[12];
	unsigned char	key[32];		/* ChaCha20 */
	br_aes_big_ctr_keys aes;
	br_gcm_context	gcm;
};

/* In place; tag gets the checksum */
static void Crypt(struct Aead *aead, unsigned char *data, size_t length, uint64_t number, const void *extra, size_t extraLength, unsigned char *tag, int encrypt) {
	unsigned char nonce[12];

	ptls_aead__build_iv(aead->super.algo, nonce, aead->iv, number);
	if(aead->super.algo->key_size == 32 && !aead->gcm.vtable) {
		FastPoly1305(aead->key, nonce, data, length, extra, extraLength, tag, br_chacha20_ct_run, encrypt);
		return;
	}
	br_gcm_reset(&aead->gcm, nonce, sizeof(nonce));
	br_gcm_aad_inject(&aead->gcm, extra, extraLength);
	br_gcm_flip(&aead->gcm);
	br_gcm_run(&aead->gcm, encrypt, data, length);
	br_gcm_get_tag(&aead->gcm, tag);
}

static void AeadDispose(ptls_aead_context_t *context) {
	struct Aead *aead = (struct Aead *)context;

	memset(aead->iv, 0, sizeof(*aead) - offsetof(struct Aead, iv));
}

static void AeadGetIv(ptls_aead_context_t *context, void *iv) {
	memcpy(iv, ((struct Aead *)context)->iv, 12);
}

static void AeadSetIv(ptls_aead_context_t *context, const void *iv) {
	memcpy(((struct Aead *)context)->iv, iv, 12);
}

/* The first part can be in its place already */
static void AeadEncryptParts(ptls_aead_context_t *context, void *output, ptls_iovec_t *input, size_t count, uint64_t number, const void *extra, size_t extraLength) {
	unsigned char *to = output;
	size_t i, length = 0;

	for(i = 0; i < count; i++) {
		if(input[i].len && input[i].base != to + length) memmove(to + length, input[i].base, input[i].len);
		length += input[i].len;
	}
	Crypt((struct Aead *)context, to, length, number, extra, extraLength, to + length, 1);
}

static void AeadEncrypt(ptls_aead_context_t *context, void *output, const void *input, size_t length, uint64_t number, const void *extra, size_t extraLength, ptls_aead_supplementary_encryption_t *more) {
	ptls_iovec_t part = ptls_iovec_init(input, length);

	(void)more;
	AeadEncryptParts(context, output, &part, 1, number, extra, extraLength);
}

static size_t AeadDecrypt(ptls_aead_context_t *context, void *output, const void *input, size_t length, uint64_t number, const void *extra, size_t extraLength) {
	unsigned char tag[TAG], wanted[TAG];

	if(length < TAG) return SIZE_MAX;
	length -= TAG;
	memcpy(wanted, (const unsigned char *)input + length, TAG);
	memmove(output, input, length);
	Crypt((struct Aead *)context, output, length, number, extra, extraLength, tag, 0);
	if(ptls_mem_equal(tag, wanted, TAG)) return length;
	memset(output, 0, length);
	return SIZE_MAX;
}

static int AeadSetup(ptls_aead_context_t *context, const void *iv) {
	struct Aead *aead = (struct Aead *)context;

	context->dispose_crypto = AeadDispose;
	context->do_get_iv = AeadGetIv;
	context->do_set_iv = AeadSetIv;
	context->do_encrypt = AeadEncrypt;
	context->do_encrypt_v = AeadEncryptParts;
	context->do_decrypt = AeadDecrypt;
	memset(aead->iv, 0, sizeof(*aead) - offsetof(struct Aead, iv));
	memcpy(aead->iv, iv, 12);
	return 0;
}

static int SetupChaCha(ptls_aead_context_t *context, int encrypt, const void *key, const void *iv) {
	(void)encrypt;
	AeadSetup(context, iv);
	memcpy(((struct Aead *)context)->key, key, 32);
	return 0;
}

static int SetupAes(ptls_aead_context_t *context, int encrypt, const void *key, const void *iv) {
	struct Aead *aead = (struct Aead *)context;

	(void)encrypt;
	AeadSetup(context, iv);
	br_aes_big_ctr_init(&aead->aes, key, context->algo->key_size);
	br_gcm_init(&aead->gcm, &aead->aes.vtable, FastGhash);
	return 0;
}

static ptls_aead_algorithm_t chacha20poly1305 = {
	.name = "CHACHA20-POLY1305", .confidentiality_limit = PTLS_CHACHA20POLY1305_CONFIDENTIALITY_LIMIT,
	.integrity_limit = PTLS_CHACHA20POLY1305_INTEGRITY_LIMIT, .key_size = 32, .iv_size = 12, .tag_size = TAG,
	.context_size = sizeof(struct Aead), .setup_crypto = SetupChaCha
};
static ptls_aead_algorithm_t aes128gcm = {
	.name = "AES128-GCM", .confidentiality_limit = PTLS_AESGCM_CONFIDENTIALITY_LIMIT,
	.integrity_limit = PTLS_AESGCM_INTEGRITY_LIMIT, .key_size = 16, .iv_size = 12, .tag_size = TAG,
	.context_size = sizeof(struct Aead), .setup_crypto = SetupAes
};
static ptls_aead_algorithm_t aes256gcm = {
	.name = "AES256-GCM", .confidentiality_limit = PTLS_AESGCM_CONFIDENTIALITY_LIMIT,
	.integrity_limit = PTLS_AESGCM_INTEGRITY_LIMIT, .key_size = 32, .iv_size = 12, .tag_size = TAG,
	.context_size = sizeof(struct Aead), .setup_crypto = SetupAes
};

/* The best for us first, as in tls.c */
static ptls_cipher_suite_t chachaSuite = {
	PTLS_CIPHER_SUITE_CHACHA20_POLY1305_SHA256, &chacha20poly1305, &sha256, PTLS_CIPHER_SUITE_NAME_CHACHA20_POLY1305_SHA256
};
static ptls_cipher_suite_t aes128Suite = {
	PTLS_CIPHER_SUITE_AES_128_GCM_SHA256, &aes128gcm, &sha256, PTLS_CIPHER_SUITE_NAME_AES_128_GCM_SHA256
};
static ptls_cipher_suite_t aes256Suite = {
	PTLS_CIPHER_SUITE_AES_256_GCM_SHA384, &aes256gcm, &sha384, PTLS_CIPHER_SUITE_NAME_AES_256_GCM_SHA384
};
static ptls_cipher_suite_t *cipherSuites[] = { &chachaSuite, &aes128Suite, &aes256Suite, NULL };

/* --- exchange of keys --- */

struct Exchange {
	ptls_key_exchange_context_t super;
	struct Tls	*tls;
	size_t		length;			/* of the private key */
	unsigned char	privateKey[48];		/* X25519: that of tls */
	unsigned char	publicKey[97];
};

static int FinishExchange(ptls_key_exchange_context_t **context, int release, ptls_iovec_t *secret, ptls_iovec_t peer) {
	struct Exchange *exchange = (struct Exchange *)*context;
	unsigned char point[97];
	int curve = exchange->super.algo->id, result = 0;
	size_t offset, length;

	if(secret) {
		const unsigned char *key = curve == BR_EC_curve25519 ? exchange->tls->privateKey : exchange->privateKey;

		*secret = ptls_iovec_init(NULL, 0);
		// this also finds points that are not on the curve
		if(peer.len != exchange->super.pubkey.len) result = PTLS_ALERT_ILLEGAL_PARAMETER;
		else {
			memcpy(point, peer.base, peer.len);
			if(!CurvesEC.mul(point, peer.len, key, exchange->length, curve)) result = PTLS_ALERT_ILLEGAL_PARAMETER;
		}
		if(!result) {
			offset = CurvesEC.xoff(curve, &length);
			secret->base = TlsAllocate(length);
			if(secret->base) {
				memcpy(secret->base, point + offset, length);
				secret->len = length;
			} else result = PTLS_ERROR_NO_MEMORY;
		}
		memset(point, 0, sizeof(point));
		// a key is used once
		if(curve == BR_EC_curve25519) {
			memset(exchange->tls->privateKey, 0, sizeof(exchange->tls->privateKey));
			exchange->tls->prepared = 0;
		}
	}
	if(release) {
		*context = NULL;
		memset(exchange, 0, sizeof(*exchange));
		TlsRelease(exchange);
	}
	return result;
}

static int StartExchange(ptls_key_exchange_algorithm_t *algorithm, ptls_key_exchange_context_t **context) {
	struct Exchange *exchange = TlsAllocate(sizeof(*exchange));
	struct Tls *tls = (struct Tls *)algorithm->data;
	size_t length, offset;
	const unsigned char *order;

	if(!exchange) return PTLS_ERROR_NO_MEMORY;
	exchange->tls = tls;
	if(algorithm->id == BR_EC_curve25519) {
		TlsPrepare(tls);
		if(!tls->prepared) {
			TlsRelease(exchange);
			return PTLS_ERROR_LIBRARY;
		}
		memcpy(exchange->publicKey, tls->publicKey, 32);
		exchange->length = length = 32;
	} else {
		// P-256 and P-384: a number below the order and not 0
		order = CurvesEC.order(algorithm->id, &exchange->length);
		do {
			br_hmac_drbg_generate(&tls->client.eng.rng, exchange->privateKey, exchange->length);
			for(offset = 0; offset < exchange->length && !exchange->privateKey[offset]; offset++);
		} while(offset == exchange->length || memcmp(exchange->privateKey, order, exchange->length) >= 0);
		length = CurvesEC.mulgen(exchange->publicKey, exchange->privateKey, exchange->length, algorithm->id);
	}
	exchange->super.algo = algorithm;
	exchange->super.pubkey = ptls_iovec_init(exchange->publicKey, length);
	exchange->super.on_exchange = FinishExchange;
	*context = &exchange->super;
	return 0;
}

/* --- the server --- */

/* What it may sign with: also the certificates, and all with TLS 1.2 */
static const uint16_t signatures[] = {
	PTLS_SIGNATURE_ECDSA_SECP256R1_SHA256,
	PTLS_SIGNATURE_RSA_PSS_RSAE_SHA256, PTLS_SIGNATURE_RSA_PKCS1_SHA256,
	PTLS_SIGNATURE_ECDSA_SECP384R1_SHA384,
	PTLS_SIGNATURE_RSA_PSS_RSAE_SHA384, 0x0501,
	PTLS_SIGNATURE_RSA_PSS_RSAE_SHA512, 0x0601,
	UINT16_MAX
};

/* RFC 8017, 9.1.2: x is what the signature is with the public key, hash
   that of what was signed, and there are as many bytes of salt */
static int CheckPss(unsigned char *x, size_t length, const br_hash_class *type, const unsigned char *hash) {
	size_t n = br_digest_size(type), rest, i;
	br_hash_compat_context context;
	unsigned char zeros[8], found[64];

	if(length < 2 * n + 2 || x[length-1] != 0xBC || (x[0] & 0x80)) return 0;
	rest = length - n - 1;				/* salt with zeros and a 1 before it */
	br_mgf1_xor(x, rest, type, x + rest, n);
	x[0] &= 0x7F;
	for(i = 0; i < rest - n - 1; i++) if(x[i]) return 0;
	if(x[i] != 1) return 0;
	memset(zeros, 0, sizeof(zeros));
	context.vtable = type;
	type->init(&context.vtable);
	type->update(&context.vtable, zeros, sizeof(zeros));
	type->update(&context.vtable, hash, n);
	type->update(&context.vtable, x + rest - n, n);
	type->out(&context.vtable, found);
	return !memcmp(found, x + rest, n);
}

static const br_hash_class *HashType(int id) {
	return id == br_sha256_ID ? &br_sha256_vtable : id == br_sha384_ID ? &br_sha384_vtable : id == br_sha512_ID ? &br_sha512_vtable : NULL;
}

int TlsCheckPss(int id, const unsigned char *hash, const br_rsa_public_key *key, const unsigned char *signature, size_t length) {
	const br_hash_class *type = HashType(id);
	unsigned char x[BR_MAX_RSA_SIZE >> 3];

	if(!type || length > sizeof(x)) return 0;
	memcpy(x, signature, length);
	return FastRsaPublic(x, length, key) && CheckPss(x, length, type, hash);
}

/* The server has signed all that was said so far */
static int CheckSignature(void *context, uint16_t algorithm, ptls_iovec_t data, ptls_iovec_t signature) {
	const br_x509_pkey *key = &((struct Tls *)context)->key;
	const br_hash_class *type;
	br_hash_compat_context hash;
	unsigned char value[64];
	int id, curve = 0, fine;

	if(!data.base) return 0;		/* the end without a signature */
	switch(algorithm) {
	case PTLS_SIGNATURE_ECDSA_SECP256R1_SHA256: id = br_sha256_ID; curve = BR_EC_secp256r1; break;
	case PTLS_SIGNATURE_ECDSA_SECP384R1_SHA384: id = br_sha384_ID; curve = BR_EC_secp384r1; break;
	case PTLS_SIGNATURE_RSA_PSS_RSAE_SHA256: id = br_sha256_ID; break;
	case PTLS_SIGNATURE_RSA_PSS_RSAE_SHA384: id = br_sha384_ID; break;
	case PTLS_SIGNATURE_RSA_PSS_RSAE_SHA512: id = br_sha512_ID; break;
	default: return PTLS_ALERT_ILLEGAL_PARAMETER;	/* only for certificates */
	}
	if(key->key_type != (curve ? BR_KEYTYPE_EC : BR_KEYTYPE_RSA) || (curve && key->key.ec.curve != curve)) return PTLS_ALERT_ILLEGAL_PARAMETER;
	type = HashType(id);
	type->init(&hash.vtable);
	type->update(&hash.vtable, data.base, data.len);
	type->out(&hash.vtable, value);
	if(curve) fine = CurvesVerify(&CurvesEC, value, br_digest_size(type), &key->key.ec, signature.base, signature.len);
	else fine = TlsCheckPss(id, value, &key->key.rsa, signature.base, signature.len);
	return fine ? 0 : PTLS_ALERT_DECRYPT_ERROR;
}

/* The certificates are kept as with TLS 1.2, and checked later */
static int TakeCertificates(ptls_verify_certificate_t *self, ptls_t *ptls, const char *name, int (**verify)(void *, uint16_t, ptls_iovec_t, ptls_iovec_t), void **data, ptls_iovec_t *list, size_t count) {
	struct Tls *tls = MODERN(self, verify)->owner;
	const br_x509_class **x509 = &tls->x509;
	size_t i;

	(void)ptls;
	(void)name;
	(*x509)->start_chain(x509, NULL);
	for(i = 0; i < count; i++) {
		(*x509)->start_cert(x509, list[i].len);
		(*x509)->append(x509, list[i].base, list[i].len);
		(*x509)->end_cert(x509);
	}
	if((*x509)->end_chain(x509)) return PTLS_ALERT_BAD_CERTIFICATE;
	*verify = CheckSignature;
	*data = tls;
	return 0;
}

static void ForgetTicket(struct Modern *modern) {
	if(modern->ticket) {
		memset(modern->ticket, 0, modern->ticketLength);
		TlsRelease(modern->ticket);
	}
	modern->ticket = NULL;
	modern->ticketLength = 0;
}

static int SaveTicket(ptls_save_ticket_t *self, ptls_t *ptls, ptls_iovec_t input, const ptls_save_ticket_properties_t *properties) {
	struct Modern *modern = MODERN(self, save);

	(void)ptls;
	if(!properties->lifetime || input.len > TICKET_MAX) return 0;
	ForgetTicket(modern);
	modern->ticket = TlsAllocate(input.len);
	if(modern->ticket) {
		memcpy(modern->ticket, input.base, input.len);
		modern->ticketLength = input.len;
		modern->owner->newTicket = 1;
	}
	return 0;
}

const unsigned char *ModernTicket(struct Tls *tls, size_t *length) {
	struct Modern *modern = tls->modern;

	if(!modern || !modern->ticket) return NULL;
	*length = modern->ticketLength;
	return modern->ticket;
}

/* Not longer than the server has said. picotls: time (8 bytes), group,
   suite, length (3), then what the server has sent: the seconds first */
static int TicketIsFresh(const unsigned char *ticket, size_t length) {
	uint64_t now = TlsTime(), then;

	if(length < 19) return 0;
	then = br_dec64be(ticket);
	return then <= now && now - then < (uint64_t)br_dec32be(ticket + 15) * 1000;
}

/* --- the connection --- */

static void AddGroup(struct Modern *modern, int curve, const char *name) {
	int i;
	struct st_ptls_key_exchange_algorithm_t *group;

	for(i = 0; modern->groupList[i]; i++);
	group = &modern->groups[i];
	group->id = curve;
	group->create = StartExchange;
	group->data = (intptr_t)modern->owner;
	group->name = name;
	modern->groupList[i] = group;
}

int ModernStart(struct Tls *tls, int classic, const unsigned char *ticket, size_t length) {
	static unsigned char uncompressed[] = { 1, 0 }, none[] = { 0 };
	struct Modern *modern = TlsAllocate(sizeof(*modern));
	br_ssl_engine_context *engine = &tls->client.eng;
	ptls_context_t *context;

	if(!modern) return 0;
	modern->owner = tls;
	modern->classic = classic;
	ptls_buffer_init(&modern->out, (void *)"", 0);
	ptls_buffer_init(&modern->plain, tls->buffer, sizeof(tls->buffer));

	context = &modern->context;
	context->random_bytes = Random;
	context->get_time = &ptls_get_time;
	context->cipher_suites = cipherSuites;
	AddGroup(modern, BR_EC_curve25519, PTLS_GROUP_NAME_X25519);
	AddGroup(modern, BR_EC_secp256r1, PTLS_GROUP_NAME_SECP256R1);
	// takes longer, see TlsAllCurves()
	if(tls->curves.supported_curves & ((uint32_t)1 << BR_EC_secp384r1)) AddGroup(modern, BR_EC_secp384r1, PTLS_GROUP_NAME_SECP384R1);
	context->key_exchanges = modern->groupList;
	modern->verify.cb = TakeCertificates;
	modern->verify.algos = signatures;
	context->verify_certificate = &modern->verify;
	modern->save.cb = SaveTicket;
	context->save_ticket = &modern->save;
	context->require_dhe_on_psk = 1;
	context->send_change_cipher_spec = 1;
	context->max_buffer_size = 65536 * 2;
	if(classic) {
		context->tls12_offer.suites = TlsSuites;
		context->tls12_offer.count = TlsSuiteCount;
		modern->extensions[0].type = 11;		/* points of curves */
		modern->extensions[0].data = ptls_iovec_init(uncompressed, 2);
		modern->extensions[1].type = 0xFF01;		/* secure renegotiation */
		modern->extensions[1].data = ptls_iovec_init(none, 1);
		modern->extensions[2].type = UINT16_MAX;
		modern->properties.additional_extensions = modern->extensions;
	}
	if(ticket && TicketIsFresh(ticket, length)) modern->properties.client.session_ticket = ptls_iovec_init(ticket, length);

	modern->tls = ptls_client_new(context);
	if(!modern->tls || (tls->name[0] && ptls_set_server_name(modern->tls, tls->name, 0))
			|| ptls_handshake(modern->tls, &modern->out, NULL, NULL, &modern->properties) != PTLS_ERROR_IN_PROGRESS) {
		tls->modern = modern;
		ModernFree(tls);
		return 0;
	}
	modern->properties.client.session_ticket = ptls_iovec_init(NULL, 0);
	tls->modern = modern;

	if(classic) {
		// BearSSL must believe that it has sent this message, not its own
		unsigned char *own;
		size_t n;

		br_ssl_client_reset(&tls->client, tls->name[0] ? tls->name : NULL, 0);
		while((own = br_ssl_engine_sendrec_buf(engine, &n))) br_ssl_engine_sendrec_ack(engine, n);
		memcpy(engine->client_random, ptls_get_client_random(modern->tls).base, 32);
		br_multihash_init(&engine->mhash);
		br_multihash_update(&engine->mhash, modern->out.base + 5, modern->out.off - 5);
	}
	return 1;
}

void ModernFree(struct Tls *tls) {
	struct Modern *modern = tls->modern;

	if(!modern) return;
	tls->modern = NULL;
	if(modern->tls) ptls_free(modern->tls);
	ptls_buffer_dispose(&modern->out);
	ptls_buffer_dispose(&modern->plain);
	ForgetTicket(modern);
	memset(modern, 0, sizeof(*modern));
	TlsRelease(modern);
}

int ModernError(struct Tls *tls) {
	struct Modern *modern = tls->modern;
	int result = modern->result;

	if(modern->downgraded) return TLS_DOWNGRADED;
	if(tls->problem) return tls->problem;
	if(!result || result == PTLS_ALERT_TO_PEER_ERROR(PTLS_ALERT_CLOSE_NOTIFY)) return 0;
	if(PTLS_ERROR_GET_CLASS(result) == PTLS_ERROR_CLASS_PEER_ALERT) return BR_ERR_RECV_FATAL_ALERT + PTLS_ERROR_TO_ALERT(result);
	switch(result) {
	case PTLS_ALERT_BAD_RECORD_MAC: return BR_ERR_BAD_MAC;
	case PTLS_ALERT_DECRYPT_ERROR: return BR_ERR_BAD_SIGNATURE;
	}
	return TLS_MODERN_ERROR + result;
}

static void Fail(struct Modern *modern, int result) {
	modern->result = result;
	modern->closed = 1;
}

int ModernConnected(struct Tls *tls) {
	return tls->modern->connected && !ModernError(tls);
}

int ModernResumed(struct Tls *tls) {
	return tls->modern->connected && ptls_is_psk_handshake(tls->modern->tls);
}

unsigned ModernState(struct Tls *tls) {
	struct Modern *modern = tls->modern;
	unsigned state = 0;

	if(modern->sent < modern->out.off) state |= BR_SSL_SENDREC;
	if(modern->taken < modern->plain.off) {
		if(tls->verified) state |= BR_SSL_RECVAPP;
	} else if(!modern->closed) state |= BR_SSL_RECVREC;
	else if(!state) return BR_SSL_CLOSED;
	if(modern->connected && !modern->closed && tls->verified) state |= BR_SSL_SENDAPP;
	return state;
}

/* The handshake is done */
static void Connected(struct Tls *tls) {
	struct Modern *modern = tls->modern;
	br_ssl_session_parameters *session = &tls->client.eng.session;

	modern->connected = 1;
	memset(session, 0, sizeof(*session));
	Random(session->session_id, 32);
	session->session_id_len = 32;
	session->version = PTLS_PROTOCOL_VERSION_TLS13;
	session->cipher_suite = ptls_get_cipher(modern->tls)->id;
	tls->client.eng.ecdhe_curve = ptls_get_negotiated_group(modern->tls);
}

/* Bytes for picotls. It stops when there is something for the program */
static size_t Take(struct Tls *tls, const unsigned char *data, size_t length) {
	struct Modern *modern = tls->modern;
	size_t done = 0;

	while(done < length && !modern->closed && modern->taken == modern->plain.off) {
		size_t n = length - done;
		int result;

		if(modern->connected) {
			modern->plain.off = modern->taken = 0;
			result = ptls_receive(modern->tls, &modern->plain, data + done, &n);
			// the server is told why
			if(result && PTLS_ERROR_GET_CLASS(result) != PTLS_ERROR_CLASS_PEER_ALERT)
				ptls_send_alert(modern->tls, &modern->out, PTLS_ALERT_LEVEL_FATAL, PTLS_ERROR_GET_CLASS(result) == PTLS_ERROR_CLASS_SELF_ALERT ? result : PTLS_ALERT_INTERNAL_ERROR);
		} else {
			result = ptls_handshake(modern->tls, &modern->out, data + done, &n, &modern->properties);
			if(!result) Connected(tls);
			else if(result == PTLS_ERROR_IN_PROGRESS) result = 0;
		}
		done += n;
		if(result) Fail(modern, result);
	}
	return done;
}

/* Which version the server has chosen: 0: not yet known, 12 or 13 */
static int Version(const struct Modern *modern) {
	const unsigned char *p = modern->first;
	size_t n = modern->firstLength, at;

	if(!modern->classic) return 13;
	if(n < 1) return 0;
	// Not an answer: BearSSL knows what to say about it
	if(p[0] != BR_SSL_HANDSHAKE) return 12;
	if(n < 5 + 4 + 2 + 32 + 1) return 0;
	at = 5 + 4 + 2 + 32 + 1 + p[5+4+2+32];
	if(p[5] != 2 || at + 2 > FIRST_MAX) return 12;
	if(n < at + 2) return 0;
	// Only TLS 1.3 has suites 0x13xx, and it has no others
	return p[at] == 0x13 ? 13 : 12;
}

/* RFC 8446, 4.1.3: a server that knows TLS 1.3 marks its answer if it
   chooses less. We have offered 1.3, so somebody has changed our message */
static int IsMarked(const struct Modern *modern) {
	const unsigned char *end = modern->first + 5 + 4 + 2 + 32;

	return modern->firstLength >= 5 + 4 + 2 + 32 && modern->first[0] == BR_SSL_HANDSHAKE && !memcmp(end - 8, "DOWNGRD", 7) && end[-1] <= 1;
}

size_t ModernReceived(struct Tls *tls, const unsigned char *data, size_t length) {
	struct Modern *modern = tls->modern;
	unsigned char first[FIRST_MAX];
	size_t done = 0, n;
	int version = 0;

	if(modern->closed) return 0;
	if(!modern->decided) {
		while(!(version = Version(modern)) && done < length) modern->first[modern->firstLength++] = data[done++];
		if(!version) return done;
		n = modern->firstLength;
		memcpy(first, modern->first, n);
		if(version == 12) {
			if(IsMarked(modern)) {
				modern->downgraded = 1;
				ptls_send_alert(modern->tls, &modern->out, PTLS_ALERT_LEVEL_FATAL, PTLS_ALERT_ILLEGAL_PARAMETER);
				Fail(modern, PTLS_ALERT_ILLEGAL_PARAMETER);
				return length;
			}
			ModernFree(tls);
			tls->both = 1;
			TlsReceived(tls, first, n);
			return done + TlsReceived(tls, data + done, length - done);
		}
		modern->decided = 1;
		Take(tls, first, n);
	}
	return done + Take(tls, data + done, length - done);
}

size_t ModernToSend(struct Tls *tls, unsigned char *data, size_t length) {
	struct Modern *modern = tls->modern;
	size_t n = modern->out.off - modern->sent;

	if(n > length) n = length;
	if(n) memcpy(data, modern->out.base + modern->sent, n);
	modern->sent += n;
	if(modern->sent == modern->out.off) modern->sent = modern->out.off = 0;
	return n;
}

size_t ModernRead(struct Tls *tls, unsigned char *data, size_t length) {
	struct Modern *modern = tls->modern;
	size_t n = modern->plain.off - modern->taken;

	if(n > length) n = length;
	if(n) memcpy(data, modern->plain.base + modern->taken, n);
	modern->taken += n;
	return n;
}

size_t ModernWrite(struct Tls *tls, const unsigned char *data, size_t length) {
	struct Modern *modern = tls->modern;
	int result;

	if(!modern->connected || modern->closed || modern->sent < modern->out.off) return 0;
	if(length > WRITE_MAX) length = WRITE_MAX;
	result = ptls_send(modern->tls, &modern->out, data, length);
	if(!result) return length;
	modern->out.off = modern->sent;
	Fail(modern, result);
	return 0;
}

void ModernClose(struct Tls *tls) {
	struct Modern *modern = tls->modern;

	if(modern->connected && !modern->closed) ptls_send_alert(modern->tls, &modern->out, PTLS_ALERT_LEVEL_WARNING, PTLS_ALERT_CLOSE_NOTIFY);
	modern->closed = 1;
	modern->taken = modern->plain.off;
}
