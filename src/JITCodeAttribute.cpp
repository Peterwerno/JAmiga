/*
 * File:    JITCodeAttribute.cpp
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
 * This file implements the JAmiga JIT Compiler
 */

#include <string.h>

#include "native/java/lang/VMString.h"
#include "JITCodeAttribute.h"
#include "AmigaSpec.h"
#include "Exceptions.h"
#include "Mnemonics.h"
#include "Java.h"
#include "Stack.h"
#include "StringRepository.h"

/*
 * Check out which processor/platform to do JITting for...
 */

#ifdef __APPLE__
#define JIT_PPC
#undef JIT_INTEL
#endif

#ifdef M68000
#define JIT_M68K
#undef JIT_PPC
#endif
#ifdef M68020
#define JIT_M68K
#undef JIT_PPC
#endif

int compileSuccess = 0;
int compileFailed  = 0;

/*
 * external methods for jitting
 */

// jit_getfield32: return field content 32bit

unsigned long jit_getfield32(unsigned long fieldID, unsigned long classHashRef) {
	ObjectInfo *objInf = globalObjectStack->getObjectInfo(classHashRef);
	if(!objInf) return 0L;
	ObjectField *field = objInf->getField(fieldID);
	if(!field) return 0L;
	return field->getLong();
}

// jit_getfield64_hi: return field content 64bit (higher 32 bit)

unsigned long jit_getfield64_hi(unsigned long fieldID, unsigned long classHashRef) {
	ObjectInfo *objInf = globalObjectStack->getObjectInfo(classHashRef);
	if(!objInf) return 0L;
	ObjectField *field = objInf->getField(fieldID);
	if(!field) return 0L;
	return field->getQWordHi();
}

// jit_getfield64_lo: return field content 64bit (lower 32 bit)

unsigned long jit_getfield64_lo(unsigned long hiVal, unsigned long fieldID, unsigned long classHashRef) {
	ObjectInfo *objInf = globalObjectStack->getObjectInfo(classHashRef);
	if(!objInf) return 0L;
	ObjectField *field = objInf->getField(fieldID);
	if(!field) return 0L;
	return field->getQWordLo();
}

// jit_putfield32: sets a field value

unsigned long jit_putfield32(unsigned long fieldID, unsigned long value, unsigned long classHashRef) {
	ObjectInfo *objInf = globalObjectStack->getObjectInfo(classHashRef);
	if(!objInf) return 0L;
	ObjectField *field = objInf->getField(fieldID);
	if(!field) return 0L;
	field->setLong(value);
	return 0L;
}

// jit_putstatic32: sets a static field value

unsigned long jit_putstatic32(unsigned long fieldID, unsigned long classHashRef, unsigned long value) {
	return jit_putfield32(fieldID, value, classHashRef);
}

// jit_putfield64: put a 64bit field value

unsigned long jit_putfield64(unsigned long fieldID, unsigned long valLo, unsigned long valHi, unsigned long classHashRef) {
	ObjectInfo *objInf = globalObjectStack->getObjectInfo(classHashRef);
	if(!objInf) return 0L;
	ObjectField *field = objInf->getField(fieldID);
	if(!field) return 0L;
	field->setQWord(valHi, valLo);
	return 0L;
}

// jit_putstatic64: put a 64bit static value

unsigned long jit_putstatic64(unsigned long fieldID, unsigned long classHashRef, unsigned long valLo, unsigned long valHi) {
	return jit_putfield64(fieldID, valLo, valHi, classHashRef);
}

// jit_newexception

unsigned long jit_newexception(char *excName) {
	unsigned long threadSig = 0L;
	Java *clRef = globalClassStack->loadClass(excName);
	Frame *myFrame = globalFrameStack->getNewFrame(100, 100, NULL, JAVA_NULL, NULL, 0, &threadSig);
	if(myFrame && clRef) {
		unsigned long retVal = clRef->instantiate();
		myFrame->push(retVal);
		clRef->runMethod("<init>()V", myFrame);
		globalFrameStack->removeFrame(myFrame);
		return retVal;
	}
	return 0L;
}

// jit_arrayload32: load a 32bit valu from an array

int jit_refSize = 0;
int jit_refContent = 0;

unsigned long jit_arrayload32(signed long index, unsigned long arrayRef) {
	ObjectInfo *arrInf = globalObjectStack->getObjectInfo(arrayRef);
	if(!arrInf) return jit_newexception("java/lang/NullPointerException");
	ObjectField *field = arrInf->getField(jit_refSize);
	if(!field) return jit_newexception("java/lang/NullPointerException");
	signed long size = field->getLong();
	if((index < 0) || (index >= size)) return jit_newexception("java/lang/ArrayIndexOutOfBoundsException");
	field = arrInf->getField(jit_refContent);
	if(!field) return jit_newexception("java/lang/NullPointerException");
	unsigned long *content = (unsigned long *)field->getGeneric();

	unsigned long *var = (unsigned long *)&arrayRef;

	*var = content[index];
	return 0L;
}

// jit_arrayload16u: load a 16 bit unsigned value (java-char) from an array

unsigned long jit_arrayload16u(signed long index, unsigned long arrayRef) {
	ObjectInfo *arrInf = globalObjectStack->getObjectInfo(arrayRef);
	if(!arrInf) return jit_newexception("java/lang/NullPointerException");
	ObjectField *field = arrInf->getField(jit_refSize);
	if(!field) return jit_newexception("java/lang/NullPointerException");
	signed long size = field->getLong();
	if((index < 0) || (index >= size)) return jit_newexception("java/lang/ArrayIndexOutOfBoundsException");
	field = arrInf->getField(jit_refContent);
	if(!field) return jit_newexception("java/lang/NullPointerException");
	unsigned short *content = (unsigned short *)field->getGeneric();

	unsigned long *var = (unsigned long *)&arrayRef;

	*var = content[index];
	return 0L;
}

// jit_arrayload16s: load a 16 bit signed value (java short) from an array

unsigned long jit_arrayload16s(signed long index, unsigned long arrayRef) {
	ObjectInfo *arrInf = globalObjectStack->getObjectInfo(arrayRef);
	if(!arrInf) return jit_newexception("java/lang/NullPointerException");
	ObjectField *field = arrInf->getField(jit_refSize);
	if(!field) return jit_newexception("java/lang/NullPointerException");
	signed long size = field->getLong();
	if((index < 0) || (index >= size)) return jit_newexception("java/lang/ArrayIndexOutOfBoundsException");
	field = arrInf->getField(jit_refContent);
	if(!field) return jit_newexception("java/lang/NullPointerException");
	signed short *content = (signed short *)field->getGeneric();

	signed long *var = (signed long *)&arrayRef;

	*var = content[index];
	return 0L;
}

// jit_arrayload8: load an 8 bit value from an array (byte or boolean)

unsigned long jit_arrayload8(signed long index, unsigned long arrayRef) {
	ObjectInfo *arrInf = globalObjectStack->getObjectInfo(arrayRef);
	if(!arrInf) return jit_newexception("java/lang/NullPointerException");
	ObjectField *field = arrInf->getField(jit_refSize);
	if(!field) return jit_newexception("java/lang/NullPointerException");
	signed long size = field->getLong();
	if((index < 0) || (index >= size)) return jit_newexception("java/lang/ArrayIndexOutOfBoundsException");
	field = arrInf->getField(jit_refContent);
	if(!field) return jit_newexception("java/lang/NullPointerException");
	signed char *content = (signed char *)field->getGeneric();

	signed long *var = (signed long *)&arrayRef;

	*var = content[index];
	return 0L;
}

// jit_arrayload64: Load a 64 bit value from an array (double or long)

unsigned long jit_arrayload64(signed long index, unsigned long arrayRef) {
	ObjectInfo *arrInf = globalObjectStack->getObjectInfo(arrayRef);
	if(!arrInf) return jit_newexception("java/lang/NullPointerException");
	ObjectField *field = arrInf->getField(jit_refSize);
	if(!field) return jit_newexception("java/lang/NullPointerException");
	signed long size = field->getLong();
	if((index < 0) || (index >= size)) return jit_newexception("java/lang/ArrayIndexOutOfBoundsException");
	field = arrInf->getField(jit_refContent);
	if(!field) return jit_newexception("java/lang/NullPointerException");
	unsigned long *content = (unsigned long *)field->getGeneric();

	unsigned long *var = (unsigned long *)&arrayRef;
	*var = content[index*2];
	var = (unsigned long *)&index;
	*var = content[(index * 2)+1];
	return 0L;
}

// jit_invokespecial

unsigned long jit_invokespecial(unsigned long hiPart, unsigned long retLo, Frame *callerFrame, unsigned long *paramArray, unsigned long paramCount, unsigned long methodID, unsigned long objectRef, Java *clsHdl, Java *currentClass) {
	ObjectInfo *objInf = globalObjectStack->getObjectInfo(objectRef);
	if(!objInf) return jit_newexception("java/lang/NullPointerException");

	// Copy parameters:
	for(int i=paramCount; i>=0; i--)
		callerFrame->push(paramArray[i]);

	// Check special condition:
	unsigned long retVal = 0L;
	if(currentClass->isSuper() &&
	   (globalStringRepository->getEntry(methodID)->getCString()[0] != '<') &&
	   currentClass->isSuperClass(clsHdl->getClassName())) {
		// This is the case where CLSHDL should be taken

		Java *superClass = globalClassStack->loadClass(currentClass->getSuperClass());
		if(superClass)
			retVal = superClass->runMethod(methodID, callerFrame);
		else
			retVal = clsHdl->runMethod(methodID, callerFrame);

	}
	else {
		retVal = clsHdl->runMethod(methodID, callerFrame);
	}

	unsigned long *val;
	switch(retLo) {
		case 1:
			// return 32 bit:
			val = &retLo;
			*val = callerFrame->pop();
			break;
		case 2:
			// Return 64 bit:
			val = &retLo;
			*val = callerFrame->pop();
			val = &hiPart;
			*val = callerFrame->pop();
			break;
	}
	return retVal;
}

// jit_invokevirtual

unsigned long jit_invokevirtual(unsigned long hiPart, unsigned long retLo, Frame *callerFrame, unsigned long *paramArray, unsigned long paramCount, unsigned long methodID, unsigned long objectRef, Java *clsHdl, Java *currentClass) {
	ObjectInfo *objInf = globalObjectStack->getObjectInfo(objectRef);
	if(!objInf) return jit_newexception("java/lang/NullPointerException");
	Java *objCl = objInf->getClassHandler();

	// Copy parameters:
	for(int i=paramCount; i>=0; i--) {
		callerFrame->push(paramArray[i]);
	}

	// Check special condition:
	unsigned long retVal=objCl->runMethod(methodID, callerFrame);
	unsigned long *val;
	switch(retLo) {
		case 1:
			// return 32 bit:
			val = &retLo;
			*val = callerFrame->pop();
			break;
		case 2:
			// Return 64 bit:
			val = &retLo;
			*val = callerFrame->pop();
			val = &hiPart;
			*val = callerFrame->pop();
			break;
	}
	return retVal;
}

// jit_invokestatic

unsigned  long jit_invokestatic(unsigned long hiPart, unsigned long retLo, Frame *callerFrame, unsigned long *paramArray, unsigned long paramCount, unsigned long methodID, Java *clsHdl) {
	// Copy parameters:
	for(int i=(paramCount-1); i>=0; i--) {
		callerFrame->push(paramArray[i]);
	}

	// Check special condition:
	unsigned long retVal=clsHdl->runMethod(methodID, callerFrame);
	unsigned long *val;
	switch(retLo) {
		case 1:
			// return 32 bit:
			val = &retLo;
			*val = callerFrame->pop();
			break;
		case 2:
			// Return 64 bit:
			val = &retLo;
			*val = callerFrame->pop();
			val = &hiPart;
			*val = callerFrame->pop();
			break;
	}
	return retVal;
}

// jit_new

unsigned long jit_new(unsigned long classRef) {
	Java *clInf = globalClassStack->loadClass(globalStringRepository->getEntry(classRef)->getCString());
	if(!clInf) return jit_newexception("java/lang/NullPointerException");
	unsigned long *val = (unsigned long *)&classRef;
	*val = clInf->instantiate();
	return 0L;
}

// jit_ldcstring

JString *jit_strCl = NULL;

unsigned long jit_ldcstring(char *cstring) {
	unsigned long retVal = jit_strCl->instantiate();
	jit_strCl->initStringFromCString(retVal, cstring);
	unsigned long *val = (unsigned long *)&cstring;
	*val = retVal;
	return 0L;
}

/*
 * Some ext-class methods to be swapped ...
 */

// This one is taken when compile was successful!

unsigned long runCompiled(JITCodeAttribute *code, Frame *methodFrame) {
	return code->runCompiled(methodFrame);
}

// This one is taken when compile was NOT successful

unsigned long runInterpreted(JITCodeAttribute *code, Frame *methodFrame) {
	return code->runInterpreted(methodFrame);
}

// This one is initially taken, then replaces itself on success or failure
// of compile

unsigned long initialRunMethod(JITCodeAttribute *code, Frame *methodFrame) {
	LockObject(code);
	if(code->compile()) {
		compileSuccess++;
		code->setRunMethod(runCompiled);
	}
	else {
		compileFailed++;
		code->setRunMethod(runInterpreted);
	}
	UnLockObject(code);
	return code->run(methodFrame);
}

// Create a new instance of JITCodeAttribute

JITCodeAttribute::JITCodeAttribute(JavaStream *streamLoader, ConstPoolItem **iConstPool, int iConstPoolCount, unsigned long iLength, Java *iParent) : CodeAttribute(streamLoader, iConstPool, iConstPoolCount, iLength, iParent) {
	compileArea = NULL;
	checkerList = NULL;
	myPushStack = NULL;
        jumpTable = NULL;
	codeSize = 0;
	areaSize = 0;
	runMethod = initialRunMethod;
	pusherThreshold = 0;
	pusherPos = 0;

	jit_refSize = globalStringRepository->addString("<size>");
	jit_refContent = globalStringRepository->addString("<content>");
	jit_strCl = (JString *)globalClassStack->loadClass("java/lang/String");

	myPushStack = new struct pusherType[JIT_PUSHER_THRESHOLD];
	if(!myPushStack) {
		errorCode = ERR_OUT_OF_MEMORY;
		return;
	}
	pusherThreshold = JIT_PUSHER_THRESHOLD;
}

// Remove JITCodeAttribute from memory

JITCodeAttribute::~JITCodeAttribute() {
	if(compileArea) FreeMem(compileArea, areaSize);
	if(jumpTable) delete[] jumpTable;
	if(myPushStack) delete[] myPushStack;
	while(checkerList) {
		struct addressChecker *help = checkerList->next;
		delete checkerList;
		checkerList = help;
	}
}

// addPusher: adds a new "pusher" information

void JITCodeAttribute::addPusher(int type, unsigned long value, unsigned long jitOffset) {
	if(pusherPos < pusherThreshold) {
		myPushStack[pusherPos].type = type;
		myPushStack[pusherPos].value = value;
		myPushStack[pusherPos].jitOffset = jitOffset;
		pusherPos++;
	}
	else
		removePushers();	// Don't go overboard with optimisation!!!!
}

// removePushers: removes ALL pushers from the list (e.g. when jump-destination etc.

void JITCodeAttribute::removePushers() {
	pusherPos = 0;
}

// howManyPushers: returns the number of pushers on the stack

int JITCodeAttribute::howManyPushers() {
	return pusherPos;
}

// getPusher: returns the top-stack pusher info

struct pusherType *JITCodeAttribute::getPusher() {
	if(pusherPos > 0) return &myPushStack[--pusherPos];
	return NULL;
}

// addAddressChecker: adds an address checker (for forward jumps)

void JITCodeAttribute::addAddressChecker(unsigned long pc, unsigned long jitPos) {
	LockObject(this);
	struct addressChecker *newCheck = new struct addressChecker;
	if(!newCheck) {
		errorCode = ERR_OUT_OF_MEMORY;
		return;
	}
	newCheck->pc = pc;
	newCheck->jitPos = jitPos;
	newCheck->next = checkerList;

	checkerList = newCheck;
	UnLockObject(this);
}

// makeJumpTable: This method scans the code for jumps and records them
// in a table. All jump DESTINATIONS have to clear pusher-cache

