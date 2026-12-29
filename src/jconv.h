/*
 * File:    src/jconv.h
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
 * long <-> double/float conversions (l2d, l2f, d2l, f2l) on the IEEE bits, and
 * the arithmetic of the interpreter: on 68k in jitmath.S, elsewhere in C.
 */

#ifndef JAMIGA_JCONV_H
#define JAMIGA_JCONV_H

signed long long JaD2L(double d);
signed long long JaF2L(float f);
double JaL2D(signed long long v);
float JaL2F(signed long long v);

double JaDAdd(double a, double b);
double JaDSub(double a, double b);
double JaDMul(double a, double b);
double JaDDiv(double a, double b);
double JaSqrt(double d);
float JaFAdd(float a, float b);
float JaFSub(float a, float b);
float JaFMul(float a, float b);
float JaFDiv(float a, float b);
signed long JaDCmp(double a, double b, signed long nan);	/* -1, 0, 1 or nan */
signed long JaFCmp(float a, float b, signed long nan);
signed long JaD2I(double d);
signed long JaF2I(float f);
double JaI2D(signed long i);
float JaI2F(signed long i);
double JaF2D(float f);
float JaD2F(double d);
void JaMathInit(long mul64);	/* 68k: nonzero = mulu.l and divu.l with 64 bits */

#endif
