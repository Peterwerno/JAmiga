/*
 * File:    native/java/lang/VMString.cpp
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
 * complete native implementation of the java.lang.String class
 *
 * EXCEPTION:
 * This file has a prepended VM to avoid confusion with the standard
 * c include <string.h>
 */

#include <stdio.h>
#include <string.h>
#include <math.h>

#include "VMString.h"

#include "StringRepository.h"
#include "Stack.h"
#include "AmigaSpec.h"
#include "reflect.h"

#ifdef __AMIGA__
#include <proto/exec.h>
//#include <clib/exec_protos.h>
#endif

extern int jit_on;

JString::JString() : Java() {
	JavaStream *myStream = new JavaFileStream("java/lang/String.class");
        int old_jit = jit_on;
        jit_on = 0;
	load(myStream);
        jit_on = old_jit;
	delete myStream;

	refSize = globalStringRepository->addString("<size>");
	refLength = globalStringRepository->addString("<length>");
	refContent = globalStringRepository->addString("<content>");

	ref_clinit = globalStringRepository->addString("<clinit>()V");
	ref_init = globalStringRepository->addString("<init>()V");
	ref_initAB = globalStringRepository->addString("<init>([B)V");
	ref_initABI = globalStringRepository->addString("<init>([BI)V");
	ref_initABII = globalStringRepository->addString("<init>([BII)V");
	ref_initABIII = globalStringRepository->addString("<init>([BIII)V");
	ref_initABIIL = globalStringRepository->addString("<init>([BIILjava/lang/String;)V");
	ref_initABL = globalStringRepository->addString("<init>([BLjava/lang/String;)V");
	ref_initAC = globalStringRepository->addString("<init>([C)V");
	ref_initACII = globalStringRepository->addString("<init>([CII)V");
	ref_initL = globalStringRepository->addString("<init>(Ljava/lang/String;)V");
	ref_initL2 = globalStringRepository->addString("<init>(Ljava/lang/StringBuffer;)V");

	ref_charAtI = globalStringRepository->addString("charAt(I)C");
	ref_compareToL = globalStringRepository->addString("compareTo(Ljava/lang/Object;)I");
	ref_compareToL2 = globalStringRepository->addString("compareTo(Ljava/lang/String;)I");
	ref_compareToIgnoreCaseL = globalStringRepository->addString("compareToIgnoreCase(Ljava/lang/String;)I");
	ref_concatL = globalStringRepository->addString("concat(Ljava/lang/String;)Ljava/lang/String;");
	ref_copyValueOfAC = globalStringRepository->addString("copyValueOf([C)Ljava/lang/String;");
	ref_copyValueOfACII = globalStringRepository->addString("copyValueOf([CII)Ljava/lang/String;");
	ref_endsWithL = globalStringRepository->addString("endsWith(Ljava/lang/String;)Z");
	ref_equalsL = globalStringRepository->addString("equals(Ljava/lang/Object;)Z");
	ref_equalsIgnoreCaseL = globalStringRepository->addString("equalsIgnoreCase(Ljava/lang/String;)Z");
	ref_getBytes = globalStringRepository->addString("getBytes()[B");
	ref_getBytesIIABI = globalStringRepository->addString("getBytes(II[BI)V");
	ref_getBytesL = globalStringRepository->addString("getBytes(Ljava/lang/String;)[B");
	ref_getCharsIIACI = globalStringRepository->addString("getChars(II[CI)V");
	ref_hashCode = globalStringRepository->addString("hashCode()I");
	ref_indexOfI = globalStringRepository->addString("indexOf(I)I");
	ref_indexOfII = globalStringRepository->addString("indexOf(II)I");
	ref_indexOfL = globalStringRepository->addString("indexOf(Ljava/lang/String;)I");
	ref_indexOfLI = globalStringRepository->addString("indexOf(Ljava/lang/String;I)I");
	ref_intern = globalStringRepository->addString("intern()Ljava/lang/String;");
	ref_lastIndexOfI = globalStringRepository->addString("lastIndexOf(I)I");
	ref_lastIndexOfII = globalStringRepository->addString("lastIndexOf(II)I");
	ref_lastIndexOfL = globalStringRepository->addString("lastIndexOf(Ljava/lang/String;)I");
	ref_lastIndexOfLI = globalStringRepository->addString("lastIndexOf(Ljava/lang/String;I)I");
	ref_length = globalStringRepository->addString("length()I");
	ref_regionMatchesZILII = globalStringRepository->addString("regionMatches(ZILjava/lang/String;II)Z");
	ref_regionMatchesILII = globalStringRepository->addString("regionMatches(ILjava/lang/String;II)Z");
	ref_replaceCC = globalStringRepository->addString("replace(CC)Ljava/lang/String;");
	ref_startsWithL = globalStringRepository->addString("startsWith(Ljava/lang/String;)Z");
	ref_startsWithLI = globalStringRepository->addString("startsWith(Ljava/lang/String;I)Z");
	ref_substringI = globalStringRepository->addString("substring(I)Ljava/lang/String;");
	ref_substringII = globalStringRepository->addString("substring(II)Ljava/lang/String;");
	ref_toCharArray = globalStringRepository->addString("toCharArray()[C");
	ref_toLowerCase = globalStringRepository->addString("toLowerCase()Ljava/lang/String;");
	ref_toLowerCaseL = globalStringRepository->addString("toLowerCase(Ljava/util/Locale;)Ljava/lang/String;");
	ref_toString = globalStringRepository->addString("toString()Ljava/lang/String;");
	ref_toUpperCase = globalStringRepository->addString("toUpperCase()Ljava/lang/String;");
	ref_toUpperCaseL = globalStringRepository->addString("toUpperCase(Ljava/util/Locale;)Ljava/lang/String;");
	ref_trim = globalStringRepository->addString("trim()Ljava/lang/String;");
	ref_valueOfZ = globalStringRepository->addString("valueOf(Z)Ljava/lang/String;");
	ref_valueOfC = globalStringRepository->addString("valueOf(C)Ljava/lang/String;");
	ref_valueOfAC = globalStringRepository->addString("valueOf([C)Ljava/lang/String;");
	ref_valueOfACII = globalStringRepository->addString("valueOf([CII)Ljava/lang/String;");
	ref_valueOfD = globalStringRepository->addString("valueOf(D)Ljava/lang/String;");
	ref_valueOfF = globalStringRepository->addString("valueOf(F)Ljava/lang/String;");
	ref_valueOfI = globalStringRepository->addString("valueOf(I)Ljava/lang/String;");
	ref_valueOfJ = globalStringRepository->addString("valueOf(J)Ljava/lang/String;");
	ref_valueOfL = globalStringRepository->addString("valueOf(Ljava/lang/Object;)Ljava/lang/String;");
	ref_zeroBasedStringValueL = globalStringRepository->addString("zeroBasedStringValue(Ljava/lang/String;)[C");
	ref_finalize = globalStringRepository->addString("finalize()V");
}

JString::~JString() {
	// Hmmmm...
}

unsigned long JString::runMethod(int methodNum, Frame *callerFrame) {
	if(!(status & JAVA_STATUS_INITIALIZED)) initialize();
#ifdef JDEBUG
	if(debug) {
		Forbid();
		printf("Running JString::%s\n", methodName);
		Permit();
	}
#endif
	if(methodNum == ref_clinit) return j_clinit(callerFrame);
	if(methodNum == ref_init) return j_init(callerFrame);
	if(methodNum == ref_initAB) return j_initAB(callerFrame);
	if(methodNum == ref_initABI) return j_initABI(callerFrame);
	if(methodNum == ref_initABII) return j_initABII(callerFrame);
	if(methodNum == ref_initABIII) return j_initABIII(callerFrame);
	if(methodNum == ref_initABIIL) return j_initABIIL(callerFrame);
	if(methodNum == ref_initABL) return j_initABL(callerFrame);
	if(methodNum == ref_initAC) return j_initAC(callerFrame);
	if(methodNum == ref_initACII) return j_initACII(callerFrame);
	if(methodNum == ref_initL) return j_initL(callerFrame);
	if(methodNum == ref_initL2) return j_initL2(callerFrame);

	if(methodNum == ref_charAtI) return j_charAtI(callerFrame);
	if(methodNum == ref_compareToL) return j_compareToL(callerFrame);
	if(methodNum == ref_compareToL2) return j_compareToL2(callerFrame);
	if(methodNum == ref_compareToIgnoreCaseL) return j_compareToIgnoreCaseL(callerFrame);
	if(methodNum == ref_concatL) return j_concatL(callerFrame);
	if(methodNum == ref_copyValueOfAC) return j_copyValueOfAC(callerFrame);
	if(methodNum == ref_copyValueOfACII) return j_copyValueOfACII(callerFrame);
	if(methodNum == ref_endsWithL) return j_endsWithL(callerFrame);
	if(methodNum == ref_equalsL) return j_equalsL(callerFrame);
	if(methodNum == ref_equalsIgnoreCaseL) return j_equalsIgnoreCaseL(callerFrame);
	if(methodNum == ref_getBytes) return j_getBytes(callerFrame);
	if(methodNum == ref_getBytesIIABI) return j_getBytesIIABI(callerFrame);
	if(methodNum == ref_getBytesL) return j_getBytesL(callerFrame);
	if(methodNum == ref_getCharsIIACI) return j_getCharsIIACI(callerFrame);
	if(methodNum == ref_hashCode) return j_hashCode(callerFrame);
	if(methodNum == ref_indexOfI) return j_indexOfI(callerFrame);
	if(methodNum == ref_indexOfII) return j_indexOfII(callerFrame);
	if(methodNum == ref_indexOfL) return j_indexOfL(callerFrame);
	if(methodNum == ref_indexOfLI) return j_indexOfLI(callerFrame);
	if(methodNum == ref_intern) return j_intern(callerFrame);
	if(methodNum == ref_lastIndexOfI) return j_lastIndexOfI(callerFrame);
	if(methodNum == ref_lastIndexOfII) return j_lastIndexOfII(callerFrame);
	if(methodNum == ref_lastIndexOfL) return j_lastIndexOfL(callerFrame);
	if(methodNum == ref_lastIndexOfLI) return j_lastIndexOfLI(callerFrame);
	if(methodNum == ref_length) return j_length(callerFrame);
	if(methodNum == ref_regionMatchesZILII) return j_regionMatchesZILII(callerFrame);
	if(methodNum == ref_regionMatchesILII) return j_regionMatchesILII(callerFrame);
	if(methodNum == ref_replaceCC) return j_replaceCC(callerFrame);
	if(methodNum == ref_startsWithL) return j_startsWithL(callerFrame);
	if(methodNum == ref_startsWithLI) return j_startsWithLI(callerFrame);
	if(methodNum == ref_substringI) return j_substringI(callerFrame);
	if(methodNum == ref_substringII) return j_substringII(callerFrame);
	if(methodNum == ref_toCharArray) return j_toCharArray(callerFrame);
	if(methodNum == ref_toLowerCase) return j_toLowerCase(callerFrame);
	if(methodNum == ref_toLowerCaseL) return j_toLowerCaseL(callerFrame);
	if(methodNum == ref_toString) return j_toString(callerFrame);
	if(methodNum == ref_toUpperCase) return j_toUpperCase(callerFrame);
	if(methodNum == ref_toUpperCaseL) return j_toUpperCaseL(callerFrame);
	if(methodNum == ref_trim) return j_trim(callerFrame);
	if(methodNum == ref_valueOfZ) return j_valueOfZ(callerFrame);
	if(methodNum == ref_valueOfC) return j_valueOfC(callerFrame);
	if(methodNum == ref_valueOfAC) return j_valueOfAC(callerFrame);
	if(methodNum == ref_valueOfACII) return j_valueOfACII(callerFrame);
	if(methodNum == ref_valueOfD) return j_valueOfD(callerFrame);
	if(methodNum == ref_valueOfF) return j_valueOfF(callerFrame);
	if(methodNum == ref_valueOfI) return j_valueOfI(callerFrame);
	if(methodNum == ref_valueOfJ) return j_valueOfJ(callerFrame);
	if(methodNum == ref_valueOfL) return j_valueOfL(callerFrame);
	if(methodNum == ref_zeroBasedStringValueL) return j_zeroBasedStringValueL(callerFrame);
	if(methodNum == ref_finalize) { callerFrame->pop(); return 0L; }
	Forbid();
	printf("<<<NOT FOUND IN STRING>>> %i (%s)\n", (int)methodNum, globalStringRepository->getEntry(methodNum)->getCString());
	Permit();
	return newException("java/lang/NoSuchMethodError", callerFrame);
//	return Java::runMethod(methodNum, callerFrame);
}

