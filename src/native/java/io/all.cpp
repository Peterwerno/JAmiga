/*
 * File: java/io/all.cpp
 *
 * Implementation of native methods in the
 * java.io - package
 *
 * Version: 1.0
 * Author: Andre Doerffler, Peter Werno
 */

#include "all.h"
#include "native/java/lang/reflect.h"
#include "java_lang.h"
#include "monitor.h"

#include <string.h>
#include <debug.h>
#include <clib/dos_protos.h>
#include <clib/exec_protos.h>
#include <dos/dos.h>

#ifdef DEBUG
#define D(x) x
#else
#define D(x)
#endif

/*
 * JJJJJ III  OOO  FFFFF III L     EEEEE
 *     J  I  O   O F      I  L     E
 *     J  I  O   O FFF    I  L     EEE
 * J   J  I  O   O F      I  L     E
 *  JJJ  III  OOO  F     III LLLLL EEEEE
 */

JIOFile::JIOFile() {
	JavaStream *myStream = new JavaFileStream("java/io/File.class");
	load(myStream);
	delete myStream;
}

JIOFile::~JIOFile() {
	//Do nothing
}

unsigned long JIOFile::runMethod(char *methodName, Frame *callerFrame) {
	if(!(status & JAVA_STATUS_INITIALIZED)) initialize();
#ifdef JDEBUG
//	if(debug) {
		D( kprintf("Running JIOFile::%s\n", methodName) );
//	}
#endif

	if(!strcmp(methodName, "createInternal(Ljava/lang/String;)Z")) return j_createInternalL(callerFrame);
	if(!strcmp(methodName, "listRoots()[Ljava/io/File;")) return j_listRoots(callerFrame);
	if(!strcmp(methodName, "canReadInternal(Ljava/lang/String;)Z")) return j_canReadInternalL(callerFrame);
	if(!strcmp(methodName, "canWriteInternal(Ljava/lang/String;)Z")) return j_canWriteInternalL(callerFrame);
	if(!strcmp(methodName, "setReadOnlyInternal(Ljava/lang/String;)Z")) return j_setReadOnlyInternalL(callerFrame);
	if(!strcmp(methodName, "existsInternal(Ljava/lang/String;)Z")) return j_existsInternalL(callerFrame);
	if(!strcmp(methodName, "isFileInternal(Ljava/lang/String;)Z")) return j_isFileInternalL(callerFrame);
	if(!strcmp(methodName, "isDirectoryInternal(Ljava/lang/String;)Z")) return j_isDirectoryInternalL(callerFrame);
	if(!strcmp(methodName, "lengthInternal(Ljava/lang/String;)J")) return j_lengthInternalL(callerFrame);
	if(!strcmp(methodName, "lastModifiedInternal(Ljava/lang/String;)J")) return j_lastModifiedInternalL(callerFrame);
	if(!strcmp(methodName, "setLastModifiedInternal(Ljava/lang/String;J)Z")) return j_setLastModifiedInternalLJ(callerFrame);
	if(!strcmp(methodName, "deleteInternal(Ljava/lang/String;)Z")) return j_deleteInternalL(callerFrame);
	if(!strcmp(methodName, "mkdirInternal(Ljava/lang/String;)Z")) return j_mkdirInternalL(callerFrame);
	if(!strcmp(methodName, "renameToInternal(Ljava/lang/String;Ljava/lang/String;)Z")) return j_renameToInternalLL(callerFrame);
	if(!strcmp(methodName, "listInternal(Ljava/lang/String;)[Ljava/lang/String;")) return j_listInternalL(callerFrame);
	return Java::runMethod(methodName, callerFrame);
}

/* as all the native implemented methods in this
 * class receive a String-argument, this method
 * returns the same String as a C-String, so that
 * file-system-searches can be performed...
 *
 * attention, the CALLER must free the memory
 * of the string again!!!!
 */

char *Java::turnToCString(unsigned long hashRef) {
	ObjectInfo *objInf = globalObjectStack->getObjectInfo(hashRef);
	if(!objInf) return NULL;
	ObjectField *field = objInf->getField("<length>");
	if(!field) return NULL;
	unsigned long strLen = field->getLong();
	field = objInf->getField("<content>");
	if(!field) return NULL;
	unsigned short *content = (unsigned short *)field->getGeneric();

	char *retVal = new char[strLen+1];
	if(!retVal) return NULL;
	for(int i=0; i<strLen; i++) {
		retVal[i] = content[i];
	}
	retVal[strLen] = 0;
	return retVal;
}

/* j_createInternalL
 *
 * Create a new file.
 */

unsigned long JIOFile::j_createInternalL(Frame *callerFrame) {
	unsigned long strRef = callerFrame->pop();
	char *theStr = turnToCString(strRef);
	if(!theStr) return newException("java/io/IOException", callerFrame);

	BPTR handle = Open(theStr, MODE_NEWFILE);
	if(handle) Close(handle);

	callerFrame->push(handle?1L:0L);
	delete[] theStr;
	return 0L;
}

