/*
 * File:    FileStack.h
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
 * Definition of the FileStack class
 */

#ifndef FILESTACK_H
#define FILESTACK_H

#define FILE_OPEN_READ		1
#define FILE_OPEN_WRITE		2
#define FILE_OPEN_RANDOM	3
#define FILE_OPEN_APPEND	4

#define HANDLETHRESHOLD		16

#include <stdio.h>
#include "Base.h"

class FileStack : public Base {
protected:
    FILE **handleList;
    unsigned long threshold;
    
    virtual unsigned long addToStack(FILE *handle);
    
public:
    FileStack();
    virtual ~FileStack();
    
    virtual unsigned long openFile(char *fileName, int mode);
    virtual void closeFile(unsigned long handle);
    
    virtual int readBytes(unsigned long handle, char *buffer, int length);
    virtual int writeBytes(unsigned long handle, char *buffer, int length);
    
    virtual int validHandle(unsigned long handle);
    
    virtual unsigned long getFileSize(unsigned long handle);
    virtual unsigned long getFilePos(unsigned long handle);
    virtual unsigned long setFilePos(unsigned long handle, unsigned long pos);
    virtual unsigned long setFileSize(unsigned long handle, unsigned long size);
};

extern FileStack *globalFileStack;

#endif

