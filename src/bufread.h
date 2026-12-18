/*
 * File:    srclib/bufread.h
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
 * This file declares functions that can read a class file buffer in the
 * appropriate order.
 */

#ifndef JAMIGA_BUFREAD_H
#define JAMIGA_BUFREAD_H

#include "config.h"

/*
 * Inline: loading a class calls these for every item of the class file,
 * and on a 68000 the function calls cost more than the reads. Each byte
 * is read in its own statement, so the order is defined.
 */
static __inline__ unsigned char readByteFromClass(unsigned char **bufPtr) {
	return *((*bufPtr)++);
}

static __inline__ unsigned short readWordFromClass(unsigned char **bufPtr) {
	unsigned char *p = *bufPtr;
	*bufPtr = p + 2;
	return (unsigned short)((p[0] << 8) | p[1]);
}

static __inline__ unsigned long readLongFromClass(unsigned char **bufPtr) {
	unsigned char *p = *bufPtr;
	*bufPtr = p + 4;
	return ((unsigned long)p[0] << 24) | ((unsigned long)p[1] << 16) | ((unsigned long)p[2] << 8) | (unsigned long)p[3];
}

static __inline__ unsigned long long readLongLongFromClass(unsigned char **bufPtr) {
	unsigned long long hi = readLongFromClass(bufPtr);
	unsigned long long lo = readLongFromClass(bufPtr);
	return (hi << 32) | lo;
}

static __inline__ float readFloatFromClass(unsigned char **bufPtr) {
	union { unsigned long l; float f; } u;
	u.l = readLongFromClass(bufPtr);
	return u.f;
}

static __inline__ double readDoubleFromClass(unsigned char **bufPtr) {
	union { unsigned long long l; double d; } u;
	u.l = readLongLongFromClass(bufPtr);
	return u.d;
}

#endif
