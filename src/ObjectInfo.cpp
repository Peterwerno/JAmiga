/*
 * File:    ObjectInfo.cpp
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
 * Implements the ObjectInfo class that stores all fields for an object
 */

#include "ObjectInfo.h"
#include "Exceptions.h"
#include "AmigaSpec.h"
#include "StringRepository.h"
#include "Stack.h"

#include <stdio.h>
#include "Base.h"
#include "Exceptions.h"

// Create a new ObjectInfo

ObjectInfo::ObjectInfo(Java *iClassHandler, unsigned long iHashRef) : Base() {
    classHandler = iClassHandler;
    hashRef = iHashRef;
    errorCode = 0;
    fieldsCount = 0;
    fields = NULL;
    monitor = new Monitor();
    if(!monitor) errorCode = ERR_OUT_OF_MEMORY;
}

// Dispose ObjectInfo from memory

ObjectInfo::~ObjectInfo() {
    if(fields && (fieldsCount > 0)) {
        for(int i=0; i<fieldsCount; i++) delete fields[i];
        delete[] fields;
    }
}

// sortFields: sorts the fields alphabetically

void ObjectInfo::sortFields() {
    // COME BACK !!!!
}

// addField: add a new Field to this Object

ObjectField *ObjectInfo::addField(int fieldNum, char *fieldType) {
    int i;

    // Check, if field already exists
    if(fields && (fieldsCount > 0)) {
        for(i=0; i<fieldsCount; i++) {
            if(fields[i]->getFieldNum() == fieldNum) return fields[i];
        }
    }

    // Okay, field needs to be created
    LockObject(this);
    ObjectField **helper = new ObjectField *[fieldsCount+1];
    ObjectField *retVal = NULL;
    if(helper) {
        for(i=0; i<fieldsCount; i++) helper[i] = fields[i];

        retVal = helper[fieldsCount] = new ObjectField(fieldNum, fieldType);
        ObjectField **buffer = fields;
        fields = helper;
        if(buffer) delete[] buffer;
        fieldsCount++;
    }
    else
        errorCode = ERR_OUT_OF_MEMORY;
    UnLockObject(this);

    // Sort fields (makes finding them faster)
    sortFields();

    return retVal;
}

// getField: Search a field in the field-list

ObjectField *ObjectInfo::getField(int fieldNum) {
    if(!fields) return NULL;
    for(int i=0; i<fieldsCount; i++) {
        if(fields[i]->getFieldNum() == fieldNum) return fields[i];
    }
    return NULL;

/*    int pos = fieldsCount / 2; // COME BACK !!!!
    int diff = (fieldsCount / 4)+1;
    int val = 0;
    while(((val=fields[pos]->getFieldNum()) != fieldNum) && (diff != 0)) {
        if(val > fieldNum) pos-=diff; else pos+=diff;
        diff/=2;
    }

    if(val == fieldNum) return fields[pos];
    else return NULL;*/
}

// getFieldByPos: returns the nth field from the fields array

ObjectField *ObjectInfo::getFieldByPos(int fieldPos) {
    if((fieldPos >= 0) && (fieldPos < fieldsCount))
        return fields[fieldPos];
    return NULL;
}

// getFieldCount: returns number of fields for this object

int ObjectInfo::getFieldCount() {
    return fieldsCount;
}

// getClassHandler: Returns the ClassHandler that is associated with this Object

Java *ObjectInfo::getClassHandler() {
    return classHandler;
}
