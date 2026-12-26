/*
 * File:    java-ssl/curves.c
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
 * Elliptic curves, see curves.h.
 *
 * Coordinates are numbers of n words below 2^(32 * n), not always below p:
 * only Normal() makes them so. After a multiplication the upper half goes
 * back into the lower one with a few additions, as the primes are chosen
 * for that.
 */

#include <string.h>

#include "inner.h"
#include "bignum.h"
#include "curves.h"

#define MAX	12		/* words */

typedef u32 Num[MAX];

/* x = X / Z^2, y = Y / Z^3; Z = 0: the point at infinity */
struct Point {
	Num x, y, z;
};

struct Curve {
	int n;				/* words */
	int id;
	const u32 *p;
	const u32 *order;
	const u32 *b;
	const u32 *table;		/* 1, 3, 5, ... 63 times the generator: x, y */
	long (*reduce)(u32 *r, const u32 *c);
	const unsigned char *generator;
};

#include "curvetab.h"

/* --- modulo p --- */

/* r = low words + carry * 2^(32 * n); carry is a small number, also below 0 */
static void Fold(u32 *r, long carry, const u32 *p, int n) {
	while(carry > 0) carry -= BigSub(r, r, p, n);
	while(carry < 0) carry += BigAdd(r, r, p, n);
}

static void Mul(u32 *r, const u32 *a, const u32 *b, const struct Curve *c) {
	u32 t[2 * MAX];

	BigMul(t, a, b, c->n);
	Fold(r, c->reduce(r, t), c->p, c->n);
}

static void Square(u32 *r, const u32 *a, const struct Curve *c) {
	u32 t[2 * MAX];

	BigSquare(t, a, c->n);
	Fold(r, c->reduce(r, t), c->p, c->n);
}

#define Add(r, a, b, c)		ModAdd(r, a, b, (c)->n, (c)->p)
#define Sub(r, a, b, c)		ModSub(r, a, b, (c)->n, (c)->p)

static int IsZero(const u32 *a, int n) {
	while(n-- > 0) if(*a++) return 0;
	return 1;
}

static int Compare(const u32 *a, const u32 *b, int n) {
	for(; n > 0; n--, a++, b++) if(*a != *b) return *a > *b ? 1 : -1;
	return 0;
}

/* To a number below p */
static void Normal(u32 *a, const u32 *p, int n) {
	while(Compare(a, p, n) >= 0) BigSub(a, a, p, n);
}

static int IsZeroMod(const u32 *a, const u32 *p, int n) {
	return IsZero(a, n) || !Compare(a, p, n);
}

static void HalfWithCarry(u32 *a, u32 carry, int n) {
	int i;

	for(i = 0; i < n; i++) {
		u32 w = a[i];
		a[i] = (w >> 1) | (carry << 31);
		carry = w & 1;
	}
}

/* r = 1 / a modulo an odd m; a must be below m and not 0 */
static void Invert(u32 *r, const u32 *a, const u32 *m, int n) {
	Num u, v, x, y;
	size_t size = n * 4;

	memcpy(u, a, size);
	memcpy(v, m, size);
	memset(x, 0, size);
	x[n-1] = 1;
	memset(y, 0, size);
	// x * a = u and y * a = v (modulo m)
	for(;;) {
		while(!(u[n-1] & 1)) {
			HalfWithCarry(u, 0, n);
			HalfWithCarry(x, x[n-1] & 1 ? BigAdd(x, x, m, n) : 0, n);
		}
		while(!(v[n-1] & 1)) {
			HalfWithCarry(v, 0, n);
			HalfWithCarry(y, y[n-1] & 1 ? BigAdd(y, y, m, n) : 0, n);
		}
		if(Compare(u, v, n) >= 0) {
			BigSub(u, u, v, n);
			if(BigSub(x, x, y, n)) BigAdd(x, x, m, n);
			if(IsZero(u, n)) break;
		} else {
			BigSub(v, v, u, n);
			if(BigSub(y, y, x, n)) BigAdd(y, y, m, n);
		}
	}
	memcpy(r, y, size);
}

/* r = a * b modulo m, for numbers without a short cut (the order) */
static void MulSlow(u32 *r, const u32 *a, const u32 *b, const u32 *m, int n) {
	u32 t[2 * MAX];
	int i;

	BigMul(t, a, b, n);
	// the upper half is the rest so far; the lower one moves in bit by bit
	Normal(t, m, n);
	for(i = 0; i < 32 * n; i++) {
		u32 out = t[0] >> 31;
		BigAdd(t, t, t, 2 * n);
		while(out || Compare(t, m, n) >= 0) out -= BigSub(t, t, m, n);
	}
	memcpy(r, t, n * 4);
}

