/*
 * File:    native/java/lang/StringBuffer.cpp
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
 * complete native implementation of the java.lang.StringBuffer - class
 * (for performance reasons)
 */

#include <string.h>

#include "StringBuffer.h"
#include "StringRepository.h"
#include "Stack.h"
#include "AmigaSpec.h"
#include "VMString.h"

#ifdef __AMIGA__
#include <proto/exec.h>
//#include <clib/exec_protos.h>
#endif

// Create a new instance of JStringBuffer

JStringBuffer::JStringBuffer() {
    JavaStream *myStream = new JavaFileStream("java/lang/StringBuffer.class");
    load(myStream);
    delete myStream;

    ref_clinit = globalStringRepository->addString("<clinit>()V");
    ref_init = globalStringRepository->addString("<init>()V");
    ref_initI = globalStringRepository->addString("<init>(I)V");
    ref_initL = globalStringRepository->addString("<init>(Ljava/lang/String;)V");

    ref_appendZ = globalStringRepository->addString("append(Z)Ljava/lang/StringBuffer;");
    ref_appendC = globalStringRepository->addString("append(C)Ljava/lang/StringBuffer;");
    ref_appendAC = globalStringRepository->addString("append([C)Ljava/lang/StringBuffer;");
    ref_appendACII = globalStringRepository->addString("append([CII)Ljava/lang/StringBuffer;");
    ref_appendD = globalStringRepository->addString("append(D)Ljava/lang/StringBuffer;");
    ref_appendF = globalStringRepository->addString("append(F)Ljava/lang/StringBuffer;");
    ref_appendI = globalStringRepository->addString("append(I)Ljava/lang/StringBuffer;");
    ref_appendJ = globalStringRepository->addString("append(J)Ljava/lang/StringBuffer;");
    ref_appendL = globalStringRepository->addString("append(Ljava/lang/Object;)Ljava/lang/StringBuffer;");
    ref_appendL2 = globalStringRepository->addString("append(Ljava/lang/String;)Ljava/lang/StringBuffer;");
    ref_capacity = globalStringRepository->addString("capacity()I");
    ref_charAtI = globalStringRepository->addString("charAt(I)C");
    ref_deleteII = globalStringRepository->addString("delete(II)Ljava/lang/StringBuffer;");
    ref_deleteCharAtI = globalStringRepository->addString("deleteCharAt(I)Ljava/lang/StringBuffer;");
    ref_ensureCapacityI = globalStringRepository->addString("ensureCapacity(I)V");
    ref_getCharsIIACI = globalStringRepository->addString("getChars(II[CI)V");
    ref_insertIZ = globalStringRepository->addString("insert(IZ)Ljava/lang/StringBuffer;");
    ref_insertIC = globalStringRepository->addString("insert(IC)Ljava/lang/StringBuffer;");
    ref_insertIAC = globalStringRepository->addString("insert(I[C)Ljava/lang/StringBuffer;");
    ref_insertIACII = globalStringRepository->addString("insert(I[CII)Ljava/lang/StringBuffer;");
    ref_insertID = globalStringRepository->addString("insert(ID)Ljava/lang/StringBuffer;");
    ref_insertIF = globalStringRepository->addString("insert(IF)Ljava/lang/StringBuffer;");
    ref_insertII = globalStringRepository->addString("insert(II)Ljava/lang/StringBuffer;");
    ref_insertIJ = globalStringRepository->addString("insert(IJ)Ljava/lang/StringBuffer;");
    ref_insertIL = globalStringRepository->addString("insert(ILjava/lang/Object;)Ljava/lang/StringBuffer;");
    ref_insertIL2 = globalStringRepository->addString("insert(ILjava/lang/String;)Ljava/lang/StringBuffer;");
    ref_length = globalStringRepository->addString("length()I");
    ref_replaceIIL = globalStringRepository->addString("replace(IILjava/lang/String;)Ljava/lang/StringBuffer;");
    ref_reverse = globalStringRepository->addString("reverse()Ljava/lang/StringBuffer;");
    ref_setCharAtIC = globalStringRepository->addString("setCharAt(IC)V");
    ref_setLengthI = globalStringRepository->addString("setLength(I)V");
    ref_substringI = globalStringRepository->addString("substring(I)Ljava/lang/String;");
    ref_substringII = globalStringRepository->addString("substring(II)Ljava/lang/String;");
    ref_toString = globalStringRepository->addString("toString()Ljava/lang/String;");

    refSize = globalStringRepository->addString("<size>");
    refContent = globalStringRepository->addString("<content>");
    refLength = globalStringRepository->addString("<length>");
}

JStringBuffer::~JStringBuffer() {
	// Do nothing
}

unsigned long JStringBuffer::runMethod(int methodNum, Frame *callerFrame) {
	if(!(status & JAVA_STATUS_INITIALIZED)) initialize();
#ifdef JDEBUG
	if(debug) {
		Forbid();
		printf("Running JStringBuffer::%s\n", methodName);
		Permit();
	}
#endif
	if(methodNum == ref_clinit) return j_clinit(callerFrame);
	if(methodNum == ref_init) return j_init(callerFrame);
	if(methodNum == ref_initI) return j_initI(callerFrame);
	if(methodNum == ref_initL) return j_initL(callerFrame);

	if(methodNum == ref_appendZ) return j_appendZ(callerFrame);
	if(methodNum == ref_appendC) return j_appendC(callerFrame);
	if(methodNum == ref_appendAC) return j_appendAC(callerFrame);
	if(methodNum == ref_appendACII) return j_appendACII(callerFrame);
	if(methodNum == ref_appendD) return j_appendD(callerFrame);
	if(methodNum == ref_appendF) return j_appendF(callerFrame);
	if(methodNum == ref_appendI) return j_appendI(callerFrame);
	if(methodNum == ref_appendJ) return j_appendJ(callerFrame);
	if(methodNum == ref_appendL) return j_appendL(callerFrame);
	if(methodNum == ref_appendL2) return j_appendL2(callerFrame);
	if(methodNum == ref_capacity) return j_capacity(callerFrame);
	if(methodNum == ref_charAtI) return j_charAtI(callerFrame);
	if(methodNum == ref_deleteII) return j_deleteII(callerFrame);
	if(methodNum == ref_deleteCharAtI) return j_deleteCharAtI(callerFrame);
	if(methodNum == ref_ensureCapacityI) return j_ensureCapacityI(callerFrame);
	if(methodNum == ref_getCharsIIACI) return j_getCharsIIACI(callerFrame);
	if(methodNum == ref_insertIZ) return j_insertIZ(callerFrame);
	if(methodNum == ref_insertIC) return j_insertIC(callerFrame);
	if(methodNum == ref_insertIAC) return j_insertIAC(callerFrame);
	if(methodNum == ref_insertIACII) return j_insertIACII(callerFrame);
	if(methodNum == ref_insertID) return j_insertID(callerFrame);
	if(methodNum == ref_insertIF) return j_insertIF(callerFrame);
	if(methodNum == ref_insertII) return j_insertII(callerFrame);
	if(methodNum == ref_insertIJ) return j_insertIJ(callerFrame);
	if(methodNum == ref_insertIL) return j_insertIL(callerFrame);
	if(methodNum == ref_insertIL2) return j_insertIL2(callerFrame);
	if(methodNum == ref_length) return j_length(callerFrame);
	if(methodNum == ref_replaceIIL) return j_replaceIIL(callerFrame);
	if(methodNum == ref_reverse) return j_reverse(callerFrame);
	if(methodNum == ref_setCharAtIC) return j_setCharAtIC(callerFrame);
	if(methodNum == ref_setLengthI) return j_setLengthI(callerFrame);
	if(methodNum == ref_substringI) return j_substringI(callerFrame);
	if(methodNum == ref_substringII) return j_substringII(callerFrame);
	if(methodNum == ref_toString) return j_toString(callerFrame);
	return Java::runMethod(methodNum, callerFrame);
}

