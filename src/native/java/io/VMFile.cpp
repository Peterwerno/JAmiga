/*
 * File:    native/java/io/VMFile.cpp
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
 * Implementation of native methods in the java.io.File - class
 *
 * EXCEPTION:
 * This file has a prepended VM because it would otherwise overwrite the
 * the file.h - include from the standard c includes!
 */

#include "VMFile.h"
#include "StringRepository.h"
#include "Stack.h"
#include "native/java/lang/reflect.h"
#include "native/java/lang/VMString.h"

#ifdef __AMIGA__
#include <proto/dos.h>
#include <proto/exec.h>
#include <dos/dosextens.h>
//#include <clib/dos_protos.h>
//#include <clib/exec_protos.h>
#endif

// Create a new instance of JFile

JFile::JFile() : Java() {
    load("java/io/File.class");

#ifdef __AMIGA__
    ref_listRoots = globalStringRepository->addString("listRoots()[Ljava/io/File;");
#endif
    ref_isFileInternalL = globalStringRepository->addString("isFileInternal(Ljava/lang/String;)Z");
    ref_isDirectoryInternalL = globalStringRepository->addString("isDirectoryInternal(Ljava/lang/String;)Z");
    ref_canReadInternalL = globalStringRepository->addString("canReadInternal(Ljava/lang/String;)Z");
    ref_canWriteInternalL = globalStringRepository->addString("canWriteInternal(Ljava/lang/String;)Z");
    ref_deleteInternalL = globalStringRepository->addString("deleteInternal(Ljava/lang/String;)Z");
    ref_existsInternalL = globalStringRepository->addString("existsInternal(Ljava/lang/String;)Z");
    ref_lastModifiedInternalL = globalStringRepository->addString("lastModifiedInternal(Ljava/lang/String;)J");
    ref_lengthInternalL = globalStringRepository->addString("lengthInternal(Ljava/lang/String;)J");
    ref_listInternalL = globalStringRepository->addString("listInternal(Ljava/lang/String;)[Ljava/lang/String;");
    ref_mkdirInternalL = globalStringRepository->addString("mkdirInternal(Ljava/lang/String;)Z");
    ref_createInternalL = globalStringRepository->addString("createInternal(Ljava/lang/String;)Z");
    ref_setReadOnlyInternalL = globalStringRepository->addString("setReadOnlyInternal(Ljava/lang/String;)Z");
    ref_renameToInternalLL = globalStringRepository->addString("renameToInternal(Ljava/lang/String;Ljava/lang/String;)Z");
    ref_setLastModifiedInternalLJ = globalStringRepository->addString("setLastModifiedInternal(Ljava/lang/String;J)Z");

    refSize   = globalStringRepository->addString("<size>");
    refLength = globalStringRepository->addString("<length>");
    refContent= globalStringRepository->addString("<content>");
}

// Remove JFile from memory

JFile::~JFile() {
    // Do nothing (yet)
}

// runMethod: redirects to internal implementation if native method is requested

unsigned long JFile::runMethod(int methodNum, Frame *callerFrame) {
    if(!(status & JAVA_STATUS_INITIALIZED)) initialize();

#ifdef __AMIGA__
    if(methodNum == ref_listRoots) return j_listRoots(callerFrame);
#endif
    if(methodNum == ref_isFileInternalL) return j_isFileInternalL(callerFrame);
    if(methodNum == ref_isDirectoryInternalL) return j_isDirectoryInternalL(callerFrame);
    if(methodNum == ref_canReadInternalL) return j_canReadInternalL(callerFrame);
    if(methodNum == ref_canWriteInternalL) return j_canWriteInternalL(callerFrame);
    if(methodNum == ref_deleteInternalL) return j_deleteInternalL(callerFrame);
    if(methodNum == ref_existsInternalL) return j_existsInternalL(callerFrame);
    if(methodNum == ref_lastModifiedInternalL) return j_lastModifiedInternalL(callerFrame);
    if(methodNum == ref_lengthInternalL) return j_lengthInternalL(callerFrame);
    if(methodNum == ref_listInternalL) return j_listInternalL(callerFrame);
    if(methodNum == ref_mkdirInternalL) return j_mkdirInternalL(callerFrame);
    if(methodNum == ref_createInternalL) return j_createInternalL(callerFrame);
    if(methodNum == ref_setReadOnlyInternalL) return j_setReadOnlyInternalL(callerFrame);
    if(methodNum == ref_renameToInternalLL) return j_renameToInternalLL(callerFrame);
    if(methodNum == ref_setLastModifiedInternalLJ) return j_setLastModifiedInternalLJ(callerFrame);
    return Java::runMethod(methodNum, callerFrame);
}

