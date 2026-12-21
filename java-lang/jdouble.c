/*
 * File:    java-lang/jdouble.c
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
 * Conversion between double/float and decimal text, as Double.toString()
 * and Double.parseDouble() need it. Works on the IEEE bits with integer
 * arithmetic only (small bignums), so the result does not depend on the
 * floating point libraries (the AROS mathieee libraries are not exact),
 * and it is the same on a 68000 and on a PC. ci/double-test.sh compares
 * it with a desktop JVM.
 *
 * toString: shortest digits that read back as the same value (Burger &
 * Dybvig, "Printing floating-point numbers quickly and accurately"),
 * formatted as java.lang.Double.toString() describes.
 * parse: correctly rounded (round half to even) for up to JD_MAXDIGITS
 * significant digits, further digits only count as "not zero".
 */

#include "jdouble.h"

typedef unsigned int u32;

/* 2048 bits: enough for 10^(324+JD_MAXDIGITS) and 2^1080 * 10 */
#define NLIMBS 64
#define JD_MAXDIGITS 100

typedef struct { int n; u32 d[NLIMBS]; } big;

static void bset(big *a, u32 hi, u32 lo) {
	a->d[0] = lo; a->d[1] = hi;
	a->n = hi ? 2 : (lo ? 1 : 0);
}

static void bcpy(big *dst, const big *src) {
	int i;
	dst->n = src->n;
	for(i = 0; i < src->n; i++) dst->d[i] = src->d[i];
}

/* a = a * m + add, m and add < 65536 (only 16x16 bit multiplies, fast on a
 * 68000). This file must not need ___mulsi3/___divsi3/___modsi3: in a
 * library without C start-up they call utility.library through a NULL
 * UtilityBase. So no 32 bit multiplies or divisions anywhere below. */
static void bmuladd(big *a, unsigned short m, u32 add) {
	int i;
	u32 carry = add;
	for(i = 0; i < a->n; i++) {
		u32 x = a->d[i];
		u32 lo = (u32)(unsigned short)x * m + (carry & 0xffff);
		u32 hi = (u32)(unsigned short)(x >> 16) * m + (carry >> 16) + (lo >> 16);
		a->d[i] = (lo & 0xffff) | (hi << 16);
		carry = hi >> 16;
	}
	if(carry && a->n < NLIMBS) a->d[a->n++] = carry;
}

static void bpow10(big *a, int e) {
	int i, n4 = e >> 2;	/* (a counted loop over e -= 4 compiles to a multiply) */
	for(i = 0; i < n4; i++) bmuladd(a, 10000, 0);
	for(i = 0; i < (e & 3); i++) bmuladd(a, 10, 0);
}

static void bshl(big *a, int s) {
	int w = s >> 5, b = s & 31, i;
	if(!a->n || !s) return;
	if(a->n + w + 1 > NLIMBS) w = NLIMBS - a->n - 1;	/* cannot happen with the sizes used */
	a->d[a->n + w] = 0;
	for(i = a->n - 1; i >= 0; i--) {
		u32 x = a->d[i];
		if(b) {
			a->d[i + w + 1] |= x >> (32 - b);
			a->d[i + w] = x << b;
		}
		else a->d[i + w] = x;
	}
	for(i = 0; i < w; i++) a->d[i] = 0;
	a->n += w + 1;
	while(a->n && !a->d[a->n - 1]) a->n--;
}

static void bshr1(big *a) {
	int i;
	for(i = 0; i < a->n; i++) {
		a->d[i] >>= 1;
		if(i + 1 < a->n) a->d[i] |= a->d[i + 1] << 31;
	}
	while(a->n && !a->d[a->n - 1]) a->n--;
}

static int bcomp(const big *a, const big *b) {
	int i;
	if(a->n != b->n) return a->n < b->n ? -1 : 1;
	for(i = a->n - 1; i >= 0; i--)
		if(a->d[i] != b->d[i]) return a->d[i] < b->d[i] ? -1 : 1;
	return 0;
}

/* a -= b, a >= b */
static void bsub(big *a, const big *b) {
	int i;
	u32 borrow = 0;
	for(i = 0; i < a->n; i++) {
		u32 y = (i < b->n ? b->d[i] : 0);
		u32 x = a->d[i];
		u32 r = x - y - borrow;
		borrow = (x < y || (x == y && borrow)) ? 1 : 0;
		a->d[i] = r;
	}
	while(a->n && !a->d[a->n - 1]) a->n--;
}