/* j_clinit
 *
 * Initialize the class
 */

unsigned long JStringBuffer::j_clinit(Frame *callerFrame) {
	// Nothing to do !!!
	return 0L;
}

/* j_init
 *
 * Initialize an object with nothing
 */

unsigned long JStringBuffer::j_init(Frame *callerFrame) {
	unsigned long me = callerFrame->pop();
	ObjectInfo *objInf = globalObjectStack->getObjectInfo(me);
	if(objInf) {
		ObjectField *field = objInf->addField(refSize, "I");
		objInf->addField(refContent, "G");
		if(field) field->setLong(0L);
		return 0L;
	}
	else
		return newException("java/lang/NullPointerException", callerFrame);
}

/* j_initI
 *
 * Initialize object with init-parameter
 */

unsigned long JStringBuffer::j_initI(Frame *callerFrame) {
	callerFrame->pop(); // Ignore this !!!!
	unsigned long me = callerFrame->pop();
	ObjectInfo *objInf = globalObjectStack->getObjectInfo(me);
	if(objInf) {
		ObjectField *field = objInf->addField(refSize, "I");
		objInf->addField(refContent, "G");
		if(field) field->setLong(0L);
		return 0L;
	}
	else
		return newException("java/lang/NullPointerException", callerFrame);
}

/* j_initL
 *
 * Initialize Object with init-String
 */

unsigned long JStringBuffer::j_initL(Frame *callerFrame) {
	unsigned long strRef = callerFrame->pop();
	unsigned long me = callerFrame->pop();
	ObjectInfo *strInf = globalObjectStack->getObjectInfo(strRef);
	ObjectInfo *objInf = globalObjectStack->getObjectInfo(me);
	if(strInf && objInf) {
		objInf->addField(refSize, "I");
		objInf->addField(refContent, "G");

		signed long length = 0L;
		unsigned short *strContent = NULL;
		unsigned short *myContent = NULL;
		ObjectField *field = strInf->getField(refLength);
		if(field) length = field->getLong();
		field = strInf->getField(refContent);
		if(field) strContent = (unsigned short *)field->getGeneric();

		myContent = new unsigned short[length];

		if(myContent) {
			for(int i=0; i<length; i++) myContent[i] = strContent[i];
			field = objInf->getField(refSize);
			if(field) field->setLong(length);
			field = objInf->getField(refContent);
			if(field)
				field->setGeneric((char *)myContent);
			else
				delete[] myContent;
			return 0L;
		}
		else
			return newException("java/lang/OutOfMemoryError", callerFrame);
	}
	else
		return newException("java/lang/NullPointerException", callerFrame);
}

/* j_appendZ
 *
 * Add a Boolean to the StringBuffer Object
 */

unsigned long JStringBuffer::j_appendZ(Frame *callerFrame) {
	unsigned long param = callerFrame->pop();
	unsigned long me = callerFrame->pop();
	ObjectInfo *objInf = globalObjectStack->getObjectInfo(me);
	if(objInf) {
		signed long oldSize = 0L;
		signed long newSize = 0L;
		unsigned short *oldContent = NULL;
		unsigned short *newContent = NULL;
		int i=0;
		ObjectField *field = objInf->getField(refSize);
		if(field) oldSize = field->getLong();
		field = objInf->getField(refContent);
		if(field) oldContent = (unsigned short *)field->getGeneric();

		newSize = oldSize + (param?4:5);
		newContent = new unsigned short[newSize];
		if(!newContent) return newException("java/lang/OutOfMemoryError", callerFrame);

		// Copy old Content
		if(oldContent) {
			for(i=0; i<oldSize; i++) newContent[i] = oldContent[i];
			if(field) {
				field->setGeneric((char *)newContent);
				delete[] oldContent;
			}
			else
				delete[] newContent;
		}
		else {
			if(field)
				field->setGeneric((char *)newContent);
			else
				delete[] newContent;
		}

		// Add the new content
		if(param) {
			newContent[oldSize] = 't';
			newContent[oldSize+1] = 'r';
			newContent[oldSize+2] = 'u';
			newContent[oldSize+3] = 'e';
		}
		else {
			newContent[oldSize] = 'f';
			newContent[oldSize+1] = 'a';
			newContent[oldSize+2] = 'l';
			newContent[oldSize+3] = 's';
			newContent[oldSize+4] = 'e';
		}

		// Set new size
		field = objInf->getField(refSize);
		if(field) field->setLong(newSize);

		callerFrame->push(me);
		return 0L;
	}
	else
		return newException("java/lang/NullPointerException", callerFrame);
}

/* j_appendC
 *
 * Add a Char to the StringBuffer Object
 */

unsigned long JStringBuffer::j_appendC(Frame *callerFrame) {
	unsigned long param = callerFrame->pop();
	unsigned long me = callerFrame->pop();
	ObjectInfo *objInf = globalObjectStack->getObjectInfo(me);
	if(objInf) {
		signed long oldSize = 0L;
		signed long newSize = 0L;
		unsigned short *oldContent = NULL;
		unsigned short *newContent = NULL;
		int i=0;
		ObjectField *field = objInf->getField(refSize);
		if(field) oldSize = field->getLong();
		field = objInf->getField(refContent);
		if(field) oldContent = (unsigned short *)field->getGeneric();

		newSize = oldSize+1;
		newContent = new unsigned short[newSize];
		if(!newContent) return newException("java/lang/OutOfMemoryError", callerFrame);

		// Copy old Content
		if(oldContent) {
			for(i=0; i<oldSize; i++) newContent[i] = oldContent[i];
			if(field) {
				field->setGeneric((char *)newContent);
				delete[] oldContent;
			}
			else
				delete[] newContent;
		}
		else {
			if(field)
				field->setGeneric((char *)newContent);
			else
				delete[] newContent;
		}

		// Add the new content
		newContent[oldSize] = (unsigned short)param;

		// Set new size
		field = objInf->getField(refSize);
		if(field) field->setLong(newSize);

		callerFrame->push(me);
		return 0L;
	}
	else
		return newException("java/lang/NullPointerException", callerFrame);
}