/* as all the native implemented methods in this
 * class receive a String-argument, this method
 * returns the same String as a C-String, so that
 * file-system-searches can be performed...
 *
 * attention, the CALLER must free the memory
 * of the string again!!!!
 */

char *JFile::turnToCString(unsigned long hashRef) {
    ObjectInfo *objInf = globalObjectStack->getObjectInfo(hashRef);
    if(!objInf) return NULL;
    ObjectField *field = objInf->getField(refLength);
    if(!field) return NULL;
    signed long strLen = field->getLong();
    field = objInf->getField(refContent);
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

#ifdef __AMIGA__
// j_listRoots: returns an array of File showing all Volumes

unsigned long JFile::j_listRoots(Frame *callerFrame) {
    // static method
    int count = 0;
    DosList *dl = LockDosList(LDF_VOLUMES|LDF_READ);

	 while((dl = NextDosEntry(dl, LDF_VOLUMES))) {
        count++;
    }
    UnLockDosList(LDF_VOLUMES|LDF_READ);

    JArray *arrCl = (JArray *)globalClassStack->loadClass("java/lang/reflect/Array");
    JString *strCl = (JString *)globalClassStack->loadClass("java/lang/String");
    Java   *fileCl = globalClassStack->loadClass("java/io/File");
    if(arrCl && strCl) {
        unsigned long arrRef = arrCl->aCreate("Ljava/io/File;", count);
        ObjectInfo *arrInf = globalObjectStack->getObjectInfo(arrRef);
        if(arrInf) {
            unsigned long *content = new unsigned long[count];
            if(content) {
                ObjectField *field = arrInf->getField(refSize);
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
                            delete[] realName;
                            return exc;
                        }

                        content[pos++] = fileRef;
                        delete[] realName;
                    }
                }
                UnLockDosList(LDF_VOLUMES|LDF_READ);

                field = arrInf->getField(refContent);
                if(field)
                	  field->setGeneric((char *)content);
                else
                    delete[] content;
            }
        }
        callerFrame->push(arrRef);
    }
    else
        callerFrame->push(0xFF000000L);

    return 0L;
}
#endif

// j_isFileInternalL: returns if this is a File

unsigned long JFile::j_isFileInternalL(Frame *callerFrame) {
    unsigned long strRef = callerFrame->pop();
    callerFrame->pop(); // "me"
    char *theStr = turnToCString(strRef);
    if(!theStr) return newException("java/lang/NullPointerException", callerFrame);
#ifdef __AMIGA__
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
#else
    callerFrame->push(1L);
#endif
    delete[] theStr;
    return 0L;
}

// j_isDirectoryInternalL: returns if file is a Directory

unsigned long JFile::j_isDirectoryInternalL(Frame *callerFrame) {
    unsigned long strRef = callerFrame->pop();
    callerFrame->pop();
    char *theStr = turnToCString(strRef);
    if(!theStr) return newException("java/io/IOException", callerFrame);

#ifdef __AMIGA__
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
#else
    callerFrame->push(0L);
#endif
    delete[] theStr;
    return 0L;
}

// j_canReadInternalL: returns if the file can be read

unsigned long JFile::j_canReadInternalL(Frame *callerFrame) {
    unsigned long strRef = callerFrame->pop();
    callerFrame->pop();
    char *theStr = turnToCString(strRef);
    if(!theStr) return newException("java/io/IOException", callerFrame);

#ifdef __AMIGA__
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
#else
    callerFrame->push(1L);
#endif
    delete[] theStr;
    return 0L;
}

// j_canWriteInternalL: returns if the file can be written

unsigned long JFile::j_canWriteInternalL(Frame *callerFrame) {
    unsigned long strRef = callerFrame->pop();
    callerFrame->pop();
    char *theStr = turnToCString(strRef);
    if(!theStr) return newException("java/io/IOException", callerFrame);

#ifdef __AMIGA__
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
#else
    callerFrame->push(1L);
#endif
    delete[] theStr;
    return 0L;
}

// j_deleteInternalL: deletes a file

unsigned long JFile::j_deleteInternalL(Frame *callerFrame) {
    unsigned long strRef = callerFrame->pop();
    callerFrame->pop();
    char *theStr = turnToCString(strRef);
    if(!theStr) return newException("java/io/IOException", callerFrame);

#ifdef __AMIGA__
    if(DeleteFile(theStr) == DOSFALSE)
        callerFrame->push(0L);
    else
        callerFrame->push(1L);
#endif

    delete[] theStr;
    return 0L;
}

// j_existsInternalL: checks if a file exists

