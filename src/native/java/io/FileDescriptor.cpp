/*
 * File:    native/java/io/FileDescriptor.cpp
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
 * Implementation of the native methods in java.io.FileDescriptor
 */

#include "FileDescriptor.h"
#include "StringRepository.h"
#include "Stack.h"
#include "JAmiga.h"

// Create a new instance of JFileDescriptor

JFileDescriptor::JFileDescriptor() : Java() {
    load("java/io/FileDescriptor.class");

    ref_nativeInit = globalStringRepository->addString("nativeInit()V");
    ref_nativeOpenLI = globalStringRepository->addString("nativeOpen(Ljava/lang/String;I)J");
    ref_nativeCloseJ = globalStringRepository->addString("nativeClose(J)J");
    ref_nativeWriteByteJB = globalStringRepository->addString("nativeWriteByte(JI)J");
    ref_nativeWriteBufJABII = globalStringRepository->addString("nativeWriteBuf(J[BII)J");
    ref_nativeReadByteJ = globalStringRepository->addString("nativeReadByte(J)I");
    ref_nativeReadBufJABII = globalStringRepository->addString("nativeReadBuf(J[BII)I");
    ref_nativeAvailableJ = globalStringRepository->addString("nativeAvailable(J)I");
    ref_nativeSeekJJIZ = globalStringRepository->addString("nativeSeek(JJIZ)J");
    ref_nativeGetFilePointerJ = globalStringRepository->addString("nativeGetFilePointer(J)J");
    ref_nativeGetLengthJ = globalStringRepository->addString("nativeGetLength(J)J");
    ref_nativeSetLengthJJ = globalStringRepository->addString("nativeSetLength(JJ)V");
    ref_nativeValidJ = globalStringRepository->addString("nativeValid(J)Z");
    ref_nativeSyncJ = globalStringRepository->addString("nativeSync(J)V");

    refSize = globalStringRepository->addString("<size>");
    refContent = globalStringRepository->addString("<content>");
}

// Remove JFileDescriptor from memory

JFileDescriptor::~JFileDescriptor() {
    // Do nothing (yet)
}

// runMethod: checks, if native method has been called

unsigned long JFileDescriptor::runMethod(int methodNum, Frame *callerFrame) {
    if(!(status & JAVA_STATUS_INITIALIZED)) initialize();

    if(methodNum == ref_nativeInit) return j_nativeInit(callerFrame);
    if(methodNum == ref_nativeOpenLI) return j_nativeOpenLI(callerFrame);
    if(methodNum == ref_nativeCloseJ) return j_nativeCloseJ(callerFrame);
    if(methodNum == ref_nativeWriteByteJB) return j_nativeWriteByteJB(callerFrame);
    if(methodNum == ref_nativeWriteBufJABII) return j_nativeWriteBufJABII(callerFrame);
    if(methodNum == ref_nativeReadByteJ) return j_nativeReadByteJ(callerFrame);
    if(methodNum == ref_nativeReadBufJABII) return j_nativeReadBufJABII(callerFrame);
    if(methodNum == ref_nativeAvailableJ) return j_nativeAvailableJ(callerFrame);
    if(methodNum == ref_nativeSeekJJIZ) return j_nativeSeekJJIZ(callerFrame);
    if(methodNum == ref_nativeGetFilePointerJ) return j_nativeGetFilePointerJ(callerFrame);
    if(methodNum == ref_nativeGetLengthJ) return j_nativeGetLengthJ(callerFrame);
    if(methodNum == ref_nativeSetLengthJJ) return j_nativeSetLengthJJ(callerFrame);
    if(methodNum == ref_nativeValidJ) return j_nativeValidJ(callerFrame);
    if(methodNum == ref_nativeSyncJ) return j_nativeSyncJ(callerFrame);
    return Java::runMethod(methodNum, callerFrame);
}

// j_nativeInit: Initialize the FileDescriptor class

unsigned long JFileDescriptor::j_nativeInit(Frame *callerFrame) {
    // static method
    ObjectInfo *objInf = globalObjectStack->getObjectInfo(classHashRef);
    if(!objInf) return newException("java/lang/NullPointerException", callerFrame);

    Java *clOut = globalClassStack->loadClass("java/io/VMStdOut");
    unsigned long outhash = clOut->instantiate();

    ObjectField *field = objInf->getField(globalStringRepository->addString("in"));
    if(field) {
        unsigned long inHash = field->getLong();
        ObjectInfo *inInf = globalObjectStack->getObjectInfo(inHash);
        if(inInf) {
            field = inInf->getField(globalStringRepository->addString("nativeFd"));
            if(field) field->setQWord(0L, 0L);	// nativeFD 0L is reserved for stdio
        }
    }

    field = objInf->getField(globalStringRepository->addString("out"));
    if(field) field->setLong(outhash);

    field = objInf->getField(globalStringRepository->addString("err"));
    if(field) field->setLong(outhash);

    return 0L;
}