/* instantiate
 *
 * Instantiate an object and create all Fields
 */

unsigned long JString::instantiate() {
	unsigned long retVal = Java::instantiate();

	if(retVal != JAVA_NULL) {
		ObjectInfo *objInf = globalObjectStack->getObjectInfo(retVal);
		if(objInf) {
			addObjectFields(objInf);
			ObjectField *field = objInf->addField(refLength, "G");
			if(field) field->setLong(0L);
			field = objInf->addField(refContent, "G");
			if(field) field->setGeneric(NULL);
		}
	}

	return retVal;
}

/* initStringFromConst
 *
 * This Method is called by the VM when ldc or thelike
 * is executed and fills the string initially
 */

void JString::initStringFromConst(unsigned long hashRef, ConstPoolItem *cpi) {
	if(cpi) {
		if(cpi->isUtf8()) {
			ObjectInfo *objInf = globalObjectStack->getObjectInfo(hashRef);
			if(objInf) {
				unsigned short *buf;
				unsigned long len = cpi->getUtf8Length();

				ObjectField *field = objInf->getField(refLength);
				if(field) field->setLong(len);

				buf = new unsigned short[len];
				cpi->getUtf8String(buf);
				field = objInf->getField(refContent);
				if(field)
					field->setGeneric((char *)buf);
				else if(buf)
					delete[] buf;
			}
		}
	}
}

/* initStringFromCString
 *
 * This Method is called by other classes
 * (native ones only though) when the content
 * should be pre-set!
 */

void JString::initStringFromCString(unsigned long hashRef, char *content) {
	if(content) {
		ObjectInfo *objInf = globalObjectStack->getObjectInfo(hashRef);
		if(objInf) {
			unsigned short *buf = new unsigned short[strlen(content)];
			for(unsigned long i=0; i<strlen(content); i++) buf[i] = content[i];

			ObjectField *field = objInf->getField(refLength);
			if(field) field->setLong(strlen(content));

			field = objInf->getField(refContent);
			if(field)
				field->setGeneric((char *)buf);
			else if(buf)
				delete[] buf;
		}
	}
}

/* print
 *
 * print the content of a string to stdout
 */

void JString::print(unsigned long hashRef) {
	ObjectInfo *objInf = globalObjectStack->getObjectInfo(hashRef);
	if(!objInf) return;

	ObjectField *field = objInf->getField(refLength);
	if(!field) return;
	unsigned long len = field->getLong();
	field = objInf->getField(refContent);
	if(!field) return;
	unsigned short *content = (unsigned short *)field->getGeneric();

	if(!content) return;

	char strBuf[2];

	strBuf[1] = 0;
	for(unsigned long i=0; i<len; i++) {
		strBuf[0] = (unsigned char)content[i];
		printf(strBuf);
	}
}

/* j_clinit
 *
 * Necessary for the VM to run
 */

unsigned long JString::j_clinit(Frame *callerFrame) {
	// COME BACK !!!! This should create the
	// CASE_INSENSITIVE_ORDER field!!!
	return 0L;
}

/* j_init
 *
 * This implements a Construtor for the String-Class
 */

unsigned long JString::j_init(Frame *callerFrame) {
	/*unsigned long me =*/ callerFrame->pop();
	return 0L;
}

/* j_initAB
 *
 * This implements a Construtor for the String-Class
 */

unsigned long JString::j_initAB(Frame *callerFrame) {
	unsigned long arrayRef = callerFrame->pop();
	unsigned long me = callerFrame->pop();

	// Get the appropriate ObjectInfo-Structures:

	ObjectInfo *arrayInf = globalObjectStack->getObjectInfo(arrayRef);
	ObjectInfo *objInf   = globalObjectStack->getObjectInfo(me);

	if(objInf && arrayInf) {
		unsigned long size = 0L;
		unsigned char *bytearray = NULL;
		ObjectField *field = arrayInf->getField(refSize);
		if(field) size = field->getLong();
		field = arrayInf->getField(refContent);
		if(field) bytearray = (unsigned char *)field->getGeneric();
		field = objInf->getField(refLength);
		unsigned short *content = new unsigned short[size];
		if(field) field->setLong(size);
		if(bytearray) {
			for(unsigned long pos=0; pos<size; pos++) content[pos] = bytearray[pos];
		}
		field = objInf->getField(refContent);
		if(field)
			field->setGeneric((char *)content);
		else if(content)
			delete[] content;
	}
	else {
		return newException("java/lang/NullPointerException", callerFrame);
	}

	return 0L;
}

/* j_initABI
 *
 * This implements a Construtor for the String-Class
 */

unsigned long JString::j_initABI(Frame *callerFrame) {
	unsigned long hibyte = callerFrame->pop();
	unsigned long arrayRef = callerFrame->pop();
	unsigned long me = callerFrame->pop();

	// Get the appropriate ObjectInfo-Structures:

	ObjectInfo *arrayInf = globalObjectStack->getObjectInfo(arrayRef);
	ObjectInfo *objInf   = globalObjectStack->getObjectInfo(me);

	if(objInf && arrayInf) {
		hibyte = ((hibyte & 0xFF) << 8);
		unsigned long size = 0L;
		unsigned char *bytearray = NULL;
		ObjectField *field = arrayInf->getField(refSize);
		if(field) size = field->getLong();
		field = arrayInf->getField(refContent);
		if(field) bytearray = (unsigned char *)field->getGeneric();
		field = objInf->getField(refLength);
		unsigned short *content = new unsigned short[size];
		if(field) field->setLong(size);
		if(bytearray) {
			for(unsigned long pos=0; pos<size; pos++) content[pos] = bytearray[pos] | hibyte;
		}
		field = objInf->getField(refContent);
		if(field)
			field->setGeneric((char *)content);
		else if(content)
			delete[] content;
	}
	else {
		return newException("java/lang/NullPointerException", callerFrame);
	}

	return 0L;
}

/* j_initABII
 *
 * This implements a Construtor for the String-Class
 */

unsigned long JString::j_initABII(Frame *callerFrame) {
	signed long count = callerFrame->pop();
	signed long offset = callerFrame->pop();
	unsigned long arrayRef = callerFrame->pop();
	unsigned long me = callerFrame->pop();

	// Get the appropriate ObjectInfo-Structures:

	ObjectInfo *arrayInf = globalObjectStack->getObjectInfo(arrayRef);
	ObjectInfo *objInf   = globalObjectStack->getObjectInfo(me);

	if(objInf && arrayInf) {
		signed long size = 0L;
		unsigned char *bytearray = NULL;
		ObjectField *field = arrayInf->getField(refSize);
		if(field) size = field->getLong();
		field = arrayInf->getField(refContent);
		if(field) bytearray = (unsigned char *)field->getGeneric();
		field = objInf->getField(refLength);
		if(offset >= size) count = 0;
		else if((offset+count) > size) count = size - offset;
		unsigned short *content = new unsigned short[count];
		if(field) field->setLong(count);
		if(bytearray) {
			for(int pos=0; pos<count; pos++) content[pos] = bytearray[pos+offset];
		}
		field = objInf->getField(refContent);
		if(field)
			field->setGeneric((char *)content);
		else if(content)
			delete[] content;
	}
	else {
		return newException("java/lang/NullPointerException", callerFrame);
	}

	return 0L;
}

/* j_initABIII
 *
 * This implements a Construtor for the String-Class
 */

unsigned long JString::j_initABIII(Frame *callerFrame) {
	signed long count = callerFrame->pop();
	signed long offset = callerFrame->pop();
	unsigned long hibyte = callerFrame->pop();
	unsigned long arrayRef = callerFrame->pop();
	unsigned long me = callerFrame->pop();

	// Get the appropriate ObjectInfo-Structures:

	ObjectInfo *arrayInf = globalObjectStack->getObjectInfo(arrayRef);
	ObjectInfo *objInf   = globalObjectStack->getObjectInfo(me);

	if(objInf && arrayInf) {
		hibyte = ((hibyte & 0xFF) << 8);
		signed long size = 0L;
		unsigned char *bytearray = NULL;
		ObjectField *field = arrayInf->getField(refSize);
		if(field) size = field->getLong();
		field = arrayInf->getField(refContent);
		if(field) bytearray = (unsigned char *)field->getGeneric();
		field = objInf->getField(refLength);
		if(offset >= size) count = 0;
		else if((offset+count) > size) count = size - offset;
		unsigned short *content = new unsigned short[count];
		if(field) field->setLong(count);
		if(bytearray) {
			for(int pos=0; pos<count; pos++) content[pos] = bytearray[pos+offset] | hibyte;
		}
		field = objInf->getField(refContent);
		if(field)
			field->setGeneric((char *)content);
		else if(content)
			delete[] content;
	}
	else {
		return newException("java/lang/NullPointerException", callerFrame);
	}

	return 0L;
}

/* j_initABIIL
 *
 * This implements a Construtor for the String-Class
 */

