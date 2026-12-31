/*
 * File:    src/interpreter.h
 * Project: JAmiga
 *
 * Copyright (C) 2003-2004 Peter Werno
 *
 * This library is free software; you can redistribute it and/or
 * modify it under the terms of the GNU Lesser General Public
 * License as published by the Free Software Foundation; either
 * version 2.1 of the License, or (at your option) any later version.
 *
 * This library is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 * Lesser General Public License for more details.
 *
 * You should have received a copy of the GNU Lesser General Public
 * License along with this library; if not, see
 * <https://www.gnu.org/licenses/>.
 *
 * Peter Werno <pwerno@gmx.de>
 *
 */

/*
 * This file contains definitions and structures for the Java Bytecode
 * interpreter
 */

#ifndef JAMIGA_INTERPRETER_H
#define JAMIGA_INTERPRETER_H

#include "config.h"
#include "jnienv.h"
#include "class.h"
#include "jni.h"

#define JAVA_FLOAT_ZERO    	0x00000000
#define JAVA_FLOAT_ONE			0x3F800000
#define JAVA_FLOAT_TWO			0x40000000

#define JAVA_DOUBLE_ZERO_HI	0x00000000
#define JAVA_DOUBLE_ZERO_LO   0x00000000
#define JAVA_DOUBLE_ONE_HI		0x3FF00000
#define JAVA_DOUBLE_ONE_LO		0x00000000

#define JOP_NOP				0x00

#define JOP_ACONST_NULL		0x01

#define JOP_ICONST_M1		0x02
#define JOP_ICONST_0			0x03
#define JOP_ICONST_1			0x04
#define JOP_ICONST_2			0x05
#define JOP_ICONST_3			0x06
#define JOP_ICONST_4			0x07
#define JOP_ICONST_5			0x08

#define JOP_LCONST_0			0x09
#define JOP_LCONST_1			0x0A

#define JOP_FCONST_0			0x0B
#define JOP_FCONST_1			0x0C
#define JOP_FCONST_2			0x0D

#define JOP_DCONST_0			0x0E
#define JOP_DCONST_1			0x0F

#define JOP_BIPUSH			0x10
#define JOP_SIPUSH			0x11

#define JOP_LDC				0x12
#define JOP_LDC_W				0x13
#define JOP_LDC2_W			0x14

#define JOP_ILOAD				0x15
#define JOP_LLOAD				0x16
#define JOP_FLOAD				0x17
#define JOP_DLOAD				0x18
#define JOP_ALOAD				0x19

#define JOP_ILOAD_0			0x1A
#define JOP_ILOAD_1			0x1B
#define JOP_ILOAD_2			0x1C
#define JOP_ILOAD_3			0x1D

#define JOP_LLOAD_0			0x1E
#define JOP_LLOAD_1			0x1F
#define JOP_LLOAD_2			0x20
#define JOP_LLOAD_3			0x21

#define JOP_FLOAD_0			0x22
#define JOP_FLOAD_1			0x23
#define JOP_FLOAD_2			0x24
#define JOP_FLOAD_3			0x25

#define JOP_DLOAD_0			0x26
#define JOP_DLOAD_1			0x27
#define JOP_DLOAD_2			0x28
#define JOP_DLOAD_3			0x29

#define JOP_ALOAD_0			0x2A
#define JOP_ALOAD_1			0x2B
#define JOP_ALOAD_2			0x2C
#define JOP_ALOAD_3			0x2D

#define JOP_IALOAD			0x2E
#define JOP_LALOAD			0x2F
#define JOP_FALOAD			0x30
#define JOP_DALOAD			0x31
#define JOP_AALOAD			0x32
#define JOP_BALOAD			0x33
#define JOP_CALOAD			0x34
#define JOP_SALOAD			0x35

#define JOP_ISTORE			0x36
#define JOP_LSTORE			0x37
#define JOP_FSTORE			0x38
#define JOP_DSTORE			0x39
#define JOP_ASTORE			0x3A

#define JOP_ISTORE_0			0x3B
#define JOP_ISTORE_1			0x3C
#define JOP_ISTORE_2			0x3D
#define JOP_ISTORE_3			0x3E

#define JOP_LSTORE_0			0x3F
#define JOP_LSTORE_1			0x40
#define JOP_LSTORE_2			0x41
#define JOP_LSTORE_3			0x42

#define JOP_FSTORE_0			0x43
#define JOP_FSTORE_1			0x44
#define JOP_FSTORE_2			0x45
#define JOP_FSTORE_3			0x46

#define JOP_DSTORE_0			0x47
#define JOP_DSTORE_1			0x48
#define JOP_DSTORE_2			0x49
#define JOP_DSTORE_3			0x4A

#define JOP_ASTORE_0			0x4B
#define JOP_ASTORE_1			0x4C
#define JOP_ASTORE_2			0x4D
#define JOP_ASTORE_3			0x4E

#define JOP_IASTORE			0x4F
#define JOP_LASTORE			0x50
#define JOP_FASTORE			0x51
#define JOP_DASTORE			0x52
#define JOP_AASTORE			0x53
#define JOP_BASTORE			0x54
#define JOP_CASTORE			0x55
#define JOP_SASTORE			0x56

#define JOP_POP				0x57
#define JOP_POP2				0x58

