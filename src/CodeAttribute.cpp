/*
 * File:    CodeAttribute.cpp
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
 * Handles the "Code" Attribute type
 * This class also provides the interpreter mechanism
 */

#include <stdio.h>
#include <string.h>
#include <math.h>

#include "CodeAttribute.h"
#include "StringRepository.h"
#include "Exceptions.h"
#include "Mnemonics.h"
#include "AmigaSpec.h"
#include "ObjectInfo.h"
#include "Stack.h"
#include "JAmiga.h"
#include "native/java/lang/reflect.h"
#include "native/java/lang/VMString.h"

#ifdef __AMIGA__
#ifdef DEBUG
#define D(x) x
#else
#define D(x)
#endif
#else
#define D(x)
#endif

// Create a new instance of CodeAttribute

CodeAttribute::CodeAttribute(JavaStream *streamLoader, ConstPoolItem **iConstPool, int iConstPoolCount, unsigned long iLength, Java *iParent) : AttributeHandler(streamLoader, iConstPool, iConstPoolCount, 0L, iParent) {
    maxStack = maxLocals = 0;
    codeLength = 0L;
    code = NULL;
    exceptionTableLength = 0;
    exceptionTable = NULL;
    attributesCount = 0;
    attributes = NULL;

    refSize = globalStringRepository->addString("<size>");
    refType = globalStringRepository->addString("<type>");
    refContent = globalStringRepository->addString("<content>");

    unsigned long lLength = iLength;
    unsigned long count;
    int i;

    // read maxStack, maxLocal and codeLenght

    if(lLength >= 8L) {
        errorCode = streamLoader->getError();
        if(errorCode != 0) return;
        maxStack = streamLoader->readWord();

        errorCode = streamLoader->getError();
        if(errorCode != 0) return;
        maxLocals = streamLoader->readWord();

        errorCode = streamLoader->getError();
        if(errorCode != 0) return;
        codeLength = streamLoader->readLong();
        lLength -= 8L;
    }

    // read the CODE

    if(lLength >= codeLength) {
        code = new unsigned char[codeLength];
        if(!code) {
            errorCode = ERR_OUT_OF_MEMORY;
            return;
        }

        for(count=0; count<codeLength; count++) {
            errorCode = streamLoader->getError();
            if(errorCode != 0) return;

            code[count] = streamLoader->readByte();
        }
        lLength -= codeLength;
    }
 	 // read number of Exceptions

    if(lLength >= 2L) {
        errorCode = streamLoader->getError();
        if(errorCode != 0) return;
        exceptionTableLength = streamLoader->readWord();
        lLength -= 2L;
    }

    // read Exception Array

    if(lLength >= (sizeof(struct exception_table) * exceptionTableLength)) {
        exceptionTable = new exception_table[exceptionTableLength];
        if(!exceptionTable) {
            errorCode = ERR_OUT_OF_MEMORY;
            return;
        }

        for(i=0; i<exceptionTableLength; i++) {
            errorCode = streamLoader->getError();
            if(errorCode != 0) return;
            exceptionTable[i].startPC = streamLoader->readWord();

            errorCode = streamLoader->getError();
            if(errorCode != 0) return;
            exceptionTable[i].endPC = streamLoader->readWord();

            errorCode = streamLoader->getError();
            if(errorCode != 0) return;
            exceptionTable[i].handlerPC = streamLoader->readWord();

            errorCode = streamLoader->getError();
            if(errorCode != 0) return;
            exceptionTable[i].catchType = streamLoader->readWord();

            lLength -= (unsigned long)sizeof(struct exception_table);
        }
    }

    // Read Number of Attributes

    if(lLength >= 2L) {
        errorCode = streamLoader->getError();
        if(errorCode != 0) return;
        attributesCount = streamLoader->readWord();
        lLength -= 2L;
    }

    // Read Attribute Array

    if(lLength >= 0L) {
        attributes = new AttributeInfo *[attributesCount];
        if(!attributes) {
            errorCode = ERR_OUT_OF_MEMORY;
            return;
        }
        for(i=0; i<attributesCount; attributes[i++] = NULL);
        for(i=0; i<attributesCount; i++) {
            attributes[i] = new AttributeInfo(streamLoader, constPool, constPoolCount, parent);
            if(!attributes[i]) {
                errorCode = ERR_OUT_OF_MEMORY;
                return;
            }
            else {
                errorCode = attributes[i]->getError();
                if(errorCode != 0) return;
            }
            lLength -= 6L;
            lLength -= attributes[i]->getLength();
        }
    }

    // Read any remaining chars

    if(lLength >= 0L) {
        for(count=0; count<lLength; count++) {
            errorCode = streamLoader->getError();
            if(errorCode != 0) return;
            streamLoader->readByte();
        }
    }
}

// Remove CodeAttribute from memory

CodeAttribute::~CodeAttribute() {
    if(code) delete[] code;
    if(exceptionTable) delete[] exceptionTable;
    if(attributes) {
        for(int i=0; i<attributesCount; i++) {
            if(attributes[i]) delete attributes[i];
        }
        delete[] attributes;
    }
}

// getMaxStack: returns the maxStack entry of this code-attribute

unsigned short CodeAttribute::getMaxStack() {
    return maxStack;
}

// getMaxLocals: returns the maxLocals entry of this code-attribute

unsigned short CodeAttribute::getMaxLocals() {
    return maxLocals;
}

// run: runs the method in interpreted mode

extern int debug;

