/*
 * File: JIT.cpp
 *
 * Implements the JIT-Compiler for JAmiga
 *
 * Version: 1.0
 * Author: Peter Werno
 */

#include <stdio.h>
#include <string.h>
#include <debug.h>

#include "Java.h"
#include "java_lang.h"
#include "JIT.h"
#include "Mnemonics.h"

#include "native/java/lang/reflect.h"

#ifdef DEBUG
#define D(x) x
#else
#define D(x)
#endif

JIT::JIT(JavaStream *streamLoader, ConstPoolItem **iConstPool, unsigned long iLength, Java *iParent) :
CodeAttribute(streamLoader, iConstPool, iLength, iParent) {
	methodPointer  = NULL;
	compiledMethod = NULL;
	inCompilation = 0;
	isCompiled    = 0;
	requireLocals = 0;
	compileFailed = 0;

	threshold	  = JIT_THRESHOLD;
	offset		  = 0;
	methodPointer = new unsigned char[threshold];
	if(methodPointer) {
		unsigned long ptrVal = (unsigned long)methodPointer;
		while(ptrVal & 0x03) {
			ptrVal++;
			offset++;
		}

		jitPos = offset;
	}

	pusherThreshold = 0;
	pusherPos = 0;
	myPushStack = new struct pusherType[JIT_PUSHER_THRESHOLD];
	if(myPushStack) {
		pusherThreshold = JIT_PUSHER_THRESHOLD;
	}

	checkerList = NULL;
}

JIT::~JIT() {
	if(methodPointer) delete[] methodPointer;
	if(myPushStack) delete[] myPushStack;
	struct addressChecker *myCheck = checkerList;
	while(myCheck) {
		struct addressChecker *next = myCheck->next;
		delete myCheck;
		myCheck = next;
	}
}

void JIT::resizeMethod() {
	Forbid();
	unsigned char *helper = new unsigned char[threshold + JIT_THRESHOLD];
	if(helper) {
		unsigned long ptrVal = (unsigned long)helper;
		int newOfs = 0;
		int i;
		while(ptrVal & 0x03) {
			ptrVal++;
			newOfs++;
		}

		for(i=offset; i<threshold; i++) {
			helper[newOfs + i - offset] = methodPointer[i];
		}

		jitPos += (newOfs - offset);
		for(i=0; i<pusherPos; i++) {
			myPushStack[i].jitOffset += (newOfs - offset);
		}

		offset = newOfs;
		threshold += JIT_THRESHOLD;
		delete[] methodPointer;
		methodPointer = helper;

		struct addressChecker *myChecker = checkerList;
		while(myChecker) {
			myChecker->jitPos += (newOfs - offset);
			myChecker = myChecker->next;
		}
	}
	Permit();
}

void JIT::addPusher(int type, unsigned long value, unsigned long jitOffset) {
	if(pusherPos < pusherThreshold) {
		myPushStack[pusherPos].type = type;
		myPushStack[pusherPos].value= value;
		myPushStack[pusherPos].jitOffset = jitOffset;
		pusherPos++;
	}
	else
		removePushers();	// Don't go overboard with optimisation!!!!
}

int JIT::howManyPushers() {
	return pusherPos;
}

struct pusherType *JIT::getPusher() {
	if(pusherPos > 0)
		return &myPushStack[--pusherPos];
	return NULL;
}

void JIT::addAddressChecker(unsigned long pc, unsigned long jitPos) {
	Forbid();
	struct addressChecker *newCheck = new struct addressChecker;
	if(newCheck) {
		newCheck->pc = pc;
		newCheck->jitPos = jitPos;
		newCheck->next = checkerList;

		checkerList = newCheck;
	}
	Permit();
}

void JIT::removePushers() {
	pusherPos = 0;
}

void JIT::putMethod(unsigned char a) {
	if(jitPos >= threshold) resizeMethod();
	methodPointer[jitPos++] = a;
}

void JIT::putMethod(unsigned char a, unsigned char b) {
	putMethod(a);
	putMethod(b);
}

void JIT::putMethod(unsigned char a, unsigned char b, unsigned char c, unsigned char d) {
	putMethod(a);
	putMethod(b);
	putMethod(c);
	putMethod(d);
}

void JIT::putMethod(unsigned char a, unsigned char b, unsigned char c, unsigned char d, unsigned char e, unsigned char f) {
	putMethod(a);
	putMethod(b);
	putMethod(c);
	putMethod(d);
	putMethod(e);
	putMethod(f);
}

void JIT::putMethod(unsigned char a, unsigned char b, unsigned char c, unsigned char d, unsigned char e, unsigned char f, unsigned char g, unsigned char h) {
	putMethod(a);
	putMethod(b);
	putMethod(c);
	putMethod(d);
	putMethod(e);
	putMethod(f);
	putMethod(g);
	putMethod(h);
}

void JIT::clearMethod() {
	compiledMethod = NULL;
	jitPos = offset;
}

unsigned long JIT::run(Frame *methodFrame) {
	if(!isCompiled && !compileFailed) compile();
	if(isCompiled) {
		Frame *parentFrame = methodFrame->getParent();
		methodFrame->get(requireLocals-1);
		unsigned long *locals = methodFrame->getLocals();
		unsigned long retVal = compiledMethod(locals, methodFrame);
		if(retVal != 0L) return retVal;
		switch(locals[0]) {
			case 1:	// only 32bit result
				parentFrame->push(locals[1]);
				break;
			case 2:	// 64bit result
				parentFrame->push(locals[1]);
				parentFrame->push(locals[2]);
				break;
			default:	// no return value
				break;
		}
		return 0L;
	}
	else {
		return CodeAttribute::run(methodFrame);
	}
}

#ifndef PPC

unsigned long jit_exception(char *excName) {
	Java *clRef = globalClassStack->getClass(excName);
	Frame *excFrame = globalFrameStack->getNewFrame(128,128,NULL, 0xFF000000L);
	if(!clRef || !excFrame) return 0L;
	unsigned long ref = clRef->instantiate();
	excFrame->push(ref);
	clRef->runMethod("<init>()", excFrame);
	globalFrameStack->removeFrame(excFrame);
	return ref;
}

unsigned long jit_invokeinterface(Frame *callerFrame, unsigned long specifierID, unsigned long objRef, ...) {
	return 0L;
}

unsigned long jit_invokespecial(Frame *callerFrame, unsigned long specifierID, unsigned long objRef, ...) {
	return 0L;
}

unsigned long jit_invokestatic(Frame *callerFrame, unsigned long specifierID, ...) {
	specifier *mySpec = globalMethodSpecStack->findSpecifier(specifierID);
	return 0L;
}

unsigned long jit_invokevirtual(unsigned long specifierID, unsigned long objRef, unsigned long retParam, unsigned long paramCount, unsigned long *params, Frame *methodFrame) {
	int i;
	ObjectInfo *objInf = globalObjectStack->getObjectInfo(objRef);
	if(!objInf) return jit_exception("java/lang/VirtualMachineError");
	Java *clRef = objInf->getClassHandler();
	if(!clRef) return jit_exception("java/lang/VirtualMachineError");
	struct specifier *spec = globalMethodSpecStack->findSpecifier(specifierID);
	if(!spec) return jit_exception("java/lang/NoSuchMethodException");

	// Copy parameters on methodFrame (where they need to be for interpreted mode)
	for(i=paramCount; i>=0; methodFrame->push(params[i--]));
	unsigned long retVal = clRef->runMethod(spec->specifierName, methodFrame);
	if(retVal != 0L) return retVal;
	// Copy parameters back on stack:
	for(i=0; i<retParam; i++) {
		params[paramCount - retParam + i + 1] = methodFrame->pop();
	}
}

unsigned long jit_getfield32(unsigned long specifierID, unsigned long objRef) {
	ObjectInfo *objInf = globalObjectStack->getObjectInfo(objRef);
	struct specifier *spec = globalFieldSpecStack->findSpecifier(specifierID);
	if(spec && objInf) {
		ObjectField *field = objInf->getField(spec->specifierName);
		if(field) {
//			D( kprintf("getfield32 : Field: %s, value: %ld\n", spec->specifierName, (int)field->getLong()) );
			return field->getLong();
		}
	}
	return 0L;
}

unsigned long jit_putfield32(unsigned long specifierID, unsigned long value, unsigned long objRef) {
	ObjectInfo *objInf = globalObjectStack->getObjectInfo(objRef);
	struct specifier *spec = globalFieldSpecStack->findSpecifier(specifierID);
	if(spec && objInf) {
		ObjectField *field = objInf->getField(spec->specifierName);
//		D( kprintf("putfield32 : Field: %s, value: %ld\n", spec->specifierName, (int)value) );
		if(field) field->setLong(value);
	}
	return 0L;
}

unsigned long jit_getstatic32(unsigned long fieldSpecifierID, Java *classRef) {
	struct specifier *flSpec = globalFieldSpecStack->findSpecifier(fieldSpecifierID);
	if(classRef) {
		ObjectField *field = classRef->getStaticField(flSpec->specifierName, "G");
		if(field) return field->getLong();
	}

	return 0L;
}

unsigned long jit_putstatic32(unsigned long fieldSpecifierID, Java *classRef, unsigned long value) {
	struct specifier *flSpec = globalFieldSpecStack->findSpecifier(fieldSpecifierID);
	if(classRef) {
		ObjectField *field = classRef->getStaticField(flSpec->specifierName, "G");
		if(field) field->setLong(value);
	}

	return 0L;
}

unsigned long jit_getfield64_hi(unsigned long specifierID, unsigned long objRef) {
	ObjectInfo *objInf = globalObjectStack->getObjectInfo(objRef);
	struct specifier *spec = globalFieldSpecStack->findSpecifier(specifierID);
	if(spec && objInf) {
		ObjectField *field = objInf->getField(spec->specifierName);
		if(field) {
			unsigned char *qwd = field->getQWord();
			return (((unsigned long)qwd[0])<<24) + (((unsigned long)qwd[1])<<16) + (((unsigned long)qwd[2])<<8) + ((unsigned long)qwd[3]);
		}
	}
	return 0L;
}

unsigned long jit_getfield64_lo(unsigned long specifierID, unsigned long objRef) {
	ObjectInfo *objInf = globalObjectStack->getObjectInfo(objRef);
	struct specifier *spec = globalFieldSpecStack->findSpecifier(specifierID);
	if(spec && objInf) {
		ObjectField *field = objInf->getField(spec->specifierName);
		if(field) {
			unsigned char *qwd = field->getQWord();
			return (((unsigned long)qwd[4])<<24) + (((unsigned long)qwd[5])<<16) + (((unsigned long)qwd[6])<<8) + ((unsigned long)qwd[7]);
		}
	}
	return 0L;
}

unsigned long jit_putfield64(unsigned long specifierID, unsigned long valueLo, unsigned long valueHi, unsigned long objRef) {
	ObjectInfo *objInf = globalObjectStack->getObjectInfo(objRef);
	struct specifier *spec = globalFieldSpecStack->findSpecifier(specifierID);
	if(spec && objInf) {
		ObjectField *field = objInf->getField(spec->specifierName);
		if(field) field->setQWord(valueHi, valueLo);
	}
	return 0L;
}

unsigned long jit_getstatic64_hi(unsigned long fieldSpecifierID, Java *classRef) {
	struct specifier *flSpec = globalFieldSpecStack->findSpecifier(fieldSpecifierID);
	if(classRef) {
		ObjectField *field = classRef->getStaticField(flSpec->specifierName, "G");
		if(field) {
			unsigned char *qwd = (unsigned char *)field->getQWord();
			return (((unsigned long)qwd[0])<<24) + (((unsigned long)qwd[1])<<16) + (((unsigned long)qwd[2])<<8) + ((unsigned long)qwd[3]);
		}
	}

	return 0L;
}

