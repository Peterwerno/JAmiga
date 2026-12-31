/*
 * File:    ci/fpmath.c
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
 *
 * Tests m68k/jitmath.S: the same program for the Amiga, where it calls those
 * routines, and for the build host, where the compiler's arithmetic does the
 * work. Both have to print the same.
 *
 * fpmath [rounds]            one line with a check sum for each operation
 * fpmath <rounds> <op>       every result of one operation, to find a difference
 */

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef unsigned int u32;
typedef union { double d; u32 w[2]; } D;
typedef union { float f; u32 w; } F;

#ifdef __mc68000__
#define HI 0
double JaDAdd(double, double), JaDSub(double, double), JaDMul(double, double), JaDDiv(double, double);
float JaFAdd(float, float), JaFSub(float, float), JaFMul(float, float), JaFDiv(float, float);
double JaI2D(int), JaF2D(float), JaSqrt(double);
float JaI2F(int), JaD2F(double);
int JaD2I(double), JaF2I(float), JaDCmp(double, double, int), JaFCmp(float, float, int);
void JaMathInit(long);
#else
#define HI 1
static double JaDAdd(double a, double b) { return a + b; }
static double JaDSub(double a, double b) { return a - b; }
static double JaDMul(double a, double b) { return a * b; }
static double JaDDiv(double a, double b) { return a / b; }
static float JaFAdd(float a, float b) { return a + b; }
static float JaFSub(float a, float b) { return a - b; }
static float JaFMul(float a, float b) { return a * b; }
static float JaFDiv(float a, float b) { return a / b; }
static double JaSqrt(double a) { return sqrt(a); }
static double JaI2D(int a) { return a; }
static float JaI2F(int a) { return a; }
static double JaF2D(float a) { return a; }
static float JaD2F(double a) { return a; }
static int JaD2I(double a) {
	return a != a ? 0 : a >= 2147483647.0 ? 0x7fffffff : a <= -2147483648.0 ? (int)0x80000000 : (int)a;
}
static int JaF2I(float a) { return JaD2I(a); }
static int JaDCmp(double a, double b, int nan) { return a < b ? -1 : a > b ? 1 : a == b ? 0 : nan; }
static int JaFCmp(float a, float b, int nan) { return a < b ? -1 : a > b ? 1 : a == b ? 0 : nan; }
static void JaMathInit(long mul64) { (void)mul64; }
#endif

static u32 seed = 1;

static u32 rnd(void) {
	seed ^= seed << 13;
	seed ^= seed >> 17;
	seed ^= seed << 5;
	return seed;
}

/* Bits with long rows of 0 and 1, for carries and for results halfway
   between two numbers */
static u32 bits(void) {
	u32 r = rnd();
	switch(rnd() & 7) {
		case 0: return 0;
		case 1: return 0xffffffff;
		case 2: return (u32)1 << (r & 31);
		case 3: return 0xffffffff << (r & 31);
		case 4: return 0xffffffff >> (r & 31);
		default: return r;
	}
}

static u32 lastExp;

static D rndD(int near) {
	D d;
	u32 e = rnd();
	switch(e & 15) {
		case 0: e = 0; break;				/* 0, subnormal */
		case 1: e = 0x7ff; break;
		case 2: e = (e >> 4) & 3; break;
		case 3: e = 0x7fe - ((e >> 4) & 3); break;
		case 4: case 5: e = (e >> 4) & 0x7ff; break;
		default: e = 1023 - 70 + ((e >> 4) % 140); break;
	}
	if(near && (rnd() & 1)) e = (lastExp + (rnd() & 3)) & 0x7ff;
	lastExp = e;
	d.w[HI] = (rnd() & 0x80000000) | (e << 20) | (bits() & 0xfffff);
	d.w[1 - HI] = bits();
	return d;
}

