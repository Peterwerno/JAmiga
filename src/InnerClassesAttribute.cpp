/*
 * File:    InnerClassesAttribute.cpp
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
 * This class handles the "InnerClasses" Attribute
 */

#include "InnerClassesAttribute.h"
#include "Exceptions.h"

// Create a new instance of InnerClassesAttribute

InnerClassesAttribute::InnerClassesAttribute(JavaStream *streamLoader, ConstPoolItem **iConstPool, int iConstPoolCount, unsigned long iLength, Java *iParent) : AttributeHandler(streamLoader, iConstPool, iConstPoolCount, 0L, iParent) {
    numberOfClasses = 0;
    classes = NULL;

    if(iLength >= 2L) {
        errorCode = streamLoader->getError();
        if(errorCode != 0) return;
        numberOfClasses = streamLoader->readWord();
        iLength -= 2L;
    }

    if(iLength >= (8L * (unsigned long)numberOfClasses)) {
        classes = new struct inner_class_info[numberOfClasses];
        if(!classes) {
            errorCode = ERR_OUT_OF_MEMORY;
            return;
        }
        for(int i=0; i<numberOfClasses; i++) {
            errorCode = streamLoader->getError();
            if(errorCode != 0) return;
            classes[i].innerClassInfoIndex = streamLoader->readWord();
            errorCode = streamLoader->getError();
            if(errorCode != 0) return;
            classes[i].outerClassInfoIndex = streamLoader->readWord();
            errorCode = streamLoader->getError();
            if(errorCode != 0) return;
            classes[i].innerNameIndex = streamLoader->readWord();
            errorCode = streamLoader->getError();
            if(errorCode != 0) return;
            classes[i].innerClassAccessFlags = streamLoader->readWord();
        }
    }
}

// Remove InnerClassesAttribute from memory

InnerClassesAttribute::~InnerClassesAttribute() {
    if(classes) delete[] classes;
}

