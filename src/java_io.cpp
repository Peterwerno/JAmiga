/*
 * java_io.cpp
 *
 * This implements the native methods of the
 * Java-Package java.io.*
 * Some of the more frequently used classes will
 * actually be COMPLETELY natively coded **
 *
 * Author: Peter Werno
 * Version: 1.0
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

#include <clib/exec_protos.h>
#include <clib/alib_protos.h>
#include <clib/dos_protos.h>
#include <dos/dostags.h>
#include <dos/dosextens.h>

#include "java_lang.h"
#include "java_io.h"
#include "JavaStream.h"
#include "monitor.h"

/*
 * JJJJJ  AAA  V   V  AAA      III  OOO      L      OOO   AAA  DDDD  EEEEE RRRR
 *     J A   A V   V A   A      I  O   O     L     O   O A   A D   D E     R   R
 *     J AAAAA V   V AAAAA      I  O   O     L     O   O AAAAA D   D EEE   RRRR
 * J   J A   A  V V  A   A      I  O   O     L     O   O A   A D   D E     R   R
 *  JJJ  A   A   V   A   A ___ III  OOO  ___ LLLLL  OOO  A   A DDDD  EEEEE R   R
 */
//<

JavaIOLoader::JavaIOLoader() {
	// Don't do nothing
}

JavaIOLoader::~JavaIOLoader() {
	// Don't do nothing
}

int JavaIOLoader::handleClass(char *className) {
#ifdef JDEBUG
	if(debug) {
		Forbid();
		printf("Requesting class: %s\n", className);
		Permit();
	}
#endif
	if(!strcmp(className, "java/io/FileDescriptor")) return 1;
	if(!strcmp(className, "java/io/FileInputStream")) return 1;
	if(!strcmp(className, "java/io/FileOutputStream")) return 1;
	if(!strcmp(className, "java/io/FileSystem")) return 1;
	if(!strcmp(className, "java/io/ObjectInputStream")) return 1;
	if(!strcmp(className, "java/io/ObjectOutputStream")) return 1;
	if(!strcmp(className, "java/io/ObjectStreamClass")) return 1;
	if(!strcmp(className, "java/io/RandomAccessFile")) return 1;
	if(!strcmp(className, "java/io/Win32FileSystem")) return 1;
	if(!strcmp(className, "java/io/WinNTFileSystem")) return 1;
	return 0;
}

Java *JavaIOLoader::loadClass(char *className) {
#ifdef JDEBUG
	if(debug) {
		Forbid();
		printf("Requesting Class From IO Package: %s\n", className);
		Permit();
	}
#endif
	if(!strcmp(className, "java/io/FileDescriptor")) return new JIOFileDescriptor();
	if(!strcmp(className, "java/io/FileInputStream")) return new JIOFileInputStream();
	if(!strcmp(className, "java/io/FileOutputStream")) return new JIOFileOutputStream();
	if(!strcmp(className, "java/io/FileSystem")) return new JIOFileSystem();
	return NULL;
}

//>
/*
 * JJJJJ III  OOO  FFFFF III L     EEEEE DDDD  EEEEE  SSSS  CCCC RRRR  III PPPP  TTTTT  OOO  RRRR
 *     J  I  O   O F      I  L     E     D   D E     S     C     R   R  I  P   P   T   O   O R   R
 *     J  I  O   O FFF    I  L     EEE   D   D EEE    SSS  C     RRRR   I  PPPP    T   O   O RRRR
 * J   J  I  O   O F      I  L     E     D   D E         S C     R   R  I  P       T   O   O R   R
 *  JJJ  III  OOO  F     III LLLLL EEEEE DDDD  EEEEE SSSS   CCCC R   R III P       T    OOO  R   R
 */
//<

JIOFileDescriptor::JIOFileDescriptor() {
	JavaStream *myStream = new JavaFileStream("java/io/FileDescriptor.class");
	load(myStream);
	delete myStream;
}

JIOFileDescriptor::~JIOFileDescriptor() {
	// Do nothing ?!
}

unsigned long JIOFileDescriptor::runMethod(char *methodName, Frame *callerFrame) {
	if((status & JAVA_STATUS_INITIALIZED)==0) initialize();
	if(!strcmp(methodName, "<clinit>()V")) return j_clinit(callerFrame);
	if(!strcmp(methodName, "<init>()V")) return j_init(callerFrame);
	if(!strcmp(methodName, "<init>(I)V")) return j_initI(callerFrame);
	if(!strcmp(methodName, "valid()Z")) return j_valid(callerFrame);
	if(!strcmp(methodName, "sync()V")) return j_sync(callerFrame);
	if(!strcmp(methodName, "initIDs()V")) return j_initIDs(callerFrame);
	return Java::runMethod(methodName, callerFrame);
}

/* j_clinit
 *
 * Overwritten, because real-one causes probs!
 */

unsigned long JIOFileDescriptor::j_clinit(Frame *callerFrame) {
	ObjectInfo *objInf = globalObjectStack->getObjectInfo(classHashRef);
	if(objInf) {
		ObjectField *field = objInf->getField("err");
		if(field) field->setLong(0xFF000000L);
		field = objInf->getField("in");
		if(field) field->setLong(0xFF000000L);
		field = objInf->getField("out");
		if(field) field->setLong(0xFF000000L);
	}
	return 0L;
}

/* j_init
 *
 * Overwritten, because real-one causes probs!
 */

unsigned long JIOFileDescriptor::j_init(Frame *callerFrame) {
	unsigned long me = callerFrame->pop();
	ObjectInfo *objInf = globalObjectStack->getObjectInfo(me);
	if(objInf) {
		ObjectField *field = objInf->getField("fd");
		if(field) field->setLong(-1L);
		return 0L;
	}
	else
		return newException("java/lang/NullPointerException", callerFrame);
}

/* j_initI
 *
 * Overwritten, because real-one causes probs!
 */

unsigned long JIOFileDescriptor::j_initI(Frame *callerFrame) {
	unsigned long newFd = callerFrame->pop();
	unsigned long me = callerFrame->pop();
	ObjectInfo *objInf = globalObjectStack->getObjectInfo(me);
	if(objInf) {
		ObjectField *field = objInf->getField("fd");
		if(field) field->setLong(newFd);
		return 0L;
	}
	else
		return newException("java/lang/NullPointerException", callerFrame);
}

/* j_valid
 *
 * Overwritten, because real-one causes probs!
 */

