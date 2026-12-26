/*
 * File:    java-ssl/cipher.c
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
 * Poly1305 and GHASH, see cipher.h
 */

#include <string.h>

#include "inner.h"
#include "bignum.h"
#include "cipher.h"

/* --- Poly1305 --- */

struct Poly {
	/* The key: r[3], r[2], r[1], r[0] and then r[3], r[2], r[1] times 5/4.
	   Index 0 is the lowest word here */
	u32 r[7];
	u32 h[5];			/* the sum so far, lowest word first */
	u32 key[4];			/* r once more, highest word first */
};

static int fastProcessor;

void CipherInit(int fast) {
	fastProcessor = fast;
}

#if defined(__m68k__) || defined(__mc68000__)
/* cipher68k.S; for the 68020 */
void PolyBlocks20(struct Poly *poly, const unsigned char *data, long blocks);
/* z = z * h, after each 16 bytes of data were added; tables as in Ghash() */
void GhashBlocks(u32 *z, const u32 *tables, const unsigned short *reduce, const unsigned char *data, long blocks);
#endif

/* h = (h + data) * r modulo 2^130 - 5, for blocks of 16 bytes */
static void PolyBlocks(struct Poly *poly, const unsigned char *data, long blocks) {
	u32 a[4], b[4], product[8], top;
	int i;

#if defined(__m68k__) || defined(__mc68000__)
	if(fastProcessor) {
		PolyBlocks20(poly, data, blocks);
		return;
	}
#endif
	for(i = 0; i < 4; i++) a[i] = poly->h[3-i];
	top = poly->h[4];
	for(; blocks > 0; blocks--, data += 16) {
		for(i = 0; i < 4; i++) b[i] = br_dec32le(data + 12 - 4 * i);
		top += 1 + BigAdd(a, a, b, 4);
		BigMul(product, a, poly->key, 4);
		if(top) BigAddMul(product, poly->key, 4, top);
		// 2^130 = 5: the upper part times 4 and times 1
		top = product[3] & 3;
		for(i = 0; i < 4; i++) b[i] = (product[i] >> 2) | (i ? product[i-1] << 30 : 0);
		product[3] &= ~(u32)3;
		top += BigAdd(a, product + 4, product, 4);
		top += BigAdd(a, a, b, 4);
	}
	for(i = 0; i < 4; i++) poly->h[3-i] = a[i];
	poly->h[4] = top;
}

/* The data, filled up with zeros */
static void PolyData(struct Poly *poly, const unsigned char *data, size_t length) {
	PolyBlocks(poly, data, length >> 4);
	if(length & 15) {
		unsigned char last[16];

		memset(last, 0, 16);
		memcpy(last, data + (length & ~(size_t)15), length & 15);
		PolyBlocks(poly, last, 1);
	}
}

/* As br_poly1305_ctmul32_run() */
void FastPoly1305(const void *key, const void *iv, void *data, size_t len, const void *aad, size_t aad_len, void *tag, br_chacha20_run ichacha, int encrypt) {
	unsigned char pkey[32], foot[16];
	struct Poly poly;
	u32 t[4], sum[4], s[4];
	int i;

	memset(pkey, 0, sizeof(pkey));
	ichacha(key, iv, 0, pkey, sizeof(pkey));
	if(encrypt) ichacha(key, iv, 1, data, len);

	memset(&poly, 0, sizeof(poly));
	for(i = 0; i < 4; i++) {
		u32 r = br_dec32le(pkey + 4 * i) & (i ? 0x0FFFFFFC : 0x0FFFFFFF);

		poly.key[3-i] = r;
		poly.r[3-i] = r;
		if(i) poly.r[7-i] = r + (r >> 2);
		s[3-i] = br_dec32le(pkey + 16 + 4 * i);
	}
	PolyData(&poly, aad, aad_len);
	PolyData(&poly, data, len);
	br_enc64le(foot, aad_len);
	br_enc64le(foot + 8, len);
	PolyBlocks(&poly, foot, 1);

	// Below 2^130 - 5: if h + 5 has bit 130, that without the bit
	while(poly.h[4] > 3) {
		u32 more = (poly.h[4] >> 2) * 5;

		poly.h[4] &= 3;
		for(i = 0; i < 4 && more; i++) {
			poly.h[i] += more;
			more = poly.h[i] < more;
		}
		poly.h[4] += more;
	}
	for(i = 0; i < 4; i++) sum[3-i] = poly.h[i];
	memset(t, 0, sizeof(t));
	t[3] = 5;
	if(poly.h[4] + BigAdd(t, t, sum, 4) > 3) memcpy(sum, t, sizeof(sum));
	BigAdd(sum, sum, s, 4);
	for(i = 0; i < 4; i++) br_enc32le((unsigned char *)tag + 4 * i, sum[3-i]);

	if(!encrypt) ichacha(key, iv, 1, data, len);
}

