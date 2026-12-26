/*
 * File:    java-ssl/bignum.h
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
 * Arithmetic with long numbers. A number is an array of 32 bit words with
 * the most significant one first, so on an Amiga it is the same as the bytes
 * that TLS sends. "n" is always the number of words.
 *
 * bignum68k.S has each function twice, for the 68000 (16 x 16 bits) and for
 * the 68020 and above (32 x 32 = 64 bits); BigInit() chooses. On other
 * machines (ci/tlstest.c) bignum.c is used instead.
 */

#ifndef JAMIGA_BIGNUM_H
#define JAMIGA_BIGNUM_H

#if defined(__m68k__) || defined(__mc68000__)
typedef unsigned long u32;
#else
typedef unsigned int u32;
#endif

/* fast: 68020 or better */
void BigInit(int fast);

/* r (2 * n words) = a * b; r must not be a or b */
extern void (*BigMul)(u32 *r, const u32 *a, const u32 *b, long n);
/* r (2 * n words) = a * a */
extern void (*BigSquare)(u32 *r, const u32 *a, long n);
/* r = r + a * b; returns the word above r */
extern u32 (*BigAddMul)(u32 *r, const u32 *a, long n, u32 b);
/* For RSA: r (n words) = t (2 * n words, overwritten) / 2^(32 * n) modulo m;
   returns the word above r. inverse: -1 / m modulo 2^32 */
extern u32 (*BigMontgomery)(u32 *r, u32 *t, const u32 *m, long n, u32 inverse);
/* r = a + b, returns the carry; r may be a or b */
u32 BigAdd(u32 *r, const u32 *a, const u32 *b, long n);
/* r = a - b, returns the borrow */
u32 BigSub(u32 *r, const u32 *a, const u32 *b, long n);
/* r = a + b or a - b modulo p, but only so far that r has n words */
void ModAdd(u32 *r, const u32 *a, const u32 *b, long n, const u32 *p);
void ModSub(u32 *r, const u32 *a, const u32 *b, long n, const u32 *p);
/* A product c back to the size of the primes of P-256 and P-384; returns
   what is still above r (mostly 0) */
long Reduce256(u32 *r, const u32 *c);
long Reduce384(u32 *r, const u32 *c);

#endif /* JAMIGA_BIGNUM_H */
