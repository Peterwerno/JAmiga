/*
 * File:    native/java/lang/SystemPrintStream.cpp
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
 * the native standard output print stream
 */

#include "SystemPrintStream.h"

#include "JAmiga.h"
#include "StringRepository.h"
#include "AmigaSpec.h"
#include "Stack.h"

#ifdef __AMIGA__
#include <proto/exec.h>
#include <proto/alib.h>
//#include <clib/exec_protos.h>
//#include <clib/alib_protos.h>
#endif

JSystemPrintStream::JSystemPrintStream() : Java() {
    JavaStream *myStream = new JavaFileStream("java/io/PrintStream.class");
    load(myStream);
    delete myStream;

    ref_initL = globalStringRepository->addString("<init>(Ljava/io/OutputStream;)V");
    ref_initLZ = globalStringRepository->addString("<init>(Ljava/io/OutputStream;Z)V");
    ref_clinit = globalStringRepository->addString("<clinit>()V");
    ref_checkError = globalStringRepository->addString("checkError()Z");
    ref_close = globalStringRepository->addString("close()V");
    ref_flush = globalStringRepository->addString("flush()V");
    ref_printZ = globalStringRepository->addString("print(Z)V");
    ref_printC = globalStringRepository->addString("print(C)V");
    ref_printAC = globalStringRepository->addString("print([C)V");
    ref_printD = globalStringRepository->addString("print(D)V");
    ref_printF = globalStringRepository->addString("print(F)V");
    ref_printI = globalStringRepository->addString("print(I)V");
    ref_printJ = globalStringRepository->addString("print(J)V");
    ref_printL = globalStringRepository->addString("print(Ljava/lang/Object;)V");
    ref_printL2 = globalStringRepository->addString("print(Ljava/lang/String;)V");
    ref_println = globalStringRepository->addString("println()V");
    ref_printlnZ = globalStringRepository->addString("println(Z)V");
    ref_printlnC = globalStringRepository->addString("println(C)V");
    ref_printlnAC = globalStringRepository->addString("println([C)V");
    ref_printlnD = globalStringRepository->addString("println(D)V");
    ref_printlnF = globalStringRepository->addString("println(F)V");
    ref_printlnI = globalStringRepository->addString("println(I)V");
    ref_printlnJ = globalStringRepository->addString("println(J)V");
    ref_printlnL = globalStringRepository->addString("println(Ljava/lang/Object;)V");
    ref_printlnL2 = globalStringRepository->addString("println(Ljava/lang/String;)V");
    ref_setError = globalStringRepository->addString("setError()V");
    ref_writeABII = globalStringRepository->addString("write([BII)V");
    ref_writeAB = globalStringRepository->addString("write([B)V");
    ref_writeI = globalStringRepository->addString("write(I)V");
}

JSystemPrintStream::~JSystemPrintStream() {
	// Do Nothing
}

unsigned long JSystemPrintStream::runMethod(int methodNum, Frame *callerFrame) {
	if(!(status & JAVA_STATUS_INITIALIZED)) initialize();
#ifdef JDEBUG
	if(debug) {
		Forbid();
		printf("Running JSystem_PrintStream::%s\n", methodName);
		Permit();
	}
#endif
	if(methodNum == ref_initL) return j_initL(callerFrame);
	if(methodNum == ref_initLZ) return j_initLZ(callerFrame);
	if(methodNum == ref_clinit) return j_clinit(callerFrame);
	if(methodNum == ref_checkError) return j_checkError(callerFrame);
	if(methodNum == ref_close) return j_close(callerFrame);
	if(methodNum == ref_flush) return j_flush(callerFrame);
	if(methodNum == ref_printZ) return j_printZ(callerFrame);
	if(methodNum == ref_printC) return j_printC(callerFrame);
	if(methodNum == ref_printAC) return j_printAC(callerFrame);
	if(methodNum == ref_printD) return j_printD(callerFrame);
	if(methodNum == ref_printF) return j_printF(callerFrame);
	if(methodNum == ref_printI) return j_printI(callerFrame);
	if(methodNum == ref_printJ) return j_printJ(callerFrame);
	if(methodNum == ref_printL) return j_printL(callerFrame);
	if(methodNum == ref_printL2) return j_printL2(callerFrame);
	if(methodNum == ref_println) return j_println(callerFrame);
	if(methodNum == ref_printlnZ) return j_printlnZ(callerFrame);
	if(methodNum == ref_printlnC) return j_printlnC(callerFrame);
	if(methodNum == ref_printlnAC) return j_printlnAC(callerFrame);
	if(methodNum == ref_printlnD) return j_printlnD(callerFrame);
	if(methodNum == ref_printlnF) return j_printlnF(callerFrame);
	if(methodNum == ref_printlnI) return j_printlnI(callerFrame);
	if(methodNum == ref_printlnJ) return j_printlnJ(callerFrame);
	if(methodNum == ref_printlnL) return j_printlnL(callerFrame);
	if(methodNum == ref_printlnL2) return j_printlnL2(callerFrame);
	if(methodNum == ref_setError) return j_setError(callerFrame);
	if(methodNum == ref_writeABII) return j_writeABII(callerFrame);
	if(methodNum == ref_writeAB) return j_writeAB(callerFrame);
	if(methodNum == ref_writeI) return j_writeI(callerFrame);
	return Java::runMethod(methodNum, callerFrame);
}

