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
 * Peter Werno
 * Alpenroderstr. 26
 * 65936 Frankfurt
 * Germany
 *
 * info -at- jamiga -dot- org
 */

/*
 * This file declares functions that can read a class file buffer in the
 * appropriate order.
 */

#ifndef JAMIGA_BUFREAD_H
#define JAMIGA_BUFREAD_H

#include "config.h"

unsigned char readByteFromClass(unsigned char **bufPtr);
unsigned short readWordFromClass(unsigned char **bufPtr);
unsigned long readLongFromClass(unsigned char **bufPtr);
unsigned long long readLongLongFromClass(unsigned char **bufPtr);

float readFloatFromClass(unsigned char **bufPtr);
double readDoubleFromClass(unsigned char **bufPtr);

#endif