unsigned long JIOFile::j_canReadInternalL(Frame *callerFrame) {
	unsigned long strRef = callerFrame->pop();
	unsigned long me = callerFrame->pop();
	char *theStr = turnToCString(strRef);
	if(!theStr) return newException("java/io/IOException", callerFrame);

	BPTR lock = Lock(theStr, SHARED_LOCK);
	if(lock) {
		FileInfoBlock *fib = (FileInfoBlock *)AllocDosObject(DOS_FIB, TAG_DONE);
		if(fib) {
			Forbid();
			Examine(lock, fib);
			if(!IoErr()){
				callerFrame->push((fib->fib_Protection & FIBF_READ)?0L:1L);
			}
			Permit();
			FreeDosObject(DOS_FIB, fib);
		}
		UnLock(lock);
	}
	else callerFrame->push(0L);
	delete[] theStr;
	return 0L;
}

unsigned long JIOFile::j_canWriteInternalL(Frame *callerFrame) {
	unsigned long strRef = callerFrame->pop();
	unsigned long me = callerFrame->pop();
	char *theStr = turnToCString(strRef);
	if(!theStr) return newException("java/io/IOException", callerFrame);

	BPTR lock = Lock(theStr, SHARED_LOCK);
	if(lock) {
		FileInfoBlock *fib = (FileInfoBlock *)AllocDosObject(DOS_FIB, TAG_DONE);
		if(fib) {
			Forbid();
			Examine(lock, fib);
			if(!IoErr()){
				callerFrame->push((fib->fib_Protection & FIBF_WRITE)?0L:1L);
			}
			Permit();
			FreeDosObject(DOS_FIB, fib);
		}
		UnLock(lock);
	}
	else callerFrame->push(0L);
	return 0L;
}

unsigned long JIOFile::j_isFileInternalL(Frame *callerFrame) {
	unsigned long strRef = callerFrame->pop();
	unsigned long me = callerFrame->pop();
	char *theStr = turnToCString(strRef);
	if(!theStr) return newException("java/io/IOException", callerFrame);

	BPTR lock = Lock(theStr, SHARED_LOCK);
	if(lock) {
		FileInfoBlock *fib = (FileInfoBlock *)AllocDosObject(DOS_FIB, TAG_DONE);
		if(fib) {
			Forbid();
			Examine(lock, fib);
			if(!IoErr()){
				callerFrame->push((fib->fib_DirEntryType < 0)?1L:0L);
			}
			Permit();
			FreeDosObject(DOS_FIB, fib);
		}
		UnLock(lock);
	}
	else callerFrame->push(0L);
	delete[] theStr;
	return 0L;
}

unsigned long JIOFile::j_isDirectoryInternalL(Frame *callerFrame) {
	unsigned long strRef = callerFrame->pop();
	unsigned long me = callerFrame->pop();
	char *theStr = turnToCString(strRef);
	if(!theStr) return newException("java/io/IOException", callerFrame);

	BPTR lock = Lock(theStr, SHARED_LOCK);
	if(lock) {
		FileInfoBlock *fib = (FileInfoBlock *)AllocDosObject(DOS_FIB, TAG_DONE);
		if(fib) {
			Forbid();
			Examine(lock, fib);
			if(!IoErr()){
				callerFrame->push((fib->fib_DirEntryType >= 0)?1L:0L);
			}
			Permit();
			FreeDosObject(DOS_FIB, fib);
		}
		UnLock(lock);
	}
	else callerFrame->push(0L);
	delete[] theStr;
	return 0L;
}

unsigned long JIOFile::j_lengthInternalL(Frame *callerFrame) {
	unsigned long strRef = callerFrame->pop();
	unsigned long me = callerFrame->pop();
	char *theStr = turnToCString(strRef);
	if(!theStr) return newException("java/io/IOException", callerFrame);

	callerFrame->push(0L);	// Hi-Part of 64Bit LONG
	BPTR lock = Lock(theStr, SHARED_LOCK);
	if(lock) {
		FileInfoBlock *fib = (FileInfoBlock *)AllocDosObject(DOS_FIB, TAG_DONE);
		if(fib) {
			Forbid();
			Examine(lock, fib);
			if(!IoErr()){
				callerFrame->push(fib->fib_Size);
			}
			Permit();
			FreeDosObject(DOS_FIB, fib);
		}
		UnLock(lock);
	}
	else callerFrame->push(0L);
	delete[] theStr;
	return 0L;
}

unsigned long JIOFile::j_existsInternalL(Frame *callerFrame) {
	unsigned long strRef = callerFrame->pop();
	unsigned long me = callerFrame->pop();
	char *theStr = turnToCString(strRef);
	if(!theStr) return newException("java/io/IOException", callerFrame);

	BPTR lock = Lock(theStr, SHARED_LOCK);
	if(lock) {
		UnLock(lock);
		callerFrame->push(1L);
	}
	else callerFrame->push(0L);
	delete[] theStr;
	return 0L;
}

unsigned long JIOFile::j_deleteInternalL(Frame *callerFrame) {
	unsigned long strRef = callerFrame->pop();
	unsigned long me = callerFrame->pop();
	char *theStr = turnToCString(strRef);
	if(!theStr) return newException("java/io/IOException", callerFrame);

	if(DeleteFile(theStr) == DOSFALSE)
		callerFrame->push(0L);
	else
		callerFrame->push(1L);

	delete[] theStr;
	return 0L;
}