unsigned long JSystemPrintStream::j_initL(Frame *callerFrame) {
	// Only remove things from stack!!
	callerFrame->pop();
	callerFrame->pop();
	return 0L;
}

unsigned long JSystemPrintStream::j_initLZ(Frame *callerFrame) {
	// Only remove things from stack!!
	callerFrame->pop();
	callerFrame->pop();
	callerFrame->pop();
	return 0L;
}

unsigned long JSystemPrintStream::j_clinit(Frame *callerFrame) {
	// Only remove things from stack!!
	// Hmmm. there shouldn't be anything on the stack!

	return 0L;
}

unsigned long JSystemPrintStream::j_checkError(Frame *callerFrame) {
	callerFrame->pop();
	callerFrame->push(0L);
	return 0L;
}

unsigned long JSystemPrintStream::j_close(Frame *callerFrame) {
	callerFrame->pop();
	return 0L;
}

unsigned long JSystemPrintStream::j_flush(Frame *callerFrame) {
	callerFrame->pop();
	return 0L;
}

unsigned long JSystemPrintStream::j_printZ(Frame *callerFrame) {
	unsigned long val=callerFrame->pop();
	callerFrame->pop();	// get "this"

	if(val)
		printString("true");
	else
		printString("false");

	return 0L;
}

unsigned long JSystemPrintStream::j_printC(Frame *callerFrame) {
	char val = (char)callerFrame->pop();
	callerFrame->pop();
	char *message = new char[2];

	if(message) {
		message[0] = (char)val;
		message[1] = 0;

		printString(message);

		delete[] message;
	}
	return 0L;
}

unsigned long JSystemPrintStream::j_printAC(Frame *callerFrame) {
	// COME BACK !!!!
	callerFrame->pop();
	callerFrame->pop();
	return 0L;
}

unsigned long JSystemPrintStream::j_printD(Frame *callerFrame) {
	double dbVal = 0.0;
	unsigned long *dbPtrHi = (unsigned long *)&dbVal;
	unsigned long *dbPtrLo = ((unsigned long *)&dbVal) + sizeof(unsigned long);

	*dbPtrLo = callerFrame->pop();
	*dbPtrHi = callerFrame->pop();
	callerFrame->pop();

	char *message = new char[1024];
	if(message) {
		Forbid();
		sprintf(message, "%f", (float)dbVal);
		Permit();

		printString(message);

		delete[] message;
	}

	return 0L;
}

unsigned long JSystemPrintStream::j_printF(Frame *callerFrame) {
	float flVal = 0.0;
	unsigned long *flPtr = (unsigned long *)&flVal;

	*flPtr = callerFrame->pop();
	callerFrame->pop();

	char *message = new char[1024];
	if(message) {
		Forbid();
		sprintf(message, "%f", flVal);
		Permit();

		printString(message);

		delete[] message;
	}

	return 0L;
}

unsigned long JSystemPrintStream::j_printI(Frame *callerFrame) {
	unsigned long val = callerFrame->pop();
	callerFrame->pop();
	char *message = new char[256];

	if(message) {
		Forbid();
		sprintf(message, "%i", (int)val);
		Permit();

		printString(message);

		delete[] message;
	}

	return 0L;
}