unsigned long JIOFileDescriptor::j_valid(Frame *callerFrame) {
	unsigned long me = callerFrame->pop();
	ObjectInfo *objInf = globalObjectStack->getObjectInfo(me);
	if(objInf) {
		int myHandle = -1;
		ObjectField *field = objInf->getField("fd");
		if(field) myHandle = field->getLong();

		if(myHandle != -1) {
			FILE *myFileHandle = globalFileStack->getFileHandle(myHandle);
			callerFrame->push(myFileHandle?1L:0L);
		}
		else
			callerFrame->push(0L);
		return 0L;
	}
	else
		return newException("java/lang/NullPointerException", callerFrame);
}

/* j_sync
 *
 * Synchronize this stuff ?!?!
 */

unsigned long JIOFileDescriptor::j_sync(Frame *callerFrame) {
	unsigned long me = callerFrame->pop();
	return 0L;
}

/* j_initIDs
 *
 * hmmm . no idea !!!
 */

unsigned long JIOFileDescriptor::j_initIDs(Frame *callerFrame) {
	return 0L;
}

//>
/*
 * JJJJJ III  OOO  FFFFF III L     EEEEE III N   N PPPP  U   U TTTTT  SSSS TTTTT RRRR  EEEEE  AAA  M   M
 *     J  I  O   O F      I  L     E      I  NN  N P   P U   U   T   S       T   R   R E     A   A MM MM
 *     J  I  O   O FFF    I  L     EEE    I  N N N PPPP  U   U   T    SSS    T   RRRR  EEE   AAAAA M M M
 * J   J  I  O   O F      I  L     E      I  N  NN P     U   U   T       S   T   R   R E     A   A M   M
 *  JJJ  III  OOO  F     III LLLLL EEEEE III N   N P      UUU    T   SSSS    T   R   R EEEEE A   A M   M
 */
//<

JIOFileInputStream::JIOFileInputStream() {
	JavaStream *myStream = new JavaFileStream("java/io/FileInputStream.class");
	load(myStream);
	delete myStream;
}

JIOFileInputStream::JIOFileInputStream(int noload) : Java() {
	// Do nothing here !!!!
}

JIOFileInputStream::~JIOFileInputStream() {
	// Do nothing ?!
}

unsigned long JIOFileInputStream::runMethod(char *methodName, Frame *callerFrame) {
	if((status & JAVA_STATUS_INITIALIZED)==0) initialize();
#ifdef JDEBUG
	if(debug) {
		Forbid();
		printf("Running FileInputStream::%s\n", methodName);
		Permit();
	}
#endif
	if(!strcmp(methodName, "<init>(Ljava/lang/String;)V")) return j_initL(callerFrame);
	if(!strcmp(methodName, "<init>(Ljava/io/File;)V")) return j_initL2(callerFrame);
	if(!strcmp(methodName, "open(Ljava/lang/String;)V")) return j_openL(callerFrame);
	if(!strcmp(methodName, "read()I")) return j_read(callerFrame);
	if(!strcmp(methodName, "readBytes([BII)I")) return j_readBytesABII(callerFrame);
	if(!strcmp(methodName, "skip(J)J")) return j_skipJ(callerFrame);
	if(!strcmp(methodName, "available()I")) return j_available(callerFrame);
	if(!strcmp(methodName, "close()V")) return j_close(callerFrame);
	if(!strcmp(methodName, "finalize()V")) return j_finalize(callerFrame);
	if(!strcmp(methodName, "initIDs()V")) return j_initIDs(callerFrame);
	return Java::runMethod(methodName, callerFrame);
}

unsigned long JIOFileInputStream::instantiate() {
	unsigned long ref = Java::instantiate();
	ObjectInfo *objInf = globalObjectStack->getObjectInfo(ref);
	if(objInf) {
		objInf->addField("<FILE>", "G");
	}

	return ref;
}

/* j_initL
 *
 * Overwritten, as original causes trouble!
 */

unsigned long JIOFileInputStream::j_initL(Frame *callerFrame) {
	unsigned long strRef = callerFrame->pop();
	unsigned long me = callerFrame->pop();

	ObjectInfo *objInf = globalObjectStack->getObjectInfo(me);
	if(objInf) {
		Java *clPtr = objInf->getClassHandler();
		if(clPtr) {
			callerFrame->push(me);
			callerFrame->push(strRef);
			return clPtr->runMethod("open(Ljava/lang/String;)V", callerFrame);
		}
		else
			return newException("java/lang/NullPointerException", callerFrame);
	}
	else
		return newException("java/lang/NullPointerException", callerFrame);
}

/* j_initL2
 *
 * Overwritten, as original causes trouble!
 * This one gets a FILE object as parameter.
 * Needs to separate out the filename here...
 */

unsigned long JIOFileInputStream::j_initL2(Frame *callerFrame) {
	unsigned long fileRef = callerFrame->pop();
	unsigned long me = callerFrame->pop();
	ObjectInfo *objInf = globalObjectStack->getObjectInfo(me);
	ObjectInfo *fileInf= globalObjectStack->getObjectInfo(fileRef);
	if(objInf && fileInf) {
		Java *clPtr = objInf->getClassHandler();
		Java *filePtr = fileInf->getClassHandler();
		if(clPtr && filePtr) {
			callerFrame->push(fileRef);
			unsigned long exc = filePtr -> runMethod("toString()Ljava/lang/String;", callerFrame);
			if(exc != 0L) return exc;
			exc = callerFrame->pop();
			callerFrame->push(me);
			callerFrame->push(exc);
			return clPtr->runMethod("open(Ljava/lang/String;)V", callerFrame);
		}
		else
			return newException("java/lang/NullPointerException", callerFrame);
	}
	else
		return newException("java/lang/NullPointerException", callerFrame);
}

/* j_initL3
 *
 * Overwritten, just in case :-)
 */

unsigned long JIOFileInputStream::j_initL3(Frame *callerFrame) {
	unsigned long fdRef = callerFrame->pop();
	unsigned long me = callerFrame->pop();
	ObjectInfo *objInf = globalObjectStack->getObjectInfo(me);
	ObjectInfo *fdInf  = globalObjectStack->getObjectInfo(fdRef);

	if(fdInf && objInf) {
		int myHandle = -1;
		ObjectField *field = objInf->getField("fd");
		if(field) field->setLong(fdRef);

		field = fdInf->getField("fd");
		if(field) myHandle = field->getLong();

		field = objInf->getField("<FILE>");
		if(field) field->setLong(myHandle);
	}
	else
		return newException("java/lang/NullPointerException", callerFrame);
}

