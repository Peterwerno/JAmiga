/*
 * File:    NativeCodeAttribute.h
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

#ifndef NATIVECODEATTRIBUTE_H
#define NATIVECODEATTRIBUTE_H

#include "Java.h"
#include "CodeAttribute.h"
#include "AmigaSpec.h"

class NativeCodeAttribute : public CodeAttribute {
protected:
	int libraryID;
	int libraryMethodNum;
	int paramCount;

public:
	NativeCodeAttribute(int iLibraryID, int iLibraryMethodNum, int iParamCount, JavaStream *streamLoader, ConstPoolItem **iConstPool, int iConstPoolCount, unsigned long iLength, Java *iParent);
	virtual ~NativeCodeAttribute();
	
	virtual void disassembleCode();
	virtual unsigned long run(Frame *methodFrame);
};

#endif