unsigned long JSystemPrintStream::j_printJ(Frame *callerFrame) {
	unsigned long loVal = callerFrame->pop();
	unsigned long hiVal = callerFrame->pop();
	/*unsigned long me =*/ callerFrame->pop();
	int negative = 0;

	Forbid();
	printf("Printing long: HiVal: %i, loVal: %i\n", (int)hiVal, (int)loVal);
	Permit();

	if((hiVal & 0x80000000L) == 0x80000000L) {
		negative = 1;
		hiVal ^= 0xFFFFFFFFL;
		loVal ^= 0xFFFFFFFFL;

		loVal++;
		if(loVal == 0L) hiVal++;
	}

	unsigned long hiPartLo = loVal >> 16;
	unsigned long loPartLo = loVal & 0x0000FFFFL;

	double dbVal = hiVal;
	dbVal *= 65536.0;
	dbVal += hiPartLo;
	dbVal *= 65536.0;
	dbVal += loPartLo;

	if(negative) dbVal = -dbVal;

	char *message = new char[256];

	if(message) {
		Forbid();
		sprintf(message, "%1.0f", (float)dbVal);
		Permit();

		printString(message);

		delete[] message;
	}


	return 0L;
}

unsigned long JSystemPrintStream::j_printL(Frame *callerFrame) {
	// COME BACK !!!!
	callerFrame->pop();
	callerFrame->pop();
	return 0L;
}

unsigned long JSystemPrintStream::j_printL2(Frame *callerFrame) {
	unsigned long hash = callerFrame->pop();
	callerFrame->pop();

	ObjectInfo *objInf = globalObjectStack->getObjectInfo(hash);

	if(objInf) {
		unsigned long len=0L;
		unsigned short *buffer=NULL;
		char *message;
		ObjectField *field = objInf->getField(globalStringRepository->addString("<length>"));
		if(field) len = field->getLong();
		field = objInf->getField(globalStringRepository->addString("<content>"));
		if(field) buffer = (unsigned short *)field->getGeneric();

		if(buffer) {
			message = new char[len+10];

			if(message) {
				for(unsigned long i=0; i<len; i++) {
					message[i] = (char)buffer[i];
				}
				message[len] = 0;

				printString(message);

				delete[] message;
			}
		}
	}
	return 0L;
}

void JSystemPrintStream::printLnOnly() {
	printString("\n");
}

unsigned long JSystemPrintStream::j_println(Frame *callerFrame) {
	callerFrame->pop();
	printLnOnly();
	return 0L;
}

unsigned long JSystemPrintStream::j_printlnZ(Frame *callerFrame) {
	Forbid();
	j_printZ(callerFrame);
	printLnOnly();
	Permit();
	return 0L;
}

unsigned long JSystemPrintStream::j_printlnC(Frame *callerFrame) {
	Forbid();
	j_printC(callerFrame);
	printLnOnly();
	Permit();
	return 0L;
}

unsigned long JSystemPrintStream::j_printlnAC(Frame *callerFrame) {
	Forbid();
	j_printAC(callerFrame);
	printLnOnly();
	Permit();
	return 0L;
}

unsigned long JSystemPrintStream::j_printlnD(Frame *callerFrame) {
	Forbid();
	j_printD(callerFrame);
	printLnOnly();
	Permit();
	return 0L;
}

unsigned long JSystemPrintStream::j_printlnF(Frame *callerFrame) {
	Forbid();
	j_printF(callerFrame);
	printLnOnly();
	Permit();
	return 0L;
}

unsigned long JSystemPrintStream::j_printlnI(Frame *callerFrame) {
	Forbid();
	j_printI(callerFrame);
	printLnOnly();
	Permit();
	return 0L;
}

unsigned long JSystemPrintStream::j_printlnJ(Frame *callerFrame) {
	Forbid();
	j_printJ(callerFrame);
	printLnOnly();
	Permit();
	return 0L;
}

unsigned long JSystemPrintStream::j_printlnL(Frame *callerFrame) {
	Forbid();
	j_printL(callerFrame);
	printLnOnly();
	Permit();
	return 0L;
}

unsigned long JSystemPrintStream::j_printlnL2(Frame *callerFrame) {
	j_printL2(callerFrame);
	printLnOnly();
	return 0L;
}

//extern int count;