unsigned long JIOFile::j_mkdirInternalL(Frame *callerFrame) {
	unsigned long strRef = callerFrame->pop();
	unsigned long me = callerFrame->pop();
	char *theStr = turnToCString(strRef);
	if(!theStr) return newException("java/io/IOException", callerFrame);
	BPTR lock = CreateDir(theStr);
	if(lock) {
		UnLock(lock);
		callerFrame->push(1L);
	}
	else
		callerFrame->push(0L);


	delete[] theStr;
	return 0L;
}

unsigned long JIOFile::j_renameToInternalLL(Frame *callerFrame) {
	unsigned long strTo = callerFrame->pop();
	unsigned long strFrom = callerFrame->pop();
	unsigned long me = callerFrame->pop();
	char *fromStr = turnToCString(strFrom);
	if(!fromStr) return newException("java/io/IOException", callerFrame);
	char *toStr = turnToCString(strTo);
	if(!toStr) {
		delete[] fromStr;
		return newException("java/io/IOException", callerFrame);
	}
	if(Rename(fromStr, toStr) == DOSFALSE)
		callerFrame->push(0L);
	else
		callerFrame->push(1L);

	delete[] fromStr;
	delete[] toStr;
	return 0L;
}

unsigned long JIOFile::j_listRoots(Frame *callerFrame) {
	unsigned long me = callerFrame->pop();

	int count = 0;
	DosList *dl = LockDosList(LDF_VOLUMES|LDF_READ);

	while(dl = NextDosEntry(dl, LDF_VOLUMES)) {
		count++;
	}
	UnLockDosList(LDF_VOLUMES|LDF_READ);

	JArray *arrCl = (JArray *)globalClassStack->getClass("java/lang/reflect/Array");
	JString *strCl = (JString *)globalClassStack->getClass("java/lang/String");
	Java   *fileCl = globalClassStack->getClass("java/io/File");
	if(arrCl && strCl) {
		unsigned long arrRef = arrCl->aCreate("Ljava/io/File;", count);
		ObjectInfo *arrInf = globalObjectStack->getObjectInfo(arrRef);
		if(arrInf) {
			unsigned long *content = new unsigned long[count];
			if(content) {
				ObjectField *field = arrInf->getField("<size>");
				if(field) field->setLong(count);

				int pos = 0;
				dl = LockDosList(LDF_VOLUMES|LDF_READ);

				while((dl = NextDosEntry(dl, LDF_VOLUMES)) && (pos < count)) {
					unsigned char *dlName = (unsigned char *)BADDR(dl->dol_Name);
					char *realName = new char[dlName[0]+2];
					if(realName) {
						for(int i=0; i<dlName[0]; i++) realName[i] = dlName[i+1];
						realName[dlName[0]] = ':';
						realName[dlName[0]+1] = 0x00;

						unsigned long strRef = strCl->instantiate();
						strCl->initStringFromCString(strRef, realName);
						unsigned long fileRef = fileCl->instantiate();
						callerFrame->push(fileRef);
						callerFrame->push(strRef);
						unsigned long exc = fileCl->runMethod("<init>(Ljava/lang/String;)V", callerFrame);
						if(exc != 0L) {
							UnLockDosList(LDF_VOLUMES|LDF_READ);
							return exc;
						}

						content[pos++] = fileRef;
						delete[] realName;
					}
				}
				UnLockDosList(LDF_VOLUMES|LDF_READ);

				field = arrInf->getField("<content>");
				if(field) field->setGeneric((char *)content);
			}
		}
		callerFrame->push(arrRef);
	}
	else
		callerFrame->push(0xFF000000L);

	return 0L;
}

unsigned long JIOFile::j_setReadOnlyInternalL(Frame *callerFrame) {
	unsigned long strRef = callerFrame->pop();
	unsigned long me = callerFrame->pop();
	char *theStr = turnToCString(strRef);
	if(!theStr) return newException("java/io/IOException", callerFrame);

	callerFrame->push(1L);

	delete[] theStr;
	return 0L;
}

unsigned long JIOFile::j_lastModifiedInternalL(Frame *callerFrame) {
	unsigned long strRef = callerFrame->pop();
	unsigned long me = callerFrame->pop();
	char *theStr = turnToCString(strRef);
	if(!theStr) return newException("java/io/IOException", callerFrame);

	callerFrame->push(0L); // COME BACK !!!!
	callerFrame->push(0L);

	delete[] theStr;
	return 0L;
}

unsigned long JIOFile::j_setLastModifiedInternalLJ(Frame *callerFrame) {
	unsigned long loVal = callerFrame->pop();
	unsigned long hiVal = callerFrame->pop();
	unsigned long strRef = callerFrame->pop();
	unsigned long me = callerFrame->pop();
	char *theStr = turnToCString(strRef);
	if(!theStr) return newException("java/io/IOException", callerFrame);

	callerFrame->push(1L); // COME BACK !!!!

	delete[] theStr;
	return 0L;
}

unsigned long JIOFile::j_listInternalL(Frame *callerFrame) {
	unsigned long strRef = callerFrame->pop();
	unsigned long me = callerFrame->pop();
	char *theStr = turnToCString(strRef);
	if(!theStr) return newException("java/io/IOException", callerFrame);

	callerFrame->push(0xFF000000L);

	delete[] theStr;
	return 0L;
}