/* --- points --- */

static void Double(struct Point *p, const struct Curve *c) {
	Num delta, gamma, beta, alpha, t;

	if(IsZeroMod(p->z, c->p, c->n)) return;
	Square(delta, p->z, c);
	Square(gamma, p->y, c);
	Mul(beta, p->x, gamma, c);
	// alpha = 3 * (x - delta) * (x + delta)
	Sub(t, p->x, delta, c);
	Add(alpha, p->x, delta, c);
	Mul(t, t, alpha, c);
	Add(alpha, t, t, c);
	Add(alpha, alpha, t, c);
	// z = (y + z)^2 - gamma - delta
	Add(t, p->y, p->z, c);
	Square(t, t, c);
	Sub(t, t, gamma, c);
	Sub(p->z, t, delta, c);
	// x = alpha^2 - 8 * beta
	Add(beta, beta, beta, c);
	Add(beta, beta, beta, c);
	Add(t, beta, beta, c);
	Square(p->x, alpha, c);
	Sub(p->x, p->x, t, c);
	// y = alpha * (4 * beta - x) - 8 * gamma^2
	Sub(t, beta, p->x, c);
	Mul(t, alpha, t, c);
	Square(gamma, gamma, c);
	Add(gamma, gamma, gamma, c);
	Add(gamma, gamma, gamma, c);
	Add(gamma, gamma, gamma, c);
	Sub(p->y, t, gamma, c);
}

/* p = p + (x, y, z), with z == NULL for 1; negative: minus that point */
static void AddPoint(struct Point *p, const u32 *x, const u32 *y, const u32 *z, int negative, const struct Curve *c) {
	Num u1, u2, s1, s2, h, r, t;
	int n = c->n;
	size_t size = n * 4;

	if(z && IsZeroMod(z, c->p, n)) return;
	memcpy(s2, y, size);
	if(negative) {
		memset(t, 0, size);
		Sub(s2, t, y, c);
	}
	if(IsZeroMod(p->z, c->p, n)) {
		memcpy(p->x, x, size);
		memcpy(p->y, s2, size);
		memset(p->z, 0, size);
		p->z[n-1] = 1;
		if(z) memcpy(p->z, z, size);
		return;
	}
	Square(t, p->z, c);
	Mul(u2, x, t, c);
	Mul(t, t, p->z, c);
	Mul(s2, s2, t, c);
	if(z) {
		Square(t, z, c);
		Mul(u1, p->x, t, c);
		Mul(t, t, z, c);
		Mul(s1, p->y, t, c);
	} else {
		memcpy(u1, p->x, size);
		memcpy(s1, p->y, size);
	}
	Sub(h, u2, u1, c);
	Sub(r, s2, s1, c);
	if(IsZeroMod(h, c->p, n)) {
		if(IsZeroMod(r, c->p, n)) Double(p, c);
		else memset(p->z, 0, size);
		return;
	}
	if(z) Mul(p->z, p->z, z, c);
	Mul(p->z, p->z, h, c);
	Square(t, h, c);
	Mul(u1, u1, t, c);
	Mul(h, h, t, c);
	// x = r^2 - h^3 - 2 * u1 * h^2
	Square(p->x, r, c);
	Sub(p->x, p->x, h, c);
	Sub(p->x, p->x, u1, c);
	Sub(p->x, p->x, u1, c);
	// y = r * (u1 * h^2 - x) - s1 * h^3
	Sub(t, u1, p->x, c);
	Mul(t, r, t, c);
	Mul(s1, s1, h, c);
	Sub(p->y, t, s1, c);
}

/*
 * A number as a sum of odd digits times powers of 2, with at least width - 1
 * zeros between them: digits[i] is that for 2^i. Returns how many there are.
 */
static int Digits(signed char *digits, const u32 *number, int width, int n) {
	u32 k[MAX + 1], small[MAX + 1];
	int count = 0, last = 0;

	k[0] = 0;
	memcpy(k + 1, number, n * 4);
	memset(small, 0, sizeof(small));
	while(!IsZero(k, n + 1)) {
		int digit = 0;
		if(k[n] & 1) {
			digit = k[n] & ((1 << width) - 1);
			if(digit >> (width - 1)) {
				digit -= 1 << width;
				small[n] = -digit;
				BigAdd(k, k, small, n + 1);
			} else k[n] -= digit;
			last = count + 1;
		}
		digits[count++] = digit;
		HalfWithCarry(k, 0, n + 1);
	}
	return last;
}

