/*
 * File:    ConstPool.cpp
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
 * Implements the ConstPoolItem class which stores/handles a constpool entry
 * in a Java Class file
 */

#include <stdio.h>

#include "Base.h"
#include "ConstPool.h"
#include "Exceptions.h"

// Create a new instance of ConstPoolItem

ConstPoolItem::ConstPoolItem(JavaStream *streamLoader, Java *iParent, int itemNum) : Base() {
    type = JAVA_CONST_NONE;
    wordValue = wordValue2 = 0;
    longValue = 0L;
    strValue = NULL;
    parent = iParent;
    poolItemNum = itemNum;
    int i;
    for(i=0; i<8; qWordValue[i++]=0x00);

    if(streamLoader) {
        errorCode = streamLoader->getError();
        if(errorCode != 0) return;
        type = streamLoader->readByte();

        switch(type) {
            case JAVA_CONST_CLASS:
            case JAVA_CONST_STRING:
                errorCode = streamLoader->getError();
                if(errorCode != 0) return;
                wordValue = streamLoader->readWord();
                break;

            case JAVA_CONST_FIELDREF:
            case JAVA_CONST_METHODREF:
            case JAVA_CONST_INTERFACEMETHODREF:
            case JAVA_CONST_NAMEANDTYPE:
                errorCode = streamLoader->getError();
                if(errorCode != 0) return;
                wordValue = streamLoader->readWord();

                errorCode = streamLoader->getError();
                if(errorCode != 0) return;
                wordValue2= streamLoader->readWord();
                break;

            case JAVA_CONST_INTEGER:
            case JAVA_CONST_FLOAT:
                errorCode = streamLoader->getError();
                if(errorCode != 0) return;
                longValue = streamLoader->readLong();
                break;

            case JAVA_CONST_LONG:
            case JAVA_CONST_DOUBLE:
                for(i=0; i<8; qWordValue[i++]=streamLoader->readByte());
                break;

            case JAVA_CONST_UTF8:
                errorCode = streamLoader->getError();
                if(errorCode != 0) return;
                wordValue = streamLoader->readWord();

                strValue = new unsigned char[wordValue+1];
                if(strValue) {
                    for(i=0; i<wordValue; strValue[i++]=streamLoader->readByte());
                    strValue[wordValue] = 0x00;
                }
                else
                    errorCode = ERR_OUT_OF_MEMORY;
                break;

            default:
                errorCode = ERR_CLASS_FILE_CORRUPTED;
                break;
        }
    }
}

// Remove ConstPool from Memory

ConstPoolItem::~ConstPoolItem() {
    if(strValue) delete[] strValue;
}

// isClass: returns 1, if this item is of type "CLASS"

int ConstPoolItem::isClass() {
    return type == JAVA_CONST_CLASS;
}

// isFieldRef: returns 1, if this item is of type "FIELDREF"

int ConstPoolItem::isFieldRef() {
    return type == JAVA_CONST_FIELDREF;
}

// isMethodRef: returns 1, if this item is of type "METHODREF"

int ConstPoolItem::isMethodRef() {
    return type == JAVA_CONST_METHODREF;
}

// isInterfaceMethodRef: returns 1, if this item is of type "INTERFACEMETHODREF"

int ConstPoolItem::isInterfaceMethodRef() {
    return type == JAVA_CONST_INTERFACEMETHODREF;
}

// isString: returns 1, if this item is of type "STRING"

int ConstPoolItem::isString() {
    return type == JAVA_CONST_STRING;
}

// isInteger: returns 1, if this item is of type "INTEGER"

int ConstPoolItem::isInteger() {
    return type == JAVA_CONST_INTEGER;
}

// isFloat: returns 1, if this item is of type "FLOAT"

int ConstPoolItem::isFloat() {
    return type == JAVA_CONST_FLOAT;
}

// isLong: returns 1, if this item is of type "LONG"

int ConstPoolItem::isLong() {
    return type == JAVA_CONST_LONG;
}

// isDouble: returns 1, if this item is of type "DOUBLE"

int ConstPoolItem::isDouble() {
    return type == JAVA_CONST_DOUBLE;
}

// isNameAndType: returns 1, if this item is of type "NAMEANDTYPE"

int ConstPoolItem::isNameAndType() {
    return type == JAVA_CONST_NAMEANDTYPE;
}

// isUtf8: returns 1, if this item is of type "UTF8"

int ConstPoolItem::isUtf8() {
    return type == JAVA_CONST_UTF8;
}

// getUtf8Length: returns the length of the Utf8 String

int ConstPoolItem::getUtf8Length() {
    int retVal = 0;
    if(isUtf8() && strValue) {
        unsigned char *strIterator = strValue;
        while(*strIterator) {
            retVal++;
            if((*strIterator & 0xE0) == 0xC0) {
                // Special 2-byte code
                strIterator++;
            }
            else if((*strIterator & 0xF0) == 0xE0) {
                // special 3-byte code
                strIterator++;
                if(*strIterator) strIterator++;
            }
            if(*strIterator) strIterator++;
        }
    }
    return retVal;
}

// getUtf8String: fills the given buffer with the DECODED String (Unicode 16bit)

void ConstPoolItem::getUtf8String(unsigned short *buffer) {
    int pos=0;
    unsigned short help;

    if(isUtf8() && strValue) {
        unsigned char *strIterator = strValue;
        while(*strIterator) {
            if((*strIterator & 0xE0) == 0xC0) {
                help = ((((unsigned short)*strIterator) & 0x1F) << 6);
                strIterator++;
                help +=((((unsigned short)*strIterator) & 0x3F));

                buffer[pos++] = help;
            }
            else if((*strIterator & 0xF0) == 0xE0) {
                help = ((((unsigned short)*strIterator) & 0x0F) <<12);
                strIterator++;
                help +=((((unsigned short)*strIterator) & 0x3F) << 6);
                if(*strIterator) strIterator++;
                help +=((((unsigned short)*strIterator) & 0x3F));

                buffer[pos++] = help;
            }
            else {
                buffer[pos++] = (unsigned short)*strIterator;
            }
            if(*strIterator) strIterator++;
        }
    }
}

// getCString: transforms the Utf8-String into a C-String

char *ConstPoolItem::getCString() {
    return (char *)strValue;
}

// getWord: returns the "first" Word variable

unsigned short ConstPoolItem::getWord() {
    return wordValue;
}

// getWord2: returns the "second" Word variable

unsigned short ConstPoolItem::getWord2() {
    return wordValue2;
}

// getLong: returns the long-variable

unsigned long ConstPoolItem::getLong() {
    return longValue;
}

// getQWord: returns the 64bit variable

unsigned char *ConstPoolItem::getQWord() {
    return (unsigned char *)qWordValue;
}

// getQWordHi: returns the upper 32 bit of the 64bit variable

unsigned long ConstPoolItem::getQWordHi() {
    unsigned long retVal = (((unsigned long)qWordValue[0]) << 24) + (((unsigned long)qWordValue[1]) << 16) + (((unsigned long)qWordValue[2]) << 8) + ((unsigned long)qWordValue[3]);
    return retVal;
}

// getQWordLo: returns the lower 32 bit of the 64bit variable

unsigned long ConstPoolItem::getQWordLo() {
    unsigned long retVal = (((unsigned long)qWordValue[4]) << 24) + (((unsigned long)qWordValue[5]) << 16) + (((unsigned long)qWordValue[6]) << 8) + ((unsigned long)qWordValue[7]);
    return retVal;
}

// getType: returns the type

unsigned short ConstPoolItem::getType() {
    return type;
}

