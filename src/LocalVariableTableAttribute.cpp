/*
 * File:    LocalVariableTableAttribute.cpp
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
 * handles the "LocalVariableTable" Attribute
 */

#include "LocalVariableTableAttribute.h"
#include "Exceptions.h"

// Create a new instance of LocalVariableTableAttribute

LocalVariableTableAttribute::LocalVariableTableAttribute(JavaStream *streamLoader, ConstPoolItem **iConstPool, int iConstPoolCount, unsigned long iLength, Java *iParent) : AttributeHandler (streamLoader, iConstPool, iConstPoolCount, 0L, iParent) {
    localVariableTableLength = 0;
    localVariableTable = NULL;

    if(iLength >= 2L) {
        errorCode = streamLoader->getError();
        if(errorCode != 0) return;
        localVariableTableLength = streamLoader->readWord();
        iLength -= 2L;
    }

    if(iLength >= (10L * (unsigned long)localVariableTableLength)) {
        localVariableTable = new local_variable_info[localVariableTableLength];
        if(!localVariableTable) {
            errorCode = ERR_OUT_OF_MEMORY;
            return;
        }

        for(int i=0; i<localVariableTableLength; i++) {
            errorCode = streamLoader->getError();
            if(errorCode != 0) return;
            localVariableTable[i].startPC = streamLoader->readWord();

            errorCode = streamLoader->getError();
            if(errorCode != 0) return;
            localVariableTable[i].length = streamLoader->readWord();

            errorCode = streamLoader->getError();
            if(errorCode != 0) return;
            localVariableTable[i].nameIndex = streamLoader->readWord();

            errorCode = streamLoader->getError();
            if(errorCode != 0) return;
            localVariableTable[i].descriptorIndex = streamLoader->readWord();

            errorCode = streamLoader->getError();
            if(errorCode != 0) return;
            localVariableTable[i].index = streamLoader->readWord();

            iLength -= 10L;
        }
    }

    if(iLength >= 0L) {
        for(unsigned long count=0; count<iLength; count++) {
            errorCode = streamLoader->getError();
            if(errorCode != 0) return;
            streamLoader->readByte();
        }
    }
}

// Remove LocalVariableTableAttribute from memory

LocalVariableTableAttribute::~LocalVariableTableAttribute() {
    if(localVariableTable) delete[] localVariableTable;
}