unsigned long JString::j_initABIIL(Frame *callerFrame) {
	/*unsigned long encoding =*/ callerFrame->pop();
	signed long count = callerFrame->pop();
	signed long offset = callerFrame->pop();
	unsigned long arrayRef = callerFrame->pop();
	unsigned long me = callerFrame->pop();

	// COME BACK !!!! The Encoding is not being checked yet !!!!

	// Get the appropriate ObjectInfo-Structures:

	ObjectInfo *arrayInf = globalObjectStack->getObjectInfo(arrayRef);
	ObjectInfo *objInf   = globalObjectStack->getObjectInfo(me);

	if(objInf && arrayInf) {
		signed long size = 0L;
		unsigned char *bytearray = NULL;
		ObjectField *field = arrayInf->getField(refSize);
		if(field) size = field->getLong();
		field = arrayInf->getField(refContent);
		if(field) bytearray = (unsigned char *)field->getGeneric();
		field = objInf->getField(refLength);
		if(offset >= size) count = 0;
		else if((offset+count) > size) count = size - offset;
		unsigned short *content = new unsigned short[count];
		if(field) field->setLong(count);
		if(bytearray) {
			for(int pos=0; pos<count; pos++) content[pos] = bytearray[pos+offset];
		}
		field = objInf->getField(refContent);
		if(field)
			field->setGeneric((char *)content);
		else if(content)
			delete[] content;
	}
	else {
		return newException("java/lang/NullPointerException", callerFrame);
	}

	return 0L;
}

/* j_initABL
 *
 * This implements a Construtor for the String-Class
 */

unsigned long JString::j_initABL(Frame *callerFrame) {
	/*unsigned long encoding =*/ callerFrame->pop();
	unsigned long arrayRef = callerFrame->pop();
	unsigned long me = callerFrame->pop();

	// COME BACK !!!! The Encoding is not being used yet !

	// Get the appropriate ObjectInfo-Structures:

	ObjectInfo *arrayInf = globalObjectStack->getObjectInfo(arrayRef);
	ObjectInfo *objInf   = globalObjectStack->getObjectInfo(me);

	if(objInf && arrayInf) {
		unsigned long size = 0L;
		unsigned char *bytearray = NULL;
		ObjectField *field = arrayInf->getField(refSize);
		if(field) size = field->getLong();
		field = arrayInf->getField(refContent);
		if(field) bytearray = (unsigned char *)field->getGeneric();
		field = objInf->getField(refLength);
		unsigned short *content = new unsigned short[size];
		if(field) field->setLong(size);
		if(bytearray) {
			for(unsigned long pos=0; pos<size; pos++) content[pos] = bytearray[pos];
		}
		field = objInf->getField(refContent);
		if(field)
			field->setGeneric((char *)content);
		else if(content)
			delete[] content;
	}
	else {
		return newException("java/lang/NullPointerException", callerFrame);
	}

	return 0L;
}

/* j_initAC
 *
 * This implements a Construtor for the String-Class
 */

unsigned long JString::j_initAC(Frame *callerFrame) {
	unsigned long arrayRef = callerFrame->pop();
	unsigned long me = callerFrame->pop();

	// Get the appropriate ObjectInfo-Structures:

	ObjectInfo *arrayInf = globalObjectStack->getObjectInfo(arrayRef);
	ObjectInfo *objInf   = globalObjectStack->getObjectInfo(me);

	if(objInf && arrayInf) {
		unsigned long size = 0L;
		unsigned short *bytearray = NULL;
		ObjectField *field = arrayInf->getField(refSize);
		if(field) size = field->getLong();
		field = arrayInf->getField(refContent);
		if(field) bytearray = (unsigned short *)field->getGeneric();
		field = objInf->getField(refLength);
		unsigned short *content = new unsigned short[size];
		if(field) field->setLong(size);
		if(bytearray) {
			for(unsigned long pos=0; pos<size; pos++) content[pos] = bytearray[pos];
		}
		field = objInf->getField(refContent);
		if(field)
			field->setGeneric((char *)content);
		else if(content)
			delete[] content;
	}
	else {
		return newException("java/lang/NullPointerException", callerFrame);
	}

	return 0L;
}

/* j_initACII
 *
 * This implements a Construtor for the String-Class
 */

unsigned long JString::j_initACII(Frame *callerFrame) {
	signed long count = callerFrame->pop();
	signed long offset = callerFrame->pop();
	unsigned long arrayRef = callerFrame->pop();
	unsigned long me = callerFrame->pop();

	// Get the appropriate ObjectInfo-Structures:

	ObjectInfo *arrayInf = globalObjectStack->getObjectInfo(arrayRef);
	ObjectInfo *objInf   = globalObjectStack->getObjectInfo(me);

	if(objInf && arrayInf) {
		signed long size = 0L;
		unsigned short *bytearray = NULL;
		ObjectField *field = arrayInf->getField(refSize);
		if(field) size = field->getLong();
		field = arrayInf->getField(refContent);
		if(field) bytearray = (unsigned short *)field->getGeneric();
		field = objInf->getField(refLength);
		if(offset >= size) count = 0;
		else if((offset+count) > size) count = size - offset;
		unsigned short *content = new unsigned short[count];
		if(field) field->setLong(count);
		if(bytearray) {
			for(int pos=0; pos<count; pos++) content[pos] = bytearray[pos+offset];
		}
		field = objInf->getField(refContent);
		if(field)
			field->setGeneric((char *)content);
		else if(content)
			delete[] content;
	}
	else {
		return newException("java/lang/NullPointerException", callerFrame);
	}

	return 0L;
}

/* j_initL
 *
 * This implements a Construtor for the String-Class
 */

unsigned long JString::j_initL(Frame *callerFrame) {
	unsigned long otherStr = callerFrame->pop();
	unsigned long me = callerFrame->pop();

	// Get the appropriate ObjectInfo-Structures:

	ObjectInfo *othInf = globalObjectStack->getObjectInfo(otherStr);
	ObjectInfo *objInf = globalObjectStack->getObjectInfo(me);

	if(objInf && othInf) {
		unsigned long size = 0L;
		unsigned short *bytearray = NULL;
		ObjectField *field = othInf->getField(refLength);
		if(field) size = field->getLong();
		field = othInf->getField(refContent);
		if(field) bytearray = (unsigned short *)field->getGeneric();
		field = objInf->getField(refLength);
		unsigned short *content = new unsigned short[size];
		if(field) field->setLong(size);
		if(bytearray) {
			for(unsigned long pos=0; pos<size; pos++) content[pos] = bytearray[pos];
		}
		field = objInf->getField(refContent);
		if(field)
			field->setGeneric((char *)content);
		else if(content)
			delete[] content;
	}
	else {
		return newException("java/lang/NullPointerException", callerFrame);
	}

	return 0L;
}

/* j_initL2
 *
 * This implements a Construtor for the String-Class
 */

unsigned long JString::j_initL2(Frame *callerFrame) {
	unsigned long stringBuffer = callerFrame->pop();
	unsigned long me = callerFrame->pop();

	// First, call the toString - Method of the stringbuffer - class:

	callerFrame->push(stringBuffer);
	ObjectInfo *stbInf = globalObjectStack->getObjectInfo(stringBuffer);
	if(stbInf) {
		Java *stbCl = stbInf->getClassHandler();
		if(stbCl) {
			unsigned long retVal = stbCl->runMethod("toString()Ljava/lang/String;", callerFrame);
			if(retVal != 0L) return retVal;
		}
	}
	else {
		return newException("java/lang/NullPointerException", callerFrame);
	}

	unsigned long otherStr = callerFrame->pop();

	// Get the appropriate ObjectInfo-Structures:

	ObjectInfo *othInf = globalObjectStack->getObjectInfo(otherStr);
	ObjectInfo *objInf = globalObjectStack->getObjectInfo(me);

	if(objInf && othInf) {
		unsigned long size = 0L;
		unsigned short *bytearray = NULL;
		ObjectField *field = othInf->getField(refLength);
		if(field) size = field->getLong();
		field = othInf->getField(refContent);
		if(field) bytearray = (unsigned short *)field->getGeneric();
		field = objInf->getField(refLength);
		unsigned short *content = new unsigned short[size];
		if(field) field->setLong(size);
		if(bytearray) {
			for(unsigned long pos=0; pos<size; pos++) content[pos] = bytearray[pos];
		}
		field = objInf->getField(refContent);
		if(field)
			field->setGeneric((char *)content);
		else if(content)
			delete[] content;
	}
	else {
		return newException("java/lang/NullPointerException", callerFrame);
	}

	return 0L;
}

/* j_charAtI
 *
 * Returns the character at the given position
 */

unsigned long JString::j_charAtI(Frame *callerFrame) {
	signed long index = callerFrame->pop();
	unsigned long me = callerFrame->pop();

	ObjectInfo *objInf = globalObjectStack->getObjectInfo(me);
	if(objInf) {
		signed long size = 0L;
		ObjectField *field = objInf->getField(refLength);
		if(field) size = field->getLong();

		if((index < 0) || (index >= size)) {
			return newException("java/lang/StringIndexOutOfBoundsException", callerFrame);
		}

		field = objInf->getField(refContent);
		if(field) {
			unsigned short *content = (unsigned short *)field->getGeneric();
			unsigned long help = content[index];
			callerFrame->push(help);
		}
	}
	else {
		return newException("java/lang/NullPointerException", callerFrame);
	}

	return 0L;
}

/* j_compareToL
 *
 * Compares a String with an Object. This will
 * actually only work for Strings though. It is
 * Required by the Interface though!
 */

unsigned long JString::j_compareToL(Frame *callerFrame) {
	unsigned long otherObj = callerFrame->pop();
	unsigned long me = callerFrame->pop();

	// Get the Object Info for both Objects

	ObjectInfo *othInf = globalObjectStack->getObjectInfo(otherObj);
	ObjectInfo *objInf = globalObjectStack->getObjectInfo(me);

	if(othInf && objInf) {
		Java *othCl = othInf->getClassHandler();

		if(othCl) {
			if(othCl->checkCast("java/lang/String")) {
				callerFrame->push(me);
				callerFrame->push(otherObj);

				return j_compareToL2(callerFrame);
			}
		}

		return newException("java/lang/ClassCastException", callerFrame);
	}
	else
		return newException("java/lang/NullPointerException", callerFrame);
}

/* j_compareToL2
 *
 * Compare String to another String!
 */

