/*
 * File:    java-lang/java_lang_Math.c
 * Project: JAmiga
 *
 * Copyright (C) 2003-2004 Peter Werno
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program; if not, write to the Free Software
 * Foundation, Inc., 59 Temple Place, Suite 330, Boston, MA  02111-1307  USA
 *
 * Peter Werno
 * Alpenroderstr. 26
 * 65936 Frankfurt
 * Germany
 *
 * info -at- jamiga -dot- org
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

void JAmiga_java_lang_Math_sin (JNIEnv *env, struct MethodFrame *frame) {
	double val = ((double *)&frame->locals[0])[0];
	((double *)&frame->stack[frame->stackPointer])[0] = IEEEDPSin(val);
	frame->stackPointer += 2;
}

void JAmiga_java_lang_Math_cos (JNIEnv *env, struct MethodFrame *frame) {
	double val = ((double *)&frame->locals[0])[0];
	((double *)&frame->stack[frame->stackPointer])[0] = IEEEDPCos(val);
	frame->stackPointer += 2;
}

void JAmiga_java_lang_Math_tan (JNIEnv *env, struct MethodFrame *frame) {
	double val = ((double *)&frame->locals[0])[0];
	((double *)&frame->stack[frame->stackPointer])[0] = IEEEDPTan(val);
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
