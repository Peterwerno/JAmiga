/*
 * File:    ObjectField.cpp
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
 * Implements the ObjectField class that holds a single field of an object
 */

#include "ObjectField.h"
#include "Exceptions.h"
#include <string.h>

// Create a new instance of ObjectField:

ObjectField::ObjectField(int iFieldNum, char *iFieldType) : Base() {
    if(iFieldType) {
        type = new char[strlen(iFieldType)+1];
        if(type)
            strcpy(type, iFieldType);
        else
            errorCode = ERR_OUT_OF_MEMORY;
    }
    fieldNum = iFieldNum;
    for(int i=0; i<8; value[i++] = 0);
    longValue = 0L;
    if(type) {
        if((type[0] == '[') || (type[0] == 'L')) longValue = 0xFF000000L;
    }
    generic = NULL;
}

// Remove ObjectField from memory

ObjectField::~ObjectField() {
    if(type) delete[] type;
    if(generic) delete[] generic;
}

// getFieldNum : returns the field-identifier

int ObjectField::getFieldNum() {
    return fieldNum;
}

// getType : returns the specifier type

char *ObjectField::getType() {
    return type;
}

// isQWord: returns 1, if content is 64 bit (Java types "long" or "double"), 0 otherwise

int ObjectField::isQWord() {
    if(type) {
        if((type[0] == 'J') || (type[0] == 'D')) return 1;
    }
    return 0;
}

// setLong: Sets the LONG variable content

void ObjectField::setLong(unsigned long val) {
    longValue = val;
}

// getLong: returns the LONG variable content

unsigned long ObjectField::getLong() {
    return longValue;
}

// setGeneric: sets the GENERIC variable content
// ATTENTION! The caller MUST NOT free up the memory reserved for the array!

void ObjectField::setGeneric(char *string) {
    generic = string;
}

// getGeneric: returns the GENERIC variable content

char *ObjectField::getGeneric() {
    return generic;
}

// setQWord: sets the QWORD (64bit) variable content

void ObjectField::setQWord(unsigned long hi, unsigned long lo) {
    value[0] = ((hi & 0xFF000000L) >> 24);
    value[1] = ((hi & 0x00FF0000L) >> 16);
    value[2] = ((hi & 0x0000FF00L) >> 8);
    value[3] =  (hi & 0x000000FFL);
    value[4] = ((lo & 0xFF000000L) >> 24);
    value[5] = ((lo & 0x00FF0000L) >> 16);
    value[6] = ((lo & 0x0000FF00L) >> 8);
    value[7] =  (lo & 0x000000FFL);
}

// setQWord: sets the QWORD (64 bit) variable content

void ObjectField::setQWord(unsigned char *bytes) {
    if(bytes) {
        for(int i=0; i<8; i++) value[i] = bytes[i];
    }
}

// getQWord: returns the QWORD (64 bit) variable content

unsigned char *ObjectField::getQWord() {
    return (unsigned char *)value;
}

// getQWordHi: returns the HI 32 bit of the QWORD (64 bit) variable content

unsigned long ObjectField::getQWordHi() {
    unsigned long retVal = (((unsigned long)value[0])<<24) + (((unsigned long)value[1])<<16) + (((unsigned long)value[2])<<8) + ((unsigned long)value[3]);
    return retVal;
}

// getQWordLo: returns the LO 32 bit of the QWORD (64 bit) variable content

unsigned long ObjectField::getQWordLo() {
    unsigned long retVal = (((unsigned long)value[4])<<24) + (((unsigned long)value[5])<<16) + (((unsigned long)value[6])<<8) + ((unsigned long)value[7]);
    return retVal;
}
