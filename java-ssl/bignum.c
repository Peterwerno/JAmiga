/*
 * File:    java-ssl/bignum.c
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
 * The functions of bignum.h: which version on a 68k, and plain C for other
 * machines.
 */

#include "bignum.h"

#if defined(__m68k__) || defined(__mc68000__)

void BigMul00(u32 *r, const u32 *a, const u32 *b, long n);
void BigMul20(u32 *r, const u32 *a, const u32 *b, long n);
void BigSquare00(u32 *r, const u32 *a, long n);
void BigSquare20(u32 *r, const u32 *a, long n);
u32 BigAddMul00(u32 *r, const u32 *a, long n, u32 b);
u32 BigAddMul20(u32 *r, const u32 *a, long n, u32 b);
u32 BigMontgomery00(u32 *r, u32 *t, const u32 *m, long n, u32 inverse);
u32 BigMontgomery20(u32 *r, u32 *t, const u32 *m, long n, u32 inverse);

void (*BigMul)(u32 *r, const u32 *a, const u32 *b, long n) = BigMul00;
void (*BigSquare)(u32 *r, const u32 *a, long n) = BigSquare00;
u32 (*BigAddMul)(u32 *r, const u32 *a, long n, u32 b) = BigAddMul00;
u32 (*BigMontgomery)(u32 *r, u32 *t, const u32 *m, long n, u32 inverse) = BigMontgomery00;

void BigInit(int fast) {
	BigMul = fast ? BigMul20 : BigMul00;
	BigSquare = fast ? BigSquare20 : BigSquare00;
	BigAddMul = fast ? BigAddMul20 : BigAddMul00;
	BigMontgomery = fast ? BigMontgomery20 : BigMontgomery00;
}

#else

typedef unsigned long long u64;

static u32 AddMul(u32 *r, const u32 *a, long n, u32 b) {
	u32 carry = 0;

	while(n-- > 0) {
		u64 t = (u64)a[n] * b + r[n] + carry;
		r[n] = (u32)t;
		carry = (u32)(t >> 32);
	}
	return carry;
}

static void Mul(u32 *r, const u32 *a, const u32 *b, long n) {
	long i;

	for(i = 0; i < 2 * n; i++) r[i] = 0;
	for(i = n - 1; i >= 0; i--) r[i] = AddMul(r + i + 1, a, n, b[i]);
}

static void Square(u32 *r, const u32 *a, long n) {
	Mul(r, a, a, n);
}

static u32 Montgomery(u32 *r, u32 *t, const u32 *m, long n, u32 inverse) {
	u32 carry = 0;
	long i;

	for(i = 2 * n - 1; i >= n; i--) {
		u64 sum = (u64)t[i-n] + carry;
		sum += AddMul(t + i - n + 1, m, n, t[i] * inverse);
		t[i-n] = (u32)sum;
		carry = (u32)(sum >> 32);
	}
	for(i = 0; i < n; i++) r[i] = t[i];
	return carry;
}

void (*BigMul)(u32 *r, const u32 *a, const u32 *b, long n) = Mul;
void (*BigSquare)(u32 *r, const u32 *a, long n) = Square;
u32 (*BigAddMul)(u32 *r, const u32 *a, long n, u32 b) = AddMul;
u32 (*BigMontgomery)(u32 *r, u32 *t, const u32 *m, long n, u32 inverse) = Montgomery;

void BigInit(int fast) {
	(void)fast;
}

u32 BigAdd(u32 *r, const u32 *a, const u32 *b, long n) {
	u32 carry = 0;

	while(n-- > 0) {
		u64 t = (u64)a[n] + b[n] + carry;
		r[n] = (u32)t;
		carry = (u32)(t >> 32);
	}
	return carry;
}

u32 BigSub(u32 *r, const u32 *a, const u32 *b, long n) {
	u32 borrow = 0;

	while(n-- > 0) {
		u64 t = (u64)a[n] - b[n] - borrow;
		r[n] = (u32)t;
		borrow = (u32)(t >> 32) & 1;
	}
	return borrow;
}

void ModAdd(u32 *r, const u32 *a, const u32 *b, long n, const u32 *p) {
	if(BigAdd(r, a, b, n)) while(!BigSub(r, r, p, n));
}

void ModSub(u32 *r, const u32 *a, const u32 *b, long n, const u32 *p) {
	if(BigSub(r, a, b, n)) while(!BigAdd(r, r, p, n));
}

/* One word of the result: c is the array of the 2 * n words, C(i) the word
   i from the right */
#define C(i)		((long long)c[N * 2 - 1 - (i)])
#define WORD(i, sum)	t += sum; r[N - 1 - (i)] = (u32)t; t >>= 32

long Reduce256(u32 *r, const u32 *c) {
	long long t = 0;
#define N 8
	WORD(0, C(0) + C(8) + C(9) - C(11) - C(12) - C(13) - C(14));
	WORD(1, C(1) + C(9) + C(10) - C(12) - C(13) - C(14) - C(15));
	WORD(2, C(2) + C(10) + C(11) - C(13) - C(14) - C(15));
	WORD(3, C(3) + C(11) + C(11) + C(12) + C(12) + C(13) - C(15) - C(8) - C(9));
	WORD(4, C(4) + C(12) + C(12) + C(13) + C(13) + C(14) - C(9) - C(10));
	WORD(5, C(5) + C(13) + C(13) + C(14) + C(14) + C(15) - C(10) - C(11));
	WORD(6, C(6) + C(14) + C(14) + C(15) + C(15) + C(14) + C(13) - C(8) - C(9));
	WORD(7, C(7) + C(15) + C(15) + C(15) + C(8) - C(10) - C(11) - C(12) - C(13));
#undef N
	return (long)t;
}

long Reduce384(u32 *r, const u32 *c) {
	long long t = 0;
#define N 12
	WORD(0, C(0) + C(12) + C(21) + C(20) - C(23));
	WORD(1, C(1) + C(13) + C(22) + C(23) - C(12) - C(20));
	WORD(2, C(2) + C(14) + C(23) - C(13) - C(21));
	WORD(3, C(3) + C(15) + C(12) + C(20) + C(21) - C(14) - C(22) - C(23));
	WORD(4, C(4) + C(21) + C(21) + C(16) + C(13) + C(12) + C(20) + C(22) - C(15) - C(23) - C(23));
	WORD(5, C(5) + C(22) + C(22) + C(17) + C(14) + C(13) + C(21) + C(23) - C(16));
	WORD(6, C(6) + C(23) + C(23) + C(18) + C(15) + C(14) + C(22) - C(17));
	WORD(7, C(7) + C(19) + C(16) + C(15) + C(23) - C(18));
	WORD(8, C(8) + C(20) + C(17) + C(16) - C(19));
	WORD(9, C(9) + C(21) + C(18) + C(17) - C(20));
	WORD(10, C(10) + C(22) + C(19) + C(18) - C(21));
	WORD(11, C(11) + C(23) + C(20) + C(19) - C(22));
#undef N
	return (long)t;
}

#endif