/* r = a * q + b * generator; one of the two may be missing (NULL) */
static void MulAdd(struct Point *r, const u32 *q, const u32 *a, const u32 *b, const struct Curve *c) {
	struct Point multiples[8];	/* 1, 3, ... 15 times q */
	signed char da[32 * MAX + 2], db[32 * MAX + 2];
	int i, na = 0, nb = 0, n = c->n;

	if(a) {
		struct Point twice;

		na = Digits(da, a, 5, n);
		memcpy(multiples[0].x, q, n * 4);
		memcpy(multiples[0].y, q + n, n * 4);
		memset(multiples[0].z, 0, n * 4);
		multiples[0].z[n-1] = 1;
		twice = multiples[0];
		Double(&twice, c);
		for(i = 1; i < 8; i++) {
			multiples[i] = twice;
			AddPoint(&multiples[i], multiples[i-1].x, multiples[i-1].y, i > 1 ? multiples[i-1].z : NULL, 0, c);
		}
	}
	if(b) nb = Digits(db, b, 7, n);
	memset(r, 0, sizeof(*r));
	for(i = (na > nb ? na : nb) - 1; i >= 0; i--) {
		Double(r, c);
		if(i < na && da[i]) {
			struct Point *m = &multiples[(da[i] < 0 ? -da[i] : da[i]) >> 1];
			AddPoint(r, m->x, m->y, m == multiples ? NULL : m->z, da[i] < 0, c);
		}
		if(i < nb && db[i]) {
			const u32 *m = c->table + 2 * n * ((db[i] < 0 ? -db[i] : db[i]) >> 1);
			AddPoint(r, m, m + n, NULL, db[i] < 0, c);
		}
	}
}

/* --- bytes --- */

/* A number from at most n words of bytes; 0 if it is longer */
static int Read(u32 *r, const unsigned char *bytes, size_t length, int n) {
	unsigned char t[4 * MAX];

	while(length > (size_t)n * 4) {
		if(*bytes) return 0;
		bytes++;
		length--;
	}
	memset(t, 0, n * 4 - length);
	memcpy(t + n * 4 - length, bytes, length);
	br_range_dec32be((uint32_t *)r, n, t);
	return 1;
}

static const struct Curve *Find(int id) {
	return id == BR_EC_secp256r1 ? &P256 : id == BR_EC_secp384r1 ? &P384 : NULL;
}

/* x and y of a point; checks that it is on the curve */
static int ReadPoint(u32 *q, const unsigned char *bytes, size_t length, const struct Curve *c) {
	int n = c->n;
	Num left, right;

	if(length != (size_t)n * 8 + 1 || bytes[0] != 4) return 0;
	br_range_dec32be((uint32_t *)q, 2 * n, bytes + 1);
	if(Compare(q, c->p, n) >= 0 || Compare(q + n, c->p, n) >= 0) return 0;
	// y^2 = x^3 - 3 * x + b
	Square(left, q + n, c);
	Square(right, q, c);
	Mul(right, right, q, c);
	Sub(right, right, q, c);
	Sub(right, right, q, c);
	Sub(right, right, q, c);
	Add(right, right, c->b, c);
	Sub(left, left, right, c);
	return IsZeroMod(left, c->p, n);
}

/* 0 if it is the point at infinity */
static int WritePoint(unsigned char *bytes, struct Point *p, const struct Curve *c) {
	int n = c->n;
	Num inverse, t;

	Normal(p->z, c->p, n);
	if(IsZero(p->z, n)) return 0;
	Invert(inverse, p->z, c->p, n);
	Square(t, inverse, c);
	Mul(p->x, p->x, t, c);
	Mul(t, t, inverse, c);
	Mul(p->y, p->y, t, c);
	Normal(p->x, c->p, n);
	Normal(p->y, c->p, n);
	bytes[0] = 4;
	br_range_enc32be(bytes + 1, (uint32_t *)p->x, n);
	br_range_enc32be(bytes + 1 + 4 * n, (uint32_t *)p->y, n);
	return 1;
}

/* --- Curve25519: 2^256 = 38 modulo p --- */

static const u32 P25519[8] = { 0x7FFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFED };

