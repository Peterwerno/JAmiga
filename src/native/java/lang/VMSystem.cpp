/*
 * File:    native/java/lang/VMSystem.cpp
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
 * implementing the native methods of the VMSystem - class (GNU Classpath)
 */

#include <time.h>

#include "VMSystem.h"
#include "StringRepository.h"
#include "Stack.h"
#include "reflect.h"
#include "AmigaSpec.h"

// Create a new instance of JVMSystem:

JVMSystem::JVMSystem() : Java() {
    ref_arraycopyLILII = globalStringRepository->addString("arraycopy(Ljava/lang/Object;ILjava/lang/Object;II)V");
    ref_identityHashCodeL = globalStringRepository->addString("identityHashCode(Ljava/lang/Object;)I");
    ref_isWordsBigEndian = globalStringRepository->addString("isWordsBigEndian()Z");
    ref_mapLibraryNameL = globalStringRepository->addString("mapLibraryName(Ljava/lang/String;)Ljava/lang/String;");
    ref_setInL = globalStringRepository->addString("setIn(Ljava/io/InputStream;)V");
    ref_setOutL = globalStringRepository->addString("setOut(Ljava/io/PrintStream;)V");
    ref_setErrL = globalStringRepository->addString("setErr(Ljava/io/PrintStream;)V");
    ref_currentTimeMillis = globalStringRepository->addString("currentTimeMillis()J");

    ref_makeStandardInputStream = globalStringRepository->addString("makeStandardInputStream()Ljava/io/InputStream;");
    ref_makeStandardOutputStream = globalStringRepository->addString("makeStandardOutputStream()Ljava/io/PrintStream;");
    ref_makeStandardErrorStream = globalStringRepository->addString("makeStandardErrorStream()Ljava/io/PrintStream;");

    refType = globalStringRepository->addString("<type>");
    refSize = globalStringRepository->addString("<size>");
    refContent = globalStringRepository->addString("<content>");
    refIn = globalStringRepository->addString("in");
    refOut = globalStringRepository->addString("out");
    refErr = globalStringRepository->addString("err");

    load("java/lang/VMSystem.class");
}

// Remove JVMSystem from memory

JVMSystem::~JVMSystem() {
    // Do nothing (yet)
}

// runMethod: run a method (identified by methodNum)

unsigned long JVMSystem::runMethod(int methodNum, Frame *callerFrame) {
    if(!(status & JAVA_STATUS_INITIALIZED)) initialize();

#ifdef JDEBUG
    if(debug) {
        printf("!!!! Running JVMSystem::%s\n", globalStringRepository->getEntry(methodNum)->getCString());
    }
#endif

    if(methodNum == ref_arraycopyLILII) return j_arraycopyLILII(callerFrame);
    if(methodNum == ref_identityHashCodeL) return j_identityHashCodeL(callerFrame);
    if(methodNum == ref_isWordsBigEndian) return j_isWordsBigEndian(callerFrame);
    if(methodNum == ref_mapLibraryNameL) return j_mapLibraryNameL(callerFrame);
    if(methodNum == ref_setInL) return j_setInL(callerFrame);
    if(methodNum == ref_setOutL) return j_setOutL(callerFrame);
    if(methodNum == ref_setErrL) return j_setErrL(callerFrame);
    if(methodNum == ref_currentTimeMillis) return j_currentTimeMillis(callerFrame);

    if(methodNum == ref_makeStandardInputStream) return j_makeStandardInputStream(callerFrame);
    if(methodNum == ref_makeStandardOutputStream) return j_makeStandardOutputStream(callerFrame);
    if(methodNum == ref_makeStandardErrorStream) return j_makeStandardErrorStream(callerFrame);

    return Java::runMethod(methodNum, callerFrame);
}

// j_arraycopy: implementation of arraycopy method

