/*
 * File:    java-lang/java_lang_Math.c
 * Project: JAmiga
 *
 * Copyright (C) 2003-2004 Peter Werno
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
 * Implements the native methods of java.lang.Math
 */

#include "config.h"
#include "java_lang_Math.h"
#include "natives.h"
#include "jdouble.h"

#ifdef JA_AMIGA
#ifdef JA_NATIVE_PPC
/* The PowerPC calculates itself, the rest is in the C library */
#include <math.h>
#define IEEEDPSin(x) sin(x)
#define IEEEDPCos(x) cos(x)
#define IEEEDPTan(x) tan(x)
#define IEEEDPAsin(x) asin(x)
#define IEEEDPAcos(x) acos(x)
#define IEEEDPAtan(x) atan(x)
#define IEEEDPExp(x) exp(x)
#define IEEEDPLog(x) log(x)
#define IEEEDPPow(y, x) pow(x, y)
#else
#include <proto/mathieeedoubbas.h>
#include <proto/mathieeedoubtrans.h>

extern struct MathIeeeDoubBasBase *MathIeeeDoubBasBase;
extern struct MathIeeeDoubTransBase *MathIeeeDoubTransBase;
#endif

/*
 * Reduces x to r in [-pi/4, pi/4] with x = k * pi/2 + r and returns k mod 4.
 * The library sin/cos/tan are only called with small arguments, so a
 * library with a weak range reduction (e.g. AROS) still gives right results.
 * Plain C arithmetic here goes through the compiler's soft-float or FPU code.
 */
#define JA_PIO2_HI 1.57079632673412561417e+00
#define JA_PIO2_LO 6.07710050650619224932e-11
#define JA_TWO_OVER_PI 6.36619772367581382433e-01

static int ReduceAngle(double x, double *r) {
	double fk;
	long k;
	if((x != x) || (x > 1.0e9) || (x < -1.0e9)) {	// NaN, infinite or huge: leave to the library
		*r = x;
		return 0;
	}
	fk = x * JA_TWO_OVER_PI;
	k = (long)(fk < 0.0 ? fk - 0.5 : fk + 0.5);
	fk = (double)k;
	*r = (x - fk * JA_PIO2_HI) - fk * JA_PIO2_LO;
	return (int)(k & 3);
}

#define JA_PI 3.14159265358979323846

static int JaIsNaN(double x) { return x != x; }

/* atan2 with the quadrants and special cases of java.lang.Math (the
   library atan(y/x) alone gave atan2(1, -1) = -pi/4) */
static double JaAtan2(double y, double x) {
	if(JaIsNaN(x) || JaIsNaN(y)) return x + y;
	if(x == 0.0) {
		if(y > 0.0) return JA_PI / 2;
		if(y < 0.0) return -JA_PI / 2;
		/* y = +-0: atan2(+-0, +0) = +-0, atan2(+-0, -0) = +-pi */
		{
			union { double d; unsigned int w[2]; } ux, uy;
			ux.d = x; uy.d = y;
			if(ux.w[0] & 0x80000000) return (uy.w[0] & 0x80000000) ? -JA_PI : JA_PI;
			return y;
		}
	}
	if(x > 1.0e308 || x < -1.0e308) {	/* x infinite */
		int yinf = (y > 1.0e308 || y < -1.0e308);
		if(x > 0.0) return yinf ? (y > 0.0 ? JA_PI / 4 : -JA_PI / 4) : (y < 0.0 ? -0.0 : 0.0);
		if(yinf) return y > 0.0 ? 3 * JA_PI / 4 : -3 * JA_PI / 4;
		return (y < 0.0) ? -JA_PI : JA_PI;
	}
	if(y > 1.0e308 || y < -1.0e308) return y > 0.0 ? JA_PI / 2 : -JA_PI / 2;
	if(x > 0.0) return IEEEDPAtan(y / x);
	if(y >= 0.0) return IEEEDPAtan(y / x) + JA_PI;
	return IEEEDPAtan(y / x) - JA_PI;
}