#define JOP_DUP				0x59
#define JOP_DUP_X1			0x5A
#define JOP_DUP_X2			0x5B
#define JOP_DUP2				0x5C
#define JOP_DUP2_X1			0x5D
#define JOP_DUP2_X2			0x5E
#define JOP_SWAP				0x5F

#define JOP_IADD				0x60
#define JOP_LADD				0x61
#define JOP_FADD				0x62
#define JOP_DADD				0x63

#define JOP_ISUB				0x64
#define JOP_LSUB				0x65
#define JOP_FSUB				0x66
#define JOP_DSUB				0x67

#define JOP_IMUL				0x68
#define JOP_LMUL				0x69
#define JOP_FMUL				0x6A
#define JOP_DMUL				0x6B

#define JOP_IDIV				0x6C
#define JOP_LDIV				0x6D
#define JOP_FDIV				0x6E
#define JOP_DDIV				0x6F

#define JOP_IREM				0x70
#define JOP_LREM				0x71
#define JOP_FREM				0x72
#define JOP_DREM				0x73

#define JOP_INEG				0x74
#define JOP_LNEG				0x75
#define JOP_FNEG				0x76
#define JOP_DNEG				0x77

#define JOP_ISHL				0x78
#define JOP_LSHL				0x79
#define JOP_ISHR				0x7A
#define JOP_LSHR				0x7B
#define JOP_IUSHR				0x7C
#define JOP_LUSHR				0x7D

#define JOP_IAND				0x7E
#define JOP_LAND				0x7F
#define JOP_IOR				0x80
#define JOP_LOR				0x81
#define JOP_IXOR				0x82
#define JOP_LXOR				0x83

#define JOP_IINC				0x84

#define JOP_I2L				0x85
#define JOP_I2F				0x86
#define JOP_I2D				0x87
#define JOP_L2I				0x88
#define JOP_L2F				0x89
#define JOP_L2D				0x8A
#define JOP_F2I				0x8B
#define JOP_F2L				0x8C
#define JOP_F2D				0x8D
#define JOP_D2I				0x8E
#define JOP_D2L				0x8F
#define JOP_D2F				0x90
#define JOP_I2B				0x91
#define JOP_I2C				0x92
#define JOP_I2S				0x93

#define JOP_LCMP				0x94
#define JOP_FCMPL				0x95
#define JOP_FCMPG				0x96
#define JOP_DCMPL				0x97
#define JOP_DCMPG				0x98

#define JOP_IFEQ				0x99
#define JOP_IFNE				0x9A
#define JOP_IFLT				0x9B
#define JOP_IFGE				0x9C
#define JOP_IFGT				0x9D
#define JOP_IFLE				0x9E

#define JOP_IF_ICMPEQ		0x9F
#define JOP_IF_ICMPNE		0xA0
#define JOP_IF_ICMPLT		0xA1
#define JOP_IF_ICMPGE		0xA2
#define JOP_IF_ICMPGT		0xA3
#define JOP_IF_ICMPLE		0xA4

#define JOP_IF_ACMPEQ		0xA5
#define JOP_IF_ACMPNE		0xA6

#define JOP_GOTO				0xA7
#define JOP_JSR				0xA8
#define JOP_RET				0xA9

#define JOP_TABLESWITCH		0xAA
#define JOP_LOOKUPSWITCH	0xAB

#define JOP_IRETURN			0xAC
#define JOP_LRETURN			0xAD
#define JOP_FRETURN			0xAE
#define JOP_DRETURN			0xAF
#define JOP_ARETURN			0xB0
#define JOP_RETURN			0xB1

#define JOP_GETSTATIC		0xB2
#define JOP_PUTSTATIC		0xB3
#define JOP_GETFIELD			0xB4
#define JOP_PUTFIELD			0xB5

#define JOP_INVOKEVIRTUAL	0xB6
#define JOP_INVOKESPECIAL	0xB7
#define JOP_INVOKESTATIC	0xB8
#define JOP_INVOKEINTERFACE	0xB9
#define JOP_INVOKEDYNAMIC	0xBA

#define JOP_NEW				0xBB

#define JOP_NEWARRAY			0xBC
#define JOP_ANEWARRAY		0xBD
#define JOP_ARRAYLENGTH		0xBE

#define JOP_ATHROW			0xBF

#define JOP_CHECKCAST		0xC0
#define JOP_INSTANCEOF		0xC1

#define JOP_MONITORENTER	0xC2
#define JOP_MONITOREXIT		0xC3

#define JOP_WIDE				0xC4

#define JOP_MULTIANEWARRAY	0xC5

#define JOP_IFNULL			0xC6
#define JOP_IFNONNULL		0xC7

#define JOP_GOTO_W			0xC8
#define JOP_JSR_W				0xC9

void RaiseException(JNIEnv *env, const char *clName, const char *info);
void RaiseNumber(JNIEnv *env, const char *clName, long number);
void RaiseCastError(JNIEnv *env, struct MethodInfo *method, int index, jobject object);
int JaCanStore(JNIEnv *env, struct ArrayObjectInfo *array, HEAPHANDLE value);
void MakeSpareNoMemory(JNIEnv *env);
void InterpretMethod(JNIEnv *env, struct MethodInfo *method, struct MethodFrame *frame);
void InterpretMethodAt(JNIEnv *env, struct MethodInfo *method, struct MethodFrame *frame, int skipJit);

#endif







