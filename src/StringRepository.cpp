/*
 * File:    StringRepository.cpp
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
 * Implements a location where UNIQUE strings are handled. Each String is stored only
 * once and referenced via its ID. That way we can save memory and make string-comparisons
 * VERY fast :)
 */

#include <stdio.h>
#include <string.h>
#include "StringRepository.h"
#include "AmigaSpec.h"
#include "Exceptions.h"

// Create a new Repository Entry (off C-String)

RepositoryEntry::RepositoryEntry(char *iStringValue, int iID) : Base() {
    stringValue = iStringValue;
    stringID    = iID;
    makeJavaString();
}

// Create a new Repository Entry (off C-String) but duplicate value

RepositoryEntry::RepositoryEntry(char *iStringValue, int iID, int duplicate) : Base() {
    stringValue = new char[strlen(iStringValue)+1];
    if(!stringValue) {
        errorCode = ERR_OUT_OF_MEMORY;
        return;
    }
    strcpy(stringValue, iStringValue);
    stringID = iID;
    makeJavaString();
}

// Create a new Repository Entry (off JAVA -String)

RepositoryEntry::RepositoryEntry(int iStringLength, unsigned short *iJavaString, int iID) : Base() {
	 stringValue      = NULL;
    stringID         = iID;
    javaStringLength = iStringLength;
    javaString       = iJavaString;
    makeCString();
}

// Create a new Repository Entry (off JAVA -String) and duplicate content

RepositoryEntry::RepositoryEntry(int iStringLength, unsigned short *iJavaString, int iID, int duplicate) : Base() {
	 stringValue      = NULL;
	 stringID         = iID;
    javaStringLength = iStringLength;
	 javaString       = new unsigned short[iStringLength];
    if(!javaString) {
        errorCode = ERR_OUT_OF_MEMORY;
        return;
    }
    for(int i=0; i<javaStringLength; i++) javaString[i] = iJavaString[i];
    makeCString();
}

// remove entry from memory

RepositoryEntry::~RepositoryEntry() {
    if(javaString) delete[] javaString;
    if(stringValue) delete[] stringValue;
}

// makeJavaString: transforms the C-String into a Java-String

void RepositoryEntry::makeJavaString() {
    // Calculate size
    int size = 0;
    char *strIterator = stringValue;
    while(*strIterator) {
        size++;
        if((*strIterator & 0xE0) == 0xC0) {
            // Special 2-byte code
            strIterator++;
        }
        else if((*strIterator & 0xF0) == 0xE0) {
            // Special 3-byte code
            strIterator++;
            if(*strIterator) strIterator++;
        }
        if(*strIterator) strIterator++;
    }
    javaStringLength = size;
    javaString = new unsigned short[javaStringLength];
    if(!javaString) {
        errorCode = ERR_OUT_OF_MEMORY;
        return;
    }

    // Now put string in buffer:
    strIterator = stringValue;
    int pos = 0;
    unsigned short help;
    while(*strIterator && (pos < javaStringLength)) {
        if((*strIterator & 0xF0) == 0xE0) {
            // special 3-byte code
            help = ((((unsigned short)*strIterator) & 0x0F) << 12);
            strIterator++;
            help +=((((unsigned short)*strIterator) & 0x3F) << 6);
            if(*strIterator) strIterator++;
            help +=((((unsigned short)*strIterator) & 0x3F));
            javaString[pos++] = help;
        }
        else if((*strIterator & 0xE0) == 0xC0) {
            // special 2-byte code
            help = ((((unsigned short)*strIterator) & 0x1F) << 6);
            strIterator++;
            help = ((((unsigned short)*strIterator) & 0x3F));
            javaString[pos++] = help;
        }
        else {
            // single byte code
            javaString[pos++] = (unsigned short)*strIterator;
        }
    }
}

// makeCString: transforms a java (16bit) string into Utf8-notation
// (so that strcmp and others can be used)