/* j_appendAC
 *
 * Add an Array of Chars to the StringBuffer Object
 */

unsigned long JStringBuffer::j_appendAC(Frame *callerFrame) {
	unsigned long arrRef = callerFrame->pop();
	unsigned long me = callerFrame->pop();
	ObjectInfo *objInf = globalObjectStack->getObjectInfo(me);
	ObjectInfo *arrInf = globalObjectStack->getObjectInfo(arrRef);
	if(objInf && arrInf) {
		signed long oldSize = 0L;
		signed long arrSize = 0L;
		unsigned short *oldContent = NULL;
		unsigned short *newContent = NULL;
		unsigned short *arrContent = NULL;
		int i=0;
		ObjectField *field = objInf->getField(refSize);
		if(field) oldSize = field->getLong();
		field = objInf->getField(refContent);
		if(field) oldContent = (unsigned short *)field->getGeneric();
		field = arrInf->getField(refSize);
		if(field) arrSize = field->getLong();
		field = arrInf->getField(refContent);
		if(field) arrContent = (unsigned short *)field->getGeneric();

		newContent = new unsigned short[oldSize + arrSize];
		if(!newContent) return newException("java/lang/OutOfMemoryError", callerFrame);

		// Copy old content
		if(oldContent) {
			for(i=0; i<oldSize; i++) newContent[i] = oldContent[i];
			if(field) {
				field->setGeneric((char *)newContent);
				delete[] oldContent;
			}
			else
				delete[] newContent;
		}
		else {
			if(field)
				field->setGeneric((char *)newContent);
			else
				delete[] newContent;
		}

		// add new content
		for(i=0; i<arrSize; i++) newContent[oldSize+i] = arrContent[i];

		// Set new size
		field = objInf->getField(refSize);
		if(field) field->setLong(oldSize + arrSize);

		callerFrame->push(me);
		return 0L;
	}
	else
		return newException("java/lang/NullPointerException", callerFrame);
}

/* j_appendACII
 *
 * Add an Array of Chars to the StringBuffer Object
 */

unsigned long JStringBuffer::j_appendACII(Frame *callerFrame) {
	signed long length = callerFrame->pop();
	signed long offset = callerFrame->pop();
	unsigned long arrRef = callerFrame->pop();
	unsigned long me = callerFrame->pop();
	ObjectInfo *objInf = globalObjectStack->getObjectInfo(me);
	ObjectInfo *arrInf = globalObjectStack->getObjectInfo(arrRef);
	if(objInf && arrInf) {
		signed long oldSize = 0L;
		signed long arrSize = 0L;
		unsigned short *oldContent = NULL;
		unsigned short *newContent = NULL;
		unsigned short *arrContent = NULL;
		int i=0;
		ObjectField *field = objInf->getField(refSize);
		if(field) oldSize = field->getLong();
		field = objInf->getField(refContent);
		if(field) oldContent = (unsigned short *)field->getGeneric();
		field = arrInf->getField(refSize);
		if(field) arrSize = field->getLong();
		field = arrInf->getField(refContent);
		if(field) arrContent = (unsigned short *)field->getGeneric();

		if((offset >= arrSize) || ((offset + length) > arrSize)) return newException("java/lang/IndexOutOfBoundsException", callerFrame);

		newContent = new unsigned short[oldSize + length];
		if(!newContent) return newException("java/lang/OutOfMemoryError", callerFrame);

		// Copy old content
		if(oldContent) {
			for(i=0; i<oldSize; i++) newContent[i] = oldContent[i];
			if(field) {
				field->setGeneric((char *)newContent);
				delete[] oldContent;
			}
			else
				delete[] newContent;
		}
		else {
			if(field)
				field->setGeneric((char *)newContent);
			else
				delete[] newContent;
		}

		// add new content
		for(i=0; i<length; i++) newContent[oldSize+i] = arrContent[offset+i];

		// Set new size
		field = objInf->getField(refSize);
		if(field) field->setLong(oldSize + length);

		callerFrame->push(me);
		return 0L;
	}
	else
		return newException("java/lang/NullPointerException", callerFrame);
}

/* j_appendD
 *
 * Add a Double to the StringBuffer Object
 */

unsigned long JStringBuffer::j_appendD(Frame *callerFrame) {
	double dbVal = 0.0;
	unsigned long *dbPtr = (unsigned long *)&dbVal;
	dbPtr[1] = callerFrame->pop();
	dbPtr[0] = callerFrame->pop();
	unsigned long me = callerFrame->pop();
	ObjectInfo *objInf = globalObjectStack->getObjectInfo(me);
	if(objInf) {
		char *help = new char[256];
		if(!help) return newException("java/lang/OutOfMemoryError", callerFrame);
		signed long oldSize = 0L;
		unsigned short *oldContent = NULL;
		unsigned short *newContent = NULL;
		int i=0;
		ObjectField *field = objInf->getField(refSize);
		if(field) oldSize = field->getLong();
		field = objInf->getField(refContent);
		if(field) oldContent = (unsigned short *)field->getGeneric();

		// Generate string from Parameter
		Forbid();
		sprintf(help, "%f", (float)dbVal);
		Permit();

		newContent = new unsigned short[oldSize + strlen(help)];
		if(!newContent) { delete[] help; return newException("java/lang/OutOfMemoryError", callerFrame); }

		// Copy old content
		if(oldContent) {
			for(i=0; i<oldSize; i++) newContent[i] = oldContent[i];
			if(field) {
				field->setGeneric((char *)newContent);
				delete[] oldContent;
			}
			else
				delete[] newContent;
		}
		else {
			if(field)
				field->setGeneric((char *)newContent);
			else
				delete[] newContent;
		}

		// Copy new content
		for(i=0; i<(int)strlen(help); i++) newContent[oldSize+i] = help[i];

		// Set new length
		field = objInf->getField(refSize);
		if(field) field->setLong(oldSize + strlen(help));

		delete[] help;

		callerFrame->push(me);
		return 0L;
	}
	else
		return newException("java/lang/NullPointerException", callerFrame);
}

/* j_appendF
 *
 * Add a Float to the StringBuffer Object
 */