int JIOFileInputStream::openFile(char *fileName, int type) {
	struct MsgPort *mainport;
	struct MsgPort *replyport;
	struct Message *replyMsg;
	struct java_message *mainMsg = new java_message;
	ULONG mysignal;
	int retVal = NULL;;

	if(mainMsg) {
		mainMsg->amigaMessage.mn_Length = sizeof(struct java_message);
		mainMsg->messageType = type;
		mainMsg->hashRef = 0xFF000000L;
		mainMsg->message = fileName;

		if(replyport = CreatePort(NULL,0)) {
			mysignal = 1L << replyport->mp_SigBit;
			if(mainport = getGlobalPort()) {
				mainMsg->amigaMessage.mn_Node.ln_Name = NULL;
				mainMsg->amigaMessage.mn_ReplyPort = replyport;

				// Send message to syncer
				PutMsg(mainport, (Message *)mainMsg);

				// Now wait for reply
				WaitPort(replyport);
				while(replyMsg = GetMsg(replyport));
			}
			DeletePort(replyport);
		}

		retVal = mainMsg->hashRef;
		delete mainMsg;
	}
	return retVal;
}

void JIOFileInputStream::closeFile(int fileHandle) {
	struct MsgPort *mainport;
	struct MsgPort *replyport;
	struct Message *replyMsg;
	struct java_message *mainMsg = new java_message;
	ULONG mysignal;
	int retVal = NULL;;

	if(mainMsg) {
		mainMsg->amigaMessage.mn_Length = sizeof(struct java_message);
		mainMsg->messageType = MESSAGE_TYPE_CLOSEFILE;
		mainMsg->hashRef = fileHandle;

		if(replyport = CreatePort(NULL,0)) {
			mysignal = 1L << replyport->mp_SigBit;
			if(mainport = getGlobalPort()) {
				mainMsg->amigaMessage.mn_Node.ln_Name = NULL;
				mainMsg->amigaMessage.mn_ReplyPort = replyport;

				// Send message to syncer
				PutMsg(mainport, (Message *)mainMsg);

				// Now wait for reply
				WaitPort(replyport);
				while(replyMsg = GetMsg(replyport));
			}
			DeletePort(replyport);
		}

		retVal = mainMsg->hashRef;
		delete mainMsg;
	}
}

/* j_openL
 *
 * Opens a file for reading!
 */

unsigned long JIOFileInputStream::j_openL(Frame *callerFrame) {
	unsigned long strRef = callerFrame->pop();
	unsigned long me = callerFrame->pop();
	ObjectInfo *objInf = globalObjectStack->getObjectInfo(me);
	ObjectInfo *strInf = globalObjectStack->getObjectInfo(strRef);
	Java *fdCls = globalClassStack->getClass("java/io/FileDescriptor");
	if(strInf && objInf) {
		// First, get Filename in C-Format
		unsigned long strLen = 0L;
		unsigned short *strContent = NULL;
		char *str = NULL;
		ObjectField *field = strInf->getField("<length>");
		if(field)strLen = field->getLong();
		field = strInf->getField("<content>");
		if(field) strContent = (unsigned short *)field->getGeneric();

		str = new char[strLen+1];
		if(str) {
			for(int i=0; i<strLen; i++) str[i] = (unsigned char)strContent[i];
			str[strLen] = 0x00;

			int file = -1;
			file = openFile(str, MESSAGE_TYPE_OPENFILEREAD);
			delete[] str;
			if(file != -1) {
				field = objInf->getField("<FILE>");
				if(field) field->setLong(file);
				unsigned long newFd = fdCls->instantiate();
				callerFrame->push(newFd);
				callerFrame->push(file);
				unsigned long exc = fdCls->runMethod("<init>(I)V", callerFrame);
				if(exc != 0L) return exc;

				field = objInf->getField("fd");
				if(field) field->setLong(newFd);
			}
			else return newException("java/lang/NullPointerException", callerFrame);
		}

		return 0L;
	}
	else
		return newException("java/lang/NullPointerException", callerFrame);
}

/* j_read
 *
 * Reads a single byte from the file
 */

unsigned long JIOFileInputStream::j_read(Frame *callerFrame) {
	unsigned long me = callerFrame->pop();
	ObjectInfo *objInf = globalObjectStack->getObjectInfo(me);
	if(objInf) {
		ObjectField *field = objInf->getField("<FILE>");
		FILE *myFileHandle = NULL;
		int myHandle = -1;
		if(field) myHandle = field->getLong();
		if(myHandle != -1) myFileHandle = globalFileStack->getFileHandle(myHandle);

		if(myFileHandle) {
			signed char helper;
			int read = 0;
			read = fread(&helper, 1, 1, myFileHandle);
			if(read == 0)
				return newException("java/io/IOException", callerFrame);
			callerFrame->push((signed long)helper);
			return 0L;
		}
		else return newException("java/io/IOException", callerFrame);
	}
	else
		return newException("java/lang/NullPointerException", callerFrame);
}

/* j_readBytesABII
 *
 * Reads a bunch of bytes into an array
 */

unsigned long JIOFileInputStream::j_readBytesABII(Frame *callerFrame) {
	unsigned long length = callerFrame->pop();
	unsigned long offset = callerFrame->pop();
	unsigned long arrRef = callerFrame->pop();
	unsigned long me = callerFrame->pop();
	ObjectInfo *objInf = globalObjectStack->getObjectInfo(me);
	ObjectInfo *arrInf = globalObjectStack->getObjectInfo(arrRef);

	if(arrInf && objInf) {
		unsigned long arrSize = 0L;
		unsigned char *arrContent = NULL;
		ObjectField *field = arrInf->getField("<size>");
		if(field) arrSize = field->getLong();
		field = arrInf->getField("<content>");
		if(field) arrContent = (unsigned char *)field->getGeneric();

		if((offset >= arrSize) || ((offset + length) > arrSize))
			return newException("java/lang/ArrayIndexOutOfBoundsException", callerFrame);

		// Okay, got here so everything SHOULD be fine!!

		FILE *myFileHandle = NULL;
		int myHandle = -1;
		field = objInf->getField("<FILE>");
		if(field) myHandle = field->getLong();
		if(myHandle != -1) myFileHandle = globalFileStack->getFileHandle(myHandle);

		if(myFileHandle) {
			int read = 0;
			read = fread(&arrContent[offset], length, 1, myFileHandle);
			if(feof(myFileHandle))
				callerFrame->push(-1L);
			else
				callerFrame->push(read);
			return 0L;
		}
		else
			return newException("java/io/IOException", callerFrame);
	}
	else
		return newException("java/lang/NullPointerException", callerFrame);
}

