/*
 * File:    java-crypto/block.c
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
 * AES (the routines of BearSSL), DES, Triple DES, Blowfish, RC2 and RC4, and
 * the modes that connect the blocks. The tables are quick on processors
 * without a data cache or with a small one; nobody can measure times on an Amiga
 * so closely that the tables would give away a key.
 */

#include <string.h>

#include "inner.h"
#include "block.h"
#include "tables.h"

/* Words with the high byte first, at even addresses */
#if defined(__m68k__) || defined(__mc68000__)
#define LOAD(p)		(*(const uint32_t *)(p))
#define STORE(p, v)	(*(uint32_t *)(p) = (v))
#else
#define LOAD(p)		br_dec32be(p)
#define STORE(p, v)	br_enc32be(p, v)
#endif

#define ROL(x, n)	(((x) << (n)) | ((x) >> (32 - (n))))
#define ROR(x, n)	(((x) >> (n)) | ((x) << (32 - (n))))

/* The words before the round keys */
#define HEAD	2

int BlockWords(int algorithm) {
	switch(algorithm) {
	case BLOCK_AES: return HEAD + 60;
	case BLOCK_DES: return HEAD + 32;
	case BLOCK_DESEDE: return HEAD + 96;
	case BLOCK_BLOWFISH: return HEAD + 18 + 1024;
	case BLOCK_RC2: return HEAD + 64;
	case BLOCK_RC4: return HEAD + 256;
	}
	return 0;
}

/* --- DES --- */

/* 16 rounds. Both halves are rotated left by one bit, as in the tables, so the
   six bits for each S box are the lower ones of a byte. k has two words
   for each round: the boxes 1, 3, 5, 7 and 2, 4, 6, 8. */
#define DES_ROUND(l, r) { \
	t = ROR(r, 4) ^ k[0]; \
	u = (r) ^ k[1]; \
	k += 2; \
	(l) ^= desSP[6 * 64 + (t & 63)] ^ desSP[4 * 64 + ((t >> 8) & 63)] ^ desSP[2 * 64 + ((t >> 16) & 63)] ^ desSP[(t >> 24) & 63] \
		^ desSP[7 * 64 + (u & 63)] ^ desSP[5 * 64 + ((u >> 8) & 63)] ^ desSP[3 * 64 + ((u >> 16) & 63)] ^ desSP[64 + ((u >> 24) & 63)]; \
}

static void DesRounds(uint32_t *left, uint32_t *right, const uint32_t *k) {
	uint32_t l = *left, r = *right, t, u;
	int i;

	for(i = 0; i < 8; i++) {
		DES_ROUND(l, r);
		DES_ROUND(r, l);
	}
	// the last round does not exchange them
	*left = r;
	*right = l;
}

/* Exchanges the bits of a that mask selects with those n further left in b */
#define SWAP(a, b, n, mask)	t = (((a) >> (n)) ^ (b)) & (mask); (b) ^= t; (a) ^= t << (n)

static void Des(const uint32_t *cipher, unsigned char *data) {
	uint32_t l = LOAD(data), r = LOAD(data + 4), t;

	SWAP(l, r, 4, 0x0F0F0F0F);
	SWAP(l, r, 16, 0x0000FFFF);
	SWAP(r, l, 2, 0x33333333);
	SWAP(r, l, 8, 0x00FF00FF);
	r = ROL(r, 1);
	t = (l ^ r) & 0xAAAAAAAA;
	l ^= t;
	r ^= t;
	l = ROL(l, 1);
	DesRounds(&l, &r, cipher + HEAD);
	if(cipher[0] == BLOCK_DESEDE) {
		DesRounds(&l, &r, cipher + HEAD + 32);
		DesRounds(&l, &r, cipher + HEAD + 64);
	}
	l = ROR(l, 1);
	t = (l ^ r) & 0xAAAAAAAA;
	l ^= t;
	r ^= t;
	r = ROR(r, 1);
	SWAP(r, l, 8, 0x00FF00FF);
	SWAP(r, l, 2, 0x33333333);
	SWAP(l, r, 16, 0x0000FFFF);
	SWAP(l, r, 4, 0x0F0F0F0F);
	STORE(data, l);
	STORE(data + 4, r);
}