/* r = a + b */
static void badd(big *r, const big *a, const big *b) {
	int i, n = a->n > b->n ? a->n : b->n;
	u32 carry = 0;
	for(i = 0; i < n; i++) {
		u32 x = i < a->n ? a->d[i] : 0, y = i < b->n ? b->d[i] : 0;
		u32 s = x + y + carry;
		carry = (s < x || (carry && s == x)) ? 1 : 0;
		r->d[i] = s;
	}
	r->n = n;
	if(carry && n < NLIMBS) r->d[r->n++] = 1;
}

static int bbits(const big *a) {
	int n;
	u32 x;
	if(!a->n) return 0;
	x = a->d[a->n - 1];
	n = (a->n - 1) * 32;
	while(x) { n++; x >>= 1; }
	return n;
}

/* ------------------------------------------------------------------ */

/* the exponent, |v| < 1000, by subtraction (see bmuladd); the empty asm
 * keeps gcc from turning the loops back into a division */
static char *putint(char *p, int v) {
	int h = 0, t = 0;
	if(v < 0) { *p++ = '-'; v = -v; }
	while(v >= 100) { v -= 100; h++; __asm__ volatile("" : "+r"(v)); }
	while(v >= 10) { v -= 10; t++; __asm__ volatile("" : "+r"(v)); }
	if(h) *p++ = '0' + h;
	if(h || t) *p++ = '0' + t;
	*p++ = '0' + v;
	return p;
}

int jd_tostring(u32 hi, u32 lo, int isFloat, char *buf) {
	char digits[32];
	int nd = 0, k, e, p, minexp, unequal, even, i;
	u32 exp = (hi >> 20) & 0x7ff;
	u32 fhi = hi & 0xfffff, flo = lo;
	big r, s, mp, mm, t;
	char *o = buf;

	if(exp == 0x7ff) {
		if(fhi | flo) { const char *n = "NaN"; while(*n) *o++ = *n++; *o = 0; return o - buf; }
		if(hi & 0x80000000) *o++ = '-';
		{ const char *n = "Infinity"; while(*n) *o++ = *n++; }
		*o = 0;
		return o - buf;
	}
	if(hi & 0x80000000) *o++ = '-';
	/* the smallest subnormals: Java prints the closer two-digit value */
	if(!isFloat && !exp && !fhi && flo == 1) { const char *n = "4.9E-324"; while(*n) *o++ = *n++; *o = 0; return o - buf; }
	if(isFloat && exp == 0x36a && !fhi && !flo) { const char *n = "1.4E-45"; while(*n) *o++ = *n++; *o = 0; return o - buf; }
	if(!exp && !(fhi | flo)) {
		*o++ = '0'; *o++ = '.'; *o++ = '0'; *o = 0;
		return o - buf;
	}

	/* value = f * 2^e */
	if(exp) { fhi |= 0x100000; e = (int)exp - 1075; }
	else e = -1074;
	p = 53; minexp = -1074;
	if(isFloat) {
		/* the double holds a float exactly: back to 24 bits (low 29 bits are 0) */
		flo = (flo >> 29) | (fhi << 3);
		fhi = 0;
		e += 29;
		if(e < -149) { flo >>= (-149 - e); e = -149; }
		p = 24; minexp = -149;
		while(flo && !(flo & 0x800000) && e > minexp) { flo <<= 1; e--; }	/* normalize */
	}
	else {
		/* normalize subnormals so the boundary test below works */
		while(!(fhi & 0x100000) && e > minexp) {
			fhi = (fhi << 1) | (flo >> 31); flo <<= 1; e--;
		}
	}
	unequal = isFloat ? (flo == 0x800000) : (fhi == 0x100000 && flo == 0);
	unequal = unequal && e > minexp;
	even = !(flo & 1);

	bset(&r, fhi, flo);
	if(e >= 0) {
		bset(&mp, 0, 1); bshl(&mp, e);
		bset(&mm, 0, 1); bshl(&mm, e);
		bshl(&r, e + 1);
		bset(&s, 0, 2);
		if(unequal) { bshl(&mp, 1); bshl(&r, 1); bshl(&s, 1); }
	}
	else {
		bshl(&r, 1);
		bset(&s, 0, 1); bshl(&s, 1 - e);
		bset(&mp, 0, 1); bset(&mm, 0, 1);
		if(unequal) { bshl(&mp, 1); bshl(&r, 1); bshl(&s, 1); }
	}

	/* estimate k = ceil(log10(v)), then correct it */
	{
		int b2 = e + p - 1;	/* 2^b2 <= v < 2^(b2+1) */
		/* b2 * 78913 (log10(2) * 2^18) as (b2 << 16) + b2 * 13377 with a
		   16 bit multiply; |b2| < 1100 */
		long est = ((long)b2 << 16) + (long)(short)b2 * (short)13377;
		k = (int)(est >> 18);	/* about floor(b2*log10(2)); corrected below */
		k++;
	}
	if(k >= 0) bpow10(&s, k);
	else { bpow10(&r, -k); bpow10(&mp, -k); bpow10(&mm, -k); }
	for(;;) {	/* too low: r + m+ reaches s */
		int c;
		badd(&t, &r, &mp);
		c = bcomp(&t, &s);
		if(c > 0 || (c == 0 && even)) { bmuladd(&s, 10, 0); k++; }
		else break;
	}
	for(;;) {	/* too high: (r + m+) * 10 stays below s */
		int c;
		badd(&t, &r, &mp);
		bmuladd(&t, 10, 0);
		c = bcomp(&t, &s);
		if(c < 0 || (c == 0 && !even)) { bmuladd(&r, 10, 0); bmuladd(&mp, 10, 0); bmuladd(&mm, 10, 0); k--; }
		else break;
	}

	for(;;) {
		int d = 0, low, high, c;
		bmuladd(&r, 10, 0); bmuladd(&mp, 10, 0); bmuladd(&mm, 10, 0);
		while(bcomp(&r, &s) >= 0) { bsub(&r, &s); d++; }
		c = bcomp(&r, &mm);
		low = c < 0 || (c == 0 && even);
		badd(&t, &r, &mp);
		c = bcomp(&t, &s);
		high = c > 0 || (c == 0 && even);
		if(!low && !high) { digits[nd++] = '0' + d; if(nd >= 30) break; continue; }
		if(low && high) {
			bcpy(&t, &r); bshl(&t, 1);
			c = bcomp(&t, &s);
			if(c > 0 || (c == 0 && (d & 1))) d++;
		}
		else if(high) d++;
		digits[nd++] = '0' + d;
		break;
	}

	/* value = 0.digits * 10^k */
	if(k >= -2 && k <= 7) {
		if(k <= 0) {
			*o++ = '0'; *o++ = '.';
			for(i = 0; i < -k; i++) *o++ = '0';
			for(i = 0; i < nd; i++) *o++ = digits[i];
		}
		else if(k >= nd) {
			for(i = 0; i < nd; i++) *o++ = digits[i];
			for(i = nd; i < k; i++) *o++ = '0';
			*o++ = '.'; *o++ = '0';
		}
		else {
			for(i = 0; i < nd; i++) {
				if(i == k) *o++ = '.';
				*o++ = digits[i];
			}
		}
	}
	else {
		*o++ = digits[0];
		*o++ = '.';
		if(nd == 1) *o++ = '0';
		for(i = 1; i < nd; i++) *o++ = digits[i];
		*o++ = 'E';
		o = putint(o, k - 1);
	}
	*o = 0;
	return o - buf;
}