unsigned long JStringBuffer::j_appendF(Frame *callerFrame) {
	float flVal = 0.0;
	unsigned long *flPtr = (unsigned long *)&flVal;
	*flPtr = callerFrame->pop();
	unsigned long me = callerFrame->pop();
	ObjectInfo *objInf = globalObjectStack->getObjectInfo(me);
	if(objInf) {
		char *help = new char[256];
		if(!help) return newException("java/lang/OutOfMemoryError", callerFrame);
		signed long oldSize = 0L;
		unsigned short *oldContent = NULL;
		unsigned short *newContent = NULL;
		int i=0;
		ObjectField *field = objInf->getField(refSize);
		if(field) oldSize = field->getLong();
		field = objInf->getField(refContent);
		if(field) oldContent = (unsigned short *)field->getGeneric();

		// Generate string from Parameter
		Forbid();
		sprintf(help, "%f", flVal);
		Permit();

		newContent = new unsigned short[oldSize + strlen(help)];
		if(!newContent) { delete[] help; return newException("java/lang/OutOfMemoryError", callerFrame); }

		// Copy old content
		if(oldContent) {
			for(i=0; i<oldSize; i++) newContent[i] = oldContent[i];
			if(field) {
				field->setGeneric((char *)newContent);
				delete[] oldContent;
			}
			else
				delete[] newContent;
		}
		else {
			if(field)
				field->setGeneric((char *)newContent);
			else
				delete[] newContent;
		}

		// Copy new content
		for(i=0; i<(int)strlen(help); i++) newContent[oldSize+i] = help[i];

		// Set new length
		field = objInf->getField(refSize);
		if(field) field->setLong(oldSize + strlen(help));

		delete[] help;

		callerFrame->push(me);
		return 0L;
	}
	else
		return newException("java/lang/NullPointerException", callerFrame);
}

/* j_appendI
 *
 * Add an Integer to the StringBuffer Object
 */

unsigned long JStringBuffer::j_appendI(Frame *callerFrame) {
	unsigned long param = callerFrame->pop();
	unsigned long me = callerFrame->pop();
	ObjectInfo *objInf = globalObjectStack->getObjectInfo(me);
	if(objInf) {
		char *help = new char[256];
		if(!help) return newException("java/lang/OutOfMemoryError", callerFrame);
		signed long oldSize = 0L;
		unsigned short *oldContent = NULL;
		unsigned short *newContent = NULL;
		int i=0;
		ObjectField *field = objInf->getField(refSize);
		if(field) oldSize = field->getLong();
		field = objInf->getField(refContent);
		if(field) oldContent = (unsigned short *)field->getGeneric();

		// Generate string from Parameter
		Forbid();
		sprintf(help, "%d", (int)param);
		Permit();

		newContent = new unsigned short[oldSize + strlen(help)];
		if(!newContent) { delete[] help; return newException("java/lang/OutOfMemoryError", callerFrame); }

		// Copy old content
		if(oldContent) {
			for(i=0; i<oldSize; i++) newContent[i] = oldContent[i];
			if(field) {
				field->setGeneric((char *)newContent);
				delete[] oldContent;
			}
			else
				delete[] newContent;
		}
		else {
			if(field)
				field->setGeneric((char *)newContent);
			else
				delete[] newContent;
		}

		// Copy new content
		for(i=0; i<(int)strlen(help); i++) newContent[oldSize+i] = help[i];

		// Set new length
		field = objInf->getField(refSize);
		if(field) field->setLong(oldSize + strlen(help));

		delete[] help;

		callerFrame->push(me);
		return 0L;
	}
	else
		return newException("java/lang/NullPointerException", callerFrame);
}

/* j_appendJ
 *
 * Add a Long to the StringBuffer Object
 */

unsigned long JStringBuffer::j_appendJ(Frame *callerFrame) {
	unsigned long loVal = callerFrame->pop();
	unsigned long hiVal = callerFrame->pop();
	unsigned long me = callerFrame->pop();
	int negative = 0;

	if((hiVal & 0x80000000L) == 0x80000000L) {
		negative = 1;
		loVal ^= 0xFFFFFFFFL;
		hiVal ^= 0xFFFFFFFFL;
		loVal++;
		if(loVal == 0L) hiVal++;
	}

	unsigned long hiPartLo = loVal >> 16;
	unsigned long loPartLo = loVal & 0x0000FFFF;

	double dbVal = (double)hiVal;
	dbVal *= 65536.0;
	dbVal += (double)hiPartLo;
	dbVal *= 65536.0;
	dbVal += (double)loPartLo;
	if(negative) dbVal = -dbVal;

	ObjectInfo *objInf = globalObjectStack->getObjectInfo(me);
	if(objInf) {
		char *help = new char[256];
		if(!help) return newException("java/lang/OutOfMemoryError", callerFrame);
		signed long oldSize = 0L;
		unsigned short *oldContent = NULL;
		unsigned short *newContent = NULL;
		int i=0;
		ObjectField *field = objInf->getField(refSize);
		if(field) oldSize = field->getLong();
		field = objInf->getField(refContent);
		if(field) oldContent = (unsigned short *)field->getGeneric();

		// Generate string from Parameter
		Forbid();
		sprintf(help, "%1.0f", (float)dbVal);
		Permit();

		newContent = new unsigned short[oldSize + strlen(help)];
		if(!newContent) { delete[] help; return newException("java/lang/OutOfMemoryError", callerFrame); }

		// Copy old content
		if(oldContent) {
			for(i=0; i<oldSize; i++) newContent[i] = oldContent[i];
			if(field) {
				field->setGeneric((char *)newContent);
				delete[] oldContent;
			}
			else
				delete[] newContent;
		}
		else {
			if(field)
				field->setGeneric((char *)newContent);
			else
				delete[] newContent;
		}

		// Copy new content
		for(i=0; i<(int)strlen(help); i++) newContent[oldSize+i] = help[i];

		// Set new length
		field = objInf->getField(refSize);
		if(field) field->setLong(oldSize + strlen(help));

		delete[] help;

		callerFrame->push(me);
		return 0L;
	}
	else
		return newException("java/lang/NullPointerException", callerFrame);
}

/* j_appendL
 *
 * Add an Object to the StringBuffer Object
 */

unsigned long JStringBuffer::j_appendL(Frame *callerFrame) {
	unsigned long objRef = callerFrame->pop();
	unsigned long me = callerFrame->pop();
	ObjectInfo *objInf = globalObjectStack->getObjectInfo(me);
	ObjectInfo *othInf = globalObjectStack->getObjectInfo(objRef);
	if(objInf && othInf) {
		Java *othCl = othInf->getClassHandler();
		if(othCl) {
			callerFrame->push(objRef);
			unsigned long exc = othCl->runMethod("toString()Ljava/lang/String;", callerFrame);
			if(exc != 0L) return exc;

			objRef = callerFrame->pop();

			callerFrame->push(me);
			callerFrame->push(objRef);
			return j_appendL2(callerFrame);
		}
		else
			return newException("java/lang/NullPointerException", callerFrame);
	}
	else
		return newException("java/lang/NullPointerException", callerFrame);
}

/* j_appendL2
 *
 * Add a String to the StringBuffer Object
 */

