/*
 * File:    JarFileStream.cpp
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
 * Implementation of a class that allows reading of jar and zip files.
 * This feature is extremely important on the Amiga, as some Filesystems
 * only allow a small number of characters for the filename, while Java
 * Class names can grow because of nested classes, etc.
 */

#include <stdio.h>

#include "JarFileStream.h"
#include "AmigaSpec.h"
#include "Exceptions.h"

// Creates a new instance of ZipFileStream

JarFileStream::JarFileStream(char *jarFileName) : JavaStream() {
	isOpen  = 0;
	filePos = 0;
	compressedBuffer = NULL;
	uncompressedBuffer = NULL;
	fileReadPos = 0;
	jarFile = fopen(jarFileName, "r+");
	if(!jarFile) errorCode = ERR_INTERNAL_ERROR;
}

// Removes ZipFileStream from Memory

JarFileStream::~JarFileStream() {
	if(jarFile) fclose(jarFile);
	if(compressedBuffer) delete[] compressedBuffer;
	if(uncompressedBuffer) delete[] uncompressedBuffer;
}

// readLittleEndianLong: reads a long in "reverse" order

unsigned long JarFileStream::readLittleEndianLong() {
	unsigned char r1, r2, r3, r4;

	fread(&r1, 1, 1, jarFile);
	fread(&r2, 1, 1, jarFile);
	fread(&r3, 1, 1, jarFile);
	fread(&r4, 1, 1, jarFile);

	return (((unsigned long)r4) << 24) | (((unsigned long)r3) << 16) | (((unsigned long)r2)<< 8) | ((unsigned long)r1);
}

// readLittleEndianWord: reads a short integer (16 bit) in reverse order

unsigned short JarFileStream::readLittleEndianWord() {
	unsigned char r1, r2;

	fread(&r1, 1, 1, jarFile);
	fread(&r2, 1, 1, jarFile);

	return (((unsigned short)r2) << 8) | ((unsigned short)r1);
}

// readLittleEndianByte: reads a byte from the zipfile

unsigned char JarFileStream::readLittleEndianByte() {
	unsigned char retVal;

	fread(&retVal, 1, 1, jarFile);

	return retVal;
}

// readCentralHeader: reads the central Header that is under the current
// file position

void JarFileStream::readCentralHeader(struct centralHeader *ch) {
	if(ch) {
		ch->signature = readLittleEndianLong();
		ch->versionMadeBy = readLittleEndianWord();
		ch->versionNeeded = readLittleEndianWord();
		ch->bitFlag = readLittleEndianWord();
		ch->compressionMethod = readLittleEndianWord();
		ch->lastModFileTime = readLittleEndianWord();
		ch->lastModFileDate = readLittleEndianWord();
		ch->crc32 = readLittleEndianLong();
		ch->compressedSize = readLittleEndianLong();
		ch->uncompressedSize = readLittleEndianLong();
		ch->fileNameLength = readLittleEndianWord();
		ch->extraFieldLength = readLittleEndianWord();
		ch->fileCommentLength = readLittleEndianWord();
		ch->diskNumberStart = readLittleEndianWord();
		ch->internalFileAttributes = readLittleEndianWord();
		ch->externalFileAttributes = readLittleEndianLong();
		ch->relativeOffsetLocalHeader = readLittleEndianLong();
		ch->fileName = new char[ch->fileNameLength+1];
		if(ch->fileName) {
			for(int i=0; i<ch->fileNameLength; i++) ch->fileName[i] = readLittleEndianByte();
			ch->fileName[ch->fileNameLength] = 0;
		}
		ch->extraField = new char[ch->extraFieldLength];
		if(ch->extraField) {
			for(int i=0; i<ch->extraFieldLength; i++) ch->extraField[i] = readLittleEndianByte();
		}
		ch->fileComment = new char[ch->fileCommentLength];
		if(ch->fileComment) {
			for(int i=0; i<ch->fileCommentLength; i++) ch->fileComment[i] = readLittleEndianByte();
		}
	}
}

// releaseMemory: removes strings from memory again

void JarFileStream::releaseMemory(struct centralHeader *ch) {
	if(ch->fileName) delete[] ch->fileName;
	if(ch->extraField) delete[] ch->extraField;
	if(ch->fileComment) delete[] ch->fileComment;

	ch->fileName = ch->extraField = ch->fileComment = NULL;
}

// openFile: Tries to find a certain file and prepares to load it

int JarFileStream::openFile(char *fileName) {
	// Read central directory
	fseek(jarFile, -22, SEEK_END);
	unsigned long sig = 0L;
	int count = 1000;
	while((sig != ZIP_ENDSIG) && (count > 0)) {
		sig = readLittleEndianLong();
		fseek(jarFile, -5L, SEEK_CUR);
		count--;
	}

	// Check, if Central Directory found:
	if(sig != ZIP_ENDSIG) return 0;

	// Okay, getting here indicates that central directory was found !!!!
	// Skipping a few bytes:
	fseek(jarFile, 11, SEEK_CUR);
	count = readLittleEndianWord();
	fseek(jarFile, 4, SEEK_CUR);
	unsigned long centralOffset = readLittleEndianLong();

	// Okay, now I know where the central Offset is!!
	fseek(jarFile, centralOffset, SEEK_SET);

	Forbid();
	printf("Zip File has %i entries\n", (int)count);
	Permit();

	for(int i=0; i<count; i++) {
		struct centralHeader ch;
		readCentralHeader(&ch);

		if(!strcmp(ch.fileName, fileName)) {
			printf("file found !\nMethod: %i\nCompressed Size %i\nUncompressed size: %i\n", (int)ch.compressionMethod, (int)ch.compressedSize, (int)ch.uncompressedSize);

			releaseMemory(&ch);

			//Okay, go to offset and read file!
			fseek(jarFile, ch.relativeOffsetLocalHeader + 30 + ch.fileNameLength + ch.extraFieldLength, SEEK_SET);
			uncompressedBuffer = new unsigned char[ch.uncompressedSize];
			if(ch.compressionMethod == ZIP_DEFLATE) {
				compressedBuffer = new unsigned char[ch.compressedSize];
				fread(compressedBuffer, 1, ch.compressedSize, jarFile);

				inflate(ch.uncompressedSize);

				fileReadPos = 0;
				return 1;
			}
			else if(ch.compressionMethod == ZIP_STORED) {
				// file uncompressed!
				fread(uncompressedBuffer, 1, ch.uncompressedSize, jarFile);
				fileReadPos = 0;
				return 1;
			}
			else {
				return 0;
			}
		}
		releaseMemory(&ch);
	}

	return 0;
}

// inflate: the actual inflation algorithm.

void JarFileStream::inflate(unsigned long uncompressedSize) {
	unsigned long bitBuffer = 0L;
	unsigned int bitsInBuffer = 0;
	unsigned int windowPos = 0;
	unsigned long currPos = 0L;

	while(currPos < uncompressedSize) {
		// Read and uncompress 8 bit:
		// Write to buffer
		uncompressedBuffer[currPos++] = (unsigned char)bitBuffer;
	}
}

// readByte: For the "real" Java Stream: Read a byte

unsigned char JarFileStream::readByte() {
	if(uncompressedBuffer) {
		return uncompressedBuffer[fileReadPos++];
	}
	return 0;
}

