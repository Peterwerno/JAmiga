/*
 * File:    NativeCodeAttribute.cpp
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

#include "NativeCodeAttribute.h"
#include "LibraryStack.h"
#include "AmigaSpec.h"

#include <stdio.h>

// Create a new instance of NativeCodeAttribute

NativeCodeAttribute::NativeCodeAttribute(int iLibraryID, int iLibraryMethodNum, int iParamCount, JavaStream *streamLoader, ConstPoolItem **iConstPool, int iConstPoolCount, unsigned long iLength, Java *iParent) : CodeAttribute(streamLoader, iConstPool, iConstPoolCount, iLength, iParent) {
	libraryID = iLibraryID;
	libraryMethodNum = iLibraryMethodNum;
	paramCount = iParamCount;
}

// Remove NativeCodeAttribute from Memory

NativeCodeAttribute::~NativeCodeAttribute() {
	// Do nothing (yet)
}

// disassembleCode: This should put out an error Message

void NativeCodeAttribute::disassembleCode() {
	Forbid();
	printf("    This method cannot be disassembled, it is a native method\n");
	Permit();
}

// run: run the native method

unsigned long NativeCodeAttribute::run(Frame *methodFrame) {
	// COME BACK !!!!
	return 0L;
}