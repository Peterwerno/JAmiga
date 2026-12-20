/*
 * File:    java-lang/jdouble.h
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
 * Double <-> text with integer arithmetic only, see jdouble.c.
 */

#ifndef JDOUBLE_H
#define JDOUBLE_H

/* Writes Double.toString() (isFloat: Float.toString() of the float held
 * exactly in the double) of the IEEE double hi:lo into buf (32 bytes).
 * Returns the length. */
int jd_tostring(unsigned int hi, unsigned int lo, int isFloat, char *buf);

/* Parses the Java syntax of Double.parseDouble() (no hex floats).
 * Returns 0 and the IEEE bits in *hi, *lo, or -1 for a malformed string. */
int jd_parse(const char *str, unsigned int *hi, unsigned int *lo);

/* Math.floor, ceil, rint and sqrt, exact, on the IEEE bits in place */
void jd_floor(unsigned int *hi, unsigned int *lo);
void jd_ceil(unsigned int *hi, unsigned int *lo);
void jd_rint(unsigned int *hi, unsigned int *lo);
void jd_sqrt(unsigned int *hi, unsigned int *lo);

#endif