/* ------------------------------------------------------------------ */

static int match(const char *s, const char *word) {
	while(*word) if(*s++ != *word++) return 0;
	return 1;
}

int jd_parse(const char *str, u32 *hi, u32 *lo) {
	const char *s = str, *end;
	int neg = 0, nd = 0, dexp = 0, sawdigit = 0, sticky = 0, i;
	char digits[JD_MAXDIGITS + 1];
	long e10 = 0;
	int k, e2, keep, drop;
	big num, den, tmp;
	u32 qhi, qlo, mhi, mlo, rbit;

	/* Java trims whitespace (chars <= ' ') */
	while(*s && (unsigned char)*s <= ' ') s++;
	end = s; while(*end) end++;
	while(end > s && (unsigned char)end[-1] <= ' ') end--;
	if(s == end) return -1;

	if(*s == '+' || *s == '-') { neg = (*s == '-'); s++; }
	if(end - s == 3 && match(s, "NaN")) { *hi = 0x7ff80000; *lo = 0; return 0; }
	if(end - s == 8 && match(s, "Infinity")) { *hi = neg ? 0xfff00000 : 0x7ff00000; *lo = 0; return 0; }

	/* digits [. digits] */
	while(s < end && *s >= '0' && *s <= '9') {
		sawdigit = 1;
		if(nd == 0 && *s == '0') { s++; continue; }
		if(nd < JD_MAXDIGITS) digits[nd++] = *s; else { if(*s != '0') sticky = 1; dexp++; }
		s++;
	}
	if(s < end && *s == '.') {
		s++;
		while(s < end && *s >= '0' && *s <= '9') {
			sawdigit = 1;
			if(nd == 0 && *s == '0') { dexp--; s++; continue; }
			if(nd < JD_MAXDIGITS) { digits[nd++] = *s; dexp--; } else if(*s != '0') sticky = 1;
			s++;
		}
	}
	if(!sawdigit) return -1;
	if(s < end && (*s == 'e' || *s == 'E')) {
		int eneg = 0, any = 0;
		s++;
		if(s < end && (*s == '+' || *s == '-')) { eneg = (*s == '-'); s++; }
		while(s < end && *s >= '0' && *s <= '9') {
			if(e10 < 100000) e10 = (e10 << 3) + (e10 << 1) + (*s - '0');
			s++; any = 1;
		}
		if(!any) return -1;
		if(eneg) e10 = -e10;
	}
	if(s < end && (*s == 'f' || *s == 'F' || *s == 'd' || *s == 'D')) s++;
	if(s != end) return -1;

	*lo = 0; *hi = neg ? 0x80000000 : 0;
	while(nd > 0 && digits[nd - 1] == '0') { nd--; dexp++; }
	if(nd == 0) return 0;	/* (signed) zero */
	if(sticky) { digits[nd++] = '1'; dexp--; }	/* a little more than the kept digits */
	e10 += dexp;
	/* value = digits * 10^e10 */
	if(nd + e10 > 310) { *hi |= 0x7ff00000; return 0; }
	if(nd + e10 < -326) return 0;

	num.n = 0;
	for(i = 0; i < nd; i++) bmuladd(&num, 10, digits[i] - '0');
	bset(&den, 0, 1);
	if(e10 >= 0) bpow10(&num, e10); else bpow10(&den, -e10);

	/* q = num * 2^k / den with 54 or 55 bits */
	k = 54 - (bbits(&num) - bbits(&den));
	if(k >= 0) bshl(&num, k); else bshl(&den, -k);
	bcpy(&tmp, &den);
	bshl(&tmp, 55);
	qhi = qlo = 0;
	for(i = 55; i >= 0; i--) {
		if(bcomp(&num, &tmp) >= 0) {
			bsub(&num, &tmp);
			if(i >= 32) qhi |= 1u << (i - 32); else qlo |= 1u << i;
		}
		bshr1(&tmp);
	}
	if(num.n) sticky = 1; else sticky = 0;
	if(qhi & 0x400000) {	/* 55 bits: one bit more than needed */
		if(qlo & 1) sticky = 1;
		qlo = (qlo >> 1) | (qhi << 31); qhi >>= 1; k--;
	}
	/* now 2^53 <= q < 2^54, value = q * 2^-k, unbiased exponent e2 */
	e2 = 53 - k;
	if(e2 > 1023) { *hi |= 0x7ff00000; return 0; }
	keep = 53;
	if(e2 < -1022) keep = 53 - (-1022 - e2);
	if(keep < 0) return 0;
	drop = 54 - keep;	/* >= 1 */
	/* mant = q >> drop, round bit = bit drop-1, sticky = lower bits */
	mhi = qhi; mlo = qlo;
	for(i = 0; i < drop - 1; i++) {
		if(mlo & 1) sticky = 1;
		mlo = (mlo >> 1) | (mhi << 31); mhi >>= 1;
	}
	rbit = mlo & 1;
	mlo = (mlo >> 1) | (mhi << 31); mhi >>= 1;
	if(rbit && (sticky || (mlo & 1))) {
		mlo++;
		if(!mlo) mhi++;
	}
	if(keep == 53) {
		if(mhi & 0x200000) {	/* rounded up to 2^53 */
			mlo = (mlo >> 1) | (mhi << 31); mhi >>= 1; e2++;
			if(e2 > 1023) { *hi |= 0x7ff00000; return 0; }
		}
		*hi |= ((u32)(e2 + 1023) << 20) | (mhi & 0xfffff);
		*lo = mlo;
	}
	else {
		/* subnormal; a carry into bit 52 gives the smallest normal number */
		*hi |= mhi;
		*lo = mlo;
	}
	return 0;
}

