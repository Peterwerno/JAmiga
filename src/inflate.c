/*
 * File:    src/inflate.c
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

#include <stdlib.h>
#include <string.h>
#include "inflate.h"

/*
 * Most codes take one look into a table with this many bits. Larger tables
 * would need longer to fill than they save for the small files that classes
 * are; the code lengths have at most 7 bits anyway.
 */
#define LIT_BITS 9
#define DIST_BITS 7
#define LENGTH_BITS 7

/* gcc would put all into one function, which has too few registers then */
#define NOINLINE __attribute__((noinline))

struct Huffman {
	unsigned short fast[1 << LIT_BITS];	/* symbol << 4 | length; 0: longer, or no such code */
	int fastBits;			/* used in fast[] */
	int longFirst, longIndex;	/* where LongSymbol() starts */
	unsigned short count[16];	/* codes of each length */
	unsigned short symbol[288];	/* in the order of the codes */
};

struct InflateTables {
	struct Huffman lit, dist;
	unsigned char lengths[288 + 32];
};

/*
 * The state of the bit reader is in local variables (registers) of the
 * functions below. After the end of the file come zeros; when more of them
 * are used than a code can look ahead, the data is damaged.
 */
#define NEXT_BYTE \
	do { \
		if(p == end) { \
			if(in->more && in->more(in)) { p = in->p; end = in->end; } \
			else if(++in->missing > 4) return -1; \
		} \
		if(p != end) bits |= (unsigned long)*p++ << have; \
		have += 8; \
	} while(0)
#define NEED(n) while(have < (n)) NEXT_BYTE
/* The same for 15 bits, two bytes at a time: one long shift instead of two */
#define NEED_CODE \
	do { \
		if(have < 15) { \
			if(end - p >= 2) { \
				unsigned short two = p[1]; \
				two = (two << 8) | p[0]; \
				p += 2; \
				bits |= (unsigned long)two << have; \
				have += 16; \
			} \
			else NEED(15); \
		} \
	} while(0)
#define DROP(n) do { bits >>= (n); have -= (n); } while(0)
#define PEEK(n) ((int)(bits & ((1UL << (n)) - 1)))

/* Reads n bits into v */
#define BITS(v, n) do { NEED(n); (v) = PEEK(n); DROP(n); } while(0)

/* Reads a symbol of the table h, made with n fast bits, into v */
#define SYMBOL(v, h, n) \
	do { \
		unsigned int entry; \
		NEED_CODE; \
		entry = (h)->fast[bits & ((1 << (n)) - 1)]; \
		if(!entry) { \
			entry = LongSymbol((h), (unsigned int)bits & 0x7FFF); \
			if(!entry) return -1; \
		} \
		(v) = (unsigned short)entry >> 4; \
		entry &= 15; \
		DROP(entry); \
	} while(0)

#define LOAD_INPUT const unsigned char *p = in->p, *end = in->end; unsigned long bits = in->bits; int have = in->have
#define SAVE_INPUT do { in->p = p; in->bits = bits; in->have = have; } while(0)

/* A code that is not in the fast table: symbol << 4 | length, or 0 */
static NOINLINE int LongSymbol(const struct Huffman *h, unsigned int bits) {
	int code = 0, first = h->longFirst, index = h->longIndex, len;

	/* The lengths that fast[] has are done with */
	for(len = h->fastBits; len > 0; len--, bits >>= 1) code = (code | (bits & 1)) << 1;
	for(len = h->fastBits + 1; len < 16; len++) {
		int count = h->count[len];
		code |= bits & 1;
		bits >>= 1;
		if(code - count < first) return (h->symbol[index + (code - first)] << 4) | len;
		index += count;
		first = (first + count) << 1;
		code <<= 1;
	}
	return 0;
}

/* Makes the tables from the lengths of the n codes, fastBits as for SYMBOL;
   0 if they are impossible */