/* pow: whole exponents by squaring (exact where the result is, e.g.
   pow(2, 10) = 1024; the AROS IEEEDPPow gave 1024.000000009925), other
   positive bases as exp(y * log(x)), special cases from the library */
static double JaPow(double x, double y) {
	union { double d; unsigned int w[2]; } fy;
	int finite = !JaIsNaN(x) && !JaIsNaN(y) && x < 1.0e308 && x > -1.0e308 && y < 1.0e308 && y > -1.0e308;
	if(y == 0.0) return 1.0;
	if(finite && x != 0.0) {
		fy.d = y;
		jd_rint(&fy.w[0], &fy.w[1]);
		if(fy.d == y && y <= 1024.0 && y >= -1024.0) {
			long n = (long)(y < 0.0 ? -y : y);
			double r = 1.0, b = x;
			while(n) {
				if(n & 1) r *= b;
				n >>= 1;
				if(n) b *= b;
			}
			return y < 0.0 ? 1.0 / r : r;
		}
		if(x > 0.0) return IEEEDPExp(y * IEEEDPLog(x));
	}
	return IEEEDPPow(y, x);
}

static double ReducedSin(double x) {
	double r;
	switch(ReduceAngle(x, &r)) {
		case 0: return IEEEDPSin(r);
		case 1: return IEEEDPCos(r);
		case 2: return -IEEEDPSin(r);
		default: return -IEEEDPCos(r);
	}
}

static double ReducedCos(double x) {
	double r;
	switch(ReduceAngle(x, &r)) {
		case 0: return IEEEDPCos(r);
		case 1: return -IEEEDPSin(r);
		case 2: return -IEEEDPCos(r);
		default: return IEEEDPSin(r);
	}
}

static double ReducedTan(double x) {
	double r;
	if(ReduceAngle(x, &r) & 1) return -1.0 / IEEEDPTan(r);
	return IEEEDPTan(r);
}

void JAmiga_java_lang_Math_sin (JNIEnv *env, struct MethodFrame *frame) {
	double val = ((double *)&frame->locals[0])[0];
	((double *)&frame->stack[frame->stackPointer])[0] = ReducedSin(val);
	frame->stackPointer += 2;
}

void JAmiga_java_lang_Math_cos (JNIEnv *env, struct MethodFrame *frame) {
	double val = ((double *)&frame->locals[0])[0];
	((double *)&frame->stack[frame->stackPointer])[0] = ReducedCos(val);
	frame->stackPointer += 2;
}

void JAmiga_java_lang_Math_tan (JNIEnv *env, struct MethodFrame *frame) {
	double val = ((double *)&frame->locals[0])[0];
	((double *)&frame->stack[frame->stackPointer])[0] = ReducedTan(val);
	frame->stackPointer += 2;
}

void JAmiga_java_lang_Math_asin (JNIEnv *env, struct MethodFrame *frame) {
	double val = ((double *)&frame->locals[0])[0];
	((double *)&frame->stack[frame->stackPointer])[0] = IEEEDPAsin(val);
	frame->stackPointer += 2;
}

void JAmiga_java_lang_Math_acos (JNIEnv *env, struct MethodFrame *frame) {
	double val = ((double *)&frame->locals[0])[0];
	((double *)&frame->stack[frame->stackPointer])[0] = IEEEDPAcos(val);
	frame->stackPointer += 2;
}

void JAmiga_java_lang_Math_atan (JNIEnv *env, struct MethodFrame *frame) {
	double val = ((double *)&frame->locals[0])[0];
	((double *)&frame->stack[frame->stackPointer])[0] = IEEEDPAtan(val);
	frame->stackPointer += 2;
}

void JAmiga_java_lang_Math_atan2 (JNIEnv *env, struct MethodFrame *frame) {
	double y = ((double *)&frame->locals[0])[0];
	double x = ((double *)&frame->locals[2])[0];
	((double *)&frame->stack[frame->stackPointer])[0] = JaAtan2(y, x);
	frame->stackPointer += 2;
}

