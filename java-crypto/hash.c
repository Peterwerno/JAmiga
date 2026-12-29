/*
 * File:    java-crypto/hash.c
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
 * See hash.h. SHA-1 and SHA-2 are those of BearSSL.
 */

#include <string.h>

#include "inner.h"
#include "hash.h"
#include "tables.h"

#define ROL(x, n)	(((x) << (n)) | ((x) >> (32 - (n))))

static void Md5Block(uint32_t *state, const unsigned char *data) {
	uint32_t a = state[0], b = state[1], c = state[2], d = state[3], x[16], f;
	const uint32_t *sines = md5Sines;
	int i;

	for(i = 0; i < 16; i++) x[i] = br_dec32le(data + 4 * i);
#define STEP(f, a, b, n, s)	a += (f) + x[n] + *sines++; a = ROL(a, s) + b
#define ROUND(F, first, step, s0, s1, s2, s3) \
	for(i = first; i < first + 16 * step; i += 4 * step) { \
		F(b, c, d); STEP(f, a, b, i & 15, s0); \
		F(a, b, c); STEP(f, d, a, (i + step) & 15, s1); \
		F(d, a, b); STEP(f, c, d, (i + 2 * step) & 15, s2); \
		F(c, d, a); STEP(f, b, c, (i + 3 * step) & 15, s3); \
	}
#define F1(b, c, d)	f = (d) ^ ((b) & ((c) ^ (d)))
#define F2(b, c, d)	f = (c) ^ ((d) & ((b) ^ (c)))
#define F3(b, c, d)	f = (b) ^ (c) ^ (d)
#define F4(b, c, d)	f = (c) ^ ((b) | ~(d))
	ROUND(F1, 0, 1, 7, 12, 17, 22)
	ROUND(F2, 1, 5, 5, 9, 14, 20)
	ROUND(F3, 5, 3, 4, 11, 16, 23)
	ROUND(F4, 0, 7, 6, 10, 15, 21)
	state[0] += a;
	state[1] += b;
	state[2] += c;
	state[3] += d;
}

/* br_sha512_update() is the only way to the rounds of SHA-512 */
static void Sha512Blocks(uint32_t *state, const unsigned char *data, size_t blocks) {
	br_sha512_context context;
	int i;

	br_sha512_init(&context);
	for(i = 0; i < 8; i++) context.val[i] = (uint64_t)state[2*i] << 32 | state[2*i+1];
	br_sha512_update(&context, data, blocks << 7);
	for(i = 0; i < 8; i++) {
		state[2*i] = (uint32_t)(context.val[i] >> 32);
		state[2*i+1] = (uint32_t)context.val[i];
	}
}

void HashBlocks(int algorithm, uint32_t *state, const unsigned char *data, size_t blocks) {
	if(algorithm == HASH_SHA512) {
		Sha512Blocks(state, data, blocks);
		return;
	}
	for(; blocks > 0; blocks--, data += 64) {
		switch(algorithm) {
		case HASH_MD5: Md5Block(state, data); break;
		case HASH_SHA1: br_sha1_round(data, state); break;
		case HASH_SHA256: br_sha2small_round(data, state); break;
		}
	}
}

static const uint32_t start256[8] = {
	0x6A09E667, 0xBB67AE85, 0x3C6EF372, 0xA54FF53A, 0x510E527F, 0x9B05688C, 0x1F83D9AB, 0x5BE0CD19
};
static const uint32_t start1[5] = {
	0x67452301, 0xEFCDAB89, 0x98BADCFE, 0x10325476, 0xC3D2E1F0
};

static int Size(int algorithm) {
	return algorithm == HASH_MD5 ? 16 : algorithm == HASH_SHA1 ? 20 : algorithm == HASH_SHA256 ? 32 : 64;
}

/* The end of a message in its last block: a bit, and the length of all */
static void Pad(int algorithm, unsigned char *block, size_t used, size_t total) {
	size_t size = algorithm == HASH_SHA512 ? 128 : 64;

	memset(block + used, 0, size - used);
	block[used] = 0x80;
	if(algorithm == HASH_MD5) br_enc32le(block + 56, total << 3);
	else br_enc32be(block + size - 4, total << 3);
}

static void Out(int algorithm, unsigned char *to, const uint32_t *state) {
	int i, words = Size(algorithm) >> 2;

	for(i = 0; i < words; i++) {
		if(algorithm == HASH_MD5) br_enc32le(to + 4 * i, state[i]);
		else br_enc32be(to + 4 * i, state[i]);
	}
}

void HashRepeat(int algorithm, unsigned char *data, const unsigned char *suffix, size_t length, unsigned long count) {
	size_t size = Size(algorithm);
	uint32_t state[8];
	uint32_t aligned[16];
	unsigned char *block = (unsigned char *)aligned;

	memcpy(block, data, size);
	memcpy(block + size, suffix, length);
	Pad(algorithm, block, size + length, size + length);
	while(count--) {
		memcpy(state, algorithm == HASH_SHA256 ? start256 : start1, size);
		HashBlocks(algorithm, state, block, 1);
		Out(algorithm, block, state);
	}
	memcpy(data, block, size);
	memset(aligned, 0, sizeof(aligned));
}

void HashDerive(int algorithm, const uint32_t *inner, const uint32_t *outer, unsigned char *u, unsigned char *t, unsigned long count) {
	size_t size = Size(algorithm), blockSize = algorithm == HASH_SHA512 ? 128 : 64, i;
	uint32_t state[16], aligned[32];
	unsigned char *block = (unsigned char *)aligned;

	memcpy(block, u, size);
	Pad(algorithm, block, size, blockSize + size);
	while(count--) {
		memcpy(state, inner, size);
		HashBlocks(algorithm, state, block, 1);
		Out(algorithm, block, state);
		memcpy(state, outer, size);
		HashBlocks(algorithm, state, block, 1);
		Out(algorithm, block, state);
		for(i = 0; i < size; i++) t[i] ^= block[i];
	}
	memcpy(u, block, size);
	memset(aligned, 0, sizeof(aligned));
}
