/*
 * File: java_io.h
 *
 * Defines for java_io.cpp
 */

#ifndef JAVA_IO_H
#define JAVA_IO_H

#include "Java.h"
#include "Stack.h"

class JIOFileDescriptor : public Java {
protected:
	virtual unsigned long j_clinit(Frame *callerFrame);
	virtual unsigned long j_init(Frame *callerFrame);
	virtual unsigned long j_initI(Frame *callerFrame);
	virtual unsigned long j_valid(Frame *callerFrame);
	virtual unsigned long j_sync(Frame *callerFrame);
	virtual unsigned long j_initIDs(Frame *callerFrame);
	
public:
	JIOFileDescriptor();
	virtual ~JIOFileDescriptor();
	
	virtual unsigned long runMethod(char *methodName, Frame *callerFrame);
};

class JIOFileInputStream : public Java {
protected:
	virtual unsigned long j_initL(Frame *callerFrame);
	virtual unsigned long j_initL2(Frame *callerFrame);
	virtual unsigned long j_initL3(Frame *callerFrame);
	virtual unsigned long j_openL(Frame *callerFrame);
	virtual unsigned long j_read(Frame *callerFrame);
	virtual unsigned long j_readBytesABII(Frame *callerFrame);
	virtual unsigned long j_skipJ(Frame *callerFrame);
	virtual unsigned long j_available(Frame *callerFrame);
	virtual unsigned long j_close(Frame *callerFrame);
	virtual unsigned long j_finalize(Frame *callerFrame);
	virtual unsigned long j_initIDs(Frame *callerFrame);
	
public:
	JIOFileInputStream();
	JIOFileInputStream(int noload);
	virtual ~JIOFileInputStream();
	
	virtual unsigned long runMethod(char *methodName, Frame *callerFrame);
	
	virtual unsigned long instantiate();
	
	virtual int openFile(char *fileName, int type);
	virtual void closeFile(int fileHandle);
};

class JIOFileOutputStream : public JIOFileInputStream {
protected:
	virtual unsigned long j_initL(Frame *callerFrame);
	virtual unsigned long j_initL2(Frame *callerFrame);
	virtual unsigned long j_initL3(Frame *callerFrame);
	virtual unsigned long j_initLZ(Frame *callerFrame);
	virtual unsigned long j_openL(Frame *callerFrame);
	virtual unsigned long j_openAppendL(Frame *callerFrame);
	virtual unsigned long j_writeI(Frame *callerFrame);
	virtual unsigned long j_writeBytesABII(Frame *callerFrame);
	
public:
	JIOFileOutputStream();
	virtual ~JIOFileOutputStream();
	
	virtual unsigned long runMethod(char *methodName, Frame *callerFrame);
};

class JIOFileSystem : public Java {
protected:
	virtual unsigned long j_clinit(Frame *callerFrame);
	virtual unsigned long j_init(Frame *callerFrame);
	virtual unsigned long j_getFileSystem(Frame *callerFrame);
	virtual unsigned long j_getSeparator(Frame *callerFrame);
	virtual unsigned long j_getPathSeparator(Frame *callerFrame);
	virtual unsigned long j_normalizeL(Frame *callerFrame);
	virtual unsigned long j_prefixLengthL(Frame *callerFrame);
	virtual unsigned long j_resolveLL(Frame *callerFrame);
	virtual unsigned long j_getDefaultParent(Frame *callerFrame);
	virtual unsigned long j_isAbsoluteL(Frame *callerFrame);
	virtual unsigned long j_resolveL(Frame *callerFrame);
	virtual unsigned long j_canonicalizeL(Frame *callerFrame);
	virtual unsigned long j_getBooleanAttributesL(Frame *callerFrame);
	virtual unsigned long j_checkAccessLZ(Frame *callerFrame);
	virtual unsigned long j_getLastModifiedTimeL(Frame *callerFrame);
	virtual unsigned long j_getLengthL(Frame *callerFrame);
	virtual unsigned long j_createFileExclusivelyL(Frame *callerFrame);
	virtual unsigned long j_deleteL(Frame *callerFrame);
	virtual unsigned long j_deleteOnExitL(Frame *callerFrame);
	virtual unsigned long j_listL(Frame *callerFrame);
	virtual unsigned long j_createDirectoryL(Frame *callerFrame);
	virtual unsigned long j_renameLL(Frame *callerFrame);
	virtual unsigned long j_setLastModifiedTimeLJ(Frame *callerFrame);
	virtual unsigned long j_setReadOnlyL(Frame *callerFrame);
	virtual unsigned long j_listRoots(Frame *callerFrame);
	virtual unsigned long j_compareLL(Frame *callerFrame);
	virtual unsigned long j_hashCodeL(Frame *callerFrame);

public:
	JIOFileSystem();
	virtual ~JIOFileSystem();
	
	virtual unsigned long runMethod(char *methodName, Frame *callerFrame);
	
	virtual char *javaToCString(unsigned long strRef);
};

class JavaIOLoader : public PackageLoader {
public:
	JavaIOLoader();
	virtual ~JavaIOLoader();
	
	virtual int handleClass(char *className);
	virtual Java *loadClass(char *className);
};

#endif