unsigned long JString::j_compareToL2(Frame *callerFrame) {
	unsigned long otherObj = callerFrame->pop();
	unsigned long me = callerFrame->pop();

	// Get the Object Info for both Objects

	ObjectInfo *othInf = globalObjectStack->getObjectInfo(otherObj);
	ObjectInfo *objInf = globalObjectStack->getObjectInfo(me);

	if(othInf && objInf) {
		signed long mySize = 0L;
		signed long othSize= 0L;
		unsigned short *myContent = NULL;
		unsigned short *othContent= NULL;
		ObjectField *field =othInf->getField(refLength);
		if(field) othSize = field->getLong();
		field = othInf->getField(refContent);
		if(field) othContent = (unsigned short *)field->getGeneric();
		field = objInf->getField(refLength);
		if(field) mySize = field->getLong();
		field = objInf->getField(refContent);
		if(field) myContent = (unsigned short *)field->getGeneric();

		signed long minSize = mySize<othSize?mySize:othSize;
		int found = 0;

		for(int i=0; i<minSize; i++) {
			if(myContent[i] < othContent[i]) {
				found = 1;
				callerFrame->push((unsigned long)-1L);
				break;
			}
			else if(myContent[i] > othContent[i]) {
				found = 1;
				callerFrame->push(1L);
				break;
			}
		}

		if(!found) {
			if(mySize > othSize)
				callerFrame->push(1L);
			else if(mySize < othSize)
				callerFrame->push((unsigned long)-1L);
			else
				callerFrame->push(0L);
		}
	}
	else {
		return newException("java/lang/NullPointerException", callerFrame);
	}

	return 0L;
}

/* j_compareToIgnoreCaseL
 *
 * Compares two strings but doesn't care for
 * Upper/Lower Case.
 */

unsigned long JString::j_compareToIgnoreCaseL(Frame *callerFrame) {
	// Okay, first turn both strings into UpperCase:

	unsigned long otherObj = callerFrame->pop();
	unsigned long me = callerFrame->pop();
	unsigned long exc = 0L;

	callerFrame->push(me);
	exc = j_toUpperCase(callerFrame);
	if(exc != 0L) return exc;

	callerFrame->push(otherObj);
	exc = j_toUpperCase(callerFrame);
	if(exc != 0L) return exc;

	// Now compare those two UpperCase - Strings

	return j_compareToL2(callerFrame);
}

/* j_concatL
 *
 * Concatenates another String to this String
 */

unsigned long JString::j_concatL(Frame *callerFrame) {
	unsigned long otherObj = callerFrame->pop();
	unsigned long me = callerFrame->pop();
	signed long mySize = 0L;
	signed long othSize= 0L;
	unsigned short *myContent = NULL;
	unsigned short *othContent= NULL;
	unsigned long newStr = 0L;

	// Get the Object Info for both Objects

	ObjectInfo *othInf = globalObjectStack->getObjectInfo(otherObj);
	ObjectInfo *objInf = globalObjectStack->getObjectInfo(me);

	if(othInf && objInf) {
		ObjectField *field =othInf->getField(refLength);
		if(field) othSize = field->getLong();
		field = othInf->getField(refContent);
		if(field) othContent = (unsigned short *)field->getGeneric();
		field = objInf->getField(refLength);
		if(field) mySize = field->getLong();
		field = objInf->getField(refContent);
		if(field) myContent = (unsigned short *)field->getGeneric();

		if(othSize == 0L)
			callerFrame->push(me);
		else {
			newStr = instantiate();
			ObjectInfo *newInf = globalObjectStack->getObjectInfo(newStr);
			if(newInf) {
				field = newInf->getField(refLength);
				if(field) field->setLong(mySize + othSize);
				unsigned short *ccStr = new unsigned short[mySize + othSize];
				field = newInf->getField(refContent);

				if(ccStr && myContent && othContent) {
					int i;
					for(i=0; i<mySize; i++)
						ccStr[i] = myContent[i];
					for(i=0; i<othSize; i++)
						ccStr[i+mySize] = othContent[i];
					if(field)
						field->setGeneric((char *)ccStr);
					else if(ccStr)
						delete[] ccStr;
					callerFrame->push(newStr);
				}
				else {
					if(ccStr) delete[] ccStr;
					return newException("java/lang/OutOfMemoryError", callerFrame);
				}
			}
			else {
				return newException("java/lang/OutOfMemoryError", callerFrame);
			}
		}
	}
	else {
		return newException("java/lang/NullPointerException", callerFrame);
	}

	return 0L;
}

/* j_copyValueOfAC
 *
 * Static method that create a String off an
 * array of Chars ... is already coded with
 * constructor, so use that one!
 */

unsigned long JString::j_copyValueOfAC(Frame *callerFrame) {
	unsigned long arrayRef = callerFrame->pop();
	unsigned long newCl = instantiate();
	callerFrame->push(newCl);
	callerFrame->push(arrayRef);
	unsigned long exc = j_initAC(callerFrame);
	if(exc != 0L) return exc;

	callerFrame->push(newCl);
	return 0L;
}

/* j_copyValueOfACII
 *
 * Same as above, with additional Parameter
 * "offset" and "count"
 */

unsigned long JString::j_copyValueOfACII(Frame *callerFrame) {
	unsigned long count = callerFrame->pop();
	unsigned long offset= callerFrame->pop();
	unsigned long arrayRef=callerFrame->pop();
	unsigned long newCl = instantiate();
	callerFrame->push(newCl);
	callerFrame->push(arrayRef);
	callerFrame->push(offset);
	callerFrame->push(count);
	unsigned long exc = j_initACII(callerFrame);
	if(exc != 0L) return exc;

	callerFrame->push(newCl);
	return 0L;
}

/* j_endsWithL
 *
 * checks, if the String ends with a given String
 */

unsigned long JString::j_endsWithL(Frame *callerFrame) {
	unsigned long endStr = callerFrame->pop();
	unsigned long me = callerFrame->pop();

	// Get the Two ObjectInfo structures

	ObjectInfo *endInf = globalObjectStack->getObjectInfo(endStr);
	ObjectInfo *objInf = globalObjectStack->getObjectInfo(me);

	if(endInf && objInf) {
		signed long mySize = 0L;
		signed long endSize = 0L;
		unsigned short *myContent = NULL;
		unsigned short *endContent = NULL;

		ObjectField *field = objInf->getField(refLength);
		if(field) mySize = field->getLong();
		field = objInf->getField(refContent);
		if(field) myContent = (unsigned short *)field->getGeneric();
		field = endInf->getField(refLength);
		if(field) endSize = field->getLong();
		field = endInf->getField(refContent);
		if(field) endContent = (unsigned short *)field->getGeneric();

		if(myContent && endContent) {
			if(endSize > mySize) {
				// Cannot end with, as End String
				// is longer than "me"

				callerFrame->push(0L);
			}
			else {
				unsigned long retVal = 1L;
				for(int i=0; i<endSize; i++) {
					if(myContent[mySize-i-1] != endContent[endSize-i-1]) {
						retVal = 0L;
						break;
					}
				}
				callerFrame->push(retVal);
			}
		}
		else
			return newException("java/lang/NullPointerException", callerFrame);
	}
	else {
		return newException("java/lang/NullPointerException", callerFrame);
	}

	return 0L;
}

/* j_equalsL
 *
 * Checks if two Strings are equal
 */

unsigned long JString::j_equalsL(Frame* callerFrame) {
	unsigned long exc = j_compareToL(callerFrame);
	if(exc != 0L) return exc;
	callerFrame->push(callerFrame->pop()==0L?1L:0L);
	return 0L;
}

/* j_equalsIgnoreCaseL
 *
 * Checks if two Strings are equal without caring
 * for case
 */

unsigned long JString::j_equalsIgnoreCaseL(Frame *callerFrame) {
	unsigned long exc = j_compareToIgnoreCaseL(callerFrame);
	if(exc != 0L) return exc;
	callerFrame->push(callerFrame->pop()==0L?1L:0L);
	return 0L;
}

/* j_getBytes
 *
 * Returns an array of bytes representing the
 * String's content. Attention, this is only
 * using 1:1 - translation ...
 */

unsigned long JString::j_getBytes(Frame *callerFrame) {
	unsigned long me = callerFrame->pop();

	// Get My ObjectInfo

	ObjectInfo *objInf = globalObjectStack->getObjectInfo(me);
	if(objInf) {
		signed long size = 0L;
		unsigned short *myContent = NULL;
		ObjectField *field = objInf->getField(refLength);
		if(field) size = field->getLong();
		field = objInf->getField(refContent);
		if(field) myContent = (unsigned short *)field->getGeneric();

		JArray *arrCl = (JArray *)globalClassStack->loadClass("java/lang/reflect/Array");
		unsigned long retVal = arrCl->create(JAVA_ARRAY_BYTE, size);

		ObjectInfo *arrInf = globalObjectStack->getObjectInfo(retVal);
		if(arrInf) {
			unsigned char *bytearray = NULL;
			field = arrInf->getField(refContent);
			if(field) bytearray = (unsigned char *)field->getGeneric();

			if(bytearray) {
				for(int i=0; i<size; i++)
					bytearray[i] = (unsigned char)myContent[i];
				callerFrame->push(retVal);
			}
			else {
				return newException("java/lang/OutOfMemoryError", callerFrame);
			}
		}
		else {
			return newException("java/lang/OutOfMemoryError", callerFrame);
		}
	}
	else {
		return newException("java/lang/NullPointerException", callerFrame);
	}

	return 0L;
}

/* j_getBytesIIABI
 *
 * another method that returns the string-content
 * as byte-array
 */

unsigned long JString::j_getBytesIIABI(Frame *callerFrame) {
	signed long dstBegin = callerFrame->pop();
	unsigned long arrRef = callerFrame->pop();
	signed long srcEnd   = callerFrame->pop();
	signed long srcBegin = callerFrame->pop();
	unsigned long me     = callerFrame->pop();

	// Get both ObjectInfos:

	ObjectInfo *objInf = globalObjectStack->getObjectInfo(me);
	ObjectInfo *arrInf = globalObjectStack->getObjectInfo(arrRef);

	if(arrInf && objInf) {
		unsigned long count = srcEnd - srcBegin + 1;
		if(count <= 0) return 0L;
		signed long mySize = 0L;
		unsigned long arrSize = 0L;
		unsigned short *myContent = NULL;
		unsigned char *arrContent = NULL;

		ObjectField *field = objInf->getField(refLength);
		if(field) mySize = field->getLong();
		field = objInf->getField(refContent);
		if(field) myContent = (unsigned short *)field->getGeneric();
		field = arrInf->getField(refSize);
		if(field) arrSize = field->getLong();
		field = arrInf->getField(refContent);
		if(field) arrContent = (unsigned char *)field->getGeneric();

		if((srcBegin < 0) || (srcBegin >= mySize) ||
		   (srcEnd < 0) || (srcEnd >= mySize) ||
		   (dstBegin < 0) || ((dstBegin+count) > arrSize)) {
			return newException("java/lang/IndexOutOfBoundsException", callerFrame);
		}
		else {
			for(unsigned long i=0; i<count; i++)
				arrContent[dstBegin + i] = (unsigned char)myContent[i+srcBegin];
		}
	}
	else {
		return newException("java/lang/NullPointerException", callerFrame);
	}

	return 0L;
}

/* j_getBytesL
 *
 * Returns the data as byte-array based on a given
 * Encoding.
 */

