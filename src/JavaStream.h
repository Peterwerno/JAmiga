/*
 * JavaStream.h
 * 
 * Header-File for the Reading-Streams for Class-Loading
 */

#ifndef JAVASTREAM_H
#define JAVASTREAM_H

#include <stdio.h>
#include <dos/dos.h>


class JavaStream {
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
	BPTR handle;
	long byteCount;
	long overRead;
	char *completeName;
	
public:
	JavaFileStream(char *fileName);
	virtual ~JavaFileStream();
	
	virtual int exists();
	
	virtual long available();
	virtual unsigned char readByte();
};

#endif