/* j_skipJ
 *
 * Move Filepointer a couple of bytes further!
 */

unsigned long JIOFileInputStream::j_skipJ(Frame *callerFrame) {
	unsigned long loVal = callerFrame->pop();
	unsigned long hiVal = callerFrame->pop();
	unsigned long me = callerFrame->pop();
	ObjectInfo *objInf = globalObjectStack->getObjectInfo(me);
	if(objInf) {
		FILE *myFileHandle = NULL;
		int myHandle = -1;
		ObjectField *field = objInf->getField("<FILE>");
		if(field) myHandle = field->getLong();
		if(myHandle != -1) myFileHandle = globalFileStack->getFileHandle(myHandle);

		if(myFileHandle) {
			if(hiVal) {
				if((hiVal & 0x80000000L) != 0x80000000L) {
					for(unsigned long i=0; i<hiVal; i++) {
						fseek(myFileHandle, 0x80000000L, SEEK_CUR);
						fseek(myFileHandle, 0x80000000L, SEEK_CUR);
					}
				}
			}

			fseek(myFileHandle, loVal, SEEK_CUR);
		}

		callerFrame->push(hiVal);
		callerFrame->push(loVal);
		return 0L;
	}
	else
		return newException("java/lang/NullPointerException", callerFrame);
}

/* j_available
 *
 * Returns the number of available bytes in the file
 */

unsigned long JIOFileInputStream::j_available(Frame *callerFrame) {
	unsigned long me = callerFrame->pop();
	ObjectInfo *objInf = globalObjectStack->getObjectInfo(me);
	if(objInf) {
		FILE *myFileHandle = NULL;
		int myHandle = -1;
		ObjectField *field = objInf->getField("<FILE>");
		if(field) myHandle = field->getLong();
		if(myHandle != -1) myFileHandle = globalFileStack->getFileHandle(myHandle);

		if(myFileHandle) {
			unsigned long currPos = ftell(myFileHandle);
			fseek(myFileHandle, 0L, SEEK_END);
			unsigned long retPos  = ftell(myFileHandle);
			fseek(myFileHandle, currPos, SEEK_SET);

			callerFrame->push(0L);
			callerFrame->push(retPos);
			return 0L;
		}
		else
			return newException("java/io/IOException", callerFrame);
	}
	else
		return newException("java/lang/NullPointerException", callerFrame);
}

/* j_close
 *
 * Close the file again!
 */

unsigned long JIOFileInputStream::j_close(Frame *callerFrame) {
	unsigned long me = callerFrame->pop();
	ObjectInfo *objInf = globalObjectStack->getObjectInfo(me);
	if(objInf) {
		int myHandle = -1;
		ObjectField *field = objInf->getField("<FILE>");
		if(field) myHandle = field->getLong();

		if(myHandle != -1) {
			closeFile(myHandle);
		}
		if(field) field->setLong(-1);
		return 0L;
	}
	else
		return newException("java/lang/NullPointerException", callerFrame);
}

/* j_finalize
 *
 * Just in case, check if file is still open
 */

unsigned long JIOFileInputStream::j_finalize(Frame *callerFrame) {
	unsigned long me = callerFrame->pop();
	ObjectInfo *objInf = globalObjectStack->getObjectInfo(me);
	if(objInf) {
		int myHandle = -1;
		ObjectField *field = objInf->getField("<FILE>");
		if(field) myHandle = field->getLong();
		if(myHandle != -1) closeFile(myHandle);
		if(field) field->setLong(-1);
		return 0L;
	}
	else
		return newException("java/lang/NullPointerException", callerFrame);
}

/* j_initIDs
 *
 * Skip this, no idea what it is good for!!
 */

unsigned long JIOFileInputStream::j_initIDs(Frame *callerFrame) {
	return 0L;
}

//>
/*
 * JJJJJ III  OOO  FFFFF III L     EEEEE  OOO  U   U TTTTT PPPP  U   U TTTTT  SSSS TTTTT RRRR  EEEEE  AAA  M   M
 *     J  I  O   O F      I  L     E     O   O U   U   T   P   P U   U   T   S       T   R   R E     A   A MM MM
 *     J  I  O   O FFF    I  L     EEE   O   O U   U   T   PPPP  U   U   T    SSS    T   RRRR  EEE   AAAAA M M M
 * J   J  I  O   O F      I  L     E     O   O U   U   T   P     U   U   T       S   T   R   R E     A   A M   M
 *  JJJ  III  OOO  F     III LLLLL EEEEE  OOO   UUU    T   P      UUU    T   SSSS    T   R   R EEEEE A   A M   M
 */
//<

JIOFileOutputStream::JIOFileOutputStream() : JIOFileInputStream(1) {
	JavaStream *myStream = new JavaFileStream("java/io/FileOutputStream.class");
	load(myStream);
	delete myStream;
}

JIOFileOutputStream::~JIOFileOutputStream() {
	// Do nothing ?!
}

unsigned long JIOFileOutputStream::runMethod(char *methodName, Frame *callerFrame) {
	if((status & JAVA_STATUS_INITIALIZED)==0) initialize();
#ifdef JDEBUG
	if(debug) {
		Forbid();
		printf("Running FileOutputStream::%s\n", methodName);
		Permit();
	}
#endif
	if(!strcmp(methodName, "<init>(Ljava/io/File;)V")) return j_initL(callerFrame);
	if(!strcmp(methodName, "<init>(Ljava/io/FileDescriptor;)V")) return j_initL2(callerFrame);
	if(!strcmp(methodName, "<init>(Ljava/lang/String;)V")) return j_initL3(callerFrame);
	if(!strcmp(methodName, "<init>(Ljava/lang/String;Z)V")) return j_initLZ(callerFrame);

	if(!strcmp(methodName, "open(Ljava/lang/String;)V")) return j_openL(callerFrame);
	if(!strcmp(methodName, "openAppend(Ljava/lang/String;)V")) return j_openAppendL(callerFrame);
	if(!strcmp(methodName, "write(I)V")) return j_writeI(callerFrame);
	if(!strcmp(methodName, "writeBytes([BII)V")) return j_writeBytesABII(callerFrame);
	if(!strcmp(methodName, "close()V")) return j_close(callerFrame);
	if(!strcmp(methodName, "initIDs()V")) return j_initIDs(callerFrame);
	return Java::runMethod(methodName, callerFrame);
}

/* j_initL
 *
 * Create Stream from FILE Object
 */