unsigned long JVMSystem::j_arraycopyLILII(Frame *callerFrame) {
    signed long length = callerFrame->pop();
    signed long destStart = callerFrame->pop();
    unsigned long arrDestRef = callerFrame->pop();
    signed long srcStart = callerFrame->pop();
    unsigned long arrSrcRef = callerFrame->pop();

    ObjectInfo *arrDestInf = globalObjectStack->getObjectInfo(arrDestRef);
    ObjectInfo *arrSrcInf  = globalObjectStack->getObjectInfo(arrSrcRef);
    if(!arrDestInf || !arrSrcInf) return newException("java/lang/NullPointerException", callerFrame);

    signed long srcSize = 0L;
    signed long destSize = 0L;
    unsigned char *srcContent = NULL;
    unsigned char *destContent = NULL;
    unsigned long srcType = 0L;
    unsigned long destType = 0L;

    ObjectField *field = arrDestInf->getField(refType);
    if(field) destType = field->getLong();
    field = arrDestInf->getField(refSize);
    if(field) destSize = field->getLong();
    field = arrDestInf->getField(refContent);
    if(field) destContent = (unsigned char *)field->getGeneric();

    field = arrSrcInf->getField(refType);
    if(field) srcType = field->getLong();
    field = arrSrcInf->getField(refSize);
    if(field) srcSize = field->getLong();
    field = arrSrcInf->getField(refContent);
    if(field) srcContent = (unsigned char *)field->getGeneric();

    if((srcStart >= srcSize) || ((srcStart + length) > srcSize) || (destStart > destSize) || ((destStart + length) > destSize)) return newException("java/lang/IndexOutOfBoundsException", callerFrame);

    if((srcSize == 0L) || (destSize == 0L) || (srcType == 0L) || (destType == 0L) || (srcContent == NULL) || (destContent == NULL) || (srcType != destType)) return newException("java/lang/ArrayStoreException", callerFrame);

    int multiply = 1;
    switch(srcType) {
        case JAVA_ARRAY_REF:
        case JAVA_ARRAY_FLOAT:
        case JAVA_ARRAY_INT:
            multiply = 4;
            break;

        case JAVA_ARRAY_BOOLEAN:
        case JAVA_ARRAY_BYTE:
            multiply = 1;
            break;

        case JAVA_ARRAY_CHAR:
        case JAVA_ARRAY_SHORT:
            multiply = 2;
            break;

        case JAVA_ARRAY_DOUBLE:
        case JAVA_ARRAY_LONG:
            multiply = 8;
            break;
    }

    destStart *= multiply;
    srcStart *= multiply;
    length *= multiply;

    if(arrDestRef == arrSrcRef) {
        if(destStart > srcStart) {
            for(int i=length-1; i>=0; i--)
                destContent[destStart + i] = srcContent[srcStart + i];
        }
        else {
            for(int i=0; i<length; i++)
                destContent[destStart + i] = srcContent[srcStart + i];
        }
    }
    else {
        for(int i=0; i<length; i++)
            destContent[destStart + i] = srcContent[srcStart + i];
    }

    return 0L;
}

// j_identityHashCode: returns the identity Hash Code of an object

unsigned long JVMSystem::j_identityHashCodeL(Frame *callerFrame) {
    // This is actually SUPPOSED to do NOTHING !!!!
    return 0L;
}

// j_isWordsBigEndian: returns wether this system is bigendian

unsigned long JVMSystem::j_isWordsBigEndian(Frame *callerFrame) {
    callerFrame->push(1L);	// Yes, it is!
    return 0L;
}

// j_mapLibraryName: UNFUNCTIONAL HERE !!!

unsigned long JVMSystem::j_mapLibraryNameL(Frame *callerFrame) {
    // Just return the same string...
    return 0L;
}

// j_setIn: set new inputstream

unsigned long JVMSystem::j_setInL(Frame *callerFrame) {
    // static method
    unsigned long objRef = callerFrame->pop();
    Java *clRef = globalClassStack->loadClass("java/lang/System");
    ObjectField *field = clRef->getStaticField(refIn);
    if(field) field->setLong(objRef);
    return 0L;
}

// j_setOut: set new outputstream

unsigned long JVMSystem::j_setOutL(Frame *callerFrame) {
    // static method
    unsigned long objRef = callerFrame->pop();
    Java *clRef = globalClassStack->loadClass("java/lang/System");
    ObjectField *field = clRef->getStaticField(refOut);
    if(field) field->setLong(objRef);
    return 0L;
}