/* ------------------------------------------------------------------ */
/*
 * Math.floor/ceil/rint/sqrt on the bits, exact as Java wants them. The
 * AROS mathieee libraries got these wrong (floor(-2.5) = -2.0,
 * ceil(2.1) = 2.0, sqrt 1 ulp off). 64 bit shifts, adds and compares
 * only (libgcc helpers without utility.library).
 */
typedef unsigned long long u64;

static u64 jd_bits(unsigned int hi, unsigned int lo) { return ((u64)hi << 32) | lo; }

/* integer valued t with 1 <= |t| < 2^53: |t| + 1 (the carry moves into the exponent by itself) */
static u64 jd_inc(u64 t, int e) { return t + ((u64)1 << (52 - e)); }

#define JD_SIGN   ((u64)1 << 63)
#define JD_ONE    ((u64)0x3ff << 52)

/* mode 0 floor, 1 ceil, 2 rint */
static u64 jd_round(u64 bits, int mode) {
	int e = (int)((bits >> 52) & 0x7ff) - 1023;
	int neg = (bits & JD_SIGN) != 0;
	u64 mag = bits & ~JD_SIGN, fracmask, frac, t;
	if(e >= 52) return bits;	/* integral, infinite or NaN */
	if(e < 0) {
		if(!mag) return bits;	/* +-0 */
		if(mode == 0) return neg ? (JD_SIGN | JD_ONE) : 0;
		if(mode == 1) return neg ? JD_SIGN : JD_ONE;
		/* rint: more than 0.5 rounds to 1 */
		if(e == -1 && (mag & (((u64)1 << 52) - 1))) return (bits & JD_SIGN) | JD_ONE;
		return bits & JD_SIGN;
	}
	fracmask = ((u64)1 << (52 - e)) - 1;
	frac = bits & fracmask;
	if(!frac) return bits;
	t = bits & ~fracmask;
	if(mode == 0) return neg ? jd_inc(t, e) : t;
	if(mode == 1) return neg ? t : jd_inc(t, e);
	{
		u64 half = (u64)1 << (51 - e);
		if(frac > half || (frac == half && ((bits >> (52 - e)) & 1))) return jd_inc(t, e);
		return t;
	}
}