/*
 * JJJJJ III  OOO  FFFFF III L     EEEEE DDDD  EEEEE  SSSS  CCCC RRRR  III PPPP  TTTTT  OOO  RRRR
 *     J  I  O   O F      I  L     E     D   D E     S     C     R   R  I  P   P   T   O   O R   R
 *     J  I  O   O FFF    I  L     EEE   D   D EEE    SSS  C     RRRR   I  PPPP    T   O   O RRRR
 * J   J  I  O   O F      I  L     E     D   D E         S C     R   R  I  P       T   O   O R   R
 *  JJJ  III  OOO  F     III LLLLL EEEEE DDDD  EEEEE SSSS   CCCC R   R III P       T    OOO  R   R
 */

JIOFileDescriptor::JIOFileDescriptor() {
	JavaStream *myStream = new JavaFileStream("java/io/FileDescriptor.class");
	load(myStream);
	delete myStream;
}

JIOFileDescriptor::~JIOFileDescriptor() {
	// Do nothing ?!?!
}

unsigned long JIOFileDescriptor::runMethod(char *methodName, Frame *callerFrame) {
	if(!(status & JAVA_STATUS_INITIALIZED)) initialize();
#ifdef JDEBUG
//	if(debug) {
		D( kprintf("Running JIOFileDescriptor::%s\n", methodName) );
//	}
#endif

	if(!strcmp(methodName, "syncInternal(I)V")) return j_syncInternalI(callerFrame);
	if(!strcmp(methodName, "validInternal(I)Z")) return j_validInternalI(callerFrame);
	return Java::runMethod(methodName, callerFrame);
}

/* j_syncInternal
 *
 * not required, Amiga syncs automatically
 */

unsigned long JIOFileDescriptor::j_syncInternalI(Frame *callerFrame) {
	unsigned long intVal = callerFrame->pop();
	unsigned long me = callerFrame->pop();

	return 0L;
}

/* j_validInternal
 *
 * ???
 */

unsigned long JIOFileDescriptor::j_validInternalI(Frame *callerFrame) {
	unsigned long intVal = callerFrame->pop();
	unsigned long me = callerFrame->pop();

	int *result = (int *)sendMessage(MESSAGE_TYPE_CHECKHANDLE, intVal, NULL);
	if(result) {
		callerFrame->push((long)*result);
		delete result;
	}
	else
		callerFrame->push(0L);
	return 0L;
}

/*
 * JJJJJ III  OOO  FFFFF III L     EEEEE III N   N PPPP  U   U TTTTT  SSSS TTTTT RRRR  EEEEE  AAA  M   M
 *     J  I  O   O F      I  L     E      I  NN  N P   P U   U   T   S       T   R   R E     A   A MM MM
 *     J  I  O   O FFF    I  L     EEE    I  N N N PPPP  U   U   T    SSS    T   RRRR  EEE   AAAAA M M M
 * J   J  I  O   O F      I  L     E      I  N  NN P     U   U   T       S   T   R   R E     A   A M   M
 *  JJJ  III  OOO  F     III LLLLL EEEEE III N   N P      UUU    T   SSSS    T   R   R EEEEE A   A M   M
 */

JIOFileInputStream::JIOFileInputStream() {
	JavaStream *myStream = new JavaFileStream("java/io/FileInputStream.class");
	load(myStream);
	delete myStream;
}

JIOFileInputStream::~JIOFileInputStream() {
	// Do nothing
}

unsigned long JIOFileInputStream::runMethod(char *methodName, Frame *callerFrame) {
	if(!(status & JAVA_STATUS_INITIALIZED)) initialize();
#ifdef JDEBUG
//	if(debug) {
		D( kprintf("Running JIOFileInputStream::%s\n", methodName) );
//	}
#endif
	if(!strcmp(methodName, "getFileLength(I)J")) return j_getFileLengthI(callerFrame);
	if(!strcmp(methodName, "skipInternal(IJ)J")) return j_skipInternalIJ(callerFrame);
	if(!strcmp(methodName, "readInternal(I[BII)I")) return j_readInternalIABII(callerFrame);
	if(!strcmp(methodName, "open(Ljava/lang/String;)I")) return j_openL(callerFrame);
	if(!strcmp(methodName, "closeInternal(I)V")) return j_closeInternalI(callerFrame);
	return Java::runMethod(methodName, callerFrame);
}

unsigned long JIOFileInputStream::j_getFileLengthI(Frame *callerFrame) {
	unsigned long handle = callerFrame->pop();
	unsigned long me = callerFrame->pop();

	unsigned long *result = (unsigned long *)sendMessage(MESSAGE_TYPE_FILESIZE, handle, NULL);
	callerFrame->push(0L);
	if(result) {
		callerFrame->push(*result);
		delete result;
	}
	else
		callerFrame->push(0L);
	return 0L;
}

unsigned long JIOFileInputStream::j_skipInternalIJ(Frame *callerFrame) {
	unsigned long longLo = callerFrame->pop();
	unsigned long longHi = callerFrame->pop();
	unsigned long handle = callerFrame->pop();
	unsigned long me = callerFrame->pop();

	unsigned long *result = (unsigned long *)sendMessage(MESSAGE_TYPE_FILESKIP, handle, NULL, longLo);

	callerFrame->push(0L);
	if(result) {
		callerFrame->push(*result);
		delete result;
	}
	else
		callerFrame->push(0L);
	return 0L;
}