void JITCodeAttribute::makeJumpTable() {
	unsigned long pos = 0L;
	signed long addrRel = 0L;
	int wide = 0;

	jumpTable = new unsigned long[codeLength];
	if(!jumpTable) return;
	for(unsigned long i=0; i<codeLength; jumpTable[i++]=0L);

	while(pos < codeLength) {
		switch(code[pos]) {
			case 0x99:	// ifeq
			case 0x9A:	// ifne
			case 0x9B:	// iflt
			case 0x9C:	// ifge
			case 0x9D:	// ifgt
			case 0x9E:	// ifle
			case 0x9F:	// if_icmpeq
			case 0xA0:	// if_icmpne
			case 0xA1:	// if_icmplt
			case 0xA2:	// if_icmpge
			case 0xA3:	// if_icmpgt
			case 0xA4:	// if_icmple
			case 0xA5:	// if_acmpeq
			case 0xA6:	// if_acmpne
			case 0xA7:	// goto
			case 0xA8:	// jsr
			case 0xC6:	// ifnull
			case 0xC7:	// ifnonnull
				// all these commands will have a 2-byte tail
				addrRel = (signed long)((signed short)((((unsigned long)code[pos+1])<<8) + ((unsigned long)code[pos+2])));
				jumpTable[pos+addrRel] = 1L;
				pos+=3;
				break;

			case 0xC8:	// goto_w
			case 0xC9:	// jsr_w
				// These commands have a 4-byte tail
				addrRel = *((signed long *)&code[pos+1]);
				jumpTable[pos+addrRel] = 1L;
				pos+=5;
				break;

			case 0xC4:	// wide
				wide = 1;
				pos++;
				break;

			case 0xAA:	// tableswitch
			case 0xAB:	// lookupswitch
				delete[] jumpTable;
				jumpTable = NULL;
				return;
				// COME BACK !!!!

			default:
				if(wide) {
					wide = 0;
					pos+=(mnemonicSize[code[pos]]-1)*2 + 1;
				}
				else
					pos+=mnemonicSize[code[pos]];
				break;
		}
	}
}

// write: write somthing to the compiled method

int JITCodeAttribute::write(unsigned char val1) {
	if(!compileArea) {
		compileArea = (unsigned char *)AllocMem(INITIALJITSIZE, 0L);
		if(!compileArea) return -1;
		areaSize = INITIALJITSIZE;
	}

	if(codeSize >= areaSize) {
		// Increase size
		unsigned char *newArea = (unsigned char *)AllocMem(areaSize + INITIALJITSIZE, 0L);
		if(!newArea) return -1;
		for(int i=0; i<codeSize; i++) newArea[i] = compileArea[i];
		unsigned char *helper = compileArea;
		compileArea = newArea;
		FreeMem(helper, areaSize);
		areaSize += INITIALJITSIZE;
	}

	compileArea[codeSize++] = val1;
        return 0;
}

int JITCodeAttribute::write(unsigned char val1, unsigned char val2) {
	int retVal = write(val1);
	retVal |= write(val2);
	return retVal;
}

int JITCodeAttribute::write(unsigned char val1, unsigned char val2, unsigned char val3) {
	int retVal = write(val1);
	retVal |= write(val2);
	retVal |= write(val3);
	return retVal;
}

int JITCodeAttribute::write(unsigned char val1, unsigned char val2, unsigned char val3, unsigned char val4) {
	int retVal = write(val1);
	retVal |= write(val2);
	retVal |= write(val3);
	retVal |= write(val4);
	return retVal;
}

int JITCodeAttribute::write(unsigned char val1, unsigned char val2, unsigned char val3, unsigned char val4, unsigned char val5, unsigned char val6) {
	int retVal = write(val1);
	retVal |= write(val2);
	retVal |= write(val3);
	retVal |= write(val4);
	retVal |= write(val5);
	retVal |= write(val6);
	return retVal;
}

int JITCodeAttribute::write(unsigned char val1, unsigned char val2, unsigned char val3, unsigned char val4, unsigned char val5, unsigned char val6, unsigned char val7, unsigned char val8) {
	int retVal = write(val1);
	retVal |= write(val2);
	retVal |= write(val3);
	retVal |= write(val4);
	retVal |= write(val5);
	retVal |= write(val6);
	retVal |= write(val7);
	retVal |= write(val8);
	return retVal;
}

// compile: turns the java bytecode into 68K code