static NOINLINE int MakeHuffman(struct Huffman *h, const unsigned char *lengths, int n, int fastBits) {
	unsigned short offs[16], next[16];
	unsigned short *f, *end = h->fast + (1 << fastBits);
	int i, k, code = 0, left = 1;

	for(i = 0; i < 16; i++) h->count[i] = 0;
	memset(h->fast, 0, sizeof(short) << fastBits);
	for(i = 0; i < n; i++) h->count[lengths[i]]++;
	h->count[0] = 0;
	offs[0] = offs[1] = 0;
	for(i = 1; i < 16; i++) {
		int c, r = 0;
		left = (left << 1) - h->count[i];
		if(left < 0) return 0;
		code = (code + h->count[i - 1]) << 1;
		/* The bits of a code come highest first: keep it turned around */
		for(k = i, c = code; k > 0; k--, c >>= 1) r = (r << 1) | (c & 1);
		next[i] = r;
		if(i == fastBits + 1) {
			h->longFirst = code;
			h->longIndex = offs[i];
		}
		if(i < 15) offs[i + 1] = offs[i] + h->count[i];
	}
	h->fastBits = fastBits;
	for(i = 0; i < n; i++) {
		int len = lengths[i], r, bit;
		if(!len) continue;
		h->symbol[offs[len]++] = i;
		if(len > fastBits) continue;
		r = next[len];
		/* the next code: add one at the highest bit, carry downwards */
		for(bit = 1 << (len - 1), k = r; k & bit; bit >>= 1) k ^= bit;
		next[len] = k | bit;
		k = 1 << len;
		len |= i << 4;
		for(f = h->fast + r; f < end; f += k) *f = len;
	}
	return 1;
}

/* Reads the code lengths of a block with codes of its own; 0 or -1 */
static NOINLINE int ReadTables(struct InflateInput *in, struct InflateTables *t) {
	static const unsigned char order[19] = { 16, 17, 18, 0, 8, 7, 9, 6, 10, 5, 11, 4, 12, 3, 13, 2, 14, 1, 15 };
	unsigned char *lengths = t->lengths;
	int nLit, nDist, nCode, i;
	LOAD_INPUT;

	BITS(nLit, 5);
	BITS(nDist, 5);
	BITS(nCode, 4);
	nLit += 257;
	nDist += 1;
	nCode += 4;
	if(nLit > 286 || nDist > 30) return -1;
	for(i = 0; i < 19; i++) lengths[i] = 0;
	for(i = 0; i < nCode; i++) BITS(lengths[order[i]], 3);
	if(!MakeHuffman(&t->lit, lengths, 19, LENGTH_BITS)) return -1;
	for(i = 0; i < nLit + nDist; ) {
		int s, n, v = 0;
		SYMBOL(s, &t->lit, LENGTH_BITS);
		if(s < 16) {
			lengths[i++] = s;
			continue;
		}
		if(s == 16) {
			if(i == 0) return -1;
			v = lengths[i - 1];
			BITS(n, 2);
			n += 3;
		}
		else if(s == 17) {
			BITS(n, 3);
			n += 3;
		}
		else {
			BITS(n, 7);
			n += 11;
		}
		if(i + n > nLit + nDist) return -1;
		while(n-- > 0) lengths[i++] = v;
	}
	SAVE_INPUT;
	return MakeHuffman(&t->lit, lengths, nLit, LIT_BITS) && MakeHuffman(&t->dist, lengths + nLit, nDist, DIST_BITS) ? 0 : -1;
}

/* The codes that every inflater knows */
static NOINLINE void FixedTables(struct InflateTables *t) {
	int i;
	for(i = 0; i < 288; i++) t->lengths[i] = i < 144 ? 8 : i < 256 ? 9 : i < 280 ? 7 : 8;
	MakeHuffman(&t->lit, t->lengths, 288, LIT_BITS);
	for(i = 0; i < 30; i++) t->lengths[i] = 5;
	MakeHuffman(&t->dist, t->lengths, 30, DIST_BITS);
}