unsigned long JIOFileOutputStream::j_initL(Frame *callerFrame) {
	unsigned long fileRef = callerFrame->pop();
	unsigned long me = callerFrame->pop();
	ObjectInfo *objInf = globalObjectStack->getObjectInfo(me);
	ObjectInfo *fileInf= globalObjectStack->getObjectInfo(fileRef);
	if(objInf && fileInf) {
		Java *clPtr = objInf->getClassHandler();
		Java *filePtr = fileInf->getClassHandler();
		if(clPtr && filePtr) {
			callerFrame->push(fileRef);
			unsigned long exc = filePtr -> runMethod("toString()Ljava/lang/String;", callerFrame);
			if(exc != 0L) return exc;
			exc = callerFrame->pop();
			callerFrame->push(me);
			callerFrame->push(exc);
			return clPtr->runMethod("open(Ljava/lang/String;)V", callerFrame);
		}
		else
			return newException("java/lang/NullPointerException", callerFrame);
	}
	else
		return newException("java/lang/NullPointerException", callerFrame);
}

/* j_initL2
 *
 * Initialize from FileDescriptor Object
 */

unsigned long JIOFileOutputStream::j_initL2(Frame *callerFrame) {
	unsigned long fdRef = callerFrame->pop();
	unsigned long me = callerFrame->pop();
	ObjectInfo *objInf = globalObjectStack->getObjectInfo(me);
	ObjectInfo *fdInf  = globalObjectStack->getObjectInfo(fdRef);

	if(fdInf && objInf) {
		int myHandle = -1;
		ObjectField *field = objInf->getField("fd");
		if(field) field->setLong(fdRef);

		field = fdInf->getField("fd");
		if(field) myHandle = field->getLong();

		field = objInf->getField("<FILE>");
		if(field) field->setLong(myHandle);
	}
	else
		return newException("java/lang/NullPointerException", callerFrame);
}

/* j_initL3
 *
 * Initialize from String
 */

unsigned long JIOFileOutputStream::j_initL3(Frame *callerFrame) {
	unsigned long strRef = callerFrame->pop();
	unsigned long me = callerFrame->pop();

	ObjectInfo *objInf = globalObjectStack->getObjectInfo(me);
	if(objInf) {
		Java *clPtr = objInf->getClassHandler();
		if(clPtr) {
			callerFrame->push(me);
			callerFrame->push(strRef);
			return clPtr->runMethod("open(Ljava/lang/String;)V", callerFrame);
		}
		else
			return newException("java/lang/NullPointerException", callerFrame);
	}
	else
		return newException("java/lang/NullPointerException", callerFrame);
}

/* j_initLZ
 *
 * Initialize APPENDING from String
 */

unsigned long JIOFileOutputStream::j_initLZ(Frame *callerFrame) {
	unsigned long append = callerFrame->pop();
	unsigned long strRef = callerFrame->pop();
	unsigned long me = callerFrame->pop();
	ObjectInfo *objInf = globalObjectStack->getObjectInfo(me);
	if(objInf) {
		Java *clPtr = objInf->getClassHandler();
		if(clPtr) {
			callerFrame->push(me);
			callerFrame->push(strRef);
			if(append == 0L)
				return clPtr->runMethod("open(Ljava/lang/String;)V", callerFrame);
			else
				return clPtr->runMethod("openAppend(Ljava/lang/String;)V", callerFrame);
		}
		else
			return newException("java/lang/NullPointerException", callerFrame);
	}
	else
		return newException("java/lang/NullPointerException", callerFrame);
}

/* j_openL
 *
 * Open a file for writing (re)create!
 */

unsigned long JIOFileOutputStream::j_openL(Frame *callerFrame) {
	unsigned long strRef = callerFrame->pop();
	unsigned long me = callerFrame->pop();
	ObjectInfo *objInf = globalObjectStack->getObjectInfo(me);
	ObjectInfo *strInf = globalObjectStack->getObjectInfo(strRef);
	Java *fdCls = globalClassStack->getClass("java/io/FileDescriptor");
	if(strInf && objInf) {
		// First, get Filename in C-Format
		unsigned long strLen = 0L;
		unsigned short *strContent = NULL;
		char *str = NULL;
		ObjectField *field = strInf->getField("<length>");
		if(field)strLen = field->getLong();
		field = strInf->getField("<content>");
		if(field) strContent = (unsigned short *)field->getGeneric();

		str = new char[strLen+1];
		if(str) {
			for(int i=0; i<strLen; i++) str[i] = (unsigned char)strContent[i];
			str[strLen] = 0x00;

			int file = -1;
			file = openFile(str, MESSAGE_TYPE_OPENFILEWRITE);
			delete[] str;
			if(file != -1) {
				field = objInf->getField("<FILE>");
				if(field) field->setLong(file);
				unsigned long newFd = fdCls->instantiate();
				callerFrame->push(newFd);
				callerFrame->push(file);
				unsigned long exc = fdCls->runMethod("<init>(I)V", callerFrame);
				if(exc != 0L) return exc;

				field = objInf->getField("fd");
				if(field) field->setLong(newFd);
			}
			else return newException("java/lang/NullPointerException", callerFrame);
		}

		return 0L;
	}
	else
		return newException("java/lang/NullPointerException", callerFrame);
}

unsigned long JIOFileOutputStream::j_openAppendL(Frame *callerFrame) {
	unsigned long strRef = callerFrame->pop();
	unsigned long me = callerFrame->pop();
	ObjectInfo *objInf = globalObjectStack->getObjectInfo(me);
	ObjectInfo *strInf = globalObjectStack->getObjectInfo(strRef);
	Java *fdCls = globalClassStack->getClass("java/io/FileDescriptor");
	if(strInf && objInf) {
		// First, get Filename in C-Format
		unsigned long strLen = 0L;
		unsigned short *strContent = NULL;
		char *str = NULL;
		ObjectField *field = strInf->getField("<length>");
		if(field)strLen = field->getLong();
		field = strInf->getField("<content>");
		if(field) strContent = (unsigned short *)field->getGeneric();

		str = new char[strLen+1];
		if(str) {
			for(int i=0; i<strLen; i++) str[i] = (unsigned char)strContent[i];
			str[strLen] = 0x00;

			int file = -1;
			file = openFile(str, MESSAGE_TYPE_OPENFILERW);
			delete[] str;
			if(file != -1) {
				field = objInf->getField("<FILE>");
				if(field) field->setLong(file);
				unsigned long newFd = fdCls->instantiate();
				callerFrame->push(newFd);
				callerFrame->push(file);
				unsigned long exc = fdCls->runMethod("<init>(I)V", callerFrame);
				if(exc != 0L) return exc;

				field = objInf->getField("fd");
				if(field) field->setLong(newFd);

				// Move file-pointer to EOF

				FILE *myFileHandle = globalFileStack->getFileHandle(file);
				if(myFileHandle) {
					fseek(myFileHandle, 0L, SEEK_END);
				}
			}
			else return newException("java/lang/NullPointerException", callerFrame);
		}

		return 0L;
	}
	else
		return newException("java/lang/NullPointerException", callerFrame);
}

