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

#if (JA_TARGETOS==JA_CLASSIC) || (JA_TARGETOS==JA_AMIGAOS4)
#include <proto/mathieeedoubbas.h>
#include <proto/mathieeedoubtrans.h>

extern struct MathIeeeDoubBasBase *MathIeeeDoubBasBase;
extern struct MathIeeeDoubTransBase *MathIeeeDoubTransBase;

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
	double val1 = ((double *)&frame->locals[0])[0];
	double val2 = ((double *)&frame->locals[2])[0];
	((double *)&frame->stack[frame->stackPointer])[0] = IEEEDPAtan(val1/val2);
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
	double val = ((double *)&frame->locals[0])[0];
	((double *)&frame->stack[frame->stackPointer])[0] = IEEEDPSqrt(val);
	frame->stackPointer += 2;
}

void JAmiga_java_lang_Math_pow (JNIEnv *env, struct MethodFrame *frame) {
	double val1 = ((double *)&frame->locals[0])[0];
	double val2 = ((double *)&frame->locals[2])[0];
	((double *)&frame->stack[frame->stackPointer])[0] = IEEEDPPow(val2, val1);
	frame->stackPointer += 2;
}

void JAmiga_java_lang_Math_IEEEremainder (JNIEnv *env, struct MethodFrame *frame) {
	double val1 = ((double *)&frame->locals[0])[0];
	double val2 = ((double *)&frame->locals[2])[0];

	// First, calculate the round int of val1/val2
	double quot = val1/val2;
	double ceil = IEEEDPCeil(quot);
	double floor= IEEEDPFloor(quot);
	if((ceil-quot) > (quot-floor))
		quot = floor;
	else
		quot = ceil;

	// Now calculate the remainder
	((double *)&frame->stack[frame->stackPointer])[0] = val1 - (val2 * quot);
	frame->stackPointer += 2;
}

void JAmiga_java_lang_Math_ceil (JNIEnv *env, struct MethodFrame *frame) {
	double val = ((double *)&frame->locals[0])[0];
	((double *)&frame->stack[frame->stackPointer])[0] = IEEEDPCeil(val);
	frame->stackPointer += 2;
}

void JAmiga_java_lang_Math_floor (JNIEnv *env, struct MethodFrame *frame) {
	double val = ((double *)&frame->locals[0])[0];
	((double *)&frame->stack[frame->stackPointer])[0] = IEEEDPFloor(val);
	frame->stackPointer += 2;
}

void JAmiga_java_lang_Math_rint (JNIEnv *env, struct MethodFrame *frame) {
	double val = ((double *)&frame->locals[0])[0];
	double ceil = IEEEDPCeil(val);
	double floor = IEEEDPFloor(val);
	if((ceil-val) > (val-floor))
		val = floor;
	else
		val = ceil;
	((double *)&frame->stack[frame->stackPointer])[0] = val;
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