// j_nativeOpenLI: Opens a file in a given mode

unsigned long JFileDescriptor::j_nativeOpenLI(Frame *callerFrame) {
    unsigned long mode = callerFrame->pop();
    unsigned long strRef = callerFrame->pop();
    /*unsigned long me =*/ callerFrame->pop();

    // get String length & content first
    int strLength = 0;
    unsigned short *content = NULL;
    ObjectInfo *strInf = globalObjectStack->getObjectInfo(strRef);
    if(!strInf) return newException("java/lang/NullPointerException", callerFrame);
    ObjectField *field = strInf->getField(globalStringRepository->addString("<length>"));
    if(!field) return newException("java/lang/NullPointerException", callerFrame);
    strLength = field->getLong();
    field = strInf->getField(globalStringRepository->addString("<content>"));
    if(!field) return newException("java/lang/NullPointerException", callerFrame);
    content = (unsigned short *)field->getGeneric();

    // Now transform Java-String to C-String
    int refID = globalStringRepository->addJavaString(strLength, content);
    char *fileName = globalStringRepository->getEntry(refID)->getCString();

    // Determine file mode
    int fileMode;
    if((mode & 4) == 4)
        fileMode = MESSAGE_TYPE_OPENFILEAPPEND;
    else {
        switch(mode & 3) {
            case 1: // READ
                fileMode = MESSAGE_TYPE_OPENFILEREAD;
                break;
            case 2: // WRITE
                fileMode = MESSAGE_TYPE_OPENFILEWRITE;
                break;
            case 3: // READ/WRITE
                fileMode = MESSAGE_TYPE_OPENFILERW;
                break;
            default:	// NONE, return error
                callerFrame->push(0xFFFFFFFFL);	// -1L indicates error
                callerFrame->push(0xFFFFFFFFL);
                return 0L;
        }
    }

    // Now open file
    unsigned long *result = (unsigned long *)sendMessage(fileMode, 0L, fileName);
    if(!result) {
        // error occurred
        callerFrame->push(0xFFFFFFFFL);
        callerFrame->push(0xFFFFFFFFL);
    }
    else {
        callerFrame->push(0L);
        callerFrame->push(*result);
        delete result;
    }
    return 0L;
}

// j_nativeCloseJ: closes a file

unsigned long JFileDescriptor::j_nativeCloseJ(Frame *callerFrame) {
    unsigned long loVal = callerFrame->pop();
    /*unsigned long hiVal =*/ callerFrame->pop();
    /*unsigned long me =*/ callerFrame->pop();

    unsigned long *result = (unsigned long *)sendMessage(MESSAGE_TYPE_CLOSEFILE, loVal, NULL);
    if(!result) return newException("java/io/IOException", callerFrame);
    callerFrame->push(0L);
    callerFrame->push(*result);
    delete result;
    return 0L;
}

// j_nativeWriteByteJB: write a byte to a file

unsigned long JFileDescriptor::j_nativeWriteByteJB(Frame *callerFrame) {
    char byteOut = callerFrame->pop();
    unsigned long loVal = callerFrame->pop();
    /*unsigned long hiVal =*/ callerFrame->pop();
    /*unsigned long me =*/ callerFrame->pop();

    unsigned long *result = (unsigned long *)sendMessage(MESSAGE_TYPE_FILEWRITE, loVal, (char *)&byteOut, 1);
    if(!result) return newException("java/io/IOException", callerFrame);
    callerFrame->push(0L);
    callerFrame->push(*result);
    delete result;
    return 0L;
}

// j_nativeWriteBufJABII: Writes an array of bytes to a file

