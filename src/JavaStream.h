/*
 * JavaStream.h
 * 
 * Header-File for the Reading-Streams for Class-Loading
 */

#ifndef JAVASTREAM_H
#define JAVASTREAM_H

#include <stdio.h>


class JavaStream {
public:
	JavaStream();
	virtual ~JavaStream();
	
	virtual long available();
	virtual unsigned char readByte();
	virtual unsigned short readWord();
	virtual unsigned long readLong();
};

class JavaFileStream : public JavaStream {
protected:
	FILE *handle;
	
public:
	JavaFileStream(char *fileName);
	virtual ~JavaFileStream();
	
	virtual long available();
	virtual unsigned char readByte();
};

#endif