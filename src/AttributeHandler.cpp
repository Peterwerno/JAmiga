/*
 * File:    AttributeHandler.cpp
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
 * Implements generic handling of attributes
 */

#include "AttributeHandler.h"
#include "Exceptions.h"

// Create a new instance of AttributeHandler

AttributeHandler::AttributeHandler(JavaStream *streamLoader, ConstPoolItem **iConstPool, int iConstPoolCount, unsigned long iLength, Java *iParent) : Base() {
    constPool = iConstPool;
    constPoolCount = iConstPoolCount;
    length = iLength;
    parent = iParent;
    dummyData = NULL;

    if(length) {
        dummyData = new unsigned char[length];

        if(!dummyData) {
            errorCode = ERR_OUT_OF_MEMORY;
            return;
        }

        for(unsigned long i=0; i<length; i++) {
            errorCode = streamLoader->getError();
            if(errorCode != 0) return;
            dummyData[i] = streamLoader->readByte();
        }
    }
}

// Remove AttributeHandler from memory

AttributeHandler::~AttributeHandler() {
    if(dummyData && (length > 0)) delete[] dummyData;
}