void JAmiga_java_lang_Math_exp (JNIEnv *env, struct MethodFrame *frame) {
	double val = ((double *)&frame->locals[0])[0];
	((double *)&frame->stack[frame->stackPointer])[0] = IEEEDPExp(val);
	frame->stackPointer += 2;
}

void JAmiga_java_lang_Math_log (JNIEnv *env, struct MethodFrame *frame) {
	double val = ((double *)&frame->locals[0])[0];
	((double *)&frame->stack[frame->stackPointer])[0] = IEEEDPLog(val);
	frame->stackPointer += 2;
}

void JAmiga_java_lang_Math_sqrt (JNIEnv *env, struct MethodFrame *frame) {
	union { double d; unsigned int w[2]; } v;
	v.d = ((double *)&frame->locals[0])[0];
	jd_sqrt(&v.w[0], &v.w[1]);	/* exact; IEEEDPSqrt of AROS was 1 ulp off */
	((double *)&frame->stack[frame->stackPointer])[0] = v.d;
	frame->stackPointer += 2;
}

void JAmiga_java_lang_Math_pow (JNIEnv *env, struct MethodFrame *frame) {
	double val1 = ((double *)&frame->locals[0])[0];
	double val2 = ((double *)&frame->locals[2])[0];
	((double *)&frame->stack[frame->stackPointer])[0] = JaPow(val1, val2);
	frame->stackPointer += 2;
}

void JAmiga_java_lang_Math_IEEEremainder (JNIEnv *env, struct MethodFrame *frame) {
	double val1 = ((double *)&frame->locals[0])[0];
	double val2 = ((double *)&frame->locals[2])[0];
	union { double d; unsigned int w[2]; } q;

	// x - y * rint(x / y) (not exact for big quotients)
	q.d = val1 / val2;
	jd_rint(&q.w[0], &q.w[1]);
	((double *)&frame->stack[frame->stackPointer])[0] = val1 - (val2 * q.d);
	frame->stackPointer += 2;
}

void JAmiga_java_lang_Math_ceil (JNIEnv *env, struct MethodFrame *frame) {
	union { double d; unsigned int w[2]; } v;
	v.d = ((double *)&frame->locals[0])[0];
	jd_ceil(&v.w[0], &v.w[1]);
	((double *)&frame->stack[frame->stackPointer])[0] = v.d;
	frame->stackPointer += 2;
}

void JAmiga_java_lang_Math_floor (JNIEnv *env, struct MethodFrame *frame) {
	union { double d; unsigned int w[2]; } v;
	v.d = ((double *)&frame->locals[0])[0];
	jd_floor(&v.w[0], &v.w[1]);
	((double *)&frame->stack[frame->stackPointer])[0] = v.d;
	frame->stackPointer += 2;
}

void JAmiga_java_lang_Math_rint (JNIEnv *env, struct MethodFrame *frame) {
	union { double d; unsigned int w[2]; } v;
	v.d = ((double *)&frame->locals[0])[0];
	jd_rint(&v.w[0], &v.w[1]);
	((double *)&frame->stack[frame->stackPointer])[0] = v.d;
	frame->stackPointer += 2;
}
#else

#include <math.h>

void JAmiga_java_lang_Math_sin (JNIEnv *env, struct MethodFrame *frame) {
	double val = ((double *)&frame->locals[0])[0];
	((double *)&frame->stack[frame->stackPointer])[0] = sin(val);
	frame->stackPointer += 2;
}

void JAmiga_java_lang_Math_cos (JNIEnv *env, struct MethodFrame *frame) {
	double val = ((double *)&frame->locals[0])[0];
	((double *)&frame->stack[frame->stackPointer])[0] = cos(val);
	frame->stackPointer += 2;
}

void JAmiga_java_lang_Math_tan (JNIEnv *env, struct MethodFrame *frame) {
	double val = ((double *)&frame->locals[0])[0];
	((double *)&frame->stack[frame->stackPointer])[0] = tan(val);
	frame->stackPointer += 2;
}