unsigned long JStringBuffer::j_appendL2(Frame *callerFrame) {
	unsigned long strRef = callerFrame->pop();
	unsigned long me = callerFrame->pop();
	ObjectInfo *objInf = globalObjectStack->getObjectInfo(me);
	ObjectInfo *strInf = globalObjectStack->getObjectInfo(strRef);
	if(objInf) {
		signed long oldSize = 0L;
		signed long strSize = 0L;
		unsigned short *oldContent = NULL;
		unsigned short *newContent = NULL;
		unsigned short *strContent = NULL;
		int i=0;
		ObjectField *field = objInf->getField(refSize);
		if(field) oldSize = field->getLong();
		field = strInf->getField(refLength);
		if(field) strSize = field->getLong();
		field = strInf->getField(refContent);
		if(field) strContent = (unsigned short *)field->getGeneric();
		field = objInf->getField(refContent);
		if(field) oldContent = (unsigned short *)field->getGeneric();

		newContent = new unsigned short[oldSize + strSize];
		if(!newContent) return newException("java/lang/OutOfMemoryError", callerFrame);

		// Copy old content
		if(oldContent) {
			for(i=0; i<oldSize; i++) newContent[i] = oldContent[i];
			if(field) {
				field->setGeneric((char *)newContent);
				delete[] oldContent;
			}
			else
				delete[] newContent;
		}
		else {
			if(field)
				field->setGeneric((char *)newContent);
			else
				delete[] newContent;
		}

		// Copy new content
		for(i=0; i<strSize; i++) newContent[oldSize+i] = strContent[i];

		// Set new length
		field = objInf->getField(refSize);
		if(field) field->setLong(oldSize + strSize);

		callerFrame->push(me);
		return 0L;
	}
	else
		return newException("java/lang/NullPointerException", callerFrame);
}

/* j_capacity
 *
 * Returns the Capacity of the StringBuffer...
 * Will return some arbitrary number, because
 * This VM implements StringBuffer differently
 */

unsigned long JStringBuffer::j_capacity(Frame *callerFrame) {
	unsigned long me = callerFrame->pop();
	ObjectInfo *objInf = globalObjectStack->getObjectInfo(me);
	if(objInf) {
		ObjectField *field = objInf->getField(refSize);
		if(field)
			callerFrame->push(field->getLong()+256L);
		else
			callerFrame->push(0L);
		return 0L;
	}
	else
		return newException("java/lang/NullPointerException", callerFrame);
}

/* j_charAtI
 *
 * Returns the character-content at a given
 * Position
 */

unsigned long JStringBuffer::j_charAtI(Frame *callerFrame) {
	unsigned long pos = callerFrame->pop();
	unsigned long me = callerFrame->pop();
	ObjectInfo *objInf = globalObjectStack->getObjectInfo(me);
	if(objInf) {
		unsigned long length = 0L;
		ObjectField *field = objInf->getField(refSize);
		if(field) length = field->getLong();
		if(pos >= length) return newException("java/lang/IndexOutOfBoundsException", callerFrame);
		unsigned short *content = NULL;
		field = objInf->getField(refContent);
		if(field) content = (unsigned short *)field->getGeneric();
		if(content)
			callerFrame->push(content[pos]);
		else
			return newException("java/lang/NullPointerException", callerFrame);
		return 0L;
	}
	else
		return newException("java/lang/NullPointerException", callerFrame);
}

/* j_deleteII
 *
 * Removes some content between two positions
 */

unsigned long JStringBuffer::j_deleteII(Frame *callerFrame) {
	signed long pEnd = callerFrame->pop();
	signed long pStart = callerFrame->pop();
	unsigned long me = callerFrame->pop();
	ObjectInfo *objInf = globalObjectStack->getObjectInfo(me);
	if(objInf) {
		signed long oldSize = 0L;
		unsigned short *oldContent = NULL;
		ObjectField *field = objInf->getField(refSize);
		if(field) oldSize = field->getLong();
		field = objInf->getField(refContent);
		if(field) oldContent = (unsigned short *)field->getGeneric();

		if((pStart >= oldSize) || (pEnd >= oldSize) || (pStart > pEnd)) return newException("java/lang/IndexOutOfBoundsException", callerFrame);

		if(oldContent)
			for(int i=0; i<oldSize - pEnd; i++) oldContent[pStart + i] = oldContent[pEnd + i];

		// Set new size
		field = objInf->getField(refSize);
		if(field) field->setLong(oldSize - (pEnd - pStart));

		callerFrame->push(me);
		return 0L;
	}
	else
		return newException("java/lang/NullPointerException", callerFrame);
}

/* j_deleteCharAtI
 *
 * Removes 1 character at a given position
 */

unsigned long JStringBuffer::j_deleteCharAtI(Frame *callerFrame) {
	signed long pos = callerFrame->pop();
	unsigned long me = callerFrame->pop();
	ObjectInfo *objInf = globalObjectStack->getObjectInfo(me);
	if(objInf) {
		signed long oldSize = 0L;
		unsigned short *oldContent = NULL;
		ObjectField *field = objInf->getField(refContent);
		if(field) oldContent = (unsigned short *)field->getGeneric();
		field = objInf->getField(refSize);
		if(field) oldSize = field->getLong();

		if(pos >= oldSize) return newException("java/lang/IndexOutOfBoundsException", callerFrame);

		for(int i=pos; i<oldSize-1; i++) oldContent[i] = oldContent[i+1];

		if(field) field->setLong(oldSize-1);

		callerFrame->push(me);
		return 0L;
	}
	else
		return newException("java/lang/NullPointerException", callerFrame);
}

/* j_ensureCapacityI
 *
 * Make sure that a minimum capacity is there
 * Does nothing, as this VM is using a slightly
 * different approach for StringBuffer
 */

unsigned long JStringBuffer::j_ensureCapacityI(Frame *callerFrame) {
	/*unsigned long param = */callerFrame->pop();
	/*unsigned long me = */callerFrame->pop();
	return 0L;
}

/* j_getCharsIIACI
 *
 * Get Characters into a char-array
 */

unsigned long JStringBuffer::j_getCharsIIACI(Frame *callerFrame) {
	signed long dstStart = callerFrame->pop();
	unsigned long dstRef   = callerFrame->pop();
	signed long srcEnd   = callerFrame->pop();
	signed long srcStart = callerFrame->pop();
	unsigned long me       = callerFrame->pop();
	ObjectInfo *objInf = globalObjectStack->getObjectInfo(me);
	ObjectInfo *arrInf = globalObjectStack->getObjectInfo(dstRef);
	if(objInf && arrInf) {
		signed long mySize = 0L;
		signed long arrSize = 0L;
		unsigned short *myContent = NULL;
		unsigned short *arrContent = NULL;
		ObjectField *field = objInf->getField(refSize);
		if(field) mySize = field->getLong();
		field = objInf->getField(refContent);
		if(field) myContent = (unsigned short *)field->getGeneric();
		field = arrInf->getField(refSize);
		if(field) arrSize = field->getLong();
		field = arrInf->getField(refContent);
		if(field) arrContent = (unsigned short *)field->getGeneric();

		if((srcStart > srcEnd) || (srcEnd > mySize) || (dstStart >= arrSize) || ((dstStart + srcEnd - srcStart) > arrSize)) return newException("java/lang/IndexOutOfBoundsException", callerFrame);

		if(arrContent && myContent) {
			for(int i=srcStart; i<srcEnd; i++)
				arrContent[dstStart + i - srcStart] = myContent[i];

			return 0L;
		}
		else
			return newException("java/lang/NullPointerException", callerFrame);
	}
	else
		return newException("java/lang/NullPointerException", callerFrame);
}