unsigned long JIOFileInputStream::j_readInternalIABII(Frame *callerFrame) {
	unsigned long length = callerFrame->pop();
	unsigned long offset = callerFrame->pop();
	unsigned long arrRef = callerFrame->pop();
	unsigned long handle = callerFrame->pop();
	unsigned long me = callerFrame->pop();

	ObjectInfo *arrInf = globalObjectStack->getObjectInfo(arrRef);
	if(!arrInf) return newException("java/lang/NullPointerException", callerFrame);
	ObjectField *field = arrInf->getField("<size>");
	if(!field) return newException("java/lang/NullPointerException", callerFrame);
	unsigned long arrSize = field->getLong();
	field = arrInf->getField("<content>");
	if(!field) return newException("java/lang/NullPointerException", callerFrame);
	char *content = (char *)field->getGeneric();

	if((offset >= arrSize) || ((offset+length) > arrSize))
		return newException("java/lang/ArrayIndexOutOfBoundsException", callerFrame);

	unsigned long *result = (unsigned long *)sendMessage(MESSAGE_TYPE_FILEREAD, handle, (char *)&content[offset], length);
	if(result) {
		callerFrame->push(*result);
		delete result;
	}
	else
		callerFrame->push(0L);
	return 0L;
}

unsigned long JIOFileInputStream::j_openL(Frame *callerFrame) {
	unsigned long strRef = callerFrame->pop();
	unsigned long me = callerFrame->pop();
	char *theStr = turnToCString(strRef);
	if(!theStr) return newException("java/io/IOException", callerFrame);

	int *result = (int *)sendMessage(MESSAGE_TYPE_OPENFILEREAD, 0L, theStr);
	unsigned long retVal = 0L;
	if(result) {
		if(*result == -1)
			retVal = newException("java/io/FileNotFoundException", callerFrame);
		else
			callerFrame->push(*result);
		delete result;
	}
	else retVal = newException("java/io/FileNotFoundException", callerFrame);

	delete[] theStr;
	return retVal;
}

unsigned long JIOFileInputStream::j_closeInternalI(Frame *callerFrame) {
	unsigned long handle = callerFrame->pop();
	unsigned long me = callerFrame->pop();

	void *result = sendMessage(MESSAGE_TYPE_CLOSEFILE, handle, NULL);

	return 0L;
}

/*
 * JJJJJ III  OOO  FFFFF III L     EEEEE  OOO  U   U TTTTT PPPP  U   U TTTTT  SSSS TTTTT RRRR  EEEEE  AAA  M   M
 *     J  I  O   O F      I  L     E     O   O U   U   T   P   P U   U   T   S       T   R   R E     A   A MM MM
 *     J  I  O   O FFF    I  L     EEE   O   O U   U   T   PPPP  U   U   T    SSS    T   RRRR  EEE   AAAAA M M M
 * J   J  I  O   O F      I  L     E     O   O U   U   T   P     U   U   T       S   T   R   R E     A   A M   M
 *  JJJ  III  OOO  F     III LLLLL EEEEE  OOO   UUU    T   P      UUU    T   SSSS    T   R   R EEEEE A   A M   M
 */

JIOFileOutputStream::JIOFileOutputStream() {
	JavaStream *myStream = new JavaFileStream("java/io/FileOutputStream.class");
	load(myStream);
	delete myStream;
}

JIOFileOutputStream::~JIOFileOutputStream() {
	// Do nothing!
}

unsigned long JIOFileOutputStream::runMethod(char *methodName, Frame *callerFrame) {
	if(!(status & JAVA_STATUS_INITIALIZED)) initialize();
#ifdef JDEBUG
//	if(debug) {
		D( kprintf("Running JIOFileOutputStream::%s\n", methodName) );
//	}
#endif

	if(!strcmp(methodName, "writeInternal(I[BII)V")) return j_writeInternalIABII(callerFrame);
	if(!strcmp(methodName, "open(Ljava/lang/String;Z)I")) return j_openLZ(callerFrame);
	if(!strcmp(methodName, "closeInternal(I)V")) return j_closeInternalI(callerFrame);
	return Java::runMethod(methodName, callerFrame);
}

unsigned long JIOFileOutputStream::j_writeInternalIABII(Frame *callerFrame) {
	unsigned long length = callerFrame->pop();
	unsigned long offset = callerFrame->pop();
	unsigned long arrRef = callerFrame->pop();
	unsigned long handle = callerFrame->pop();
	unsigned long me     = callerFrame->pop();

	ObjectInfo *arrInf = globalObjectStack->getObjectInfo(arrRef);
	if(!arrInf) return newException("java/lang/NullPointerException", callerFrame);
	ObjectField *field = arrInf->getField("<size>");
	if(!field) return newException("java/lang/NullPointerException", callerFrame);
	unsigned long arrSize = field->getLong();
	field = arrInf->getField("<content>");
	if(!field) return newException("java/lang/NullPointerException", callerFrame);
	char *content = (char *)field->getGeneric();

	if((offset >= arrSize) || ((offset+length) > arrSize))
		return newException("java/lang/ArrayIndexOutOfBoundsException", callerFrame);

	unsigned long *result = (unsigned long *)sendMessage(MESSAGE_TYPE_FILEWRITE, handle, (char *)&content[offset], length);
	unsigned long retVal = 0L;
	if(result) {
		if(*result != 0) retVal = newException("java/io/IOException", callerFrame);
		delete result;
	}
	return retVal;
}