static void jd_split(u64 r, unsigned int *hi, unsigned int *lo) { *hi = (unsigned int)(r >> 32); *lo = (unsigned int)r; }

void jd_floor(unsigned int *hi, unsigned int *lo) { jd_split(jd_round(jd_bits(*hi, *lo), 0), hi, lo); }
void jd_ceil(unsigned int *hi, unsigned int *lo) { jd_split(jd_round(jd_bits(*hi, *lo), 1), hi, lo); }
void jd_rint(unsigned int *hi, unsigned int *lo) { jd_split(jd_round(jd_bits(*hi, *lo), 2), hi, lo); }

/* correctly rounded square root, digit by digit */
void jd_sqrt(unsigned int *hi, unsigned int *lo) {
	u64 bits = jd_bits(*hi, *lo), m, mhi, mlo, root = 0, rem = 0, r;
	int exp = (int)((bits >> 52) & 0x7ff), e, i, sticky, shift;
	if(!(bits & ~JD_SIGN)) return;	/* +-0 */
	if(bits & JD_SIGN) { jd_split((u64)0x7ff8 << 48, hi, lo); return; }	/* NaN */
	if(exp == 0x7ff) return;	/* +inf, NaN */
	m = bits & (((u64)1 << 52) - 1);
	if(exp) { m |= (u64)1 << 52; e = exp - 1075; }
	else { e = -1074; while(!(m & ((u64)1 << 52))) { m <<= 1; e--; } }
	if(e & 1) { m <<= 1; e--; }
	/* M = m << 56 (as mhi:mlo, 128 bits); root = floor(sqrt(M)) has 54 or 55 bits */
	mhi = m >> 8; mlo = m << 56;
	for(i = 63; i >= 0; i--) {
		u64 two = (i >= 32) ? (mhi >> ((i - 32) * 2)) & 3 : (mlo >> (i * 2)) & 3;
		u64 trial;
		rem = (rem << 2) | two;
		trial = (root << 2) | 1;
		if(rem >= trial) { rem -= trial; root = (root << 1) | 1; }
		else root <<= 1;
	}
	sticky = rem != 0;
	/* value = root * 2^(e/2 - 28) */
	e = e / 2 - 28;
	shift = (root >> 54) ? 2 : 1;
	if(shift == 2 && (root & 1)) sticky = 1;
	r = root >> shift;	/* 53 bits */
	e += shift;
	if(((root >> (shift - 1)) & 1) && (sticky || (r & 1))) {
		r++;
		if(r >> 53) { r >>= 1; e++; }
	}
	/* r * 2^e, r in [2^52, 2^53): biased exponent e + 52 + 1023 */
	jd_split(((u64)(e + 52 + 1023) << 52) | (r & (((u64)1 << 52) - 1)), hi, lo);
}