unsigned long JFileDescriptor::j_nativeWriteBufJABII(Frame *callerFrame) {
    signed long length = callerFrame->pop();
    signed long offset = callerFrame->pop();
    unsigned long arrRef = callerFrame->pop();
    unsigned long loVal = callerFrame->pop();
    /*unsigned long hiVal =*/ callerFrame->pop();
    /*unsigned long me =*/ callerFrame->pop();

    // Get array length & content first
    signed long arrSize = 0;
    char *content = NULL;
    ObjectInfo *arrInf = globalObjectStack->getObjectInfo(arrRef);
    if(!arrInf) return newException("java/lang/NullPointerException", callerFrame);
    ObjectField *field = arrInf->getField(refSize);
    if(!field) return newException("java/lang/NullPointerException", callerFrame);
    arrSize = field->getLong();
    field = arrInf->getField(refContent);
    if(!field) return newException("java/lang/NullPointerException", callerFrame);
    if((offset >= arrSize) || ((offset + length) > arrSize)) return newException("java/lang/ArrayIndexOutOfBoundsException", callerFrame);

    unsigned long *result = (unsigned long *)sendMessage(MESSAGE_TYPE_FILEWRITE, loVal, &content[offset], length);
    if(!result) return newException("java/io/IOException", callerFrame);
    callerFrame->push(0L);
    callerFrame->push(*result);
    delete result;
    return 0L;
}

// j_nativeReadByteJ: reads a single byte from a file

unsigned long JFileDescriptor::j_nativeReadByteJ(Frame *callerFrame) {
    unsigned long loVal = callerFrame->pop();
    /*unsigned long hiVal =*/ callerFrame->pop();
    /*unsigned long me =*/ callerFrame->pop();

    char buffer = 0;
    unsigned long *result = (unsigned long *)sendMessage(MESSAGE_TYPE_FILEREAD, loVal, &buffer, 1);
    if(!result) return newException("java/io/IOException", callerFrame);
    delete result;
    callerFrame->push((signed long)buffer);
    return 0L;
}

// j_nativeReadBufJABII: reads a number of bytes from a file into an array

unsigned long JFileDescriptor::j_nativeReadBufJABII(Frame *callerFrame) {
    signed long length = callerFrame->pop();
    signed long offset = callerFrame->pop();
    unsigned long arrRef = callerFrame->pop();
    unsigned long loVal = callerFrame->pop();
    /*unsigned long hiVal =*/ callerFrame->pop();
    /*unsigned long me =*/ callerFrame->pop();

    // First get array size & content
    signed long arrSize = 0L;
    char *content = NULL;
    ObjectInfo *arrInf = globalObjectStack->getObjectInfo(arrRef);
    if(arrInf) return newException("java/lang/NullPointerException", callerFrame);
    ObjectField *field = arrInf->getField(refSize);
    if(!field) return newException("java/lang/NullPointerException", callerFrame);
    arrSize = field->getLong();
    field = arrInf->getField(refContent);
    if(!field) return newException("java/lang/NullPointerException", callerFrame);
    content = field->getGeneric();
    if((offset >= arrSize) || ((offset + length) > arrSize)) return newException("java/lang/ArrayIndexOutOfBoundsException", callerFrame);

    unsigned long *result = (unsigned long *)sendMessage(MESSAGE_TYPE_FILEREAD, loVal, &content[offset], length);
    if(!result) return newException("java/io/IOException", callerFrame);
    callerFrame->push(0L);
    callerFrame->push(*result);
    delete result;
    return 0L;
}

// j_nativeAvailableJ: returns the number of bytes available for reading

unsigned long JFileDescriptor::j_nativeAvailableJ(Frame *callerFrame) {
    unsigned long loVal = callerFrame->pop();
    /*unsigned long hiVal =*/ callerFrame->pop();
    /*unsigned long me =*/ callerFrame->pop();

    // get File Size first
    unsigned long *filesize = (unsigned long *)sendMessage(MESSAGE_TYPE_FILESIZE, loVal, NULL);
    if(!filesize) return newException("java/io/IOException", callerFrame);

    // then get current position in file
    unsigned long *filepos  = (unsigned long *)sendMessage(MESSAGE_TYPE_FILEGETPOS, loVal, NULL);
    if(!filepos) { delete filesize; return newException("java/io/IOException", callerFrame); }

    // Okay, now calculate difference:
    callerFrame->push(0L);
    callerFrame->push(*filesize - *filepos);
    delete filepos;
    delete filesize;
    return 0L;
}

// j_nativeSeekJJIZ: seek to another position in file