static void DesKey(uint32_t *k, const unsigned char *key, int inverse) {
	unsigned char bits[56];
	int round, i, shift = 0;

	for(i = 0; i < 56; i++) bits[i] = (key[desPC1[i] >> 3] >> (7 - (desPC1[i] & 7))) & 1;
	for(round = 0; round < 16; round++) {
		uint32_t *to = k + 2 * (inverse ? 15 - round : round);

		shift += round == 0 || round == 1 || round == 8 || round == 15 ? 1 : 2;
		to[0] = to[1] = 0;
		for(i = 0; i < 48; i++) {
			int from = desPC2[i], box = i / 6;

			from = from < 28 ? from + shift : from - 28 + shift;
			if(from >= 28) from -= 28;
			if(bits[desPC2[i] < 28 ? from : from + 28])
				to[box & 1] |= (uint32_t)1 << (24 - 8 * (box >> 1) + 5 - i % 6);
		}
	}
	memset(bits, 0, sizeof(bits));
}

/* --- Blowfish --- */

static void BlowfishRounds(const uint32_t *p, uint32_t *left, uint32_t *right, int inverse) {
	const uint32_t *s = p + 18;
	uint32_t l = *left, r = *right;
	int i;

#define F(x) (((s[(x) >> 24] + s[256 + (((x) >> 16) & 255)]) ^ s[512 + (((x) >> 8) & 255)]) + s[768 + ((x) & 255)])
	if(!inverse) {
		for(i = 0; i < 16; i += 2) {
			l ^= p[i];
			r ^= F(l) ^ p[i+1];
			l ^= F(r);
		}
		*left = r ^ p[17];
		*right = l ^ p[16];
	} else {
		for(i = 17; i > 1; i -= 2) {
			l ^= p[i];
			r ^= F(l) ^ p[i-1];
			l ^= F(r);
		}
		*left = r ^ p[0];
		*right = l ^ p[1];
	}
#undef F
}

static void Blowfish(const uint32_t *cipher, unsigned char *data) {
	uint32_t l = LOAD(data), r = LOAD(data + 4);

	BlowfishRounds(cipher + HEAD, &l, &r, cipher[1]);
	STORE(data, l);
	STORE(data + 4, r);
}

static void BlowfishKey(uint32_t *p, const unsigned char *key, size_t length) {
	uint32_t l = 0, r = 0, w;
	size_t at = 0;
	int i, j;

	memcpy(p, piWords, sizeof(piWords));
	for(i = 0; i < 18; i++) {
		for(w = 0, j = 0; j < 4; j++) {
			w = (w << 8) | key[at];
			if(++at == length) at = 0;
		}
		p[i] ^= w;
	}
	for(i = 0; i < 18 + 1024; i += 2) {
		BlowfishRounds(p, &l, &r, 0);
		p[i] = l;
		p[i+1] = r;
	}
}

/* --- RC2 (RFC 2268), little endian --- */

static void Rc2Key(uint32_t *k, const unsigned char *key, size_t length, int bits) {
	unsigned char l[128];
	int t8 = (bits + 7) >> 3, i;

	memcpy(l, key, length);
	for(i = length; i < 128; i++) l[i] = rc2Table[(l[i-1] + l[i-length]) & 255];
	l[128-t8] = rc2Table[l[128-t8] & (255 >> (8 * t8 - bits))];
	for(i = 127 - t8; i >= 0; i--) l[i] = rc2Table[l[i+1] ^ l[i+t8]];
	for(i = 0; i < 64; i++) k[i] = l[2*i] | l[2*i+1] << 8;
	memset(l, 0, sizeof(l));
}

