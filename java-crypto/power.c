/*
 * File:    java-crypto/power.c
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
 * See power.h
 */

#include <string.h>

#include "power.h"

/* -1 / m modulo 2^32, for an odd m */
static u32 Inverse(u32 m) {
	u32 x = m;		// right for 3 bits
	int i;

	for(i = 0; i < 4; i++) x *= 2 - m * x;
	return -x;
}

static int Less(const u32 *a, const u32 *b, long n) {
	long i;

	for(i = 0; i < n; i++) if(a[i] != b[i]) return a[i] < b[i];
	return 0;
}

/* r = 2 * r modulo m */
static void Double(u32 *r, const u32 *m, long n) {
	u32 carry = BigAdd(r, r, r, n);

	if(carry || !Less(r, m, n)) BigSub(r, r, m, n);
}

/* r = t / 2^(32 * n) modulo m, completely below m */
static void Reduce(u32 *r, u32 *t, const u32 *m, long n, u32 inverse) {
	u32 carry = BigMontgomery(r, t, m, n, inverse);

	if(carry || !Less(r, m, n)) BigSub(r, r, m, n);
}

/* one = 2^(32 * n) modulo m, which is the 1 of Montgomery */
static void One(u32 *one, const u32 *m, long n) {
	long bits = 32 * n, i;
	u32 top;

	for(i = 0; i < n - 1 && !m[i]; i++) bits -= 32;
	for(top = m[i]; !(top & 0x80000000); top <<= 1) bits--;
	// 2^(bits - 1) is below m, if m is not 1
	memset(one, 0, n * sizeof(u32));
	if(bits == 1) return;
	one[n - 1 - (bits - 1) / 32] = (u32)1 << ((bits - 1) & 31);
	for(i = bits - 1; i < 32 * n; i++) Double(one, m, n);
}

void Power(u32 *r, const u32 *base, const u32 *exponent, long en, const u32 *m, long n, u32 *work) {
	u32 *t = work, *square = t + 2 * n, *one = square + n, *table = one + n;
	u32 inverse = Inverse(m[n-1]);
	long bits, i, j;
	int width, started = 0, k;

	One(one, m, n);
	// 2^(64 * n) brings numbers into the form of Montgomery: from 2^(32 * n + n)
	memcpy(square, one, n * sizeof(u32));
	for(i = 0; i < n; i++) Double(square, m, n);
	for(i = 0; i < 5; i++) {
		BigSquare(t, square, n);
		Reduce(square, t, m, n, inverse);
	}
	while(en > 0 && !*exponent) {
		exponent++;
		en--;
	}
	bits = 32 * en;
	// a table of the odd powers up to base^15, if that is worth it
	width = bits > 64 ? 4 : 1;
	memcpy(r, base, n * sizeof(u32));
	if(!Less(r, m, n)) {
		// (the upper half is 0: that makes base / 2^(32 * n))
		memset(t, 0, n * sizeof(u32));
		memcpy(t + n, r, n * sizeof(u32));
		Reduce(r, t, m, n, inverse);
		BigMul(t, r, square, n);
		Reduce(r, t, m, n, inverse);
	}
	BigMul(t, r, square, n);
	Reduce(table, t, m, n, inverse);
	if(width > 1) {
		BigSquare(t, table, n);
		Reduce(square, t, m, n, inverse);
		for(k = 1; k < 8; k++) {
			BigMul(t, table + (k - 1) * n, square, n);
			Reduce(table + k * n, t, m, n, inverse);
		}
	}
#define BIT(i)	((exponent[en - 1 - ((i) >> 5)] >> ((i) & 31)) & 1)
	memcpy(r, one, n * sizeof(u32));
	for(i = bits - 1; i >= 0;) {
		int value = 1;

		if(!BIT(i)) {
			if(started) {
				BigSquare(t, r, n);
				Reduce(r, t, m, n, inverse);
			}
			i--;
			continue;
		}
		// as many bits as possible that end with a 1
		j = i - width + 1;
		if(j < 0) j = 0;
		while(!BIT(j)) j++;
		for(k = i - 1; k >= j; k--) value = value << 1 | BIT(k);
		if(started) {
			for(k = i; k >= j; k--) {
				BigSquare(t, r, n);
				Reduce(r, t, m, n, inverse);
			}
			BigMul(t, r, table + (value >> 1) * n, n);
			Reduce(r, t, m, n, inverse);
		} else memcpy(r, table + (value >> 1) * n, n * sizeof(u32));
		started = 1;
		i = j - 1;
	}
	// back
	memset(t, 0, n * sizeof(u32));
	memcpy(t + n, r, n * sizeof(u32));
	Reduce(r, t, m, n, inverse);
}

/* 2^(m - 1) modulo m is 1 */
static int Fermat(const u32 *m, long n, u32 *work) {
	u32 *t = work, *one = t + 2 * n, *r = one + n;
	u32 inverse = Inverse(m[n-1]);
	long i = 32 * n - 1;

	One(one, m, n);
	memcpy(r, one, n * sizeof(u32));
	while(!((m[n - 1 - (i >> 5)] >> (i & 31)) & 1)) i--;
	for(; i > 0; i--) {
		BigSquare(t, r, n);
		Reduce(r, t, m, n, inverse);
		if((m[n - 1 - (i >> 5)] >> (i & 31)) & 1) Double(r, m, n);
	}
	// the last bit of m - 1 is 0
	BigSquare(t, r, n);
	Reduce(r, t, m, n, inverse);
	return !memcmp(r, one, n * sizeof(u32));
}

/* Odd numbers that are looked at together */
#define SIEVE	2048

int NextPrime(u32 *p, long n, u32 *work) {
	unsigned char sieve[SIEVE];
	unsigned long prime, d, i;

	for(;;) {
		memset(sieve, 0, sizeof(sieve));
		for(prime = 3; prime < 8192; prime += 2) {
			unsigned long rest = 0;

			for(d = 3; d * d <= prime && prime % d; d += 2);
			if(d * d <= prime) continue;
			for(i = 0; i < (unsigned long)n; i++) {
				rest = ((rest << 16) | ((p[i] >> 16) & 0xFFFF)) % prime;
				rest = ((rest << 16) | (p[i] & 0xFFFF)) % prime;
			}
			// p + 2 * i can be divided by it
			i = rest ? prime - rest : 0;
			if(i & 1) i += prime;
			for(i >>= 1; i < SIEVE; i += prime) sieve[i] = 1;
			// (small numbers are only for tests)
			if(n == 1 && p[0] <= prime && ((prime - p[0]) >> 1) < SIEVE) sieve[(prime - p[0]) >> 1] = 0;
		}
		for(i = 0; i < SIEVE; i++) {
			if(!sieve[i]) {
				u32 *candidate = work + POWER_WORK(n), *add = candidate + n;

				memset(add, 0, n * sizeof(u32));
				add[n-1] = 2 * i;
				if(BigAdd(candidate, p, add, n)) return 0;
				if(Fermat(candidate, n, work)) {
					memcpy(p, candidate, n * sizeof(u32));
					return 1;
				}
			}
		}
		memset(work, 0, n * sizeof(u32));
		work[n-1] = 2 * SIEVE;
		if(BigAdd(p, p, work, n)) return 0;
	}
}