unsigned long JString::j_getBytesL(Frame *callerFrame) {
	/*unsigned long enc =*/ callerFrame->pop();
	unsigned long me  = callerFrame->pop();

	// COME BACK !!!! The Encoding is not being used yet !!!!

	// Get My ObjectInfo

	ObjectInfo *objInf = globalObjectStack->getObjectInfo(me);
	if(objInf) {
		signed long size = 0L;
		unsigned short *myContent = NULL;
		ObjectField *field = objInf->getField(refLength);
		if(field) size = field->getLong();
		field = objInf->getField(refContent);
		if(field) myContent = (unsigned short *)field->getGeneric();

		JArray *arrCl = (JArray *)globalClassStack->loadClass("java/lang/reflect/Array");
		unsigned long retVal = arrCl->create(JAVA_ARRAY_BYTE, size);

		ObjectInfo *arrInf = globalObjectStack->getObjectInfo(retVal);
		if(arrInf) {
			unsigned char *bytearray = NULL;
			field = arrInf->getField(refContent);
			if(field) bytearray = (unsigned char *)field->getGeneric();

			if(bytearray) {
				for(int i=0; i<size; i++)
					bytearray[i] = (unsigned char)myContent[i];
				callerFrame->push(retVal);
			}
			else {
				return newException("java/lang/OutOfMemoryError", callerFrame);
			}
		}
		else {
			return newException("java/lang/OutOfMemoryError", callerFrame);
		}
	}
	else {
		return newException("java/lang/NullPointerException", callerFrame);
	}

	return 0L;
}

/* j_getCharsIIACI
 *
 * Returns the contents of the String into an
 * Array of chars!
 */

unsigned long JString::j_getCharsIIACI(Frame *callerFrame) {
	signed long dstBegin = callerFrame->pop();
	unsigned long arrRef = callerFrame->pop();
	signed long srcEnd   = callerFrame->pop();
	signed long srcBegin = callerFrame->pop();
	unsigned long me     = callerFrame->pop();

	// Get both ObjectInfos:

	ObjectInfo *objInf = globalObjectStack->getObjectInfo(me);
	ObjectInfo *arrInf = globalObjectStack->getObjectInfo(arrRef);

	if(arrInf && objInf) {
		unsigned long count = srcEnd - srcBegin + 1;
		if(count <= 0) return 0L;
		signed long mySize = 0L;
		unsigned long arrSize = 0L;
		unsigned short *myContent = NULL;
		unsigned short *arrContent = NULL;

		ObjectField *field = objInf->getField(refLength);
		if(field) mySize = field->getLong();
		field = objInf->getField(refContent);
		if(field) myContent = (unsigned short *)field->getGeneric();
		field = arrInf->getField(refSize);
		if(field) arrSize = field->getLong();
		field = arrInf->getField(refContent);
		if(field) arrContent = (unsigned short *)field->getGeneric();

		if((srcBegin < 0) || (srcBegin >= mySize) ||
		   (srcEnd < 0) || (srcEnd >= mySize) ||
		   (dstBegin < 0) || ((dstBegin+count) > arrSize)) {
			return newException("java/lang/IndexOutOfBoundsException", callerFrame);
		}
		else {
			for(unsigned long i=0; i<count; i++)
				arrContent[dstBegin + i] = myContent[i+srcBegin];
		}
	}
	else {
		return newException("java/lang/NullPointerException", callerFrame);
	}

	return 0L;
}

/* j_hashCode
 *
 * This returns a special HashCode that applies
 * to Strings. (See JavaDOC for further details.
 * Attention, this is NOT the hashRef that the
 * Object is stored under!!!
 */

unsigned long JString::j_hashCode(Frame *callerFrame) {
	unsigned long me = callerFrame->pop();

	// Get My ObjectInfo

	ObjectInfo *objInf = globalObjectStack->getObjectInfo(me);
	if(objInf) {
		ObjectField *field = objInf->getField(refLength);
		signed long mySize = 0L;
		unsigned short *myContent = NULL;
		if(field) mySize = field->getLong();
		field = objInf->getField(refContent);
		if(field) myContent = (unsigned short *)field->getGeneric();

		unsigned long retVal = 0L;
		for(int i=0; i<mySize; i++) {
			retVal += (unsigned long)(((unsigned long)myContent[i]) * pow(31, mySize-1-i));
		}
		callerFrame->push(retVal);
		return 0L;
	}
	else {
		return newException("java/lang/NullPointerException", callerFrame);
	}
}

/* j_indexOfI
 *
 * Returns the first position of the given character
 */

unsigned long JString::j_indexOfI(Frame *callerFrame) {
	signed long ch = callerFrame->pop();
	unsigned long me=callerFrame->pop();

	ObjectInfo *objInf = globalObjectStack->getObjectInfo(me);

	if(objInf) {
		unsigned long mySize = 0L;
		unsigned short *myContent = NULL;
		ObjectField *field = objInf->getField(refLength);
		if(field) mySize = field->getLong();
		field = objInf->getField(refContent);
		if(field) myContent = (unsigned short *)field->getGeneric();

		unsigned long pos = 0;
		while((pos < mySize) && (myContent[pos] != ch)) pos++;
		if(pos >= mySize)
			callerFrame->push((unsigned long)-1L);
		else
			callerFrame->push(pos);
	}
	else {
		return newException("java/lang/NullPointerException", callerFrame);
	}

	return 0L;
}

/* j_indexOfII
 *
 * Returns the position of a given character
 * in the String, but starts at the given
 * offset
 */

unsigned long JString::j_indexOfII(Frame *callerFrame) {
	signed long start = callerFrame->pop();
	signed long ch = callerFrame->pop();
	unsigned long me=callerFrame->pop();

	ObjectInfo *objInf = globalObjectStack->getObjectInfo(me);

	if(objInf) {
		unsigned long mySize = 0L;
		unsigned short *myContent = NULL;
		ObjectField *field = objInf->getField(refLength);
		if(field) mySize = field->getLong();
		field = objInf->getField(refContent);
		if(field) myContent = (unsigned short *)field->getGeneric();

		unsigned long pos = start;
		if(start < 0L) pos = 0L;
		while((pos < mySize) && (myContent[pos] != ch)) pos++;
		if(pos >= mySize)
			callerFrame->push((unsigned long)-1L);
		else
			callerFrame->push(pos);
	}
	else {
		return newException("java/lang/NullPointerException", callerFrame);
	}

	return 0L;
}

/* j_indexOfL
 *
 * Finds the offset of a given STRING in the
 * String.
 */

unsigned long JString::j_indexOfL(Frame *callerFrame) {
	unsigned long otherRef = callerFrame->pop();
	unsigned long me = callerFrame->pop();

	ObjectInfo *objInf = globalObjectStack->getObjectInfo(me);
	ObjectInfo *othInf = globalObjectStack->getObjectInfo(otherRef);

	if(objInf && othInf) {
		signed long mySize = 0L;
		signed long othSize = 0L;
		unsigned short *myContent = NULL;
		unsigned short *othContent = NULL;
		ObjectField *field = objInf->getField(refLength);
		if(field) mySize = field->getLong();
		field = objInf->getField(refContent);
		if(field) myContent = (unsigned short *)field->getGeneric();
		field = othInf->getField(refLength);
		if(field) othSize = field->getLong();
		field = othInf->getField(refContent);
		if(field) othContent = (unsigned short *)field->getGeneric();

		for(int i=0; i<mySize-othSize+1; i++) {
			unsigned int found = 1;
			for(int j=0; j<othSize; j++) {
				if(myContent[i+j] != othContent[j]) found = 0;
			}
			if(found) {
				callerFrame->push(i);
				return 0L;
			}
		}
		callerFrame->push((unsigned long)-1L);
		return 0L;
	}
	else
		return newException("java/lang/NullPointerException", callerFrame);
}

/* j_indexOfLI
 *
 * Searches a String-Position within the String
 * (as above), but starts at a given offset.
 */

unsigned long JString::j_indexOfLI(Frame *callerFrame) {
	signed long offset = callerFrame->pop();
	unsigned long otherRef = callerFrame->pop();
	unsigned long me = callerFrame->pop();

	ObjectInfo *objInf = globalObjectStack->getObjectInfo(me);
	ObjectInfo *othInf = globalObjectStack->getObjectInfo(otherRef);

	if(objInf && othInf) {
		signed long mySize = 0L;
		signed long othSize = 0L;
		unsigned short *myContent = NULL;
		unsigned short *othContent = NULL;
		ObjectField *field = objInf->getField(refLength);
		if(field) mySize = field->getLong();
		field = objInf->getField(refContent);
		if(field) myContent = (unsigned short *)field->getGeneric();
		field = othInf->getField(refLength);
		if(field) othSize = field->getLong();
		field = othInf->getField(refContent);
		if(field) othContent = (unsigned short *)field->getGeneric();
		if(offset < 0L) offset = 0L;

		for(int i=offset; i<mySize-othSize+1; i++) {
			unsigned int found = 1;
			for(int j=0; j<othSize; j++) {
				if(myContent[i+j] != othContent[j]) found = 0;
			}
			if(found) {
				callerFrame->push(i);
				return 0L;
			}
		}
		callerFrame->push((unsigned long)-1L);
		return 0L;
	}
	else
		return newException("java/lang/NullPointerException", callerFrame);
}

/* j_intern
 *
 * Get Class From Pool:
 * COME BACK !!!! Pool has not been implemented.
 * Therefore, this method returns "this"
 */

unsigned long JString::j_intern(Frame *callerFrame) {
	return 0L;
}

/* j_lastIndexOfI
 *
 * like indexOfI, but this starts searching at
 * the END of the string backwards!
 */

unsigned long JString::j_lastIndexOfI(Frame *callerFrame) {
	signed long ch = callerFrame->pop();
	unsigned long me=callerFrame->pop();

	ObjectInfo *objInf = globalObjectStack->getObjectInfo(me);

	if(objInf) {
		unsigned long mySize = 0L;
		unsigned short *myContent = NULL;
		ObjectField *field = objInf->getField(refLength);
		if(field) mySize = field->getLong();
		field = objInf->getField(refContent);
		if(field) myContent = (unsigned short *)field->getGeneric();

		signed long pos = mySize-1;
		while((pos >= 0L) && (myContent[pos] != ch)) pos--;
		if(pos < 0L)
			callerFrame->push((unsigned long)-1L);
		else
			callerFrame->push(pos);
	}
	else {
		return newException("java/lang/NullPointerException", callerFrame);
	}

	return 0L;
}

/* j_lastIndexOfII
 *
 * like indexOfII, but this starts searching
 * BACKWARDS from the given Position!
 */