unsigned long CodeAttribute::run(Frame *methodFrame) {
	int stop=0;
	int wide=0;
	unsigned long pc = 0L;
	unsigned short helps = 0;
	unsigned long  helpl = 0L;
	unsigned long exception = 0L;

	if(codeLength <= 0L) {
		D( kprintf("Native method called (%s) !!!\n", parent->getClassName()) );
		return JAVA_NULL; //newException("java/lang/NoSuchMethorError", callerFrame);
	}

	while(!stop) {
		if(exception) {
			ObjectInfo *excInf = globalObjectStack->getObjectInfo(exception);
			if(excInf) {
#ifdef JDEBUG
				if(debug) {
					Forbid();
					printf("EXCEPTION THROWN!\n");
					Permit();
				}
#endif
				Java *excCl = excInf->getClassHandler();
				if(excCl) {
					Forbid();
					printf("Exception before command at %i -> %s::%s exc: %s\n", (int)pc, parent->getClassName(), globalStringRepository->getEntry(methodFrame->getMethodNum())->getCString(), excCl->getClassName());
					Permit();
					for(int i=0; i<exceptionTableLength; i++) {
						if((pc >= exceptionTable[i].startPC) && (pc <= exceptionTable[i].endPC)) {
							// Exception found, so check if we need to catch it!
							if(exceptionTable[i].catchType) {
								if(constPool[exceptionTable[i].catchType]->isClass()) {
									unsigned short clName = constPool[exceptionTable[i].catchType]->getWord();
									if(excCl->checkCast(constPool[clName]->getCString())) {
										methodFrame->push(exception);
										exception = 0L;
										pc = exceptionTable[i].handlerPC;
										break;
									}
								}
							}
							else {
								methodFrame->push(exception);
								exception = 0L;
								pc = exceptionTable[i].handlerPC;
								break;
							}
						}
					}
				}
			}
			if(exception) return exception;
		}
//#ifdef JDEBUG
		if(debug) {
			Forbid();
			printf("Pos: %5i, Code: %3i (%s) CL: %s\n", (int)pc, (int)code[pc], mnemonics[((int)code[pc]) & 0xff], parent->getClassName());
			Permit();
//			if(debug > 1) Delay(25);
		}
//#endif
		switch(code[pc]) {
			case 0x00:	// nop
				pc++;
				break;
			case 0x01:	// aconst_null
				methodFrame->push(JAVA_NULL);
				pc++;
				break;
			case 0x02:	// iconst_m1
				methodFrame->push((unsigned long)-1L);
				pc++;
				break;
			case 0x03:	// iconst_0
				methodFrame->push(0L);
				pc++;
				break;
			case 0x04:	// iconst_1
				methodFrame->push(1L);
				pc++;
				break;
			case 0x05:	// iconst_2
				methodFrame->push(2L);
				pc++;
				break;
			case 0x06:	// iconst_3
				methodFrame->push(3L);
				pc++;
				break;
			case 0x07:	// iconst_4
				methodFrame->push(4L);
				pc++;
				break;
			case 0x08:	// iconst_5
				methodFrame->push(5L);
				pc++;
				break;
			case 0x09:	// lconst_0
				methodFrame->push(0L);
				methodFrame->push(0L);
				pc++;
				break;
			case 0x0A:	// lconst_1
				methodFrame->push(0L);
				methodFrame->push(1L);
				pc++;
				break;
			case 0x0B:	// fconst_0
				{
					float flVal = 0.0;
					unsigned long *flPtr = (unsigned long *)&flVal;

					methodFrame->push(*flPtr);
				}
				pc++;
				break;
			case 0x0C:	// fconst_1
				{
					float flVal = 1.0;
					unsigned long *flPtr = (unsigned long *)&flVal;

					methodFrame->push(*flPtr);
				}
				pc++;
				break;
			case 0x0D:	// fconst_2
				{
					float flVal = 2.0;
					unsigned long *flPtr = (unsigned long *)&flVal;

					methodFrame->push(*flPtr);
				}
				pc++;
				break;
			case 0x0E:	// dconst_0
				{
					double dbVal = 0.0;
					unsigned long *dbPtr = (unsigned long *)&dbVal;

					methodFrame->push(dbPtr[0]);
					methodFrame->push(dbPtr[1]);
				}
				pc++;
				break;
			case 0x0F:	// dconst_1
				{
					double dbVal = 1.0;
					unsigned long *dbPtr = (unsigned long *)&dbVal;

					methodFrame->push(dbPtr[0]);
					methodFrame->push(dbPtr[1]);
				}
				pc++;
				break;
			case 0x10:	// bipush
				methodFrame->push((int)((signed char)(code[pc+1])));
				pc+=2;
				break;
			case 0x11:	// sipush
				methodFrame->push((int)((signed short)((((unsigned short)code[pc+1])<<8) + ((unsigned short)code[pc+2]))));
				pc+=3;
				break;
			case 0x12:	// ldc
			case 0x13:	// ldc_w
			case 0x14:	// ldc2_w
				if(code[pc] == 0x12)
					helps = ((unsigned short)code[pc+1]);
				else
					helps = (((unsigned short)code[pc+1])<<8) + ((unsigned short)code[pc+2]);

				if(code[pc] == 0x14) {
					// ldc2_w
					if(constPool[helps]->isLong() || constPool[helps]->isDouble()) {
						unsigned char *qwd = constPool[helps]->getQWord();

						methodFrame->push((((unsigned long)qwd[0])<<24) + (((unsigned long)qwd[1])<<16) + (((unsigned long)qwd[2])<<8) + ((unsigned long)qwd[3]));
						methodFrame->push((((unsigned long)qwd[4])<<24) + (((unsigned long)qwd[5])<<16) + (((unsigned long)qwd[6])<<8) + ((unsigned long)qwd[7]));
					}
					else {
						if(!globalClassStack->hasClass("java/lang/LinkageError"))
							globalClassStack->loadClass("java/lang/LinkageError");
						Java *exc = globalClassStack->loadClass("java/lang/LinkageError");
						if(exc) {
							exception = exc->instantiate();
							methodFrame->push(exception);
							exc->runMethod("<init>()V", methodFrame);
						}
					}
				}
				else {
					// ldc_w or ldc
					if(constPool[helps]->isInteger() || constPool[helps]->isFloat()) {
						methodFrame->push(constPool[helps]->getLong());
					}
					else if(constPool[helps]->isString()) {
						helps = constPool[helps]->getWord();
						if(constPool[helps]->isUtf8()) {
#ifdef JDEBUG2
							if(debug) {
								Forbid();
								printf("Pushing String %s\n", constPool[helps]->getCString());
								Permit();
							}
#endif
							JString *sClass = (JString *)globalClassStack->loadClass("java/lang/String");
							helpl = sClass->instantiate();
							sClass->initStringFromConst(helpl, constPool[helps]);
							methodFrame->push(helpl);
						}
					}
					else {
						if(!globalClassStack->hasClass("java/lang/LinkageError"))
							globalClassStack->loadClass("java/lang/LinkageError");
						Java *exc = globalClassStack->loadClass("java/lang/LinkageError");
						if(exc) {
							exception = exc->instantiate();
							methodFrame->push(exception);
							exc->runMethod("<init>()V", methodFrame);
						}
					}
				}

				if(code[pc] == 0x12)
					pc+=2;
				else
					pc+=3;
				break;
			case 0x15:	// iload
			case 0x17:	// fload
			case 0x19:	// aload
				if(wide)
					helps = (((unsigned short)code[pc+1])<<8) + ((unsigned short)code[pc+2]);
				else
					helps = ((unsigned short)code[pc+1]);

				methodFrame->push(methodFrame->get(helps));
				pc+=2+(wide?1:0);
				break;
			case 0x16:	// lload
			case 0x18:	// dload
				if(wide)
					helps = (((unsigned short)code[pc+1])<<8) + ((unsigned short)code[pc+2]);
				else
					helps = ((unsigned short)code[pc+1]);

				methodFrame->push(methodFrame->get(helps));
				methodFrame->push(methodFrame->get(helps+1));
				pc+=2+(wide?1:0);
				break;
			case 0x1A:	// iload_0
			case 0x22:	// fload_0
			case 0x2A:	// aload_0
				methodFrame->push(methodFrame->get(0));
				pc++;
				break;
			case 0x1B:	// iload_1
			case 0x23:	// fload_1
			case 0x2B:	// aload_1
				methodFrame->push(methodFrame->get(1));
				pc++;
				break;
			case 0x1C:	// iload_2
			case 0x24:	// fload_2
			case 0x2C:	// aload_2
				methodFrame->push(methodFrame->get(2));
				pc++;
				break;
			case 0x1D:	// iload_3
			case 0x25:	// fload_3
			case 0x2D:	// aload_3
				methodFrame->push(methodFrame->get(3));
				pc++;
				break;
			case 0x1E:	// lload_0
			case 0x26:	// dload_0
				methodFrame->push(methodFrame->get(0));
				methodFrame->push(methodFrame->get(1));
				pc++;
				break;
			case 0x1F:	// lload_1
			case 0x27:	// dload_1
				methodFrame->push(methodFrame->get(1));
				methodFrame->push(methodFrame->get(2));
				pc++;
				break;
			case 0x20:	// iload_2
			case 0x28:	// dload_2
				methodFrame->push(methodFrame->get(2));
				methodFrame->push(methodFrame->get(3));
				pc++;
				break;
			case 0x21:	// iload_3
			case 0x29:	// dload_3
				methodFrame->push(methodFrame->get(3));
				methodFrame->push(methodFrame->get(4));
				pc++;
				break;
			case 0x2E:	// iaload
				{
					unsigned long index = methodFrame->pop();
					unsigned long array = methodFrame->pop();

					ObjectInfo *objInf = globalObjectStack->getObjectInfo(array);
					if(objInf) {
						ObjectField *field = objInf->getField(refSize);
						if(field) {
							if(field->getLong() > index) {
								field = objInf->getField(refType);
								if(field) {
									if(field->getLong() == JAVA_ARRAY_INT) {
										field = objInf->getField(refContent);
										if(field) {
											unsigned long *help = (unsigned long *)field->getGeneric();
											if(help) {
												methodFrame->push(help[index]);
											}
											else {
												Java *exc = globalClassStack->loadClass("java/lang/NullPointerException");
												if(exc) {
													exception = exc->instantiate();
													methodFrame->push(exception);
													exc->runMethod("<init>()V", methodFrame);
												}
											}
										}
									}
									else {
										// ClassCastException
										Java *exc = globalClassStack->loadClass("java/lang/ClassCastException");
										if(exc) {
											exception = exc->instantiate();
											methodFrame->push(exception);
											exc->runMethod("<init>()V", methodFrame);
										}
									}
								}
							}
							else {
								// Throw ArrayIndexOutOfBounds Exception
								Java *exc = globalClassStack->loadClass("java/lang/ArrayIndexOutOfBoundsException");
								if(exc) {
									exception = exc->instantiate();
									methodFrame->push(exception);
									exc->runMethod("<init>()V", methodFrame);
								}
							}
						}
					}
				}
				pc++;
				break;
			case 0x2F:	// laload
				{
					unsigned long index = methodFrame->pop();
					unsigned long array = methodFrame->pop();

					ObjectInfo *objInf = globalObjectStack->getObjectInfo(array);
					if(objInf) {
						ObjectField *field = objInf->getField(refSize);
						if(field) {
							if(field->getLong() > index) {
								field = objInf->getField(refType);
								if(field) {
									if(field->getLong() == JAVA_ARRAY_LONG) {
										field = objInf->getField(refContent);
										if(field) {
											unsigned long *help = (unsigned long *)field->getGeneric();
											if(help) {
												methodFrame->push(help[index*2]);
												methodFrame->push(help[index*2+1]);
											}
											else {
												Java *exc = globalClassStack->loadClass("java/lang/NullPointerException");
												if(exc) {
													exception = exc->instantiate();
													methodFrame->push(exception);
													exc->runMethod("<init>()V", methodFrame);
												}
											}
										}
									}
									else {
										// ClassCastException
										Java *exc = globalClassStack->loadClass("java/lang/ClassCastException");
										if(exc) {
											exception = exc->instantiate();
											methodFrame->push(exception);
											exc->runMethod("<init>()V", methodFrame);
										}
									}
								}
							}
							else {
								// Throw ArrayIndexOutOfBounds Exception
								Java *exc = globalClassStack->loadClass("java/lang/ArrayIndexOutOfBoundsException");
								if(exc) {
									exception = exc->instantiate();
									methodFrame->push(exception);
									exc->runMethod("<init>()V", methodFrame);
								}
							}
						}
					}
				}
				pc++;
				break;
			case 0x30:	// faload
				{
					unsigned long index = methodFrame->pop();
					unsigned long array = methodFrame->pop();

					ObjectInfo *objInf = globalObjectStack->getObjectInfo(array);
					if(objInf) {
						ObjectField *field = objInf->getField(refSize);
						if(field) {
							if(field->getLong() > index) {
								field = objInf->getField(refType);
								if(field) {
									if(field->getLong() == JAVA_ARRAY_FLOAT) {
										field = objInf->getField(refContent);
										if(field) {
											unsigned long *help = (unsigned long *)field->getGeneric();
											if(help) {
												methodFrame->push(help[index]);
											}
											else {
												Java *exc = globalClassStack->loadClass("java/lang/NullPointerException");
												if(exc) {
													exception = exc->instantiate();
													methodFrame->push(exception);
													exc->runMethod("<init>()V", methodFrame);
												}
											}
										}
									}
									else {
										// ClassCastException
										Java *exc = globalClassStack->loadClass("java/lang/ClassCastException");
										if(exc) {
											exception = exc->instantiate();
											methodFrame->push(exception);
											exc->runMethod("<init>()V", methodFrame);
										}
									}
								}
							}
							else {
								// Throw ArrayIndexOutOfBounds Exception
								Java *exc = globalClassStack->loadClass("java/lang/ArrayIndexOutOfBoundsException");
								if(exc) {
									exception = exc->instantiate();
									methodFrame->push(exception);
									exc->runMethod("<init>()V", methodFrame);
								}
							}
						}
					}
				}
				pc++;
				break;
			case 0x31:	// daload
				{
					unsigned long index = methodFrame->pop();
					unsigned long array = methodFrame->pop();

					ObjectInfo *objInf = globalObjectStack->getObjectInfo(array);
					if(objInf) {
						ObjectField *field = objInf->getField(refSize);
						if(field) {
							if(field->getLong() > index) {
								field = objInf->getField(refType);
								if(field) {
									if((field->getLong() == JAVA_ARRAY_BOOLEAN) || (field->getLong() == JAVA_ARRAY_DOUBLE)) {
										field = objInf->getField(refContent);
										if(field) {
											unsigned long *help = (unsigned long *)field->getGeneric();
											if(help) {
												methodFrame->push(help[index*2]);
												methodFrame->push(help[index*2+1]);
											}
											else {
												Java *exc = globalClassStack->loadClass("java/lang/NullPointerException");
												if(exc) {
													exception = exc->instantiate();
													methodFrame->push(exception);
													exc->runMethod("<init>()V", methodFrame);
												}
											}
										}
									}
									else {
										// ClassCastException
										Java *exc = globalClassStack->loadClass("java/lang/ClassCastException");
										if(exc) {
											exception = exc->instantiate();
											methodFrame->push(exception);
											exc->runMethod("<init>()V", methodFrame);
										}
									}
								}
							}
							else {
								// Throw ArrayIndexOutOfBounds Exception
								Java *exc = globalClassStack->loadClass("java/lang/ArrayIndexOutOfBoundsException");
								if(exc) {
									exception = exc->instantiate();
									methodFrame->push(exception);
									exc->runMethod("<init>()V", methodFrame);
								}
							}
						}
					}
				}
				pc++;
				break;
			case 0x32:	// aaload
				{
					unsigned long index = methodFrame->pop();
					unsigned long array = methodFrame->pop();

					ObjectInfo *objInf = globalObjectStack->getObjectInfo(array);
					if(objInf) {
						ObjectField *field = objInf->getField(refSize);
						if(field) {
							if(field->getLong() > index) {
								field = objInf->getField(refType);
								if(field) {
									if(field->getLong() == JAVA_ARRAY_REF) {
										field = objInf->getField(refContent);
										if(field) {
											unsigned long *help = (unsigned long *)field->getGeneric();
											if(help) {
												methodFrame->push(help[index]);
											}
											else {
												Java *exc = globalClassStack->loadClass("java/lang/NullPointerException");
												if(exc) {
													exception = exc->instantiate();
													methodFrame->push(exception);
													exc->runMethod("<init>()V", methodFrame);
												}
											}
										}
									}
									else {
										// ClassCastException
										Java *exc = globalClassStack->loadClass("java/lang/ClassCastException");
										if(exc) {
											exception = exc->instantiate();
											methodFrame->push(exception);
											exc->runMethod("<init>()V", methodFrame);
										}
									}
								}
							}
							else {
								// Throw ArrayIndexOutOfBounds Exception
								Java *exc = globalClassStack->loadClass("java/lang/ArrayIndexOutOfBoundsException");
								if(exc) {
									exception = exc->instantiate();
									methodFrame->push(exception);
									exc->runMethod("<init>()V", methodFrame);
								}
							}
						}
					}
				}
				pc++;
				break;
			case 0x33:	// baload
				{
					unsigned long index = methodFrame->pop();
					unsigned long array = methodFrame->pop();

					ObjectInfo *objInf = globalObjectStack->getObjectInfo(array);
					if(objInf) {
						ObjectField *field = objInf->getField(refSize);
						if(field) {
							if(field->getLong() > index) {
								field = objInf->getField(refType);
								if(field) {
									if((field->getLong() == JAVA_ARRAY_BOOLEAN) || (field->getLong() == JAVA_ARRAY_BYTE)) {
										field = objInf->getField(refContent);
										if(field) {
											signed char *help = (signed char *)field->getGeneric();
											if(help) {
												methodFrame->push(help[index]);
											}
											else {
												Java *exc = globalClassStack->loadClass("java/lang/NullPointerException");
												if(exc) {
													exception = exc->instantiate();
													methodFrame->push(exception);
													exc->runMethod("<init>()V", methodFrame);
												}
											}
										}
									}
									else {
										// ClassCastException
										Java *exc = globalClassStack->loadClass("java/lang/ClassCastException");
										if(exc) {
											exception = exc->instantiate();
											methodFrame->push(exception);
											exc->runMethod("<init>()V", methodFrame);
										}
									}
								}
							}
							else {
								// Throw ArrayIndexOutOfBounds Exception
								Java *exc = globalClassStack->loadClass("java/lang/ArrayIndexOutOfBoundsException");
								if(exc) {
									exception = exc->instantiate();
									methodFrame->push(exception);
									exc->runMethod("<init>()V", methodFrame);
								}
							}
						}
					}
				}
				pc++;
				break;
			case 0x34:	// caload
				{
					unsigned long index = methodFrame->pop();
					unsigned long array = methodFrame->pop();

					ObjectInfo *objInf = globalObjectStack->getObjectInfo(array);
					if(objInf) {
						ObjectField *field = objInf->getField(refSize);
						if(field) {
							if(field->getLong() > index) {
								field = objInf->getField(refType);
								if(field) {
									if((field->getLong() == JAVA_ARRAY_BOOLEAN) || (field->getLong() == JAVA_ARRAY_CHAR)) {
										field = objInf->getField(refContent);
										if(field) {
											unsigned short *help = (unsigned short *)field->getGeneric();
											if(help) {
												methodFrame->push(help[index]);
											}
											else {
												Java *exc = globalClassStack->loadClass("java/lang/NullPointerException");
												if(exc) {
													exception = exc->instantiate();
													methodFrame->push(exception);
													exc->runMethod("<init>()V", methodFrame);
												}
											}
										}
									}
									else {
										// ClassCastException
										Java *exc = globalClassStack->loadClass("java/lang/ClassCastException");
										if(exc) {
											exception = exc->instantiate();
											methodFrame->push(exception);
											exc->runMethod("<init>()V", methodFrame);
										}
									}
								}
							}
							else {
								// Throw ArrayIndexOutOfBounds Exception
								Java *exc = globalClassStack->loadClass("java/lang/ArrayIndexOutOfBoundsException");
								if(exc) {
									exception = exc->instantiate();
									methodFrame->push(exception);
									exc->runMethod("<init>()V", methodFrame);
								}
							}
						}
					}
				}
				pc++;
				break;
			case 0x35:	// saload
				{
					unsigned long index = methodFrame->pop();
					unsigned long array = methodFrame->pop();

					ObjectInfo *objInf = globalObjectStack->getObjectInfo(array);
					if(objInf) {
						ObjectField *field = objInf->getField(refSize);
						if(field) {
							if(field->getLong() > index) {
								field = objInf->getField(refType);
								if(field) {
									if((field->getLong() == JAVA_ARRAY_BOOLEAN) || (field->getLong() == JAVA_ARRAY_SHORT)) {
										field = objInf->getField(refContent);
										if(field) {
											signed short *help = (signed short *)field->getGeneric();
											if(help) {
												methodFrame->push(help[index]);
											}
											else {
												Java *exc = globalClassStack->loadClass("java/lang/NullPointerException");
												if(exc) {
													exception = exc->instantiate();
													methodFrame->push(exception);
													exc->runMethod("<init>()V", methodFrame);
												}
											}
										}
									}
									else {
										// ClassCastException
										Java *exc = globalClassStack->loadClass("java/lang/ClassCastException");
										if(exc) {
											exception = exc->instantiate();
											methodFrame->push(exception);
											exc->runMethod("<init>()V", methodFrame);
										}
									}
								}
							}
							else {
								// Throw ArrayIndexOutOfBounds Exception
								Java *exc = globalClassStack->loadClass("java/lang/ArrayIndexOutOfBoundsException");
								if(exc) {
									exception = exc->instantiate();
									methodFrame->push(exception);
									exc->runMethod("<init>()V", methodFrame);
								}
							}
						}
					}
				}
				pc++;
				break;
			case 0x36:	// istore
			case 0x38:	// fstore
			case 0x3A:	// astore
				if(wide)
					helps = (((unsigned short)code[pc+1])<<8) + ((unsigned short)code[pc+2]);
				else
					helps = ((unsigned short)code[pc+1]);

				methodFrame->set(helps, methodFrame->pop());
				pc+=2+(wide?1:0);
				break;
			case 0x37:	// lstore
			case 0x39:	// dstore
				if(wide)
					helps = (((unsigned short)code[pc+1])<<8) + ((unsigned short)code[pc+2]);
				else
					helps = ((unsigned short)code[pc+1]);

				methodFrame->set(helps+1, methodFrame->pop());
				methodFrame->set(helps,   methodFrame->pop());
				pc+=2+(wide?1:0);
				break;
			case 0x3B:	// istore_0
			case 0x43:	// fstore_0
			case 0x4B:	// astore_0
				methodFrame->set(0, methodFrame->pop());
				pc++;
				break;
			case 0x3C:	// istore_1
			case 0x44:	// fstore_1
			case 0x4C:	// astore_1
				methodFrame->set(1, methodFrame->pop());
				pc++;
				break;
			case 0x3D:	// istore_2
			case 0x45:	// fstore_2
			case 0x4D:	// astore_2
				methodFrame->set(2, methodFrame->pop());
				pc++;
				break;
			case 0x3E:	// istore_3
			case 0x46:	// fstore_3
			case 0x4E:	// astore_3
				methodFrame->set(3, methodFrame->pop());
				pc++;
				break;
			case 0x3F:	// lstore_0
			case 0x47:	// dstore_0
				methodFrame->set(1, methodFrame->pop());
				methodFrame->set(0, methodFrame->pop());
				pc++;
				break;
			case 0x40:	// lstore_1
			case 0x48:	// dstore_1
				methodFrame->set(2, methodFrame->pop());
				methodFrame->set(1, methodFrame->pop());
				pc++;
				break;
			case 0x41:	// lstore_2
			case 0x49:	// dstore_2
				methodFrame->set(3, methodFrame->pop());
				methodFrame->set(2, methodFrame->pop());
				pc++;
				break;
			case 0x42:	// lstore_3
			case 0x4A:	// dstore_3
				methodFrame->set(4, methodFrame->pop());
				methodFrame->set(3, methodFrame->pop());
				pc++;
				break;
			case 0x4F:	// iastore
				{
					unsigned long value = methodFrame->pop();
					unsigned long index = methodFrame->pop();
					unsigned long array = methodFrame->pop();

					ObjectInfo *objInf = globalObjectStack->getObjectInfo(array);
					if(objInf) {
						ObjectField *field = objInf->getField(refSize);
						if(field) {
							if(field->getLong() > index) {
								field = objInf->getField(refType);
								if(field) {
									if(field->getLong() == JAVA_ARRAY_INT) {
										field = objInf->getField(refContent);
										if(field) {
											unsigned long *help = (unsigned long *)field->getGeneric();
											if(help) {
												help[index] = value;
											}
											else {
												Java *exc = globalClassStack->loadClass("java/lang/NullPointerException");
												if(exc) {
													exception = exc->instantiate();
													methodFrame->push(exception);
													exc->runMethod("<init>()V", methodFrame);
												}
											}
										}
									}
									else {
										// ClassCastException
										Java *exc = globalClassStack->loadClass("java/lang/ClassCastException");
										if(exc) {
											exception = exc->instantiate();
											methodFrame->push(exception);
											exc->runMethod("<init>()V", methodFrame);
										}
									}
								}
							}
							else {
								// Throw ArrayIndexOutOfBounds Exception
								Java *exc = globalClassStack->loadClass("java/lang/ArrayIndexOutOfBoundsException");
								if(exc) {
									exception = exc->instantiate();
									methodFrame->push(exception);
									exc->runMethod("<init>()V", methodFrame);
								}
							}
						}
					}
				}
				pc++;
				break;
			case 0x50:	// lastore
				{
					unsigned long valuelo = methodFrame->pop();
					unsigned long valuehi = methodFrame->pop();
					unsigned long index = methodFrame->pop();
					unsigned long array = methodFrame->pop();

					ObjectInfo *objInf = globalObjectStack->getObjectInfo(array);
					if(objInf) {
						ObjectField *field = objInf->getField(refSize);
						if(field) {
							if(field->getLong() > index) {
								field = objInf->getField(refType);
								if(field) {
									if(field->getLong() == JAVA_ARRAY_LONG) {
										field = objInf->getField(refContent);
										if(field) {
											unsigned long *help = (unsigned long *)field->getGeneric();
											if(help) {
												help[index*2] = valuehi;
												help[index*2+1]=valuelo;
											}
											else {
												Java *exc = globalClassStack->loadClass("java/lang/NullPointerException");
												if(exc) {
													exception = exc->instantiate();
													methodFrame->push(exception);
													exc->runMethod("<init>()V", methodFrame);
												}
											}
										}
									}
									else {
										// ClassCastException
										Java *exc = globalClassStack->loadClass("java/lang/ClassCastException");
										if(exc) {
											exception = exc->instantiate();
											methodFrame->push(exception);
											exc->runMethod("<init>()V", methodFrame);
										}
									}
								}
							}
							else {
								// Throw ArrayIndexOutOfBounds Exception
								Java *exc = globalClassStack->loadClass("java/lang/ArrayIndexOutOfBoundsException");
								if(exc) {
									exception = exc->instantiate();
									methodFrame->push(exception);
									exc->runMethod("<init>()V", methodFrame);
								}
							}
						}
					}
				}
				pc++;
				break;
			case 0x51:	// fastore
				{
					unsigned long value = methodFrame->pop();
					unsigned long index = methodFrame->pop();
					unsigned long array = methodFrame->pop();

					ObjectInfo *objInf = globalObjectStack->getObjectInfo(array);
					if(objInf) {
						ObjectField *field = objInf->getField(refSize);
						if(field) {
							if(field->getLong() > index) {
								field = objInf->getField(refType);
								if(field) {
									if(field->getLong() == JAVA_ARRAY_FLOAT) {
										field = objInf->getField(refContent);
										if(field) {
											unsigned long *help = (unsigned long *)field->getGeneric();
											if(help) {
												help[index] = value;
											}
											else {
												Java *exc = globalClassStack->loadClass("java/lang/NullPointerException");
												if(exc) {
													exception = exc->instantiate();
													methodFrame->push(exception);
													exc->runMethod("<init>()V", methodFrame);
												}
											}
										}
									}
									else {
										// ClassCastException
										Java *exc = globalClassStack->loadClass("java/lang/ClassCastException");
										if(exc) {
											exception = exc->instantiate();
											methodFrame->push(exception);
											exc->runMethod("<init>()V", methodFrame);
										}
									}
								}
							}
							else {
								// Throw ArrayIndexOutOfBounds Exception
								Java *exc = globalClassStack->loadClass("java/lang/ArrayIndexOutOfBoundsException");
								if(exc) {
									exception = exc->instantiate();
									methodFrame->push(exception);
									exc->runMethod("<init>()V", methodFrame);
								}
							}
						}
					}
				}
				pc++;
				break;
			case 0x52:	// dastore
				{
					unsigned long valuelo = methodFrame->pop();
					unsigned long valuehi = methodFrame->pop();
					unsigned long index = methodFrame->pop();
					unsigned long array = methodFrame->pop();

					ObjectInfo *objInf = globalObjectStack->getObjectInfo(array);
					if(objInf) {
						ObjectField *field = objInf->getField(refSize);
						if(field) {
							if(field->getLong() > index) {
								field = objInf->getField(refType);
								if(field) {
									if(field->getLong() == JAVA_ARRAY_DOUBLE) {
										field = objInf->getField(refContent);
										if(field) {
											unsigned long *help = (unsigned long *)field->getGeneric();
											if(help) {
												help[index*2] = valuehi;
												help[index*2+1]=valuelo;
											}
											else {
												Java *exc = globalClassStack->loadClass("java/lang/NullPointerException");
												if(exc) {
													exception = exc->instantiate();
													methodFrame->push(exception);
													exc->runMethod("<init>()V", methodFrame);
												}
											}
										}
									}
									else {
										// ClassCastException
										Java *exc = globalClassStack->loadClass("java/lang/ClassCastException");
										if(exc) {
											exception = exc->instantiate();
											methodFrame->push(exception);
											exc->runMethod("<init>()V", methodFrame);
										}
									}
								}
							}
							else {
								// Throw ArrayIndexOutOfBounds Exception
								Java *exc = globalClassStack->loadClass("java/lang/ArrayIndexOutOfBoundsException");
								if(exc) {
									exception = exc->instantiate();
									methodFrame->push(exception);
									exc->runMethod("<init>()V", methodFrame);
								}
							}
						}
					}
				}
				pc++;
				break;
			case 0x53:	// aastore
				{
					unsigned long value = methodFrame->pop();
					unsigned long index = methodFrame->pop();
					unsigned long array = methodFrame->pop();

					ObjectInfo *objInf = globalObjectStack->getObjectInfo(array);
					if(objInf) {
						ObjectField *field = objInf->getField(refSize);
						if(field) {
							if(field->getLong() > index) {
								field = objInf->getField(refType);
								if(field) {
									if(field->getLong() == JAVA_ARRAY_REF) {
										field = objInf->getField(refContent);
										if(field) {
											unsigned long *help = (unsigned long *)field->getGeneric();
											if(help) {
												help[index] = value;
											}
											else {
												Java *exc = globalClassStack->loadClass("java/lang/NullPointerException");
												if(exc) {
													exception = exc->instantiate();
													methodFrame->push(exception);
													exc->runMethod("<init>()V", methodFrame);
												}
											}
										}
									}
									else {
										// ClassCastException
										Java *exc = globalClassStack->loadClass("java/lang/ClassCastException");
										if(exc) {
											exception = exc->instantiate();
											methodFrame->push(exception);
											exc->runMethod("<init>()V", methodFrame);
										}
									}
								}
							}
							else {
								// Throw ArrayIndexOutOfBounds Exception
								Java *exc = globalClassStack->loadClass("java/lang/ArrayIndexOutOfBoundsException");
								if(exc) {
									exception = exc->instantiate();
									methodFrame->push(exception);
									exc->runMethod("<init>()V", methodFrame);
								}
							}
						}
					}
				}
				pc++;
				break;
			case 0x54:	// bastore
				{
					unsigned long value = methodFrame->pop();
					unsigned long index = methodFrame->pop();
					unsigned long array = methodFrame->pop();

					ObjectInfo *objInf = globalObjectStack->getObjectInfo(array);
					if(objInf) {
						ObjectField *field = objInf->getField(refSize);
						if(field) {
							if(field->getLong() > index) {
								field = objInf->getField(refType);
								if(field) {
									if((field->getLong() == JAVA_ARRAY_BOOLEAN) || (field->getLong() == JAVA_ARRAY_BYTE)) {
										field = objInf->getField(refContent);
										if(field) {
											signed char *help = (signed char *)field->getGeneric();
											if(help) {
												help[index] = value & 0xFFL;
											}
											else {
												Java *exc = globalClassStack->loadClass("java/lang/NullPointerException");
												if(exc) {
													exception = exc->instantiate();
													methodFrame->push(exception);
													exc->runMethod("<init>()V", methodFrame);
												}
											}
										}
									}
									else {
										// ClassCastException
										Java *exc = globalClassStack->loadClass("java/lang/ClassCastException");
										if(exc) {
											exception = exc->instantiate();
											methodFrame->push(exception);
											exc->runMethod("<init>()V", methodFrame);
										}
									}
								}
							}
							else {
								// Throw ArrayIndexOutOfBounds Exception
								Java *exc = globalClassStack->loadClass("java/lang/ArrayIndexOutOfBoundsException");
								if(exc) {
									exception = exc->instantiate();
									methodFrame->push(exception);
									exc->runMethod("<init>()V", methodFrame);
								}
							}
						}
					}
				}
				pc++;
				break;
			case 0x55:	// castore
				{
					unsigned long value = methodFrame->pop();
					unsigned long index = methodFrame->pop();
					unsigned long array = methodFrame->pop();

					ObjectInfo *objInf = globalObjectStack->getObjectInfo(array);
					if(objInf) {
						ObjectField *field = objInf->getField(refSize);
						if(field) {
							if(field->getLong() > index) {
								field = objInf->getField(refType);
								if(field) {
									if(field->getLong() == JAVA_ARRAY_CHAR) {
										field = objInf->getField(refContent);
										if(field) {
											unsigned short *help = (unsigned short *)field->getGeneric();
											if(help) {
												help[index] = value & 0xFFFFL;
											}
											else {
												Java *exc = globalClassStack->loadClass("java/lang/NullPointerException");
												if(exc) {
													exception = exc->instantiate();
													methodFrame->push(exception);
													exc->runMethod("<init>()V", methodFrame);
												}
											}
										}
									}
									else {
										// ClassCastException
										Java *exc = globalClassStack->loadClass("java/lang/ClassCastException");
										if(exc) {
											exception = exc->instantiate();
											methodFrame->push(exception);
											exc->runMethod("<init>()V", methodFrame);
										}
									}
								}
							}
							else {
								// Throw ArrayIndexOutOfBounds Exception
								Java *exc = globalClassStack->loadClass("java/lang/ArrayIndexOutOfBoundsException");
								if(exc) {
									exception = exc->instantiate();
									methodFrame->push(exception);
									exc->runMethod("<init>()V", methodFrame);
								}
							}
						}
					}
				}
				pc++;
				break;
			case 0x56:	// sastore
				{
					unsigned long value = methodFrame->pop();
					unsigned long index = methodFrame->pop();
					unsigned long array = methodFrame->pop();

					ObjectInfo *objInf = globalObjectStack->getObjectInfo(array);
					if(objInf) {
						ObjectField *field = objInf->getField(refSize);
						if(field) {
							if(field->getLong() > index) {
								field = objInf->getField(refType);
								if(field) {
									if(field->getLong() == JAVA_ARRAY_SHORT) {
										field = objInf->getField(refContent);
										if(field) {
											signed short *help = (signed short *)field->getGeneric();
											if(help) {
												help[index] = value & 0xFFFFL;
											}
											else {
												Java *exc = globalClassStack->loadClass("java/lang/NullPointerException");
												if(exc) {
													exception = exc->instantiate();
													methodFrame->push(exception);
													exc->runMethod("<init>()V", methodFrame);
												}
											}
										}
									}
									else {
										// ClassCastException
										Java *exc = globalClassStack->loadClass("java/lang/ClassCastException");
										if(exc) {
											exception = exc->instantiate();
											methodFrame->push(exception);
											exc->runMethod("<init>()V", methodFrame);
										}
									}
								}
							}
							else {
								// Throw ArrayIndexOutOfBounds Exception
								Java *exc = globalClassStack->loadClass("java/lang/ArrayIndexOutOfBoundsException");
								if(exc) {
									exception = exc->instantiate();
									methodFrame->push(exception);
									exc->runMethod("<init>()V", methodFrame);
								}
							}
						}
					}
				}
				pc++;
				break;
			case 0x57:	// pop
				methodFrame->pop();
				pc++;
				break;
			case 0x58:	// pop2
				methodFrame->pop();
				methodFrame->pop();
				pc++;
				break;
			case 0x59:	// dup
				methodFrame->push(methodFrame->peek(0));
				pc++;
				break;
			case 0x5A:	// dup_x1
				{
					unsigned long st1 = methodFrame->pop();
					unsigned long st2 = methodFrame->pop();
					methodFrame->push(st1);
					methodFrame->push(st2);
					methodFrame->push(st1);
				}
				pc++;
				break;
			case 0x5B:	// dup_x2
				{
					unsigned long st1 = methodFrame->pop();
					unsigned long st2 = methodFrame->pop();
					unsigned long st3 = methodFrame->pop();
					methodFrame->push(st1);
					methodFrame->push(st3);
					methodFrame->push(st2);
					methodFrame->push(st1);
				}
				pc++;
				break;
			case 0x5C:	// dup2
				methodFrame->push(methodFrame->peek(1));
				methodFrame->push(methodFrame->peek(1));
				pc++;
				break;
			case 0x5D:	// dup2_x1
				{
					unsigned long st1 = methodFrame->pop();
					unsigned long st2 = methodFrame->pop();
					unsigned long st3 = methodFrame->pop();
					methodFrame->push(st2);
					methodFrame->push(st1);
					methodFrame->push(st3);
					methodFrame->push(st2);
					methodFrame->push(st1);
				}
				pc++;
				break;
			case 0x5E:	// dup2_x2
				{
					unsigned long st1 = methodFrame->pop();
					unsigned long st2 = methodFrame->pop();
					unsigned long st3 = methodFrame->pop();
					unsigned long st4 = methodFrame->pop();
					methodFrame->push(st2);
					methodFrame->push(st1);
					methodFrame->push(st4);
					methodFrame->push(st3);
					methodFrame->push(st2);
					methodFrame->push(st1);
				}
				pc++;
				break;
			case 0x5F:	// swap
				{
					unsigned long st1 = methodFrame->pop();
					unsigned long st2 = methodFrame->pop();
					methodFrame->push(st1);
					methodFrame->push(st2);
				}
				pc++;
				break;
			case 0x60:	// iadd
				{
					signed long st1 = methodFrame->pop();
					signed long st2 = methodFrame->pop();
					methodFrame->push(st1+st2);
				}
				pc++;
				break;
			case 0x61:	// ladd
				{
					unsigned long st1 = methodFrame->pop();
					unsigned long st2 = methodFrame->pop();
					unsigned char val1[8];
					unsigned char val2[8];
					unsigned char result[8];
					val1[0] = (st2>>24) & 0xFF;
					val1[1] = (st2>>16) & 0xFF;
					val1[2] = (st2>>8)  & 0xFF;
					val1[3] = (st2 & 0xFF);
					val1[4] = (st1>>24) & 0xFF;
					val1[5] = (st1>>16) & 0xFF;
					val1[6] = (st1>>8)  & 0xFF;
					val1[7] = (st1 & 0xFF);

					st1 = methodFrame->pop();
					st2 = methodFrame->pop();

					val2[0] = (st2>>24) & 0xFF;
					val2[1] = (st2>>16) & 0xFF;
					val2[2] = (st2>>8)  & 0xFF;
					val2[3] = (st2 & 0xFF);
					val2[4] = (st1>>24) & 0xFF;
					val2[5] = (st1>>16) & 0xFF;
					val2[6] = (st1>>8)  & 0xFF;
					val2[7] = (st1 & 0xFF);

					// now ADD:

					unsigned short carry = 0;

					for(helps = 7; ((signed short)helps) >= 0; helps--) {
						unsigned short res = ((unsigned short)val1[helps]) + ((unsigned short)val2[helps]) + carry;
						result[helps] = res & 0xFF;
						carry = res >> 8;
					}

					// Now Push back:

					methodFrame->push((((unsigned long)result[0])<<24) + (((unsigned long)result[1])<<16) + (((unsigned long)result[2])<<8) + ((unsigned long)result[3]));
					methodFrame->push((((unsigned long)result[4])<<24) + (((unsigned long)result[5])<<16) + (((unsigned long)result[6])<<8) + ((unsigned long)result[7]));
				}
				pc++;
				break;
			case 0x62:	// fadd
				{
					float flVal1=0.0, flVal2=0.0;
					unsigned long *flPtr1 = (unsigned long *)&flVal1;
					unsigned long *flPtr2 = (unsigned long *)&flVal2;

					*flPtr2 = methodFrame->pop();
					*flPtr1 = methodFrame->pop();

					flVal1 += flVal2;

					methodFrame->push(*flPtr1);
				}
				pc++;
				break;
			case 0x63:	// dadd
				{
					double dbVal1 = 0.0, dbVal2=0.0;
					unsigned long *dbPtr1 = (unsigned long *)&dbVal1;
					unsigned long *dbPtr2 = (unsigned long *)&dbVal2;

					dbPtr2[1] = methodFrame->pop();
					dbPtr2[0] = methodFrame->pop();
					dbPtr1[1] = methodFrame->pop();
					dbPtr1[0] = methodFrame->pop();

					dbVal1 += dbVal2;

					methodFrame->push(dbPtr1[0]);
					methodFrame->push(dbPtr1[1]);
				}
				pc++;
				break;
			case 0x64:	// isub
				{
					signed long st1 = methodFrame->pop();
					signed long st2 = methodFrame->pop();
					methodFrame->push(st2-st1);
				}
				pc++;
				break;
			case 0x65:	// lsub
				{
					unsigned long val2lo = methodFrame->pop();
					unsigned long val2hi = methodFrame->pop();
					unsigned long val1lo = methodFrame->pop();
					unsigned long val1hi = methodFrame->pop();
					val2lo ^= 0xFFFFFFFFL;
					val2hi ^= 0xFFFFFFFFL;
					val2lo++;
					if(val2lo==0L) val2hi++;

					unsigned char val1[8];
					unsigned char val2[8];
					unsigned char result[8];

					val1[0] = (val1hi>>24) & 0xFF;
					val1[1] = (val1hi>>16) & 0xFF;
					val1[2] = (val1hi>>8)  & 0xFF;
					val1[3] = (val1hi & 0xFF);
					val1[4] = (val1lo>>24) & 0xFF;
					val1[5] = (val1lo>>16) & 0xFF;
					val1[6] = (val1lo>>8)  & 0xFF;
					val1[7] = (val1lo & 0xFF);

					val2[0] = (val2hi>>24) & 0xFF;
					val2[1] = (val2hi>>16) & 0xFF;
					val2[2] = (val2hi>>8)  & 0xFF;
					val2[3] = (val2hi & 0xFF);
					val2[4] = (val2lo>>24) & 0xFF;
					val2[5] = (val2lo>>16) & 0xFF;
					val2[6] = (val2lo>>8)  & 0xFF;
					val2[7] = (val2lo & 0xFF);

					// now ADD:

					unsigned short carry = 0;

					for(helps = 7; ((signed short)helps) >= 0; helps--) {
						unsigned short res = ((unsigned short)val1[helps]) + ((unsigned short)val2[helps]) + carry;
						result[helps] = res & 0xFF;
						carry = res >> 8;
					}

					// Now Push back:

					methodFrame->push((((unsigned long)result[0])<<24) + (((unsigned long)result[1])<<16) + (((unsigned long)result[2])<<8) + ((unsigned long)result[3]));
					methodFrame->push((((unsigned long)result[4])<<24) + (((unsigned long)result[5])<<16) + (((unsigned long)result[6])<<8) + ((unsigned long)result[7]));
				}
				pc++;
				break;
			case 0x66:	// fsub
				{
					float flVal1=0.0, flVal2=0.0;
					unsigned long *flPtr1 = (unsigned long *)&flVal1;
					unsigned long *flPtr2 = (unsigned long *)&flVal2;

					*flPtr2 = methodFrame->pop();
					*flPtr1 = methodFrame->pop();

					flVal1 -= flVal2;

					methodFrame->push(*flPtr1);
				}
				pc++;
				break;
			case 0x67:	// dsub
				{
					double dbVal1 = 0.0, dbVal2=0.0;
					unsigned long *dbPtr1 = (unsigned long *)&dbVal1;
					unsigned long *dbPtr2 = (unsigned long *)&dbVal2;

					dbPtr2[1] = methodFrame->pop();
					dbPtr2[0] = methodFrame->pop();
					dbPtr1[1] = methodFrame->pop();
					dbPtr1[0] = methodFrame->pop();

					dbVal1 -= dbVal2;

					methodFrame->push(dbPtr1[0]);
					methodFrame->push(dbPtr1[1]);
				}
				pc++;
				break;
			case 0x68:	// imul
				{
					signed long st1 = methodFrame->pop();
					signed long st2 = methodFrame->pop();
					methodFrame->push(st1*st2);
				}
				pc++;
				break;
			case 0x69:	// lmul	COME BACK !!!!
				{
					// For now, this will actually transform
					// LONGS into DOUBLES and multiplies them
					// This is DEFINITLY INCORRECT, so COME BACK !!!

					unsigned long val2lo = methodFrame->pop();
					unsigned long val2hi = methodFrame->pop();
					unsigned long val1lo = methodFrame->pop();
					unsigned long val1hi = methodFrame->pop();

					helps = 0;

					if((val2hi & 0x80000000L) != 0) {
						helps ^= 1;
						val2hi ^= 0xFFFFFFFFL;
						val2lo ^= 0xFFFFFFFFL;
						val2lo++;
						if(val2lo == 0L) val2hi++;
					}

					if((val1hi & 0x80000000L) != 0) {
						helps ^= 1;
						val1hi ^= 0xFFFFFFFFL;
						val1lo ^= 0xFFFFFFFFL;
						val1lo++;
						if(val1lo == 0L) val1hi++;
					}

					unsigned long hiPartLo = val1lo >> 16;
					unsigned long loPartLo = val1lo & 0x0000FFFFL;

					double dbVal1 = val1hi;
					dbVal1 *= 65536.0;
					dbVal1 += hiPartLo;
					dbVal1 *= 65536.0;
					dbVal1 += loPartLo;

					hiPartLo = val2lo >> 16;
					loPartLo = val2lo & 0x0000FFFFL;

					double dbVal2 = val2hi;
					dbVal2 *= 65536.0;
					dbVal2 += hiPartLo;
					dbVal2 *= 65536.0;
					dbVal2 += loPartLo;

					dbVal1 *= dbVal2;

					dbVal2 = dbVal1;
					dbVal2 /= 65536.0;
					dbVal2 /= 65536.0;
					val1hi = (unsigned long)dbVal2;
					dbVal2 = val1hi;
					dbVal2 *= 65536.0;
					dbVal2 *= 65536.0;
					dbVal1 -= dbVal2;
					val1lo = (unsigned long)dbVal1;

					if(helps) {
						val1lo ^= 0xFFFFFFFFL;
						val1hi ^= 0xFFFFFFFFL;
						val1lo++;
						if(val1lo == 0L) val1hi++;
					}

					methodFrame->push(val1hi);
					methodFrame->push(val1lo);
				}
				pc++;
				break;
			case 0x6A:	// fmul
				{
					float flVal1=0.0, flVal2=0.0;
					unsigned long *flPtr1 = (unsigned long *)&flVal1;
					unsigned long *flPtr2 = (unsigned long *)&flVal2;

					*flPtr2 = methodFrame->pop();
					*flPtr1 = methodFrame->pop();

					flVal1 *= flVal2;

					methodFrame->push(*flPtr1);
				}
				pc++;
				break;
			case 0x6B:	// dmul
				{
					double dbVal1 = 0.0, dbVal2=0.0;
					unsigned long *dbPtr1 = (unsigned long *)&dbVal1;
					unsigned long *dbPtr2 = (unsigned long *)&dbVal2;

					dbPtr2[1] = methodFrame->pop();
					dbPtr2[0] = methodFrame->pop();
					dbPtr1[1] = methodFrame->pop();
					dbPtr1[0] = methodFrame->pop();

					dbVal1 *= dbVal2;

					methodFrame->push(dbPtr1[0]);
					methodFrame->push(dbPtr1[1]);
				}
				pc++;
				break;
			case 0x6C:	//	idiv
				{
					signed long st1 = methodFrame->pop();
					signed long st2 = methodFrame->pop();
					if(st1 == 0L) {
						Java *exc = globalClassStack->loadClass("java/lang/ArithmeticException");
						if(exc) {
							exception = exc->instantiate();
							methodFrame->push(exception);
							exc->runMethod("<init>()V", methodFrame);
						}
					}
					else
						methodFrame->push(st2/st1);
				}
				pc++;
				break;
			case 0x6D:	// ldiv	COME BACK !!!!
				{
					// For now, this will actually transform
					// LONGS into DOUBLES and divides them
					// This is DEFINITLY INCORRECT, so COME BACK !!!

					unsigned long val2lo = methodFrame->pop();
					unsigned long val2hi = methodFrame->pop();
					unsigned long val1lo = methodFrame->pop();
					unsigned long val1hi = methodFrame->pop();

					helps = 0;

					if((val2hi & 0x80000000L) != 0) {
						helps ^= 1;
						val2hi ^= 0xFFFFFFFFL;
						val2lo ^= 0xFFFFFFFFL;
						val2lo++;
						if(val2lo == 0L) val2hi++;
					}

					if((val1hi & 0x80000000L) != 0) {
						helps ^= 1;
						val1hi ^= 0xFFFFFFFFL;
						val1lo ^= 0xFFFFFFFFL;
						val1lo++;
						if(val1lo == 0L) val1hi++;
					}

					unsigned long hiPartLo = val1lo >> 16;
					unsigned long loPartLo = val1lo & 0x0000FFFFL;

					double dbVal1 = val1hi;
					dbVal1 *= 65536.0;
					dbVal1 += hiPartLo;
					dbVal1 *= 65536.0;
					dbVal1 += loPartLo;

					hiPartLo = val2lo >> 16;
					loPartLo = val2lo & 0x0000FFFFL;

					double dbVal2 = val2hi;
					dbVal2 *= 65536.0;
					dbVal2 += hiPartLo;
					dbVal2 *= 65536.0;
					dbVal2 += loPartLo;

					if(dbVal2 == 0.0) {
						Java *exc = globalClassStack->loadClass("java/lang/ArithmeticException");
						if(exc) {
							exception = exc->instantiate();
							methodFrame->push(exception);
							exc->runMethod("<init>()V", methodFrame);
						}
					}
					else {
						dbVal1 /= dbVal2;

						dbVal2 = dbVal1;
						dbVal2 /= 65536.0;
						dbVal2 /= 65536.0;
						val1hi = (unsigned long)dbVal2;
						dbVal2 = val1hi;
						dbVal2 *= 65536.0;
						dbVal2 *= 65536.0;
						dbVal1 -= dbVal2;
						val1lo = (unsigned long)dbVal1;

						if(helps) {
							val1lo ^= 0xFFFFFFFFL;
							val1hi ^= 0xFFFFFFFFL;
							val1lo++;
							if(val1lo == 0L) val1hi++;
						}

						methodFrame->push(val1hi);
						methodFrame->push(val1lo);
					}
				}
				pc++;
				break;
			case 0x6E:	// fdiv
				{
					float flVal1=0.0, flVal2=0.0;
					unsigned long *flPtr1 = (unsigned long *)&flVal1;
					unsigned long *flPtr2 = (unsigned long *)&flVal2;

					*flPtr2 = methodFrame->pop();
					*flPtr1 = methodFrame->pop();

					if(flVal2 == 0.0) {
						Java *exc = globalClassStack->loadClass("java/lang/ArithmeticException");
						if(exc) {
							exception = exc->instantiate();
							methodFrame->push(exception);
							exc->runMethod("<init>()V", methodFrame);
						}
					}
					else {
						flVal1 /= flVal2;
						methodFrame->push(*flPtr1);
					}
				}
				pc++;
				break;
			case 0x6F:	// ddiv
				{
					double dbVal1 = 0.0, dbVal2=0.0;
					unsigned long *dbPtr1 = (unsigned long *)&dbVal1;
					unsigned long *dbPtr2 = (unsigned long *)&dbVal2;

					dbPtr2[1] = methodFrame->pop();
					dbPtr2[0] = methodFrame->pop();
					dbPtr1[1] = methodFrame->pop();
					dbPtr1[0] = methodFrame->pop();

					if(dbVal2 == 0.0) {
						Java *exc = globalClassStack->loadClass("java/lang/ArithmeticException");
						if(exc) {
							exception = exc->instantiate();
							methodFrame->push(exception);
							exc->runMethod("<init>()V", methodFrame);
						}
					}
					else {
						dbVal1 /= dbVal2;
						methodFrame->push(dbPtr1[0]);
						methodFrame->push(dbPtr1[1]);
					}
				}
				pc++;
				break;
			case 0x70:	// irem
				{
					signed long st1 = methodFrame->pop();
					signed long st2 = methodFrame->pop();
					if(st1 == 0L) {
						Java *exc = globalClassStack->loadClass("java/lang/ArithmeticException");
						if(exc) {
							exception = exc->instantiate();
							methodFrame->push(exception);
							exc->runMethod("<init>()V", methodFrame);
						}
					}
					else
						methodFrame->push(st2%st1);
				}
				pc++;
				break;
			case 0x71:	// lrem	COME BACK !!!!
				{
					// For now, this will actually transform
					// LONGS into DOUBLES and divides them
					// This is DEFINITLY INCORRECT, so COME BACK !!!

					unsigned long val2lo = methodFrame->pop();
					unsigned long val2hi = methodFrame->pop();
					unsigned long val1lo = methodFrame->pop();
					unsigned long val1hi = methodFrame->pop();

					helps = 0;

					if((val2hi & 0x80000000L) != 0) {
						helps ^= 1;
						val2hi ^= 0xFFFFFFFFL;
						val2lo ^= 0xFFFFFFFFL;
						val2lo++;
						if(val2lo == 0L) val2hi++;
					}

					if((val1hi & 0x80000000L) != 0) {
						helps ^= 1;
						val1hi ^= 0xFFFFFFFFL;
						val1lo ^= 0xFFFFFFFFL;
						val1lo++;
						if(val1lo == 0L) val1hi++;
					}

					unsigned long hiPartLo = val1lo >> 16;
					unsigned long loPartLo = val1lo & 0x0000FFFFL;

					double dbVal1 = val1hi;
					dbVal1 *= 65536.0;
					dbVal1 += hiPartLo;
					dbVal1 *= 65536.0;
					dbVal1 += loPartLo;

					hiPartLo = val2lo >> 16;
					loPartLo = val2lo & 0x0000FFFFL;

					double dbVal2 = val2hi;
					dbVal2 *= 65536.0;
					dbVal2 += hiPartLo;
					dbVal2 *= 65536.0;
					dbVal2 += loPartLo;

					if(dbVal2 == 0.0) {
						Java *exc = globalClassStack->loadClass("java/lang/ArithmeticException");
						if(exc) {
							exception = exc->instantiate();
							methodFrame->push(exception);
							exc->runMethod("<init>()V", methodFrame);
						}
					}
					else {
						dbVal1 = fmod(dbVal1, dbVal2);

						dbVal2 = dbVal1;
						dbVal2 /= 65536.0;
						dbVal2 /= 65536.0;
						val1hi = (unsigned long)dbVal2;
						dbVal2 = val1hi;
						dbVal2 *= 65536.0;
						dbVal2 *= 65536.0;
						dbVal1 -= dbVal2;
						val1lo = (unsigned long)dbVal1;

						if(helps) {
							val1lo ^= 0xFFFFFFFFL;
							val1hi ^= 0xFFFFFFFFL;
							val1lo++;
							if(val1lo == 0L) val1hi++;
						}

						methodFrame->push(val1hi);
						methodFrame->push(val1lo);
					}
				}
				pc++;
				break;
			case 0x72:	// frem
				{
					float flVal1=0.0, flVal2=0.0;
					unsigned long *flPtr1 = (unsigned long *)&flVal1;
					unsigned long *flPtr2 = (unsigned long *)&flVal2;

					*flPtr2 = methodFrame->pop();
					*flPtr1 = methodFrame->pop();

					if(flVal2 == 0.0) {
						Java *exc = globalClassStack->loadClass("java/lang/ArithmeticException");
						if(exc) {
							exception = exc->instantiate();
							methodFrame->push(exception);
							exc->runMethod("<init>()V", methodFrame);
						}
					}
					else {
						flVal1 = fmod(flVal1, flVal2);
						methodFrame->push(*flPtr1);
					}
				}
				pc++;
				break;
			case 0x73:	// drem
				{
					double dbVal1 = 0.0, dbVal2=0.0;
					unsigned long *dbPtr1 = (unsigned long *)&dbVal1;
					unsigned long *dbPtr2 = (unsigned long *)&dbVal2;

					dbPtr2[1] = methodFrame->pop();
					dbPtr2[0] = methodFrame->pop();
					dbPtr1[1] = methodFrame->pop();
					dbPtr1[0] = methodFrame->pop();

					if(dbVal2 == 0.0) {
						Java *exc = globalClassStack->loadClass("java/lang/ArithmeticException");
						if(exc) {
							exception = exc->instantiate();
							methodFrame->push(exception);
							exc->runMethod("<init>()V", methodFrame);
						}
					}
					else {
						dbVal1 = fmod(dbVal1, dbVal2);

						methodFrame->push(dbPtr1[0]);
						methodFrame->push(dbPtr1[1]);
					}
				}
				pc++;
				break;
			case 0x74:	// ineg
				methodFrame->push(-((signed long)methodFrame->pop()));
				pc++;
				break;
			case 0x75:	// lneg
				{
					unsigned long vallo = methodFrame->pop();
					unsigned long valhi = methodFrame->pop();

					vallo ^= 0xFFFFFFFFL;
					valhi ^= 0xFFFFFFFFL;
					vallo++;
					if(vallo==0L) valhi++;

					methodFrame->push(valhi);
					methodFrame->push(vallo);
				}
				pc++;
				break;
			case 0x76:	// fneg
				{
					float flVal=0.0;
					unsigned long *flPtr = (unsigned long *)&flVal;

					*flPtr = methodFrame->pop();

					flVal = -flVal;

					methodFrame->push(*flPtr);
				}
				pc++;
				break;
			case 0x77:	// dneg
				{
					double dbVal=0.0;
					unsigned long *dbPtr = (unsigned long *)&dbVal;

					dbPtr[1] = methodFrame->pop();
					dbPtr[0] = methodFrame->pop();

					dbVal = -dbVal;

					methodFrame->push(dbPtr[0]);
					methodFrame->push(dbPtr[1]);
				}
				pc++;
				break;
			case 0x78:	// ishl
				{
					unsigned long shift = methodFrame->pop() & 0x1FL;
					unsigned long value = methodFrame->pop();

					methodFrame->push(value << shift);
				}
				pc++;
				break;
			case 0x79:	// lshl
				{
					unsigned long shift = methodFrame->pop() & 0x3FL;
					unsigned long vallo = methodFrame->pop();
					unsigned long valhi = methodFrame->pop();

					for(unsigned long shifter=0; shifter < shift; shifter++) {
						valhi <<=1L;
						if((vallo & 0x80000000L) != 0L) valhi++;
						vallo <<=1L;
					}

					methodFrame->push(valhi);
					methodFrame->push(vallo);
				}
				pc++;
				break;
			case 0x7A:	// ishr
				{
					unsigned long shift = methodFrame->pop() & 0x1FL;
					unsigned long value = methodFrame->pop();

					if(value & 0x80000000L) {
						for(helpl = 0L; helpl<shift; helpl++) {
							value >>=1;
							value |= 0x80000000L;
						}
						methodFrame->push(value);
					}
					else
						methodFrame->push(value >> shift);
				}
				pc++;
				break;
			case 0x7B:	// lshr
				{
					unsigned long shift = methodFrame->pop() & 0x3FL;
					unsigned long vallo = methodFrame->pop();
					unsigned long valhi = methodFrame->pop();

					for(unsigned long shifter=0; shifter < shift; shifter++) {
						vallo >>= 1L;
						if((valhi & 0x1L) != 0) vallo |= 0x80000000L;
						valhi >>= 1L;
						if((valhi & 0x40000000L) != 0) valhi |= 0x80000000L;
					}

					methodFrame->push(valhi);
					methodFrame->push(vallo);
				}
				pc++;
				break;
			case 0x7C:	// iushr
				{
					unsigned long shift = methodFrame->pop() & 0x1FL;
					unsigned long value = methodFrame->pop();

					methodFrame->push(value >> shift);
				}
				pc++;
				break;
			case 0x7D:	// lushr
				{
					unsigned long shift = methodFrame->pop() & 0x3FL;
					unsigned long vallo = methodFrame->pop();
					unsigned long valhi = methodFrame->pop();

					for(unsigned long shifter=0; shifter < shift; shifter++) {
						vallo >>= 1L;
						if((valhi & 0x1L) != 0) vallo |= 0x80000000L;
						valhi >>= 1L;
					}

					methodFrame->push(valhi);
					methodFrame->push(vallo);
				}
				pc++;
				break;
			case 0x7E:	// iand
				{
					unsigned long st1 = methodFrame->pop();
					unsigned long st2 = methodFrame->pop();
					methodFrame->push(st1 & st2);
				}
				pc++;
				break;
			case 0x7F:	// land
				{
					unsigned long st1 = methodFrame->pop();
					unsigned long st2 = methodFrame->pop();
					unsigned long st3 = methodFrame->pop();
					unsigned long st4 = methodFrame->pop();
					methodFrame->push(st4 & st2);
					methodFrame->push(st3 & st1);
				}
				pc++;
				break;
			case 0x80:	// ior
				{
					unsigned long st1 = methodFrame->pop();
					unsigned long st2 = methodFrame->pop();
					methodFrame->push(st1 | st2);
				}
				pc++;
				break;
			case 0x81:	// lor
				{
					unsigned long st1 = methodFrame->pop();
					unsigned long st2 = methodFrame->pop();
					unsigned long st3 = methodFrame->pop();
					unsigned long st4 = methodFrame->pop();
					methodFrame->push(st4 | st2);
					methodFrame->push(st3 | st1);
				}
				pc++;
				break;
			case 0x82:	// ixor
				{
					unsigned long st1 = methodFrame->pop();
					unsigned long st2 = methodFrame->pop();
					methodFrame->push(st1 ^ st2);
				}
				pc++;
				break;
			case 0x83:	// lxor
				{
					unsigned long st1 = methodFrame->pop();
					unsigned long st2 = methodFrame->pop();
					unsigned long st3 = methodFrame->pop();
					unsigned long st4 = methodFrame->pop();
					methodFrame->push(st4 ^ st2);
					methodFrame->push(st3 ^ st1);
				}
				pc++;
				break;
			case 0x84:	// iinc
				{
					signed long increment;
					unsigned short index;
					if(wide) {
						index     = (((unsigned short)code[pc+1])<<8) + ((unsigned short)code[pc+2]);
						increment = ((signed short)(((unsigned short)code[pc+3])<<8) + ((unsigned short)code[pc+4]));
					}
					else {
						index     = ((unsigned short)code[pc+1]);
						increment = ((signed char)code[pc+2]);
					}

					methodFrame->set(index, methodFrame->get(index) + increment);
				}
				pc+=3+(wide?2:0);
				break;
			case 0x85:	// i2l
				helpl = methodFrame->pop();
				if(helpl & 0x80000000L)
					methodFrame->push(0xFFFFFFFFL);
				else
					methodFrame->push(0L);
				methodFrame->push(helpl);
				pc++;
				break;
			case 0x86:	// i2f
				{
					float flVal=0.0;
					unsigned long *flPtr = (unsigned long *)&flVal;

					helpl = methodFrame->pop();
					flVal = (signed long)helpl;

					methodFrame->push(*flPtr);
				}
				pc++;
				break;
			case 0x87:	// i2d
				{
					double dbVal=0.0;
					unsigned long *dbPtr = (unsigned long *)&dbVal;

					helpl = methodFrame->pop();
					dbVal = (signed long)helpl;

					methodFrame->push(dbPtr[0]);
					methodFrame->push(dbPtr[1]);
				}
				pc++;
				break;
			case 0x88:	// l2i
				helpl = methodFrame->pop();
				methodFrame->pop();
				methodFrame->push(helpl);
				pc++;
				break;
			case 0x89:	// l2f
				{
					unsigned long vallo = methodFrame->pop();
					unsigned long valhi = methodFrame->pop();
					helps = 0;

					// Turn into positive number first
					if((valhi & 0x80000000L) != 0L) {
						helps = 1;
						vallo ^= 0xFFFFFFFFL;
						valhi ^= 0xFFFFFFFFL;
						vallo++;
						if(vallo == 0L) valhi++;
					}

					float flVal = valhi;
					unsigned long *flPtr = (unsigned long *)&flVal;
					flVal *= 65536.0;
					flVal *= 65536.0;
					flVal += vallo;
					if(helps) flVal *= -1.0;
					methodFrame->push(*flPtr);
				}
				pc++;
				break;
			case 0x8A:	// l2d
				{
					unsigned long vallo = methodFrame->pop();
					unsigned long valhi = methodFrame->pop();
					helps = 0;

					// Turn into positive number first
					if((valhi & 0x80000000L) != 0L) {
						helps = 1;
						vallo ^= 0xFFFFFFFFL;
						valhi ^= 0xFFFFFFFFL;
						vallo++;
						if(vallo == 0L) valhi++;
					}

					double dbVal = valhi;
					unsigned long *dbPtr = (unsigned long *)&dbVal;
					dbVal *= 65536.0;
					dbVal *= 65536.0;
					dbVal += vallo;
					if(helps) dbVal *= -1.0;
					methodFrame->push(dbPtr[0]);
					methodFrame->push(dbPtr[1]);
				}
				pc++;
				break;
			case 0x8B:	//	f2i
				{
					float flVal=0.0;
					unsigned long *flPtr = (unsigned long *)&flVal;

					*flPtr = methodFrame->pop();
					helpl = (unsigned long)((signed long)flVal);

					methodFrame->push(helpl);
				}
				pc++;
				break;
			case 0x8C:	// f2l
				{
					float flVal = 0.0;
					unsigned long *flPtr = (unsigned long *)&flVal;

					*flPtr = methodFrame->pop();

					unsigned long valhi;
					unsigned long vallo;
					helps = 0;
					if(flVal < 0.0) {
						helps = 1;
						flVal = -flVal;
					}

					float hlVal = flVal / 65536.0;
					hlVal /= 65536.0;

					valhi = (unsigned long)hlVal;
					hlVal = valhi;
					hlVal *= 65536.0;
					hlVal *= 65536.0;
					flVal -= hlVal;
					vallo = (unsigned long)flVal;

					if(helps) {
						vallo ^= 0xFFFFFFFFL;
						valhi ^= 0xFFFFFFFFL;
						vallo++;
						if(vallo == 0L) valhi++;
					}

					methodFrame->push(valhi);
					methodFrame->push(vallo);
				}
				pc++;
				break;
			case 0x8D:	// f2d
				{
					float  flVal=0.0;
					double dbVal=0.0;
					unsigned long *dbPtr = (unsigned long *)&dbVal;
					unsigned long *flPtr = (unsigned long *)&flVal;

					*flPtr = methodFrame->pop();

					dbVal = flVal;

					methodFrame->push(dbPtr[0]);
					methodFrame->push(dbPtr[1]);
				}
				pc++;
				break;
			case 0x8E:	// d2i
				{
					double dbVal=0.0;
					unsigned long *dbPtr = (unsigned long *)&dbVal;

					dbPtr[1] = methodFrame->pop();
					dbPtr[0] = methodFrame->pop();
					helpl = (unsigned long)((signed long)dbVal);

					methodFrame->push(helpl);
				}
				pc++;
				break;
			case 0x8F:	// d2l
				{
					double dbVal = 0.0;
					unsigned long *dbPtr = (unsigned long *)&dbVal;

					dbPtr[1] = methodFrame->pop();
					dbPtr[0] = methodFrame->pop();

					unsigned long valhi;
					unsigned long vallo;
					helps = 0;
					if(dbVal < 0.0) {
						helps = 1;
						dbVal = -dbVal;
					}

					double hlVal = dbVal / 65536.0;
					hlVal /= 65536.0;

					valhi = (unsigned long)hlVal;
					hlVal = valhi;
					hlVal *= 65536.0;
					hlVal *= 65536.0;
					dbVal -= hlVal;
					vallo = (unsigned long)dbVal;

					if(helps) {
						vallo ^= 0xFFFFFFFFL;
						valhi ^= 0xFFFFFFFFL;
						vallo++;
						if(vallo == 0L) valhi++;
					}

					methodFrame->push(valhi);
					methodFrame->push(vallo);
				}
				pc++;
				break;
			case 0x90:	// d2f
				{
					float  flVal=0.0;
					double dbVal=0.0;
					unsigned long *dbPtr = (unsigned long *)&dbVal;
					unsigned long *flPtr = (unsigned long *)&flVal;

					dbPtr[1] = methodFrame->pop();
					dbPtr[0] = methodFrame->pop();

					flVal = dbVal;

					methodFrame->push(*flPtr);
				}
				pc++;
				break;
			case 0x91:	// i2b
				helpl = methodFrame->pop();
				helpl = (signed long)((signed char)(helpl & 0xFFL));
				methodFrame->push(helpl);
				pc++;
				break;
			case 0x92:	// i2c
				methodFrame->push(methodFrame->pop() & 0x0000FFFFL);
				pc++;
				break;
			case 0x93:	// i2s
				helpl = methodFrame->pop() & 0x0000FFFFL;
				helpl = (signed long)((signed short)helpl);
				methodFrame->push(helpl);
				pc++;
				break;
			case 0x94:	// lcmp
				{
					unsigned long st1 = methodFrame->pop();
					signed long   st2 = methodFrame->pop();
					unsigned long st3 = methodFrame->pop();
					signed long   st4 = methodFrame->pop();

					if(st2 == st4) {
						if(st1 == st3) {
							methodFrame->push(0L);
						}
						else if(st1 < st3) {
							methodFrame->push(1L);
						}
						else {
							methodFrame->push((unsigned long)-1L);
						}
					}
					else if(st2 < st4) {
						methodFrame->push(1L);
					}
					else {
						methodFrame->push((unsigned long)-1L);
					}
				}
				pc++;
				break;
			case 0x95:	// fcmpl
				{
					float flVal1=0.0, flVal2=0.0;
					unsigned long *flPtr1 = (unsigned long *)&flVal1;
					unsigned long *flPtr2 = (unsigned long *)&flVal2;

					*flPtr2 = methodFrame->pop();
					*flPtr1 = methodFrame->pop();

					if(flVal1 > flVal2)
						methodFrame->push(1L);
					else if(flVal1 == flVal2)
						methodFrame->push(0L);
					else
						methodFrame->push((unsigned long)-1L);
				}
				pc++;
				break;
			case 0x96:	// fcmpg
				{
					float flVal1=0.0, flVal2=0.0;
					unsigned long *flPtr1 = (unsigned long *)&flVal1;
					unsigned long *flPtr2 = (unsigned long *)&flVal2;

					*flPtr2 = methodFrame->pop();
					*flPtr1 = methodFrame->pop();

					if(flVal1 > flVal2)
						methodFrame->push(1L);
					else if(flVal1 == flVal2)
						methodFrame->push(0L);
					else
						methodFrame->push((unsigned long)-1L);
				}
				pc++;
				break;
			case 0x97:	// dcmpl
				{
					double dbVal1 = 0.0, dbVal2=0.0;
					unsigned long *dbPtr1 = (unsigned long *)&dbVal1;
					unsigned long *dbPtr2 = (unsigned long *)&dbVal2;

					dbPtr2[1] = methodFrame->pop();
					dbPtr2[0] = methodFrame->pop();
					dbPtr1[1] = methodFrame->pop();
					dbPtr1[0] = methodFrame->pop();

					if(dbVal1 > dbVal2)
						methodFrame->push(1L);
					else if(dbVal1 == dbVal2)
						methodFrame->push(0L);
					else
						methodFrame->push((unsigned long)-1L);
				}
				pc++;
				break;
			case 0x98:	// dcmpg
				{
					double dbVal1 = 0.0, dbVal2=0.0;
					unsigned long *dbPtr1 = (unsigned long *)&dbVal1;
					unsigned long *dbPtr2 = (unsigned long *)&dbVal2;

					dbPtr2[1] = methodFrame->pop();
					dbPtr2[0] = methodFrame->pop();
					dbPtr1[1] = methodFrame->pop();
					dbPtr1[0] = methodFrame->pop();

					if(dbVal1 > dbVal2)
						methodFrame->push(1L);
					else if(dbVal1 == dbVal2)
						methodFrame->push(0L);
					else
						methodFrame->push((unsigned long)-1L);
				}
				pc++;
				break;
			case 0x99:	// ifeq
				helps = (((unsigned short)code[pc+1])<<8) + ((unsigned short)code[pc+2]);
				helpl = methodFrame->pop();

				if(helpl == 0L)
					pc += ((signed short)helps);
				else
					pc += 3L;
				break;
			case 0x9A:	// ifne
				helps = (((unsigned short)code[pc+1])<<8) + ((unsigned short)code[pc+2]);
				helpl = methodFrame->pop();

				if(helpl != 0L)
					pc += ((signed short)helps);
				else
					pc += 3L;
				break;
			case 0x9B:	// iflt
				helps = (((unsigned short)code[pc+1])<<8) + ((unsigned short)code[pc+2]);
				helpl = methodFrame->pop();

				if(((signed long)helpl) < 0L)
					pc += ((signed short)helps);
				else
					pc += 3L;
				break;
			case 0x9C:	// ifge
				helps = (((unsigned short)code[pc+1])<<8) + ((unsigned short)code[pc+2]);
				helpl = methodFrame->pop();

				if(((signed long)helpl) >= 0L)
					pc += ((signed short)helps);
				else
					pc += 3L;
				break;
			case 0x9D:	// ifgt
				helps = (((unsigned short)code[pc+1])<<8) + ((unsigned short)code[pc+2]);
				helpl = methodFrame->pop();

				if(((signed long)helpl) > 0L)
					pc += ((signed short)helps);
				else
					pc += 3L;
				break;
			case 0x9E:	// ifle
				helps = (((unsigned short)code[pc+1])<<8) + ((unsigned short)code[pc+2]);
				helpl = methodFrame->pop();

				if(((signed long)helpl) <= 0L)
					pc += ((signed short)helps);
				else
					pc += 3L;
				break;
			case 0x9F:	// if_icmpeq
			case 0xA5:	// if_acmpeq
				helps = (((unsigned short)code[pc+1])<<8) + ((unsigned short)code[pc+2]);
				{
					signed long val2 = methodFrame->pop();
					signed long val1 = methodFrame->pop();

					if(val1 == val2)
						pc += ((signed short)helps);
					else
						pc += 3L;
				}
				break;
			case 0xA0:	// if_icmpne
			case 0xA6:	// if_acmpne
				helps = (((unsigned short)code[pc+1])<<8) + ((unsigned short)code[pc+2]);
				{
					signed long val2 = methodFrame->pop();
					signed long val1 = methodFrame->pop();

					if(val1 != val2)
						pc += ((signed short)helps);
					else
						pc += 3L;
				}
				break;
			case 0xA1:	// if_icmplt
				helps = (((unsigned short)code[pc+1])<<8) + ((unsigned short)code[pc+2]);
				{
					signed long val2 = methodFrame->pop();
					signed long val1 = methodFrame->pop();

					if(val1 < val2)
						pc += ((signed short)helps);
					else
						pc += 3L;
				}
				break;
			case 0xA2:	// if_icmpge
				helps = (((unsigned short)code[pc+1])<<8) + ((unsigned short)code[pc+2]);
				{
					signed long val2 = methodFrame->pop();
					signed long val1 = methodFrame->pop();

					if(val1 >= val2)
						pc += ((signed short)helps);
					else
						pc += 3L;
				}
				break;
			case 0xA3:	// if_icmpgt
				helps = (((unsigned short)code[pc+1])<<8) + ((unsigned short)code[pc+2]);
				{
					signed long val2 = methodFrame->pop();
					signed long val1 = methodFrame->pop();

					if(val1 > val2)
						pc += ((signed short)helps);
					else
						pc += 3L;
				}
				break;
			case 0xA4:	// if_icmple
				helps = (((unsigned short)code[pc+1])<<8) + ((unsigned short)code[pc+2]);
				{
					signed long val2 = methodFrame->pop();
					signed long val1 = methodFrame->pop();

					if(val1 <= val2)
						pc += ((signed short)helps);
					else
						pc += 3L;
				}
				break;
			case 0xA7:	// goto
				helps = (((unsigned short)code[pc+1])<<8) + ((unsigned short)code[pc+2]);
				pc += ((signed short)helps);
				break;
			case 0xA8:	// jsr
				helps = (((unsigned short)code[pc+1])<<8) + ((unsigned short)code[pc+2]);
				methodFrame->push(pc + 3L);
				pc += ((signed short)helps);
				break;
			case 0xA9:	// ret
				helps = ((unsigned short)code[pc+1]);
				pc = methodFrame->get(helps);
				break;
			case 0xAA:	// tableswitch
				{
					signed long index = methodFrame->pop();
					unsigned long pos = ((pc) & 0xFFFFFFFCL) + 4L;
					signed long def = (((unsigned long)code[pos  ])<<24) + (((unsigned long)code[pos+1])<<16) + (((unsigned long)code[pos+ 2])<<8) + ((unsigned long)code[pos+ 3]);
					signed long low = (((unsigned long)code[pos+4])<<24) + (((unsigned long)code[pos+5])<<16) + (((unsigned long)code[pos+ 6])<<8) + ((unsigned long)code[pos+ 7]);
					signed long high= (((unsigned long)code[pos+8])<<24) + (((unsigned long)code[pos+9])<<16) + (((unsigned long)code[pos+10])<<8) + ((unsigned long)code[pos+11]);

					if((index >= low) && (index <= high)) {
						pos+=12L;
						pos+=4L * (index - low);
						signed long offset = (((unsigned long)code[pos])<<24) + (((unsigned long)code[pos+1])<<16) + (((unsigned long)code[pos+2])<<8) + ((unsigned long)code[pos+3]);
						pc += offset;
					}
					else
						pc += def;
				}
				break;
			case 0xAB:	// lookupswitch
				{
					signed long key = methodFrame->pop();
					unsigned long pos = ((pc) & 0xFFFFFFFCL) + 4L;
					signed long def   = (((unsigned long)code[pos  ])<<24) + (((unsigned long)code[pos+1])<<16) + (((unsigned long)code[pos+2])<<8) + ((unsigned long)code[pos+3]);
					unsigned long pairs=(((unsigned long)code[pos+4])<<24) + (((unsigned long)code[pos+5])<<16) + (((unsigned long)code[pos+6])<<8) + ((unsigned long)code[pos+7]);
					signed long match = 0L;
					signed long offset = 0L;
					do {
						pos += 8L;
						match = (((unsigned long)code[pos  ])<<24) + (((unsigned long)code[pos+1])<<16) + (((unsigned long)code[pos+2])<<8) + ((unsigned long)code[pos+3]);
						offset= (((unsigned long)code[pos+4])<<24) + (((unsigned long)code[pos+5])<<16) + (((unsigned long)code[pos+6])<<8) + ((unsigned long)code[pos+7]);
						pairs--;
					}
					while((pairs > 0L) && (match < key));

					if(match == key)
						pc += offset;
					else
						pc +=def;
				}
				break;
			case 0xAC:	// ireturn
			case 0xAE:	// freturn
			case 0xB0:	// areturn
				{
					stop = 1;
					Frame *callerFrame = methodFrame->getParent();
					if(callerFrame) {
						callerFrame->push(methodFrame->pop());
					}
				}
				break;
			case 0xAD:	// lreturn
			case 0xAF:	// dreturn
				{
					stop = 1;
					Frame *callerFrame = methodFrame->getParent();
					if(callerFrame) {
						callerFrame->push(methodFrame->peek(1));
						callerFrame->push(methodFrame->pop());
					}
				}
				break;
			case 0xB1:	// return
				stop = 1;
				break;
			case 0xB2:	// getstatic
				helps = (((unsigned short)code[pc+1])<<8) + ((unsigned short)code[pc+2]);
				if(constPool[helps]->isFieldRef()) {
					unsigned short classRef = constPool[helps]->getWord();
					unsigned short nameType = constPool[helps]->getWord2();
					unsigned short className= constPool[classRef]->getWord();
					unsigned short fieldName= constPool[nameType]->getWord();
					unsigned short fieldType= constPool[nameType]->getWord2();
					char *fieldTypeS = constPool[fieldType]->getCString();


					Java *theClass = globalClassStack->loadClass(constPool[className]->getCString());

					if(theClass) {
						ObjectField *objField = theClass->getStaticField(constPool[fieldName]->getCString(), NULL);
						if(objField) {
							if((fieldTypeS[0] == 'D') || (fieldTypeS[0] == 'J')) {
								// Field is 64 Bit
								unsigned char *qwd = objField->getQWord();

								methodFrame->push((((unsigned long)qwd[0])<<24) + (((unsigned long)qwd[1])<<16) + (((unsigned long)qwd[2])<<8) + ((unsigned long)qwd[3]));
								methodFrame->push((((unsigned long)qwd[4])<<24) + (((unsigned long)qwd[5])<<16) + (((unsigned long)qwd[6])<<8) + ((unsigned long)qwd[7]));
							}
							else {
								// Field is 32 Bit
								methodFrame->push(objField->getLong());
							}
						}
					}
				}
				pc+=3L;
				break;
			case 0xB3:	// putstatic
				helps = (((unsigned short)code[pc+1])<<8) + ((unsigned short)code[pc+2]);
				if(constPool[helps]->isFieldRef()) {
					unsigned short classRef = constPool[helps]->getWord();
					unsigned short nameType = constPool[helps]->getWord2();
					unsigned short className= constPool[classRef]->getWord();
					unsigned short fieldName= constPool[nameType]->getWord();
					unsigned short fieldType= constPool[nameType]->getWord2();
					char *fieldTypeS = constPool[fieldType]->getCString();


					Java *theClass = globalClassStack->loadClass(constPool[className]->getCString());

					if(theClass) {
						ObjectField *objField = theClass->getStaticField(constPool[fieldName]->getCString(), NULL);
						if(objField) {
							if((fieldTypeS[0] == 'D') || (fieldTypeS[0] == 'J')) {
								// Field is 64 Bit
								unsigned char *qwd = objField->getQWord();
								if(!qwd) qwd = new unsigned char[8];
								helpl = methodFrame->pop();
								qwd[4] = (helpl >> 24) & 0xFFL;
								qwd[5] = (helpl >> 16) & 0xFFL;
								qwd[6] = (helpl >> 8)  & 0xFFL;
								qwd[7] = (helpl & 0xFFL);
								helpl = methodFrame->pop();
								qwd[0] = (helpl >> 24) & 0xFFL;
								qwd[1] = (helpl >> 16) & 0xFFL;
								qwd[2] = (helpl >> 8)  & 0xFFL;
								qwd[3] = (helpl & 0xFFL);
								objField->setQWord(qwd);
							}
							else {
								// Field is 32 Bit
								objField->setLong(methodFrame->pop());
							}
						}
					}
				}
				pc+=3L;
				break;
			case 0xB4:	// getfield
				{
					helps = (((unsigned short)code[pc+1])<<8) + ((unsigned short)code[pc+2]);
					helpl = methodFrame->pop();
					if(constPool[helps]->isFieldRef()) {
						helps = constPool[helps]->getWord2();
						if(constPool[helps]->isNameAndType()) {
							unsigned short typeInfo = constPool[helps]->getWord2();
							helps = constPool[helps]->getWord();
							if(constPool[helps]->isUtf8()) {
								ObjectInfo *objInf = globalObjectStack->getObjectInfo(helpl);
								if(objInf) {
									ObjectField *field = objInf->getField(globalStringRepository->addString(constPool[helps]->getCString()));
									if(field) {
										char *fieldType = constPool[typeInfo]->getCString();
										if((fieldType[0] == 'D') || (fieldType[0] == 'J')) {
											// 64 Bit Value
											unsigned char *qwd = field->getQWord();
											methodFrame->push((((unsigned long)qwd[0])<<24) + (((unsigned long)qwd[1])<<16) + (((unsigned long)qwd[2])<<8) + ((unsigned long)qwd[3]));
											methodFrame->push((((unsigned long)qwd[4])<<24) + (((unsigned long)qwd[5])<<16) + (((unsigned long)qwd[6])<<8) + ((unsigned long)qwd[7]));
										}
										else {
											// 32 Bit Value
											methodFrame->push(field->getLong());
										}
									}
								}
							}
						}
					}
				}
				pc+=3L;
				break;
			case 0xB5:	// putfield
				{
					helps = (((unsigned short)code[pc+1])<<8) + ((unsigned short)code[pc+2]);
					if(constPool[helps]->isFieldRef()) {
						helps = constPool[helps]->getWord2();
						if(constPool[helps]->isNameAndType()) {
							unsigned short typeInfo = constPool[helps]->getWord2();
							helps = constPool[helps]->getWord();
							if(constPool[helps]->isUtf8()) {
								char typec = constPool[typeInfo]->getCString()[0];
								unsigned long valHi = 0L;
								unsigned long valLo = 0L;
								if((typec == 'D') || (typec == 'J')) valLo = methodFrame->pop();
								valHi = methodFrame->pop();
								helpl = methodFrame->pop();

								ObjectInfo *objInf = globalObjectStack->getObjectInfo(helpl);
								if(objInf) {
									ObjectField *field = objInf->getField(globalStringRepository->addString(constPool[helps]->getCString()));
									if(field) {
//										char *fieldType = constPool[typeInfo]->getCString();
										if((typec == 'D') || (typec == 'J')) {
											// 64 Bit Value
											unsigned char *qwd = field->getQWord();
											if(!qwd) qwd = new unsigned char[8];
											qwd[4] = (valLo>>24) & 0xFFL;
											qwd[5] = (valLo>>16) & 0xFFL;
											qwd[6] = (valLo>>8)  & 0xFFL;
											qwd[7] = (valLo & 0xFFL);
											helpl = methodFrame->pop();
											qwd[0] = (valHi>>24) & 0xFFL;
											qwd[1] = (valHi>>16) & 0xFFL;
											qwd[2] = (valHi>>8)  & 0xFFL;
											qwd[3] = (valHi & 0xFFL);
											field->setQWord(qwd);
										}
										else {
											// 32 Bit Value
											field->setLong(valHi);
										}
									}
								}
							}
						}
					}
				}
				pc+=3L;
				break;
			case 0xB6:	// invokevirtual
				helps = (((unsigned short)code[pc+1])<<8) + ((unsigned short)code[pc+2]);

				if(constPool[helps]->isMethodRef()) {
					unsigned short nameType = constPool[helps]->getWord2();
					unsigned short methName = constPool[nameType]->getWord();
					unsigned short methType = constPool[nameType]->getWord2();
					char *fullMethodName;

					fullMethodName = new char[strlen(constPool[methName]->getCString()) + strlen(constPool[methType]->getCString()) + 1];
					strcpy(fullMethodName, constPool[methName]->getCString());
					strcat(fullMethodName, constPool[methType]->getCString());
#ifdef JDEBUG2
					if(debug) {
						Forbid();
						printf("INVOKEVIRTUAL (B6) %s\n", fullMethodName);
						Permit();
					}
#endif

					// First, find how many Parameters to find hashRef!

					int params = 0;
					char *methTypeS = constPool[methType]->getCString();
					while(*methTypeS && (*methTypeS != ')')) {
						switch(*methTypeS) {
							case 'B':
							case 'C':
							case 'F':
							case 'I':
							case 'S':
							case 'Z':
								params++;
								break;
							case 'D':
							case 'J':
								params+=2;
								break;
							case 'L':
								params++;
								while(*methTypeS && (*methTypeS != ';')) methTypeS++;
								break;
							case '[':
								params++;
								while(*methTypeS == '[') methTypeS++;
								switch(*methTypeS) {
									case 'L':
										while(*methTypeS && (*methTypeS != ';')) methTypeS++;
										break;
								}
								break;
						}
						if(*methTypeS) methTypeS++;
					}

					ObjectInfo *objInf = globalObjectStack->getObjectInfo(methodFrame->peek(params));
					if(objInf) {
						Java *classHandler = objInf->getClassHandler();
						if(classHandler) {
							exception = classHandler->runMethod(fullMethodName, methodFrame);
						}
						else {
							Java *exc = globalClassStack->loadClass("java/lang/NullPointerException");
							if(exc) {
								exception = exc->instantiate();
								methodFrame->push(exception);
								exc->runMethod("<init>()V", methodFrame);
							}
						}
					}
					else {
						Java *exc = globalClassStack->loadClass("java/lang/NullPointerException");
						if(exc) {
							exception = exc->instantiate();
							methodFrame->push(exception);
							exc->runMethod("<init>()V", methodFrame);
						}
					}

					delete[] fullMethodName;
				}
				else {
					Java *exc = globalClassStack->loadClass("java/lang/NullPointerException");
					if(exc) {
						exception = exc->instantiate();
						methodFrame->push(exception);
						exc->runMethod("<init>()V", methodFrame);
					}
				}

				pc+=3L;
				break;
			case 0xB7:	// invokespecial
				helps = (((unsigned short)code[pc+1])<<8) + ((unsigned short)code[pc+2]);

				if(constPool[helps]->isMethodRef()) {
					unsigned short clsName	= constPool[helps]->getWord();
					unsigned short nameType = constPool[helps]->getWord2();
					unsigned short methName = constPool[nameType]->getWord();
					unsigned short methType = constPool[nameType]->getWord2();
					if(constPool[clsName]->isClass()) clsName = constPool[clsName]->getWord();
					char *fullMethodName;

					fullMethodName = new char[strlen(constPool[methName]->getCString()) + strlen(constPool[methType]->getCString()) + 1];
					strcpy(fullMethodName, constPool[methName]->getCString());
					strcat(fullMethodName, constPool[methType]->getCString());

					// First, find how many Parameters to find hashRef!

					int params = 0;
					char *methTypeS = constPool[methType]->getCString();
					while(*methTypeS && (*methTypeS != ')')) {
						switch(*methTypeS) {
							case 'B':
							case 'C':
							case 'F':
							case 'I':
							case 'S':
							case 'Z':
								params++;
								break;
							case 'D':
							case 'J':
								params+=2;
								break;
							case 'L':
								params++;
								while(*methTypeS && (*methTypeS != ';')) methTypeS++;
								break;
							case '[':
								params++;
								while(*methTypeS == '[') methTypeS++;
								switch(*methTypeS) {
									case 'L':
										while(*methTypeS && (*methTypeS != ';')) methTypeS++;
										break;
								}
								break;
						}
						if(*methTypeS) methTypeS++;
					}

					ObjectInfo *objInf = globalObjectStack->getObjectInfo(methodFrame->peek(params));
					if(objInf) {
						if(parent->isSuper() && (fullMethodName[0] != '<') && parent->isSuperClass(constPool[clsName]->getCString())) {
							// Special
#ifdef JDEBUG
	if(debug) {
		Forbid();
		printf("USING SUPERCLASS !!!\n");
		Permit();
	}
#endif
							Java *clObj = globalClassStack->loadClass(parent->getSuperClass());
							if(clObj) {
								exception = clObj->runMethod(fullMethodName, methodFrame);
							}
							else {
								// COME BACK !!!! Throw Exception !!!!
							}
						}
						else {
							// Like "Static" call
							Java *clObj = globalClassStack->loadClass(constPool[clsName]->getCString());
							if(clObj) {
								exception = clObj->runMethod(fullMethodName, methodFrame);
							}
							else {
								// COME BACK !!!! Throw Exception !!!!
							}
						}


/*						Java *classHandler = objInf->getClassHandler();
						if(classHandler) {
							CodeAttribute *meth = classHandler->getMethod(fullMethodName);
							if(meth == this) {
								char *supCl = classHandler->getSuperClass();
								if(!globalClassStack->hasClass(supCl))
									globalClassStack->loadClass(supCl);
								classHandler = globalClassStack->getClass(supCl);
								if(classHandler) {
									classHandler->runMethod(fullMethodName, methodFrame);
								}
							}
							else {
								exception = classHandler->runMethod(fullMethodName, methodFrame);
							}
						} */
					}

					delete[] fullMethodName;
				}

				pc+=3L;
				break;
			case 0xB8:	// invokestatic
				helps = (((unsigned short)code[pc+1])<<8) + ((unsigned short)code[pc+2]);
				if(constPool[helps]->isMethodRef()) {
					unsigned short clsName	= constPool[helps]->getWord();
					unsigned short nameType = constPool[helps]->getWord2();
					unsigned short methName = constPool[nameType]->getWord();
					unsigned short methType = constPool[nameType]->getWord2();
					char *fullMethodName;

					if(constPool[clsName]->isClass()) clsName = constPool[clsName]->getWord();

					fullMethodName = new char[strlen(constPool[methName]->getCString()) + strlen(constPool[methType]->getCString()) + 1];
					strcpy(fullMethodName, constPool[methName]->getCString());
					strcat(fullMethodName, constPool[methType]->getCString());
#ifdef JDEBUG
	if(debug) {
		Forbid();
		printf("Method name for static call: %s\n", fullMethodName);
		Permit();
	}
#endif

					// First, find how many Parameters to find hashRef!

					int params = 0;
					char *methTypeS = constPool[methType]->getCString();
					while(*methTypeS && (*methTypeS != ')')) {
						switch(*methTypeS) {
							case 'B':
							case 'C':
							case 'F':
							case 'I':
							case 'S':
							case 'Z':
								params++;
								break;
							case 'D':
							case 'J':
								params+=2;
								break;
							case 'L':
								params++;
								while(*methTypeS && (*methTypeS != ';')) methTypeS++;
								break;
							case '[':
								params++;
								while(*methTypeS == '[') methTypeS++;
								switch(*methTypeS) {
									case 'L':
										while(*methTypeS && (*methTypeS != ';')) methTypeS++;
										break;
								}
								break;
						}
						if(*methTypeS) methTypeS++;
					}

					char *supCl = constPool[clsName]->getCString();
#ifdef JDEBUG
	if(debug) {
		Forbid();
		printf("Class for static call: %s\n", supCl);
		Permit();
	}
#endif
					Java *classHandler = globalClassStack->loadClass(supCl);
					if(classHandler) {
#ifdef JDEBUG
	if(debug > 1) {
		Forbid();
		printf("SOME Method IS being run !!!\n");
		Permit();
	}
#endif
						exception = classHandler->runMethod(fullMethodName, methodFrame);
					}

					delete[] fullMethodName;
				}
				pc+=3L;
				break;
			case 0xB9:	// invokeinterface	COME BACK !!!!
				// This is currently IDENTICAL to
				// invokevirtual !!!!
				helps = (((unsigned short)code[pc+1])<<8) + ((unsigned short)code[pc+2]);
				if(constPool[helps]->isInterfaceMethodRef()) {
					unsigned short nameType = constPool[helps]->getWord2();
					unsigned short methName = constPool[nameType]->getWord();
					unsigned short methType = constPool[nameType]->getWord2();
					char *fullMethodName;

					fullMethodName = new char[strlen(constPool[methName]->getCString()) + strlen(constPool[methType]->getCString()) + 1];
					strcpy(fullMethodName, constPool[methName]->getCString());
					strcat(fullMethodName, constPool[methType]->getCString());

#ifdef JDEBUG
					if(debug) {
						Forbid();
						printf("INVOKEINTERFACE (B9) %s\n", fullMethodName);
						Permit();
					}
#endif

					// First, find how many Parameters to find hashRef!

					int params = 0;
					char *methTypeS = constPool[methType]->getCString();
					while(*methTypeS && (*methTypeS != ')')) {
						switch(*methTypeS) {
							case 'B':
							case 'C':
							case 'F':
							case 'I':
							case 'S':
							case 'Z':
								params++;
								break;
							case 'D':
							case 'J':
								params+=2;
								break;
							case 'L':
								params++;
								while(*methTypeS && (*methTypeS != ';')) methTypeS++;
								break;
							case '[':
								params++;
								while(*methTypeS == '[') methTypeS++;
								switch(*methTypeS) {
									case 'L':
										while(*methTypeS && (*methTypeS != ';')) methTypeS++;
										break;
								}
								break;
						}
						if(*methTypeS) methTypeS++;
					}
#ifdef JDEBUG
if(debug) {
	Forbid();
	printf("There are %i parameters\n", (int)params);
	Permit();
}
#endif

					ObjectInfo *objInf = globalObjectStack->getObjectInfo(methodFrame->peek(params));
					if(objInf) {
						Java *classHandler = objInf->getClassHandler();
						if(classHandler) {
#ifdef JDEBUG
	if(debug) {
		Forbid();
		printf("Running INTERFACE method %s in class %s\n", fullMethodName, classHandler->getClassName());
		Permit();
	}
#endif
							exception = classHandler->runMethod(fullMethodName, methodFrame);
						}
						else {
							Java *exc = globalClassStack->loadClass("java/lang/NullPointerException");
							if(exc) {
								exception = exc->instantiate();
								methodFrame->push(exception);
								exc->runMethod("<init>()V", methodFrame);
							}
						}
					}
					else {
						Java *exc = globalClassStack->loadClass("java/lang/NullPointerException");
						if(exc) {
							exception = exc->instantiate();
							methodFrame->push(exception);
							exc->runMethod("<init>()V", methodFrame);
						}
					}

					delete[] fullMethodName;
				}
				else {
					Java *exc = globalClassStack->loadClass("java/lang/NullPointerException");
					if(exc) {
						exception = exc->instantiate();
						methodFrame->push(exception);
						exc->runMethod("<init>()V", methodFrame);
					}
				}

				pc+=5L;
				break;
			case 0xBA:	// UNUSED
				pc++;
				break;
			case 0xBB:	// new
				helps = (((unsigned short)code[pc+1])<<8) + ((unsigned short)code[pc+2]);
				if(constPool[helps]->isClass()) {
					helps = constPool[helps]->getWord();
					if(constPool[helps]->isUtf8()) {
						if(!globalClassStack->hasClass(constPool[helps]->getCString()))
							globalClassStack->loadClass(constPool[helps]->getCString());

						Java *clPtr = globalClassStack->loadClass(constPool[helps]->getCString());
						if(clPtr) {
							helpl = clPtr->instantiate();
							methodFrame->push(helpl);
						}
					}
				}
				pc+=3L;
				break;
			case 0xBC:	// newarray
				helps = (unsigned short)code[pc+1];
				helpl = methodFrame->pop();
				{
					JArray *aCls = (JArray *)globalClassStack->loadClass("java/lang/reflect/Array");
					if(aCls) {
						unsigned long arrayRef = aCls->create(helps, helpl);
#ifdef JDEBUG
	if(debug) {
		Forbid();
		printf("Array Reference: %i\n", (int)arrayRef);
		if(arrayRef == JAVA_NULL) printf("NULL !!!!\n");
		Permit();
	}
#endif
						methodFrame->push(arrayRef);
					}
				}
				pc+=2L;
				break;
			case 0xBD:	// anewarray
				helps = (((unsigned short)code[pc+1])<<8) + ((unsigned short)code[pc+2]);
				helpl = methodFrame->pop();
				{
					if(constPool[helps]->isClass()) {
						helps = constPool[helps]->getWord();
						if(constPool[helps]->isUtf8()) {
							JArray *aCls = (JArray *)globalClassStack->loadClass("java/lang/reflect/Array");
							if(aCls) {
								methodFrame->push(aCls->aCreate(constPool[helps]->getCString(), helpl));
							}
						}
					}
				}
				pc+=3L;
				break;
			case 0xBE:	// arraylength
				helpl = methodFrame->pop();
				{
					ObjectInfo *objInf = globalObjectStack->getObjectInfo(helpl);
					helpl = 0L;
					if(objInf) {
						ObjectField *field = objInf->getField(refSize);
						if(field)
							helpl = field->getLong();
						methodFrame->push(helpl);
					}
					else {
						Java *exc = globalClassStack->loadClass("java/lang/NullPointerException");
						if(exc) {
							exception = exc->instantiate();
							methodFrame->push(exception);
							exc->runMethod("<init>()V", methodFrame);
						}
					}
				}
				pc++;
				break;
			case 0xBF:	// athrow
				exception = methodFrame->pop();
				if(exception == JAVA_NULL) {
					if(!globalClassStack->hasClass("java/lang/NullPointerException"))
						globalClassStack->loadClass("java/lang/NullPointerException");
					Java *exc = globalClassStack->loadClass("java/lang/NullPointerException");
					exception = exc->instantiate();
					methodFrame->push(exception);
					exc->runMethod("<init>()V", methodFrame);
				}
				pc++;
				break;
			case 0xC0:	// checkcast
				helpl = methodFrame->peek(0);
				helps = (((unsigned short)code[pc+1])<<8) + ((unsigned short)code[pc+2]);

				if(helpl != JAVA_NULL) {
					// If object is not null, then check for classcast:

					ObjectInfo *objInf = globalObjectStack->getObjectInfo(helpl);
					if(objInf) {
						Java *clObj = objInf->getClassHandler();
						if(clObj) {
							if(constPool[helps]->isClass()) {
								helps = constPool[helps]->getWord();
								if(constPool[helps]->isUtf8()) {
									if(!clObj->checkCast(constPool[helps]->getCString())) {
										// Throw a ClassCastException
										if(!globalClassStack->hasClass("java/lang/ClassCastException"))
											globalClassStack->loadClass("java/lang/ClassCastException");
										Java *exc = globalClassStack->loadClass("java/lang/ClassCastException");
										exception = exc->instantiate();
										methodFrame->push(exception);
										exc->runMethod("<init>()V", methodFrame);
									}
								}
							}
						}
					}
				}
				pc+=3L;
				break;
			case 0xC1:	// instanceof
				helpl = methodFrame->pop();
				helps = (((unsigned short)code[pc+1])<<8) + ((unsigned short)code[pc+2]);

				if(helpl != JAVA_NULL) {
					ObjectInfo *objInf = globalObjectStack->getObjectInfo(helpl);
					if(objInf) {
						Java *clObj = objInf->getClassHandler();
						if(clObj) {
							if(constPool[helps]->isClass()) {
								helps = constPool[helps]->getWord();
								if(constPool[helps]->isUtf8()) {
									if(clObj->instanceOf(constPool[helps]->getCString()))
										methodFrame->push(1L);
									else
										methodFrame->push(0L);
								}
							}
						}
					}
				}
				else
					methodFrame->push(0L);

				pc+=3L;
				break;
			case 0xC2:	// monitorenter	COME BACK !!!!
				{
					helpl = methodFrame->pop();
					ObjectInfo *objInf = globalObjectStack->getObjectInfo(helpl);
					if(objInf) {
						helpl = objInf->monitor->monitorEnter(methodFrame->getThreadHash());
						if(helpl != 0) {
							Java *exc = globalClassStack->loadClass("java/lang/IllegalMonitorStateException");
							exception = exc->instantiate();
							methodFrame->push(exception);
							exc->runMethod("<init>()V", methodFrame);
						}
					}
					else {
						Java *exc = globalClassStack->loadClass("java/lang/NullPointerException");
						exception = exc->instantiate();
						methodFrame->push(exception);
						exc->runMethod("<init>()V", methodFrame);
					}
				}
				pc++;
				break;
			case 0xC3:	// monitorexit	COME BACK !!!!
				{
					helpl = methodFrame->pop();
					ObjectInfo *objInf = globalObjectStack->getObjectInfo(helpl);
					if(objInf) {
						helpl = objInf->monitor->monitorExit(methodFrame->getThreadHash());
						if(helpl != 0) {
							Java *exc = globalClassStack->loadClass("java/lang/IllegalMonitorStateException");
							exception = exc->instantiate();
							methodFrame->push(exception);
							exc->runMethod("<init>()V", methodFrame);
						}
					}
					else {
						Java *exc = globalClassStack->loadClass("java/lang/NullPointerException");
						exception = exc->instantiate();
						methodFrame->push(exception);
						exc->runMethod("<init>()V", methodFrame);
					}
				}
				pc++;
				break;
			case 0xC4:	// wide
				wide = 2;
				pc++;
				break;
			case 0xC5:	// multianewarray
				helps = (((unsigned short)code[pc+1])<<8) + ((unsigned short)code[pc+2]);
				helpl = ((unsigned long)code[pc+3]);

				{
					if(constPool[helps]->isClass()) {
						helps = constPool[helps]->getWord();
						if(constPool[helps]->isUtf8()) {
							JArray *aCls = (JArray *)globalClassStack->loadClass("java/lang/reflect/Array");
							if(aCls) {
								unsigned long arrRef = aCls->multiCreate(constPool[helps]->getCString(), helpl, methodFrame);

								// Remove size(s) from stack
								for(unsigned long dimC=0; dimC<helpl; dimC++)
									methodFrame->pop();

								// Push result to stack
								methodFrame->push(arrRef);
							}
						}
					}
				}

				pc+=4L;
				break;
			case 0xC6:	// ifnull
				helps = (((unsigned short)code[pc+1])<<8) + ((unsigned short)code[pc+2]);
				helpl = methodFrame->pop();
				if(helpl == JAVA_NULL)
					pc += ((signed short)helps);
				else
					pc += 3L;
				break;
			case 0xC7:	// ifnonnull
				helps = (((unsigned short)code[pc+1])<<8) + ((unsigned short)code[pc+2]);
				helpl = methodFrame->pop();
				if(helpl != JAVA_NULL)
					pc += ((signed short)helps);
				else
					pc += 3L;
				break;
			case 0xC8:	// goto_w
				helpl = (((unsigned long)code[pc+1])<<24) + (((unsigned long)code[pc+2])<<16) + (((unsigned long)code[pc+3])<<8) + ((unsigned long)code[pc+4]);
				pc += ((signed long)helps);
				break;
			case 0xC9:	// jsr_w
				helpl = (((unsigned long)code[pc+1])<<24) + (((unsigned long)code[pc+2])<<16) + (((unsigned long)code[pc+3])<<8) + ((unsigned long)code[pc+4]);
				methodFrame->push(pc + 5L);
				pc += ((signed short)helps);
				break;
			case 0xCA:	// breakpoint
				pc++;
				break;
			case 0xFE:	// impdep1
				pc++;
				break;
			case 0xFF:	// impdep2
				pc++;
				break;
			default:
				{
					Java *exc = globalClassStack->loadClass("java/lang/VirtualMachineError");
					if(exc) {
						exception = exc->instantiate();
						methodFrame->push(exception);
						exc->runMethod("<init>()V", methodFrame);
					}
				}
				break;
		}

		if(*(methodFrame->threadSignal)) {
			if(*(methodFrame->threadSignal) == THREAD_SIGNAL_EXIT)
				stop = 1;
			else
				exception = *(methodFrame->threadSignal);
		}
	}

	return 0L;
}