/* j_insertIZ
 *
 * Insert a Boolean at a given Position
 */

unsigned long JStringBuffer::j_insertIZ(Frame *callerFrame) {
	unsigned long param = callerFrame->pop();
	unsigned long pos = callerFrame->pop();
	unsigned long me = callerFrame->pop();

	// Get a SubString starting at the position
	callerFrame->push(me);
	callerFrame->push(pos);
	unsigned long exc = j_substringI(callerFrame);
	if(exc != 0L) return exc;
	unsigned long strRef = callerFrame->pop();

	// Truncate the remainder that we now have as a String
	callerFrame->push(me);
	callerFrame->push(pos);
	exc = j_setLengthI(callerFrame);
	if(exc != 0L) return exc;

	// Now append the parameter
	callerFrame->push(me);
	callerFrame->push(param);
	exc = j_appendZ(callerFrame);
	if(exc != 0L) return exc;

	// Finally, append remainder String
	callerFrame->push(me);
	callerFrame->push(strRef);
	exc = j_appendL2(callerFrame);
	if(exc != 0L) return exc;

	callerFrame->push(me);
	return 0L;
}

/* j_insertIC
 *
 * Insert a Char at a given Position
 */

unsigned long JStringBuffer::j_insertIC(Frame *callerFrame) {
	unsigned long param = callerFrame->pop();
	unsigned long pos = callerFrame->pop();
	unsigned long me = callerFrame->pop();

	// Get a SubString starting at the position
	callerFrame->push(me);
	callerFrame->push(pos);
	unsigned long exc = j_substringI(callerFrame);
	if(exc != 0L) return exc;
	unsigned long strRef = callerFrame->pop();

	// Truncate the remainder that we now have as a String
	callerFrame->push(me);
	callerFrame->push(pos);
	exc = j_setLengthI(callerFrame);
	if(exc != 0L) return exc;

	// Now append the parameter
	callerFrame->push(me);
	callerFrame->push(param);
	exc = j_appendC(callerFrame);
	if(exc != 0L) return exc;

	// Finally, append remainder String
	callerFrame->push(me);
	callerFrame->push(strRef);
	exc = j_appendL2(callerFrame);
	if(exc != 0L) return exc;

	callerFrame->push(me);
	return 0L;
}

/* j_insertIAC
 *
 * Insert an Array of Chars at a given Position
 */

unsigned long JStringBuffer::j_insertIAC(Frame *callerFrame) {
	unsigned long arrRef = callerFrame->pop();
	unsigned long pos = callerFrame->pop();
	unsigned long me = callerFrame->pop();

	// Get a SubString starting at the position
	callerFrame->push(me);
	callerFrame->push(pos);
	unsigned long exc = j_substringI(callerFrame);
	if(exc != 0L) return exc;
	unsigned long strRef = callerFrame->pop();

	// Truncate the remainder that we now have as a String
	callerFrame->push(me);
	callerFrame->push(pos);
	exc = j_setLengthI(callerFrame);
	if(exc != 0L) return exc;

	// Now append the parameter
	callerFrame->push(me);
	callerFrame->push(arrRef);
	exc = j_appendAC(callerFrame);
	if(exc != 0L) return exc;

	// Finally, append remainder String
	callerFrame->push(me);
	callerFrame->push(strRef);
	exc = j_appendL2(callerFrame);
	if(exc != 0L) return exc;

	callerFrame->push(me);
	return 0L;
}

/* j_insertIACII
 *
 * Insert an Array of Chars at a given Position
 */

unsigned long JStringBuffer::j_insertIACII(Frame *callerFrame) {
	unsigned long length = callerFrame->pop();
	unsigned long offset = callerFrame->pop();
	unsigned long arrRef = callerFrame->pop();
	unsigned long pos = callerFrame->pop();
	unsigned long me = callerFrame->pop();

	// Get a SubString starting at the position
	callerFrame->push(me);
	callerFrame->push(pos);
	unsigned long exc = j_substringI(callerFrame);
	if(exc != 0L) return exc;
	unsigned long strRef = callerFrame->pop();

	// Truncate the remainder that we now have as a String
	callerFrame->push(me);
	callerFrame->push(pos);
	exc = j_setLengthI(callerFrame);
	if(exc != 0L) return exc;

	// Now append the parameter
	callerFrame->push(me);
	callerFrame->push(arrRef);
	callerFrame->push(offset);
	callerFrame->push(length);
	exc = j_appendACII(callerFrame);
	if(exc != 0L) return exc;

	// Finally, append remainder String
	callerFrame->push(me);
	callerFrame->push(strRef);
	exc = j_appendL2(callerFrame);
	if(exc != 0L) return exc;

	callerFrame->push(me);
	return 0L;
}

/* j_insertID
 *
 * Insert a Double at a given Position
 */

unsigned long JStringBuffer::j_insertID(Frame *callerFrame) {
	unsigned long loVal = callerFrame->pop();
	unsigned long hiVal = callerFrame->pop();
	unsigned long pos = callerFrame->pop();
	unsigned long me = callerFrame->pop();

	// Get a SubString starting at the position
	callerFrame->push(me);
	callerFrame->push(pos);
	unsigned long exc = j_substringI(callerFrame);
	if(exc != 0L) return exc;
	unsigned long strRef = callerFrame->pop();

	// Truncate the remainder that we now have as a String
	callerFrame->push(me);
	callerFrame->push(pos);
	exc = j_setLengthI(callerFrame);
	if(exc != 0L) return exc;

	// Now append the parameter
	callerFrame->push(me);
	callerFrame->push(hiVal);
	callerFrame->push(loVal);
	exc = j_appendD(callerFrame);
	if(exc != 0L) return exc;

	// Finally, append remainder String
	callerFrame->push(me);
	callerFrame->push(strRef);
	exc = j_appendL2(callerFrame);
	if(exc != 0L) return exc;

	callerFrame->push(me);
	return 0L;
}

/* j_insertIF
 *
 * Insert a Float at a given Position
 */

