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
 * long <-> double/float conversions (l2d, l2f, d2l, f2l) on the IEEE bits.
 */

#ifndef JAMIGA_JCONV_H
#define JAMIGA_JCONV_H

signed long long JaD2L(double d);
signed long long JaF2L(float f);
signed long JaD2I(double d);
signed long JaF2I(float f);
double JaL2D(signed long long v);
double JaDMul(double a, double b);
float JaFMul(float a, float b);
float JaL2F(signed long long v);

#endif