static F rndF(int near) {
	F f;
	u32 e = rnd();
	switch(e & 15) {
		case 0: e = 0; break;
		case 1: e = 0xff; break;
		case 2: e = (e >> 4) & 3; break;
		case 3: e = 0xfe - ((e >> 4) & 3); break;
		case 4: case 5: e = (e >> 4) & 0xff; break;
		default: e = 127 - 34 + ((e >> 4) % 68); break;
	}
	if(near && (rnd() & 1)) e = (lastExp + (rnd() & 3)) & 0xff;
	lastExp = e;
	f.w = (rnd() & 0x80000000) | (e << 23) | (bits() & 0x7fffff);
	return f;
}

static u32 sum;
static int show;

static void out(u32 v) {
	sum = ((sum << 5) | (sum >> 27)) ^ v;
	if(show) printf(" %08x", v);
}

static void outD(D d) {
	if(d.d != d.d) { d.w[HI] = 0x7ff80000; d.w[1 - HI] = 0; }
	out(d.w[HI]);
	out(d.w[1 - HI]);
}

static void outF(F f) {
	if(f.f != f.f) f.w = 0x7fc00000;
	out(f.w);
}

static const char *names[] = { "dadd", "dsub", "dmul", "ddiv", "fadd", "fsub", "fmul", "fdiv",
	"dcmp", "fcmp", "i2d", "i2f", "f2d", "d2f", "d2i", "f2i", "sqrt" };

static void test(int op, long rounds) {
	D a, b, r;
	F x, y, z;
	int i;

	seed = 12345 + op;
	sum = 0;
	while(rounds-- > 0) {
		a = rndD(0);
		b = rndD(op < 2 || op == 8);
		x = rndF(0);
		y = rndF(op == 4 || op == 5 || op == 9);
		i = (int)bits() >> (rnd() & 31);
		if(op == 8 && !(rnd() & 3)) b.w[HI] = a.w[HI];
		if(op == 9 && !(rnd() & 7)) y = x;
		if(show) {
			if(op < 4 || op == 8) printf("%08x %08x, %08x %08x:", a.w[HI], a.w[1 - HI], b.w[HI], b.w[1 - HI]);
			else if(op < 10) printf("%08x, %08x:", x.w, y.w);
			else if(op < 12) printf("%08x:", (u32)i);
			else if(op == 12 || op == 15) printf("%08x:", x.w);
			else printf("%08x %08x:", a.w[HI], a.w[1 - HI]);
		}
		switch(op) {
			case 0: r.d = JaDAdd(a.d, b.d); outD(r); break;
			case 1: r.d = JaDSub(a.d, b.d); outD(r); break;
			case 2: r.d = JaDMul(a.d, b.d); outD(r); break;
			case 3: r.d = JaDDiv(a.d, b.d); outD(r); break;
			case 4: z.f = JaFAdd(x.f, y.f); outF(z); break;
			case 5: z.f = JaFSub(x.f, y.f); outF(z); break;
			case 6: z.f = JaFMul(x.f, y.f); outF(z); break;
			case 7: z.f = JaFDiv(x.f, y.f); outF(z); break;
			case 8: out((u32)JaDCmp(a.d, b.d, -1)); out((u32)JaDCmp(a.d, b.d, 1)); break;
			case 9: out((u32)JaFCmp(x.f, y.f, -1)); out((u32)JaFCmp(x.f, y.f, 1)); break;
			case 10: r.d = JaI2D(i); outD(r); break;
			case 11: z.f = JaI2F(i); outF(z); break;
			case 12: r.d = JaF2D(x.f); outD(r); break;
			case 13: z.f = JaD2F(a.d); outF(z); break;
			case 14: out((u32)JaD2I(a.d)); break;
			case 15: out((u32)JaF2I(x.f)); break;
			case 16: r.d = JaSqrt(a.d); outD(r); break;
		}
		if(show) printf("\n");
	}
	if(!show) printf("%s %08x\n", names[op], sum);
}

int main(int argc, char **argv) {
	long rounds = argc > 1 ? atol(argv[1]) : 20000;
	const char *mul64 = getenv("MUL64");
	int op;

	JaMathInit(mul64 && *mul64 == '1');
	for(op = 0; op < 17; op++) {
		if(argc > 2 && strcmp(argv[2], names[op])) continue;
		show = argc > 2;
		test(op, rounds);
	}
	return 0;
}