void RepositoryEntry::makeCString() {
    int size = 1;
    int i;
    // first calculate required length:
    for(i=0; i<javaStringLength; i++) {
        if(javaString[i] == 0x0000) size+=2;
        else if((javaString[i] >= 0x0001) && (javaString[i] <= 0x007F)) size++;
        else if((javaString[i] >= 0x0080) && (javaString[i] <= 0x07FF)) size+=2;
        else size+=3;
    }

    if(stringValue) delete[] stringValue;
    stringValue = new char[size];

    int pos = 0;
    for(i=0; i<javaStringLength; i++) {
        if(pos > size) {
            errorCode = ERR_ARRAY_INDEX_OUT_OF_BOUNDS;
            return;
        }
        if(javaString[i] == 0x0000) {
            stringValue[pos++] = 0xC0;
            stringValue[pos++] = 0x80;
        }
        else if((javaString[i] >= 0x0001) && (javaString[i] <= 0x007F)) {
            stringValue[pos++] = (unsigned char)(javaString[i] & 0x007F);
        }
        else if((javaString[i] >= 0x0080) && (javaString[i] <= 0x07FF)) {
            stringValue[pos++] = 0xC0 | (unsigned char)((javaString[i] & 0x07C0) >> 6);
            stringValue[pos++] = 0x80 | (unsigned char)(javaString[i] & 0x003F);
        }
        else {
            stringValue[pos++] = 0xE0 | (unsigned char)((javaString[i] & 0xF000) >> 12);
            stringValue[pos++] = 0x80 | (unsigned char)((javaString[i] & 0x0FC0) >> 6);
            stringValue[pos++] = 0x80 | (unsigned char)(javaString[i] & 0x003F);
        }
    }

    stringValue[size-1] = 0x00;
}

// getCString: returns the Content as C-String

char *RepositoryEntry::getCString() {
    return stringValue;
}

// getJavaStringLength: returns the length of the Unicode16bit string

int RepositoryEntry::getJavaStringLength() {
    return javaStringLength;
}

// getJavaString: returns the unicode16bit array

unsigned short *RepositoryEntry::getJavaString() {
    return javaString;
}

// getStringID: returns the ID

int RepositoryEntry::getStringID() {
    return stringID;
}

// setStringID: sets the String ID

void RepositoryEntry::setStringID(int newID) {
	stringID = newID;
}

/***********************************************************/

// Create a new instance of the Repository

StringRepository::StringRepository() {
    idCounter = 1;
    repositorySize = 0;
    repositoryThreshold = STRINGREPOSITORY_THRESHOLD;
    sortedByID = sortedByString = NULL;

    sortedByID   = new RepositoryEntry *[repositoryThreshold];
    if(!sortedByID) {
        errorCode = ERR_OUT_OF_MEMORY;
        return;
    }
    sortedByString = new RepositoryEntry *[repositoryThreshold];
    if(!sortedByString) {
        errorCode = ERR_OUT_OF_MEMORY;
        delete[] sortedByID;
        sortedByID = NULL;
        return;
    }

    for(int i=0; i<repositoryThreshold; i++) {
        sortedByID[i] = NULL;
        sortedByString[i] = NULL;
    }

    // Add an EMPTY String as value 0:
    RepositoryEntry *firstEntry = new RepositoryEntry("", 0, 1);
    if(!firstEntry) {
        errorCode = ERR_OUT_OF_MEMORY;
        return;
    }
    errorCode = firstEntry->getError();
    if(errorCode != 0) return;
    addEntry(firstEntry);
}

// Remove Repository from memory

StringRepository::~StringRepository() {
    if(sortedByID) {
        for(int i=0; i<repositorySize; i++) {
				if(sortedByID[i]) delete sortedByID[i];
            sortedByID[i] = NULL;
            sortedByString[i] = NULL;
        }
        delete[] sortedByID;
    }
    if(sortedByString) delete[] sortedByString;
}

// addEntry: adds a new Entry Object

