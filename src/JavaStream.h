/*
 * File:    JavaStream.h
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
 * Header-File for the Reading-Streams for Class Loading
 */

#ifndef JAVASTREAM_H
#define JAVASTREAM_H

#include "Base.h"
#include <stdio.h>

class JavaStream : public Base {
public:
    JavaStream();
    virtual ~JavaStream();
    
    virtual int exists();
    
    virtual long available();
    virtual unsigned char readByte();
    virtual unsigned short readWord();
    virtual unsigned long readLong();
};

class JavaFileStream : public JavaStream {
protected:
    FILE *fileHandle;
    long byteCount;
    long overRead;
    char *completeName;
	 JavaFileStream *zippedChild;

	 int isJarFile(char *fileNameOrPath);
    
public:
    JavaFileStream(char *fileName);
    virtual ~JavaFileStream();
    
    virtual int exists();
    virtual long available();
    virtual unsigned char readByte();
};

#endif