/* j_writeI
 *
 * Write a single byte to the file
 */

unsigned long JIOFileOutputStream::j_writeI(Frame *callerFrame) {
	unsigned long outByte = callerFrame->pop();
	unsigned long me = callerFrame->pop();
	ObjectInfo *objInf = globalObjectStack->getObjectInfo(me);
	if(objInf) {
		int myHandle = -1;
		FILE *myFileHandle = NULL;
		ObjectField *field = objInf->getField("<FILE>");
		if(field) myHandle = field->getLong();
		if(myHandle != -1) myFileHandle = globalFileStack->getFileHandle(myHandle);
		if(myFileHandle) {
			unsigned char outVal = (outByte & 0x000000FF);
			int written = fwrite(&outVal, 1, 1, myFileHandle);
			if(written == 0) return newException("java/io/IOException", callerFrame);
			return 0L;
		}
		else
			return newException("java/io/IOException", callerFrame);
	}
	else
		return newException("java/lang/NullPointerException", callerFrame);
}

/* j_writeBytesABII
 *
 * Write a number of bytes ...
 */

unsigned long JIOFileOutputStream::j_writeBytesABII(Frame *callerFrame) {
	unsigned long length = callerFrame->pop();
	unsigned long offset = callerFrame->pop();
	unsigned long arrRef = callerFrame->pop();
	unsigned long me = callerFrame->pop();
	ObjectInfo *objInf = globalObjectStack->getObjectInfo(me);
	ObjectInfo *arrInf = globalObjectStack->getObjectInfo(arrRef);

	if(arrInf && objInf) {
		unsigned long arrSize = 0L;
		unsigned char *arrContent = NULL;
		ObjectField *field = arrInf->getField("<size>");
		if(field) arrSize = field->getLong();
		field = arrInf->getField("<content>");
		if(field) arrContent = (unsigned char *)field->getGeneric();

		if((offset >= arrSize) || ((offset + length) > arrSize))
			return newException("java/lang/ArrayIndexOutOfBoundsException", callerFrame);

		// Okay, got here so everything SHOULD be fine!!

		FILE *myFileHandle = NULL;
		int myHandle = -1;
		field = objInf->getField("<FILE>");
		if(field) myHandle = field->getLong();
		if(myHandle != -1) myFileHandle = globalFileStack->getFileHandle(myHandle);

		if(myFileHandle) {
			int written = 0;
			written = fwrite(&arrContent[offset], length, 1, myFileHandle);
			return 0L;
		}
		else
			return newException("java/io/IOException", callerFrame);
	}
	else
		return newException("java/lang/NullPointerException", callerFrame);
}

//>
/*
 * JJJJJ III  OOO  FFFFF III L     EEEEE  SSSS Y   Y  SSSS TTTTT EEEEE M   M
 *     J  I  O   O F      I  L     E     S     Y   Y S       T   E     MM MM
 *     J  I  O   O FFF    I  L     EEE    SSS   YYY   SSS    T   EEE   M M M
 * J   J  I  O   O F      I  L     E         S   Y       S   T   E     M   M
 *  JJJ  III  OOO  F     III LLLLL EEEEE SSSS    Y   SSSS    T   EEEEE M   M
 */
//<

JIOFileSystem::JIOFileSystem() {
	JavaStream *myStream = new JavaFileStream("java/io/FileSystem.class");
	load(myStream);
	delete myStream;
}

JIOFileSystem::~JIOFileSystem() {
	// Do nothing ?!
}

unsigned long JIOFileSystem::runMethod(char *methodName, Frame *callerFrame) {
	if((status & JAVA_STATUS_INITIALIZED)==0) initialize();
#ifdef JDEBUG
	if(debug) {
		Forbid();
		printf("Runnig FileSystem::%s\n", methodName);
		Permit();
	}
#endif
	if(!strcmp(methodName, "<clinit>()V")) return j_clinit(callerFrame);
	if(!strcmp(methodName, "<init>()V")) return j_init(callerFrame);
	if(!strcmp(methodName, "getFileSystem()Ljava/io/FileSystem;")) return j_getFileSystem(callerFrame);
	if(!strcmp(methodName, "getSeparator()C")) return j_getSeparator(callerFrame);
	if(!strcmp(methodName, "getPathSeparator()C")) return j_getPathSeparator(callerFrame);
	if(!strcmp(methodName, "normalize(Ljava/lang/String;)Ljava/lang/String;")) return j_normalizeL(callerFrame);
	if(!strcmp(methodName, "prefixLength(Ljava/lang/String;)I")) return j_prefixLengthL(callerFrame);
	if(!strcmp(methodName, "resolve(Ljava/lang/String;Ljava/lang/String;)Ljava/lang/String;")) return j_resolveLL(callerFrame);
	if(!strcmp(methodName, "getDefaultParent()Ljava/lang/String;")) return j_getDefaultParent(callerFrame);
	if(!strcmp(methodName, "isAbsolute(Ljava/io/File;)Z")) return j_isAbsoluteL(callerFrame);
	if(!strcmp(methodName, "resolve(Ljava/io/File;)Ljava/lang/String;")) return j_resolveL(callerFrame);
	if(!strcmp(methodName, "canonicalize(Ljava/lang/String;)Ljava/lang/String;")) return j_canonicalizeL(callerFrame);
	if(!strcmp(methodName, "getBooleanAttribute(Ljava/io/File;)I")) return j_getBooleanAttributesL(callerFrame);
	if(!strcmp(methodName, "checkAccess(Ljava/io/File;Z)Z")) return j_checkAccessLZ(callerFrame);
	if(!strcmp(methodName, "getLastModifiedTime(Ljava/io/File;)J")) return j_getLastModifiedTimeL(callerFrame);
	if(!strcmp(methodName, "getLength(Ljava/io/File;)J")) return j_getLengthL(callerFrame);
	if(!strcmp(methodName, "createFileExclusively(Ljava/lang/String;)Z")) return j_createFileExclusivelyL(callerFrame);
	if(!strcmp(methodName, "delete(Ljava/io/File;)J")) return j_deleteL(callerFrame);
	if(!strcmp(methodName, "deleteOnExit(Ljava/io/File;)Z")) return j_deleteOnExitL(callerFrame);
	if(!strcmp(methodName, "list(Ljava/io/File;)[Ljava/lang/String;")) return j_listL(callerFrame);
	if(!strcmp(methodName, "createDirectory(Ljava/io/File;)Z")) return j_createDirectoryL(callerFrame);
	if(!strcmp(methodName, "rename(Ljava/io/File;Ljava/io/File;)Z")) return j_renameLL(callerFrame);
	if(!strcmp(methodName, "setLastModifiedTime(Ljava/io/File;J)Z")) return j_setLastModifiedTimeLJ(callerFrame);
	if(!strcmp(methodName, "setReadOnly(Ljava/io/File;)Z")) return j_setReadOnlyL(callerFrame);
	if(!strcmp(methodName, "listRoots()[Ljava/io/File;")) return j_listRoots(callerFrame);
	if(!strcmp(methodName, "compare(Ljava/io/File;Ljava/io/File;)I")) return j_compareLL(callerFrame);
	if(!strcmp(methodName, "hashCode(Ljava/io/File;)I")) return j_hashCodeL(callerFrame);
	return Java::runMethod(methodName, callerFrame);
}

