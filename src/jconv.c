/*
 * File:    src/jconv.c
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
 * long <-> double/float conversions for l2d, l2f, d2l and f2l. gcc's
 * libgcc versions (__floatdidf, __fixdfdi, ...) compute with doubles,
 * which on the classic Amiga go through mathieeedoubbas.library; with the
 * AROS libraries (long)3.0 gave 2 and (double)3L 3.0000000004656613.
 * These work on the bits with integer operations only and round as Java
 * wants: to nearest even for l2d/l2f, toward zero with saturation (NaN
 * gives 0) for d2l/f2l and d2i/f2i.
 */

#include "jconv.h"

typedef unsigned long long u64;

union JaDoubleBits { double d; u64 u; };
union JaFloatBits { float f; unsigned int u; };

#define JA_LONG_MAX ((signed long long)(((u64)1 << 63) - 1))
#define JA_LONG_MIN ((signed long long)((u64)1 << 63))

/* value = (neg ? -1 : 1) * mant * 2^e, to a long */
static signed long long ToLong(int neg, u64 mant, int e) {
	u64 mag;
	if(e >= 0) {
		if(e > 63 || (mant >> (63 - e)))	/* >= 2^63 */
			return neg ? JA_LONG_MIN : JA_LONG_MAX;
		mag = mant << e;
	}
	else {
		if(e < -63) return 0;
		mag = mant >> -e;
	}
	return neg ? -(signed long long)mag : (signed long long)mag;
}

signed long long JaD2L(double d) {
	union JaDoubleBits b;
	int exp;
	b.d = d;
	exp = (int)((b.u >> 52) & 0x7ff);
	if(exp == 0x7ff) {
		if(b.u & (((u64)1 << 52) - 1)) return 0;	/* NaN */
		return (b.u >> 63) ? JA_LONG_MIN : JA_LONG_MAX;
	}
	if(!exp) return 0;	/* zero or subnormal */
	return ToLong((int)(b.u >> 63), (b.u & (((u64)1 << 52) - 1)) | ((u64)1 << 52), exp - 1075);
}

signed long long JaF2L(float f) {
	union JaFloatBits b;
	int exp;
	b.f = f;
	exp = (int)((b.u >> 23) & 0xff);
	if(exp == 0xff) {
		if(b.u & 0x7fffff) return 0;
		return (b.u >> 31) ? JA_LONG_MIN : JA_LONG_MAX;
	}
	if(!exp) return 0;
	return ToLong((int)(b.u >> 31), (u64)((b.u & 0x7fffff) | 0x800000), exp - 150);
}

/* |v| rounded to bits significant bits: returns the mantissa
   (2^(bits-1) <= m < 2^bits) and the exponent of its lowest bit */
static u64 Round(u64 mag, int bits, int *e) {
	int p = 63;
	u64 mant, rest, half;
	int shift;
	while(!(mag >> p)) p--;
	if(p < bits) { *e = 0; return mag; }	/* exact; may be below 2^(bits-1) */
	shift = p - bits + 1;
	mant = mag >> shift;
	rest = mag & (((u64)1 << shift) - 1);
	half = (u64)1 << (shift - 1);
	if(rest > half || (rest == half && (mant & 1))) {
		mant++;
		if(mant >> bits) { mant >>= 1; shift++; }
	}
	*e = shift;
	return mant;
}

double JaL2D(signed long long v) {
	union JaDoubleBits b;
	int neg = v < 0, e, p;
	u64 mag = neg ? (u64)0 - (u64)v : (u64)v, mant;
	if(!mag) return 0.0;
	mant = Round(mag, 53, &e);
	/* normalize to 2^52 <= mant < 2^53 */
	p = 52;
	while(!(mant >> p)) p--;
	mant <<= (52 - p);
	e -= (52 - p);
	b.u = ((u64)neg << 63) | ((u64)(e + 52 + 1023) << 52) | (mant & (((u64)1 << 52) - 1));
	return b.d;
}

float JaL2F(signed long long v) {
	union JaFloatBits b;
	int neg = v < 0, e, p;
	u64 mag = neg ? (u64)0 - (u64)v : (u64)v, mant;
	if(!mag) return 0.0f;
	mant = Round(mag, 24, &e);
	p = 23;
	while(!(mant >> p)) p--;
	mant <<= (23 - p);
	e -= (23 - p);
	b.u = ((unsigned int)neg << 31) | ((unsigned int)(e + 23 + 127) << 23) | (unsigned int)(mant & 0x7fffff);
	return b.f;
}

#ifndef __mc68000__

/* d2i and f2i: a cast in C is only defined for numbers that fit. For NaN
   the FPU gives what the processor likes (0, the smallest or the largest
   int): GridBagLayout divides 0 by 0 and placed its components outside of
   the window then. */
static signed long ToInt(int neg, unsigned int mant, int e) {
	/* value = mant * 2^e, 2^31 <= mant < 2^32 */
	if(e >= 0) return neg ? (signed long)0x80000000 : 0x7fffffff;	/* >= 2^31 */
	mant >>= -e;
	return neg ? -(signed long)mant : (signed long)mant;
}

signed long JaD2I(double d) {
	union { double d; unsigned int w[2]; } b;	/* big endian */
	unsigned int exp;
	b.d = d;
	exp = (b.w[0] >> 20) & 0x7ff;
	if(exp < 1023) return 0;	/* |d| < 1 */
	if(exp == 0x7ff && ((b.w[0] & 0xfffff) | b.w[1])) return 0;	/* NaN */
	return ToInt(b.w[0] >> 31, 0x80000000U | ((b.w[0] & 0xfffff) << 11) | (b.w[1] >> 21), (int)exp - 1054);
}

signed long JaF2I(float f) {
	union JaFloatBits b;
	unsigned int exp;
	b.f = f;
	exp = (b.u >> 23) & 0xff;
	if(exp < 127) return 0;
	if(exp == 0xff && (b.u & 0x7fffff)) return 0;
	return ToInt(b.u >> 31, 0x80000000U | ((b.u & 0x7fffff) << 8), (int)exp - 158);
}

double JaDAdd(double a, double b) { return a + b; }
double JaDSub(double a, double b) { return a - b; }
double JaDMul(double a, double b) { return a * b; }
double JaDDiv(double a, double b) { return a / b; }
float JaFAdd(float a, float b) { return a + b; }
float JaFSub(float a, float b) { return a - b; }
float JaFMul(float a, float b) { return a * b; }
float JaFDiv(float a, float b) { return a / b; }
signed long JaDCmp(double a, double b, signed long nan) { return a < b ? -1 : a > b ? 1 : a == b ? 0 : nan; }
signed long JaFCmp(float a, float b, signed long nan) { return a < b ? -1 : a > b ? 1 : a == b ? 0 : nan; }
double JaI2D(signed long i) { return (double)i; }
float JaI2F(signed long i) { return (float)i; }
double JaF2D(float f) { return (double)f; }
float JaD2F(double d) { return (float)d; }

#endif