/* r = r + carry * 2^256 */
static void Fold38(u32 *r, u32 carry) {
	while(carry) {
		u32 old = r[7];
		int i = 7;

		r[7] += carry * 38;
		carry = 0;
		if(r[7] < old) {
			while(--i >= 0 && !++r[i]);
			if(i < 0) carry = 1;
		}
	}
}

static void Mul25(u32 *r, const u32 *a, const u32 *b) {
	u32 t[16];

	BigMul(t, a, b, 8);
	Fold38(t + 8, BigAddMul(t + 8, t, 8, 38));
	memcpy(r, t + 8, 32);
}

static void Square25(u32 *r, const u32 *a) {
	u32 t[16];

	BigSquare(t, a, 8);
	Fold38(t + 8, BigAddMul(t + 8, t, 8, 38));
	memcpy(r, t + 8, 32);
}

static void Add25(u32 *r, const u32 *a, const u32 *b) {
	Fold38(r, BigAdd(r, a, b, 8));
}

static void Sub25(u32 *r, const u32 *a, const u32 *b) {
	// - 2^256 = - 38
	u32 borrow = BigSub(r, a, b, 8);

	while(borrow) {
		static const u32 n38[8] = { 0, 0, 0, 0, 0, 0, 0, 38 };
		borrow = BigSub(r, r, n38, 8);
	}
}

/* RFC 7748. All bytes are the other way round than in our numbers */
static int Mul25519(unsigned char *point, const unsigned char *scalar, size_t length) {
	u32 x1[8], numbers[4][8], a[8], b[8], *x2, *z2, *x3, *z3, *t;
	unsigned char k[32], bytes[32];
	int i, swapped = 0;

	if(length > 32) return 0;
	for(i = 0; i < 32; i++) bytes[i] = point[31 - i];
	bytes[0] &= 0x7F;
	br_range_dec32be((uint32_t *)x1, 8, bytes);
	memset(k, 0, 32);
	memcpy(k, scalar, length);
	k[0] &= 0xF8;
	k[31] = (k[31] & 0x7F) | 0x40;

	memset(numbers, 0, sizeof(numbers));
	x2 = numbers[0];
	z2 = numbers[1];
	x3 = numbers[2];
	z3 = numbers[3];
	x2[7] = 1;
	memcpy(x3, x1, 32);
	z3[7] = 1;
	for(i = 254; i >= 0; i--) {
		int bit = (k[i >> 3] >> (i & 7)) & 1;

		if(bit != swapped) {
			t = x2; x2 = x3; x3 = t;
			t = z2; z2 = z3; z3 = t;
			swapped = bit;
		}
		Add25(a, x2, z2);
		Sub25(b, x2, z2);
		Add25(x2, x3, z3);
		Sub25(z2, x3, z3);
		Mul25(x3, z2, a);		// D * A
		Mul25(z3, x2, b);		// C * B
		Add25(x2, x3, z3);
		Sub25(z2, x3, z3);
		Square25(x3, x2);
		Square25(z2, z2);
		Mul25(z3, z2, x1);
		Square25(a, a);			// AA
		Square25(b, b);			// BB
		Mul25(x2, a, b);
		Sub25(b, a, b);			// E
		// z2 = E * (AA + 121665 * E)
		Fold38(a, BigAddMul(a, b, 8, 121665));
		Mul25(z2, a, b);
	}
	if(swapped) {
		x2 = x3;
		z2 = z3;
	}
	Normal(z2, P25519, 8);
	if(IsZero(z2, 8)) return 0;
	Invert(z2, z2, P25519, 8);
	Mul25(x2, x2, z2);
	Normal(x2, P25519, 8);
	if(IsZero(x2, 8)) return 0;
	br_range_enc32be(bytes, (uint32_t *)x2, 8);
	for(i = 0; i < 32; i++) point[i] = bytes[31 - i];
	return 1;
}

/* --- for BearSSL --- */

static const unsigned char *Generator(int curve, size_t *len) {
	/* bytes from the right: X = 9 */
	static const unsigned char nine[32] = { 9 };
	const struct Curve *c = Find(curve);

	if(!c) {
		*len = 32;
		return nine;
	}
	*len = c->n * 8 + 1;
	return c->generator;
}

