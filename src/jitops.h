/*
 * File:    src/jitops.h
 * Project: JAmiga
 *
 * Copyright (C) 2026 Peter Werno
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
 * The byte codes, for the code generators of the JIT compiler
 */

#ifndef JAMIGA_JITOPS_H
#define JAMIGA_JITOPS_H

/* Byte codes (JVM numbering) */
enum {
	OP_NOP = 0x00, OP_ACONST_NULL = 0x01, OP_ICONST_M1 = 0x02, OP_ICONST_5 = 0x08,
	OP_LCONST_0 = 0x09, OP_LCONST_1 = 0x0A, OP_FCONST_0 = 0x0B, OP_FCONST_1 = 0x0C,
	OP_FCONST_2 = 0x0D, OP_BIPUSH = 0x10, OP_SIPUSH = 0x11,
	OP_ILOAD = 0x15, OP_LLOAD = 0x16, OP_FLOAD = 0x17, OP_DLOAD = 0x18, OP_ALOAD = 0x19,
	OP_ILOAD_0 = 0x1A, OP_LLOAD_0 = 0x1E, OP_FLOAD_0 = 0x22, OP_DLOAD_0 = 0x26,
	OP_ALOAD_0 = 0x2A, OP_ALOAD_3 = 0x2D,
	OP_ISTORE = 0x36, OP_LSTORE = 0x37, OP_FSTORE = 0x38, OP_DSTORE = 0x39, OP_ASTORE = 0x3A,
	OP_ISTORE_0 = 0x3B, OP_LSTORE_0 = 0x3F, OP_FSTORE_0 = 0x43, OP_DSTORE_0 = 0x47,
	OP_ASTORE_0 = 0x4B, OP_ASTORE_3 = 0x4E,
	OP_POP = 0x57, OP_POP2 = 0x58, OP_DUP = 0x59, OP_DUP_X1 = 0x5A, OP_DUP_X2 = 0x5B,
	OP_DUP2 = 0x5C, OP_DUP2_X1 = 0x5D, OP_DUP2_X2 = 0x5E, OP_SWAP = 0x5F,
	OP_IADD = 0x60, OP_ISUB = 0x64, OP_IMUL = 0x68, OP_IDIV = 0x6C, OP_IREM = 0x70,
	OP_INEG = 0x74, OP_ISHL = 0x78, OP_ISHR = 0x7A, OP_IUSHR = 0x7C,
	OP_IAND = 0x7E, OP_IOR = 0x80, OP_IXOR = 0x82, OP_IINC = 0x84,
	OP_I2L = 0x85, OP_L2I = 0x88, OP_I2B = 0x91, OP_I2C = 0x92, OP_I2S = 0x93,
	OP_IFEQ = 0x99, OP_IFNE = 0x9A, OP_IFLT = 0x9B, OP_IFGE = 0x9C, OP_IFGT = 0x9D,
	OP_IFLE = 0x9E, OP_IF_ICMPEQ = 0x9F, OP_IF_ICMPNE = 0xA0, OP_IF_ICMPLT = 0xA1,
	OP_IF_ICMPGE = 0xA2, OP_IF_ICMPGT = 0xA3, OP_IF_ICMPLE = 0xA4,
	OP_IF_ACMPEQ = 0xA5, OP_IF_ACMPNE = 0xA6, OP_GOTO = 0xA7,
	OP_TABLESWITCH = 0xAA, OP_LOOKUPSWITCH = 0xAB,
	OP_INVOKEVIRTUAL = 0xB6, OP_INVOKESPECIAL = 0xB7, OP_INVOKESTATIC = 0xB8,
	OP_INVOKEINTERFACE = 0xB9, OP_INVOKEDYNAMIC = 0xBA,
	OP_WIDE = 0xC4, OP_MULTIANEWARRAY = 0xC5, OP_IFNULL = 0xC6, OP_IFNONNULL = 0xC7,
	OP_GOTO_W = 0xC8, OP_JSR_W = 0xC9,
	OP_LDC = 0x12, OP_LDC_W = 0x13,
	OP_IALOAD = 0x2E, OP_LALOAD = 0x2F, OP_FALOAD = 0x30, OP_DALOAD = 0x31, OP_AALOAD = 0x32,
	OP_BALOAD = 0x33, OP_CALOAD = 0x34, OP_SALOAD = 0x35,
	OP_IASTORE = 0x4F, OP_LASTORE = 0x50, OP_FASTORE = 0x51, OP_DASTORE = 0x52,
	OP_AASTORE = 0x53, OP_BASTORE = 0x54, OP_CASTORE = 0x55, OP_SASTORE = 0x56,
	OP_GETSTATIC = 0xB2, OP_PUTSTATIC = 0xB3, OP_GETFIELD = 0xB4, OP_PUTFIELD = 0xB5,
	OP_ARRAYLENGTH = 0xBE,
	OP_DCONST_0 = 0x0E, OP_DCONST_1 = 0x0F, OP_LDC2_W = 0x14,
	OP_LMUL = 0x69, OP_LSHL = 0x79, OP_LSHR = 0x7B, OP_LUSHR = 0x7D,
	OP_IRETURN = 0xAC, OP_LRETURN = 0xAD, OP_FRETURN = 0xAE, OP_DRETURN = 0xAF,
	OP_ARETURN = 0xB0, OP_RETURN = 0xB1, OP_ATHROW = 0xBF,
	OP_NEW = 0xBB, OP_NEWARRAY = 0xBC, OP_ANEWARRAY = 0xBD,
	OP_CHECKCAST = 0xC0, OP_INSTANCEOF = 0xC1, OP_RET = 0xA9,
	OP_MONITORENTER = 0xC2, OP_MONITOREXIT = 0xC3,
	OP_LADD = 0x61, OP_LSUB = 0x65, OP_LNEG = 0x75, OP_LAND = 0x7F, OP_LOR = 0x81,
	OP_LXOR = 0x83, OP_LCMP = 0x94
};