// disassembleCode: prints the disassembled code to stdout

void CodeAttribute::disassembleCode() {
    LockObject(this);
    unsigned long pos = 0L;
    int wide = 0;
    while(pos < codeLength) {
        int len = mnemonicSize[code[pos]];
        if(wide && (len & JAVA_MNEM_WIDE1)) { len++; wide = 0; }
        if(wide && (len & JAVA_MNEM_WIDE2)) { len+=2; wide = 0; }

        printf("  %4i %s", (int)pos, mnemonics[code[pos]]);

        if(len & JAVA_MNEM_WIDE) wide = 1;

        if((len & JAVA_MNEM_SIZEMASK) > 1) {
            // Okay, has parameters:
            int paramSize = (len & JAVA_MNEM_SIZEMASK)-1;
            if(len & JAVA_MNEM_TWOPARAMS) {
                // Has 2 parameters
                unsigned long param1 = 0L;
                unsigned long param2 = 0L;

                if(paramSize == 2) {
                    // Both params have 1 byte
                    param1 = (signed long)((signed char)code[pos+1]);
                    param2 = (signed long)((signed char)code[pos+2]);
                }
                else if(paramSize == 4) {
                    // Both params have 2 bytes
                    param1 = ((signed long)((signed char)code[pos+1]) << 8) + (unsigned long)code[pos+2];
                    param2 = ((signed long)((signed char)code[pos+3]) << 8) + (unsigned long)code[pos+4];
                }
                else if(paramSize == 3) {
                    if(len & JAVA_MNEM_FIRSTPARAM2) {
                        // First param 2 bytes
                        param1 = ((signed long)((signed char)code[pos+1]) << 8) + (unsigned long)code[pos+2];
                        param2 = (signed long)((signed char)code[pos+3]);
                    }
                    else {
                        // Second param 2 bytes
                        param1 = (signed long)((signed char)code[pos+1]);
                        param2 = ((signed long)((signed char)code[pos+2]) << 8) + (unsigned long)code[pos+3];
                    }
                }
                else {
                    // ERROR
                    break;
                }

                if(len & JAVA_MNEM_PARAM1NUMERIC)
                    printf(" %lx, ", param1);
                else
                    printf(" (%i), ", (int)param1);

                if(len & JAVA_MNEM_PARAM2NUMERIC)
                    printf("%lx", param2);
                else
                    printf(" (%i)", (int)param2);
            }
            else {
                // Has 1 parameter
                unsigned long param = 0L;
                int offset=1;
                while(paramSize) {
                    param <<= 8;
                    param += (unsigned long)code[pos+offset];
                    offset++;
                    paramSize--;
                }

                if(len & JAVA_MNEM_PARAM1NUMERIC)
                    printf(" %lx", param);
                else if(len & JAVA_MNEM_PARAM1OFFSET)
                    printf(" %ld", (param + pos));
                else
                    printf(" (%i)", (int)param);
            }
        }

        printf("\n");
        if(len & JAVA_MNEM_COMPLEX) {
            if(code[pos] == 0xAB) {
                // LOOKUPSWITCH
                pos++;
                while((pos & 0x03) != 0) pos++;	// 0-3 bytes padding
                pos+=4L;	// default address
                unsigned long nentries = (((unsigned long)code[pos])<<24) + (((unsigned long)code[pos+1])<<16) + (((unsigned long)code[pos+2])<<8) + ((unsigned long)code[pos+3]);
                pos+=4L;	// npairs
                pos+=(nentries * 8L); // the table
            }
            else if(code[pos] == 0xAA) {
                // TABLESWITCH
                pos++;
                while((pos & 0x03) != 0) pos++;	// 0-3 bytes padding
                pos+=4L;	// default address
                unsigned long low = (((unsigned long)code[pos])<<24) + (((unsigned long)code[pos+1])<<16) + (((unsigned long)code[pos+2])<<8) + ((unsigned long)code[pos+3]);
                unsigned long high = (((unsigned long)code[pos+4])<<24) + (((unsigned long)code[pos+5])<<16) + (((unsigned long)code[pos+6])<<8) + ((unsigned long)code[pos+7]);
                pos+=8L;	// upper and lower bound
                pos+= (high-low+1) * 4L;
            }
            else {
                printf("CORRUPTED\n");
                break;
            }
            len = 0;
        }
        else
            pos+=len & JAVA_MNEM_SIZEMASK;
    }
    UnLockObject(this);
}

//