/* --- GHASH --- */

/* What the 8 bits that leave a number on the right do to its upper 16 bits */
#include "ghashtab.h"

/* As br_ghash_ctmul32(). Takes 8 bits at a time, with two tables for 4 bits */
void FastGhash(void *y, const void *h, const void *data, size_t len) {
	/* h times each number of 4 bits: first the lower half of a byte, then
	   the upper one */
	u32 tables[2][16][4], z[4], v[4];
	const unsigned char *bytes = data;
	unsigned char last[16];
	int i, j, bit;

	if(!len) return;
	br_range_dec32be((uint32_t *)v, 4, h);
	br_range_dec32be((uint32_t *)z, 4, y);
	memset(tables, 0, sizeof(tables));
	// The highest bit is the first one: 8 is h, 4 is h * x, ...
	for(j = 1; j >= 0; j--) {
		for(bit = 8; bit; bit >>= 1) {
			u32 out = v[3] & 1;

			memcpy(tables[j][bit], v, 16);
			for(i = 3; i > 0; i--) v[i] = (v[i] >> 1) | (v[i-1] << 31);
			v[0] = (v[0] >> 1) ^ (out ? 0xE1000000 : 0);
		}
		for(bit = 2; bit < 16; bit <<= 1)
			for(i = 1; i < bit; i++) {
				tables[j][bit+i][0] = tables[j][bit][0] ^ tables[j][i][0];
				tables[j][bit+i][1] = tables[j][bit][1] ^ tables[j][i][1];
				tables[j][bit+i][2] = tables[j][bit][2] ^ tables[j][i][2];
				tables[j][bit+i][3] = tables[j][bit][3] ^ tables[j][i][3];
			}
	}
	while(len > 0) {
		long blocks = len >> 4;

		if(!blocks) {
			memset(last, 0, 16);
			memcpy(last, bytes, len);
			bytes = last;
			len = 16;
			blocks = 1;
		}
#if defined(__m68k__) || defined(__mc68000__)
		GhashBlocks(z, tables[0][0], ghashReduce, bytes, blocks);
		bytes += blocks << 4;
#else
		for(i = 0; i < blocks; i++, bytes += 16) {
			unsigned char x[16];

			br_range_enc32be(x, (uint32_t *)z, 4);
			memset(z, 0, 16);
			for(j = 15; j >= 0; j--) {
				int b = x[j] ^ bytes[j], out = z[3] & 0xFF, k;

				for(k = 3; k > 0; k--) z[k] = (z[k] >> 8) | (z[k-1] << 24);
				z[0] = (z[0] >> 8) ^ ((u32)ghashReduce[out] << 16);
				for(k = 0; k < 4; k++) z[k] ^= tables[0][b & 15][k] ^ tables[1][b >> 4][k];
			}
		}
#endif
		len &= 15;
	}
	br_range_enc32be(y, (uint32_t *)z, 4);
}
