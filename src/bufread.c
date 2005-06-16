/*
 * File:    srclib/bufread.c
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
 * This file contains the implementation of various methods that read
 * data from a class file
 */

#include "config.h"
#include "bufread.h"

/**
 * This method reads a single byte from the class file
 *
 * @param a pointer to the buffer pointer (unsigned char **)
 * @return the byte
 */
unsigned char readByteFromClass(unsigned char **bufPtr) {
	return *((*bufPtr)++);
}

/**
 * This method reads a word (2 bytes/16bit) from the class file
 *
 * @param bufPtr (unsigned char **)a pointer to the pointer to the buffer
 * @return the word (unsigned short)
 */
unsigned short readWordFromClass(unsigned char **bufPtr) {
	return (((unsigned short)readByteFromClass(bufPtr)) << 8) | (unsigned short)readByteFromClass(bufPtr);
}

/**
 * This method reads an integer (4 bytes/32 bit) from the class file
 *
 * @param bufPtr (unsigned char **) a pointer to the pointer to the buffer
 * @return the integer (unsigned long)
 */
unsigned long readLongFromClass(unsigned char **bufPtr) {
	return (((unsigned long)readWordFromClass(bufPtr)) << 16) | (unsigned long)readWordFromClass(bufPtr);
}

/**
 * This method reads a java long (8 bytes/64 bit) from the class file
 *
 * @param bufPtr (unsigned char **) a pointer to the pointer to the buffer
 * @return the long value (unsigned long long)
 */
unsigned long long readLongLongFromClass(unsigned char **bufPtr) {
	return (((unsigned long long)readLongFromClass(bufPtr)) << 32) | (unsigned long long)readLongFromClass(bufPtr);
}

/**
 * This method reads a float value (4 bytes/32 bit) from the class file
 *
 * @param butPtr (unsigned char **) a pointer to the pointer to the buffer
 * @return the float value
 */
float readFloatFromClass(unsigned char **bufPtr) {
	float retVal = 0.0;
	unsigned long *flPtr = (unsigned long *)&retVal;
	*flPtr = readLongFromClass(bufPtr);

	return retVal;
}

/**
 * This method reads a double value (8 bytes/64 bit) from the class file
 *
 * @param bufPtr (unsigned char **) a pointer to the pointer to the buffer
 * @return the double value
 */
double readDoubleFromClass(unsigned char **bufPtr) {
	double retVal = 0.0;
	unsigned long long *dbPtr = (unsigned long long *)&retVal;
	*dbPtr = readLongLongFromClass(bufPtr);

	return retVal;
}