// j_setErr: set new error outputstream

unsigned long JVMSystem::j_setErrL(Frame *callerFrame) {
    // static method
    unsigned long objRef = callerFrame->pop();
    Java *clRef = globalClassStack->loadClass("java/lang/System");
    ObjectField *field = clRef->getStaticField(refErr);
    if(field) field->setLong(objRef);
    return 0L;
}

// j_currentTimeMillis: returns the current time in millisecods

unsigned long JVMSystem::j_currentTimeMillis(Frame *callerFrame) {
#ifdef __AMIGA__
	struct DateStamp *dt = new struct DateStamp;
	DateStamp(dt);

	unsigned long loVal = dt->ds_Days + 2922L;
	unsigned long midVal = 0L;
	unsigned long hiVal = 0L;

	if((loVal & 0xFFFF0000) != 0) {
		midVal = (loVal & 0xFFFF0000L) >> 16;
		loVal &= 0x0000FFFFL;
	}

	loVal *= 1440L;
	midVal *= 1440L;
	loVal += dt->ds_Minute;

	if((loVal & 0xFFFF0000L) != 0) {
		midVal += (loVal & 0xFFFF0000L) >> 16;
		loVal &= 0x0000FFFFL;
	}
	if((midVal & 0xFFFF0000L) != 0) {
		hiVal += (midVal & 0xFFFF0000L) >> 16;
		midVal &= 0x0000FFFFL;
	}

	loVal *= 3000L;
	midVal *= 3000L;
	hiVal *= 3000L;
	loVal += dt->ds_Tick;
	if((loVal & 0xFFFF0000L) != 0L) {
		midVal += (loVal & 0xFFFF0000L) >> 16;
		loVal &= 0x0000FFFFL;
	}
	if((midVal & 0xFFFF0000L) != 0L) {
		hiVal += (midVal & 0xFFFF0000L) >> 16;
		midVal &= 0x0000FFFFL;
	}

	loVal *= 20L;
	midVal *= 20L;
	hiVal *= 20L;
	if((loVal & 0xFFFF0000L) != 0L) {
		midVal += (loVal & 0xFFFF0000L) >> 16;
		loVal &= 0x0000FFFFL;
	}
	if((midVal & 0xFFFF0000L) != 0L) {
		hiVal += (midVal & 0xFFFF0000L) >> 16;
		midVal &= 0x0000FFFFL;
	}
	midVal <<= 16;

	callerFrame->push(hiVal);
	callerFrame->push(midVal | loVal);
	return 0L;

#else
    unsigned long currTime = time(NULL);

    // turn into a java-LONG
    double dbVal = (double)currTime;
    dbVal *= 1000.0;

    double dbHelp = dbVal / 65536.0;
    dbHelp /= 65536.0;

    signed long hiVal = (signed long)dbHelp;
    dbHelp = (double)hiVal;
    dbHelp *= 65536.0;
    dbHelp *= 65536.0;

    dbVal -= dbHelp;

    unsigned long loVal = (unsigned long)dbVal;

    callerFrame->push(hiVal);
    callerFrame->push(loVal);

    return 0L;
#endif
}

// j_makeStandardInputStream: returns a new input stream from console

unsigned long JVMSystem::j_makeStandardInputStream(Frame *callerFrame) {
    Java *clRef = globalClassStack->loadClass("java/lang/VMSystemInputStream");
    callerFrame->push(clRef->instantiate());
    return 0L;
}

// j_makeStandardOutputStream: returns a new output stream to console

unsigned long JVMSystem::j_makeStandardOutputStream(Frame *callerFrame) {
    Java *clRef = globalClassStack->loadClass("java/lang/VMSystemPrintStream");
    callerFrame->push(clRef->instantiate());
    return 0L;
}

// j_makeStandardErrorStream: returns a new output stream to console

unsigned long JVMSystem::j_makeStandardErrorStream(Frame *callerFrame) {
    Java *clRef = globalClassStack->loadClass("java/lang/VMSystemPrintStream");
    callerFrame->push(clRef->instantiate());
    return 0L;
}
