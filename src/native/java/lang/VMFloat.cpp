/*
 * File:    native/java/lang/VMFloat.cpp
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
 * Implementation of native methods in the VMFLoat class
 */

#include "native/java/lang/VMFloat.h"
#include "StringRepository.h"
#ifndef __AMIGA__
#include <math.h>
#endif

// Create a new instance of JVMFloat

JVMFloat::JVMFloat() : Java() {
	load("java/lang/VMFloat.class");

	ref_floatToIntBitsF = globalStringRepository->addString("floatToIntBits(F)I");
	ref_floatToRawIntBitsF = globalStringRepository->addString("floatToRawIntBits(F)I");
	ref_intBitsToFloatI = globalStringRepository->addString("intBitsToFloat(I)F");
}

// Remove JVMFloat from Memory

JVMFloat::~JVMFloat() {
	// Do nothing (yet)
}

// runMethod: Filter native method calls

unsigned long JVMFloat::runMethod(int methodNum, Frame *callerFrame) {
	if(!(status & JAVA_STATUS_INITIALIZED)) initialize();

	if(methodNum == ref_floatToIntBitsF) return j_floatToIntBitsF(callerFrame);
	if(methodNum == ref_floatToRawIntBitsF) return 0L;
	if(methodNum == ref_intBitsToFloatI) return 0L;
	return Java::runMethod(methodNum, callerFrame);
}

// j_floatToIntBits: transfer but with special handling for NaN

unsigned long JVMFloat::j_floatToIntBitsF(Frame *callerFrame) {
	unsigned long val = callerFrame->pop();

	float flVal = 0.0;
	unsigned long *flPtr = (unsigned long *)&flVal;
	flPtr[0] = val;

#ifdef __AMIGA__
	if((val & 0x7F800000L) == 0x7F800000L) {
		if((val & 0x007FFFFFL) != 0) {
			val = 0x7FC00000L;
		}
	}
#else
	if(isnan(flVal)) val = 0x7FC00000L;
#endif

	callerFrame->push(val);
	return 0L;
}