unsigned long JFile::j_existsInternalL(Frame *callerFrame) {
    unsigned long strRef = callerFrame->pop();
    callerFrame->pop();
    char *theStr = turnToCString(strRef);
    if(!theStr) return newException("java/io/IOException", callerFrame);

#ifdef __AMIGA__
    BPTR lock = Lock(theStr, SHARED_LOCK);
    if(lock) {
        UnLock(lock);
        callerFrame->push(1L);
    }
    else callerFrame->push(0L);
#endif

    delete[] theStr;
    return 0L;
}

// lastModifiedInternalL: returns the last modified date

unsigned long JFile::j_lastModifiedInternalL(Frame *callerFrame) {
    unsigned long strRef = callerFrame->pop();
    callerFrame->pop();
    char *theStr = turnToCString(strRef);
    if(!theStr) return newException("java/io/IOException", callerFrame);

    callerFrame->push(0L); // COME BACK !!!!
    callerFrame->push(0L);

    delete[] theStr;
    return 0L;
}

// j_lengthInternalL: returns the file-length

unsigned long JFile::j_lengthInternalL(Frame *callerFrame) {
    unsigned long strRef = callerFrame->pop();
    callerFrame->pop();
    char *theStr = turnToCString(strRef);
    if(!theStr) return newException("java/io/IOException", callerFrame);

#ifdef __AMIGA__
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
#else
    callerFrame->push(0L);
    callerFrame->push(0L);
#endif

    delete[] theStr;
    return 0L;
}

// j_listInternalL: returns a list of files in a directory

unsigned long JFile::j_listInternalL(Frame *callerFrame) {
    // COME BACK !!!!
    callerFrame->pop();	// String pathname parameter
    callerFrame->pop();	// "me"
    callerFrame->push(JAVA_NULL);	// return NULL
    return 0L;
}

// j_mkdirInternalL: creates a new directory

unsigned long JFile::j_mkdirInternalL(Frame *callerFrame) {
    unsigned long strRef = callerFrame->pop();
    callerFrame->pop();
    char *theStr = turnToCString(strRef);
    if(!theStr) return newException("java/io/IOException", callerFrame);

#ifdef __AMIGA__
    BPTR lock = CreateDir(theStr);
    if(lock) {
        UnLock(lock);
        callerFrame->push(1L);
    }
    else
        callerFrame->push(0L);
#else
    callerFrame->push(0L);
#endif

    delete[] theStr;
    return 0L;
}

// j_createInternalL: creates a new File

unsigned long JFile::j_createInternalL(Frame *callerFrame) {
    unsigned long strRef = callerFrame->pop();
    char *theStr = turnToCString(strRef);
    if(!theStr) return newException("java/io/IOException", callerFrame);

#ifdef __AMIGA__
    BPTR handle = Open(theStr, MODE_NEWFILE);
    if(handle) Close(handle);

    callerFrame->push(handle?1L:0L);
#else
    callerFrame->push(0L);
#endif

    delete[] theStr;
    return 0L;
}

// j_setReadOnlyInternalL: sets a file to read only

unsigned long JFile::j_setReadOnlyInternalL(Frame *callerFrame) {
    unsigned long strRef = callerFrame->pop();
    callerFrame->pop();
    char *theStr = turnToCString(strRef);
    if(!theStr) return newException("java/io/IOException", callerFrame);

    callerFrame->push(1L);	// COME BACK !!!!

    delete[] theStr;
    return 0L;
}

// j_renameToInternalLL: renames a file

unsigned long JFile::j_renameToInternalLL(Frame *callerFrame) {
    unsigned long strTo = callerFrame->pop();
    unsigned long strFrom = callerFrame->pop();
    callerFrame->pop();
    char *fromStr = turnToCString(strFrom);
    if(!fromStr) return newException("java/io/IOException", callerFrame);
    char *toStr = turnToCString(strTo);
    if(!toStr) {
        delete[] fromStr;
        return newException("java/io/IOException", callerFrame);
    }

#ifdef __AMIGA__
    if(Rename(fromStr, toStr) == DOSFALSE)
        callerFrame->push(0L);
    else
        callerFrame->push(1L);
#else
    callerFrame->push(0L);
#endif

    delete[] fromStr;
    delete[] toStr;
    return 0L;
}

// j_setLastModifiedInternalLJ: sets the last modified date of a file

unsigned long JFile::j_setLastModifiedInternalLJ(Frame *callerFrame) {
    // COME BACK !!!!
    callerFrame->pop();	// timevalLo
    callerFrame->pop();	// timevalHi
    callerFrame->pop();	// String pathname parameter
    callerFrame->pop();	// "me"
    callerFrame->push(0L);	// return false
    return 0L;
}
