/*
 * File:    JavaStream.cpp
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
 * Implements the Java-Stream-Classes for loading the Class-
 * Files into memory.
 *
 * ATTENTION! This is on the JVM-Side, not the JAVA-Side.
 * For Java ClassLoaders, there will be an alternative
 * procedure!
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "JavaStream.h"
#include "Exceptions.h"
#include "Stack.h"

#ifdef __AMIGA__
#ifdef DEBUG
#define D(x) x
#else
#define D(x)
#endif
#else
#define D(x)
#endif

/*
 * JJJJJ  AAA  V   V  AAA   SSSS TTTTT RRRR  EEEEE  AAA  M   M
 *     J A   A V   V A   A S       T   R   R E     A   A MM MM
 *     J AAAAA V   V AAAAA  SSS    T   RRRR  EEE   AAAAA M M M
 * J   J A   A  V V  A   A     S   T   R   R E     A   A M   M
 *  JJJ  A   A   V   A   A SSSS    T   R   R EEEEE A   A M   M
 */

JavaStream::JavaStream() : Base() {
    // Do nothing, this is kind of an "abstract" class
}

JavaStream::~JavaStream() {
    // Again, do nothing!
}

int JavaStream::exists() {
    return 0;
}

long JavaStream::available() {
    return 0;
}

unsigned char JavaStream::readByte() {
    return 0;
}

unsigned short JavaStream::readWord() {
    unsigned char b1 = readByte();
    unsigned char b2 = readByte();

    return (((unsigned short)b1)<<8) + ((unsigned short)b2);
}

unsigned long JavaStream::readLong() {
    unsigned short w1 = readWord();
    unsigned short w2 = readWord();

    return (((unsigned long)w1)<<16) + ((unsigned long)w2);
}

/*
 * JJJJJ  AAA  V   V  AAA  FFFFF III L     EEEEE  SSSS TTTTT RRRR  EEEEE  AAA  M   M
 *     J A   A V   V A   A F      I  L     E     S       T   R   R E     A   A MM MM
 *     J AAAAA V   V AAAAA FFF    I  L     EEE    SSS    T   RRRR  EEE   AAAAA M M M
 * J   J A   A  V V  A   A F      I  L     E         S   T   R   R E     A   A M   M
 *  JJJ  A   A   V   A   A F     III LLLLL EEEEE SSSS    T   R   R EEEEE A   A M   M
 */

JavaFileStream::JavaFileStream(char *fileName) : JavaStream() {
	fileHandle = NULL;
	completeName = NULL;
	int cppos = 0;
	zippedChild = NULL;
	
	while(!fileHandle && (cppos < globalClassStack->getClassPathCount())) {
		char *cpInfo = globalClassStack->getClassPath(cppos);
		if(cpInfo && isJarFile(cpInfo)) {

		}
		else {
			if(completeName) delete[] completeName;
			completeName = new char[strlen(fileName) + strlen(globalClassStack->getClassPath(cppos))+2];
			if(!completeName) {
            errorCode = ERR_OUT_OF_MEMORY;
            return;
			}
			strcpy(completeName, globalClassStack->getClassPath(cppos));
			if(strlen(completeName) > 0) if(completeName[strlen(completeName)-1] != '/') strcat(completeName, "/");
			strcat(completeName, fileName);
			fileHandle = fopen(completeName, "r");
			cppos++;
		}
	}
	if(!fileHandle && !zippedChild) errorCode = ERR_CLASS_FILE_CORRUPTED;
}

JavaFileStream::~JavaFileStream() {
    if(fileHandle) fclose(fileHandle);
	 if(completeName) delete[] completeName;
	 if(zippedChild) delete zippedChild;
}

int JavaFileStream::isJarFile(char *fileNameOrPath) {

	return 0;
}

int JavaFileStream::exists() {
    return fileHandle?1:0;
}

long JavaFileStream::available() {
    if(feof(fileHandle))
        return 0L;
    return 1L;
}

unsigned char JavaFileStream::readByte() {
	unsigned char retVal = 0x00;

	if(zippedChild){
		return zippedChild->readByte();
	}
	else if(fileHandle) {
		if(!feof(fileHandle)) {
			fread((void *)&retVal, 1, 1, fileHandle);
		}
	}

	return retVal;
}