unsigned long JString::j_lastIndexOfII(Frame *callerFrame) {
	signed long start = callerFrame->pop();
	signed long ch = callerFrame->pop();
	unsigned long me=callerFrame->pop();

	ObjectInfo *objInf = globalObjectStack->getObjectInfo(me);

	if(objInf) {
		signed long mySize = 0L;
		unsigned short *myContent = NULL;
		ObjectField *field = objInf->getField(refLength);
		if(field) mySize = field->getLong();
		field = objInf->getField(refContent);
		if(field) myContent = (unsigned short *)field->getGeneric();

		signed long pos = start;
		if(pos >= mySize) pos = mySize-1;
		while((pos >= 0L) && (myContent[pos] != ch)) pos--;
		if(pos < 0L)
			callerFrame->push((unsigned long)-1L);
		else
			callerFrame->push(pos);
	}
	else {
		return newException("java/lang/NullPointerException", callerFrame);
	}

	return 0L;
}

/* j_lastIndexOfL
 *
 * Like indexOfL, but this searches Backwards
 */

unsigned long JString::j_lastIndexOfL(Frame *callerFrame) {
	unsigned long otherRef = callerFrame->pop();
	unsigned long me = callerFrame->pop();

	ObjectInfo *objInf = globalObjectStack->getObjectInfo(me);
	ObjectInfo *othInf = globalObjectStack->getObjectInfo(otherRef);

	if(objInf && othInf) {
		signed long mySize = 0L;
		signed long othSize = 0L;
		unsigned short *myContent = NULL;
		unsigned short *othContent = NULL;
		ObjectField *field = objInf->getField(refLength);
		if(field) mySize = field->getLong();
		field = objInf->getField(refContent);
		if(field) myContent = (unsigned short *)field->getGeneric();
		field = othInf->getField(refLength);
		if(field) othSize = field->getLong();
		field = othInf->getField(refContent);
		if(field) othContent = (unsigned short *)field->getGeneric();

		for(signed long i=mySize-othSize; i>=0L; i--) {
			unsigned int found = 1;
			for(int j=0; j<othSize; j++) {
				if(myContent[i+j] != othContent[j]) found = 0;
			}
			if(found) {
				callerFrame->push(i);
				return 0L;
			}
		}
		callerFrame->push((unsigned long)-1L);
		return 0L;
	}
	else
		return newException("java/lang/NullPointerException", callerFrame);
}

/* j_lastIndexOfLI
 *
 * Like indexOfLI, but this searches Backwards
 */

unsigned long JString::j_lastIndexOfLI(Frame *callerFrame) {
	signed long offset = callerFrame->pop();
	unsigned long otherRef = callerFrame->pop();
	unsigned long me = callerFrame->pop();

	ObjectInfo *objInf = globalObjectStack->getObjectInfo(me);
	ObjectInfo *othInf = globalObjectStack->getObjectInfo(otherRef);

	if(objInf && othInf) {
		signed long mySize = 0L;
		signed long othSize = 0L;
		unsigned short *myContent = NULL;
		unsigned short *othContent = NULL;
		ObjectField *field = objInf->getField(refLength);
		if(field) mySize = field->getLong();
		field = objInf->getField(refContent);
		if(field) myContent = (unsigned short *)field->getGeneric();
		field = othInf->getField(refLength);
		if(field) othSize = field->getLong();
		field = othInf->getField(refContent);
		if(field) othContent = (unsigned short *)field->getGeneric();
		if(offset < 0L) offset = 0L;
		if(offset > mySize-othSize) offset = mySize-othSize;

		for(unsigned long i=offset; i>=0L; i--) {
			unsigned int found = 1;
			for(int j=0; j<othSize; j++) {
				if(myContent[i+j] != othContent[j]) found = 0;
			}
			if(found) {
				callerFrame->push(i);
				return 0L;
			}
		}
		callerFrame->push((unsigned long)-1L);
		return 0L;
	}
	else
		return newException("java/lang/NullPointerException", callerFrame);
}

/* j_length
 *
 * returns the Length of the String
 */

unsigned long JString::j_length(Frame *callerFrame) {
	unsigned long me = callerFrame->pop();

	ObjectInfo *objInf = globalObjectStack->getObjectInfo(me);
	if(objInf) {
		ObjectField *field = objInf->getField(refLength);
		if(field)
			callerFrame->push(field->getLong());
		else
			callerFrame->push(0L);
		return 0L;
	}
	else
		return newException("java/lang/NullPointerException", callerFrame);
}

/* j_regionMatchesZILII
 *
 * Checks, if two regions of two String match
 */

unsigned long JString::j_regionMatchesZILII(Frame *callerFrame) {
	signed long len = callerFrame->pop();
	signed long oOffset = callerFrame->pop();
	unsigned long otherRef = callerFrame->pop();
	signed long offset  = callerFrame->pop();
	signed long ignoreCase= callerFrame->pop();
	unsigned long me = callerFrame->pop();

	// Get the Substrings first:

	callerFrame->push(me);
	callerFrame->push(offset);
	callerFrame->push(offset + len - 1);
	unsigned long exc = j_substringII(callerFrame);
	if(exc != 0L) return exc;
	unsigned long meSub = callerFrame->pop();

	callerFrame->push(otherRef);
	callerFrame->push(oOffset);
	callerFrame->push(oOffset + len - 1);
	exc = j_substringII(callerFrame);
	if(exc != 0L) return exc;
	unsigned long otherSub = callerFrame->pop();

	callerFrame->push(meSub);
	callerFrame->push(otherSub);
	if(ignoreCase)
		exc = j_equalsIgnoreCaseL(callerFrame);
	else
		exc = j_equalsL(callerFrame);
	return exc;
}

/* j_regionMatchesILII
 *
 * Same as above, but without the possibility
 * to set "ignoreCase"
 */

unsigned long JString::j_regionMatchesILII(Frame *callerFrame) {
	signed long len = callerFrame->pop();
	signed long oOffset = callerFrame->pop();
	unsigned long otherRef = callerFrame->pop();
	signed long offset  = callerFrame->pop();
	unsigned long me = callerFrame->pop();

	// Get the Substrings first:

	callerFrame->push(me);
	callerFrame->push(offset);
	callerFrame->push(offset + len - 1);
	unsigned long exc = j_substringII(callerFrame);
	if(exc != 0L) return exc;
	unsigned long meSub = callerFrame->pop();

	callerFrame->push(otherRef);
	callerFrame->push(oOffset);
	callerFrame->push(oOffset + len - 1);
	exc = j_substringII(callerFrame);
	if(exc != 0L) return exc;
	unsigned long otherSub = callerFrame->pop();

	callerFrame->push(meSub);
	callerFrame->push(otherSub);
	return j_equalsL(callerFrame);
}

/* j_replaceCC
 *
 * Replaces a given character with another one
 */

unsigned long JString::j_replaceCC(Frame *callerFrame) {
	unsigned long newChar = callerFrame->pop();
	unsigned long oldChar = callerFrame->pop();
	unsigned long me = callerFrame->pop();

	unsigned long newStr = instantiate();

	ObjectInfo *objInf = globalObjectStack->getObjectInfo(me);
	ObjectInfo *newInf = globalObjectStack->getObjectInfo(newStr);

	if(objInf && newInf) {
		signed long mySize = 0L;
		unsigned short *myContent = NULL;
		ObjectField *field = objInf->getField(refLength);
		if(field) mySize = field->getLong();
		field = objInf->getField(refContent);
		if(field) myContent = (unsigned short *)field->getGeneric();
		field = newInf->getField(refLength);
		if(field) field->setLong(mySize);
		field = newInf->getField(refContent);

		unsigned short *newContent = new unsigned short[mySize];
		if(!newContent) return newException("java/lang/OutOfMemoryError", callerFrame);

		for(int i=0; i<mySize; i++) {
			newContent[i] = myContent[i]==oldChar?newChar:myContent[i];
		}
		if(field)
			field->setGeneric((char *) newContent);
		else
			delete[] newContent;
		callerFrame->push(newStr);
		return 0L;
	}
	else {
		if(!newInf)
			return newException("java/lang/OutOfMemoryError", callerFrame);
		else
			return newException("java/lang/NullPointerException", callerFrame);
	}
}

/* j_startsWithL
 *
 * Checks, if the String begins with the same
 * content as another String
 */

unsigned long JString::j_startsWithL(Frame *callerFrame) {
	unsigned long otherStr = callerFrame->pop();
	unsigned long me = callerFrame->pop();

	callerFrame->push(me);
	callerFrame->push(otherStr);

	unsigned long exc = j_indexOfL(callerFrame);
	if(exc != 0L) return exc;

	unsigned long result = callerFrame->pop();
	callerFrame->push(result==0L?1L:0L);

	return 0L;
}

/* j_startsWithLI
 *
 * as above, but with an offset value
 */

unsigned long JString::j_startsWithLI(Frame *callerFrame) {
	signed long offset = callerFrame->pop();
	unsigned long otherStr = callerFrame->pop();
	unsigned long me = callerFrame->pop();

	callerFrame->push(me);
	callerFrame->push(otherStr);

	unsigned long exc = j_indexOfL(callerFrame);
	if(exc != 0L) return exc;

	signed long result = callerFrame->pop();
	callerFrame->push(result==offset?1L:0L);

	return 0L;
}

/* j_substringI
 *
 * Returns a Substring Starting at the given
 * offset
 */

unsigned long JString::j_substringI(Frame *callerFrame) {
	signed long offset = callerFrame->pop();
	unsigned long me = callerFrame->pop();
	unsigned long newStr = instantiate();

	ObjectInfo *objInf = globalObjectStack->getObjectInfo(me);
	ObjectInfo *newInf = globalObjectStack->getObjectInfo(newStr);

	if(objInf && newInf) {
		signed long mySize = 0L;
		unsigned short *myContent = NULL;
		ObjectField *field = objInf->getField(refLength);
		if(field) mySize = field->getLong();
		field = objInf->getField(refContent);
		if(field) myContent = (unsigned short *)field->getGeneric();
		field = newInf->getField(refLength);
		if(offset > mySize) offset = mySize;
		if(field) field->setLong(mySize - offset);
		unsigned short *newContent = new unsigned short[mySize - offset];

		if(!newContent) return newException("java/lang/OutOfMemoryError", callerFrame);

		for(int i=offset; i<mySize; i++) newContent[i-offset] = myContent[i];
		field = newInf->getField(refContent);
		if(field)
			field->setGeneric((char *)newContent);
		else
			delete[] newContent;
		callerFrame->push(newStr);
		return 0L;
	}
	else {
		if(!newInf)
			return newException("java/lang/OutOfMemoryError", callerFrame);
		else
			return newException("java/lang/NullPointerException", callerFrame);
	}
}

/* j_substringII
 *
 * Returns a Substring as above, but with an
 * additional Parameter "EndIndex"
 */