static const unsigned char *Order(int curve, size_t *len) {
	/* the largest number, for whoever makes a key */
	static const unsigned char order[32] = {
		0x7F, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
		0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF
	};
	const br_ec_curve_def *def = curve == BR_EC_secp256r1 ? &br_secp256r1 : &br_secp384r1;

	if(curve == BR_EC_curve25519) {
		*len = 32;
		return order;
	}
	*len = def->order_len;
	return def->order;
}

static size_t XOff(int curve, size_t *len) {
	const struct Curve *c = Find(curve);

	*len = c ? c->n * 4 : 32;
	return c ? 1 : 0;
}

static uint32_t MulPoint(unsigned char *G, size_t Glen, const unsigned char *x, size_t xlen, int curve) {
	const struct Curve *c = Find(curve);
	struct Point r;
	u32 q[2 * MAX];
	Num k;

	if(curve == BR_EC_curve25519) return Glen == 32 && Mul25519(G, x, xlen);
	if(!c || !ReadPoint(q, G, Glen, c) || !Read(k, x, xlen, c->n)) return 0;
	MulAdd(&r, q, k, NULL, c);
	return WritePoint(G, &r, c);
}

static size_t MulGenerator(unsigned char *R, const unsigned char *x, size_t xlen, int curve) {
	const struct Curve *c = Find(curve);
	struct Point r;
	Num k;

	if(curve == BR_EC_curve25519) {
		memset(R, 0, 32);
		R[0] = 9;
		return Mul25519(R, x, xlen) ? 32 : 0;
	}
	if(!c || !Read(k, x, xlen, c->n)) return 0;
	MulAdd(&r, NULL, NULL, k, c);
	return WritePoint(R, &r, c) ? c->n * 8 + 1 : 0;
}

static uint32_t MulAddPoint(unsigned char *A, const unsigned char *B, size_t len, const unsigned char *x, size_t xlen, const unsigned char *y, size_t ylen, int curve) {
	const struct Curve *c = Find(curve);
	struct Point r;
	u32 q[2 * MAX];
	Num a, b;

	if(!c || B || !ReadPoint(q, A, len, c) || !Read(a, x, xlen, c->n) || !Read(b, y, ylen, c->n)) return 0;
	MulAdd(&r, q, a, b, c);
	return WritePoint(A, &r, c);
}

const br_ec_impl CurvesEC = {
	((uint32_t)1 << BR_EC_secp256r1) | ((uint32_t)1 << BR_EC_secp384r1) | ((uint32_t)1 << BR_EC_curve25519),
	Generator, Order, XOff, MulPoint, MulGenerator, MulAddPoint
};

/* ECDSA with an ASN.1 signature */
uint32_t CurvesVerify(const br_ec_impl *impl, const void *hash, size_t hash_len, const br_ec_public_key *pk, const void *sig, size_t sig_len) {
	const struct Curve *c = Find(pk->curve);
	unsigned char raw[(MAX << 3) + 24];
	struct Point point;
	u32 q[2 * MAX];
	Num r, s, z, t;
	size_t half;
	int n;

	(void)impl;
	if(!c || sig_len > sizeof(raw)) return 0;
	n = c->n;
	memcpy(raw, sig, sig_len);
	sig_len = br_ecdsa_asn1_to_raw(raw, sig_len);
	half = sig_len >> 1;
	if(!sig_len || (sig_len & 1)) return 0;
	if(!Read(r, raw, half, n) || !Read(s, raw + half, half, n)) return 0;
	if(IsZero(r, n) || IsZero(s, n) || Compare(r, c->order, n) >= 0 || Compare(s, c->order, n) >= 0) return 0;
	if(!ReadPoint(q, pk->q, pk->qlen, c)) return 0;
	// The hash; only as many bits as the order has
	if(hash_len > (size_t)n * 4) hash_len = n * 4;
	Read(z, hash, hash_len, n);
	Normal(z, c->order, n);
	Invert(s, s, c->order, n);
	MulSlow(z, z, s, c->order, n);
	MulSlow(t, r, s, c->order, n);
	MulAdd(&point, q, t, z, c);
	if(IsZeroMod(point.z, c->p, n)) return 0;
	// x = X / Z^2 must be r (modulo the order): X = r * Z^2
	Square(t, point.z, c);
	Mul(z, r, t, c);
	Sub(z, z, point.x, c);
	if(IsZeroMod(z, c->p, n)) return 1;
	// x can be larger than the order
	if(BigAdd(r, r, c->order, n) || Compare(r, c->p, n) >= 0) return 0;
	Mul(z, r, t, c);
	Sub(z, z, point.x, c);
	return IsZeroMod(z, c->p, n);
}

