/*
 * File:    JarFileStream.h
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
 * Definition of class to load zip and jar files
 */

#ifndef JARFILESTREAM_H
#define JARFILESTREAM_H

#define ZIP_ENDSIG	(((int)'P') | (((int)'K') << 8) | (5 << 16) | (6 << 24))

#define ZIP_STORED	0
#define ZIP_DEFLATE	8

#include <stdio.h>

#include "JavaStream.h"

struct centralHeader {
	unsigned long signature;
	unsigned short versionMadeBy;
	unsigned short versionNeeded;
	unsigned short bitFlag;
	unsigned short compressionMethod;
	unsigned short lastModFileTime;
	unsigned short lastModFileDate;
	unsigned long crc32;
	unsigned long compressedSize;
	unsigned long uncompressedSize;
	unsigned short fileNameLength;
	unsigned short extraFieldLength;
	unsigned short fileCommentLength;
	unsigned short diskNumberStart;
	unsigned short internalFileAttributes;
	unsigned long externalFileAttributes;
	unsigned long relativeOffsetLocalHeader;
	char *fileName;
	char *extraField;
	char *fileComment;
};

class JarFileStream : public JavaStream {
protected:
	int isOpen;
	int filePos;
	FILE *jarFile;
	unsigned char *compressedBuffer;
	unsigned char *uncompressedBuffer;
	int fileReadPos;

	virtual unsigned long readLittleEndianLong();
	virtual unsigned short readLittleEndianWord();
	virtual unsigned char readLittleEndianByte();
	virtual void readCentralHeader(struct centralHeader *ch);
	virtual void releaseMemory(struct centralHeader *ch);
	virtual void inflate(unsigned long uncompressedSize);

public:
	JarFileStream(char *jarFileName);
	virtual ~JarFileStream();
	virtual int openFile(char *fileName);
	virtual unsigned char readByte();
};

#endif