unsigned long JString::j_substringII(Frame *callerFrame) {
	signed long endIndex = callerFrame->pop();
	signed long offset   = callerFrame->pop();
	unsigned long me     = callerFrame->pop();
	unsigned long newStr = instantiate();

	ObjectInfo *objInf = globalObjectStack->getObjectInfo(me);
	ObjectInfo *newInf = globalObjectStack->getObjectInfo(newStr);

	if(objInf && newInf) {
		signed long mySize = 0L;
		unsigned short *myContent = NULL;
		ObjectField *field = objInf->getField(refLength);
		if(field) mySize = field->getLong();
		field = objInf->getField(refContent);
		if(field) myContent = (unsigned short *)field->getGeneric();
		field = newInf->getField(refLength);
		if(offset > mySize) offset = mySize;
		if(endIndex > mySize) endIndex = mySize;
		if(field) field->setLong(endIndex - offset);
		unsigned short *newContent = new unsigned short[endIndex - offset];

		if(!newContent) return newException("java/lang/OutOfMemoryError", callerFrame);

		for(int i=offset; i<endIndex; i++) {
			newContent[i-offset] = myContent[i];
		}
		field = newInf->getField(refContent);
		if(field)
			field->setGeneric((char *)newContent);
		else
			delete[] newContent;
		callerFrame->push(newStr);
		return 0L;
	}
	else {
		if(!newInf)
			return newException("java/lang/OutOfMemoryError", callerFrame);
		else
			return newException("java/lang/NullPointerException", callerFrame);
	}
}

/* j_toCharArray
 *
 * Returns the String's Content as an array of
 * Chars!
 */

unsigned long JString::j_toCharArray(Frame *callerFrame) {
	unsigned long me = callerFrame->pop();

	JArray *arrCl = (JArray *)globalClassStack->loadClass("java/lang/reflect/Array");
	ObjectInfo *objInf = globalObjectStack->getObjectInfo(me);

	if(arrCl && objInf) {
		signed long mySize = 0L;
		unsigned short *myContent = NULL;
		ObjectField *field = objInf->getField(refLength);
		if(field) mySize = field->getLong();
		field = objInf->getField(refContent);
		if(field) myContent = (unsigned short *)field->getGeneric();

		unsigned long arrayRef = arrCl->create(JAVA_ARRAY_CHAR, mySize);
		ObjectInfo *arrInf = globalObjectStack->getObjectInfo(arrayRef);
		if(arrInf) {
			field = arrInf->getField(refContent);
			unsigned short *arrContent = (unsigned short *)field->getGeneric();
			if(arrContent) {
				for(int i=0; i<mySize; i++)
					arrContent[i] = myContent[i];
				callerFrame->push(arrayRef);
				return 0L;
			}
			else
				return newException("java/lang/OutOfMemoryError", callerFrame);
		}
		else
			return newException("java/lang/OutOfMemoryError", callerFrame);
	}
	else
		return newException("java/lang/InternalError", callerFrame);
}

/* j_toLowerCase
 *
 * Transforms a String into Lower Case
 */

unsigned long JString::j_toLowerCase(Frame* callerFrame) {
	unsigned long me = callerFrame->pop();
	//unsigned long locale = 0L;
	int localeID = 0; //JAVA_LOCALE_US;	// The Default!

	// Get Default Locale ... COME BACK !!!!

/*	if(!globalClassStack->hasClass("java/util/Locale"))
		globalClassStack->loadClass("java/util/Locale");

	Java *locCl = globalClassStack->getClass("java/util/Locale");
	if(locCl) {
		unsigned long exc = locCl->runMethod("getDefault()Ljava/util/Locale", callerFrame);
		if(exc != 0L) return exc;

		locale = callerFrame->pop();
	}

	if(locale != 0L) {
		ObjectInfo *locInf = globalObjectStack->getObjectInfo(locale);
		if(locInf) {
			ObjectField *field = locInf->getField("<localeid>");
			if(field) localeID = field->getLong();
		}
	}*/

	unsigned long newStr = instantiate();

	ObjectInfo *objInf = globalObjectStack->getObjectInfo(me);
	ObjectInfo *newInf = globalObjectStack->getObjectInfo(newStr);

	if(objInf && newInf) {
		signed long size = 0L;
		unsigned short *myContent = NULL;
		unsigned short *newContent = NULL;

		ObjectField *field = objInf->getField(refLength);
		if(field) size = field->getLong();
		field = objInf->getField(refContent);
		if(field) myContent = (unsigned short *)field->getGeneric();
		newContent = new unsigned short[size];

		for(int i=0; i<size; i++) {
			unsigned short code = myContent[i];
			switch(localeID) {
/*				case JAVA_LOCALE_GERMAN:  // COME BACK !!!!
				case JAVA_LOCALE_GERMANY:
					if((code >= 65) && (code <= 90)) code += 32;
					if(code == 142) code = 132;	// Æ
					if(code == 153) code = 148;	// Ã·
					if(code == 154) code = 129;	// â¹
					break; */

				default:  // Use US as default
					if((code >= 65) && (code <= 90)) code += 32;
					break;
			}
			newContent[i] = code;
		}
		field = newInf->getField(refLength);
		if(field) field->setLong(size);
		field = newInf->getField(refContent);
		if(field)
			field->setGeneric((char *)newContent);
		else if(newContent)
			delete[] newContent;

		callerFrame->push(newStr);
	}
	else {
		if(!newInf)
			return newException("java/lang/OutOfMemoryError", callerFrame);
		else
			return newException("java/lang/NullPointerException", callerFrame);
	}

	return 0L;
}

/* j_toLowerCaseL
 *
 * Like toLowerCase, but with an additional
 * Parameter that defines the Locale!
 */

unsigned long JString::j_toLowerCaseL(Frame *callerFrame) {
	unsigned long locale = callerFrame->pop();
	unsigned long me = callerFrame->pop();
	int localeID = 0; //JAVA_LOCALE_US;	// The Default!

	// Get Locale information ...

	if(locale != 0L) {
		ObjectInfo *locInf = globalObjectStack->getObjectInfo(locale);
		if(locInf) {
			ObjectField *field = locInf->getField(globalStringRepository->addString("<localeid>"));
			if(field) localeID = field->getLong();
		}
	}

	unsigned long newStr = instantiate();

	ObjectInfo *objInf = globalObjectStack->getObjectInfo(me);
	ObjectInfo *newInf = globalObjectStack->getObjectInfo(newStr);

	if(objInf && newInf) {
		signed long size = 0L;
		unsigned short *myContent = NULL;
		unsigned short *newContent = NULL;

		ObjectField *field = objInf->getField(refLength);
		if(field) size = field->getLong();
		field = objInf->getField(refContent);
		if(field) myContent = (unsigned short *)field->getGeneric();
		newContent = new unsigned short[size];

		for(int i=0; i<size; i++) {
			unsigned short code = myContent[i];
			switch(localeID) {
/*				case JAVA_LOCALE_GERMAN:	// COME BACK !!!!
				case JAVA_LOCALE_GERMANY:
					if((code >= 65) && (code <= 90)) code += 32;
					if(code == 142) code = 132;	// Æ
					if(code == 153) code = 148;	// Ã·
					if(code == 154) code = 129;	// â¹
					break; */

				default:  // Use US as default
					if((code >= 65) && (code <= 90)) code += 32;
					break;
			}
			newContent[i] = code;
		}
		field = newInf->getField(refLength);
		if(field) field->setLong(size);
		field = newInf->getField(refContent);
		if(field)
			field->setGeneric((char *)newContent);
		else if(newContent)
			delete[] newContent;

		callerFrame->push(newStr);
	}
	else {
		if(!newInf)
			return newException("java/lang/OutOfMemoryError", callerFrame);
		else
			return newException("java/lang/NullPointerException", callerFrame);
	}

	return 0L;
}

/* j_toString
 *
 * This method returns "this"
 */

unsigned long JString::j_toString(Frame *callerFrame) {
	return 0L;
}

/* j_toUpperCase
 *
 * Transforms a String into Upper Case
 */

unsigned long JString::j_toUpperCase(Frame *callerFrame) {
	unsigned long me = callerFrame->pop();
	//unsigned long locale = 0L;
	int localeID = 0; // JAVA_LOCALE_US;	// The Default!

	// Get Default Locale ... COME BACK !!!!

/*	if(!globalClassStack->hasClass("java/util/Locale"))
		globalClassStack->loadClass("java/util/Locale");

	Java *locCl = globalClassStack->getClass("java/util/Locale");
	if(locCl) {
		unsigned long exc = locCl->runMethod("getDefault()Ljava/util/Locale", callerFrame);
		if(exc != 0L) return exc;

		locale = callerFrame->pop();
	}

	if(locale != 0L) {
		ObjectInfo *locInf = globalObjectStack->getObjectInfo(locale);
		if(locInf) {
			ObjectField *field = locInf->getField("<localeid>");
			if(field) localeID = field->getLong();
		}
	}*/

	unsigned long newStr = instantiate();

	ObjectInfo *objInf = globalObjectStack->getObjectInfo(me);
	ObjectInfo *newInf = globalObjectStack->getObjectInfo(newStr);

	if(objInf && newInf) {
		signed long size = 0L;
		unsigned short *myContent = NULL;
		unsigned short *newContent = NULL;

		ObjectField *field = objInf->getField(refLength);
		if(field) size = field->getLong();
		field = objInf->getField(refContent);
		if(field) myContent = (unsigned short *)field->getGeneric();
		newContent = new unsigned short[size];

		for(int i=0; i<size; i++) {
			unsigned short code = myContent[i];
			switch(localeID) {
/*				case JAVA_LOCALE_GERMAN:	// COME BACK !!!!
				case JAVA_LOCALE_GERMANY:
					if((code >= 97) && (code <= 123)) code -= 32;
					if(code == 132) code = 142;	// â°
					if(code == 148) code = 153;	// Ë
					if(code == 129) code = 154;	// Â¸
					break; */

				default:  // Use US as default
					if((code >= 97) && (code <= 123)) code -= 32;
					break;
			}
			newContent[i] = code;
		}
		field = newInf->getField(refLength);
		if(field) field->setLong(size);
		field = newInf->getField(refContent);
		if(field)
			field->setGeneric((char *)newContent);
		else if(newContent)
			delete[] newContent;

		callerFrame->push(newStr);
	}
	else {
		if(!newInf)
			return newException("java/lang/OutOfMemoryError", callerFrame);
		else
			return newException("java/lang/NullPointerException", callerFrame);
	}

	return 0L;
}

/* j_toUpperCaseL
 *
 * As above, but with an additional parameter
 * defining the Locale
 */