unsigned long jit_getstatic64_lo(unsigned long fieldSpecifierID, Java *classRef) {
	struct specifier *flSpec = globalFieldSpecStack->findSpecifier(fieldSpecifierID);
	if(classRef) {
		ObjectField *field = classRef->getStaticField(flSpec->specifierName, "G");
		if(field) {
			unsigned char *qwd = (unsigned char *)field->getQWord();
			return (((unsigned long)qwd[4])<<24) + (((unsigned long)qwd[5])<<16) + (((unsigned long)qwd[6])<<8) + ((unsigned long)qwd[7]);
		}
	}

	return 0L;
}

unsigned long jit_putstatic64(unsigned long fieldSpecifierID, Java *classRef, unsigned long valueLo, unsigned long valueHi) {
	struct specifier *flSpec = globalFieldSpecStack->findSpecifier(fieldSpecifierID);
	if(classRef) {
		ObjectField *field = classRef->getStaticField(flSpec->specifierName, "G");
		if(field) field->setQWord(valueHi, valueLo);
	}

	return 0L;
}

unsigned long jit_new(Java *clRef) {
	if(clRef) return clRef->instantiate();
	return 0L;
}

unsigned long jit_getarray(unsigned long index, unsigned long arrRef) {
	unsigned char *content = NULL;
	unsigned short *contents = NULL;
	unsigned long *contentl = NULL;
	unsigned long type = NULL;
	unsigned long size = 0L;
	ObjectInfo *objInf = globalObjectStack->getObjectInfo(arrRef);
	if(!objInf) return jit_exception("java/lang/NullPointerException");
	ObjectField *field = objInf->getField("<content>");
	if(field) content = (unsigned char *)field->getGeneric();
	field = objInf->getField("<size>");
	if(field) size = field->getLong();
	field = objInf->getField("<type>");
	if(field) type = field->getLong();

	if(index>=size) return jit_exception("java/lang/ArrayIndexOutOfBoundsException");
	if(!content) return jit_exception("java/lang/NullPointerException");
	switch(type) {
		case JAVA_ARRAY_BYTE:
		case JAVA_ARRAY_BOOLEAN:
			*((unsigned long *)&arrRef) = (signed long)((signed char)content[index]);
			return 1L;

		case JAVA_ARRAY_CHAR:
			contents = (unsigned short *)content;
			*((unsigned long *)&arrRef) = contents[index];
			return 1L;

		case JAVA_ARRAY_SHORT:
			contents = (unsigned short *)content;
			*((unsigned long *)&arrRef) = (signed long)((signed short)contents[index]);
			return 1L;

		case JAVA_ARRAY_FLOAT:
		case JAVA_ARRAY_INT:
		case JAVA_ARRAY_REF:
			contentl = (unsigned long *)content;
			*((unsigned long *)&arrRef) = contentl[index];
			return 1L;

		case JAVA_ARRAY_DOUBLE:
		case JAVA_ARRAY_LONG:
			contentl = (unsigned long *)content;
			*((unsigned long *)&arrRef) = contentl[(index * 2L)];
			*((unsigned long *)&index)  = contentl[(index * 2L)+1L];
			return 2L;
	}
	return 0L;
}