void StringRepository::addEntry(RepositoryEntry *entry) {
    LockObject(this);

	 int i;
    if(repositorySize >= repositoryThreshold) {
        // get more mem first:

        RepositoryEntry **byID = new RepositoryEntry *[2*repositoryThreshold];
        if(!byID) {
            errorCode = ERR_OUT_OF_MEMORY;
            UnLockObject(this);
            return;
        }
        RepositoryEntry **byString = new RepositoryEntry *[2*repositoryThreshold];
        if(!byString) {
            delete[] byID;
            errorCode = ERR_OUT_OF_MEMORY;
            UnLockObject(this);
            return;
        }

        for(i=0; i<repositorySize; i++) {
            byID[i] = sortedByID[i];
            byString[i] = sortedByString[i];
        }
        for(i=repositorySize; i<repositoryThreshold; i++) {
            byID[i] = byString[i] = NULL;
        }

        delete[] sortedByID;
        sortedByID = byID;
        delete[] sortedByString;
        sortedByString = byString;

        repositoryThreshold *= 2;
    }

    // sorted By ID should be fine!
    sortedByID[repositorySize] = entry;

    // sorted By String is different:

    char *cmpStr = entry->getCString();
    if((repositorySize>0) && (strcmp(cmpStr, sortedByString[repositorySize-1]->getCString()) > 0)) {
        sortedByString[repositorySize++] = entry;
    }
    else {
        int pos = repositorySize;
        while(pos) {
            if(strcmp(cmpStr, sortedByString[pos-1]->getCString()) > 0) {
                sortedByString[pos] = entry;
                break;
            }
            sortedByString[pos] = sortedByString[pos-1];
            pos--;
        }
        if(pos==0) sortedByString[0] = entry;
        repositorySize++;
    }

    UnLockObject(this);
}

// getNextID: returns the next available ID

int StringRepository::getNextID() {
    LockObject(this);
    int retVal = idCounter++;
    UnLockObject(this);
    return retVal;
}

// addString: Adds a new (C)String

int StringRepository::addString(char *string) {
    int retVal = getString(string);
    if(retVal == 0) {
        retVal = getNextID();
        RepositoryEntry *newEntry = new RepositoryEntry(string, retVal, 1);
        if(!newEntry) {
            errorCode = ERR_OUT_OF_MEMORY;
            return 0;
        }
        else {
            errorCode = newEntry->getError();
            if(errorCode != 0) { delete newEntry; return 0; }
        }
        addEntry(newEntry);
    }
    return retVal;
}

// addJavaString: Adds a new (JAVA)String

int StringRepository::addJavaString(unsigned long size, unsigned short *buffer) {
	RepositoryEntry *newEntry = new RepositoryEntry(size, buffer, 0L, 1);
	int retVal = getString(newEntry->getCString());
	if(retVal == 0) {
		newEntry->setStringID(getNextID());
		addEntry(newEntry);
		return newEntry->getStringID();
	}
	delete newEntry;
	return retVal;
}

// getString: returns the Identifier for a (C)-String

int StringRepository::getString(char *string) {
    int min = 0;
    int max = repositorySize;
    int pos = repositorySize / 2;
    int val;

    if(pos >= repositorySize) return 0;

    while((val=strcmp(string, sortedByString[pos]->getCString()))) {
        if(val < 0)
            max=pos;
        else
            min=pos+1;

        pos = (min+max)/2;
        if(min==max) return 0;
    }
    return sortedByString[pos]->getStringID();
}

// getString: returns the Identifier for a (JAVA)String

int StringRepository::getString(unsigned long size, unsigned short *buffer) {
    RepositoryEntry *newEntry = new RepositoryEntry(size, buffer, 0L, 1);
    if(!newEntry) {
        errorCode = ERR_OUT_OF_MEMORY;
        return 0;
    }
    else {
        errorCode = newEntry->getError();
        if(errorCode != 0) { delete newEntry; return 0; }
    }

    int retVal = getString(newEntry->getCString());
    delete newEntry;
    return retVal;
}

// getEntry: Returns the RepositoryEntry Object for a given ID

RepositoryEntry *StringRepository::getEntry(int entryID) {
    int min = 0;
    int max = repositorySize;
    int pos = repositorySize / 2;
    int val;

    while((val = sortedByID[pos]->getStringID()) != entryID) {
        if(val > entryID)
            max = pos;
        else
            min = pos+1;
        pos = (min+max)/2;
        if(min==max) return NULL;
    }
    return sortedByID[pos];
}