void JSystemPrintStream::printString(char *str) {
	Forbid();
//	count++;
	Permit();

#ifdef JDEBUG2
	if(debug) {
		Forbid();
		printf("String to Print: %s\n", str);
		Permit();
	}
#endif

#ifndef USESTDOUT
	struct MsgPort *replyport;
	struct Message *replyMsg;
	struct java_message *mainMsg = new java_message;
	ULONG mysignal;

	if(mainMsg) {
		mainMsg->amigaMessage.mn_Length = sizeof(struct java_message);
		mainMsg->messageType = MESSAGE_TYPE_WRITESTDOUT;
		mainMsg->hashRef = 0xFF000000L;
		mainMsg->message = str;

		if((replyport = CreatePort(NULL,0))) {
			mysignal = 1L << replyport->mp_SigBit;
			mainMsg->amigaMessage.mn_Node.ln_Name = NULL;
			mainMsg->amigaMessage.mn_ReplyPort = replyport;

			// Send message to syncer
			PutMsg(globalPort, (Message *)mainMsg);

			// Now wait for reply
			WaitPort(replyport);
			while((replyMsg = GetMsg(replyport)));
                        DeletePort(replyport);
                }
		delete mainMsg;
	}
#else
	Forbid();
	printf(str);
	Permit();
#endif
}

unsigned long JSystemPrintStream::j_setError(Frame *callerFrame) {
	// COME BACK !!!!
	callerFrame->pop();
	return 0;
}

unsigned long JSystemPrintStream::j_writeAB(Frame *callerFrame) {
	unsigned long arrRef = callerFrame->pop();
	/*unsigned long me =*/ callerFrame->pop();

	ObjectInfo *arrInf = globalObjectStack->getObjectInfo(arrRef);
	if(!arrInf) return newException("java/lang/NullPointerException", callerFrame);

	unsigned long arrSize = 0L;
	char *arrContent = NULL;

	ObjectField *field = arrInf->getField(globalStringRepository->addString("<size>"));
	if(field) arrSize = field->getLong();
	field = arrInf->getField(globalStringRepository->addString("<content>"));
	if(field) arrContent = (char *)field->getGeneric();

	if(!arrContent) return newException("java/lang/NullPointerException", callerFrame);

	char *myBuf = new char[arrSize+1];
	if(!myBuf) return newException("java/lang/OutOfMemoryError", callerFrame);
	for(unsigned long i=0; i<arrSize; i++) myBuf[i] = arrContent[i];
	myBuf[arrSize] = 0;
	printString(myBuf);
	delete[] myBuf;
	return 0;
}

unsigned long JSystemPrintStream::j_writeABII(Frame *callerFrame) {
	unsigned long len = callerFrame->pop();
	unsigned long ofs = callerFrame->pop();
	unsigned long arrRef = callerFrame->pop();
	/*unsigned long me =*/ callerFrame->pop();

	ObjectInfo *arrInf = globalObjectStack->getObjectInfo(arrRef);
	if(!arrInf) return newException("java/lang/NullPointerException", callerFrame);

	unsigned long arrSize = 0L;
	char *arrContent = NULL;

	ObjectField *field = arrInf->getField(globalStringRepository->addString("<size>"));
	if(field) arrSize = field->getLong();
	field = arrInf->getField(globalStringRepository->addString("<content>"));
	if(field) arrContent = (char *)field->getGeneric();

	if(!arrContent) return newException("java/lang/NullPointerException", callerFrame);
	if((ofs >= arrSize) || (ofs+len > arrSize)) return newException("java/lang/ArrayIndexOutOfBoundsException", callerFrame);

	char *myBuf = new char[len+1];
	if(!myBuf) return newException("java/lang/OutOfMemoryError", callerFrame);
	for(unsigned long i=0; i<len; i++) myBuf[i] = arrContent[ofs+i];
	myBuf[len] = 0;
	printString(myBuf);
	delete[] myBuf;
	return 0;
}

unsigned long JSystemPrintStream::j_writeI(Frame *callerFrame) {
	unsigned long val = callerFrame->pop();
	callerFrame->pop();

	char *myBuf = new char[2];
	if(!myBuf) return newException("java/lang/OutOfMemoryError", callerFrame);
	myBuf[0] = (char)val;
	myBuf[1] = 0;
	printString(myBuf);
	delete[] myBuf;
	return 0;
}
