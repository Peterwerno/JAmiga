/*
 * File:    FieldInfo.cpp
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
 * This class represents a field as it appears in a Java-Class-File
 */

#include "FieldInfo.h"
#include "Exceptions.h"
#include "StringRepository.h"

// Create a new instance of FieldInfo

FieldInfo::FieldInfo(JavaStream *streamLoader, ConstPoolItem **iConstPool, int iConstPoolCount, Java *iParent) : Base() {
    constPool = iConstPool;
    constPoolCount = iConstPoolCount;
    parent = iParent;
    accessFlags = nameIndex = descriptorIndex = attributesCount = 0;
    attributes = NULL;
    specifierID = 0;

    // start reading:

    errorCode = streamLoader->getError();
    if(errorCode != 0) return;
    accessFlags = streamLoader->readWord();

    errorCode = streamLoader->getError();
    if(errorCode != 0) return;
    nameIndex = streamLoader->readWord();

    errorCode = streamLoader->getError();
    if(errorCode != 0) return;
    descriptorIndex = streamLoader->readWord();

    errorCode = streamLoader->getError();
    if(errorCode != 0) return;
    attributesCount = streamLoader->readWord();

    if(attributesCount > 0) {
        attributes = new AttributeInfo *[attributesCount];
        if(!attributes) {
            errorCode = ERR_OUT_OF_MEMORY;
            return;
        }

        int i;

        for(i=0; i<attributesCount; attributes[i++]=NULL);
        for(i=0; i<attributesCount; i++) {
            attributes[i] = new AttributeInfo(streamLoader, constPool, constPoolCount, parent);
            if(!attributes[i]) {
                errorCode = ERR_OUT_OF_MEMORY;
                return;
            }
            else {
                errorCode = attributes[i]->getError();
                if(errorCode != 0) return;
            }
        }
    }
}

// Remove FieldInfo from memory

FieldInfo::~FieldInfo() {
    if(attributes) {
        for(int i=0; i<attributesCount; i++)
            if(attributes[i]) delete attributes[i];
        delete[] attributes;
    }
}

// isPublic: returns true, if this field is flagged "public"

int FieldInfo::isPublic() {
    return (accessFlags & JAVA_FLAG_PUBLIC)?1:0;
}

// isPrivate: returns true, if this field is flagged "private"

int FieldInfo::isPrivate() {
    return (accessFlags & JAVA_FLAG_PRIVATE)?1:0;
}

// isProtected: returns true, if this field is flagged "protected"

int FieldInfo::isProtected() {
    return (accessFlags & JAVA_FLAG_PROTECTED)?1:0;
}

// isStatic: returns true, if this field is flagged "static"

int FieldInfo::isStatic() {
    return (accessFlags & JAVA_FLAG_STATIC)?1:0;
}

// isFinal: returns true, if this field is flagged "final"

int FieldInfo::isFinal() {
    return (accessFlags & JAVA_FLAG_FINAL)?1:0;
}

// isVolatile: returns true, if this field is flagged "volatile"

int FieldInfo::isVolatile() {
    return (accessFlags & JAVA_FLAG_VOLATILE)?1:0;
}

// isTransient: returns true, if this field is flagged "transient"

int FieldInfo::isTransient() {
    return (accessFlags & JAVA_FLAG_TRANSIENT)?1:0;
}

// getAccessFlags: returns the flags as int

int FieldInfo::getAccessFlags() {
	return accessFlags;
}

// registerName: registers the field-name with the string repository

void FieldInfo::registerName() {
    if(!specifierID)
        specifierID = globalStringRepository->addString(getName());
}

// getName: returns the name of the field

char *FieldInfo::getName() {
    if(constPool[nameIndex]->isUtf8()) return constPool[nameIndex]->getCString();
    return NULL;
}

// getDescriptor: returns the descriptor of the field

char *FieldInfo::getDescriptor() {
    if(constPool[descriptorIndex]->isUtf8()) return constPool[descriptorIndex]->getCString();
    return NULL;
}

// getFieldNum: returns the numeric identifier for the field-name

int FieldInfo::getFieldNum() {
    return specifierID;
}

// getNameIndex: returns the index-entry that contains the name

unsigned short FieldInfo::getNameIndex() {
    return nameIndex;
}

// getDescriptorIndex: returns the index-entry that contains the descriptor

unsigned short FieldInfo::getDescriptorIndex() {
    return descriptorIndex;
}

// addObjectField: adds this field to a new object

void FieldInfo::addObjectField(ObjectInfo *objInstance) {
    objInstance->addField(specifierID, getDescriptor());
}