#ifdef JIT_M68K
int JITCodeAttribute::compile() {
	if(exceptionTableLength > 0) return 0;
	makeJumpTable();
	if(!jumpTable) return 0;

	requireLocals= 3;
	if(requireLocals < maxLocals) requireLocals = maxLocals;

	// Write intro (basically create stack frame and load locals-pointer
	// to A0:
	write(0x48, 0xE7, 0x7F, 0xFE);	// MOVEM D0-A7, -(A7)
	write(0x4E, 0x55, 0x00, 0x00);	// LINK.W A5, 0x0000
	write(0x20, 0x6D, 0x00, 0x40);	// MOVE.L 64(A5), A0

	unsigned long pc = 0;
	int wide = 0;
	unsigned long addr, addr2;

/*	if((codeLength == 123)) {
		Forbid();
		printf("In jitFunc() !!!\n");
		Permit();
		disassembleCode();
		Delay(400);
		return 0;
	}*/

	while(pc < codeLength) {
#ifdef JDEBUG
		if(debug) {
			Forbid();
			printf("PC: %ld, op: %s\n", (int)pc, mnemonics[code[pc]]);
			Permit();
		}
#endif
		if(jumpTable[pc] != 0) removePushers();
		jumpTable[pc] = codeSize;

		// Check Address-checker-list:
		struct addressChecker *myCheck = checkerList;
		if(myCheck) {
			while(myCheck->next) {
				if(pc == myCheck->next->pc) {
					addr = codeSize - myCheck->next->jitPos;
#ifdef M68020
					compileArea[myCheck->next->jitPos]   = ((addr & 0xFF000000L) >> 24);
					compileArea[myCheck->next->jitPos+1] = ((addr & 0x00FF0000L) >> 16);
					compileArea[myCheck->next->jitPos+2] = ((addr & 0x0000FF00L) >>  8);
					compileArea[myCheck->next->jitPos+3] = ((addr & 0x000000FFL));
#else
					if(addr < 32767L) {
						compileArea[myCheck->next->jitPos]   = ((addr & 0x0000FF00L) >> 8);
						compileArea[myCheck->next->jitPos+1] = ((addr & 0x000000FFL));
					}
					else
						return 0;	// COME BACK !!!!
#endif

					struct addressChecker *help = myCheck->next->next;
					delete myCheck->next;
					myCheck->next = help;
				}
				else {
					myCheck = myCheck->next;
				}
			}

			if(checkerList) {
				if(pc == checkerList->pc) {
					addr = codeSize - checkerList->jitPos;
#ifdef M68020
					compileArea[checkerList->jitPos]   = ((addr & 0xFF000000L) >> 24);
					compileArea[checkerList->jitPos+1] = ((addr & 0x00FF0000L) >> 16);
					compileArea[checkerList->jitPos+2] = ((addr & 0x0000FF00L) >>  8);
					compileArea[checkerList->jitPos+3] = ((addr & 0x000000FFL));
#else
					if(addr < 32767L) {
						compileArea[checkerList->jitPos]   = ((addr & 0x0000FF00L) >> 8);
						compileArea[checkerList->jitPos+1] = ((addr & 0x000000FFL));
					}
					else
						return 0;	// COME BACK !!!!
#endif

					struct addressChecker *help = checkerList->next;
					delete checkerList;
					checkerList = help;
				}
			}
		}

		if(wide) wide--;

		switch(code[pc]) {
			case 0x00:	// nop
				pc++;
				break;
			case 0x01:	// aconst_null
				addPusher(PUSHER_TYPE_CONST, JAVA_NULL, codeSize);
				// MOVE.L #JAVA_NULL, -(A7)
				write(0x2F, 0x3C, (JAVA_NULL & 0xFF000000L) >> 24, (JAVA_NULL & 0x00FF0000L) >> 16, (JAVA_NULL & 0x0000FF00L) >> 8, (JAVA_NULL & 0x000000FFL));
				pc++;
				break;
			case 0x02:	// iconst_m1
				addPusher(PUSHER_TYPE_CONST, -1L, codeSize);
				write(0x70, 0xFF);	// MOVEQ #-1, D0
				write(0x2F, 0x00);	// MOVE.L D0, -(A7)
				pc++;
				break;
			case 0x03:	// iconst_0
				addPusher(PUSHER_TYPE_CONST, 0L, codeSize);
				write(0x70, 0x00);	// MOVEQ #0, D0
				write(0x2F, 0x00);	// MOVE-L D0, -(A7)
				pc++;
				break;
			case 0x04:	// iconst_1
				addPusher(PUSHER_TYPE_CONST, 1L, codeSize);
				write(0x70, 0x01);	// MOVEQ #1, D0
				write(0x2F, 0x00);	// MOVE-L D0, -(A7)
				pc++;
				break;
			case 0x05:	// iconst_2
				addPusher(PUSHER_TYPE_CONST, 2L, codeSize);
				write(0x70, 0x02);	// MOVEQ #2, D0
				write(0x2F, 0x00);	// MOVE-L D0, -(A7)
				pc++;
				break;
			case 0x06:	// iconst_3
				addPusher(PUSHER_TYPE_CONST, 3L, codeSize);
				write(0x70, 0x03);	// MOVEQ #3, D0
				write(0x2F, 0x00);	// MOVE-L D0, -(A7)
				pc++;
				break;
			case 0x07:	// iconst_4
				addPusher(PUSHER_TYPE_CONST, 4L, codeSize);
				write(0x70, 0x04);	// MOVEQ #0, D0
				write(0x2F, 0x00);	// MOVE-L D0, -(A7)
				pc++;
				break;
			case 0x08:	// iconst_5
				addPusher(PUSHER_TYPE_CONST, 5L, codeSize);
				write(0x70, 0x05);	// MOVEQ #5, D0
				write(0x2F, 0x00);	// MOVE-L D0, -(A7)
				pc++;
				break;
			case 0x09:	// lconst_0
				addPusher(PUSHER_TYPE_CONST, 0L, codeSize);
				addPusher(PUSHER_TYPE_CONST, 0L, codeSize);
				write(0x70, 0x00);	// MOVEQ #0, D0
				write(0x2F, 0x00);	// MOVE.L D0, -(A7)
				write(0x2F, 0x00);	// MOVE.L D0, -(A7)
				pc++;
				break;
			case 0x0A:	// lconst_1
				addPusher(PUSHER_TYPE_CONST, 0L, codeSize);
				addPusher(PUSHER_TYPE_CONST, 1L, codeSize);
				write(0x70, 0x00);	// MOVEQ #0, D0
				write(0x2F, 0x00);	// MOVE.L D0, -(A7)
				write(0x70, 0x01);	// MOVEQ #1, D0
				write(0x2F, 0x00);	// MOVE.L D0, -(A7)
				pc++;
				break;

			case 0x0B:	// fconst_0
				addPusher(PUSHER_TYPE_CONST, 0L, codeSize);
				write(0x70, 0x00);	// MOVEQ #0, D0
				write(0x2F, 0x00);	// MOVE.L D0, -(A7)
				pc++;
				break;
			case 0x0C:	// fconst_1
				addPusher(PUSHER_TYPE_CONST, 0x3F800000L, codeSize);
				write(0x2F, 0x3C, 0x3F, 0x80, 0x00, 0x00);	// MOVE.L #val, -(A7)
				pc++;
				break;
			case 0x0D:	// fconst_2
				addPusher(PUSHER_TYPE_CONST, 0x40000000L, codeSize);
				write(0x2F, 0x3C, 0x40, 0x00, 0x00, 0x00);	// MOVE.L #val, -(A7)
				pc++;
				break;
			case 0x0E:	// dconst_0
				addPusher(PUSHER_TYPE_CONST, 0L, codeSize);
				write(0x70, 0x00);	// MOVEQ #0, D0
				write(0x2F, 0x00);	// MOVE.L D0, -(A7)
				addPusher(PUSHER_TYPE_CONST, 0L, codeSize);
				write(0x2F, 0x00);	// MOVE.L DO, -(A7)
				pc++;
				break;
			case 0x0F:	// dconst_1
				addPusher(PUSHER_TYPE_CONST, 0x3FF00000L, codeSize);
				write(0x2F, 0x3C, 0x3F, 0xF0, 0x00, 0x00);	// MOVE.L #val, -(A7)
				addPusher(PUSHER_TYPE_CONST, 0L, codeSize);
				write(0x70, 0x00);	// MOVEQ #0, D0
				write(0x2F, 0x00);	// MOVE.L D0, -(A7)
				pc++;
				break;
			case 0x10:	// bipush
				addPusher(PUSHER_TYPE_CONST, (signed long)((signed char)code[pc+1]), codeSize);
				write(0x70, code[pc+1]);	// MOVEQ #(val), D0
				write(0x2F, 0x00);	// MOVE.L D0, -(A7)
				pc+=2L;
				break;
			case 0x11:	// sipush
				addPusher(PUSHER_TYPE_CONST, (signed long)((signed short)((((unsigned short)code[pc+1]) << 8) + ((unsigned short)code[pc+2]))), codeSize);
				if((code[pc+1] & 0x80) == 0x80)
					write(0x2F, 0x3C, 0xFF, 0xFF, code[pc+1], code[pc+2]);	// MOVE.L #(val), -(A7)
				else
					write(0x2F, 0x3C, 0x00, 0x00, code[pc+1], code[pc+2]);	// MOVE.L #(val), -(A7)
				pc+=3;
				break;
			case 0x12:	// ldc
			case 0x13:	// ldc_w
				if(code[pc] == 0x13)
					addr = (((unsigned long)code[pc+1]) << 8) + ((unsigned long)code[pc+2]);
				else
					addr = ((unsigned long)code[pc+1]);
				if(constPool[addr]->isInteger() || constPool[addr]->isFloat()) {
					// Push 32 bit value
					addr = constPool[addr]->getLong();
					addPusher(PUSHER_TYPE_CONST, addr, codeSize);
					write(0x2F, 0x3C, ((addr & 0xFF000000L) >> 24), ((addr & 0x00FF0000L) >> 16), ((addr & 0x0000FF00L) >> 8), (addr & 0x000000FFL));	// MOVE.L #val, -(A7)
				}
				else if(constPool[addr]->isString()) {
					removePushers();
					addr = constPool[addr]->getWord();
					if(!constPool[addr]->isUtf8()) return 0;
					addr = (unsigned long)constPool[addr]->getCString();

					// Push parameter (str-Ref)
					write(0x2F, 0x3C, ((addr & 0xFF000000L) >> 24), ((addr & 0x00FF0000L) >> 16), ((addr & 0x0000FF00L) >> 8), (addr & 0x000000FFL));	// MOVE.L #val, -(A7)
					// Call method
					addr = (unsigned long)&jit_ldcstring;
					write(0x24, 0x7C, ((addr & 0xFF000000L) >> 24), ((addr & 0x00FF0000L) >> 16), ((addr & 0x0000FF00L) >> 8), (addr & 0x000000FFL));	// MOVEA.L #addr, A2
					write(0x4E, 0x92);	// JSR (A2)

					// Check, if exception thrown.
					write(0x0C, 0x80, 0x00, 0x00, 0x00, 0x00);	// CMPI.L #$0, D0
#ifdef M68020
					write(0x66, 0xFF);
					addAddressChecker(codeLength, codeSize);
					write(0x00, 0x00, 0x00, 0x00);
#else
					write(0x66, 0x00);	// BNE
					addAddressChecker(codeLength, codeSize);
					write(0x00, 0x00);	// .W - offset
#endif
					write(0x20, 0x6D, 0x00, 0x40);	// MOVE.L 64(A5), A0
				}
				else {
					// COMPILE FAILED (ERROR IN CODE)
					return 0;
				}
				if(code[pc] == 0x13) pc++;
				pc+=2L;
				break;
			case 0x14:	// ldc2_w
				addr = (((unsigned long)code[pc+1])<<8) + ((unsigned long)code[pc+2]);
				if(constPool[addr]->isLong() || constPool[addr]->isDouble()) {
					char *helper = (char *)constPool[addr]->getQWord();
					if(!helper) return 0;
					addr2 = ((unsigned long *)helper)[0];
					addPusher(PUSHER_TYPE_CONST, addr2, codeSize);
					write(0x2F, 0x3C, helper[0], helper[1], helper[2], helper[3]);	// MOVE.L #val, -(A7)
					addr2 = ((unsigned long *)helper)[1];
					addPusher(PUSHER_TYPE_CONST, addr2, codeSize);
					write(0x2F, 0x3C, helper[4], helper[5], helper[6], helper[7]);	// MOVE.L #val, -(A7)
				}
				else return 0;
				pc+=3L;
				break;
			case 0x15:	// iload
			case 0x17:	// fload
			case 0x19:	// aload
				if(wide)
					addr = (((unsigned short)code[pc+1])<<8) + ((unsigned short)code[pc+2]);
				else
					addr = ((unsigned short)code[pc+1]);
				addPusher(PUSHER_TYPE_VAR, addr, codeSize);
				if(addr < 16384L)
					write(0x2F, 0x28, (((4*addr) & 0xFF00) >> 8), ((4*addr) & 0x00FF));	// MOVE.L val(A0), -(A7)
				else
					return 0;	// COME BACK !!!! This must be possible with 68K

				pc+=2L+wide;
				break;
			case 0x16:	// lload
			case 0x18:	// dload
				if(wide)
					addr = (((unsigned short)code[pc+1])<<8) + ((unsigned short)code[pc+2]);
				else
					addr = ((unsigned short)code[pc+1]);
				addPusher(PUSHER_TYPE_VAR, addr, codeSize);
				addPusher(PUSHER_TYPE_VAR, addr+1, codeSize);
				if(addr < 16383L) {
					write(0x2F, 0x28, (((4*addr) & 0xFF00) >> 8), ((4*addr) & 0x00FF));	// MOVE.L val(A0), -(A7)
					write(0x2F, 0x28, (((4*addr+4) & 0xFF00) >> 8), ((4*addr+4) & 0x00FF));	// MOVE.L val(A0), -(A7)
				}
				else
					return 0;	// COME BACK !!!! This must be possible with 68K

				pc+=2L+wide;
				break;
			case 0x1A:	// iload_0
			case 0x22:	// fload_0
			case 0x2A:	// aload_0
				addPusher(PUSHER_TYPE_VAR, 0L, codeSize);
				write(0x2F, 0x10);	// MOVE.L (A0), -(A7)
				pc++;
				break;
			case 0x1B:	// iload_1
			case 0x23:	// fload_1
			case 0x2B:	// aload_1
				addPusher(PUSHER_TYPE_VAR, 1L, codeSize);
				write(0x2F, 0x28, 0x00, 0x04);	// MOVE.L 4(A0), -(A7)
				pc++;
				break;
			case 0x1C:	// iload_2
			case 0x24:	// fload_2
			case 0x2C:	// aload_2
				addPusher(PUSHER_TYPE_VAR, 2L, codeSize);
				write(0x2F, 0x28, 0x00, 0x08);	// MOVE.L 8(A0), -(A7)
				pc++;
				break;
			case 0x1D:	// iload_3
			case 0x25:	// fload_3
			case 0x2D:	// aload_3
				addPusher(PUSHER_TYPE_VAR, 3L, codeSize);
				write(0x2F, 0x28, 0x00, 0x0C);	// MOVE.L 12(A0), -(A7)
				pc++;
				break;
			case 0x1E:	// lload_0
			case 0x26:	// dload_0
				addPusher(PUSHER_TYPE_VAR, 0L, codeSize);
				addPusher(PUSHER_TYPE_VAR, 1L, codeSize);
				write(0x2F, 0x10);	// MOVE.L (A0), -(A7)
				write(0x2F, 0x28, 0x00, 0x04);	// MOVE.L 4(A0), -(A7)
				pc++;
				break;
			case 0x1F:	// lload_1
			case 0x27:	// dload_1
				addPusher(PUSHER_TYPE_VAR, 1L, codeSize);
				addPusher(PUSHER_TYPE_VAR, 2L, codeSize);
				write(0x2F, 0x28, 0x00, 0x04);	// MOVE.L 4(A0), -(A7)
				write(0x2F, 0x28, 0x00, 0x08);	// MOVE.L 8(A0), -(A7)
				pc++;
				break;
			case 0x20:	// lload_2
			case 0x28:	// dload_2
				addPusher(PUSHER_TYPE_VAR, 2L, codeSize);
				addPusher(PUSHER_TYPE_VAR, 3L, codeSize);
				write(0x2F, 0x28, 0x00, 0x08);	// MOVE.L 8(A0), -(A7)
				write(0x2F, 0x28, 0x00, 0x0C);	// MOVE.L 12(A0), -(A7)
				pc++;
				break;
			case 0x21:	// lload_3
			case 0x29:	// dload_3
				addPusher(PUSHER_TYPE_VAR, 3L, codeSize);
				addPusher(PUSHER_TYPE_VAR, 4L, codeSize);
				write(0x2F, 0x28, 0x00, 0x0C);	// MOVE.L 12(A0), -(A7)
				write(0x2F, 0x28, 0x00, 0x10);	// MOVE.L 16(A0), -(A7)
				pc++;
				break;
			case 0x2E:	// iaload
			case 0x30:	// faload
			case 0x32:	// aaload
				addr = (unsigned long)&jit_arrayload32;
				write(0x24, 0x7C, ((addr & 0xFF000000L) >> 24), ((addr & 0x00FF0000L) >> 16), ((addr & 0x0000FF00L) >> 8), (addr & 0x000000FFL));	// MOVEA.L #addr, A2
				write(0x4E, 0x92);	// JSR (A2)

				// Check, if exception thrown.
				write(0x0C, 0x80, 0x00, 0x00, 0x00, 0x00);	// CMPI.L #$0, D0
#ifdef M68020
				write(0x66, 0xFF);
				addAddressChecker(codeLength, codeSize);
				write(0x00, 0x00, 0x00, 0x00);
#else
				write(0x66, 0x00);	// BNE
				addAddressChecker(codeLength, codeSize);
				write(0x00, 0x00);	// .W - offset
#endif
				write(0x20, 0x6D, 0x00, 0x40);	// MOVE.L 64(A5), A0
				write(0x58, 0x8F);	// ADDQ.L #4, A7
				pc++;
				break;
			case 0x2F:	// laload
			case 0x31:	// daload
				addr = (unsigned long)&jit_arrayload64;
				write(0x24, 0x7C, ((addr & 0xFF000000L) >> 24), ((addr & 0x00FF0000L) >> 16), ((addr & 0x0000FF00L) >> 8), (addr & 0x000000FFL));	// MOVEA.L #addr, A2
				write(0x4E, 0x92);	// JSR (A2)

				// Check, if exception thrown.
				write(0x0C, 0x80, 0x00, 0x00, 0x00, 0x00);	// CMPI.L #$0, D0
#ifdef M68020
				write(0x66, 0xFF);
				addAddressChecker(codeLength, codeSize);
				write(0x00, 0x00, 0x00, 0x00);
#else
				write(0x66, 0x00);	// BNE
				addAddressChecker(codeLength, codeSize);
				write(0x00, 0x00);	// .W - offset
#endif
				write(0x20, 0x6D, 0x00, 0x40);	// MOVE.L 64(A5), A0
				pc++;
				break;
			case 0x33:	// baload
				addr = (unsigned long)&jit_arrayload8;
				write(0x24, 0x7C, ((addr & 0xFF000000L) >> 24), ((addr & 0x00FF0000L) >> 16), ((addr & 0x0000FF00L) >> 8), (addr & 0x000000FFL));	// MOVEA.L #addr, A2
				write(0x4E, 0x92);	// JSR (A2)

				// Check, if exception thrown.
				write(0x0C, 0x80, 0x00, 0x00, 0x00, 0x00);	// CMPI.L #$0, D0
#ifdef M68020
				write(0x66, 0xFF);
				addAddressChecker(codeLength, codeSize);
				write(0x00, 0x00, 0x00, 0x00);
#else
				write(0x66, 0x00);	// BNE
				addAddressChecker(codeLength, codeSize);
				write(0x00, 0x00);	// .W - offset
#endif
				write(0x20, 0x6D, 0x00, 0x40);	// MOVE.L 64(A5), A0
				write(0x58, 0x8F);	// ADDQ.L #4, A7
				pc++;
				break;
			case 0x34:	// caload
				addr = (unsigned long)&jit_arrayload16u;
				write(0x24, 0x7C, ((addr & 0xFF000000L) >> 24), ((addr & 0x00FF0000L) >> 16), ((addr & 0x0000FF00L) >> 8), (addr & 0x000000FFL));	// MOVEA.L #addr, A2
				write(0x4E, 0x92);	// JSR (A2)

				// Check, if exception thrown.
				write(0x0C, 0x80, 0x00, 0x00, 0x00, 0x00);	// CMPI.L #$0, D0
#ifdef M68020
				write(0x66, 0xFF);
				addAddressChecker(codeLength, codeSize);
				write(0x00, 0x00, 0x00, 0x00);
#else
				write(0x66, 0x00);	// BNE
				addAddressChecker(codeLength, codeSize);
				write(0x00, 0x00);	// .W - offset
#endif
				write(0x20, 0x6D, 0x00, 0x40);	// MOVE.L 64(A5), A0
				write(0x58, 0x8F);	// ADDQ.L #4, A7
				pc++;
				break;
			case 0x35:	// saload
				addr = (unsigned long)&jit_arrayload16s;
				write(0x24, 0x7C, ((addr & 0xFF000000L) >> 24), ((addr & 0x00FF0000L) >> 16), ((addr & 0x0000FF00L) >> 8), (addr & 0x000000FFL));	// MOVEA.L #addr, A2
				write(0x4E, 0x92);	// JSR (A2)

				// Check, if exception thrown.
				write(0x0C, 0x80, 0x00, 0x00, 0x00, 0x00);	// CMPI.L #$0, D0
#ifdef M68020
				write(0x66, 0xFF);
				addAddressChecker(codeLength, codeSize);
				write(0x00, 0x00, 0x00, 0x00);
#else
				write(0x66, 0x00);	// BNE
				addAddressChecker(codeLength, codeSize);
				write(0x00, 0x00);	// .W - offset
#endif
				write(0x20, 0x6D, 0x00, 0x40);	// MOVE.L 64(A5), A0
				write(0x58, 0x8F);	// ADDQ.L #4, A7
				pc++;
				break;
			case 0x36:	// istore
			case 0x38:	// fstore
			case 0x3A:	// astore
				if(wide)
					addr = (((unsigned short)code[pc+1])<<8) + ((unsigned short)code[pc+2]);
				else
					addr = ((unsigned short)code[pc+1]);

				if(howManyPushers() >= 1) {
					struct pusherType *p1 = getPusher();
					removePushers();
					codeSize = p1->jitOffset;
					switch(p1->type) {
						case PUSHER_TYPE_CONST:
							write(0x22, 0x3C, ((p1->value & 0xFF000000L) >> 24), ((p1->value & 0x00FF0000L) >> 16), ((p1->value & 0x0000FF00L) >> 8), (p1->value & 0x000000FFL));	// MOVE.L #$val, D1
							if(addr < 16384)
								write(0x21, 0x41, (((addr*4) & 0xFF00) >> 8), ((addr*4) & 0x00FF));	// MOVE.L D1, val(A0)
							else
								return 0;	// COME BACK !!!!
							break;
						case PUSHER_TYPE_VAR:
							if(p1->value < 16384)
								write(0x22, 0x28, (((p1->value*4) & 0xFF00) >> 8), ((p1->value*4) & 0x00FF));	// MOVE.L 1, val(A0), D1
							else
								return 0;	// COME BACK !!!!
							if(addr < 16384)
								write(0x21, 0x41, (((addr*4) & 0xFF00) >> 8), ((addr*4) & 0x00FF));	// MOVE.L D1, val(A0)
							else
								return 0;	// COME BACK !!!!
							break;
						case PUSHER_TYPE_REG:
							if(addr < 16384)
								write(0x21, 0x40 | (p1->value & 0x07), (((addr*4) & 0xFF00) >> 8), ((addr*4) & 0x00FF));	// MOVE.L Dx, val(A0)
							else
								return 0;	// COME BACK !!!!
							break;
					}
				}
				else {
					removePushers();
					if(addr < 16384)
						write(0x21, 0x5F, (((addr*4) & 0xFF00) >> 8), ((addr*4) & 0x00FF));	// MOVE.L (A7)+, val(A0)
					else
						return 0;	// COME BACK !!!!
				}
				pc+=2L+wide;
				break;
			case 0x37:	// lstore
			case 0x39:	// dstore
				if(wide)
					addr = (((unsigned short)code[pc+1])<<8) + ((unsigned short)code[pc+2]);
				else
					addr = ((unsigned short)code[pc+1]);

				if(howManyPushers() >= 2) {
					pusherType *pt2 = getPusher();
					pusherType *pt1 = getPusher();
					removePushers();
					codeSize = pt1->jitOffset;
					switch(pt1->type) {
						case PUSHER_TYPE_CONST:
							write(0x22, 0x3C, ((pt1->value & 0xFF000000L) >> 24), ((pt1->value & 0x00FF0000L) >> 16), ((pt1->value & 0x0000FF00L) >> 8), (pt1->value & 0x000000FFL));	// MOVE.L #$val, D1
							if(addr < 16384)
								write(0x21, 0x41, (((addr*4) & 0xFF00) >> 8), ((addr*4) & 0x00FF));	// MOVE.L D1, val(A0)
							else
								return 0;	// COME BACK !!!!
							break;
						case PUSHER_TYPE_VAR:
							if(pt1->value < 16384)
								write(0x22, 0x28, (((pt1->value*4) & 0xFF00) >> 8), ((pt1->value*4) & 0x00FF));	// MOVE.L val(A0), D1
							else
								return 0;	// COME BACK !!!!
							if(addr < 16384)
								write(0x21, 0x41, (((addr*4) & 0xFF00) >> 8), ((addr*4) & 0x00FF));	// MOVE.L D1, val(A0)
							else
								return 0;	// COME BACK !!!!
							break;
						case PUSHER_TYPE_REG:
							if(addr < 16384)
								write(0x20, 0x80 | (pt1->value & 0x07), (((addr*4) & 0xFF00) >> 8), ((addr*4) & 0x00FF));	// MOVE.L Dx, val(A0)
							else
								return 0;	// COME BACK !!!!
							break;
					}
					switch(pt2->type) {
						case PUSHER_TYPE_CONST:
							write(0x22, 0x3C, ((pt2->value & 0xFF000000L) >> 24), ((pt2->value & 0x00FF0000L) >> 16), ((pt2->value & 0x0000FF00L) >> 8), (pt2->value & 0x000000FFL));	// MOVE.L #$val, D1
							if(addr < 16383)
								write(0x21, 0x41, ((((addr+1)*4) & 0xFF00) >> 8), (((addr+1)*4) & 0x00FF));	// MOVE.L D1, val(A0)
							else
								return 0;	// COME BACK !!!!
							break;
						case PUSHER_TYPE_VAR:
							if(pt2->value < 16384)
								write(0x22, 0x28, (((pt2->value*4) & 0xFF00) >> 8), ((pt2->value*4) & 0x00FF));	// MOVE.L val(A0), D1
							else
								return 0;	// COME BACK !!!!
							if(addr < 16383)
								write(0x21, 0x41, ((((addr+1)*4) & 0xFF00) >> 8), (((addr+1)*4) & 0x00FF));	// MOVE.L D1, val(A0)
							else
								return 0;	// COME BACK !!!!
							break;
						case PUSHER_TYPE_REG:
							if(addr < 16383)
								write(0x20, 0x80 | (pt2->value & 0x07), ((((addr+1)*4) & 0xFF00) >> 8), (((addr+1)*4) & 0x00FF));	// MOVE.L Dx, val(A0)
							else
								return 0;	// COME BACK !!!!
							break;
					}
				}
				else {
					removePushers();
					if(addr < 16383) {
						write(0x21, 0x5F, ((((addr+1)*4) & 0xFF00) >> 8), (((addr+1)*4) & 0x00FF));	// MOVE.L (A7)+, val+4(A0)
						write(0x21, 0x5F, (((addr*4) & 0xFF00) >> 8), ((addr*4) & 0x00FF));	// MOVE.L (A7)+, val(A0)
					}
					else
						return 0;	// COME BACK !!!!
				}
				pc+=2L+wide;
				break;
			case 0x3B:	// istore_0
			case 0x43:	// fstore_0
			case 0x4B:	// astore_0
				if(howManyPushers() >= 1) {
					struct pusherType *p1 = getPusher();
					removePushers();
					codeSize = p1->jitOffset;
					switch(p1->type) {
						case PUSHER_TYPE_CONST:
							write(0x20, 0xBC, ((p1->value & 0xFF000000L) >> 24), ((p1->value & 0x00FF0000L) >> 16), ((p1->value & 0x0000FF00L) >> 8), (p1->value & 0x000000FFL));	// MOVE.L #$val, (A0)
							break;
						case PUSHER_TYPE_VAR:
							if(p1->value < 16384)
								write(0x20, 0xA8, (((p1->value*4) & 0xFF00) >> 8), ((p1->value*4) & 0x00FF));	// MOVE.L val(A0), (A0)
							else
								return 0;	// COME BACK !!!!
							break;
						case PUSHER_TYPE_REG:
							write(0x20, 0x80 | (p1->value & 0x07));	// MOVE.L Dx, (A0)
							break;
					}
				}
				else {
					removePushers();
					write(0x20, 0x9F);	// MOVE.L (A7)+, (A0)
				}
				pc++;
				break;
			case 0x3C:	// istore_1
			case 0x44:	// fstore_1
			case 0x4C:	// astore_1
				if(howManyPushers() >= 1) {
					struct pusherType *p1 = getPusher();
					removePushers();
					codeSize = p1->jitOffset;
					switch(p1->type) {
						case PUSHER_TYPE_CONST:
							write(0x22, 0x3C, ((p1->value & 0xFF000000L) >> 24), ((p1->value & 0x00FF0000L) >> 16), ((p1->value & 0x0000FF00L) >> 8), (p1->value & 0x000000FFL));	// MOVE.L #$val, D1
							write(0x21, 0x41, 0x00, 0x04);	// MOVE.L D1, 4(A0)
							break;
						case PUSHER_TYPE_VAR:
							if(p1->value < 16384)
								write(0x22, 0x28, (((p1->value*4) & 0xFF00) >> 8), ((p1->value*4) & 0x00FF));	// MOVE.L val(A0), D1
							else
								return 0;	// COME BACK !!!!
							write(0x21, 0x41, 0x00, 0x04);	// MOVE.L D1, 4(A0)
							break;
						case PUSHER_TYPE_REG:
							write(0x21, 0x40 | (p1->value & 0x07), 0x00, 0x04);	// MOVE.L Dx, 4(A0)
							break;
					}
				}
				else {
					removePushers();
					write(0x21, 0x5F, 0x00, 0x04);	// MOVE.L (A7)+, 4(A0)
				}
				pc++;
				break;
			case 0x3D:	// istore_2
			case 0x45:	// fstore_2
			case 0x4D:	// astore_2
				if(howManyPushers() >= 1) {
					struct pusherType *p1 = getPusher();
					removePushers();
					codeSize = p1->jitOffset;
					switch(p1->type) {
						case PUSHER_TYPE_CONST:
							write(0x22, 0x3C, ((p1->value & 0xFF000000L) >> 24), ((p1->value & 0x00FF0000L) >> 16), ((p1->value & 0x0000FF00L) >> 8), (p1->value & 0x000000FFL));	// MOVE.L #$val, D1
							write(0x21, 0x41, 0x00, 0x08);	// MOVE.L D1, 8(A0)
							break;
						case PUSHER_TYPE_VAR:
							if(p1->value < 16384)
								write(0x22, 0x28, (((p1->value*4) & 0xFF00) >> 8), ((p1->value*4) & 0x00FF));	// MOVE.L val(A0), D1
							else
								return 0;	// COME BACK !!!!
							write(0x21, 0x41, 0x00, 0x08);	// MOVE.L D1, 8(A0)
							break;
						case PUSHER_TYPE_REG:
							write(0x21, 0x40 | (p1->value & 0x07), 0x00, 0x08);	// MOVE.L Dx, 8(A0)
							break;
					}
				}
				else {
					removePushers();
					write(0x21, 0x5F, 0x00, 0x08);	// MOVE.L (A7)+, 4(A0)
				}
				pc++;
				break;
			case 0x3E:	// istore_3
			case 0x46:	// fstore_3
			case 0x4E:	// astore_3
				if(howManyPushers() >= 1) {
					struct pusherType *p1 = getPusher();
					removePushers();
					codeSize = p1->jitOffset;
					switch(p1->type) {
						case PUSHER_TYPE_CONST:
							write(0x22, 0x3C, ((p1->value & 0xFF000000L) >> 24), ((p1->value & 0x00FF0000L) >> 16), ((p1->value & 0x0000FF00L) >> 8), (p1->value & 0x000000FFL));	// MOVE.L #$val, D1
							write(0x21, 0x41, 0x00, 0x0C);	// MOVE.L D1, 12(A0)
							break;
						case PUSHER_TYPE_VAR:
							if(p1->value < 16384)
								write(0x22, 0x28, (((p1->value*4) & 0xFF00) >> 8), ((p1->value*4) & 0x00FF));	// MOVE.L val(A0), D1
							else
								return 0;	// COME BACK !!!!
							write(0x21, 0x41, 0x00, 0x0C);	// MOVE.L D1, 12(A0)
							break;
						case PUSHER_TYPE_REG:
							write(0x21, 0x40 | (p1->value & 0x07), 0x00, 0x0C);	// MOVE.L Dx, 12(A0)
							break;
					}
				}
				else {
					removePushers();
					write(0x21, 0x5F, 0x00, 0x0C);	// MOVE.L (A7)+, 12(A0)
				}
				pc++;
				break;
			case 0x3F:	// lstore_0
			case 0x47:	// dstore_0
				removePushers();
				write(0x21, 0x5F, 0x00, 0x04);	// MOVE.L (A7)+, 4(A0)
				write(0x20, 0x9F);					// MOVE.L (A7)+, (A0)
				pc++;
				break;
			case 0x40:	// lstore_1
			case 0x48:	// dstore_1
				removePushers();
				write(0x21, 0x5F, 0x00, 0x08);	// MOVE.L (A7)+, 8(A0)
				write(0x21, 0x5F, 0x00, 0x04);	// MOVE.L (A7)+, 4(A0)
				pc++;
				break;
			case 0x41:	// lstore_2
			case 0x49:	// dstore_2
				removePushers();
				write(0x21, 0x5F, 0x00, 0x0C);	// MOVE.L (A7)+, 12(A0)
				write(0x21, 0x5F, 0x00, 0x08);	// MOVE.L (A7)+, 8(A0)
				pc++;
				break;
			case 0x42:	// lstore_3
			case 0x4A:	// dstore_3
				removePushers();
				write(0x21, 0x5F, 0x00, 0x10);	// MOVE.L (A7)+, 16(A0)
				write(0x21, 0x5F, 0x00, 0x0C);	// MOVE.L (A7)+, 12(A0)
				pc++;
				break;
/*			case 0x4F:	// iastore
			case 0x51:	// fastore
			case 0x53:	// aastore
			case 0x54:	// bastore
			case 0x55:	// castore
			case 0x56:	// sastore
			*/

/*			case 0x50:	// lastore
			case 0x52:	// dastore
			*/

			case 0x57:	// pop
				removePushers();
				write(0x58, 0x4F);	// ADDQ.W #4, A7
				pc++;
				break;
			case 0x58:	// pop2
				removePushers();
				write(0x58, 0x4F);	// ADDQ.W #4, A7
				write(0x58, 0x4F);	// ADDQ.W #4, A7
				pc++;
				break;
			case 0x59:	// dup
				removePushers();
				write(0x2F, 0x17);	// MOVE.L (A7), -(A7)
				pc++;
				break;
			case 0x5A:	// dup_x1
				removePushers();
				write(0x20, 0x1F);	// MOVE.L (A7)+, D0
				write(0x22, 0x1F);	// MOVE.L (A7)+, D1
				write(0x2F, 0x00);	// MOVE.L D0, -(A7)
				write(0x2F, 0x01);	// MOVE.L D1, -(A7)
				write(0x2F, 0x00);	// MOVE.L D0, -(A7)
				pc++;
				break;
			case 0x5B:	// dup_x2
				removePushers();
				write(0x20, 0x1F);	// MOVE.L (A7)+, D0
				write(0x22, 0x1F);	// MOVE.L (A7)+, D1
				write(0x24, 0x1F);	// MOVE.L (A7)+, D2
				write(0x2F, 0x00);	// MOVE.L D0, -(A7)
				write(0x2F, 0x02);	// MOVE.L D2, -(A7)
				write(0x2F, 0x01);	// MOVE.L D1, -(A7)
				write(0x2F, 0x00);	// MOVE.L D0, -(A7)
				pc++;
				break;
			case 0x5C:	// dup2
				removePushers();
				write(0x20, 0x1F);	// MOVE.L (A7)+, D0
				write(0x22, 0x1F);	// MOVE.L (A7)+, D1
				write(0x2F, 0x01);	// MOVE.L D1, -(A7)
				write(0x2F, 0x00);	// MOVE.L D0, -(A7)
				write(0x2F, 0x01);	// MOVE.L D1, -(A7)
				write(0x3F, 0x00);	// MOVE.L D0, -(A7)
				pc++;
				break;
			case 0x5D:	// dup2_x1
				removePushers();
				write(0x20, 0x1F);    // MOVE.L (A7)+, D0
				write(0x22, 0x1F);    // MOVE.L (A7)+, D1
				write(0x24, 0x1F);    // MOVE.L (A7)+, D2
				write(0x2F, 0x01);    // MOVE.L D1, -(A7)
				write(0x2F, 0x00);    // MOVE.L D0, -(A7)
				write(0x2F, 0x02);    // MOVE.L D2, -(A7)
				write(0x2F, 0x01);    // MOVE.L D1, -(A7)
				write(0x2F, 0x00);    // MOVE.L D0, -(A7)
				pc++;
				break;
			case 0x5E:	// dup2_x2
				removePushers();
				write(0x20, 0x1F);    // MOVE.L (A7)+, D0
				write(0x22, 0x1F);    // MOVE.L (A7)+, D1
				write(0x24, 0x1F);    // MOVE.L (A7)+, D2
				write(0x26, 0x1F);    // MOVE.L (A7)+, D3
				write(0x2F, 0x01);    // MOVE.L D1, -(A7)
				write(0x2F, 0x00);    // MOVE.L D0, -(A7)
				write(0x2F, 0x03);    // MOVE.L D3, -(A7)
				write(0x2F, 0x02);    // MOVE.L D2, -(A7)
				write(0x2F, 0x01);    // MOVE.L D1, -(A7)
				write(0x2F, 0x00);    // MOVE.L D0, -(A7)
				pc++;
				break;
			case 0x5F:	// swap
				removePushers();
				write(0x20, 0x1F);	// MOVE.L (A7)+, D0
				write(0x22, 0x1F);	// MOVE.L (A7)+, D1
				write(0x2F, 0x00);	// MOVE.L D0, -(A7)
				write(0x2F, 0x01);	// MOVE.L D1, -(A7)
				pc++;
				break;
			case 0x60:	// iadd
				if(howManyPushers() >= 2) {
					struct pusherType *p1 = getPusher();
					struct pusherType *p2 = getPusher();
					removePushers();
					codeSize = p2->jitOffset;
					// put p1 in D1
					switch(p1->type) {
						case PUSHER_TYPE_CONST:
							write(0x22, 0x3C, ((p1->value & 0xFF000000L) >> 24), ((p1->value & 0x00FF0000L) >> 16), ((p1->value & 0x0000FF00L) >> 8), (p1->value & 0x000000FFL));	// MOVE.L #$p1->value, D1
							break;
						case PUSHER_TYPE_VAR:
							if(p1->value < 16384)
								write(0x22, 0x28, (((p1->value*4) & 0xFF00) >> 8), ((p1->value*4) & 0x00FF));	// MOVE.L val*4(A0), D1
							else
								return 0;	// COME BACK !!!!
							break;
						case PUSHER_TYPE_REG:
							if(p1->value != 1)
								write(0x22, p1->value & 0x07);	// MOVE.L Dx, D1
							break;
					}
					// put p2 in D2
					switch(p2->type) {
						case PUSHER_TYPE_CONST:
							write(0x24, 0x3C, ((p2->value & 0xFF000000L) >> 24), ((p2->value & 0x00FF0000L) >> 16), ((p2->value & 0x0000FF00L) >> 8), (p2->value & 0x000000FFL));	// MOVE .L #$p2->value, D2
							break;
						case PUSHER_TYPE_VAR:
							if(p2->value < 16384)
								write(0x24, 0x28, (((p2->value * 4) & 0xFF00) >> 8), ((p2->value * 4) & 0x00FF));	// MOVE.L val*4(A0), D2
							else
								return 0;	// COME BACK !!!!
							break;
						case PUSHER_TYPE_REG:
							if(p2->value != 2)
								write(0x24, p2->value & 0x07);	// MOVE.L Dx, D2
							break;
					}

					// Now ADD D2 to D1
					write(0xD2, 0x82);	// ADD.L D2, D1
					addPusher(PUSHER_TYPE_REG, 1L, codeSize);
					write(0x2F, 0x01);	// MOVE.L D1, -(A7)
				}
				else {
					removePushers();
					write(0x20, 0x1F);	// MOVE.L (A7)+, D0
					write(0xD1, 0x97);	// ADD.L D0, (A7)
				}
				pc++;
				break;
			case 0x61:	// ladd
				removePushers();
				write(0x20, 0x1F);	// MOVE.L (A7)+, D0
				write(0x22, 0x1F);	// MOVE.L (A7)+, D1
				write(0x24, 0x2F, 0x00, 0x04);	// MOVE.L 4(A7), D2
				write(0xD1, 0x97);	// ADD.L D0,(A7)
				write(0xD5, 0x81);	// ADDX.L D1, D2
				write(0x2F, 0x42, 0x00, 0x04);	// MOVE.L D2, 4(A7)
				pc++;
				break;
//			case 0x62:	// fadd	COME BACK !!!!
//			case 0x63:	// dadd	COME BACK !!!!
			case 0x64:	// isub
				if(howManyPushers() >= 2) {
					struct pusherType *p2 = getPusher();
					struct pusherType *p1 = getPusher();
					removePushers();
					codeSize = p1->jitOffset;
					// put p1 in D1
					switch(p1->type) {
						case PUSHER_TYPE_CONST:
							write(0x22, 0x3C, ((p1->value & 0xFF000000L) >> 24), ((p1->value & 0x00FF0000L) >> 16), ((p1->value & 0x0000FF00L) >> 8), (p1->value & 0x000000FFL));	// MOVE.L #$p1->value, D1
							break;
						case PUSHER_TYPE_VAR:
							if(p1->value < 16384)
								write(0x22, 0x28, (((p1->value*4) & 0xFF00) >> 8), ((p1->value*4) & 0x00FF));	// MOVE.L val*4(A0), D1
							else
								return 0;	// COME BACK !!!!
							break;
						case PUSHER_TYPE_REG:
							if(p1->value != 1)
								write(0x22, p1->value & 0x07);	// MOVE.L Dx, D1
							break;
					}
					// put p2 in D2
					switch(p2->type) {
						case PUSHER_TYPE_CONST:
							write(0x24, 0x3C, ((p2->value & 0xFF000000L) >> 24), ((p2->value & 0x00FF0000L) >> 16), ((p2->value & 0x0000FF00L) >> 8), (p2->value & 0x000000FFL));	// MOVE.L #$p2->value, D2
							break;
						case PUSHER_TYPE_VAR:
							if(p2->value < 16384)
								write(0x24, 0x28, (((p2->value*4) & 0xFF00) >> 8), ((p2->value * 4) & 0x00FF));	// MOVE.L val*4(A0), D2
							else
								return 0;	// COME BACK !!!!
							break;
						case PUSHER_TYPE_REG:
							if(p2->value != 2)
								write(0x24, p2->value & 0x07);	// MOVE.L Dx, D2
							break;
					}

					// Now sub D2 from D1
					write(0x92, 0x82);	// SUB.L D2, D1
					addPusher(PUSHER_TYPE_REG, 1L, codeSize);
					write(0x2F, 0x01);	// MOVE.L D1, -(A7)
				}
				else {
					removePushers();
					write(0x20, 0x1F);	// MOVE.L (A7)+, D0
					write(0x22, 0x1F);	// MOVE.L (A7)+, D1
					write(0x92, 0x80);	// SUB.L D0, D1
					addPusher(PUSHER_TYPE_REG, 1L, codeSize);
					write(0x2F, 0x01);	// MOVE.L D1, -(A7)
				}
				pc++;
				break;
//			case 0x65:	// lsub	COME BACK !!!!
//			case 0x66:	// fsub	COME BACK !!!!
//			case 0x67:	// dsub	COME BACK !!!!
			case 0x68:	// imul
				removePushers();
				write(0x20, 0x1F);	// MOVE.L (A7)+, D0
				write(0x4C, 0x17, 0x08, 0x00);	// MULS.L (A7), D0
				write(0x2E, 0x80);	// MOVE.L D0, (A7)
				pc++;
				break;
//			case 0x69:	// lmul	COME BACK !!!!
//			case 0x6A:	// fmul	COME BACK !!!!
//			case 0x6B:	// dmul	COME BACK !!!!
			case 0x6C:	// idiv
				removePushers();
				write(0x20, 0x1F);	// 1) MOVE.L (A7)+, D0
				write(0x22, 0x1F);	// 2) MOVE.L (A7)+, D1
				write(0x0C, 0x80, 0x00, 0x00, 0x00, 0x00);	// 3) CMPI.L #$0, D0
//				write(0x67, 0x08);	// 4) BEQ 8
					write(0x67, 0x06);	// COME BACK !!!!
				write(0x4C, 0x40, 0x18, 0x02);	// 5) DIVS.L D0, D1
				write(0x2F, 0x01);	// 6) MOVE.L D1, -(A7)
/*				write(0x60, 0x1C);	// 7) BRA 15 (next op) COME BACK !!!!
				addr = (unsigned long)"java/lang/ArithmeticException";
				write(0x2F, 0x3C, ((addr & 0xFF000000L) >> 24), ((addr & 0x00FF0000L) >> 16), ((addr & 0x0000FF00) >> 8), (addr & 0x000000FFL));	// 8) MOVE.L #addr, -(A7)
				addr = (unsigned long)&jit_exception;
				write(0x24, 0x7C, ((addr & 0xFF000000L) >> 24), ((addr & 0x00FF0000L) >> 16), ((addr & 0x0000FF00) >> 8), (addr & 0x000000FFL));	// 9) MOVEA.L #addr, A2
				write(0x4E, 0x92);	// 10) JSR (A2)
				write(0x20, 0xBC, 0x00, 0x00, 0x00, 0x00);	// 11) MOVE.L #$0, (A0)
				write(0x4E, 0x5D);	// 12) UNLK A5
				write(0x4C, 0xDF, 0x7F, 0xFE);	// 13) MOVEM (A7)+, D0-A7
				write(0x4E, 0x75);	// 14) RTS */
				pc++;
				break;
//			case 0x6D:	// ldiv	COME BACK !!!!
//			case 0x6E:	// fdiv	COME BACK !!!!
//			case 0x6F:	// ddiv	COME BACK !!!!
			case 0x70:	// irem
				removePushers();
				write(0x20, 0x1F);	// 1) MOVE.L (A7)+, D0
				write(0x22, 0x1F);	// 2) MOVE.L (A7)+, D1
				write(0x0C, 0x80, 0x00, 0x00, 0x00, 0x00);	// 3) CMPI.L #$0, D0
//				write(0x67, 0x08);	// 4) BNE 8
					write(0x67, 0x06);	// COME BACK !!!!
				write(0x4C, 0x40, 0x18, 0x02);	// 5) DIVS.L D0, D1 (rem. -> D2)
				write(0x2F, 0x02);	// 6) MOVE.L D2, -(A7)
/*				write(0x60, 0x1C);	// 7) BRA 15 (next op)	COME BACK !!!!
				addr = (unsigned long)"java/lang/ArithmeticException";
				write(0x2F, 0x3C, ((addr & 0xFF000000L) >> 24), ((addr & 0x00FF0000L) >> 16), ((addr & 0x0000FF00L) >> 8), (addr & 0x000000FFL));	// 8) MOVE.L #addr, -(A7)
				addr = (unsigned long)&jit_exception;
				write(0x24, 0x7C, ((addr & 0xFF000000L) >> 24), ((addr & 0x00FF0000L) >> 16), ((addr & 0x0000FF00L) >> 8), (addr & 0x000000FFL));	// 9) MOVEA.L #addr, A2
				write(0x4E, 0x92);	// 10) JSR (A2)
				write(0x20, 0xBC, 0x00, 0x00, 0x00, 0x00);	// 11) MOVE.L #$0,(A0)
				write(0x4E, 0x5D);	// 12) UNLK A5
				write(0x4C, 0xDF, 0x7F, 0xFE);	// 13) MOVEM (A7)+, D1-A7
				write(0x4E, 0x75);	// 14) RTS */
				pc++;
				break;
//			case 0x71:	// lrem	COME BACK !!!!
//			case 0x72:	// frem	COME BACK !!!!
//			case 0x73:	// drem	COME BACK !!!!
			case 0x74:	// ineg
				removePushers();
				write(0x44, 0x97);	// NEG.L (A7);
				break;
			case 0x75:	// lneg
				removePushers();
				write(0x20, 0x1F);	// MOVE.L (A7)+, D0	(LO)
				write(0x22, 0x1F);	// MOVE.L (A7)+, D1	(HI)
				write(0x0A, 0x80, 0xFF, 0xFF, 0xFF, 0xFF);	// EORI.L #-1, D0
				write(0x0A, 0x81, 0xFF, 0xFF, 0xFF, 0xFF);	// EORI.L #-1, D1
				write(0x52, 0x80);	// ADDQ.L #1, D0
				write(0x74, 0x00);	// MOVEQ.L #0, D2
				write(0xD3, 0x82);	// ADDX.L D2, D1
				write(0x2F, 0x01);	// MOVE.L D1, -(A7)	(HI)
				write(0x2F, 0x00);	// MOVE.L D0, -(A7)	(LO)
				pc++;
				break;
//			case 0x76;	// fneg	COME BACK !!!!
//			case 0x77:	// dneg	COME BACK !!!!
			case 0x78:	// ishl
				removePushers();
				write(0x20, 0x1F);	// MOVE.L (A7)+, D0
				write(0x22, 0x1F);	// MOVE.L (A7)+, D1
				write(0x02, 0x80, 0x00, 0x00, 0x00, 0x1F);	// AND $1F, D0
				write(0xE1, 0xB9);	// ROL D0, D1
				write(0x2F, 0x01);	// MOVE.L D1, -(A7)
				pc++;
				break;
//			case 0x79:	// lshl	COME BACK !!!!
//			case 0x7A:	// ishr	COME BACK !!!!
//			case 0x7B:	// lshr	COME BACK !!!!
			case 0x7C:	// iushr
				removePushers();
				write(0x20, 0x1F);	// MOVE.L (A7)+, D0
				write(0x22, 0x1F);	// MOVE.L (A7)+, D1
				write(0x02, 0x80, 0x00, 0x00, 0x00, 0x1F);	// AND $1F, D0
				write(0xE0, 0xB9);	// ROR D0, D1
				write(0x2F, 0x01);	// MOVE.L D1, -(A7)
				pc++;
				break;
//			case 0x7D:	// lushr	COME BACK !!!!
			case 0x7E:	// iand
				removePushers();
				write(0x20, 0x1F);	// MOVE.L (A7)+, D0
				write(0xC1, 0x97);	// AND.L D0, (A7)
				pc++;
				break;
			case 0x7F:	// land
				removePushers();
				write(0x20, 0x1F);	// MOVE.L (A7)+, D0
				write(0x22, 0x1F);	// MOVE.L (A7)+, D1
				write(0xC1, 0x97);	// AND.L D0, (A7)
				write(0xC3, 0xAF, 0x00, 0x04);	// AND.L D1, 4(A7)
				pc++;
				break;
			case 0x80:	// ior
				removePushers();
				write(0x20, 0x1F);	// MOVE.L (A7)+, D0
				write(0x81, 0x97);	// OR.L D0,(A7)
				pc++;
				break;
			case 0x81:	// lor
				removePushers();
				write(0x20, 0x1F);	// MOVE.L (A7)+, D0
				write(0x22, 0x1F);	// MOVE.L (A7)+, D1
				write(0x81, 0x97);	// OR.L D0, (A7)
				write(0x83, 0xAF, 0x00, 0x04);	// OR.L D1, 4(A7)
				pc++;
				break;
			case 0x82:	// ixor
				removePushers();
				write(0x20, 0x1F);	// MOVE.L (A7)+, D0
				write(0xB1, 0x97);	// EOR.L D0, (A7)
				pc++;
				break;
			case 0x83:	// lxor
				removePushers();
				write(0x20, 0x1F);	// MOVE.L (A7)+, D0
				write(0x22, 0x1F);	// MOVE.L (A7)+, D1
				write(0xB1, 0x97);	// EOR.L D0, (A7)
				write(0xB3, 0xAF, 0x00, 0x04);	// EOR.L D1, 4(A7)
				pc++;
				break;
			case 0x84:	// iinc
				if(wide) {
					addr = (((unsigned short)code[pc+1])<<8) + ((unsigned short)code[pc+2]);
					if((code[pc+3] & 0x80) == 0x80)
						write(0x20, 0x3C, 0xFF, 0xFF, code[pc+3], code[pc+4]);	// MOVE.L #(val), D0
					else
						write(0x20, 0x3C, 0x00, 0x00, code[pc+3], code[pc+4]);	// MOVE.L #(val), D0
					if(addr < 16384)
						write(0xD1, 0xA8, (((addr*4) & 0xFF00) >> 8), ((addr*4) & 0x00FF));	// ADD.L D0, val(A0)
					else
						return 0;	// COME BACK !!!!
					pc+=5;
				}
				else {
					addr = ((unsigned short)code[pc+1]);
					if((code[pc+2] & 0x80) == 0x80)
						write(0x20, 0x3C, 0xFF, 0xFF, 0xFF, code[pc+2]);	// MOVE.L #(val), D0
					else
						write(0x20, 0x3C, 0x00, 0x00, 0x00, code[pc+2]);	// MOVE.L #(val), D0
					// addr cannot be larger that 16384 !!!
					write(0xD1, 0xA8, (((addr*4) & 0xFF00) >> 8), ((addr*4) & 0x00FF));	// ADD.L D0, val(A0)
					pc+=3;
				}
				break;
			case 0x85:	// i2l
				removePushers();
				write(0x20, 0x1F);	// 1) MOVE.L (A7)+, D0
				write(0x08, 0x00, 0x00, 0x1F);	// 2) BTST #31, D0
				write(0x67, 0x04);	// 3) BEQ 6
				write(0x72, 0xFF);	// 4) MOVEQ #-1, D1
				write(0x60, 0x02);	// 5) BRA 7
				write(0x72, 0x00);	// 6) MOVEQ #0, D1
				write(0x2F, 0x01);	// 7) MOVE.L D1, -(A7)
				write(0x2F, 0x00);	// 8) MOVE.L D0, -(A7)
				pc++;
				break;
//			case 0x86:	// i2f	COME BACK !!!!
//			case 0x87:	// i2d	COME BACK !!!!
			case 0x88:	// l2i
				removePushers();
				write(0x22, 0x1F);	// MOVE.L (A7)+, D1
				write(0x20, 0x1F);	// MOVE.L (A7)+, D0
				write(0x2F, 0x01);	// MOVE.L D1, -(A7)
				pc++;
				break;
//			case 0x89:	// l2f	COME BACK !!!!
//			case 0x8A:	// l2d	COME BACK !!!!
//			case 0x8B:	// f2i	COME BACK !!!!
//			case 0x8C:	// f2l	COME BACK !!!!
//			case 0x8D:	// f2d	COME BACK !!!!
//			case 0x8E:	// d2i	COME BACK !!!!
//			case 0x8F:	// d2l	COME BACK !!!!
//			case 0x90:	// d2f	COME BACK !!!!
			case 0x91:	// i2b
				removePushers();
				write(0x02, 0x97, 0x00, 0x00, 0x00, 0xFF);	// 1) ANDI.L #$000000ff, (A7)
				write(0x08, 0x17, 0x00, 0x07);	// 2) BTST #7, (A7)
				write(0x67, 0x06);	// 3) BEQ 5 (next op)
				write(0x00, 0x97, 0xFF, 0xFF, 0xFF, 0x00);	// ORI.L #ffffff00, (A7)
				pc++;
				break;
			case 0x92:	// i2c
				removePushers();
				write(0x02, 0x97, 0x00, 0x00, 0xFF, 0xFF);	// ANDI.L #$0000ffff, (A7)
				pc++;
				break;
			case 0x93:	// i2s
				removePushers();
				write(0x02, 0x97, 0x00, 0x00, 0xFF, 0xFF);	// 1) ANDI.L #$0000ffff, (A7)
				write(0x08, 0x17, 0x00, 0x0F);	// 2) BTST #15, (A7)
				write(0x67, 0x06);	// 3) BEQ 5 (next op)
				write(0x00, 0x97, 0xFF, 0xFF, 0x00, 0x00);	// 4) ORI.L #ffff0000, (A7)
				pc++;
				break;
			case 0x94:	// lcmp
				removePushers();
				write(0x20, 0x1F);    // 1) MOVE.L (A7)+, D0    (value 2 LO)
				write(0x22, 0x1F);    // 2) MOVE.L (A7)+, D1    (value 2 HI)
				write(0x24, 0x1F);    // 3) MOVE.L (A7)+, D2    (value 1 LO)
				write(0x26, 0x1F);    // 4) MOVE.L (A7)+, D3    (value 1 HI)
				write(0xB2, 0x83);    // 5) CMP.L D3, D1
				write(0x6D, 0x0E);    // 6) BLT.B 14
				write(0x6E, 0x12);    // 7) BGT.B 17
				write(0xB0, 0x82);    // 8) CMP.L D2, D0
				write(0x6D, 0x08);    // 9) BLT.B 14
				write(0x6E, 0x0C);    //10) BGT.B 17
				write(0x70, 0x00);    //11) MOVEQ #0, D0
				write(0x2F, 0x00);    //12) MOVE.L D0, -(A7)
				write(0x60, 0xA0);    //13) BRA.B 19) (next op)
				write(0x70, 0xFF);    //14) MOVEQ #-1, D0
				write(0x2F, 0x00);    //15) MOVE.L D0, -(A7)
				write(0x60, 0x04);    //16) BRA.B 19) (next op)
				write(0x70, 0x01);    //17) MOVEQ #1, D0
				write(0x2F, 0x00);    //18) MOVE.L D0, -(A7)
				pc++;
				break;
//			case 0x95:	// fcmpl	COME BACK !!!!
//			case 0x96:	// fcmpg COME BACK !!!!
//			case 0x97:	// dcmpl	COME BACK !!!!
//			case 0x98:	// fcmpg	COME BACK !!!!
			case 0x9F:	// if_icmpeq
			case 0xA0:	// if_icmpne
			case 0xA1:	// if_icmplt
			case 0xA2:	// if_icmpge
			case 0xA3:	// if_icmpgt
			case 0xA4:	// if_icmple
			case 0xA5:	// if_acmpeq
			case 0xA6:	// if_acmpne
				if(howManyPushers() >= 2) {
					struct pusherType *p2 = getPusher();
					struct pusherType *p1 = getPusher();
					removePushers();
					codeSize = p1->jitOffset;
					// p2 in D0
					switch(p2->type) {
						case PUSHER_TYPE_CONST:
							write(0x20, 0x3C, ((p2->value & 0xFF000000L) >> 24), ((p2->value & 0x00FF0000L) >> 16), ((p2->value & 0x0000FF00L) >> 8), (p2->value & 0x000000FFL));	// MOVE.L #$val, D0
							break;
						case PUSHER_TYPE_VAR:
							if(p2->value < 16384)
								write(0x20, 0x28, (((p2->value*4) & 0xFF00) >> 8), ((p2->value*4) & 0x00FF));	// MOVE.L val(A0), D0
							else
								return 0;	// COME BACK !!!!
							break;
						case PUSHER_TYPE_REG:
							if(p2->value != 0)
								write(0x20, 0x00 | (p2->value & 0x07));	// MOVE.L Dx, D0
							break;
					}
					// p1 in D2
					switch(p1->type) {
						case PUSHER_TYPE_CONST:
							write(0x24, 0x3C, ((p1->value & 0xFF000000L) >> 24), ((p1->value & 0x00FF0000L) >> 16), ((p1->value & 0x0000FF00L) >> 8) , (p1->value & 0x000000FFL));	// MOVE.L #$val, D2
							break;
						case PUSHER_TYPE_VAR:
							if(p1->value < 16384)
								write(0x24, 0x28, (((p1->value*4) & 0xFF00) >> 8), ((p1->value*4) & 0x00FF));	// MOVE.L val(A0), D2
							else
								return 0;	// COME BACK !!!!
							break;
						case PUSHER_TYPE_REG:
							if(p1->value != 2)
								write(0x24, 0x00 | (p1->value & 0x07));	// MOVE.L Dx, D2
							break;
					}
				}
				else {
					removePushers();
					write(0x20, 0x1F);	// MOVE.L (A7)+, D0
					write(0x24, 0x1F);	// MOVE.L (A7)+, D2
				}
				write(0xB4, 0x80);	// CMP.L D0, D2

			case 0x99:	// ifeq
			case 0x9A:	// ifne
			case 0x9B:	// iflt
			case 0x9C:	// ifge
			case 0x9D:	// ifgt
			case 0x9E:	// ifle
				if(code[pc] < 0x9F) {
					if(howManyPushers() >= 1) {
						pusherType *p1 = getPusher();
						removePushers();
						codeSize = p1->jitOffset;
						switch(p1->type) {
							case PUSHER_TYPE_CONST:
								write(0x20, 0x3C, ((p1->value & 0xFF000000L) >> 24), ((p1->value & 0x00FF0000L) >> 16), ((p1->value & 0x0000FF00L) >> 8), (p1->value & 0x000000FFL));	// MOVE.L #$val, D0
								break;
							case PUSHER_TYPE_VAR:
								if(p1->value < 16384)
									write(0x20, 0x28, (((p1->value*4) & 0xFF00) >> 8), ((p1->value*4) & 0x00FF));	// MOVE.L var(A0), D0
								else
									return 0;	// COME BACK !!!!
								break;
							case PUSHER_TYPE_REG:
								if(p1->value != 0)
									write(0x20, 0x00 | (p1->value & 0x07));	// MOVE.L Dx, D0
								break;
						}
					}
					else {
						removePushers();
						write(0x20, 0x1F);	// MOVE.L (A7)+, D0
					}
					write(0x0C, 0x80, 0x00, 0x00, 0x00, 0x00);	// CMPI.L #$0, D0
				}
				switch(code[pc]) {
					case 0x99:
					case 0xA5:
					case 0x9F:
						write(0x67); break;	// BEQ
					case 0x9A:
					case 0xA6:
					case 0xA0:
						write(0x66); break;	// BNE
					case 0x9B:
					case 0xA1:
						write(0x6D); break;	// BLT
					case 0x9C:
					case 0xA2:
						write(0x6C); break;	// BGE
					case 0x9D:
					case 0xA3:
						write(0x6E); break;	// BGT
					case 0x9E:
					case 0xA4:
						write(0x6F); break;	// BLE
				}
				if((code[pc+1] & 0x80) == 0x80) {
					// JUMP BACK ....
					addr = 0xFFFF0000L + (((unsigned long)code[pc+1]) << 8) + ((unsigned long)code[pc+2]);
					addr = jumpTable[pc + (int)addr];
					if(((codeSize + 1) - (int)addr) < 127L) {
						write((unsigned char)(addr - (unsigned long)(codeSize+1)));	// Bcc.B <offset>
					}
					else if(((codeSize + 1) - (int)addr) < 32766) {
						addr -= ((unsigned long)codeSize+1);
						write(0x00);
						write(((addr & 0xFF00) >> 8), (addr & 0x00FF));	// Bcc.W <offset>
					}
					else {
#ifndef M68020
						return 0;	// COME BACK !!!!
#else
						addr -= ((unsigned long)codeSize+1);
						write(0xFF);
						write(((addr & 0xFF000000L) >> 24), ((addr & 0x00FF0000L) >> 16), ((addr & 0x0000FF00L) >> 8), (addr & 0x000000FFL));	// Bcc.L <offset>
#endif
					}
				}
				else {
					// FORWARD JUMP ...
					// (this is ugly, because its damn hard to optimise. Reserve
					// a LONG Branch (68020) or WORD branch (68000) to be safe)
					addr = pc + (((unsigned long)code[pc+1]) << 8) + ((unsigned long)code[pc+2]);
					addAddressChecker(addr, codeSize+1);
#ifdef M68020
					write(0xFF);
					write(0x00, 0x00, 0x00, 0x00);	// Bcc.L <offset);
#else
					write(0x00, 0x00, 0x00);	// Bcc.W <offset>
#endif
				}
				pc+=3;
				break;
			case 0xA7:	// goto
				removePushers();
				if((code[pc+1] & 0x80) == 0x80) {
					// JUMP BACK ...
					addr = 0xFFFF0000L + (((unsigned long)code[pc+1]) << 8) + ((unsigned long)code[pc+2]);
					addr = jumpTable[pc + (int)addr];
					if(((codeSize + 2) - (int)addr) < 127L) {
						write(0x60, (unsigned char)(addr -(unsigned long)(codeSize+2)));	// BRA.B <offset>
					}
					else if(((codeSize+2) - (int)addr) < 32766L) {
						addr -= ((unsigned long)codeSize+2);
						write(0x60, 0x00, ((addr & 0xFF00) >> 8), (addr & 0x00FF));	// BRA.W <offset>
					}
					else {
#ifndef M68020
						return 0;	// COME BACK !!!!
#else
						addr -= ((unsigned long)codeSize+2);
						write(0x60, 0xFF, ((addr & 0xFF000000L) >> 24), ((addr & 0x00FF0000L) >> 16), ((addr & 0x0000FF00L) >> 8), (addr & 0x000000FFL));	// BRA.L <offset>
#endif
					}
				}
				else {
					// FORWARD JUMP
					// ugly, because (see above)
					addr = pc + (((unsigned long)code[pc+1]) <<8) + ((unsigned long)code[pc+2]);
					addAddressChecker(addr, codeSize+2);
#ifndef M68020
					write(0x60, 0x00, 0x00, 0x00);	// BRA.W	<offset>
#else
					write(0x60, 0xFF, 0x00, 0x00, 0x00, 0x00);	// BRA.L <offset>
#endif
				}
				pc+=3;
				break;
			case 0xA8:	// jsr
				removePushers();
				if((code[pc+1] & 0x80) == 0x80) {
					// JUMP BACK ...
					addr = 0xFFFF0000L + (((unsigned long)code[pc+1]) << 8) + ((unsigned long)code[pc+2]);
					addr = jumpTable[pc + (int)addr];
					if(((codeSize+2)-(int)addr) <127L) {
						write(0x61, (unsigned char)(addr - (unsigned long)(codeSize+2)));	// BRA.B <offset>
					}
					else if(((codeSize+2)-(int)addr) < 32766L) {
						addr -= ((unsigned long)codeSize+2);
						write(0x61, 0x00, ((addr & 0xFF00) >> 8), (addr & 0x00FF));	// BRA.W <offset>
					}
					else {
#ifndef M68020
						return 0;	// COME BACK
#else
						addr -= ((unsigned long)codeSize+2);
						write(0x61, 0xFF, ((addr & 0xFF000000L) >> 24), ((addr & 0x00FF0000L) >> 16), ((addr & 0x0000FF00L) >> 8), (addr & 0x000000FFL));	// BRA.L <offset>
#endif
					}
				}
				else {
					// FORWARD JUMP
					// again ugly, see above
					addr = pc + (((unsigned long)code[pc+1]) << 8) + ((unsigned long)code[pc+2]);
					addAddressChecker(addr, codeSize+2);
#ifndef M68020
					write(0x61, 0x00, 0x00, 0x00);	// BRA.W <offset>
#else
					write(0x61, 0xFF, 0x00, 0x00, 0x00, 0x00);	// BRA.L <offset>
#endif
				}
				pc+=3;
				break;
			case 0xA9:	// ret
				removePushers();
				if(wide)
					addr = (((unsigned long)code[pc+1])<<8) + ((unsigned long)code[pc+2]);
				else
					addr = ((unsigned long)code[pc+1]);

				if(addr < 16384)
					write(0x2F, 0x28, (((4*addr) & 0xFF00) >> 8), ((4*addr) & 0x00FF));	// MOVE.L val(A0), -(A7)
				else
					return 0;	// COME BACK !!!!
				write(0x4E, 0x75);	// RTS
				pc+=(2+wide);
				break;
//			case 0xAA:	// tableswitch	COME BACK !!!!
//			case 0xAB:	// lookupswitch	COME BACK !!!!
			case 0xAC:	// ireturn
			case 0xAE:	// freturn
			case 0xB0:	// areturn
				if(howManyPushers() >= 1) {
					struct pusherType *p1 = getPusher();
					codeSize = p1->jitOffset;
					removePushers();
					switch(p1->type) {
						case PUSHER_TYPE_CONST:
							write(0x22, 0x3C, ((p1->value & 0xFF000000L) >> 24), ((p1->value & 0x00FF0000L) >> 16), ((p1->value & 0x0000FF00L) >> 8), (p1->value & 0x000000FFL));	// MOVE.L #$val, D1
							write(0x21, 0x41, 0x00, 0x04);	// MOVE.L D1, 4(A0)
							break;
						case PUSHER_TYPE_VAR:
							if(p1->value < 16384)
								write(0x22, 0x28, (((p1->value*4) & 0xFF00) >> 8), ((p1->value*4) & 0x00FF));	// MOVE.L val(A0), D1
							else
								return 0;	// COME BACK !!!!
							write(0x21, 0x41, 0x00, 0x04);	// MOVE.L D1, 4(A0)
							break;
						case PUSHER_TYPE_REG:
							write(0x21, 0x40 | (p1->value & 0x07), 0x00, 0x04);	// MOVE.L Dx, 4(A0)
							break;
					}
				}
				else {
					removePushers();
					write(0x21, 0x5F, 0x00, 0x04);	// MOVE.L (A7)+, 4(A0)
				}
				write(0x20, 0xBC, 0x00, 0x00, 0x00, 0x01);	// MOVE.L #$1, (A0)
				write(0x70, 0x00);	// MOVEQ #0, D0
				write(0x4E, 0x5D);	// UNLK A5
				write(0x4C, 0xDF, 0x7F, 0xFE);	// MOVEM (A7)+, D0-A7
				write(0x4E, 0x75);	// RTS
				pc++;
				break;
			case 0xAD:	// lreturn
			case 0xAF:	// dreturn
				if(howManyPushers() >= 2) {
					struct pusherType *p2 = getPusher();
					struct pusherType *p1 = getPusher();
					codeSize = p1->jitOffset;
					removePushers();
					switch(p1->type) {
						case PUSHER_TYPE_CONST:
							write(0x22, 0x3C, ((p1->value & 0xFF000000L) >> 24), ((p1->value & 0x00FF0000L) >> 16), ((p1->value & 0x0000FF00L) >> 8), (p1->value & 0x000000FFL));	// MOVE.L #$val, D1
							write(0x21, 0x41, 0x00, 0x04);	// MOVE.L D1, 4(A0)
							break;
						case PUSHER_TYPE_VAR:
							if(p1->value < 16384)
								write(0x22, 0x28, (((p1->value*4) & 0xFF00) >> 8), ((p1->value*4) & 0x00FF));	// MOVE.L val(A0), D1
							else
								return 0;	// COME BACK !!!!
							write(0x21, 0x41, 0x00, 0x04);	// MOVE.L D1, 4(A0)
							break;
						case PUSHER_TYPE_REG:
							write(0x21, 0x40 | (p1->value & 0x07), 0x00, 0x04);	// MOVE.L Dx, 4(A0)
							break;
					}
					switch(p2->value) {
						case PUSHER_TYPE_CONST:
							write(0x22, 0x3C, ((p2->value & 0xFF000000L) >>24), ((p2->value & 0x00FF0000L) >> 16), ((p2->value & 0x0000FF00L) >> 8), (p2->value & 0x000000FFL));	// MOVE.L #$val, D1
							write(0x21, 0x41, 0x00, 0x08);	// MOVE.L D1, 8(A0)
							break;
						case PUSHER_TYPE_VAR:
							if(p2->value < 16384)
								write(0x22, 0x28, (((p2->value*4) & 0xFF00) >> 8), ((p2->value*4) & 0x00FF));	// MOVE.L val(A0), D1
							else
								return 0;	// COME BACK !!!!
							write(0x21, 0x41, 0x00, 0x08);	// MOVE.L D1, 8(A0)
							break;
						case PUSHER_TYPE_REG:
							write(0x21, 0x40 | (p2->value & 0x07), 0x00, 0x08);	// MOVE.L Dx, 8(A0)
							break;
					}
				}
				else {
					removePushers();
					write(0x21, 0x5F, 0x00, 0x08);	// MOVE.L (A7)+, 8(A0)
					write(0x21, 0x5F, 0x00, 0x04);	// MOVE.L (A7)+, 4(A0)
				}
				write(0x20, 0xBC, 0x00, 0x00, 0x00, 0x02);	// MOVE.L #$2, (A0)
				write(0x70, 0x00);	// MOVEQ #0, D0
				write(0x4E, 0x5D);	// UNLK A5
				write(0x4C, 0xDF, 0x7F, 0xFE);	// MOVEM (A7)+, D1-A7
				write(0x4E, 0x75);	// RTS
				pc++;
				break;
			case 0xB1:	// return
				removePushers();
				write(0x20, 0xBC, 0x00, 0x00, 0x00, 0x00);	// MOVE.L #$0, (A0)
				write(0x70, 0x00);	// MOVEQ #0, D0
				write(0x4E, 0x5D);	// UNLK A5
				write(0x4C, 0xDF, 0x7F, 0xFE);	// MOVEM (A7)+, D1-A7
				write(0x4E, 0x75);	// RTS
				pc++;
				break;
			case 0xB2:	// getstatic
				removePushers();
				addr = (((unsigned long)code[pc+1]) << 8) + ((unsigned long)code[pc+2]);
				if(!constPool[addr]->isFieldRef()) return 0;
				// get Class hash ref
				addr2 = constPool[addr]->getWord();
				if(!constPool[addr2]->isClass()) return 0;
				addr2 = constPool[addr2]->getWord();
				if(!constPool[addr2]->isUtf8()) return 0;

				addr2 = globalClassStack->loadClass(constPool[addr2]->getCString())->getClassObject();
				write(0x2F, 0x3C, ((addr2 & 0xFF000000L) >> 24), ((addr2 & 0x00FF0000L) >> 16), ((addr2 & 0x0000FF00L) >> 8), (addr2 & 0x000000FFL));	// MOVE.L #val, -(A7)

				// get field ref
				addr2 = constPool[addr]->getWord2();
				if(!constPool[addr2]->isNameAndType()) return 0;
				addr2 = constPool[addr2]->getWord();
				if(!constPool[addr2]->isUtf8()) return 0;
				addr2 = globalStringRepository->addString(constPool[addr2]->getCString());
				write(0x2F, 0x3C, ((addr2 & 0xFF000000L) >> 24), ((addr2 & 0x00FF0000L) >> 16), ((addr2 & 0x0000FF00L) >> 8), (addr2 & 0x000000FFL));	// MOVE.L #val, -(A7)

				// Find out if 32 bit or 64 bit
				addr2 = constPool[addr]->getWord2();
				addr2 = constPool[addr2]->getWord2();
				if(!constPool[addr2]->isUtf8()) return 0;
				switch(constPool[addr2]->getCString()[0]) {
					case '[':
					case 'I':
					case 'B':
					case 'S':
					case 'C':
					case 'L':
					case 'F':
					case 'Z':
						// 32 bit
						addr = (unsigned long)&jit_getfield32;
						write(0x24, 0x7C, ((addr & 0xFF000000L) >> 24), ((addr & 0x00FF0000L) >> 16), ((addr & 0x0000FF00L) >> 8), (addr & 0x000000FFL));	// MOVEA.L #addr, A2
						write(0x4E, 0x92);	// JSR (A2)
						write(0x50, 0x8F);	// ADDQ.L #8, A7
						write(0x2F, 0x00);	// MOVE.L D0, -(A7)
						write(0x20, 0x6D, 0x00, 0x40);	// MOVE.L 64(A5), A0
						break;
					case 'J':
					case 'D':
						addr = (unsigned long)&jit_getfield64_hi;
						write(0x24, 0x7C, ((addr & 0xFF000000L) >> 24), ((addr & 0x00FF0000L) >> 16), ((addr & 0x0000FF00L) >> 8), (addr & 0x000000FFL));	// MOVEA.L #addr, A2
						write(0x4E, 0x92);	// JSR (A2)
						write(0x2F, 0x00);	// MOVE.L D0, -(A7)
						addr = (unsigned long)&jit_getfield64_lo;
						write(0x24, 0x7C, ((addr & 0xFF000000L) >> 24), ((addr & 0x00FF0000L) >> 16), ((addr & 0x0000FF00L) >> 8), (addr & 0x000000FFL));	// MOVEA.L #addr, A2
						write(0x4E, 0x92);	// JSR (A2)
						write(0x22, 0x1F);	// MOVE.L (A7)+, D1
						write(0x50, 0x8F);	// ADDQ.L #8, A7
						write(0x2F, 0x01);	// MOVE.L D1, -(A7)
						write(0x2F, 0x00);	// MOVE.L D0, -(A7)
						write(0x20, 0x6D, 0x00, 0x40);	// MOVE.L 64(A5), A0
						break;

					default:
						return 0;
				}
				pc+=3;
				break;
			case 0xB3:	// putstatic
				removePushers();
				addr = (((unsigned long)code[pc+1]) << 8) + ((unsigned long)code[pc+2]);
				if(!constPool[addr]->isFieldRef()) return 0;
				// get Class hash ref
				addr2 = constPool[addr]->getWord();
				if(!constPool[addr2]->isClass()) return 0;
				addr2 = constPool[addr2]->getWord();
				if(!constPool[addr2]->isUtf8()) return 0;
				addr2 = globalClassStack->loadClass(constPool[addr2]->getCString())->getClassObject();
				write(0x2F, 0x3C, ((addr2 & 0xFF000000L) >> 24), ((addr2 & 0x00FF0000L) >> 16), ((addr2 & 0x0000FF00L) >> 8), (addr2 & 0x000000FFL));	// MOVE.L #val, -(A7)

				// get Field ref
				addr2 = constPool[addr]->getWord2();
				if(!constPool[addr2]->isNameAndType()) return 0;
				addr2 = constPool[addr2]->getWord();
				if(!constPool[addr2]->isUtf8()) return 0;
				addr2 = globalStringRepository->addString(constPool[addr2]->getCString());
				write(0x2F, 0x3C, ((addr2 & 0xFF000000L) >> 24), ((addr2 & 0x00FF0000L) >> 16), ((addr2 & 0x0000FF00L) >> 8), (addr2 & 0x000000FFL));	// MOVE.L #val, -(A7)

				// Find out if 32 bit or 64 bit
				addr2 = constPool[addr]->getWord2();
				addr2 = constPool[addr2]->getWord2();
				if(!constPool[addr2]->isUtf8()) return 0;
				switch(constPool[addr2]->getCString()[0]) {
					case '[':
					case 'I':
					case 'B':
					case 'S':
					case 'C':
					case 'L':
					case 'F':
					case 'Z':
						// 32 bit
						addr = (unsigned long)&jit_putstatic32;
						write(0x24, 0x7C, ((addr & 0xFF000000L) >> 24), ((addr & 0x00FF0000L) >> 16), ((addr & 0x0000FF00L) >> 8), (addr & 0x000000FFL));	// MOVEA.L #addr, A2
						write(0x4E, 0x92);	// JSR (A2)
						write(0x50, 0x8F);	// ADDQ.L #8, A7
						write(0x58, 0x8F);	// ADDQ.L #4, A7
						write(0x20, 0x6D, 0x00, 0x40);	// MOVE.L 64(A5), A0
						break;
					case 'J':
					case 'D':
						addr = (unsigned long)&jit_putstatic64;
						write(0x24, 0x7C, ((addr & 0xFF000000L) >> 24), ((addr & 0x00FF0000L) >> 16), ((addr & 0x0000FF00L) >> 8), (addr & 0x000000FFL));	// MOVEA.L #addr, A2
						write(0x4E, 0x92);	// JSR (A2)
						write(0x50, 0x8F);	// ADDQ.L #8, A7
						write(0x50, 0x8F);	// ADDQ.L #8, A7
						write(0x20, 0x6D, 0x00, 0x40);	// MOVE.L 64(A5), A0
						break;

					default:
						return 0;
				}
				pc+=3;
				break;
			case 0xB4:	// getfield
				removePushers();
				addr = (((unsigned long)code[pc+1]) << 8) + ((unsigned long)code[pc+2]);
				if(!constPool[addr]->isFieldRef()) return 0;

				// get field ref
				addr2 = constPool[addr]->getWord2();
				if(!constPool[addr2]->isNameAndType()) return 0;
				addr2 = constPool[addr2]->getWord();
				if(!constPool[addr2]->isUtf8()) return 0;
				addr2 = globalStringRepository->addString(constPool[addr2]->getCString());
				write(0x2F, 0x3C, ((addr2 & 0xFF000000L) >> 24), ((addr2 & 0x00FF0000L) >> 16), ((addr2 & 0x0000FF00L) >> 8), (addr2 & 0x000000FFL));	// MOVE.L #val, -(A7)

				// Find out if 32 bit or 64 bit
				addr2 = constPool[addr]->getWord2();
				addr2 = constPool[addr2]->getWord2();
				if(!constPool[addr2]->isUtf8()) return 0;
				switch(constPool[addr2]->getCString()[0]) {
					case '[':
					case 'I':
					case 'B':
					case 'S':
					case 'C':
					case 'L':
					case 'F':
					case 'Z':
						// 32 bit
						addr = (unsigned long)&jit_getfield32;
						write(0x24, 0x7C, ((addr & 0xFF000000L) >> 24), ((addr & 0x00FF0000L) >> 16), ((addr & 0x0000FF00L) >> 8), (addr & 0x000000FFL));	// MOVEA.L #addr, A2
						write(0x4E, 0x92);	// JSR (A2)
						write(0x50, 0x8F);	// ADDQ.L #8, A7
						write(0x2F, 0x00);	// MOVE.L D0, -(A7)
						write(0x20, 0x6D, 0x00, 0x40);	// MOVE.L 64(A5), A0
						break;
					case 'J':
					case 'D':
						addr = (unsigned long)&jit_getfield64_hi;
						write(0x24, 0x7C, ((addr & 0xFF000000L) >> 24), ((addr & 0x00FF0000L) >> 16), ((addr & 0x0000FF00L) >> 8), (addr & 0x000000FFL));	// MOVEA.L #addr, A2
						write(0x4E, 0x92);	// JSR (A2)
						write(0x2F, 0x00);	// MOVE.L D0, -(A7)
						addr = (unsigned long)&jit_getfield64_lo;
						write(0x24, 0x7C, ((addr & 0xFF000000L) >> 24), ((addr & 0x00FF0000L) >> 16), ((addr & 0x0000FF00L) >> 8), (addr & 0x000000FFL));	// MOVEA.L #addr, A2
						write(0x4E, 0x92);	// JSR (A2)
						write(0x22, 0x1F);	// MOVE.L (A7)+, D1
						write(0x50, 0x8F);	// ADDQ.L #8, A7
						write(0x2F, 0x01);	// MOVE.L D1, -(A7)
						write(0x2F, 0x00);	// MOVE.L D0, -(A7)
						write(0x20, 0x6D, 0x00, 0x40);	// MOVE.L 64(A5), A0
						break;

					default:
						return 0;
				}
				pc+=3;
				break;
			case 0xB5:	// putfield	COME BACK !!!!
				removePushers();
				addr = (((unsigned long)code[pc+1]) << 8) + ((unsigned long)code[pc+2]);
				if(!constPool[addr]->isFieldRef()) return 0;

				// get Field ref
				addr2 = constPool[addr]->getWord2();
				if(!constPool[addr2]->isNameAndType()) return 0;
				addr2 = constPool[addr2]->getWord();
				if(!constPool[addr2]->isUtf8()) return 0;
				addr2 = globalStringRepository->addString(constPool[addr2]->getCString());
				write(0x2F, 0x3C, ((addr2 & 0xFF000000L) >> 24), ((addr2 & 0x00FF0000L) >> 16), ((addr2 & 0x0000FF00L) >> 8), (addr2 & 0x000000FFL));	// MOVE.L #val, -(A7)

				// Find out if 32 bit or 64 bit
				addr2 = constPool[addr]->getWord2();
				addr2 = constPool[addr2]->getWord2();
				if(!constPool[addr2]->isUtf8()) return 0;
				switch(constPool[addr2]->getCString()[0]) {
					case '[':
					case 'I':
					case 'B':
					case 'S':
					case 'C':
					case 'L':
					case 'F':
					case 'Z':
						// 32 bit
						addr = (unsigned long)&jit_putfield32;
						write(0x24, 0x7C, ((addr & 0xFF000000L) >> 24), ((addr & 0x00FF0000L) >> 16), ((addr & 0x0000FF00L) >> 8), (addr & 0x000000FFL));	// MOVEA.L #addr, A2
						write(0x4E, 0x92);	// JSR (A2)
						write(0x50, 0x8F);	// ADDQ.L #8, A7
						write(0x58, 0x8F);	// ADDQ.L #4, A7
						write(0x20, 0x6D, 0x00, 0x40);	// MOVE.L 64(A5), A0
						break;
					case 'J':
					case 'D':
						addr = (unsigned long)&jit_putfield64;
						write(0x24, 0x7C, ((addr & 0xFF000000L) >> 24), ((addr & 0x00FF0000L) >> 16), ((addr & 0x0000FF00L) >> 8), (addr & 0x000000FFL));	// MOVEA.L #addr, A2
						write(0x4E, 0x92);	// JSR (A2)
						write(0x50, 0x8F);	// ADDQ.L #8, A7
						write(0x50, 0x8F);	// ADDQ.L #8, A7
						write(0x20, 0x6D, 0x00, 0x40);	// MOVE.L 64(A5), A0
						break;

					default:
						return 0;
				}
				pc+=3;
				break;
			case 0xB6:	// invokevirtual	COME BACK !!!!
//			  case 0xB7:  // invokespecial  COME BACK !!!!
//			  case 0xB9:  // invokeinterface	  COME BACK !!!!
				removePushers();
				addr = (((unsigned long)code[pc+1]) << 8) + ((unsigned long)code[pc+2]);
				if(!constPool[addr]->isMethodRef()) return 0;

				// get Class definition first
				addr2 = constPool[addr]->getWord();
				if(!constPool[addr2]->isClass()) return 0;
				addr2 = constPool[addr2]->getWord();
				if(!constPool[addr2]->isUtf8()) return 0;
				{
/*					Forbid();
					printf("Class name: %s\n", constPool[addr2]->getCString());
					Permit();*/
					Java *clHdl = globalClassStack->loadClass(constPool[addr2]->getCString());

					// Get Method Identifier
					addr2 = constPool[addr]->getWord2();
					if(!constPool[addr2]->isNameAndType()) return 0;

					unsigned long name = constPool[addr2]->getWord();
					unsigned long type = constPool[addr2]->getWord2();
					if(!constPool[name]->isUtf8()) return 0;
					if(!constPool[type]->isUtf8()) return 0;

					char *nmPtr = constPool[name]->getCString();
					char *tpPtr = constPool[type]->getCString();

					char *help = new char[strlen(nmPtr) + strlen(tpPtr) + 1];
					if(!help) return 0;
					strcpy(help, nmPtr);
					strcat(help, tpPtr);
					unsigned long methID = globalStringRepository->addString(help);
/*					Forbid();
					printf("Method Name: %s, ID: %i\n", help, (int)methID);
					Permit();*/
					delete[] help;

					// Get Number of Parameters:

					MethodInfo *mi = clHdl->getMethodInfoByID(methID);
					if(!mi) return 0;

					// First Parameter: CUrrent Class Handler
					addr2 = (unsigned long)parent;
					write(0x2F, 0x3C, ((addr2 & 0xFF000000L) >> 24), ((addr2 & 0x00FF0000L) >> 16), ((addr2 & 0x0000FF00L) >> 8), (addr2 & 0x000000FFL));	// MOVE.L #val, -(A7)
					// Second Parameter: Class Handler
					addr2 = (unsigned long)clHdl;
					write(0x2F, 0x3C, ((addr2 & 0xFF000000L) >> 24), ((addr2 & 0x00FF0000L) >> 16), ((addr2 & 0x0000FF00L) >> 8), (addr2 & 0x000000FFL));	// MOVE.L #val, -(A7)
					// Third Parameter: Object Ref
					addr2 = (mi->getParamCount() + 2) * 4;
					write(0x22, 0x2F, ((addr2 & 0xFF00) >> 8), (addr2 & 0x00FF));	// MOVE.L val(A7), D1
					write(0x2F, 0x01);	// MOVE.L D1, -(A7)
					// Fourth Parameter: methodID
					addr2 = methID;
					write(0x2F, 0x3C, ((addr2 & 0xFF000000L) >> 24), ((addr2 & 0x00FF0000L) >> 16), ((addr2 & 0x0000FF00L) >> 8), (addr2 & 0x000000FFL));	// MOVE.L #val, -(A7)
					// Fifth Parameter: paramCount
					addr2 = mi->getParamCount();
					write(0x2F, 0x3C, ((addr2 & 0xFF000000L) >> 24), ((addr2 & 0x00FF0000L) >> 16), ((addr2 & 0x0000FF00L) >> 8), (addr2 & 0x000000FFL));	// MOVE.L #val, -(A7)
					// Sixth Parameter: paramArray
					write(0x20, 0x0F);	// MOVE.L A7, D0
					write(0x06, 0x80, 0x00, 0x00, 0x00, 20); // ADDI #20, D0
					write(0x2F, 0x00);	// MOVE.L D0, -(A7)
					// Seventh Parameter: callerFrame
					write(0x2F, 0x2D, 0x00, 0x44);	// MOVE.L 68(A5), -(A7)
					// Eighth Parameter: return size:
					unsigned long retSize = mi->getReturnSize();
					addr2 = retSize;
					write(0x2F, 0x3C, ((addr2 & 0xFF000000L) >> 24), ((addr2 & 0x00FF0000L) >> 16), ((addr2 & 0x0000FF00L) >> 8), (addr2 & 0x000000FFL));	// MOVE.L #val, -(A7)
					// Ninth Parameter: (seconds return if double or long)
					write(0x2F, 0x3C, 0x00, 0x00, 0x00, 0x00);

					if(code[pc] == 0xB7)
						addr = (unsigned long)&jit_invokespecial;
					else
						addr = (unsigned long)&jit_invokevirtual;
					write(0x24, 0x7C, ((addr & 0xFF000000L) >> 24), ((addr & 0x00FF0000L) >> 16), ((addr & 0x0000FF00L) >> 8), (addr & 0x000000FFL));	// MOVEA.L #addr, A2
					write(0x4E, 0x92);	// JSR (A2)

					// Check, if exception thrown.
					write(0x0C, 0x80, 0x00, 0x00, 0x00, 0x00);	// CMPI.L #$0, D0
#ifdef M68020
					write(0x66, 0xFF);
					addAddressChecker(codeLength, codeSize);
					write(0x00, 0x00, 0x00, 0x00);
#else
					write(0x66, 0x00);	// BNE
					addAddressChecker(codeLength, codeSize);
					write(0x00, 0x00);	// .W - offset
#endif

					// Okay, get return value off stack...
					write(0x22, 0x1F);	// MOVE.L (A7)+, D1
					write(0x24, 0x1F);	// MOVE.L (A7)+, D2

					addr2 = (mi->getParamCount() + 8) * 4;
					write(0xDF, 0xFC, ((addr2 & 0xFF000000L) >> 24), ((addr2 & 0x00FF0000L) >> 16), ((addr2 & 0x0000FF00L) >> 8), (addr2 & 0x000000FFL));	// ADDA.L #val, A7
					write(0x20, 0x6D, 0x00, 0x40);	// MOVE.L 64(A5), A0

					switch(retSize) {
						case 1:
							// push 32 bit:
							write(0x2F, 0x02);	// MOVE.L D2, -(A7)
							break;
						case 2:
							write(0x2F, 0x01);	// MOVE.L D1, -(A7)
							write(0x2F, 0x02);	// MOVE.L D2, -(A7)
							break;
					}

/*					Forbid();
					printf("Number of Parameters: %i\n", (int)mi->getParamCount());
					Permit();*/
				}
				if(code[pc] == 0xB9)
					pc+=5;
				else
					pc+=3;
				break;
			case 0xB8:	// invokestatic	COME BACK !!!!
				removePushers();
				addr = (((unsigned long)code[pc+1]) << 8) + ((unsigned long)code[pc+2]);
				if(!constPool[addr]->isMethodRef()) return 0;

				// get Class definition first
				addr2 = constPool[addr]->getWord();
				if(!constPool[addr2]->isClass()) return 0;
				addr2 = constPool[addr2]->getWord();
				if(!constPool[addr2]->isUtf8()) return 0;
				{
/*					Forbid();
					printf("Class name: %s\n", constPool[addr2]->getCString());
					Permit();*/
					Java *clHdl = globalClassStack->loadClass(constPool[addr2]->getCString());

					// Get Method Identifier
					addr2 = constPool[addr]->getWord2();
					if(!constPool[addr2]->isNameAndType()) return 0;

					unsigned long name = constPool[addr2]->getWord();
					unsigned long type = constPool[addr2]->getWord2();
					if(!constPool[name]->isUtf8()) return 0;
					if(!constPool[type]->isUtf8()) return 0;

					char *nmPtr = constPool[name]->getCString();
					char *tpPtr = constPool[type]->getCString();

					char *help = new char[strlen(nmPtr) + strlen(tpPtr) + 1];
					if(!help) return 0;
					strcpy(help, nmPtr);
					strcat(help, tpPtr);
					unsigned long methID = globalStringRepository->addString(help);
/*					Forbid();
					printf("Method Name: %s, ID: %i\n", help, (int)methID);
					Permit();*/
					delete[] help;

					// Get Number of Parameters:

					MethodInfo *mi = clHdl->getMethodInfoByID(methID);
					if(!mi) return 0;

					// First Parameter: Class Handler
					addr2 = (unsigned long)clHdl;
					write(0x2F, 0x3C, ((addr2 & 0xFF000000L) >> 24), ((addr2 & 0x00FF0000L) >> 16), ((addr2 & 0x0000FF00L) >> 8), (addr2 & 0x000000FFL));	// MOVE.L #val, -(A7)
					// Second Parameter: methodID
					addr2 = methID;
					write(0x2F, 0x3C, ((addr2 & 0xFF000000L) >> 24), ((addr2 & 0x00FF0000L) >> 16), ((addr2 & 0x0000FF00L) >> 8), (addr2 & 0x000000FFL));	// MOVE.L #val, -(A7)
					// Third Parameter: paramCount
					addr2 = mi->getParamCount();
					write(0x2F, 0x3C, ((addr2 & 0xFF000000L) >> 24), ((addr2 & 0x00FF0000L) >> 16), ((addr2 & 0x0000FF00L) >> 8), (addr2 & 0x000000FFL));	// MOVE.L #val, -(A7)
					// Fourth Parameter: paramArray
					write(0x20, 0x0F);	// MOVE.L A7, D0
					write(0x06, 0x80, 0x00, 0x00, 0x00, 12); // ADDI #20, D0
					write(0x2F, 0x00);	// MOVE.L D0, -(A7)
					// Fifth Parameter: callerFrame
					write(0x2F, 0x2D, 0x00, 0x44);	// MOVE.L 68(A5), -(A7)
					// Sixth Parameter: return size:
					unsigned long retSize = mi->getReturnSize();
					addr2 = retSize;
					write(0x2F, 0x3C, ((addr2 & 0xFF000000L) >> 24), ((addr2 & 0x00FF0000L) >> 16), ((addr2 & 0x0000FF00L) >> 8), (addr2 & 0x000000FFL));	// MOVE.L #val, -(A7)
					// Seventh Parameter: (seconds return if double or long)
					write(0x2F, 0x3C, 0x00, 0x00, 0x00, 0x00);

					addr = (unsigned long)&jit_invokestatic;
					write(0x24, 0x7C, ((addr & 0xFF000000L) >> 24), ((addr & 0x00FF0000L) >> 16), ((addr & 0x0000FF00L) >> 8), (addr & 0x000000FFL));	// MOVEA.L #addr, A2
					write(0x4E, 0x92);	// JSR (A2)

					// Check, if exception thrown.
					write(0x0C, 0x80, 0x00, 0x00, 0x00, 0x00);	// CMPI.L #$0, D0
#ifdef M68020
					write(0x66, 0xFF);
					addAddressChecker(codeLength, codeSize);
					write(0x00, 0x00, 0x00, 0x00);
#else
					write(0x66, 0x00);	// BNE
					addAddressChecker(codeLength, codeSize);
					write(0x00, 0x00);	// .W - offset
#endif

					// Okay, get return value off stack...
					write(0x22, 0x1F);	// MOVE.L (A7)+, D1
					write(0x24, 0x1F);	// MOVE.L (A7)+, D2

					addr2 = (mi->getParamCount() + 5) * 4;
					write(0xDF, 0xFC, ((addr2 & 0xFF000000L) >> 24), ((addr2 & 0x00FF0000L) >> 16), ((addr2 & 0x0000FF00L) >> 8), (addr2 & 0x000000FFL));	// ADDA.L #val, A7
					write(0x20, 0x6D, 0x00, 0x40);	// MOVE.L 64(A5), A0

					switch(retSize) {
						case 1:
							// push 32 bit:
							write(0x2F, 0x02);	// MOVE.L D2, -(A7)
							break;
						case 2:
							write(0x2F, 0x01);	// MOVE.L D1, -(A7)
							write(0x2F, 0x02);	// MOVE.L D2, -(A7)
							break;
					}

/*					Forbid();
					printf("Number of Parameters: %i\n", (int)mi->getParamCount());
					Permit();*/
				}
				pc+=3;
				break;
			case 0xBA:	// unused
				pc++;
				break;
			case 0xBB:	// new	COME BACK !!!!
				removePushers();
				addr = (((unsigned long)code[pc+1])<<8) + ((unsigned long)code[pc+2]);
				if(!constPool[addr]->isClass()) return 0;
				addr = constPool[addr]->getWord();
				if(!constPool[addr]->isUtf8()) return 0;
				addr = globalStringRepository->addString(constPool[addr]->getCString());

				// Push parameter (str-Ref)
				write(0x2F, 0x3C, ((addr & 0xFF000000L) >> 24), ((addr & 0x00FF0000L) >> 16), ((addr & 0x0000FF00L) >> 8), (addr & 0x000000FFL));	// MOVE.L #val, -(A7)
				// Call method
				addr = (unsigned long)&jit_new;
				write(0x24, 0x7C, ((addr & 0xFF000000L) >> 24), ((addr & 0x00FF0000L) >> 16), ((addr & 0x0000FF00L) >> 8), (addr & 0x000000FFL));	// MOVEA.L #addr, A2
				write(0x4E, 0x92);	// JSR (A2)

				// Check, if exception thrown.
				write(0x0C, 0x80, 0x00, 0x00, 0x00, 0x00);	// CMPI.L #$0, D0
#ifdef M68020
				write(0x66, 0xFF);
				addAddressChecker(codeLength, codeSize);
				write(0x00, 0x00, 0x00, 0x00);
#else
				write(0x66, 0x00);	// BNE
				addAddressChecker(codeLength, codeSize);
				write(0x00, 0x00);	// .W - offset
#endif
				write(0x20, 0x6D, 0x00, 0x40);	// MOVE.L 64(A5), A0

				pc+=3;
				break;
//			case 0xBC:	// newarray	COME BACK !!!!
//			case 0xBD:	// anewarray	COME BACK !!!!
//			case 0xBE:	// arraylength	COME BACK !!!!
			case 0xBF:	// athrow
				removePushers();
				write(0x20, 0x1F);	// MOVE.L (A7)+, D0
				write(0x20, 0xBC, 0x00, 0x00, 0x00, 0x00);	// MOVE.L #$0, (A0)
				write(0x4E, 0x5D);	// UNLK A5
				write(0x4C, 0xDF, 0x7F, 0xFE);	// MOVEM (A7)+, D0-A7
				write(0x4E, 0x75);	// RTS
				pc++;
				break;
//			case 0xC0:	// checkcast	COME BACK !!!!
//			case 0xC1:	// instanceof	COME BACK !!!!
//			case 0xC2:	// monitorenter	COME BACK !!!!
//			case 0xC3:	// monitorexit	COME BACK !!!!
			case 0xC4:	// wide
				wide=2;
				pc++;
				break;
//			case 0xC5:	// multianewarray	COME BACK !!!!
			case 0xC6:	// ifnull
			case 0xC7:	// ifnonnull
				if(howManyPushers() >= 1) {
					struct pusherType *p1 = getPusher();
					codeSize = p1->jitOffset;
					removePushers();
					switch(p1->type) {
						case PUSHER_TYPE_CONST:
							write(0x20, 0x3C, ((p1->value & 0xFF000000L) >> 24), ((p1->value & 0x00FF0000L) >> 16), ((p1->value & 0x0000FF00L) >> 8), (p1->value & 0x000000FFL));	// MOVE.L #$val, D0
							break;
						case PUSHER_TYPE_VAR:
							if(p1->value < 16384)
								write(0x20, 0x28, (((p1->value*4) & 0xFF00) >> 8), ((p1->value*4) & 0x00FF));	// MOVE.L var(A0), D0
							else
								return 0;
							break;
						case PUSHER_TYPE_REG:
							if(p1->value != 0)
								write(0x20, 0x00 | (p1->value & 0x07));	// MOVE.L Dx, D0
							break;
					}
				}
				else {
					removePushers();
					write(0x20, 0x1F);	// MOVE.L (A7)+, D0
				}
				write(0x0C, 0x80, ((JAVA_NULL & 0xFF000000L) >> 24), ((JAVA_NULL & 0x00FF0000L) >> 16), ((JAVA_NULL & 0x0000FF00L) >> 8), (JAVA_NULL & 0x000000FFL));	// CMPI.L #JAVA_NULL, D0
				switch(code[pc]) {
					case 0xC6:	write(0x67); break;	// BEQ
					case 0xC7:	write(0x66); break;	// BNE
				}
				if((code[pc+1] & 0x80) == 0x80) {
					// JUMP BACK ...
					addr = 0xFFFF0000L + (((unsigned long)code[pc+1]) << 8) + ((unsigned long)code[pc+2]);
					addr = jumpTable[pc+(int)addr];
					if(((codeSize+1)-(int)addr) < 127L) {
						write((unsigned char)(addr - (unsigned long)(codeSize+1)));	// Bcc.B <offset>
					}
					else if(((codeSize+1) - (int)addr) < 32766L) {
						addr -= ((unsigned long)codeSize+1);
						write(0x00);
						write(((addr & 0xFF00) >> 8), (addr & 0x00FF));	// Bcc.W <offset>
					}
					else {
#ifndef M68020
						return 0;	// COME BACK !!!!
#else
						addr -= ((unsigned long)codeSize+1);
						write(0xFF);
						write(((addr & 0xFF000000L) >> 24), ((addr & 0x00FF0000L) >> 16), ((addr & 0x0000FF00L) >> 8), (addr & 0x000000FFL));	// Bcc.L <offset>
#endif
					}
				}
				else {
					// FORWARD JUMP ...
					// ugly, see earlier
					addr = pc + (((unsigned long)code[pc+1]) << 8) + ((unsigned long)code[pc+2]);
					addAddressChecker(addr, codeSize+1);
#ifndef M68020
					write(0x00, 0x00, 0x00);	// Bcc.W <offset>
#else
					write(0xFF);
					write(0x00, 0x00, 0x00, 0x00);	// Bcc.L <offset>
#endif
				}
				pc+=3;
				break;
			case 0xC8:	// goto_w
			case 0xC9:	// jsr_w
				addr2 = 0x60;
				if(code[pc] == 0xC9) addr2 = 0x61;
				removePushers();
				if((code[pc+1] & 0x80) == 0x80) {
					// JUMP BACK ...
					addr = (((unsigned long)code[pc+1]) << 24) + (((unsigned long)code[pc+2]) << 16) + (((unsigned long)code[pc+3]) << 8) + ((unsigned long)code[pc+4]);
					addr = jumpTable[pc + (int)addr];
					if(((codeSize+2) - (int)addr) < 127L) {
						write(addr2, (unsigned char)(addr - (unsigned long)(codeSize+2)));	// BRA.B <offset>
					}
					else if(((codeSize+2) - (int)addr) < 32766L) {
						addr -= ((unsigned long)codeSize+2);
						write(addr2, 0x00, ((addr & 0xFF00) >> 8), (addr & 0x00FF));	// BRA.W <offset>
					}
					else {
#ifndef M68020
						return 0;	// COME BACK !!!!
#else
						addr -= ((unsigned long)codeSize+2);
						write(addr2, 0xFF, ((addr & 0xFF000000L) >> 24), ((addr & 0x00FF0000L) >> 16), ((addr & 0x0000FF00L) >> 8), (addr & 0x000000FFL));	// BRA.L <offset>
#endif
					}
				}
				else {
					// FORWARD JUMP
					// ugly, see earlier
					addr = pc + (((unsigned long)code[pc+1])<<24) + (((unsigned long)code[pc+2])<<16)+(((unsigned long)code[pc+3])<<8)+((unsigned long)code[pc+4]);
					addAddressChecker(addr, codeSize+2);
#ifndef M68020
					write(addr2, 0x00, 0x00, 0x00);	// BRA.W <offset>
#else
					write(addr2, 0xFF, 0x00, 0x00, 0x00, 0x00);	// BRA.L <offset>
#endif
				}
				pc+=5;
				break;
			case 0xCA:	// breakpoint
			case 0xFE:	// impdep1
			case 0xFF:	// impdep2
				pc++;
				break;
			default:
				// Only compile known things for now...
//				  Forbid();
//				  printf("COMPILE FAILED: %s \n", mnemonics[code[pc]]);
//				  Permit();
				FreeMem(compileArea, areaSize);
				compileArea = NULL;
				return 0;
		}
	}

	// Now write exception-handling:
	// first find all humps to the exception-handler
	struct addressChecker *myCheck = checkerList;
	while(myCheck) {
		if(myCheck->pc == codeLength) {
			addr = codeSize - myCheck->jitPos;
#ifdef M68020
			compileArea[myCheck->jitPos]   = ((addr & 0xFF000000L) >> 24);
			compileArea[myCheck->jitPos+1] = ((addr & 0x00FF0000L) >> 16);
			compileArea[myCheck->jitPos+2] = ((addr & 0x0000FF00L) >> 8);
			compileArea[myCheck->jitPos+3] = ((addr & 0x000000FFL));
#else
			if(addr < 32767L) {
				compileArea[myCheck->jitPos]   = ((addr & 0x0000FF00L) >> 8);
				compileArea[myCheck->jitPos+1] = ((addr & 0x000000FFL));
			}
			else
				return 0;	// COME BACK !!!!
#endif
		}
		struct addressChecker *help = myCheck->next;
		delete myCheck;
		myCheck = help;
	}
	checkerList = NULL;

	// then write handling-code
	// COME BACK !!!! This will just throw the exception further yet!
	write(0x20, 0xBC, 0x00, 0x00, 0x00, 0x00);	// MOVE.L #$0, (A0)
	write(0x4E, 0x5D);	// UNLK A5
	write(0x4C, 0xDF, 0x7F, 0xFE);	// MOVEM (A7)+, D0-A7
	write(0x4E, 0x75);	// RTS

	if(jumpTable) {
		delete[] jumpTable;
		jumpTable = NULL;
	}

	void **fnPtr = (void **)&compiledMethod;
	*fnPtr = (void *)compileArea;

//	Forbid();
//	printf("COMPILE SUCCESSFUL !!! %x, size: %i\n", (int)compileArea, (int)codeLength);
//	Permit();
//	Delay(200);
//	disassembleCode();

	CacheClearU();

	return 1;
}