static void Rc2(const uint32_t *cipher, unsigned char *data) {
	static const unsigned char shifts[4] = { 1, 2, 3, 5 };
	const uint32_t *k = cipher + HEAD;
	uint32_t r[4], x;
	int i, j;

	for(i = 0; i < 4; i++) r[i] = data[2*i] | (uint32_t)data[2*i+1] << 8;
	if(!cipher[1]) {
		for(i = 0; i < 16; i++) {
			for(j = 0; j < 4; j++) {
				x = (r[j] + *k++ + (r[(j+3)&3] & r[(j+2)&3]) + (~r[(j+3)&3] & r[(j+1)&3])) & 0xFFFF;
				r[j] = ((x << shifts[j]) | (x >> (16 - shifts[j]))) & 0xFFFF;
			}
			if(i == 4 || i == 10)
				for(j = 0; j < 4; j++) r[j] = (r[j] + cipher[HEAD + (r[(j+3)&3] & 63)]) & 0xFFFF;
		}
	} else {
		k += 64;
		for(i = 15; i >= 0; i--) {
			if(i == 4 || i == 10)
				for(j = 3; j >= 0; j--) r[j] = (r[j] - cipher[HEAD + (r[(j+3)&3] & 63)]) & 0xFFFF;
			for(j = 3; j >= 0; j--) {
				x = ((r[j] >> shifts[j]) | (r[j] << (16 - shifts[j]))) & 0xFFFF;
				r[j] = (x - *--k - (r[(j+3)&3] & r[(j+2)&3]) - (~r[(j+3)&3] & r[(j+1)&3])) & 0xFFFF;
			}
		}
	}
	for(i = 0; i < 4; i++) {
		data[2*i] = r[i];
		data[2*i+1] = r[i] >> 8;
	}
}

/* --- RC4: the state, with the two counters in the second word --- */

static void Rc4Key(uint32_t *cipher, const unsigned char *key, size_t length) {
	uint32_t *s = cipher + HEAD, t;
	size_t at = 0;
	int i, j = 0;

	for(i = 0; i < 256; i++) s[i] = i;
	for(i = 0; i < 256; i++) {
		t = s[i];
		j = (j + t + key[at]) & 255;
		s[i] = s[j];
		s[j] = t;
		if(++at == length) at = 0;
	}
	cipher[1] = 0;
}

void StreamRun(uint32_t *cipher, const unsigned char *in, unsigned char *out, size_t length) {
	uint32_t *s = cipher + HEAD, a, b;
	unsigned i = cipher[1] >> 8, j = cipher[1] & 255;

	while(length--) {
		i = (i + 1) & 255;
		a = s[i];
		j = (j + a) & 255;
		b = s[j];
		s[i] = b;
		s[j] = a;
		*out++ = *in++ ^ s[(a + b) & 255];
	}
	cipher[1] = i << 8 | j;
}

/* --- Keys --- */

int BlockKey(uint32_t *cipher, int algorithm, const unsigned char *key, size_t length, int bits, int inverse) {
	uint32_t *k = cipher + HEAD;

	cipher[0] = algorithm;
	cipher[1] = inverse;
	switch(algorithm) {
	case BLOCK_AES:
		if(length != 16 && length != 24 && length != 32) return 0;
		cipher[1] = inverse ? br_aes_big_keysched_inv(k, key, length) | 0x100 : br_aes_keysched(k, key, length);
		return 1;
	case BLOCK_DES:
		if(length != 8) return 0;
		DesKey(k, key, inverse);
		return 1;
	case BLOCK_DESEDE:
		if(length != 24) return 0;
		DesKey(k + (inverse ? 64 : 0), key, inverse);
		DesKey(k + 32, key + 8, !inverse);
		DesKey(k + (inverse ? 0 : 64), key + 16, inverse);
		return 1;
	case BLOCK_BLOWFISH:
		if(length < 1 || length > 56) return 0;
		BlowfishKey(k, key, length);
		return 1;
	case BLOCK_RC2:
		if(length < 1 || length > 128 || bits < 1 || bits > 1024) return 0;
		Rc2Key(k, key, length, bits);
		return 1;
	case BLOCK_RC4:
		if(length < 1 || length > 256) return 0;
		Rc4Key(cipher, key, length);
		return 1;
	}
	return 0;
}

/* --- Modes --- */