unsigned long JFileDescriptor::j_nativeSeekJJIZ(Frame *callerFrame) {
    /*unsigned long seekEOF =*/ callerFrame->pop();
    unsigned long whence  = callerFrame->pop();
    signed long loOffset= callerFrame->pop();
    /*unsigned long hiOffset=*/ callerFrame->pop();
    unsigned long loHandle= callerFrame->pop();
    /*unsigned long hiHandle=*/ callerFrame->pop();
    /*unsigned long me =*/ callerFrame->pop();

    unsigned long *result = NULL;

    switch(whence) {
        case 0:	// from beginning (SET)
            result = (unsigned long *)sendMessage(MESSAGE_TYPE_FILESETPOS, loHandle, NULL, loOffset);
            break;

        case 1:	// from current position
            {
                signed long *currpos = (signed long *)sendMessage(MESSAGE_TYPE_FILEGETPOS, loHandle, NULL);
                if(!currpos) return newException("java/io/IOException", callerFrame);
                result = (unsigned long *)sendMessage(MESSAGE_TYPE_FILESETPOS, loHandle, NULL, *currpos + loOffset);
                delete currpos;
            }
            break;

        case 2:	// from END of file
            {
                signed long *filesize = (signed long *)sendMessage(MESSAGE_TYPE_FILESIZE, loHandle, NULL);
                if(!filesize) return newException("java/io/IOException", callerFrame);
                result = (unsigned long *)sendMessage(MESSAGE_TYPE_FILESETPOS, loHandle, NULL, *filesize + loOffset);
                delete filesize;
            }
            break;

        default:	// ERROR
            return newException("java/io/IOException", callerFrame);
    }

    if(!result) return newException("java/io/IOException", callerFrame);
    callerFrame->push(0L);
    callerFrame->push(*result);
    delete result;
    return 0L;
}

// j_nativeGetFilePointerJ: gets the current position in the file

unsigned long JFileDescriptor::j_nativeGetFilePointerJ(Frame *callerFrame) {
    unsigned long loHandle = callerFrame->pop();
    /*unsigned long hiHandle =*/ callerFrame->pop();
    /*unsigned long me =*/ callerFrame->pop();

    unsigned long *result = (unsigned long *)sendMessage(MESSAGE_TYPE_FILEGETPOS, loHandle, NULL);
    if(!result) return newException("java/io/IOException", callerFrame);
    callerFrame->push(0L);
    callerFrame->push(*result);
    delete result;
    return 0L;
}

// j_nativeGetLengthJ: returns the size of a file

unsigned long JFileDescriptor::j_nativeGetLengthJ(Frame *callerFrame) {
    unsigned long loHandle = callerFrame->pop();
    /*unsigned long hiHandle =*/ callerFrame->pop();
    /*unsigned long me =*/ callerFrame->pop();

    unsigned long *result = (unsigned long *)sendMessage(MESSAGE_TYPE_FILESIZE, loHandle, NULL);
    if(!result) return newException("java/io/IOException", callerFrame);
    callerFrame->push(0L);
    callerFrame->push(*result);
    delete result;
    return 0L;
}

// j_nativeSetLengthJJ: sets the size of a file

unsigned long JFileDescriptor::j_nativeSetLengthJJ(Frame *callerFrame) {
    unsigned long loLen    = callerFrame->pop();
    /*unsigned long hiLen    =*/ callerFrame->pop();
    unsigned long loHandle = callerFrame->pop();
    /*unsigned long hiHandle =*/ callerFrame->pop();
    /*unsigned long me =*/ callerFrame->pop();

    unsigned long *result = (unsigned long *)sendMessage(MESSAGE_TYPE_FILESETLEN, loHandle, NULL, loLen);
    if(!result) return newException("java/io/IOException", callerFrame);
    delete result;
    return 0L;
}

// j_nativeValidJ: checks, if a given handle is (still) valid

unsigned long JFileDescriptor::j_nativeValidJ(Frame *callerFrame) {
    unsigned long loHandle = callerFrame->pop();
    callerFrame->pop(); // pop "Hi" part from stack
    callerFrame->pop(); // Reference to "me" not needed

    unsigned long *result = (unsigned long *)sendMessage(MESSAGE_TYPE_CHECKHANDLE, loHandle, NULL);
    if(!result) return newException("java/lang/OutOfMemoryError", callerFrame);
    callerFrame->push(*result);
    delete result;
    return 0L;
}

// j_nativeSyncJ: synchronize file (unnessecary on Amigas)

unsigned long JFileDescriptor::j_nativeSyncJ(Frame *callerFrame) {
    /*unsigned long loHandle =*/ callerFrame->pop();
    /*unsigned long hiHandle =*/ callerFrame->pop();
    /*unsigned long me =*/ callerFrame->pop();
    // Purpously do nothing here!
    return 0L;
}
