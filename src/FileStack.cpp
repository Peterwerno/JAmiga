/*
 * File:    FileStack.cpp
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
 * This class implements a Stack for Files. It should be used via the
 * JAmiga.cpp-master-thread to maintain Files
 *
 */

#include <stdio.h>
#include "FileStack.h"
#include "Exceptions.h"

// Create a new instance of the FileStack

FileStack::FileStack() : Base() {
    threshold = 0;
    handleList = new FILE *[HANDLETHRESHOLD];
    if(!handleList) {
        errorCode = ERR_OUT_OF_MEMORY;
        return;
    }
    
    threshold = HANDLETHRESHOLD;
    
	 for(unsigned long i=0; i<threshold; handleList[i++] = NULL);
}

// Remove FileStack from memory

FileStack::~FileStack() {
    for(unsigned long i=0; i<threshold; i++) {
        if(handleList[i]) {
            fclose(handleList[i]);
            handleList[i] = NULL;
        }
    }

    delete[] handleList;
}

// addToStack: Adds a new handle to the stack and returns its identifier

unsigned long FileStack::addToStack(FILE *handle) {
    unsigned long i;
    for(i=1; i<threshold; i++) {
        if(!handleList[i]) {
            handleList[i] = handle;
            return i;
        }
    }

    // if execution got here, list needs to be expanded:

    FILE **newList = new FILE *[threshold*2];
    if(!newList) return (unsigned long)-1;

    for(i=0; i<threshold; i++) newList[i] = handleList[i];

    FILE **helper = handleList;
    handleList = newList;
    delete[] helper;

    threshold *= 2;

    return addToStack(handle);
}

// openFile: Opens a file with a given mode

unsigned long FileStack::openFile(char *fileName, int mode) {
    unsigned long retVal = 0L;
    FILE *handle = NULL;

    switch(mode) {
        case FILE_OPEN_READ:
            handle = fopen(fileName, "r");
            break;

        case FILE_OPEN_WRITE:
            handle = fopen(fileName, "w");
            break;

        case FILE_OPEN_RANDOM:
            handle = fopen(fileName, "r+");
            break;

        case FILE_OPEN_APPEND:
            handle = fopen(fileName, "a+");
            break;
    }

    if(handle) retVal = addToStack(handle);

    return retVal;
}

// closeFile: Close a file again

void FileStack::closeFile(unsigned long handleNum) {
    if((handleNum > 0) && (handleNum < threshold)) {
        FILE *handle = handleList[handleNum];
        handleList[handleNum] = NULL;
        if(handle) fclose(handle);
    }
}

// readBytes: Reads a number of bytes from a file

int FileStack::readBytes(unsigned long handleNum, char *buffer, int length) {
    unsigned long retVal = 0L;
    if((handleNum > 0) && (handleNum < threshold)) {
        FILE *handle = handleList[handleNum];
        if(handle) retVal = fread(buffer, 1, length, handle);
    }
    return retVal;
}

// writeBytes: Writes a number of bytes to a file

int FileStack::writeBytes(unsigned long handleNum, char *buffer, int length) {
    unsigned long retVal = 0L;
    if((handleNum > 0) && (handleNum < threshold)) {
        FILE *handle = handleList[handleNum];
        if(handle) retVal = fwrite(buffer, 1, length, handle);
    }
    return retVal;
}

// validHandle: returns, wether the handle is (still) valid

int FileStack::validHandle(unsigned long handleNum) {
    if((handleNum > 0) && (handleNum < threshold)) {
        if(handleList[handleNum]) return 1;
        else return 0;
    }
    return 0;
}

// getFileSize: returns the size of the file

unsigned long FileStack::getFileSize(unsigned long handleNum) {
    if((handleNum > 0) && (handleNum < threshold)) {
        FILE *handle = handleList[handleNum];
        if(handle) {
            unsigned long currPos = ftell(handle);
            fseek(handle, 0L, SEEK_END);
            unsigned long size = ftell(handle);
            fseek(handle, currPos, SEEK_SET);
            return size;
        }
    }
    return 0L;
}

// getFilePos: returns the current position in the file

unsigned long FileStack::getFilePos(unsigned long handleNum) {
    if((handleNum > 0) && (handleNum < threshold)) {
        FILE *handle = handleList[handleNum];
        if(handle) return ftell(handle);
    }
    return 0L;
}

// setFilePos: sets the file position

unsigned long FileStack::setFilePos(unsigned long handleNum, unsigned long pos) {
    if((handleNum > 0) && (handleNum < threshold)) {
        FILE *handle = handleList[handleNum];
        if(handle) return fseek(handle, pos, SEEK_SET);
    }
    return 0L;
}

// setFileSize: sets the length of the file (chops off data or appends file)

unsigned long FileStack::setFileSize(unsigned long handleNum, unsigned long size) {
    if((handleNum > 0) && (handleNum < threshold)) {
        FILE *handle = handleList[handleNum];
        if(handle) {
            unsigned long oldSize = getFileSize(handleNum);
            unsigned long filePos = getFilePos(handleNum);
            if(oldSize < size) {
                fseek(handle, 0L, SEEK_END);
                char buffer = 0x00;
                while(oldSize < size) {
                    fwrite(&buffer, 1, 1, handle);
                    oldSize++;
                }
                setFilePos(handleNum, filePos);
            }
            else if(oldSize > size) {

            }
            setFilePos(handleNum, filePos);
        }
    }
    return 0;
}