/* Byte code length (0 = invalid). tableswitch/lookupswitch/wide handled separately. */
static const unsigned char opLength[256] = {
	/* 0x00 */ 1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,
	/* 0x10 */ 2,3,2,3,3,2,2,2,2,2,1,1,1,1,1,1,
	/* 0x20 */ 1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,
	/* 0x30 */ 1,1,1,1,1,1,2,2,2,2,2,1,1,1,1,1,
	/* 0x40 */ 1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,
	/* 0x50 */ 1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,
	/* 0x60 */ 1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,
	/* 0x70 */ 1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,
	/* 0x80 */ 1,1,1,1,3,1,1,1,1,1,1,1,1,1,1,1,
	/* 0x90 */ 1,1,1,1,1,1,1,1,1,3,3,3,3,3,3,3,
	/* 0xA0 */ 3,3,3,3,3,3,3,3,3,2,0,0,1,1,1,1,
	/* 0xB0 */ 1,1,3,3,3,3,3,3,3,5,5,3,2,3,1,1,
	/* 0xC0 */ 3,3,1,1,0,4,3,3,5,5,1,0,0,0,0,0,
	/* 0xD0 */ 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
	/* 0xE0 */ 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
	/* 0xF0 */ 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0
};

static inline int rd16s(const unsigned char *p) {
	return (int)(short)((p[0] << 8) | p[1]);
}

static inline unsigned int rd16u(const unsigned char *p) {
	return (p[0] << 8) | p[1];
}

static inline long rd32s(const unsigned char *p) {
	/* via int: long has 64 bits on the build host (ci/jit-test.py) */
	return (long)(int)(((unsigned long)p[0] << 24) | ((unsigned long)p[1] << 16) |
	                   ((unsigned long)p[2] << 8) | (unsigned long)p[3]);
}

/* Length of the byte code at pc, 0 if invalid. Most have a fixed length. */
static inline int LongInsnLength(const unsigned char *code, int codeLength, int pc) {
	int op = code[pc];
	int pad, len;

	if(op == OP_TABLESWITCH || op == OP_LOOKUPSWITCH) {
		pad = 3 - (pc & 3);
		if(pc + 1 + pad + 12 > codeLength) return 0;
		if(op == OP_TABLESWITCH) {
			long lo = rd32s(code + pc + 1 + pad + 4);
			long hi = rd32s(code + pc + 1 + pad + 8);
			if(hi < lo || hi - lo > 65535) return 0;
			len = 1 + pad + 12 + 4 * (int)(hi - lo + 1);
		}
		else {
			long n = rd32s(code + pc + 1 + pad + 4);
			if(n < 0 || n > 65535) return 0;
			len = 1 + pad + 8 + 8 * (int)n;
		}
	}
	else if(op == OP_WIDE) {
		if(pc + 1 >= codeLength) return 0;
		len = (code[pc + 1] == OP_IINC) ? 6 : 4;
	}
	else return 0;

	return pc + len <= codeLength ? len : 0;
}

static inline int InsnLength(const unsigned char *code, int codeLength, int pc) {
	int len = opLength[code[pc]];
	if(!len) return LongInsnLength(code, codeLength, pc);
	return pc + len <= codeLength ? len : 0;
}

#endif