unsigned long JIOFileOutputStream::j_openLZ(Frame *callerFrame) {
	unsigned long append = callerFrame->pop();
	unsigned long strRef = callerFrame->pop();
	unsigned long me     = callerFrame->pop();
	char *theStr = turnToCString(strRef);
	if(!theStr) return newException("java/lang/NullPointerException", callerFrame);

	int *result = (int *)sendMessage(append?MESSAGE_TYPE_OPENFILEAPPEND:MESSAGE_TYPE_OPENFILEREAD, 0L, theStr);
	unsigned long retVal = 0L;

	if(result) {
		if(*result == -1)
			retVal = newException("java/io/FileNotFoundException", callerFrame);
		else
			callerFrame->push(*result);
		delete result;
	}
	else retVal = newException("java/io/FileNotFoundException", callerFrame);
	delete[] theStr;
	return retVal;
}

unsigned long JIOFileOutputStream::j_closeInternalI(Frame *callerFrame) {
	unsigned long handle = callerFrame->pop();
	unsigned long me     = callerFrame->pop();

	void *result = sendMessage(MESSAGE_TYPE_CLOSEFILE, handle, NULL);

	return 0L;
}

/*
 * JJJJJ III  OOO   OOO  BBBB  JJJJJ EEEEE  CCCC TTTTT  OOO  U   U TTTTT PPPP  U   U TTTTT  SSSS TTTTT RRRR  EEEEE  AAA  M   M
 *     J  I  O   O O   O B   B     J E     C       T   O   O U   U   T   P   P U   U   T   S       T   R   R E     A   A MM MM
 *     J  I  O   O O   O BBBB      J EEE   C       T   O   O U   U   T   PPPP  U   U   T    SSS    T   RRRR  EEE   AAAAA M M M
 * J   J  I  O   O O   O B   B J   J E     C       T   O   O U   U   T   P     U   U   T       S   T   R   R E     A   A M   M
 *  JJJ  III  OOO   OOO  BBBB   JJJ  EEEEE  CCCC   T    OOO   UUU    T   P      UUU    T   SSSS    T   R   R EEEEE A   A M   M
 */

JIOObjectInputStream::JIOObjectInputStream() {
	JavaStream *myStream = new JavaFileStream("java/io/ObjectInputStream.class");
	load(myStream);
	delete myStream;
}

JIOObjectInputStream::~JIOObjectInputStream() {
	// Do nothing !!!
}

unsigned long JIOObjectInputStream::runMethod(char *methodName, Frame *callerFrame) {
	if(!(status & JAVA_STATUS_INITIALIZED)) initialize();
#ifdef JDEBUG
//	if(debug) {
		D( kprintf("Running JIOObjectInputStream::%s\n", methodName) );
//	}
#endif

	if(!strcmp(methodName, "currentClassLoader(Ljava/lang/SecurityManager;)Ljava/lang/ClassLoader;")) return j_currentClassLoaderL(callerFrame);
	if(!strcmp(methodName, "allocateObject(Ljava/lang/Class;)Ljava/lang/Object;")) return j_allocateObjectL(callerFrame);
	if(!strcmp(methodName, "callConstructor(Ljava/lang/Class;Ljava/lang/Object;)V")) return j_callConstructorLL(callerFrame);
	return Java::runMethod(methodName, callerFrame);
}

unsigned long JIOObjectInputStream::j_currentClassLoaderL(Frame *callerFrame) {
	unsigned long smRef = callerFrame->pop();
	// COME BACK !!!!
	ObjectInfo *objInf = globalObjectStack->getObjectInfo(classHashRef);
	if(!objInf) return newException("java/lang/VirtualMachineError", callerFrame);
	ObjectField *field = objInf->getField("<classloader>");
	if(!field) return newException("java/lang/VirtualMachineError", callerFrame);
	callerFrame->push(field->getLong());
	return 0L;
}

unsigned long JIOObjectInputStream::j_allocateObjectL(Frame *callerFrame) {
	unsigned long clazz = callerFrame->pop();
	unsigned long me    = callerFrame->pop();

	// Obtain Class-Name first!
	ObjectInfo *clsInf = globalObjectStack->getObjectInfo(clazz);
	if(!clsInf) return newException("java/lang/NullPointerException", callerFrame);
	ObjectField *field = clsInf->getField("<classname>");
	if(!field) return newException("java/lang/NullPointerException", callerFrame);

	char *clsName = field->getGeneric();

	// Now get the Class Handler and instantiate
	// the class !!!
	Java *clsHndl = globalClassStack->getClass(clsName);
	if(!clsHndl) return newException("java/lang/NoClassDefFoundError", callerFrame);

	unsigned long obj = clsHndl->instantiate();
	callerFrame->push(obj);

	return 0L;
}