unsigned long JStringBuffer::j_insertIF(Frame *callerFrame) {
	unsigned long flVal = callerFrame->pop();
	unsigned long pos = callerFrame->pop();
	unsigned long me = callerFrame->pop();

	// Get a SubString starting at the position
	callerFrame->push(me);
	callerFrame->push(pos);
	unsigned long exc = j_substringI(callerFrame);
	if(exc != 0L) return exc;
	unsigned long strRef = callerFrame->pop();

	// Truncate the remainder that we now have as a String
	callerFrame->push(me);
	callerFrame->push(pos);
	exc = j_setLengthI(callerFrame);
	if(exc != 0L) return exc;

	// Now append the parameter
	callerFrame->push(me);
	callerFrame->push(flVal);
	exc = j_appendF(callerFrame);
	if(exc != 0L) return exc;

	// Finally, append remainder String
	callerFrame->push(me);
	callerFrame->push(strRef);
	exc = j_appendL2(callerFrame);
	if(exc != 0L) return exc;

	callerFrame->push(me);
	return 0L;
}

/* j_insertII
 *
 * Insert an Integer at a given Position
 */

unsigned long JStringBuffer::j_insertII(Frame *callerFrame) {
	unsigned long param = callerFrame->pop();
	unsigned long pos = callerFrame->pop();
	unsigned long me = callerFrame->pop();

	// Get a SubString starting at the position
	callerFrame->push(me);
	callerFrame->push(pos);
	unsigned long exc = j_substringI(callerFrame);
	if(exc != 0L) return exc;
	unsigned long strRef = callerFrame->pop();

	// Truncate the remainder that we now have as a String
	callerFrame->push(me);
	callerFrame->push(pos);
	exc = j_setLengthI(callerFrame);
	if(exc != 0L) return exc;

	// Now append the parameter
	callerFrame->push(me);
	callerFrame->push(param);
	exc = j_appendI(callerFrame);
	if(exc != 0L) return exc;

	// Finally, append remainder String
	callerFrame->push(me);
	callerFrame->push(strRef);
	exc = j_appendL2(callerFrame);
	if(exc != 0L) return exc;

	callerFrame->push(me);
	return 0L;
}

/* j_insertIJ
 *
 * Insert a Long at a given Position
 */

unsigned long JStringBuffer::j_insertIJ(Frame *callerFrame) {
	unsigned long loVal = callerFrame->pop();
	unsigned long hiVal = callerFrame->pop();
	unsigned long pos = callerFrame->pop();
	unsigned long me = callerFrame->pop();

	// Get a SubString starting at the position
	callerFrame->push(me);
	callerFrame->push(pos);
	unsigned long exc = j_substringI(callerFrame);
	if(exc != 0L) return exc;
	unsigned long strRef = callerFrame->pop();

	// Truncate the remainder that we now have as a String
	callerFrame->push(me);
	callerFrame->push(pos);
	exc = j_setLengthI(callerFrame);
	if(exc != 0L) return exc;

	// Now append the parameter
	callerFrame->push(me);
	callerFrame->push(hiVal);
	callerFrame->push(loVal);
	exc = j_appendJ(callerFrame);
	if(exc != 0L) return exc;

	// Finally, append remainder String
	callerFrame->push(me);
	callerFrame->push(strRef);
	exc = j_appendL2(callerFrame);
	if(exc != 0L) return exc;

	callerFrame->push(me);
	return 0L;
}

/* j_insertIL
 *
 * Insert an Object at a given Position
 */

unsigned long JStringBuffer::j_insertIL(Frame *callerFrame) {
	unsigned long objRef = callerFrame->pop();
	unsigned long pos = callerFrame->pop();
	unsigned long me = callerFrame->pop();

	// Get a SubString starting at the position
	callerFrame->push(me);
	callerFrame->push(pos);
	unsigned long exc = j_substringI(callerFrame);
	if(exc != 0L) return exc;
	unsigned long strRef = callerFrame->pop();

	// Truncate the remainder that we now have as a String
	callerFrame->push(me);
	callerFrame->push(pos);
	exc = j_setLengthI(callerFrame);
	if(exc != 0L) return exc;

	// Now append the parameter
	callerFrame->push(me);
	callerFrame->push(objRef);
	exc = j_appendL(callerFrame);
	if(exc != 0L) return exc;

	// Finally, append remainder String
	callerFrame->push(me);
	callerFrame->push(strRef);
	exc = j_appendL2(callerFrame);
	if(exc != 0L) return exc;

	callerFrame->push(me);
	return 0L;
}

/* j_insertIL2
 *
 * Insert a String at a given Position
 */

unsigned long JStringBuffer::j_insertIL2(Frame *callerFrame) {
	unsigned long strRef = callerFrame->pop();
	unsigned long pos = callerFrame->pop();
	unsigned long me = callerFrame->pop();

	// Get a SubString starting at the position
	callerFrame->push(me);
	callerFrame->push(pos);
	unsigned long exc = j_substringI(callerFrame);
	if(exc != 0L) return exc;
	unsigned long strRef2 = callerFrame->pop();

	// Truncate the remainder that we now have as a String
	callerFrame->push(me);
	callerFrame->push(pos);
	exc = j_setLengthI(callerFrame);
	if(exc != 0L) return exc;

	// Now append the parameter
	callerFrame->push(me);
	callerFrame->push(strRef);
	exc = j_appendL2(callerFrame);
	if(exc != 0L) return exc;

	// Finally, append remainder String
	callerFrame->push(me);
	callerFrame->push(strRef2);
	exc = j_appendL2(callerFrame);
	if(exc != 0L) return exc;

	callerFrame->push(me);
	return 0L;
}

/* j_length
 *
 * Returns the current length of the StringBuffer
 */

unsigned long JStringBuffer::j_length(Frame *callerFrame) {
	unsigned long me = callerFrame->pop();
	ObjectInfo *objInf = globalObjectStack->getObjectInfo(me);
	if(objInf) {
		ObjectField *field = objInf->getField(refSize);
		if(field)
			callerFrame->push(field->getLong());
		else
			callerFrame->push(0L);
		return 0L;
	}
	else
		return newException("java/lang/NullPointerException", callerFrame);
}

/* j_replaceIIL
 *
 * Replaces a substring with another String
 */

unsigned long JStringBuffer::j_replaceIIL(Frame *callerFrame) {
	unsigned long strRef = callerFrame->pop();
	unsigned long pEnd   = callerFrame->pop();
	unsigned long pStart = callerFrame->pop();
	unsigned long me = callerFrame->pop();

	// Get a SubString starting at the position
	callerFrame->push(me);
	callerFrame->push(pEnd);
	unsigned long exc = j_substringI(callerFrame);
	if(exc != 0L) return exc;
	unsigned long strRef2 = callerFrame->pop();

	// Truncate the remainder that we now have as a String
	callerFrame->push(me);
	callerFrame->push(pStart);
	exc = j_setLengthI(callerFrame);
	if(exc != 0L) return exc;

	// Now append the parameter
	callerFrame->push(me);
	callerFrame->push(strRef);
	exc = j_appendL2(callerFrame);
	if(exc != 0L) return exc;

	// Finally, append remainder String
	callerFrame->push(me);
	callerFrame->push(strRef2);
	exc = j_appendL2(callerFrame);
	if(exc != 0L) return exc;

	callerFrame->push(me);
	return 0L;
}