char *JIOFileSystem::javaToCString(unsigned long strRef) {
	ObjectInfo *objInf = globalObjectStack->getObjectInfo(strRef);
	if(objInf) {
		signed long length = 0L;
		unsigned short *content = NULL;
		ObjectField *field = objInf->getField("<length>");
		if(field) length = field->getLong();
		field = objInf->getField("<content>");
		if(field) content = (unsigned short *)field->getGeneric();

		if((length > 0L) && content) {
			char *retVal = new char[length+1];
			if(retVal) {
				for(int i=0; i<length;i++) retVal[i] = content[i] & 0x00FF;
				retVal[length] = 0x00;
			}
			return retVal;
		}
		else return NULL;
	}
	else return NULL;
}

/* j_clinit
 *
 * Initialize Class
 */

unsigned long JIOFileSystem::j_clinit(Frame *callerFrame) {
	ObjectInfo *objInf = globalObjectStack->getObjectInfo(classHashRef);
	if(objInf) {
		ObjectField *field = objInf->getField("BA_EXISTS");
		if(field) field->setLong(1L);	// COME BACK !!!!
		field = objInf->getField("BA_REGULAR");
		if(field) field->setLong(2L); // COME BACK !!!!
		field = objInf->getField("BA_DIRECTORY");
		if(field) field->setLong(4L); // COME BACK !!!!
		field = objInf->getField("BA_HIDDEN");
		if(field) field->setLong(8L); // COME BACK !!!!
	}
	return 0L;
}

/* j_init
 *
 * Initialize Object
 */

unsigned long JIOFileSystem::j_init(Frame *callerFrame) {
	unsigned long me = callerFrame->pop();
	return 0;
}

/* j_getFileSystem
 *
 * Returns an instance of itself
 */

unsigned long JIOFileSystem::j_getFileSystem(Frame *callerFrame) {
	Java *fsClass = globalClassStack->getClass("java/io/FileSystem");
	if(fsClass) {
		unsigned long clRef = fsClass->instantiate();
		callerFrame->push(clRef);
		fsClass->runMethod("<init>()V", callerFrame);
		callerFrame->push(clRef);
		return 0L;
	}
	else
		return newException("java/lang/NullPointerException", callerFrame);
}

/* j_getSeparator
 *
 * Returns the file-separator-character
 */

unsigned long JIOFileSystem::j_getSeparator(Frame *callerFrame) {
	unsigned long me = callerFrame->pop();
	callerFrame->push((unsigned long)'/');
	return 0L;
}

/* j_getPathSeparator
 *
 * Returns the Path-Separator-Character
 */

unsigned long JIOFileSystem::j_getPathSeparator(Frame *callerFrame) {
	unsigned long me = callerFrame->pop();
	callerFrame->push((unsigned long)';');
	return 0L;
}

/* j_normalizeL
 *
 * No idea ... COME BACK !!!!
 */

unsigned long JIOFileSystem::j_normalizeL(Frame *callerFrame) {
	unsigned long strRef = callerFrame->pop();
	unsigned long me = callerFrame->pop();
	callerFrame->push(strRef);
	return 0L;
}

/* j_prefixLengthL
 *
 * Returns the length of the file-prefix ..
 * COME BACK !!!!
 */

unsigned long JIOFileSystem::j_prefixLengthL(Frame *callerFrame) {
	unsigned long strRef = callerFrame->pop();
	unsigned long me = callerFrame->pop();
	callerFrame->push(0L);
	return 0L;
}

/* j_resolveLL
 *
 * No idea ... COME BACK !!!!
 */

unsigned long JIOFileSystem::j_resolveLL(Frame *callerFrame) {
	unsigned long strRef2 = callerFrame->pop();
	unsigned long strRef1 = callerFrame->pop();
	unsigned long me = callerFrame->pop();
	callerFrame->push(strRef1);
	return 0L;
}

/* j_getDefaultParent
 *
 * No idea ... COME BACK !!!!
 */

unsigned long JIOFileSystem::j_getDefaultParent(Frame *callerFrame) {
	unsigned long me = callerFrame->pop();
	callerFrame->push(0xFF000000L);
	return 0L;
}

/* j_isAbsoluteL
 *
 * Checks, if a file is absolute ...
 * COME BACK !!!!
 */

unsigned long JIOFileSystem::j_isAbsoluteL(Frame *callerFrame) {
	unsigned long fileRef = callerFrame->pop();
	unsigned long me = callerFrame->pop();
	callerFrame->push(1L);
	return 0L;
}

/* j_resolveL
 *
 * No idea ... COME BACK !!!!
 */

unsigned long JIOFileSystem::j_resolveL(Frame *callerFrame) {
	unsigned long fileRef = callerFrame->pop();
	unsigned long me = callerFrame->pop();
	callerFrame->push(0xFF000000L);
	return 0L;
}

/* j_canonicalizeL
 *
 * No idea ... COME BACK !!!!
 */

unsigned long JIOFileSystem::j_canonicalizeL(Frame *callerFrame) {
	unsigned long strRef = callerFrame->pop();
	unsigned long me = callerFrame->pop();
	callerFrame->push(strRef);
	return 0L;
}