/* --- RSA --- */

#define RSA_WORDS	(BR_MAX_RSA_SIZE / 32)

/* a / b, for a < b * 2^32 and b with its top bit set */
static u32 Divide(u32 high, u32 low, u32 b) {
	int i;

	for(i = 0; i < 32; i++) {
		u32 out = high >> 31;

		high = (high << 1) | (low >> 31);
		low <<= 1;
		if(out || high >= b) {
			high -= b;
			low |= 1;
		}
	}
	return low;
}

/* r = a * 2^(32 * n) modulo m, for a < m */
static void ShiftMod(u32 *r, const u32 *a, const u32 *m, int n) {
	u32 t[RSA_WORDS + 1], minus[RSA_WORDS];
	int i;

	// minus = 2^(32 * n) - m: adding that is quicker than subtracting m
	memset(minus, 0, n * 4);
	BigSub(minus, minus, m, n);
	memcpy(t, a, n * 4);
	for(i = 0; i < n; i++) {
		// q is the right word for the quotient or a bit too large
		u32 q = t[0] >= m[0] ? 0xFFFFFFFF : Divide(t[0], t[1], m[0]), high, more;

		t[n] = 0;
		high = t[0];
		// t - q * m = t - q * 2^(32 * n) + q * minus
		more = BigAddMul(t + 1, minus, n, q);
		high += more - q;
		while(high) high += BigAdd(t + 1, t + 1, m, n);
		memmove(t, t + 1, n * 4);
	}
	Normal(t, m, n);
	memcpy(r, t, n * 4);
}

static void Montgomery(u32 *r, u32 *t, const u32 *m, u32 inverse, int n) {
	if(BigMontgomery(r, t, m, n, inverse)) BigSub(r, r, m, n);
}

uint32_t FastRsaPublic(unsigned char *x, size_t xlen, const br_rsa_public_key *pk) {
	/* large arrays: a Java thread has 64 KB of stack */
	u32 m[RSA_WORDS], a[RSA_WORDS], shifted[RSA_WORDS], y[RSA_WORDS], t[2 * RSA_WORDS];
	const unsigned char *bytes = pk->n;
	size_t length = pk->nlen;
	u32 inverse, e, bit;
	int n, i;

	while(length > 0 && !*bytes) {
		bytes++;
		length--;
	}
	// Keys have whole words, with the top bit set
	if(length != xlen || (length & 3) || length < 64 || length > BR_MAX_RSA_SIZE / 8) return 0;
	if(!(bytes[0] & 0x80) || !(bytes[length-1] & 1)) return 0;
	if(pk->elen > 4 || !pk->elen) return 0;
	for(e = 0, i = 0; i < (int)pk->elen; i++) e = (e << 8) | pk->e[i];
	if(e < 3 || !(e & 1)) return 0;
	n = length >> 2;
	br_range_dec32be((uint32_t *)m, n, bytes);
	br_range_dec32be((uint32_t *)a, n, x);
	if(Compare(a, m, n) >= 0) return 0;

	inverse = 2 - m[n-1];
	for(i = 0; i < 4; i++) inverse *= 2 - m[n-1] * inverse;
	inverse = -inverse;

	// The powers are kept times 2^(32 * n), as each step divides by that.
	// The last bit of e is 1; that product is with a itself, which takes the
	// factor away again.
	ShiftMod(shifted, a, m, n);
	memcpy(y, shifted, length);
	for(bit = 0x80000000; !(bit & e); ) bit >>= 1;
	while((bit >>= 1)) {
		BigSquare(t, y, n);
		Montgomery(y, t, m, inverse, n);
		if(e & bit) {
			BigMul(t, y, bit == 1 ? a : shifted, n);
			Montgomery(y, t, m, inverse, n);
		}
	}
	Normal(y, m, n);
	br_range_enc32be(x, (uint32_t *)y, n);
	return 1;
}

uint32_t FastRsaVerify(const unsigned char *x, size_t xlen, const unsigned char *hash_oid, size_t hash_len, const br_rsa_public_key *pk, unsigned char *hash_out) {
	unsigned char sig[BR_MAX_RSA_SIZE >> 3];

	if(xlen > sizeof(sig)) return 0;
	memcpy(sig, x, xlen);
	return FastRsaPublic(sig, xlen, pk) && br_rsa_pkcs1_sig_unpad(sig, xlen, hash_oid, hash_len, hash_out);
}
