/*
 * File:    ExceptionsAttribute.cpp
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
 * Implements the handler for an "Exceptions" Attribute
 */

#include "ExceptionsAttribute.h"
#include "Exceptions.h"

// Create a new instance of ExceptionsAttribute

ExceptionsAttribute::ExceptionsAttribute(JavaStream *streamLoader, ConstPoolItem **iConstPool, int iConstPoolCount, unsigned long iLength, Java *iParent) : AttributeHandler(streamLoader, iConstPool, iConstPoolCount, 0L, iParent) {
    unsigned long len = iLength;
    numberOfExceptions = 0;
    exceptionIndexTable = NULL;

    if(len >= 2L) {
        errorCode = streamLoader->getError();
        if(errorCode != 0) return;
        numberOfExceptions = streamLoader->readWord();
        len -=2;
    }

    if(len >= (2L * (unsigned long)numberOfExceptions)) {
        exceptionIndexTable = new unsigned short[numberOfExceptions];
        if(!exceptionIndexTable) {
            errorCode = ERR_OUT_OF_MEMORY;
            return;
        }

        for(int i=0; i<numberOfExceptions; i++) {
            errorCode = streamLoader->getError();
            if(errorCode != 0) return;
            exceptionIndexTable[i] = streamLoader->readWord();
            len -= 2;
        }
    }

    if(len > 0L) {
        // remove all other extra bytes...
        for(unsigned long i=0L; i<len; i++) {
            errorCode = streamLoader->getError();
            if(errorCode != 0) return;
            streamLoader->readByte();
        }
    }
}

// Remove ExceptionsAttribute from memory

ExceptionsAttribute::~ExceptionsAttribute() {
    if(exceptionIndexTable) delete[] exceptionIndexTable;
}