/* j_reverse
 *
 * Reverses the String
 */

unsigned long JStringBuffer::j_reverse(Frame *callerFrame) {
	unsigned long me = callerFrame->pop();
	ObjectInfo *objInf = globalObjectStack->getObjectInfo(me);
	if(objInf) {
		signed long mySize = 0L;
		unsigned short *myContent = NULL;
		ObjectField *field = objInf->getField(refSize);
		if(field) mySize = field->getLong();
		field = objInf->getField(refContent);
		if(field) myContent = (unsigned short *)field->getGeneric();

		for(int i=0; i<((mySize/2)+1); i++) {
			unsigned short help = myContent[i];
			myContent[i] = myContent[mySize-i-1];
			myContent[mySize-i-1] = help;
		}

		callerFrame->push(me);
		return 0L;
	}
	else
		return newException("java/lang/NullPointerException", callerFrame);
}

/* j_setCharAtIC
 *
 * Sets a certain character
 */

unsigned long JStringBuffer::j_setCharAtIC(Frame *callerFrame) {
	unsigned long ch  = callerFrame->pop();
	unsigned long pos = callerFrame->pop();
	unsigned long me  = callerFrame->pop();
	ObjectInfo *objInf = globalObjectStack->getObjectInfo(me);
	if(objInf) {
		unsigned long mySize = 0L;
		unsigned short *myContent = NULL;
		ObjectField *field = objInf->getField(refSize);
		if(field) mySize = field->getLong();
		field = objInf->getField(refContent);
		if(field) myContent = (unsigned short *)field->getGeneric();

		if(pos >= mySize) return newException("java/lang/IndexOutOfBoundsException", callerFrame);
		myContent[pos] = (unsigned short)ch;

		return 0L;
	}
	else
		return newException("java/lang/NullPointerException", callerFrame);
}

/* j_setLengthI
 *
 * Sets a new length ?!?!?!
 */

unsigned long JStringBuffer::j_setLengthI(Frame *callerFrame) {
	signed long len = callerFrame->pop();
	unsigned long me  = callerFrame->pop();
	ObjectInfo *objInf = globalObjectStack->getObjectInfo(me);
	if(objInf) {
		signed long oldSize = 0L;
		unsigned short *oldContent = NULL;
		unsigned short *newContent = NULL;
		ObjectField *field = objInf->getField(refSize);
		if(field) oldSize = field->getLong();

		if(len <= oldSize) {
			if(field) field->setLong(len);
			return 0L;
		}
		else {
			field = objInf->getField(refContent);
			if(field) oldContent = (unsigned short *)field->getGeneric();
			newContent = new unsigned short[len];
			if(!newContent) return newException("java/lang/OutOfMemoryError", callerFrame);
			int i=0;
			if(oldContent) {
				for(i=0; i<oldSize; i++) newContent[i] = oldContent[i];
				for(i=oldSize; i<len; i++) newContent[i] = 0;
			}
			else
				for(i=0; i<len; newContent[i++] = 0);

			if(field) field->setGeneric((char *)newContent);
			if(oldContent)	delete[] oldContent;

			field = objInf->getField(refSize);
			if(field) field->setLong(len);

			return 0L;
		}
	}
	else
		return newException("java/lang/NullPointerException", callerFrame);
}

/* j_substringI
 *
 * Returns a Substring
 */

unsigned long JStringBuffer::j_substringI(Frame *callerFrame) {
	signed long pStart = callerFrame->pop();
	unsigned long me = callerFrame->pop();
	ObjectInfo *objInf = globalObjectStack->getObjectInfo(me);
	JString *strCl = (JString *)globalClassStack->loadClass("java/lang/String");
	if(objInf) {
		signed long mySize = 0L;
		unsigned short *myContent = NULL;
		unsigned short *strContent = NULL;
		ObjectField *field = objInf->getField(refSize);
		if(field) mySize = field->getLong();
		field = objInf->getField(refContent);
		if(field) myContent = (unsigned short *)field->getGeneric();

		if(pStart > mySize) return newException("java/lang/StringIndexOutOfBoundsException", callerFrame);

		unsigned long strRef = strCl->instantiate();
		ObjectInfo *strInf = globalObjectStack->getObjectInfo(strRef);
		if(!strInf) return newException("java/lang/OutOfMemoryError", callerFrame);

		field = strInf->getField(refLength);
		if(field) field->setLong(mySize - pStart);
		strContent = new unsigned short[mySize - pStart];

		for(int i=0; i<mySize-pStart; i++) strContent[i] = myContent[pStart + i];

		field = strInf->getField(refContent);
		if(field) field->setGeneric((char *)strContent);

		callerFrame->push(strRef);
		return 0L;
	}
	else
		return newException("java/lang/NullPointerException", callerFrame);
}

/* j_substringII
 *
 * Returns a Substring
 */

unsigned long JStringBuffer::j_substringII(Frame *callerFrame) {
	signed long pEnd   = callerFrame->pop();
	signed long pStart = callerFrame->pop();
	unsigned long me = callerFrame->pop();
	ObjectInfo *objInf = globalObjectStack->getObjectInfo(me);
	JString *strCl = (JString *)globalClassStack->loadClass("java/lang/String");
	if(objInf) {
		signed long mySize = 0L;
		unsigned short *myContent = NULL;
		unsigned short *strContent = NULL;
		ObjectField *field = objInf->getField(refSize);
		if(field) mySize = field->getLong();
		field = objInf->getField(refContent);
		if(field) myContent = (unsigned short *)field->getGeneric();

		if((pStart > pEnd) || (pEnd > mySize)) return newException("java/lang/StringIndexOutOfBoundsException", callerFrame);

		unsigned long strRef = strCl->instantiate();
		ObjectInfo *strInf = globalObjectStack->getObjectInfo(strRef);
		if(!strInf) return newException("java/lang/OutOfMemoryError", callerFrame);

		field = strInf->getField(refLength);
		if(field) field->setLong(pEnd - pStart);
		strContent = new unsigned short[pEnd - pStart];

		for(int i=0; i<pEnd-pStart; i++) strContent[i] = myContent[pStart + i];

		field = strInf->getField(refContent);
		if(field) field->setGeneric((char *)strContent);

		callerFrame->push(strRef);
		return 0L;
	}
	else
		return newException("java/lang/NullPointerException", callerFrame);
}

/* j_toString
 *
 * Returns the content as String
 */

unsigned long JStringBuffer::j_toString(Frame *callerFrame) {
	callerFrame->push(0L);
	return j_substringI(callerFrame);
}

