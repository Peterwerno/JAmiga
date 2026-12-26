/*
 * File:    java-ssl/math64.c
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
 * 64 bit arithmetic for the 68000, which gcc calls: the versions of libnix
 * need utility.library, see jamiga/jamint/math32.c.
 */

#if defined(__m68k__) || defined(__mc68000__)

typedef unsigned long u32;
typedef unsigned long long u64;

union Long {
	u64 all;
	struct {
		u32 high, low;
	} part;
};

static inline u32 Mul(unsigned short a, unsigned short b) {
	u32 r = a;
	__asm__("mulu.w %1,%0" : "+d"(r) : "d"(b));
	return r;
}

long long __muldi3(long long a, long long b) {
	union Long x, y, r;
	u32 middle, other;

	x.all = a;
	y.all = b;
	r.part.low = Mul(x.part.low, y.part.low);
	r.part.high = Mul(x.part.low >> 16, y.part.low >> 16) + x.part.high * y.part.low + x.part.low * y.part.high;
	middle = Mul(x.part.low >> 16, y.part.low);
	other = Mul(x.part.low, y.part.low >> 16);
	middle += other;
	if(middle < other) r.part.high += 0x10000;
	r.part.high += middle >> 16;
	middle <<= 16;
	r.part.low += middle;
	if(r.part.low < middle) r.part.high++;
	return r.all;
}

long long __ashldi3(long long a, int n) {
	union Long x;

	x.all = a;
	if(n >= 32) {
		x.part.high = x.part.low << (n - 32);
		x.part.low = 0;
	} else if(n > 0) {
		x.part.high = (x.part.high << n) | (x.part.low >> (32 - n));
		x.part.low <<= n;
	}
	return x.all;
}

long long __lshrdi3(long long a, int n) {
	union Long x;

	x.all = a;
	if(n >= 32) {
		x.part.low = x.part.high >> (n - 32);
		x.part.high = 0;
	} else if(n > 0) {
		x.part.low = (x.part.low >> n) | (x.part.high << (32 - n));
		x.part.high >>= n;
	}
	return x.all;
}

long long __ashrdi3(long long a, int n) {
	union Long x;

	x.all = a;
	if(n >= 32) {
		x.part.low = (long)x.part.high >> (n - 32);
		x.part.high = (long)x.part.high >> 31;
	} else if(n > 0) {
		x.part.low = (x.part.low >> n) | (x.part.high << (32 - n));
		x.part.high = (long)x.part.high >> n;
	}
	return x.all;
}

#endif
