/*
 * File: java/io/all.h
 *
 * Definition for all classes that need native
 * implementations of the java.io - package
 *
 * Version: 1.0
 * Author: Andre Doerffler, Peter Werno
 */

#ifndef JAVA_IO_ALL_H
#define JAVA_IO_ALL_H

#include "Java.h"
#include "Stack.h"

class JIOFile : public Java {
protected:
	virtual unsigned long j_createInternalL(Frame *callerFrame);
	virtual unsigned long j_listRoots(Frame *callerFrame);
	virtual unsigned long j_canReadInternalL(Frame *callerFrame);
	virtual unsigned long j_canWriteInternalL(Frame *callerFrame);
	virtual unsigned long j_setReadOnlyInternalL(Frame *callerFrame);
	virtual unsigned long j_existsInternalL(Frame *callerFrame);
	virtual unsigned long j_isFileInternalL(Frame *callerFrame);
	virtual unsigned long j_isDirectoryInternalL(Frame *callerFrame);
	virtual unsigned long j_lengthInternalL(Frame *callerFrame);
	virtual unsigned long j_lastModifiedInternalL(Frame *callerFrame);
	virtual unsigned long j_setLastModifiedInternalLJ(Frame *callerFrame);
	virtual unsigned long j_deleteInternalL(Frame *callerFrame);
	virtual unsigned long j_mkdirInternalL(Frame *callerFrame);
	virtual unsigned long j_renameToInternalLL(Frame *callerFrame);
	virtual unsigned long j_listInternalL(Frame *callerFrame);
	
public:
	JIOFile();
	virtual ~JIOFile();
	
	virtual unsigned long runMethod(char *methodName, Frame *callerFrame);
};

class JIOFileDescriptor : public Java {
protected:
	virtual unsigned long j_syncInternalI(Frame *callerFrame);
	virtual unsigned long j_validInternalI(Frame *callerFrame);
	
public:
	JIOFileDescriptor();
	virtual ~JIOFileDescriptor();
	
	virtual unsigned long runMethod(char *methodName, Frame *callerFrame);
};

class JIOFileInputStream : public Java {
protected:
	virtual unsigned long j_getFileLengthI(Frame *callerFrame);
	virtual unsigned long j_skipInternalIJ(Frame *callerFrame);
	virtual unsigned long j_readInternalIABII(Frame *callerFrame);
	virtual unsigned long j_openL(Frame *callerFrame);
	virtual unsigned long j_closeInternalI(Frame *callerFrame);
	
public:
	JIOFileInputStream();
	virtual ~JIOFileInputStream();
	
	virtual unsigned long runMethod(char *methodName, Frame *callerFrame);
};

class JIOFileOutputStream : public Java {
protected:
	virtual unsigned long j_writeInternalIABII(Frame *callerFrame);
	virtual unsigned long j_openLZ(Frame *callerFrame);
	virtual unsigned long j_closeInternalI(Frame *callerFrame);

public:
	JIOFileOutputStream();
	virtual ~JIOFileOutputStream();
	
	virtual unsigned long runMethod(char *methodName, Frame *callerFrame);
};

class JIOObjectInputStream : public Java {
protected:
	virtual unsigned long j_currentClassLoaderL(Frame *callerFrame);
	virtual unsigned long j_allocateObjectL(Frame *callerFrame);
	virtual unsigned long j_callConstructorLL(Frame *callerFrame);

public:
	JIOObjectInputStream();
	virtual ~JIOObjectInputStream();
	
	virtual unsigned long runMethod(char *methodName, Frame *callerFrame);
};

class JIORandomAccessFile : public Java {
protected:
	virtual unsigned long j_openLZ(Frame *callerFrame);
	virtual unsigned long j_closeInternalI(Frame *callerFrame);
	virtual unsigned long j_getFilePointerInternalI(Frame *callerFrame);
	virtual unsigned long j_lengthInternalI(Frame *callerFrame);
	virtual unsigned long j_seekInternalIJ(Frame *callerFrame);
	virtual unsigned long j_setLengthInternalIJ(Frame *callerFrame);
	virtual unsigned long j_readInternalIABII(Frame *callerFrame);
	virtual unsigned long j_skipInternalII(Frame *callerFrame);
	virtual unsigned long j_writeInternalIABII(Frame *callerFrame);

	JIOFileInputStream *in;
	JIOFileOutputStream *out;
	
public:
	JIORandomAccessFile();
	virtual ~JIORandomAccessFile();
	
	virtual unsigned long runMethod(char *methodName, Frame *callerFrame);
};

class JIOVMObjectStream : public Java {
protected:
	virtual unsigned long j_hasClassInitializerL(Frame *callerFrame);
	
public:
	JIOVMObjectStream();
	virtual ~JIOVMObjectStream();
	
	virtual unsigned long runMethod(char *methodName, Frame *callerFrame);
};

/*
 * This is from the java.nio - package:
 *
 */

class JNIOMappedByteBuffer : public Java {
protected:
	virtual unsigned long j_sync(Frame *callerFrame);

public:
	JNIOMappedByteBuffer();
	virtual ~JNIOMappedByteBuffer();
	
	virtual unsigned long runMethod(char *methodName, Frame *callerFrame);
};

#endif