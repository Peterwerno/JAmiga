/*
 * File:    src/fileio.c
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
 * This file implements the various system dependent IO Methods
 */

#include "config.h"
#include "fileio.h"

#if (JA_TARGETOS == JA_LINUX) || (JA_TARGETOS == JA_MACOSX)
#include <stdio.h>

/**
 * This method checks, if a file already exists. It returns 1 or 0
 *
 * @param fileName (char *)
 * @return a flag if file exists (1 or 0 of int)
 */
int FileExists(char *fileName) {
	FILE *myFile = fopen(fileName, "r+");
	if(myFile) {
		fclose(myFile);
		return 1;
	}
	return 0;
}

/**
 * This method returns the size of a file
 *
 * @param fileName (char *)
 * @return the file size (int)
 */
int FileSize(char *fileName) {
	int retVal = 0;
	FILE *myFile = fopen(fileName, "r+");
	if(myFile) {
		fseek(myFile, 0, SEEK_END);
		retVal = fseek(myFile, 0, SEEK_CUR);
		fclose(myFile);
	}
	return retVal;
}

/**
 * This method reads a file completely into a buffer
 *
 * @param fileName (char *)
 * @param buf (unsigned char *) the buffer to read the file to
 * @param bufLen (int) the max number of bytes to read
 * @return the number of bytes actually read
 */
int FileReadToBuffer(char *fileName, unsigned char *buf, int bufLen) {
	int retVal = 0;
	FILE *myFile = fopen(fileName, "r+");
	if(myFile) {
		retVal = fread(buf, 1, bufLen, myFile);
		fclose(myFile);
	}
	return retVal;
}


#else
#include <proto/dos.h>
#include <proto/exec.h>

/**
 * This method checks, if a file already exists. It returns 1 or 0
 *
 * @param fileName (char *)
 * @return a flag if file exists (1 or 0 of int)
 */
int FileExists(char *fileName) {
	BPTR file = Open(fileName, MODE_OLDFILE);
	if(file) {
		Close(file);
		return 1;
	}
	return 0;
}


/**
 * This method returns the size of a file
 *
 * @param fileName (char *)
 * @return the file size (int)
 */
int FileSize(char *fileName) {
	int retVal=0;
	BPTR file = Open(fileName, MODE_OLDFILE);
	if(file) {
		Seek(file, 0, OFFSET_END);
		retVal = Seek(file, 0, OFFSET_CURRENT);
		Close(file);
		if(retVal < 0) retVal = 0;
	}
	return retVal;
}

/**
 * This method reads a file completely into a buffer
 *
 * @param fileName (char *)
 * @param buf (unsigned char *) the buffer to read the file to
 * @param bufLen (int) the max number of bytes to read
 * @return the number of bytes actually read
 */
int FileReadToBuffer(char *fileName, unsigned char *buf, int bufLen) {
	int retVal = 0;
	BPTR file = Open(fileName, MODE_OLDFILE);
	if(file) {
		retVal = Read(file, buf, bufLen);
		Close(file);
	}
	return retVal;
}

#endif