unsigned long JIOObjectInputStream::j_callConstructorLL(Frame *callerFrame) {
	unsigned long objRef = callerFrame->pop();
	unsigned long clsRef = callerFrame->pop();
	unsigned long me     = callerFrame->pop();

	ObjectInfo *objInf = globalObjectStack->getObjectInfo(objRef);
	if(!objInf) return newException("java/lang/NullPointerException", callerFrame);
	Java *clsHndl = objInf->getClassHandler();
	if(!clsHndl) return newException("java/lang/VirtualMachineError", callerFrame);

	callerFrame->push(objRef);
	return clsHndl->runMethod("<init>()V", callerFrame);
}

/*
 * JJJJJ III  OOO  RRRR   AAA  N   N DDDD   OOO  M   M  AAA   CCCC  CCCC EEEEE  SSSS  SSSS FFFFF III L     EEEEE
 *     J  I  O   O R   R A   A NN  N D   D O   O MM MM A   A C     C     E     S     S     F      I  L     E
 *     J  I  O   O RRRR  AAAAA N N N D   D O   O M M M AAAAA C     C     EEE    SSS   SSS  FFF    I  L     EEE
 * J   J  I  O   O R   R A   A N  NN D   D O   O M   M A   A C     C     E         S     S F      I  L     E
 *  JJJ  III  OOO  R   R A   A N   N DDDD   OOO  M   M A   A  CCCC  CCCC EEEEE SSSS  SSSS  F     III LLLLL EEEEE
 */

JIORandomAccessFile::JIORandomAccessFile() {
	JavaStream *myStream = new JavaFileStream("java/io/RandomAccessFile.class");
	load(myStream);
	delete myStream;

	in  = (JIOFileInputStream *)globalClassStack->getClass("java/io/FileInputStream");
	out = (JIOFileOutputStream *)globalClassStack->getClass("java/io/FileOutputStream");
}

JIORandomAccessFile::~JIORandomAccessFile() {
	// Do nothing !!!!
}

unsigned long JIORandomAccessFile::runMethod(char *methodName, Frame *callerFrame) {
	if(!(status & JAVA_STATUS_INITIALIZED)) initialize();
#ifdef JDEBUG
//	if(debug) {
		D( kprintf("Running JIORandomAccessFile::%s\n", methodName) );
//	}
#endif

	if(!strcmp(methodName, "open(Ljava/lang/String;Z)I")) return j_openLZ(callerFrame);
	if(!strcmp(methodName, "closeInternal(I)V")) return j_closeInternalI(callerFrame);
	if(!strcmp(methodName, "getFilePointerInternal(I)J")) return j_getFilePointerInternalI(callerFrame);
	if(!strcmp(methodName, "lengthInternal(I)J")) return j_lengthInternalI(callerFrame);
	if(!strcmp(methodName, "seekInternal(IJ)V")) return j_seekInternalIJ(callerFrame);
	if(!strcmp(methodName, "setLengthInternal(IJ)V")) return j_setLengthInternalIJ(callerFrame);
	if(!strcmp(methodName, "readInternal(I[BII)I")) return j_readInternalIABII(callerFrame);
	if(!strcmp(methodName, "skipInternal(II)I")) return j_skipInternalII(callerFrame);
	if(!strcmp(methodName, "writeInternal(I[BII)V")) return j_writeInternalIABII(callerFrame);
	return Java::runMethod(methodName, callerFrame);
}

unsigned long JIORandomAccessFile::j_openLZ(Frame *callerFrame) {
	unsigned long readonly = callerFrame->pop();
	unsigned long strRef = callerFrame->pop();
	unsigned long me = callerFrame->pop();
	char *theStr = turnToCString(strRef);
	if(!theStr) return newException("java/io/IOException", callerFrame);

	int *result = (int *)sendMessage(readonly?MESSAGE_TYPE_OPENFILEREAD:MESSAGE_TYPE_OPENFILERW, 0L, theStr);
	unsigned long retVal = 0L;
	if(result) {
		if(*result == -1)
			retVal = newException("java/io/FileNotFoundException", callerFrame);
		else
			callerFrame->push(*result);
		delete result;
	}
	else retVal = newException("java/io/FileNotFoundException", callerFrame);

	delete[] theStr;
	return retVal;
}

unsigned long JIORandomAccessFile::j_closeInternalI(Frame *callerFrame) {
	return in->runMethod("closeInternal(I)V", callerFrame);
}

unsigned long JIORandomAccessFile::j_getFilePointerInternalI(Frame *callerFrame) {
	unsigned long handle = callerFrame->pop();
	unsigned long me = callerFrame->pop();

	unsigned long *result = (unsigned long *)sendMessage(MESSAGE_TYPE_FILEGETPOS, handle, NULL);
	if(result) {
		callerFrame->push(0L);
		callerFrame->push(*result);
		delete result;
	}
	else return newException("java/io/IOException", callerFrame);
	return 0L;
}

unsigned long JIORandomAccessFile::j_lengthInternalI(Frame *callerFrame) {
	return in->runMethod("getFileLength(I)J", callerFrame);
}