#else
#ifdef JIT_PPC

int JITCodeAttribute::compile() {
    if(exceptionTableLength > 0) return 0;
    makeJumpTable();
    if(!jumpTable) return 0;

    requireLocals= 3;
    if(requireLocals < maxLocals) requireLocals = maxLocals;
    return 0;
}

#else
#ifdef JIT_INTEL

int JITCodeAttribute::compile() {
    return 0;
}

#else

int JITCodeAttribute::compile() {
    return 0;
}

#endif
#endif
#endif

// run: the overwritten run-method. Redirects to the initial run method

unsigned long JITCodeAttribute::run(Frame *methodFrame) {
	return this->runMethod(this, methodFrame);
}

// runInterpreted: runs the interpreter-mode

unsigned long JITCodeAttribute::runInterpreted(Frame *methodFrame) {
	return CodeAttribute::run(methodFrame);
}

// runCompiled: runs the compiled stuff

unsigned long JITCodeAttribute::runCompiled(Frame *methodFrame) {
	Frame *parentFrame = methodFrame->getParent();
	Forbid();
//	for(int i=0; i<requireLocals; i++) {
//		printf("Local %i: %xd (%i)\n", (int)i, (int)methodFrame->get(i), (int)methodFrame->get(i));
//	}
	Permit();
	methodFrame->get(requireLocals-1);
	unsigned long * locals = methodFrame->getLocals();
	unsigned long retVal = compiledMethod(locals, methodFrame);
	if(retVal != 0L) {
		ObjectInfo *excInf = globalObjectStack->getObjectInfo(retVal);
		Java *excCl = NULL;
		if(excInf) excCl = excInf->getClassHandler();
		if(excCl) {
			Forbid();
			printf("JIT-EXCEPTION (%s)\n", excCl->getClassName());
			Permit();
		}
		disassembleCode();
		return retVal;
	}

	switch(locals[0]) {
		case 1:	// only 32 bit result
			parentFrame->push(locals[1]);
			break;
		case 2:	// 64 bit result
			parentFrame->push(locals[1]);
			parentFrame->push(locals[2]);
			break;
		default:	// no return value
			break;
	}
	return 0L;
}

// setRunMethod: for external accessing/changing the run-method

void JITCodeAttribute::setRunMethod(unsigned long (*newRunMethod)(JITCodeAttribute *code, Frame *methodFrame)) {
	runMethod = newRunMethod;
}