unsigned long JString::j_toUpperCaseL(Frame *callerFrame) {
	unsigned long locale = callerFrame->pop();
	unsigned long me = callerFrame->pop();
	int localeID = 0L; //JAVA_LOCALE_US;	// The Default!

	// Get Locale-Information ...

	if(locale != 0L) {
		ObjectInfo *locInf = globalObjectStack->getObjectInfo(locale);
		if(locInf) {
			ObjectField *field = locInf->getField(globalStringRepository->addString("<localeid>"));
			if(field) localeID = field->getLong();
		}
	}

	unsigned long newStr = instantiate();

	ObjectInfo *objInf = globalObjectStack->getObjectInfo(me);
	ObjectInfo *newInf = globalObjectStack->getObjectInfo(newStr);

	if(objInf && newInf) {
		signed long size = 0L;
		unsigned short *myContent = NULL;
		unsigned short *newContent = NULL;

		ObjectField *field = objInf->getField(refLength);
		if(field) size = field->getLong();
		field = objInf->getField(refContent);
		if(field) myContent = (unsigned short *)field->getGeneric();
		newContent = new unsigned short[size];

		for(int i=0; i<size; i++) {
			unsigned short code = myContent[i];
			switch(localeID) {
/*				case JAVA_LOCALE_GERMAN:
				case JAVA_LOCALE_GERMANY:
					if((code >= 97) && (code <= 123)) code -= 32;
					if(code == 132) code = 142;	// â°
					if(code == 148) code = 153;	// Ë
					if(code == 129) code = 154;	// Â¸
					break; */

				default:  // Use US as default
					if((code >= 97) && (code <= 123)) code -= 32;
					break;
			}
			newContent[i] = code;
		}
		field = newInf->getField(refLength);
		if(field) field->setLong(size);
		field = newInf->getField(refContent);
		if(field)
			field->setGeneric((char *)newContent);
		else if(newContent)
			delete[] newContent;

		callerFrame->push(newStr);
	}
	else {
		if(!newInf)
			return newException("java/lang/OutOfMemoryError", callerFrame);
		else
			return newException("java/lang/NullPointerException", callerFrame);
	}

	return 0L;
}

unsigned long JString::j_trim(Frame *callerFrame) {
	unsigned long me = callerFrame->pop();
	unsigned long newStr = instantiate();

	ObjectInfo *objInf = globalObjectStack->getObjectInfo(me);
	ObjectInfo *newInf = globalObjectStack->getObjectInfo(newStr);

	if(objInf && newInf) {
		signed long mySize = 0L;
		unsigned short *myContent = NULL;
		ObjectField *field = objInf->getField(refLength);
		if(field) mySize = field->getLong();
		field = objInf->getField(refContent);
		if(field) myContent = (unsigned short *)field->getGeneric();
		field = newInf->getField(refLength);
		unsigned short *newContent = NULL;

		signed long start = 0L;
		while((start < mySize) && (myContent[start] < 33)) start++;
		signed long end = mySize-1;
		while((end >= 0L) && (myContent[end] < 33)) end--;

		if(start > end) {
			if(field) field->setLong(0L);
		}
		else {
			newContent = new unsigned short[end-start+1];
			if(field) field->setLong(end-start+1);
			field = newInf->getField(refContent);
			for(int i=start; i<=end; i++)
				newContent[i-start] = myContent[i];
			if(field)
				field->setGeneric((char *)newContent);
			else if(newContent)
				delete[] newContent;
		}

		callerFrame->push(newStr);
		return 0L;
	}
	else {
		if(!newInf)
			return newException("java/lang/OutOfMemoryError", callerFrame);
		return newException("java/lang/NullPointerException", callerFrame);
	}
}

/* j_valueOfZ
 *
 * Turns a boolean into a String
 */

unsigned long JString::j_valueOfZ(Frame *callerFrame) {
	unsigned long boolVal = callerFrame->pop();
	unsigned long newStr = instantiate();

	if(boolVal)
		initStringFromCString(newStr, "true");
	else
		initStringFromCString(newStr, "false");

	callerFrame->push(newStr);
	return 0L;
}

/* j_valueOfC
 *
 * Turns a CHAR into a STRING
 */

unsigned long JString::j_valueOfC(Frame *callerFrame) {
	unsigned long charVal = callerFrame->pop();
	unsigned long newStr = instantiate();

	ObjectInfo *objInf = globalObjectStack->getObjectInfo(newStr);

	if(objInf) {
		ObjectField *field = objInf->getField(refLength);
		if(field) field->setLong(1L);
		field = objInf->getField(refContent);
		unsigned short *myContent = new unsigned short[1];

		if(myContent) {
			myContent[0] = charVal & 0xFFFFL;
			if(field)
				field->setGeneric((char *)myContent);
			else
				delete[] myContent;
			callerFrame->push(newStr);
			return 0L;
		}
		else
			return newException("java/lang/OutOfMemoryError", callerFrame);
	}
	else
		return newException("java/lang/OutOfMemoryError", callerFrame);
}

/* j_valueOfAC
 *
 * Turns a char-array into a String
 */

unsigned long JString::j_valueOfAC(Frame *callerFrame) {
	unsigned long arrayRef = callerFrame->pop();
	unsigned long newRef = instantiate();

	callerFrame->push(newRef);
	callerFrame->push(arrayRef);

	unsigned long exc = j_initAC(callerFrame);
	if(exc != 0L) return exc;

	callerFrame->push(newRef);
	return 0L;
}

/* j_valueOfACII
 *
 * Turns a char-array into a String, but with
 * offset and length - info
 */

unsigned long JString::j_valueOfACII(Frame *callerFrame) {
	signed long count = callerFrame->pop();
	signed long offset = callerFrame->pop();
	unsigned long arrayRef = callerFrame->pop();
	unsigned long newRef = instantiate();

	callerFrame->push(newRef);
	callerFrame->push(arrayRef);
	callerFrame->push(offset);
	callerFrame->push(count);

	unsigned long exc = j_initACII(callerFrame);
	if(exc != 0L) return exc;

	callerFrame->push(newRef);
	return 0L;
}

/* j_valueOFD
 *
 * Turns a DOUBLE into a STRING
 */

unsigned long JString::j_valueOfD(Frame *callerFrame) {
	double dbVal = 0.0;
	unsigned long *dbPtr = (unsigned long *)&dbVal;

	dbPtr[1] = callerFrame->pop();
	dbPtr[0] = callerFrame->pop();

	unsigned char *dbStr = new unsigned char[128];

	if(dbStr) {
		Forbid();
		sprintf((char *)dbStr, "%f", (float)dbVal);
		Permit();

		unsigned long newStr = instantiate();
		initStringFromCString(newStr, (char *)dbStr);
		callerFrame->push(newStr);
		delete[] dbStr;
		return 0L;
	}
	else
		return newException("java/lang/OutOfMemoryError", callerFrame);
}

/* j_valueOfF
 *
 * Converts a FLOAT into a STRING
 */

unsigned long JString::j_valueOfF(Frame *callerFrame) {
	float flVal = 0.0;
	unsigned long *flPtr = (unsigned long *)&flVal;

	flPtr[0] = callerFrame->pop();

	unsigned char *flStr = new unsigned char[128];

	if(flStr) {
		Forbid();
		sprintf((char *)flStr, "%f", flVal);
		Permit();

		unsigned long newStr = instantiate();
		initStringFromCString(newStr, (char *)flStr);
		callerFrame->push(newStr);
		delete[] flStr;
		return 0L;
	}
	else
		return newException("java/lang/OutOfMemoryError", callerFrame);
}

/* j_valueOfI
 *
 * Converts an Integer into a String
 */

unsigned long JString::j_valueOfI(Frame *callerFrame) {
	unsigned long iValue = callerFrame->pop();

	unsigned char *iStr = new unsigned char[128];

	if(iStr) {
		Forbid();
		sprintf((char *)iStr, "%i", (int)iValue);
		Permit();

		unsigned long newStr = instantiate();
		initStringFromCString(newStr, (char *)iStr);
		callerFrame->push(newStr);
		delete[] iStr;
		return 0L;
	}
	else
		return newException("java/lang/OutOfMemoryError", callerFrame);
}

/* j_valueOfJ
 *
 * Converts a Double into a String
 */

unsigned long JString::j_valueOfJ(Frame *callerFrame) {
	unsigned long loVal = callerFrame->pop();
	unsigned long hiVal = callerFrame->pop();

	double hlp = hiVal;
	hlp *= 65536.0;
	hlp *= 65536.0;
	hlp += loVal;

	unsigned char *lStr = new unsigned char[128];

	if(lStr) {
		Forbid();
		sprintf((char *)lStr, "%f", (float)hlp);
		Permit();

		unsigned long newStr = instantiate();
		initStringFromCString(newStr, (char *)lStr);
		callerFrame->push(newStr);
		delete[] lStr;
		return 0L;
	}
	else
		return newException("java/lang/OutOfMemoryError", callerFrame);
}

/* j_valueOfL
 *
 * Converts an Object into a String
 */

unsigned long JString::j_valueOfL(Frame *callerFrame) {
	unsigned long objRef = callerFrame->pop();

	ObjectInfo *objInf = globalObjectStack->getObjectInfo(objRef);

	if(!objInf) {
		unsigned long newStr = instantiate();
		initStringFromCString(newStr, "null");
		callerFrame->push(newStr);
	}
	else {
		callerFrame->push(objRef);
		Java *clRef = objInf->getClassHandler();
		unsigned long exc = clRef->runMethod("toString()Ljava/lang/String;", callerFrame);
		if(exc != 0L) return exc;
	}
	return 0L;
}

// j_zeroBasedStringValue: returns the string's content as a Char-Array

unsigned long JString::j_zeroBasedStringValueL(Frame *callerFrame) {
	// static method
	unsigned long strRef = callerFrame->pop();
	ObjectInfo *strInf = globalObjectStack->getObjectInfo(strRef);
	if(!strInf) return newException("java/lang/NullPointerException", callerFrame);
	JArray *arrCl = (JArray *)globalClassStack->loadClass("java/lang/reflect/Array");
	if(!arrCl) return newException("java/lang/VirtualMachineError", callerFrame);
	signed long strLength = 0L;
	unsigned short *content = NULL;
	ObjectField *field = strInf->getField(refLength);
	if(!field) return newException("java/lang/NullPointerException", callerFrame);
	strLength = field->getLong();
	field = strInf->getField(refContent);
	if(!field) return newException("java/lang/NullPointerException", callerFrame);
	content = (unsigned short *)field->getGeneric();

	unsigned long arrRef = arrCl->create(JAVA_ARRAY_CHAR, strLength);
	ObjectInfo *arrInf = globalObjectStack->getObjectInfo(arrRef);
	if(!arrInf) return newException("java/lang/OutOfMemoryError", callerFrame);
	unsigned short *arrContent = NULL;
	field = arrInf->getField(refContent);
	if(!field) return newException("java/lang/OutOfMemoryError", callerFrame);
	arrContent = (unsigned short *)field->getGeneric();

	if(!arrContent || !content) return newException("java/lang/NullPointerException", callerFrame);
	for(int i=0; i<strLength; i++) arrContent[i] = content[i];

	callerFrame->push(arrRef);
	return 0L;
}
