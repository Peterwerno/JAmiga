/*
 * File:    native/java/lang/VMDouble.cpp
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
 * implementation of the VMDouble class
 */

#include <math.h>

#include "native/java/lang/VMDouble.h"
#include "StringRepository.h"

// Create a new instance of JVMDouble

JVMDouble::JVMDouble() : Java() {
	load("java/lang/VMDouble.class");

	ref_doubleToLongBitsD = globalStringRepository->addString("doubleToLongBits(D)J");
	ref_doubleToRawLongBitsD = globalStringRepository->addString("doubleToRawLongBits(D)J");
	ref_longBitsToDoubleJ = globalStringRepository->addString("longBitsToDouble(J)D");
}

// Removes JVMDouble from Memory

JVMDouble::~JVMDouble() {
	// Do nothing (yet)
}

// runMethod: Filter native method calls

unsigned long JVMDouble::runMethod(int methodNum, Frame *callerFrame) {
	if(!(status & JAVA_STATUS_INITIALIZED)) initialize();

	if(methodNum == ref_doubleToLongBitsD) return j_doubleToLongBitsD(callerFrame);
	if(methodNum == ref_doubleToRawLongBitsD) return 0L;
	if(methodNum == ref_longBitsToDoubleJ) return 0L;
	return Java::runMethod(methodNum, callerFrame);
}

// j_doubleToLongBits: convert all NaNs to the "JAVA" NaN first!

unsigned long JVMDouble::j_doubleToLongBitsD(Frame *callerFrame) {
	unsigned long loPart = callerFrame->pop();
	unsigned long hiPart = callerFrame->pop();

	double dbVal = 0.0;
	unsigned long *dbPtr = (unsigned long *)&dbVal;
	dbPtr[0] = hiPart;
	dbPtr[1] = loPart;

#ifdef __AMIGA__
	if((hiPart & 0x7FF00000L) == 0x7FF00000L) {
		// Now Floating part must be a "non-zero":
		if((loPart != 0) || ((hiPart & 0x000FFFFFL) != 0L)) {
			hiPart = 0x7FF80000L;
			loPart = 0x00000000L;
		}
	}
#else
	if(isnan(dbVal)) {
		hiPart = 0x7FF80000L;
		loPart = 0x00000000L;
	}
#endif

	callerFrame->push(hiPart);
	callerFrame->push(loPart);
	return 0L;
}