unsigned long JIORandomAccessFile::j_seekInternalIJ(Frame *callerFrame) {
	unsigned long posLo = callerFrame->pop();
	unsigned long posHi = callerFrame->pop();
	unsigned long handle= callerFrame->pop();
	unsigned long me = callerFrame->pop();

	unsigned long *result = (unsigned long *)sendMessage(MESSAGE_TYPE_FILESETPOS, handle, NULL, posLo);
	if(result) {
		delete result;
	}
	else return newException("java/io/IOException", callerFrame);
	return 0L;
}

unsigned long JIORandomAccessFile::j_setLengthInternalIJ(Frame *callerFrame) {
	unsigned long lenLo = callerFrame->pop();
	unsigned long lenHi = callerFrame->pop();
	unsigned long handle= callerFrame->pop();
	unsigned long me = callerFrame->pop();

	unsigned long *result = (unsigned long *)sendMessage(MESSAGE_TYPE_FILESETLEN, handle, NULL, lenLo);

	if(result) {
		delete result;
	}
	else return newException("java/io/IOException", callerFrame);
	return 0L;
}

unsigned long JIORandomAccessFile::j_readInternalIABII(Frame *callerFrame) {
	return in->runMethod("readInternal(I[BII)I", callerFrame);
}

unsigned long JIORandomAccessFile::j_skipInternalII(Frame *callerFrame) {
	return in->runMethod("skipInternal(II)I", callerFrame);
}

unsigned long JIORandomAccessFile::j_writeInternalIABII(Frame *callerFrame) {
	return out->runMethod("writeInternal(I[BII)V", callerFrame);
}

/*
 * JJJJJ III  OOO  V   V M   M  OOO  BBBB  JJJJJ EEEEE  CCCC TTTTT  SSSS TTTTT RRRR  EEEEE  AAA  M   M
 *     J  I  O   O V   V MM MM O   O B   B     J E     C       T   S       T   R   R E     A   A MM MM
 *     J  I  O   O V   V M M M O   O BBBB      J EEE   C       T    SSS    T   RRRR  EEE   AAAAA M M M
 * J   J  I  O   O  V V  M   M O   O B   B J   J E     C       T       S   T   R   R E     A   A M   M
 *  JJJ  III  OOO    V   M   M  OOO  BBBB   JJJ  EEEEE  CCCC   T   SSSS    T   R   R EEEEE A   A M   M
 */

JIOVMObjectStream::JIOVMObjectStream() {
	JavaStream *myStream = new JavaFileStream("java/io/VMObjectStream.class");
	load(myStream);
	delete myStream;
}

JIOVMObjectStream::~JIOVMObjectStream() {
	// Do nothing
}

unsigned long JIOVMObjectStream::runMethod(char *methodName, Frame *callerFrame) {
	if(!(status & JAVA_STATUS_INITIALIZED)) initialize();
#ifdef JDEBUG
	if(debug) {
		D( kprintf("Running JIOVMObjectStream::%s\n", methodName) );
	}
#endif

	if(!strcmp(methodName, "hasClassInitializer(Ljava/lang/Class;)Z")) return j_hasClassInitializerL(callerFrame);
	return Java::runMethod(methodName, callerFrame);
}

unsigned long JIOVMObjectStream::j_hasClassInitializerL(Frame *callerFrame) {
	unsigned long clRef = callerFrame->pop();
	callerFrame->push(0L);	// COME BACK !!!!
	return 0L;
}

/*
 * JJJJJ N   N III  OOO  M   M  AAA  PPPP  PPPP  EEEEE DDDD  BBBB  Y   Y TTTTT EEEEE BBBB  U   U FFFFF FFFFF EEEEE RRRR
 *     J NN  N  I  O   O MM MM A   A P   P P   P E     D   D B   B Y   Y   T   E     B   B U   U F     F     E     R   R
 *     J N N N  I  O   O M M M AAAAA PPPP  PPPP  EEE   D   D BBBB   YYY    T   EEE   BBBB  U   U FFF   FFF   EEE   RRRR
 * J   J N  NN  I  O   O M   M A   A P     P     E     D   D B   B   Y     T   E     B   B U   U F     F     E     R   R
 *  JJJ  N   N III  OOO  M   M A   A P     P     EEEEE DDDD  BBBB    Y     T   EEEEE BBBB   UUU  F     F     EEEEE R   R
 */

JNIOMappedByteBuffer::JNIOMappedByteBuffer() {
	JavaStream *myStream = new JavaFileStream("java/nio/MappedByteBuffer.class");
	load(myStream);
	delete myStream;
}

JNIOMappedByteBuffer::~JNIOMappedByteBuffer() {
	// Do nothing !!!
}

unsigned long JNIOMappedByteBuffer::runMethod(char *methodName, Frame *callerFrame) {
	if(!(status & JAVA_STATUS_INITIALIZED)) initialize();
#ifdef JDEBUG
	if(debug) {
		D( kprintf("Running JNIOMappedByteBuffer::%s\n", methodName) );
	}
#endif

	if(!strcmp(methodName, "sync()V")) return j_sync(callerFrame);
	return Java::runMethod(methodName, callerFrame);
}

unsigned long JNIOMappedByteBuffer::j_sync(Frame *callerFrame) {
	// Do nothing (COME BACK !!!! ????)

	return 0L;
}