/* Unpacks a block with Huffman codes. Returns the new end of the output, or -1. */
static NOINLINE int CodedBlock(struct InflateInput *in, const struct InflateTables *t, unsigned char *out, int at, int size) {
	static const unsigned short lenBase[29] = { 3, 4, 5, 6, 7, 8, 9, 10, 11, 13, 15, 17, 19, 23, 27, 31, 35, 43, 51, 59,
						    67, 83, 99, 115, 131, 163, 195, 227, 258 };
	static const unsigned char lenBits[29] = { 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 2, 2, 2, 2, 3, 3, 3, 3, 4, 4, 4, 4, 5, 5, 5, 5, 0 };
	static const unsigned short distBase[30] = { 1, 2, 3, 4, 5, 7, 9, 13, 17, 25, 33, 49, 65, 97, 129, 193, 257, 385, 513, 769,
						     1025, 1537, 2049, 3073, 4097, 6145, 8193, 12289, 16385, 24577 };
	unsigned char *o = out + at, *stop = out + size;
	LOAD_INPUT;

	for(;;) {
		const unsigned char *from;
		int s, n, extra, d;

		SYMBOL(s, &t->lit, LIT_BITS);
		if(s < 256) {
			if(o == stop) break;
			*o++ = s;
			continue;
		}
		if(s == 256 || o == stop) break;
		s -= 257;
		if(s > 28) return -1;
		n = lenBase[s];
		if(lenBits[s]) {
			BITS(extra, lenBits[s]);
			n += extra;
		}
		SYMBOL(s, &t->dist, DIST_BITS);
		if(s > 29) return -1;
		d = distBase[s];
		if(s > 3) {
			BITS(extra, (s >> 1) - 1);
			d += extra;
		}
		if(d > o - out) return -1;
		from = o - d;
		if(n > stop - o) n = stop - o;
		while(--n >= 0) *o++ = *from++;
	}
	SAVE_INPUT;
	return o - out;
}

/* Copies a block that is not packed. Returns the new end of the output, or -1. */
static NOINLINE int StoredBlock(struct InflateInput *in, unsigned char *out, int at, int size) {
	int n, check;
	LOAD_INPUT;

	DROP(have & 7);
	BITS(n, 16);
	BITS(check, 16);
	if(n != (check ^ 0xFFFF)) return -1;
	/* whole bytes that are in "bits" already */
	for(; n > 0 && have > 0 && at < size; n--) {
		out[at++] = PEEK(8);
		DROP(8);
	}
	while(n > 0 && at < size) {
		int k;
		if(p == end) {
			if(!in->more || !in->more(in)) return -1;
			p = in->p;
			end = in->end;
		}
		k = end - p;
		if(k > n) k = n;
		if(k > size - at) k = size - at;
		n -= k;
		while(--k >= 0) out[at++] = *p++;
	}
	SAVE_INPUT;
	return at;
}

int Inflate(struct InflateInput *in, unsigned char *out, int size) {
	struct InflateTables *t = malloc(sizeof(struct InflateTables));
	int at = 0, last = 0;

	if(!t) return -1;
	in->bits = 0;
	in->have = 0;
	in->missing = 0;
	/* (size can be less than what the data gives: stop there) */
	while(!last && at >= 0 && at < size) {
		int kind;
		/* 3 bits, by hand: the macros need the state in local variables */
		if(in->have < 3) {
			if(in->p == in->end && (!in->more || !in->more(in))) { at = -1; break; }
			in->bits |= (unsigned long)*in->p++ << in->have;
			in->have += 8;
		}
		last = (int)in->bits & 1;
		kind = ((int)in->bits >> 1) & 3;
		in->bits >>= 3;
		in->have -= 3;
		if(kind == 0) at = StoredBlock(in, out, at, size);
		else if(kind == 3) at = -1;
		else {
			if(kind == 1) FixedTables(t);
			else if(ReadTables(in, t) < 0) { at = -1; break; }
			at = CodedBlock(in, t, out, at, size);
		}
	}
	free(t);
	return at;
}