void JIT::compile() {
	if(!methodPointer) return;

	unsigned long *jumpTable = new unsigned long[codeLength];
	if(!jumpTable) {
		compileFailed = 1;
		return;
	}
	for(int i=0; i<codeLength; jumpTable[i++] = 0L);

	requireLocals = 3;
	if(requireLocals < maxLocals) requireLocals = maxLocals;

	// Write intro (basically create stack frame and
	// load locals-pointer to A0:
	putMethod(0x48, 0xE7, 0x7F, 0xFE); // MOVEM D0-A7, -(A7)
	putMethod(0x4E, 0x55, 0x00, 0x00); // LINK.W A5, 0x0000
	putMethod(0x20, 0x6D, 0x00, 0x40); // MOVE.L 64(A5), A0

	unsigned long pc = 0;
	int wide = 0;
	unsigned long addr, addr2;
	while(pc < codeLength) {
		D(
		if(debug) {
			kprintf("PC: %ld, op: %s\n", (int)pc, mnemonics[code[pc]])
		}
		);
		jumpTable[pc] = jitPos - offset;

		// Check Address-checker-list:
		struct addressChecker *myCheck = checkerList;
		if(myCheck) {
			while(myCheck->next) {
				if(pc == myCheck->next->pc) {
					addr = jitPos - myCheck->next->jitPos;
					methodPointer[myCheck->next->jitPos]   = ((addr & 0xFF000000L) >> 24);
					methodPointer[myCheck->next->jitPos+1] = ((addr & 0x00FF0000L) >> 16);
					methodPointer[myCheck->next->jitPos+2] = ((addr & 0x0000FF00L) >>  8);
					methodPointer[myCheck->next->jitPos+3] = ((addr & 0x000000FFL));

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
					addr = jitPos - myCheck->jitPos;
					methodPointer[myCheck->jitPos]   = ((addr & 0xFF000000L) >> 24);
					methodPointer[myCheck->jitPos+1] = ((addr & 0x00FF0000L) >> 16);
					methodPointer[myCheck->jitPos+2] = ((addr & 0x0000FF00L) >>  8);
					methodPointer[myCheck->jitPos+3] = ((addr & 0x000000FFL));

					struct addressChecker *help = myCheck->next;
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
				addPusher(PUSHER_TYPE_CONST, 0xFF000000L, jitPos);
				putMethod(0x2F, 0x3C, 0xFF, 0x00, 0x00, 0x00);	// MOVE.L #$FF000000, -(A7)
				pc++;
				break;
			case 0x02:	// iconst_m1
				addPusher(PUSHER_TYPE_CONST, -1L, jitPos);
				putMethod(0x70, 0xFF);	// MOVEQ #-1, D0
				putMethod(0x2F, 0x00);	// MOVE.L D0, -(A7)
				pc++;
				break;
			case 0x03:	// iconst_0
				addPusher(PUSHER_TYPE_CONST, 0L, jitPos);
				putMethod(0x70, 0x00);	// MOVEQ #0, D0
				putMethod(0x2F, 0x00);	// MOVE.L D0, -(A7)
				pc++;
				break;
			case 0x04:	// iconst_1
				addPusher(PUSHER_TYPE_CONST, 1L, jitPos);
				putMethod(0x70, 0x01);	// MOVEQ #1, D0
				putMethod(0x2F, 0x00);	// MOVE.L D0, -(A7)
				pc++;
				break;
			case 0x05:	// iconst_2
				addPusher(PUSHER_TYPE_CONST, 2L, jitPos);
				putMethod(0x70, 0x02);	// MOVEQ #2, D0
				putMethod(0x2F, 0x00);	// MOVE.L D0, -(A7)
				pc++;
				break;
			case 0x06:	// iconst_3
				addPusher(PUSHER_TYPE_CONST, 3L, jitPos);
				putMethod(0x70, 0x03);	// MOVEQ #3, D0
				putMethod(0x2F, 0x00);	// MOVE.L D0, -(A7)
				pc++;
				break;
			case 0x07:	// iconst_4
				addPusher(PUSHER_TYPE_CONST, 4L, jitPos);
				putMethod(0x70, 0x04);	// MOVEQ #4, D0
				putMethod(0x2F, 0x00);	// MOVE.L D0, -(A7)
				pc++;
				break;
			case 0x08:	// iconst_5
				addPusher(PUSHER_TYPE_CONST, 5L, jitPos);
				putMethod(0x70, 0x05);	// MOVEQ #5, D0
				putMethod(0x2F, 0x00);	// MOVE.L D0, -(A7)
				pc++;
				break;
			case 0x09:	// lconst_0
				addPusher(PUSHER_TYPE_CONST, 0L, jitPos);
				addPusher(PUSHER_TYPE_CONST, 0L, jitPos);
				putMethod(0x70, 0x00);	// MOVEQ #0, D0
				putMethod(0x2F, 0x00);	// MOVE.L D0, -(A7)
				putMethod(0x2F, 0x00);	// MOVE.L D0, -(A7)
				pc++;
				break;
			case 0x0A:	// lconst_1
				addPusher(PUSHER_TYPE_CONST, 0L, jitPos);
				addPusher(PUSHER_TYPE_CONST, 1L, jitPos);
				putMethod(0x70, 0x00);	// MOVEQ #0, D0
				putMethod(0x2F, 0x00);	// MOVE.L D0, -(A7)
				putMethod(0x70, 0x01);	// MOVEQ #1, D0
				putMethod(0x2F, 0x00);	// MOVE.L D0, -(A7)
				pc++;
				break;

				// COME BACK !!! SOME FLOAT/DOUBLE MISSING HERE !!!

			case 0x10:	// bipush
				addPusher(PUSHER_TYPE_CONST, (signed long)((signed char)code[pc+1]), jitPos);
				putMethod(0x70, code[pc+1]);	// MOVEQ #(val), D0
				putMethod(0x2F, 0x00);	// MOVE.L D0, -(A7)
				pc+=2;
				break;
			case 0x11:	// sipush
				addPusher(PUSHER_TYPE_CONST, (signed long)((signed short)((((unsigned short)code[pc+1]) << 8) + ((unsigned short)code[pc+2]))), jitPos);
				if((code[pc+1] & 0x80) == 0x80)
					putMethod(0x2F, 0x3C, 0xFF, 0xFF, code[pc+1], code[pc+2]);	// MOVE.L #(val), -(A7)
				else
					putMethod(0x2F, 0x3C, 0x00, 0x00, code[pc+1], code[pc+2]);	// MOVE.L #(val), -(A7)
				pc+=3;
				break;
			case 0x12:	// ldc
			case 0x13:	// ldc_w
				removePushers();
				if(code[pc] == 0x13)
					addr = (((unsigned long)code[pc+1])<<8) + ((unsigned long)code[pc+2]);
				else
					addr = ((unsigned long)code[pc+1]);

				if(constPool[addr]->isInteger() || constPool[addr]->isFloat()) {
					// Push 32 bit:
					addr = constPool[addr]->getLong();
					putMethod(0x2F, 0x3C, ((addr & 0xFF000000L)>>24), ((addr & 0x00FF0000L)>>16), ((addr & 0x0000FF00L)>>8), (addr&0x000000FFL));	// MOVE.L #val, -(A7)
				}
				else if(constPool[addr]->isDouble() || constPool[addr]->isLong()) {
					// Push 64 bit:
					char *helper = constPool[addr]->getQWord();
					putMethod(0x2F, 0x3C, helper[0], helper[1], helper[2], helper[3]);	// MOVE.L #val, -(A7)
					putMethod(0x2F, 0x3C, helper[4], helper[5], helper[6], helper[7]);	// MOVE.L #val, -(A7)
				}
				else if(constPool[addr]->isString()) {
					D( kprintf("STRING VALUE!\n") );
					compileFailed = 1;
					return;

					// COME BACK !!!!
					// This somehow causes severe crashes
					// I don't know why though!

					addr = constPool[addr]->getWord();
					if(constPool[addr]->isUtf8()) {

						// Create String
						JString *sClass = (JString *)globalClassStack->getClass("java/lang/String");
						if(!sClass) {
							D( kprintf("Cannot create String Class!\n") );
							compileFailed = 1;
							return;
						}
						D( kprintf("String-Class IS THERE !\n") );
						unsigned long ref = sClass->instantiate();
						D( kprintf("Object created, Reference: %ld\n", (int)ref) );
						D( kprintf("FILL: %s\n", constPool[addr]->getCString()) );
						sClass->initStringFromConst(ref, constPool[addr]);
						D( kprintf("Filled!\n") );

						// Now make sure it doesn't get garbage collected
/*						unsigned long addr2 = parent->getClassObject();
						ObjectInfo *objInf = globalObjectStack->getObjectInfo(addr2);
						char *fieldName = new char[128];
						if(objInf && fieldName) {
							Forbid();
							sprintf(fieldName, "<constpool%i>", (int)addr);
							Permit();
							objInf->addField(fieldName, "I");
							ObjectField *field = objInf->getField(fieldName);
							if(field) {
								field->setLong(ref);
							}
							if(fieldName) delete[] fieldName;
						} */

						// and finally, push the value to the stack
						putMethod(0x2F, 0x3C, ((ref & 0xFF000000L)>>24), ((ref & 0x00FF0000L)>>16), ((ref & 0x0000FF00L)>>8), (ref&0x000000FFL));	// MOVE.L #ref, -(A7)
					}
				}
				else {
					D( kprintf("COMPILE FAILED \n") );
					isCompiled = 0;
					compileFailed = 1;
					clearMethod();
					return;
				}

				if(code[pc] == 0x13)
					pc+=3;
				else
					pc+=2;
				break;
			case 0x14:	// ldc2_w
				addr = (((unsigned long)code[pc+1])<<8) + ((unsigned long)code[pc+2]);
				if(constPool[addr]->isLong() || constPool[addr]->isDouble()) {
					// Push 32 bit:
					unsigned long addr2 = constPool[addr]->getLong();
					putMethod(0x2F, 0x3C, ((addr2 & 0xFF000000L)>>24), ((addr2 & 0x00FF0000L)>>16), ((addr2 & 0x0000FF00L)>>8), (addr2&0x000000FFL));	// MOVE.L #valHi, -(A7)
					addr2 = constPool[addr+1]->getLong();
					putMethod(0x2F, 0x3C, ((addr2 & 0xFF000000L)>>24), ((addr2 & 0x00FF0000L)>>16), ((addr2 & 0x0000FF00L)>>8), (addr2&0x000000FFL));	// MOVE.L #valLo, -(A7)
				}
				else {
					D( kprintf("COMPILE FAILED \n") );
					isCompiled = 0;
					compileFailed = 1;
					clearMethod();
					return;
				}
				pc+=3;
				break;
			case 0x15:	// iload
			case 0x17:	// fload
			case 0x19:	// aload
				if(wide)
					addr = (((unsigned short)code[pc+1])<<8) + ((unsigned short)code[pc+2]);
				else
					addr = ((unsigned short)code[pc+1]);
				addPusher(PUSHER_TYPE_VAR, addr, jitPos);
				putMethod(0x2F, 0x28, (((4*addr) & 0xFF00) >> 8), ((4*addr) & 0x00FF));	// MOVE.L val(A0),-(A7)
				pc+=2+wide;
				break;
			case 0x16:	// lload
			case 0x18:	// dload
				if(wide)
					addr = (((unsigned short)code[pc+1])<<8) + ((unsigned short)code[pc+2]);
				else
					addr = ((unsigned short)code[pc+1]);
				addPusher(PUSHER_TYPE_VAR, addr, jitPos);
				addPusher(PUSHER_TYPE_VAR, addr+1, jitPos);
				putMethod(0x2F, 0x28, (((4*addr) & 0xFF00) >> 8), ((4*addr) & 0x00FF));	// MOVE.L val(A0),-(A7)
				putMethod(0x2F, 0x28, (((4*addr+4) & 0xFF00) >> 8), ((4*addr+4) & 0x00FF));	// MOVE.L val(A0),-(A7)
				pc+=2+wide;
				break;
			case 0x1A:	// iload_0
			case 0x22:	// fload_0
			case 0x2A:	// aload_0
				addPusher(PUSHER_TYPE_VAR, 0L, jitPos);
				putMethod(0x2F, 0x10);	// MOVE.L (A0), -(A7)
				pc++;
				break;
			case 0x1B:	// iload_1
			case 0x23:	// fload_1
			case 0x2B:	// aload_1
				addPusher(PUSHER_TYPE_VAR, 1L, jitPos);
				putMethod(0x2F, 0x28, 0x00, 0x04);	// MOVE.L 4(A0), -(A7)
				pc++;
				break;
			case 0x1C:	// iload_2
			case 0x24:	// fload_2
			case 0x2C:	// aload_2
				addPusher(PUSHER_TYPE_VAR, 2L, jitPos);
				putMethod(0x2F, 0x28, 0x00, 0x08);	// MOVE.L 8(A0), -(A7)
				pc++;
				break;
			case 0x1D:	// iload_3
			case 0x25:	// fload_3
			case 0x2D:	// aload_3
				addPusher(PUSHER_TYPE_VAR, 3L, jitPos);
				putMethod(0x2F, 0x28, 0x00, 0x0C);	// MOVE.L 12(A0), -(A7)
				pc++;
				break;
			case 0x1E:	// lload_0
			case 0x26:	// dload_0
				addPusher(PUSHER_TYPE_VAR, 0L, jitPos);
				addPusher(PUSHER_TYPE_VAR, 1L, jitPos);
				putMethod(0x2F, 0x10);	// MOVE.L (A0), -(A7)
				putMethod(0x2F, 0x28, 0x00, 0x04);	// MOVE.L 4(A0), -(A7)
				pc++;
				break;
			case 0x1F:	// lload_1
			case 0x27:	// dload_1
				addPusher(PUSHER_TYPE_VAR, 1L, jitPos);
				addPusher(PUSHER_TYPE_VAR, 2L, jitPos);
				putMethod(0x2F, 0x28, 0x00, 0x04);	// MOVE.L 4(A0), -(A7)
				putMethod(0x2F, 0x28, 0x00, 0x08);	// MOVE.L 8(A0), -(A7)
				pc++;
				break;
			case 0x20:	// lload_2
			case 0x28:	// dload_2
				addPusher(PUSHER_TYPE_VAR, 2L, jitPos);
				addPusher(PUSHER_TYPE_VAR, 3L, jitPos);
				putMethod(0x2F, 0x28, 0x00, 0x08);	// MOVE.L 8(A0), -(A7)
				putMethod(0x2F, 0x28, 0x00, 0x0C);	// MOVE.L 12(A0), -(A7)
				pc++;
				break;
			case 0x21:	// lload_3
			case 0x29:	// dload_3
				addPusher(PUSHER_TYPE_VAR, 3L, jitPos);
				addPusher(PUSHER_TYPE_VAR, 4L, jitPos);
				putMethod(0x2F, 0x28, 0x00, 0x0C);	// MOVE.L 12(A0), -(A7)
				putMethod(0x2F, 0x28, 0x00, 0x10);	// MOVE.L 16(A0), -(A7)
				pc++;
				break;

			//	case 0x2E: // COME BACK !!!! iaload and
			// other ARRAY LOADERS !!!

			case 0x36:	// istore
			case 0x38:	// fstore
			case 0x3A:	// astore
				if(wide)
					addr = (((unsigned short)code[pc+1])<<8) + ((unsigned short)code[pc+2]);
				else
					addr = ((unsigned short)code[pc+1]);

				removePushers();

				putMethod(0x21, 0x5F, (((addr*4) & 0xFF00) >> 8), ((addr*4) & 0x00FF));	// MOVE.L (A7)+, val(A0)
				pc+=2+wide;
				break;
			case 0x37:	// lstore
			case 0x39:	// dstore
				if(wide)
					addr = (((unsigned short)code[pc+1])<<8) + ((unsigned short)code[pc+2]);
				else
					addr = ((unsigned short)code[pc+1]);

				removePushers();

				putMethod(0x21, 0x5F, ((((addr+1)*4) & 0xFF00) >> 8), (((addr+1)*4) & 0x00FF));	// MOVE.L (A7)+, val+4(A0)
				putMethod(0x21, 0x5F, (((addr*4) & 0xFF00) >> 8), ((addr*4) & 0x00FF));	// MOVE.L (A7)+, val(A0)
				pc+=2+wide;
				break;
			case 0x3B:	// istore_0
			case 0x43:	// fstore_0
			case 0x4B:	// astore_0
				removePushers();
				putMethod(0x20, 0x9F);	// MOVE-L (A7)+, (A0)
				pc++;
				break;
			case 0x3C:	// istore_1
			case 0x44:	// fstore_1
			case 0x4C:	// astore_1
				removePushers();
				putMethod(0x21, 0x5F, 0x00, 0x04);	// MOVE.L (A7)+, 4(A0)
				pc++;
				break;
			case 0x3D:	// istore_2
			case 0x45:	// fstore_2
			case 0x4D:	// astore_2
				removePushers();
				putMethod(0x21, 0x5F, 0x00, 0x08);	// MOVE.L (A7)+, 8(A0)
				pc++;
				break;
			case 0x3E:	// istore_3
			case 0x46:	// fstore_3
			case 0x4E:	// astore_3
				removePushers();
				putMethod(0x21, 0x5F, 0x00, 0x0C);	// MOVE.L (A7)+, 12(A0)
				pc++;
				break;
			case 0x3F:	// lstore_0
			case 0x47:	// dstore_0
				removePushers();
				putMethod(0x21, 0x5F, 0x00, 0x04);	// MOVE.L (A7)+, 4(A0)
				putMethod(0x20, 0x9F);					// MOVE.L (A7)+, (A0)
				pc++;
				break;
			case 0x40:	// lstore_1
			case 0x48:	// dstore_1
				removePushers();
				putMethod(0x21, 0x5F, 0x00, 0x08);	// MOVE.L (A7)+, 8(A0)
				putMethod(0x20, 0x5F, 0x00, 0x04);	// MOVE.L (A7)+, 4(A0)
				pc++;
				break;
			case 0x41:	// lstore_2
			case 0x49:	// dstore_2
				removePushers();
				putMethod(0x21, 0x5F, 0x00, 0x0C);	// MOVE.L (A7)+, 12(A0)
				putMethod(0x20, 0x5F, 0x00, 0x08);	// MOVE.L (A7)+, 8(A0)
				pc++;
				break;
			case 0x42:	// lstore_3
			case 0x4A:	// dstore_3
				removePushers();
				putMethod(0x21, 0x5F, 0x00, 0x10);	// MOVE.L (A7)+, 16(A0)
				putMethod(0x20, 0x5F, 0x00, 0x0C);	// MOVE.L (A7)+, 12(A0)
				pc++;
				break;

			// case 0x4F:	COME BACK !!!! iastore
			// and other array-operations

			case 0x57:	// pop
				getPusher();
				putMethod(0x58, 0x4F);	// ADDQ.W #4, A7
				pc++;
				break;
			case 0x58:	// pop2
				getPusher();
				getPusher();
				putMethod(0x58, 0x4F);	// ADDQ.W #4, A7
				putMethod(0x58, 0x4F);	// ADDQ.W #4, A7
				pc++;
				break;
			case 0x59:	// dup
				removePushers();
				putMethod(0x2F, 0x17);	// MOVE.L (A7), -(A7)
				pc++;
				break;
			case 0x5A:	// dup_x1
				removePushers();
				putMethod(0x20, 0x1F);	// MOVE.L (A7)+, D0
				putMethod(0x22, 0x1F);	// MOVE.L (A7)+, D1
				putMethod(0x2F, 0x00);	// MOVE.L D0, -(A7)
				putMethod(0x2F, 0x01);	// MOVE.L D1, -(A7)
				putMethod(0x2F, 0x00);	// MOVE.L D0, -(A7)
				pc++;
				break;
			case 0x5B:	// dup_x2
				removePushers();
				putMethod(0x20, 0x1F);	// MOVE.L (A7)+, D0
				putMethod(0x22, 0x1F);	// MOVE.L (A7)+, D1
				putMethod(0x24, 0x1F);	// MOVE.L (A7)+, D2
				putMethod(0x2F, 0x00);	// MOVE.L D0, -(A7)
				putMethod(0x2F, 0x02);	// MOVE.L D2, -(A7)
				putMethod(0x2F, 0x01);	// MOVE.L D1, -(A7)
				putMethod(0x2F, 0x00);	// MOVE.L D0, -(A7)
				pc++;
				break;
			case 0x5C:	// dup2
				removePushers();
				putMethod(0x20, 0x1F);	// MOVE.L (A7)+, D0
				putMethod(0x22, 0x1F);	// MOVE.L (A7)+, D1
				putMethod(0x2F, 0x01);	// MOVE.L D1, -(A7)
				putMethod(0x2F, 0x00);	// MOVE.L D0, -(A7)
				putMethod(0x2F, 0x01);	// MOVE.L D1, -(A7)
				putMethod(0x2F, 0x00);	// MOVE.L D0, -(A7)
				pc++;
				break;
			case 0x5D:	// dup2_x1
				removePushers();
				putMethod(0x20, 0x1F);	// MOVE.L (A7)+, D0
				putMethod(0x22, 0x1F);	// MOVE.L (A7)+, D1
				putMethod(0x24, 0x1F);	// MOVE.L (A7)+, D2
				putMethod(0x2F, 0x01);	// MOVE.L D1, -(A7)
				putMethod(0x2F, 0x00);	// MOVE.L D0, -(A7)
				putMethod(0x2F, 0x02);	// MOVE.L D2, -(A7)
				putMethod(0x2F, 0x01);	// MOVE.L D1, -(A7)
				putMethod(0x2F, 0x00);	// MOVE.L D0, -(A7)
				pc++;
				break;
			case 0x5E:	// dup2_x2
				removePushers();
				putMethod(0x20, 0x1F);	// MOVE.L (A7)+, D0
				putMethod(0x22, 0x1F);	// MOVE.L (A7)+, D1
				putMethod(0x24, 0x1F);	// MOVE.L (A7)+, D2
				putMethod(0x26, 0x1F);	// MOVE.L (A7)+, D3
				putMethod(0x2F, 0x01);	// MOVE.L D1, -(A7)
				putMethod(0x2F, 0x00);	// MOVE.L D0, -(A7)
				putMethod(0x2F, 0x03);	// MOVE.L D3, -(A7)
				putMethod(0x2F, 0x02);	// MOVE.L D2, -(A7)
				putMethod(0x2F, 0x01);	// MOVE.L D1, -(A7)
				putMethod(0x2F, 0x00);	// MOVE.L D0, -(A7)
				pc++;
				break;
			case 0x5F:	// swap
				removePushers();
				putMethod(0x20, 0x1F);	// MOVE.L (A7)+, D0
				putMethod(0x22, 0x1F);	// MOVE.L (A7)+, D1
				putMethod(0x2F, 0x00);	// MOVE.L D0, -(A7)
				putMethod(0x2F, 0x01);	// MOVE.L D1, -(A7)
				pc++;
				break;
			case 0x60:	// iadd
				removePushers();
				putMethod(0x20, 0x1F);	// MOVE.L (A7)+, D0
				putMethod(0xD1, 0x97);	// ADD.L D0, (A7)
				pc++;
				break;
			case 0x61:	// ladd
				removePushers();
				putMethod(0x20, 0x1F);	// MOVE.L (A7)+, D0
				putMethod(0x22, 0x1F);	// MOVE.L (A7)+, D1
				putMethod(0x24, 0x2F, 0x00, 0x04);	// MOVE.L 4(A7), D2
				putMethod(0xD1, 0x97);	// ADD.L D0, (A7)
				putMethod(0xD5, 0x81);	// ADDX.L D1, D2
				putMethod(0x2F, 0x42, 0x00, 0x04);	// MOVE.L D2, 4(A7)
				pc++;
				break;
			// case 0x62:	// fadd	COME BACK !!!!
			// case 0x63:	// dadd	COME BACK !!!!
			case 0x64:	// isub
				removePushers();
				putMethod(0x20, 0x1F);	// MOVE.L (A7)+, D0
				putMethod(0x22, 0x1F);	// MOVE.L (A7)+, D1
				putMethod(0x92, 0x80);	// SUB.L D0, D1
				putMethod(0x2F, 0x01);	// MOVE.L D1, -(A7)
				pc++;
				break;
			case 0x65:	// lsub	COME BACK ????
				removePushers();
				putMethod(0x20, 0x1F);	// MOVE.L (A7)+, D0
				putMethod(0x22, 0x1F);	// MOVE.L (A7)+, D1
				putMethod(0x24, 0x2F, 0x00, 0x04);	// MOVE.L 4(A7), D2
				putMethod(0x91, 0x97);	// SUB.L D0, (A7)
				putMethod(0x95, 0x81);	// SUBX.L D1, D2
				putMethod(0x2F, 0x42, 0x00, 0x04);	// MOVE.L D2, 4(A7)
				pc++;
				break;
			// case 0x66:	// fsub	COME BACK !!!!
			// case 0x67:	// dsub	COME BACK !!!!
			case 0x68:	// imul
				removePushers();
				putMethod(0x20, 0x1F);	// MOVE.L (A7)+, D0
				putMethod(0x4C, 0x17, 0x08, 0x00);	// MULS.L (A7), D0
				putMethod(0x2E, 0x80);	// MOVE.L D0, (A7)
				pc++;
				break;
			// case 0x69:	// lmul	COME BACK !!!!
			// case 0x6A:	// fmul	COME BACK !!!!
			// case 0x6B:	// dmul	COME BACK !!!!
			case 0x6C:	// idiv
				removePushers();
				putMethod(0x20, 0x1F);	// 1) MOVE.L (A7)+, D0
				putMethod(0x22, 0x1F);	// 2) MOVE.L (A7)+, D1
				putMethod(0x0C, 0x80, 0x00, 0x00, 0x00, 0x00);	// 3) CMPI.L #$0, D0
				putMethod(0x67, 0x08);	// 4) BEQ 8
				putMethod(0x4C, 0x40, 0x18, 0x02);	// 5) DIVS.L D0, D1
				putMethod(0x2F, 0x01);	// 6) MOVE.L D1, -(A7)
				putMethod(0x60, 0x1C);	// 7) BRA 15 (next op)
				addr = (unsigned long)"java/lang/ArithmeticException";
				putMethod(0x2F, 0x3C, ((addr & 0xFF000000L) >> 24), ((addr & 0x00FF0000L) >> 16), ((addr & 0x0000FF00L) >> 8), (addr & 0x000000FFL));	// 8) MOVE.L #addr, -(A7)
				addr = (unsigned long)&jit_exception;
				putMethod(0x24, 0x7C, ((addr & 0xFF000000L)>>24), ((addr & 0x00FF0000L)>>16), ((addr & 0x0000FF00L)>>8), (addr&0x000000FFL));	// 9) MOVEA.L #addr, A2
				putMethod(0x4E, 0x92);	// 10) JSR (A2)
				putMethod(0x20, 0xBC, 0x00, 0x00, 0x00, 0x00);	// 11) MOVE.L #$0, (A0)
				putMethod(0x4E, 0x5D);	// 12) UNLK A5
				putMethod(0x4C, 0xDF, 0x7F, 0xFE);	// 13) MOVEM (A7)+, D0-A7
				putMethod(0x4E, 0x75);	// 14) RTS
				pc++;
				break;
			// case 0x6D:	// ldiv	COME BACK !!!!
			// case 0x6E:	// fdiv	COME BACK !!!!
			// case 0x6F:	// ddiv	COME BACK !!!!
			case 0x70:	// irem
				removePushers();
				putMethod(0x20, 0x1F);	// MOVE.L (A7)+, D0
				putMethod(0x22, 0x1F);	// MOVE.L (A7)+, D1
				putMethod(0x0C, 0x80, 0x00, 0x00, 0x00, 0x00);	// 3) CMPI.L #$0, D0
				putMethod(0x67, 0x08);	// 4) BEQ 8
				putMethod(0x4C, 0x40, 0x18, 0x02);	// DIVS.L D0, D1 (rem.->D2)
				putMethod(0x2F, 0x02);	// MOVE.L D2, -(A7)
				putMethod(0x60, 0x1C);	// 7) BRA 15 (next op)
				addr = (unsigned long)"java/lang/ArithmeticException";
				putMethod(0x2F, 0x3C, ((addr & 0xFF000000L) >> 24), ((addr & 0x00FF0000L) >> 16), ((addr & 0x0000FF00L) >> 8), (addr & 0x000000FFL));	// 8) MOVE.L #addr, -(A7)
				addr = (unsigned long)&jit_exception;
				putMethod(0x24, 0x7C, ((addr & 0xFF000000L)>>24), ((addr & 0x00FF0000L)>>16), ((addr & 0x0000FF00L)>>8), (addr&0x000000FFL));	// 9) MOVEA.L #addr, A2
				putMethod(0x4E, 0x92);	// 10) JSR (A2)
				putMethod(0x20, 0xBC, 0x00, 0x00, 0x00, 0x00);	// 11) MOVE.L #$0, (A0)
				putMethod(0x4E, 0x5D);	// 12) UNLK A5
				putMethod(0x4C, 0xDF, 0x7F, 0xFE);	// 13) MOVEM (A7)+, D0-A7
				putMethod(0x4E, 0x75);	// 14) RTS
				pc++;
				break;
			// case 0x71:	// lrem	COME BACK !!!!
			// case 0x72:	// frem	COME BACK !!!!
			// case 0x73:	// drem	COME BACK !!!!
			case 0x74:	// ineg
				removePushers();
				putMethod(0x44, 0x97);	// NEG.L (A7)
				pc++;
				break;
			case 0x75:	// lneg
				removePushers();
				putMethod(0x20, 0x1F);	// MOVE.L (A7)+, D0	(LO)
				putMethod(0x22, 0x1F);	// MOVE.L (A7)+, D1	(HI)
				putMethod(0x0A, 0x80, 0xFF, 0xFF, 0xFF, 0xFF);	// EORI.L #-1, D0
				putMethod(0x0A, 0x81, 0xFF, 0xFF, 0xFF, 0xFF);	// EORI.L #-1, D1
				putMethod(0x52, 0x80);	// ADDQ.L #1, D0
				putMethod(0x74, 0x00);	// MOVEQ.L #0, D2
				putMethod(0xD3, 0x82);	// ADDX.L D2, D1
				putMethod(0x2F, 0x01);	// MOVE.L D1, -(A7) (HI)
				putMethod(0x2F, 0x00);	// MOVE.L D0, -(A7) (LO)
				pc++;
				break;
			// case 0x76:	// fneg	COME BACK !!!!
			// case 0x77:	// dneg	COME BACK !!!!
			case 0x78:	// ishl
				removePushers();
				putMethod(0x20, 0x1F);	// MOVE.L (A7)+, D0
				putMethod(0x22, 0x1F);	// MOVE.L (A7)+, D1
				putMethod(0x02, 0x80, 0x00, 0x00, 0x00, 0x1F);	// AND $1F, D0
				putMethod(0xE1, 0xB9);	// ROL D0, D1
				putMethod(0x2F, 0x01);	// MOVE.L D1, -(A7)
				pc++;
				break;
			// case 0x79:	// lshl	COME BACK !!!!
/*			case 0x7A:	// ishr COME BACK !!!!
				removePushers();
				putMethod(0x20, 0x1F);	// MOVE.L (A7)+, D0
				putMethod(0x22, 0x1F);	// MOVE.L (A7)+, D1
				putMethod(0x02, 0x80, 0x00, 0x00, 0x00, 0x1F);	// AND $1F, D0
				putMethod(0xE0, 0xB9);	// ROR D0, D1
				putMethod(0x2F, 0x01);	// MOVE.L D1, -(A7)
				pc++; */
				// COME BACK !!!! This is incorrect
				// it should be sign-extended shifting !!!!
				break;
			// case 0x7B:	// lshr	COME BACK !!!!
			case 0x7C:	// iushr
				removePushers();
				putMethod(0x20, 0x1F);	// MOVE.L (A7)+, D0
				putMethod(0x22, 0x1F);	// MOVE.L (A7)+, D1
				putMethod(0x02, 0x80, 0x00, 0x00, 0x00, 0x1F);	// AND $1F, D0
				putMethod(0xE0, 0xB9);	// ROR D0, D1
				putMethod(0x2F, 0x01);	// MOVE.L D1, -(A7)
				pc++;
				break;
			// case 0x7D:	// lushr	COME BACK !!!!
			case 0x7E:	// iand
				removePushers();
				putMethod(0x20, 0x1F);	// MOVE.L (A7)+, D0
				putMethod(0xC1, 0x97);	// AND.L D0, (A7)
				pc++;
				break;
			case 0x7F:	// land
				removePushers();
				putMethod(0x20, 0x1F);	// MOVE.L (A7)+, D0
				putMethod(0x22, 0x1F);	// MOVE.L (A7)+, D1
				putMethod(0xC1, 0x97);	// AND.L D0, (A7)
				putMethod(0xC3, 0xAF, 0x00, 0x04);	// AND.L D1, 4(A7)
				pc++;
				break;
			case 0x80:	// ior
				removePushers();
				putMethod(0x20, 0x1F);	// MOVE.L (A7)+, D0
				putMethod(0x81, 0x97);	// OR.L D0, (A7)
				pc++;
				break;
			case 0x81:	// lor
				removePushers();
				putMethod(0x20, 0x1F);	// MOVE.L (A7)+, D0
				putMethod(0x22, 0x1F);	// MOVE.L (A7)+, D1
				putMethod(0x81, 0x97);	// OR.L D0, (A7)
				putMethod(0x83, 0xAF, 0x00, 0x04);	// OR.L D1, 4(A7)
				pc++;
				break;
			case 0x82:	// ixor
				removePushers();
				putMethod(0x20, 0x1F);	// MOVE.L (A7)+, D0
				putMethod(0xB1, 0x97);	// EOR.L D0, (A7)
				pc++;
				break;
			case 0x83:	// lxor
				removePushers();
				putMethod(0x20, 0x1F);	// MOVE.L (A7)+, D0
				putMethod(0x22, 0x1F);	// MOVE.L (A7)+, D1
				putMethod(0xB1, 0x97);	// EOR.L D0, (A7)
				putMethod(0xB3, 0xAF, 0x00, 0x04);	// EOR.L D1, 4(A7)
				pc++;
				break;
			case 0x84:	// iinc
				if(wide) {
					addr = (((unsigned short)code[pc+1])<<8) + ((unsigned short)code[pc+2]);
					if((code[pc+3] & 0x80) == 0x80)
						putMethod(0x20, 0x3C, 0xFF, 0xFF, code[pc+3], code[pc+4]);	// MOVE.L #(val), D0
					else
						putMethod(0x20, 0x3C, 0x00, 0x00, code[pc+3], code[pc+4]);	// MOVE.L #(val), D0
					putMethod(0xD1, 0xA8, (((addr*4) & 0xFF00) >> 8), ((addr*4) & 0x00FF));	// ADD.L D0, val(A0)
					pc+=5;
				}
				else {
					addr = ((unsigned short)code[pc+1]);
					if((code[pc+1] & 0x80) == 0x80)
						putMethod(0x20, 0x3C, 0xFF, 0xFF, 0xFF, code[pc+1]);	// MOVE.L #(val), D0
					else
						putMethod(0x20, 0x3C, 0x00, 0x00, 0x00, code[pc+1]);	// MOVE.L #(val), D0
					putMethod(0xD1, 0xA8, (((addr*4) & 0xFF00) >> 8), ((addr*4) & 0x00FF));	// ADD.L D0, val(A0)
					pc+=3;
				}
				break;
			case 0x85:	//	i2l
				removePushers();
				putMethod(0x20, 0x1F);	// 1) MOVE.L (A7)+, D0
				putMethod(0x08, 0x00, 0x00, 0x1F);	// 2) BTST #31, D0
				putMethod(0x67, 0x04);	// 3) BEQ 6
				putMethod(0x72, 0xFF);	// 4) MOVEQ #-1, D1
				putMethod(0x60, 0x02);	// 5) BRA 7
				putMethod(0x72, 0x00);	// 6) MOVEQ #0, D1
				putMethod(0x2F, 0x01);	// 7) MOVE.L D1, -(A7)
				putMethod(0x2F, 0x00);	// 8) MOVE.L D0, -(A7)
				pc++;
				break;
			// case 0x86:	// i2f	COME BACK !!!!
			// case 0x87:	// i2d	COME BACK !!!!
			case 0x88:	// l2i
				removePushers();
				putMethod(0x22, 0x1F);	// MOVE.L (A7)+, D1
				putMethod(0x20, 0x1F);	// MOVE.L (A7)+, D0
				putMethod(0x2F, 0x01);	// MOVE.L D1, -(A7)
				pc++;
				break;
			// case 0x89:	// l2f	COME BACK !!!!
			// case 0x8A:	// l2d	COME BACK !!!!
			// case 0x8B:	// f2i	COME BACK !!!!
			// case 0x8C:	// f2l	COME BACK !!!!
			// case 0x8D:	// f2d	COME BACK !!!!
			// case 0x8E:	// d2i	COME BACK !!!!
			// case 0x8F:	// d2l	COME BACK !!!!
			// case 0x90:	// d2f	COME BACK !!!!
			case 0x91:	// i2b
				removePushers();
				putMethod(0x02, 0x97, 0x00, 0x00, 0x00, 0xFF);	// ANDI.L #$000000ff, (A7)
				putMethod(0x08, 0x17, 0x00, 0x07);	// BTST #7, (A7)
				putMethod(0x67, 0x06);	// 3) BEQ 5 (next op)
				putMethod(0x00, 0x97, 0xFF, 0xFF, 0xFF, 0x00);	// 5) ORI.L #ffffff00, (A7)
				pc++;
				break;
			case 0x92:	// i2c
				removePushers();
				putMethod(0x02, 0x97, 0x00, 0x00, 0xFF, 0xFF);	// ANDI.L #$0000ffff, (A7)
				pc++;
				break;
			case 0x93:	// i2s
				removePushers();
				putMethod(0x02, 0x97, 0x00, 0x00, 0xFF, 0xFF);	// ANDI.L #$0000ffff, (A7)
				putMethod(0x08, 0x17, 0x00, 0x0F);	// BTST #15, (A7)
				putMethod(0x67, 0x02);	// 3) BEQ 5
				putMethod(0x60, 0x06);	// 4) BRA 6 (next op)
				putMethod(0x00, 0x97, 0xFF, 0xFF, 0x00, 0x00);	// 5) ORI.L #ffff0000, (A7)
				pc++;
				break;
			case 0x94:	// lcmp
				removePushers();
				putMethod(0x20, 0x1F);	// 1) MOVE.L (A7)+, D0	(value 2 LO)
				putMethod(0x22, 0x1F);	// 2) MOVE.L (A7)+, D1	(value 2 HI)
				putMethod(0x24, 0x1F);	// 3) MOVE.L (A7)+, D2	(value 1 LO)
				putMethod(0x26, 0x1F);	// 4) MOVE.L (A7)+, D3	(value 1 HI)
				putMethod(0xB2, 0x83);	// 5) CMP.L D3, D1
				putMethod(0x6D, 0x0E);	// 6) BLT.B 14
				putMethod(0x6E, 0x12);	// 7) BGT.B 17
				putMethod(0xB0, 0x82);	// 8) CMP.L D2, D0
				putMethod(0x6D, 0x08);	// 9) BLT.B 14
				putMethod(0x6E, 0x0C);	//10) BGT.B 17
				putMethod(0x70, 0x00);	//11) MOVEQ #0, D0
				putMethod(0x2F, 0x00);	//12) MOVE.L D0, -(A7)
				putMethod(0x60, 0xA0);	//13) BRA.B 19) (next op)
				putMethod(0x70, 0xFF);	//14) MOVEQ #-1, D0
				putMethod(0x2F, 0x00);	//15) MOVE.L D0, -(A7)
				putMethod(0x60, 0x04);	//16) BRA.B 19) (next op)
				putMethod(0x70, 0x01);	//17) MOVEQ #1, D0
				putMethod(0x2F, 0x00);	//18) MOVE.L D0, -(A7)
				pc++;
				break;
			// case 0x95:	// fcmpl	COME BACK !!!!
			// case 0x96:	// fcmpg	COME BACK !!!!
			// case 0x97:	// dcmpl	COME BACK !!!!
			// case 0x98:	// dcmpg	COME BACK !!!!
			case 0x99:	// ifeq
			case 0x9A:	// ifne
			case 0x9B:	// iflt
			case 0x9C:	// ifge
			case 0x9D:	// ifgt
			case 0x9E:	// ifle
				removePushers();
				putMethod(0x20, 0x1F);	// MOVE.L (A7)+, D0
				putMethod(0x0C, 0x80, 0x00, 0x00, 0x00, 0x00);	// CMPI.L #$0, D0
				switch(code[pc]) {
					case 0x99: putMethod(0x67); break; // BEQ
					case 0x9A: putMethod(0x66); break; // BNE
					case 0x9B: putMethod(0x6D); break; // BLT
					case 0x9C: putMethod(0x6C); break; // BGE
					case 0x9D: putMethod(0x6E); break; // BGT
					case 0x9E: putMethod(0x6F); break; // BLE
				}
				if((code[pc+1] & 0x80) == 0x80) {
					// JUMP BACK...
					addr = 0xFFFF0000L + (((unsigned long)code[pc+1]) << 8) + ((unsigned long)code[pc+2]);
					addr = jumpTable[pc + (int)addr];
					if(((jitPos + 1) - (int)addr) < 127L) {

						putMethod((unsigned char)(addr - (unsigned long)(jitPos+1)));	// Bcc.B <offset>
					}
					else if(((jitPos + 1) - (int)addr) < 32766) {
						addr -= ((unsigned long)jitPos+1);
						putMethod(0x00);
						putMethod(((addr & 0xFF00)>>8), (addr & 0x00FF));	// Bcc.W <offset>
					}
					else {
						addr -= ((unsigned long)jitPos+1);
						putMethod(0xFF);
						putMethod(((addr & 0xFF000000L) >> 24), ((addr & 0x00FF0000L) >> 16), ((addr & 0x0000FF00L) >> 8), (addr & 0x000000FFL));	// Bcc.L <offset>
					}
				}
				else {
					// FORWARD JUMP ...
					// (this is ugly, because its damn
					// hard to optimise. Reserve LONG
					// BRANCH, just in case... this is
					// overkill though)
					addr = pc + (((unsigned long)code[pc+1]) << 8) + ((unsigned long)code[pc+2]);
					addAddressChecker(addr, jitPos+1);
					putMethod(0xFF);
					putMethod(0x00, 0x00, 0x00, 0x00);	// Bcc.L <offset>
				}
				pc+=3;
				break;
			case 0x9F:	// if_icmpeq
			case 0xA0:	// if_icmpne
			case 0xA1:	// if_icmplt
			case 0xA2:	// if_icmpge
			case 0xA3:	// if_icmpgt
			case 0xA4:	// if_icmple
			case 0xA5:	// if_acmpeq
			case 0xA6:	// if_acmpne
				removePushers();
				putMethod(0x20, 0x1F);	// MOVE.L (A7)+, D0
				putMethod(0x24, 0x1F);	// MOVE.L (A7)+, D2
				putMethod(0xB4, 0x80);	// CMP.L D0, D2
				switch(code[pc]) {
					case 0xA5:
					case 0x9F: putMethod(0x67); break; // BEQ
					case 0xA6:
					case 0xA0: putMethod(0x66); break; // BNE
					case 0xA1: putMethod(0x6D); break; // BLT
					case 0xA2: putMethod(0x6C); break; // BGE
					case 0xA3: putMethod(0x6E); break; // BGT
					case 0xA4: putMethod(0x6F); break; // BLE
				}
				if((code[pc+1] & 0x80) == 0x80) {
					// JUMP BACK...
					addr = 0xFFFF0000L + (((unsigned long)code[pc+1]) << 8) + ((unsigned long)code[pc+2]);
					addr = jumpTable[pc + (int)addr];
					if(((jitPos + 1) - (int)addr) < 127L) {

						putMethod((unsigned char)(addr - (unsigned long)(jitPos+1)));	// Bcc.B <offset>
					}
					else if(((jitPos + 1) - (int)addr) < 32766) {
						addr -= ((unsigned long)jitPos+1);
						putMethod(0x00);
						putMethod(((addr & 0xFF00)>>8), (addr & 0x00FF));	// Bcc.W <offset>
					}
					else {
						addr -= ((unsigned long)jitPos+1);
						putMethod(0xFF);
						putMethod(((addr & 0xFF000000L) >> 24), ((addr & 0x00FF0000L) >> 16), ((addr & 0x0000FF00L) >> 8), (addr & 0x000000FFL));	// Bcc.L <offset>
					}
				}
				else {
					// FORWARD JUMP ...
					// (this is ugly, because its damn
					// hard to optimise. Reserve LONG
					// BRANCH, just in case... this is
					// overkill though)
					addr = pc + (((unsigned long)code[pc+1]) << 8) + ((unsigned long)code[pc+2]);
					addAddressChecker(addr, jitPos+1);
					putMethod(0xFF);
					putMethod(0x00, 0x00, 0x00, 0x00);	// Bcc.L <offset>
				}
				pc+=3;
				break;
			case 0xA7:	// goto
				if((code[pc+1] & 0x80) == 0x80) {
					// JUMP BACK...
					addr = 0xFFFF0000L + (((unsigned long)code[pc+1]) << 8) + ((unsigned long)code[pc+2]);
					addr = jumpTable[pc + (int)addr];
					if(((jitPos + 2) - (int)addr) < 127L) {
						putMethod(0x60, (unsigned char)(addr - (unsigned long)(jitPos+2)));	// BRA.B <offset>
					}
					else if(((jitPos + 2) - (int)addr) < 32766) {
						addr -= ((unsigned long)jitPos);
						putMethod(0x60, 0x00, ((addr & 0xFF00)>>8), (addr & 0x00FF));	// BRA.W <offset>
					}
					else {
						addr -= ((unsigned long)jitPos);
						putMethod(0x60, 0xFF, ((addr & 0xFF000000L) >> 24), ((addr & 0x00FF0000L) >> 16), ((addr & 0x0000FF00L) >> 8), (addr & 0x000000FFL));	// BRA.L <offset>
					}
				}
				else {
					// FORWARD JUMP ...
					// (this is ugly, because its damn
					// hard to optimise. Reserve LONG
					// BRANCH, just in case... this is
					// overkill though)
					addr = pc + (((unsigned long)code[pc+1]) << 8) + ((unsigned long)code[pc+2]);
					addAddressChecker(addr, jitPos+2);
					putMethod(0x60, 0xFF, 0x00, 0x00, 0x00, 0x00);	// BRA.L <offset>
				}
				pc+=3;
				break;
			case 0xA8:	// jsr
				if((code[pc+1] & 0x80) == 0x80) {
					// JUMP BACK...
					addr = 0xFFFF0000L + (((unsigned long)code[pc+1]) << 8) + ((unsigned long)code[pc+2]);
					addr = jumpTable[pc + (int)addr];
					if(((jitPos + 2) - (int)addr) < 127L) {
						putMethod(0x61, (unsigned char)(addr - (unsigned long)(jitPos+2)));	// BRA.B <offset>
					}
					else if(((jitPos + 2) - (int)addr) < 32766) {
						addr -= ((unsigned long)jitPos);
						putMethod(0x61, 0x00, ((addr & 0xFF00)>>8), (addr & 0x00FF));	// BRA.W <offset>
					}
					else {
						addr -= ((unsigned long)jitPos);
						putMethod(0x61, 0xFF, ((addr & 0xFF000000L) >> 24), ((addr & 0x00FF0000L) >> 16), ((addr & 0x0000FF00L) >> 8), (addr & 0x000000FFL));	// BRA.L <offset>
					}
				}
				else {
					// FORWARD JUMP ...
					// (this is ugly, because its damn
					// hard to optimise. Reserve LONG
					// BRANCH, just in case... this is
					// overkill though)
					addr = pc + (((unsigned long)code[pc+1]) << 8) + ((unsigned long)code[pc+2]);
					addAddressChecker(addr, jitPos+2);
					putMethod(0x61, 0xFF, 0x00, 0x00, 0x00, 0x00);	// BRA.L <offset>
				}
				pc+=3;
				break;
			case 0xA9:	// ret
				if(wide)
					addr = (((unsigned long)code[pc+1])<<8) + ((unsigned long)code[pc+2]);
				else
					addr = ((unsigned long)code[pc+1]);

				putMethod(0x2F, 0x28, (((4*addr) & 0xFF00) >> 8), ((4*addr) & 0x00FF));	// MOVE.L val(A0),-(A7)
				putMethod(0x4E, 0x75);	// RTS
				pc+=(2+wide);
				break;
			// case 0xAA:	// tableswitch	COME BACK !!!!
			// case 0xAB:	// lookupswitch	COME BACK !!!!
			case 0xAC:	// ireturn
			case 0xAE:	// freturn
			case 0xB0:	// areturn
				removePushers();
				putMethod(0x21, 0x5F, 0x00, 0x04);	// MOVE.L (A7)+, 4(A0)
				putMethod(0x20, 0xBC, 0x00, 0x00, 0x00, 0x01);	// MOVE.L #$1, (A0)
				putMethod(0x70, 0x00);	// MOVEQ #0, D0
				putMethod(0x4E, 0x5D);	// UNLK A5
				putMethod(0x4C, 0xDF, 0x7F, 0xFE);	// MOVEM (A7)+, D0-A7
				putMethod(0x4E, 0x75);	// RTS
				pc++;
				break;
			case 0xAD:	// lreturn
			case 0xAF:	// dreturn
				removePushers();
				putMethod(0x21, 0x5F, 0x00, 0x08);	// MOVE.L (A7)+, 8(A0)
				putMethod(0x21, 0x5F, 0x00, 0x04);	// MOVE.L (A7)+, 4(A0)
				putMethod(0x20, 0xBC, 0x00, 0x00, 0x00, 0x02);	// MOVE.L #$2, (A0)
				putMethod(0x70, 0x00);	// MOVEQ #0, D0
				putMethod(0x4E, 0x5D);	// UNLK A5
				putMethod(0x4C, 0xDF, 0x7F, 0xFE);	// MOVEM (A7)+, D0-A7
				putMethod(0x4E, 0x75);	// RTS
				pc++;
				break;
			case 0xB1:	// return
				removePushers();
				putMethod(0x20, 0xBC, 0x00, 0x00, 0x00, 0x00);	// MOVE.L #$0, (A0)
				putMethod(0x70, 0x00);	// MOVEQ #0, D0
				putMethod(0x4E, 0x5D);	// UNKL A5
				putMethod(0x4C, 0xDF, 0x7F, 0xFE);	// MOVEM (A7)+, D0-A7
				putMethod(0x4E, 0x75);	// RTS
				pc++;
				break;
			case 0xB2:	// getstatic
				removePushers();
				addr = (((unsigned long)code[pc+1])<<8) + ((unsigned long)code[pc+2]);
				if(constPool[addr]->isFieldRef()) {
					// get Name&Type
					unsigned long clAddr = constPool[addr]->getWord();
					clAddr = constPool[clAddr]->getWord();
					Java *clRef = globalClassStack->getClass(constPool[clAddr]->getCString());
					if(!clRef) {
						D( kprintf("COMPILE FAILED <no field> \n") );
						isCompiled = 0;
						compileFailed = 1;
						clearMethod();
						return;
					}
					clAddr = (unsigned long)clRef;
					addr = constPool[addr]->getWord2();
					addr2 = constPool[addr]->getWord2();
					addr = constPool[addr]->getWord();
					char *helper = constPool[addr2]->getCString();
					addr = globalFieldSpecStack->addSpecifier(constPool[addr]->getCString());
					switch(helper[0]) {
						case '[':
						case 'I':
						case 'B':
						case 'S':
						case 'C':
						case 'L':
						case 'F':
						case 'Z':
							putMethod(0x2F, 0x3C, ((clAddr & 0xFF000000L)>>24), ((clAddr & 0x00FF0000L)>>16), ((clAddr & 0x0000FF00L)>>8), (clAddr&0x000000FFL));	// MOVE.L #clAddr, -(A7)
							putMethod(0x2F, 0x3C, ((addr & 0xFF000000L)>>24), ((addr & 0x00FF0000L)>>16), ((addr & 0x0000FF00L)>>8), (addr&0x000000FFL));	// MOVE.L #addr, -(A7)
							addr = (unsigned long)&jit_getstatic32;
							putMethod(0x24, 0x7C, ((addr & 0xFF000000L)>>24), ((addr & 0x00FF0000L)>>16), ((addr & 0x0000FF00L)>>8), (addr&0x000000FFL));	// MOVEA.L #addr, A2
							putMethod(0x4E, 0x92);	// JSR (A2)
							putMethod(0x50, 0x8F);	// ADDQ.L #8, A7
							putMethod(0x2F, 0x00);	// MOVE.L D0, -(A7)
							putMethod(0x20, 0x6D, 0x00, 0x40); // MOVE.L 64(A5), A0
							break;

						case 'J':
						case 'D':
							putMethod(0x2F, 0x3C, ((clAddr & 0xFF000000L)>>24), ((clAddr & 0x00FF0000L)>>16), ((clAddr & 0x0000FF00L)>>8), (clAddr&0x000000FFL));	// MOVE.L #clAddr, -(A7)
							putMethod(0x2F, 0x3C, ((addr & 0xFF000000L)>>24), ((addr & 0x00FF0000L)>>16), ((addr & 0x0000FF00L)>>8), (addr&0x000000FFL));	// MOVE.L #addr, -(A7)
							addr2 = (unsigned long)&jit_getfield64_hi;
							putMethod(0x24, 0x7C, ((addr2 & 0xFF000000L)>>24), ((addr2 & 0x00FF0000L)>>16), ((addr2 & 0x0000FF00L)>>8), (addr2&0x000000FFL));	// MOVEA.L #addr, A2
							putMethod(0x4E, 0x92);	// JSR (A2)
							putMethod(0x50, 0x8F);	// ADDQ.L #8, A7
							putMethod(0x2F, 0x00);	// MOVE.L D0, -(A7)
							putMethod(0x2F, 0x3C, ((clAddr & 0xFF000000L)>>24), ((clAddr & 0x00FF0000L)>>16), ((clAddr & 0x0000FF00L)>>8), (clAddr&0x000000FFL));	// MOVE.L #clAddr, -(A7)
							putMethod(0x2F, 0x3C, ((addr & 0xFF000000L)>>24), ((addr & 0x00FF0000L)>>16), ((addr & 0x0000FF00L)>>8), (addr&0x000000FFL));	// MOVE.L #addr, -(A7)
							addr2 = (unsigned long)&jit_getstatic64_lo;
							putMethod(0x24, 0x7C, ((addr2 & 0xFF000000L)>>24), ((addr2 & 0x00FF0000L)>>16), ((addr2 & 0x0000FF00L)>>8), (addr2&0x000000FFL));	// MOVEA.L #addr, A2
							putMethod(0x4E, 0x92);	// JSR (A2)
							putMethod(0x50, 0x4F);	// ADDQ.W #8, A7
							putMethod(0x2F, 0x00);	// MOVE.L D0, -(A7)
							putMethod(0x20, 0x6D, 0x00, 0x40); // MOVE.L 64(A5), A0
							break;
						default:
							D( kprintf("COMPILE FAILED <%s> \n", helper) );
							isCompiled = 0;
							compileFailed = 1;
							clearMethod();
							return;
					}
				}
				else {
					D( kprintf("COMPILE FAILED <no field> \n") );
					isCompiled = 0;
					compileFailed = 1;
					clearMethod();
					return;
				}
				pc+=3;
				break;
			case 0xB3:	// putstatic
				removePushers();
				addr = (((unsigned long)code[pc+1])<<8) + ((unsigned long)code[pc+2]);
				if(constPool[addr]->isFieldRef()) {
					// get Name&Type
					unsigned long clAddr = constPool[addr]->getWord();
					clAddr = constPool[clAddr]->getWord();
					Java *clRef = globalClassStack->getClass(constPool[clAddr]->getCString());
					if(!clRef) {
						D( kprintf("COMPILE FAILED <no field> \n") );
						isCompiled = 0;
						compileFailed = 1;
						clearMethod();
						return;
					}
					clAddr = (unsigned long)clRef;
					addr = constPool[addr]->getWord2();
					addr2 = constPool[addr]->getWord2();
					addr = constPool[addr]->getWord();
					char *helper = constPool[addr2]->getCString();
					D( kprintf("Field is: %s, type: %s\n", constPool[addr]->getCString(), helper) );
					addr = globalFieldSpecStack->addSpecifier(constPool[addr]->getCString());
					switch(helper[0]) {
						case '[':
						case 'I':
						case 'B':
						case 'S':
						case 'C':
						case 'L':
						case 'F':
						case 'Z':
							putMethod(0x2F, 0x3C, ((clAddr & 0xFF000000L)>>24), ((clAddr & 0x00FF0000L)>>16), ((clAddr & 0x0000FF00L)>>8), (clAddr&0x000000FFL));	// MOVE.L #clAddr, -(A7)
							putMethod(0x2F, 0x3C, ((addr & 0xFF000000L)>>24), ((addr & 0x00FF0000L)>>16), ((addr & 0x0000FF00L)>>8), (addr&0x000000FFL));	// MOVE.L #addr, -(A7)
							addr = (unsigned long)&jit_putstatic32;
							putMethod(0x24, 0x7C, ((addr & 0xFF000000L)>>24), ((addr & 0x00FF0000L)>>16), ((addr & 0x0000FF00L)>>8), (addr&0x000000FFL));	// MOVEA.L #addr, A2
							putMethod(0x4E, 0x92);	// JSR (A2)
							putMethod(0x50, 0x8F);	// ADDQ.L #8, A7
							putMethod(0x58, 0x8F);	// ADDQ.L #4, A7
							putMethod(0x20, 0x6D, 0x00, 0x40); // MOVE.L 64(A5), A0
							break;

						case 'J':
						case 'D':
							putMethod(0x2F, 0x3C, ((clAddr & 0xFF000000L)>>24), ((clAddr & 0x00FF0000L)>>16), ((clAddr & 0x0000FF00L)>>8), (clAddr&0x000000FFL));	// MOVE.L #clAddr, -(A7)
							putMethod(0x2F, 0x3C, ((addr & 0xFF000000L)>>24), ((addr & 0x00FF0000L)>>16), ((addr & 0x0000FF00L)>>8), (addr&0x000000FFL));	// MOVE.L #addr, -(A7)
							addr = (unsigned long)&jit_putstatic64;
							putMethod(0x24, 0x7C, ((addr & 0xFF000000L)>>24), ((addr & 0x00FF0000L)>>16), ((addr & 0x0000FF00L)>>8), (addr&0x000000FFL));	// MOVEA.L #addr, A2
							putMethod(0x4E, 0x92);	// JSR (A2)
							putMethod(0x50, 0x4F);	// ADDQ.W #8, A7
							putMethod(0x50, 0x4F);	// ADDQ.W #8, A7
							putMethod(0x20, 0x6D, 0x00, 0x40); // MOVE.L 64(A5), A0
							break;
						default:
							D( kprintf("COMPILE FAILED <%s> \n", helper) );
							isCompiled = 0;
							compileFailed = 1;
							clearMethod();
							return;
					}
				}
				else {
					D( kprintf("COMPILE FAILED <no field> \n") );
					isCompiled = 0;
					compileFailed = 1;
					clearMethod();
					return;
				}
				pc+=3;
				break;
			case 0xB4:	// getfield
				removePushers();
				addr = (((unsigned long)code[pc+1])<<8) + ((unsigned long)code[pc+2]);
				if(constPool[addr]->isFieldRef()) {
					// get Name&Type
					addr = constPool[addr]->getWord2();
					addr2 = constPool[addr]->getWord2();
					addr = constPool[addr]->getWord();
					char *helper = constPool[addr2]->getCString();
//					D(kprintf("Keying field: %s - %s\n", constPool[addr]->getCString(), helper) );
					addr = globalFieldSpecStack->addSpecifier(constPool[addr]->getCString());

					switch(helper[0]) {
						case '[':
						case 'I':
						case 'B':
						case 'S':
						case 'C':
						case 'L':
						case 'F':
						case 'Z':
							putMethod(0x2F, 0x3C, ((addr & 0xFF000000L)>>24), ((addr & 0x00FF0000L)>>16), ((addr & 0x0000FF00L)>>8), (addr&0x000000FFL));	// MOVE.L #addr, -(A7)
							addr = (unsigned long)&jit_getfield32;
							putMethod(0x24, 0x7C, ((addr & 0xFF000000L)>>24), ((addr & 0x00FF0000L)>>16), ((addr & 0x0000FF00L)>>8), (addr&0x000000FFL));	// MOVEA.L #addr, A2
							putMethod(0x4E, 0x92);	// JSR (A2)
//							putMethod(0x22, 0x1F);	// MOVE.L (A7)+, D1
//							putMethod(0x22, 0x1F);	// MOVE.L (A7)+, D1
							putMethod(0x50, 0x8F);	// ADDQ.L #8, A7
							putMethod(0x2F, 0x00);	// MOVE.L D0, -(A7)
							putMethod(0x20, 0x6D, 0x00, 0x40); // MOVE.L 64(A5), A0
							break;

						case 'J':
						case 'D':
							putMethod(0x2F, 0x3C, ((addr & 0xFF000000L)>>24), ((addr & 0x00FF0000L)>>16), ((addr & 0x0000FF00L)>>8), (addr&0x000000FFL));	// MOVE.L #addr, -(A7)
							addr = (unsigned long)&jit_getfield64_hi;
							putMethod(0x24, 0x7C, ((addr & 0xFF000000L)>>24), ((addr & 0x00FF0000L)>>16), ((addr & 0x0000FF00L)>>8), (addr&0x000000FFL));	// MOVEA.L #addr, A2
							putMethod(0x4E, 0x92);	// JSR (A2)
							putMethod(0x22, 0x1F);	// MOVE.L (A7)+, D1
							putMethod(0x22, 0x1F);	// MOVE.L (A7)+, D1
							putMethod(0x2F, 0x00);	// MOVE.L D0, -(A7)
							putMethod(0x2F, 0x01);	// MOVE.L D1, -(A7)
							addr = (unsigned long)&jit_getfield64_lo;
							putMethod(0x24, 0x7C, ((addr & 0xFF000000L)>>24), ((addr & 0x00FF0000L)>>16), ((addr & 0x0000FF00L)>>8), (addr&0x000000FFL));	// MOVEA.L #addr, A2
							putMethod(0x4E, 0x92);	// JSR (A2)
							putMethod(0x50, 0x4F);	// ADDQ.W #8, A7
							putMethod(0x2F, 0x00);	// MOVE.L D0, -(A7)
							putMethod(0x20, 0x6D, 0x00, 0x40); // MOVE.L 64(A5), A0
							break;
						default:
							D( kprintf("COMPILE FAILED <%s> \n", helper) );
							isCompiled = 0;
							compileFailed = 1;
							clearMethod();
							return;
					}
				}
				else {
					D( kprintf("COMPILE FAILED <no field> \n") );
					isCompiled = 0;
					compileFailed = 1;
					clearMethod();
					return;
				}
				pc+=3;
				break;
			case 0xB5:	// putfield
				removePushers();
				addr = (((unsigned long)code[pc+1])<<8) + ((unsigned long)code[pc+2]);
				if(constPool[addr]->isFieldRef()) {
					// get Name&Type
					addr = constPool[addr]->getWord2();
					addr2 = constPool[addr]->getWord2();
					addr = constPool[addr]->getWord();
					char *helper = constPool[addr2]->getCString();
					addr = globalFieldSpecStack->addSpecifier(constPool[addr]->getCString());
					switch(helper[0]) {
						case '[':
						case 'I':
						case 'B':
						case 'S':
						case 'C':
						case 'L':
						case 'F':
						case 'Z':
							putMethod(0x2F, 0x3C, ((addr & 0xFF000000L)>>24), ((addr & 0x00FF0000L)>>16), ((addr & 0x0000FF00L)>>8), (addr&0x000000FFL));	// MOVE.L #addr, -(A7)
							addr = (unsigned long)&jit_putfield32;
							putMethod(0x24, 0x7C, ((addr & 0xFF000000L)>>24), ((addr & 0x00FF0000L)>>16), ((addr & 0x0000FF00L)>>8), (addr&0x000000FFL));	// MOVEA.L #addr, A2
							putMethod(0x4E, 0x92);	// JSR (A2)
							putMethod(0x50, 0x8F);	// ADDQ.L #8, A7
							putMethod(0x58, 0x8F);	// ADDQ.L #4, A7
							putMethod(0x20, 0x6D, 0x00, 0x40); // MOVE.L 64(A5), A0
							break;

						case 'J':
						case 'D':
							putMethod(0x2F, 0x3C, ((addr & 0xFF000000L)>>24), ((addr & 0x00FF0000L)>>16), ((addr & 0x0000FF00L)>>8), (addr&0x000000FFL));	// MOVE.L #addr, -(A7)
							addr = (unsigned long)&jit_putfield64;
							putMethod(0x24, 0x7C, ((addr & 0xFF000000L)>>24), ((addr & 0x00FF0000L)>>16), ((addr & 0x0000FF00L)>>8), (addr&0x000000FFL));	// MOVEA.L #addr, A2
							putMethod(0x4E, 0x92);	// JSR (A2)
							putMethod(0x50, 0x4F);	// ADDQ.W #8, A7
							putMethod(0x50, 0x4F);	// ADDQ.W #8, A7
							putMethod(0x20, 0x6D, 0x00, 0x40); // MOVE.L 64(A5), A0
							break;
						default:
							D( kprintf("COMPILE FAILED <%s> \n", helper) );
							isCompiled = 0;
							compileFailed = 1;
							clearMethod();
							return;
					}
				}
				else {
					D( kprintf("COMPILE FAILED <no field> \n") );
					isCompiled = 0;
					compileFailed = 1;
					clearMethod();
					return;
				}
				pc+=3;
				break;
			case 0xB6:	// invokevirtual	COME BACK !!!!
				{
				addr = (((unsigned long)code[pc+1])<<8) + ((unsigned long)code[pc+2]);
				// get Name & Type
				addr = constPool[addr]->getWord2();
				char *txt1 = constPool[constPool[addr]->getWord()]->getCString();
				char *txt2 = constPool[constPool[addr]->getWord2()]->getCString();
				char *txt = new char [strlen(txt1) + strlen(txt2) + 2];
				if(!txt) {
					D( kprintf("COMPILE FAILED <no field> \n") );
					isCompiled = 0;
					compileFailed = 1;
					clearMethod();
					return;
				}
				strcpy(txt, txt1);
				strcat(txt, txt2);
				// get number of parameters:

				addr2 = 0;
				while(*txt2 && (*txt2 != ')')) {
					switch(*txt2) {
						case 'I':
						case 'B':
						case 'C':
						case 'S':
						case 'Z':
						case 'F':
							addr2++;
							break;
						case 'J':
						case 'D':
							addr2+=2;
							break;
						case 'L':
							while(*txt2 && (*txt2 != ';')) txt2++;
							addr2++;
							break;
						case '[':
							while(*txt2 && (*txt2 == '[')) txt2++;
							if(*txt2 == 'L') {
								while(*txt2 && (*txt2 != ';')) txt2++;
							}
							addr2++;
							break;
					}
					txt2++;
				}
				// Okay, we now have the number of
				// parameters and we know that the
				// objectref is at <addr2*4>(A7)
				// Now get the number of return
				// parameters (0,1 or 2)

				if(*txt2 == ')') txt2++;
				unsigned long retPar = 0;
				switch(*txt2) {
					case 'Z':
					case 'B':
					case 'S':
					case 'C':
					case 'I':
					case 'F':
					case 'L':
					case '[':
						retPar=1;
						break;
					case 'D':
					case 'J':
						retPar=2;
						break;
				}

				removePushers();
				putMethod(0x22, 0x2F, (((addr2*4) & 0xFF00) >> 8), ((addr2*4) & 0x00FF));	// MOVEA.L <4*addr2>(A7), D1
				putMethod(0x26, 0x4F);	// MOVEA.L A7, A3
				putMethod(0x2F, 0x2D, 0x00, 68);	// MOVE.L 68(A5), -(A7)
				putMethod(0x2F, 0x0B);	// MOVE.L A3, -(A7)
				putMethod(0x2F, 0x3C, ((addr2 & 0xFF000000L) >> 24), ((addr2 & 0x00FF0000L) >> 16), ((addr2 & 0x0000FF00L) >> 8), (addr2 & 0x000000FFL));	// MOVE.L #$addr2, -(A7)
				putMethod(0x2F, 0x3C, ((retPar& 0xFF000000L) >> 24), ((retPar& 0x00FF0000L) >> 16), ((retPar& 0x0000FF00L) >> 8), (retPar& 0x000000FFL));	// MOVE.L #$retPar, -(A7)
				putMethod(0x2F, 0x01);	// MOVE.L D1, -(A7)
				addr = globalMethodSpecStack->addSpecifier(txt);
				putMethod(0x2F, 0x3C, ((addr & 0xFF000000L) >> 24), ((addr & 0x00FF0000L) >> 16), ((addr & 0x0000FF00L) >> 8), (addr & 0x000000FFL));	// MOVE.L #$addr, -(A7)
				addr = (unsigned long)&jit_invokevirtual;
				putMethod(0x24, 0x7C, ((addr & 0xFF000000L) >> 24), ((addr & 0x00FF0000L) >> 16), ((addr & 0x0000FF00L) >> 8), (addr & 0x000000FFL));	// MOVE.L #$addr, A2
				putMethod(0x4E, 0x92);	// JSR (A2)
				putMethod(0xDF, 0xFC, (((4*(addr2-retPar+6)) & 0xFF000000L) >> 24), (((4*(addr2-retPar+6)) & 0x00FF0000L) >> 16), (((4*(addr2-retPar+6)) & 0x0000FF00L) >> 8), ((4*(addr2-retPar+6)) & 0x000000FFL));	// ADDA.L #$(4*(addr2-retPar+6)), A7
				putMethod(0x20, 0x6D, 0x00, 0x40); // 7) MOVE.L 64(A5), A0
				pc+=3;
				}
				break;
			// case 0xB7:	// invokespecial	COME BACK !!!!
			// case 0xB8:	// invokestatic	COME BACK !!!!
			// case 0xB9:	// invokeinterface	COME BACK !!!!
			case 0xBA:	// unused
				pc++;
				break;
			case 0xBB:	// new	COME BACK !!!!
				addr = (((unsigned long)code[pc+1])<<8) + ((unsigned long)code[pc+2]);
				addr = constPool[addr]->getWord();
				addr = (unsigned long)globalClassStack->getClass(constPool[addr]->getCString());
				putMethod(0x2F, 0x3C, ((addr & 0xFF000000L)>>24), ((addr & 0x00FF0000L)>>16), ((addr & 0x0000FF00L)>>8), (addr&0x000000FFL));	// MOVE.L #addr, -(A7)
				addr = (unsigned long)&jit_new;
				putMethod(0x24, 0x7C, ((addr & 0xFF000000L)>>24), ((addr & 0x00FF0000L)>>16), ((addr & 0x0000FF00L)>>8), (addr&0x000000FFL));	// 1) MOVEA.L #addr, A2
				putMethod(0x4E, 0x92);	// 2) JSR (A2)
				putMethod(0x58, 0x8F);	// 3) ADDQ.L #4, A7
//				putMethod(0x0C, 0x80, 0x00, 0x00, 0x00, 0x00);	// 4) CMPI.L #$0, D0
//				putMethod(0x67, ????);	// 5) BEQ ??? COME BACK !!!! HANDLE EXCEPTION HERE !!!!
				putMethod(0x2F, 0x00);	// 6) MOVE.L D0, -(A7)
				putMethod(0x20, 0x6D, 0x00, 0x40); // 7) MOVE.L 64(A5), A0
				pc+=3;
				break;
			// case 0xBC:	// newarray	COME BACK !!!!
			// case 0xBD:	// anewarray	COME BACK !!!!
			// case 0xBE:	// arraylength	COME BACK !!!!
			case 0xBF:	// athrow
				removePushers();
				putMethod(0x20, 0x1F);	// MOVE.L (A7)+, D0
				putMethod(0x20, 0xBC, 0x00, 0x00, 0x00, 0x00);	// MOVE.L #$0, (A0)
				putMethod(0x4E, 0x5D);	// UNLK A5
				putMethod(0x4C, 0xDF, 0x7F, 0xFE);	// MOVEM (A7)+, D0-A7
				putMethod(0x4E, 0x75);	// RTS
				pc++;
				break;
			// case 0xC0:	// checkcast	COME BACK !!!!
			// case 0xC1:	// instanceof	COME BACK !!!!
			// case 0xC2:	// monitorenter	COME BACK !!!!
			// case 0xC3:	// monitorexit	COME BACK !!!!
			case 0xC4:	// wide
				wide=2;
				pc++;
				break;
			// case 0xC5:	// multianewarray	COME BACK !!!!
			// case 0xC6:	// ifnull	COME BACK !!!!
			// case 0xC7:	// ifnonnull	COME BACK !!!!
			case 0xC8:	// goto_w
				if((code[pc+1] & 0x80) == 0x80) {
					// JUMP BACK...
					addr = (((unsigned long)code[pc+1]) << 24) + (((unsigned long)code[pc+2]) << 16) + (((unsigned long)code[pc+3]) << 8) + ((unsigned long)code[pc+4]);
					addr = jumpTable[pc + (int)addr];
					if(((jitPos + 2) - (int)addr) < 127L) {
						putMethod(0x60, (unsigned char)(addr - (unsigned long)(jitPos+2)));	// BRA.B <offset>
					}
					else if(((jitPos + 2) - (int)addr) < 32766) {
						addr -= ((unsigned long)jitPos);
						putMethod(0x60, 0x00, ((addr & 0xFF00)>>8), (addr & 0x00FF));	// BRA.W <offset>
					}
					else {
						addr -= ((unsigned long)jitPos);
						putMethod(0x60, 0xFF, ((addr & 0xFF000000L) >> 24), ((addr & 0x00FF0000L) >> 16), ((addr & 0x0000FF00L) >> 8), (addr & 0x000000FFL));	// BRA.L <offset>
					}
				}
				else {
					// FORWARD JUMP ...
					// (this is ugly, because its damn
					// hard to optimise. Reserve LONG
					// BRANCH, just in case... this is
					// overkill though)
					addr = pc + (((unsigned long)code[pc+1]) << 24) + (((unsigned long)code[pc+2]) << 16) + (((unsigned long)code[pc+3]) << 8) + ((unsigned long)code[pc+4]);
					addAddressChecker(addr, jitPos+2);
					putMethod(0x60, 0xFF, 0x00, 0x00, 0x00, 0x00);	// BRA.L <offset>
				}
				pc+=5;
				break;
			case 0xC9:	// jsr_w
				if((code[pc+1] & 0x80) == 0x80) {
					// JUMP BACK...
					addr = (((unsigned long)code[pc+1]) << 24) + (((unsigned long)code[pc+2]) << 16) + (((unsigned long)code[pc+3]) << 8) + ((unsigned long)code[pc+4]);
					addr = jumpTable[pc + (int)addr];
					if(((jitPos + 2) - (int)addr) < 127L) {
						putMethod(0x61, (unsigned char)(addr - (unsigned long)(jitPos+2)));	// BRA.B <offset>
					}
					else if(((jitPos + 2) - (int)addr) < 32766) {
						addr -= ((unsigned long)jitPos);
						putMethod(0x61, 0x00, ((addr & 0xFF00)>>8), (addr & 0x00FF));	// BRA.W <offset>
					}
					else {
						addr -= ((unsigned long)jitPos);
						putMethod(0x61, 0xFF, ((addr & 0xFF000000L) >> 24), ((addr & 0x00FF0000L) >> 16), ((addr & 0x0000FF00L) >> 8), (addr & 0x000000FFL));	// BRA.L <offset>
					}
				}
				else {
					// FORWARD JUMP ...
					// (this is ugly, because its damn
					// hard to optimise. Reserve LONG
					// BRANCH, just in case... this is
					// overkill though)
					addr = pc + (((unsigned long)code[pc+1]) << 24) + (((unsigned long)code[pc+2]) << 16) + (((unsigned long)code[pc+3]) << 8) + ((unsigned long)code[pc+4]);
					addAddressChecker(addr, jitPos+2);
					putMethod(0x61, 0xFF, 0x00, 0x00, 0x00, 0x00);	// BRA.L <offset>
				}
				pc+=5;
				break;
			case 0xCA:	// breakpoint
			case 0xFE:	// impdep1
			case 0xFF:	// impdep2
				pc++;
				break;
			default:
				// Only compile known things now...
				D( kprintf("COMPILE FAILED \n") );
				isCompiled = 0;
				compileFailed = 1;
				clearMethod();
				return;
		}
	}
	D( kprintf("COMPILE SUCCESSFUL !!!\n") );
	void **helper = (void **)&compiledMethod;
	*helper = (void *)&methodPointer[offset];
	isCompiled = 1;

	return;
}
#endif

#ifdef PPC
void JIT::compile() {
	// LATER !!!
	isCompiled = 0;
	compileFailed = 1;
	compiledMethod = NULL;
}
#endif

#include <exec/alerts.h>