void JAmiga_java_lang_Math_asin (JNIEnv *env, struct MethodFrame *frame) {
	double val = ((double *)&frame->locals[0])[0];
	((double *)&frame->stack[frame->stackPointer])[0] = asin(val);
	frame->stackPointer += 2;
}

void JAmiga_java_lang_Math_acos (JNIEnv *env, struct MethodFrame *frame) {
	double val = ((double *)&frame->locals[0])[0];
	((double *)&frame->stack[frame->stackPointer])[0] = acos(val);
	frame->stackPointer += 2;
}

void JAmiga_java_lang_Math_atan (JNIEnv *env, struct MethodFrame *frame) {
	double val = ((double *)&frame->locals[0])[0];
	((double *)&frame->stack[frame->stackPointer])[0] = atan(val);
	frame->stackPointer += 2;
}

void JAmiga_java_lang_Math_atan2 (JNIEnv *env, struct MethodFrame *frame) {
	double val1 = ((double *)&frame->locals[0])[0];
	double val2 = ((double *)&frame->locals[2])[0];
	((double *)&frame->stack[frame->stackPointer])[0] = atan2(val1, val2);
	frame->stackPointer += 2;
}

void JAmiga_java_lang_Math_exp (JNIEnv *env, struct MethodFrame *frame) {
	double val = ((double *)&frame->locals[0])[0];
	((double *)&frame->stack[frame->stackPointer])[0] = exp(val);
	frame->stackPointer += 2;
}

void JAmiga_java_lang_Math_log (JNIEnv *env, struct MethodFrame *frame) {
	double val = ((double *)&frame->locals[0])[0];
	((double *)&frame->stack[frame->stackPointer])[0] = log(val);
	frame->stackPointer += 2;
}

void JAmiga_java_lang_Math_sqrt (JNIEnv *env, struct MethodFrame *frame) {
	double val = ((double *)&frame->locals[0])[0];
	((double *)&frame->stack[frame->stackPointer])[0] = sqrt(val);
	frame->stackPointer += 2;
}

void JAmiga_java_lang_Math_pow (JNIEnv *env, struct MethodFrame *frame) {
	double val1 = ((double *)&frame->locals[0])[0];
	double val2 = ((double *)&frame->locals[2])[0];
	((double *)&frame->stack[frame->stackPointer])[0] = pow(val2, val1);
	frame->stackPointer += 2;
}

void JAmiga_java_lang_Math_IEEEremainder (JNIEnv *env, struct MethodFrame *frame) {
	double val1 = ((double *)&frame->locals[0])[0];
	double val2 = ((double *)&frame->locals[2])[0];

	// First, calculate the round int of val1/val2
	double quot = val1/val2;
	double cl = ceil(quot);
	double fl= floor(quot);
	if((cl-quot) > (quot-fl))
		quot = fl;
	else
		quot = cl;

	// Now calculate the remainder
	((double *)&frame->stack[frame->stackPointer])[0] = val1 - (val2 * quot);
	frame->stackPointer += 2;
}

void JAmiga_java_lang_Math_ceil (JNIEnv *env, struct MethodFrame *frame) {
	double val = ((double *)&frame->locals[0])[0];
	((double *)&frame->stack[frame->stackPointer])[0] = ceil(val);
	frame->stackPointer += 2;
}

void JAmiga_java_lang_Math_floor (JNIEnv *env, struct MethodFrame *frame) {
	double val = ((double *)&frame->locals[0])[0];
	((double *)&frame->stack[frame->stackPointer])[0] = floor(val);
	frame->stackPointer += 2;
}

void JAmiga_java_lang_Math_rint (JNIEnv *env, struct MethodFrame *frame) {
	double val = ((double *)&frame->locals[0])[0];
	double cl = ceil(val);
	double fl = floor(val);
	if((cl-val) > (val-fl))
		val = fl;
	else
		val = cl;
	((double *)&frame->stack[frame->stackPointer])[0] = val;
	frame->stackPointer += 2;
}

#endif