/* j_getBooleanAttrL
 *
 * Returns something ... no idea ... COME BACK !!!!
 */

unsigned long JIOFileSystem::j_getBooleanAttributesL(Frame *callerFrame) {
	unsigned long fileRef = callerFrame->pop();
	unsigned long me = callerFrame->pop();
	callerFrame->push(1L);
	return 0L;
}

/* j_checkAccessLZ
 *
 * No idea ... COME BACK !!!!
 */

unsigned long JIOFileSystem::j_checkAccessLZ(Frame *callerFrame) {
	unsigned long boolFlag = callerFrame->pop();
	unsigned long fileRef  = callerFrame->pop();
	unsigned long me = callerFrame->pop();
	callerFrame->push(1L);
	return 0L;
}

/* j_getLastModifiedTimeL
 *
 * Should return the file's last modified time
 * COME BACK !!!!
 */

unsigned long JIOFileSystem::j_getLastModifiedTimeL(Frame *callerFrame) {
	unsigned long fileRef = callerFrame->pop();
	unsigned long me = callerFrame->pop();
	callerFrame->push(0L);
	callerFrame->push(0L);
	return 0L;
}

/* j_getLengthL
 *
 * return the file-length
 */

unsigned long JIOFileSystem::j_getLengthL(Frame *callerFrame) {
	unsigned long fileRef = callerFrame->pop();
	unsigned long me = callerFrame->pop();
	ObjectInfo *fileInf = globalObjectStack->getObjectInfo(fileRef);
	if(fileInf) {
		Java *fileCl = fileInf->getClassHandler();
		if(fileCl) {
			callerFrame->push(fileRef);
			unsigned long exc = fileCl->runMethod("toString()Ljava/lang/String;", callerFrame);
			if(exc != 0L) return exc;
			char *fileName = javaToCString(callerFrame->pop());
			if(fileName) {
				FILE *myHandle = fopen(fileName, "r");
				unsigned long len = 0L;
				if(myHandle) {
					fseek(myHandle, 0L, SEEK_END);
					len = ftell(myHandle);
					fclose(myHandle);
				}
				delete[] fileName;

				callerFrame->push(0L);	// Hi
				callerFrame->push(len);	// Lo
				return 0L;
			}
			else
				return newException("java/lang/NullPointerException", callerFrame);
		}
		else
			return newException("java/lang/NullPointerException", callerFrame);
	}
	else
		return newException("java/lang/NullPointerException", callerFrame);


	callerFrame->push(0L);
	callerFrame->push(0L);
	return 0L;
}

/* j_createFileExclusivelyL
 *
 * well, create a file ... COME BACK !!!!
 */

unsigned long JIOFileSystem::j_createFileExclusivelyL(Frame *callerFrame) {
	unsigned long strRef = callerFrame->pop();
	unsigned long me = callerFrame->pop();
	callerFrame->push(1L);
	return 0L;
}

/* j_deleteL
 *
 * Delete a File ... COME BACK !!!!
 */

unsigned long JIOFileSystem::j_deleteL(Frame *callerFrame) {
	unsigned long fileRef = callerFrame->pop();
	unsigned long me = callerFrame->pop();
	callerFrame->push(1L);
	return 0L;
}

/* j_deleteOnExitL
 *
 * Delete a File on exit (like a temporary file)
 * COME BACK !!!!
 */

unsigned long JIOFileSystem::j_deleteOnExitL(Frame *callerFrame) {
	unsigned long fileRef = callerFrame->pop();
	unsigned long me = callerFrame->pop();
	callerFrame->push(1L);
	return 0L;
}

/* j_listL
 *
 * I GUESS this returns a list of files in a
 * folder, but no guarantee
 * COME BACK !!!!
 */

unsigned long JIOFileSystem::j_listL(Frame *callerFrame) {
	unsigned long fileRef = callerFrame->pop();
	unsigned long me = callerFrame->pop();
	callerFrame->push(0xFF000000L);
	return 0L;
}

/* j_createDirectoryL
 *
 * Well, create a directory ....
 * COME BACK !!!!
 */

unsigned long JIOFileSystem::j_createDirectoryL(Frame *callerFrame) {
	unsigned long fileRef = callerFrame->pop();
	unsigned long me = callerFrame->pop();
	callerFrame->push(1L);
	return 0L;
}

/* j_renameLL
 *
 * Rename a file
 * COME BACK !!!!
 */

unsigned long JIOFileSystem::j_renameLL(Frame *callerFrame) {
	unsigned long fileRef2 = callerFrame->pop();
	unsigned long fileRef1 = callerFrame->pop();
	unsigned long me = callerFrame->pop();
	callerFrame->push(1L);
	return 0L;
}

/* j_setLastModifiedTimeLJ
 *
 * sets a file's last modified - time
 * COME BACK !!!!
 */

unsigned long JIOFileSystem::j_setLastModifiedTimeLJ(Frame *callerFrame) {
	unsigned long loVal = callerFrame->pop();
	unsigned long hiVal = callerFrame->pop();
	unsigned long fileRef=callerFrame->pop();
	unsigned long me = callerFrame->pop();
	callerFrame->push(1L);
	return 0L;
}

/* j_setReadOnlyL
 *
 * Sets a file's read-only flag
 * COME BACK !!!!
 */

unsigned long JIOFileSystem::j_setReadOnlyL(Frame *callerFrame) {
	unsigned long fileRef = callerFrame->pop();
	unsigned long me = callerFrame->pop();
	callerFrame->push(1L);
	return 0L;
}

/* j_listRoots
 *
 * Returns a list of all drives
 */

unsigned long JIOFileSystem::j_listRoots(Frame *callerFrame) {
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
				if(field) field->setGeneric((unsigned char *)content);
			}
		}
		callerFrame->push(arrRef);
	}
	else
		callerFrame->push(0xFF000000L);

	return 0L;
}

/* j_compareLL
 *
 * Compare 2 files
 * COME BACK !!!!
 */

unsigned long JIOFileSystem::j_compareLL(Frame *callerFrame) {
	unsigned long fileRef2 = callerFrame->pop();
	unsigned long fileRef1 = callerFrame->pop();
	unsigned long me = callerFrame->pop();
	callerFrame->push(0L);
	return 0L;
}

/* j_hashCodeL
 *
 * Get a file's hashcode
 */

unsigned long JIOFileSystem::j_hashCodeL(Frame *callerFrame) {
	unsigned long fileRef = callerFrame->pop();
	unsigned long me = callerFrame->pop();
	callerFrame->push(fileRef);
	return 0L;
}

//>