static void Block(const uint32_t *cipher, void *data) {
	switch(cipher[0]) {
	case BLOCK_AES:
		if(cipher[1] & 0x100) br_aes_big_decrypt(cipher[1] & 0xFF, cipher + HEAD, data);
		else br_aes_big_encrypt(cipher[1], cipher + HEAD, data);
		break;
	case BLOCK_DES:
	case BLOCK_DESEDE:
		Des(cipher, data);
		break;
	case BLOCK_BLOWFISH:
		Blowfish(cipher, data);
		break;
	case BLOCK_RC2:
		Rc2(cipher, data);
		break;
	}
}

/* Between arrays, with offsets that may be odd. size is 8 or 16 */
static void Load(uint32_t *to, const unsigned char *from, int size) {
#if defined(__m68k__) || defined(__mc68000__)
	if(!((uint32_t)from & 1)) {
		const uint32_t *words = (const uint32_t *)from;

		to[0] = words[0];
		to[1] = words[1];
		if(size == 16) {
			to[2] = words[2];
			to[3] = words[3];
		}
		return;
	}
#endif
	memcpy(to, from, size);
}

static void Store(unsigned char *to, const uint32_t *from, int size) {
#if defined(__m68k__) || defined(__mc68000__)
	if(!((uint32_t)to & 1)) {
		uint32_t *words = (uint32_t *)to;

		words[0] = from[0];
		words[1] = from[1];
		if(size == 16) {
			words[2] = from[2];
			words[3] = from[3];
		}
		return;
	}
#endif
	memcpy(to, from, size);
}

static void Xor(uint32_t *a, const uint32_t *b, int size) {
	a[0] ^= b[0];
	a[1] ^= b[1];
	if(size == 16) {
		a[2] ^= b[2];
		a[3] ^= b[3];
	}
}

void BlockRun(const uint32_t *cipher, int mode, int decrypt, unsigned char *iv, int segment, const unsigned char *in, unsigned char *out, size_t length) {
	int size = cipher[0] == BLOCK_AES ? 16 : 8, i;
	uint32_t v[4], b[4], c[4];
	unsigned char *bytes = (unsigned char *)v, *key = (unsigned char *)b;

	memset(v, 0, sizeof(v));
	if(iv) Load(v, iv, size);
	switch(mode) {
	case MODE_ECB:
		for(; length >= (size_t)size; length -= size, in += size, out += size) {
			Load(b, in, size);
			Block(cipher, b);
			Store(out, b, size);
		}
		return;
	case MODE_CBC:
		for(; length >= (size_t)size; length -= size, in += size, out += size) {
			if(!decrypt) {
				Load(b, in, size);
				Xor(v, b, size);
				Block(cipher, v);
				Store(out, v, size);
			} else {
				Load(b, in, size);
				memcpy(c, b, sizeof(c));
				Block(cipher, b);
				Xor(b, v, size);
				Store(out, b, size);
				memcpy(v, c, sizeof(v));
			}
		}
		break;
	case MODE_PCBC:
		for(; length >= (size_t)size; length -= size, in += size, out += size) {
			Load(b, in, size);
			memcpy(c, b, sizeof(c));
			if(!decrypt) Xor(b, v, size);
			Block(cipher, b);
			if(decrypt) Xor(b, v, size);
			Store(out, b, size);
			memcpy(v, c, sizeof(v));
			Xor(v, b, size);
		}
		break;
	case MODE_CTR:
		for(; length >= (size_t)size; length -= size, in += size, out += size) {
			memcpy(b, v, sizeof(b));
			Block(cipher, b);
			Load(c, in, size);
			Xor(b, c, size);
			Store(out, b, size);
			for(i = size - 1; i >= 0 && !++bytes[i]; i--);
		}
		break;
	case MODE_OFB:
	case MODE_CFB:
		for(; length >= (size_t)segment; length -= segment, in += segment, out += segment) {
			memcpy(b, v, sizeof(b));
			Block(cipher, b);
			// the segment moves in from the right
			memmove(bytes, bytes + segment, size - segment);
			if(mode == MODE_OFB) memcpy(bytes + size - segment, key, segment);
			else if(decrypt) memcpy(bytes + size - segment, in, segment);
			for(i = 0; i < segment; i++) out[i] = in[i] ^ key[i];
			if(mode == MODE_CFB && !decrypt) memcpy(bytes + size - segment, out, segment);
		}
		break;
	}
	Store(iv, v, size);
}
