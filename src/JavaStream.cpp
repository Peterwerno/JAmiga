/*
 * JavaStream.cpp
 *
 * Implements the Java-Stream-Classes for loading
 * the Class-Files into Memory
 *
 * ATTENTION! This is on the JVM-Side, not the JAVA
 * Side. For Java ClassLoaders, there will be an
 * alternative procedure!
 *
 * Author: Peter Werno
 * (C) 27-Nov-2002 P.Werno
 */

#include<stdio.h>
#include<stdlib.h>
#include<string.h>
#include<debug.h>

#include <clib/dos_protos.h>
#include <clib/exec_protos.h>

#include "Stack.h"
#include "JavaStream.h"

#ifdef DEBUG
#define D(x) x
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

JavaStream::JavaStream() {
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
	handle = NULL;
	completeName = NULL;
	int cppos = 0;
	while(!handle && (cppos < globalClassStack->getClassPathCount())) {
		// When there's more than 1 entry in the
		// Classpath, browse through it
		if(completeName) delete[] completeName;
		completeName = new char[strlen(fileName) + strlen(globalClassStack->getClassPath(cppos))+2];
		strcpy(completeName, globalClassStack->getClassPath(cppos));
		if(strlen(completeName) > 0) if(completeName[strlen(completeName)-1] != '/') strcat(completeName, "/");
		strcat(completeName, fileName);

		handle = Open(completeName, MODE_OLDFILE);
//		D( kprintf("tried %02ld: %s, result: %lx\n",cppos, completeName, handle) );
		cppos++;
	}
	if(!handle) { D( kprintf("ERROR: File-Handle couldnt be generated\n") ); }
}

JavaFileStream::~JavaFileStream() {
//	if(handle) fclose(handle);
	if(handle) Close(handle);
	if(completeName) delete[] completeName;
}

int JavaFileStream::exists() {
	return handle?1:0;
}

long JavaFileStream::available() {
//	if(handle) {
//		if(feof(handle))
//		if(
//			return 0L;
//		else
			return 1L;
//	}
//	return 0L;
}

unsigned char JavaFileStream::readByte() {
	unsigned char retVal = 0x00;

	if(handle) {
		long ret = FGetC(handle);
		byteCount++;
		if(ret < 0) {
			return 0;
			overRead++;
		}
		else return ret;

//		if(!feof(handle)) {
//			fread((void *)&retVal, 1, 1, handle);
//		}
	}

	return retVal;
}
