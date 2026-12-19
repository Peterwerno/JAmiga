/*
 * File:    src/jitemit.c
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
 * 68k code generator of the JIT compiler (template based: every byte code
 * becomes a fixed sequence of 68k instructions). See jitemit.h.
 *
 * Register use in generated code:
 *   A2 locals, A3 operand stack top (next free slot), A4 frame, A5 env,
 *   D0-D3 scratch. All other registers are left alone.
 * Only 68000 instructions are used unless target->cpu020 is set.
 */

#include <string.h>
#include "jitemit.h"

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
	OP_LADD = 0x61, OP_LSUB = 0x65, OP_LNEG = 0x75, OP_LAND = 0x7F, OP_LOR = 0x81,
	OP_LXOR = 0x83, OP_LCMP = 0x94
};


/* 68k condition codes */
#define CC_HS 0x4
#define CC_NE 0x6
#define CC_EQ 0x7
#define CC_GE 0xC
#define CC_LT 0xD
#define CC_GT 0xE
#define CC_LE 0xF

/* Common instructions */
#define I_PUSH_D(n)  (0x26C0 | (n))   /* move.l Dn,(a3)+   */
#define I_POP_D(n)   (0x2023 | ((n) << 9)) /* move.l -(a3),Dn */
#define I_MOVEQ(n,v) (0x7000 | ((n) << 9) | ((v) & 0xFF))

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

struct Emit {
	unsigned char *buf;
	int pos;
	int max;
	int err;
};

static void w16(struct Emit *e, unsigned long v) {
	if(e->pos + 2 > e->max) {
		e->err = 1;
		return;
	}
	e->buf[e->pos] = (unsigned char)(v >> 8);
	e->buf[e->pos + 1] = (unsigned char)v;
	e->pos += 2;
}

static void w32(struct Emit *e, unsigned long v) {
	w16(e, (v >> 16) & 0xFFFF);
	w16(e, v & 0xFFFF);
}

static int rd16s(const unsigned char *p) {
	return (int)(short)((p[0] << 8) | p[1]);
}

static unsigned int rd16u(const unsigned char *p) {
	return (p[0] << 8) | p[1];
}

static long rd32s(const unsigned char *p) {
	/* via int: long has 64 bits on the build host (ci/jit-test.py) */
	return (long)(int)(((unsigned long)p[0] << 24) | ((unsigned long)p[1] << 16) |
	                   ((unsigned long)p[2] << 8) | (unsigned long)p[3]);
}

/* Length of the byte code at pc, 0 if invalid */
static int InsnLength(const unsigned char *code, int codeLength, int pc) {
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
	else
		len = opLength[op];

	if(len == 0 || pc + len > codeLength) return 0;
	return len;
}

/* move.l #v,(a3)+ in the shortest form */
static void EmitPushConst(struct Emit *e, long v) {
	if(v >= -128 && v <= 127) {
		w16(e, I_MOVEQ(0, v));
		w16(e, I_PUSH_D(0));
	}
	else {
		w16(e, 0x26FC);
		w32(e, (unsigned long)v);
	}
}

/* move.l n*4(a2),(a3)+ */
static void EmitLoadLocal(struct Emit *e, int n) {
	if(n == 0)
		w16(e, 0x26D2);
	else {
		w16(e, 0x26EA);
		w16(e, n * 4);
	}
}

/* move.l -(a3),n*4(a2) */
static void EmitStoreLocal(struct Emit *e, int n) {
	if(n == 0)
		w16(e, 0x24A3);
	else {
		w16(e, 0x2563);
		w16(e, n * 4);
	}
}

/* Leave native code: continue in the interpreter at pc */
static void EmitExit(struct Emit *e, int pc, int exitPos) {
	w16(e, 0x203C);                    /* move.l #pc,d0 */
	w32(e, (unsigned long)pc);
	w16(e, 0x6000);                    /* bra.w exit */
	w16(e, (exitPos - e->pos) & 0xFFFF);
}

/* 32x32 -> 32 bit multiplication of D0 and D1 into D0 with 68000 instructions */
static void EmitMul000(struct Emit *e) {
	w16(e, 0x2400);  /* move.l d0,d2  */
	w16(e, 0x4842);  /* swap d2       ; d2.w = high(a) */
	w16(e, 0xC4C1);  /* mulu.w d1,d2  ; high(a) * low(b) */
	w16(e, 0x2601);  /* move.l d1,d3  */
	w16(e, 0x4843);  /* swap d3       ; d3.w = high(b) */
	w16(e, 0xC6C0);  /* mulu.w d0,d3  ; low(a) * high(b) */
	w16(e, 0xD443);  /* add.w d3,d2   */
	w16(e, 0x4842);  /* swap d2       */
	w16(e, 0x4242);  /* clr.w d2      ; d2 = cross products << 16 */
	w16(e, 0xC0C1);  /* mulu.w d1,d0  ; low(a) * low(b) */
	w16(e, 0xD082);  /* add.l d2,d0   */
}

/*
 * Checks that leave the native code (null reference, array index out of
 * bounds) branch forward with bcc.s to an exit stub placed behind the
 * template: <checks> <template> bra.s over; stub: exit(pc); over:
 */
struct Stub {
	int pos[4];
	int n;
};

static void StubBranch(struct Emit *e, struct Stub *s, int cc) {
	if(s->n >= 4) {
		e->err = 1;
		return;
	}
	s->pos[s->n++] = e->pos;
	w16(e, 0x6000 | (cc << 8));        /* bcc.s stub, patched below */
}

static void StubEmit(struct Emit *e, struct Stub *s, int pc, int exitPos) {
	int i, d;
	w16(e, 0x600A);                    /* bra.s over the stub */
	for(i = 0; i < s->n && !e->err; i++) {
		d = e->pos - (s->pos[i] + 2);
		if(d <= 0 || d > 127) {
			e->err = 1;
			return;
		}
		e->buf[s->pos[i] + 1] = (unsigned char)d;
	}
	EmitExit(e, pc, exitPos);
}

/* d0 = reference at disp(a3); null -> stub; a0 = object */
static void EmitDeref(struct Emit *e, struct Stub *s, int disp) {
	w16(e, 0x202B); w16(e, disp & 0xFFFF);   /* move.l disp(a3),d0 */
	StubBranch(e, s, CC_EQ);                /* beq.s stub */
	w16(e, 0x2040);                         /* movea.l d0,a0 */
	w16(e, 0x2050);                         /* movea.l (a0),a0 */
}

/* array at disp(a3), index at disp+4(a3): a0 = first element, d1 = index * size */
static void EmitArrayAddr(struct Emit *e, struct Stub *s, const struct JitTarget *t, int disp, int shift) {
	EmitDeref(e, s, disp);
	w16(e, 0x222B); w16(e, (disp + 4) & 0xFFFF);  /* move.l disp+4(a3),d1 */
	w16(e, 0xB2A8); w16(e, t->arrayLengthOffset); /* cmp.l length(a0),d1 */
	StubBranch(e, s, CC_HS);                      /* bhs.s stub (also index < 0) */
	w16(e, 0xD1E8); w16(e, t->arrayStartOffset);  /* adda.l start(a0),a0 */
	while(shift-- > 0) w16(e, 0xD281);            /* add.l d1,d1 */
}

/*
 * Byte codes that native code hands to target->opHelper (long multiply,
 * divide and shifts, float and double, object creation, type checks,
 * monitors, athrow, ldc of strings and ldc2_w).
 */
static int IsHelperOp(int op) {
	switch(op) {
		case 0x12: case 0x13: case 0x14:             /* ldc, ldc_w, ldc2_w */
		case 0x62: case 0x63: case 0x66: case 0x67:  /* fadd dadd fsub dsub */
		case 0x69: case 0x6A: case 0x6B:             /* lmul fmul dmul */
		case 0x6D: case 0x6E: case 0x6F:             /* ldiv fdiv ddiv */
		case 0x71: case 0x72: case 0x73:             /* lrem frem drem */
		case 0x76: case 0x77:                        /* fneg dneg */
		case 0x79: case 0x7B: case 0x7D:             /* lshl lshr lushr */
		case 0x86: case 0x87: case 0x89: case 0x8A:  /* i2f i2d l2f l2d */
		case 0x8B: case 0x8C: case 0x8D: case 0x8E:  /* f2i f2l f2d d2i */
		case 0x8F: case 0x90:                        /* d2l d2f */
		case 0x95: case 0x96: case 0x97: case 0x98:  /* fcmpl fcmpg dcmpl dcmpg */
		case 0xBB: case 0xBC: case 0xBD:             /* new newarray anewarray */
		case 0xBF: case 0xC0: case 0xC1:             /* athrow checkcast instanceof */
		case 0xC2: case 0xC3:                        /* monitorenter monitorexit */
			return 1;
	}
	return 0;
}

/*
 * Call of a C helper long f(void *env, frame, long pc) with the frame's
 * stack pointer up to date; 0: go on (A3 reloaded from the frame),
 * otherwise leave through the raw exit (the helper set the frame).
 */
static void EmitHelperCall(struct Emit *e, unsigned long helper, int pc, int rawExitPos) {
	w16(e, 0x220B);                               /* move.l a3,d1 */
	w16(e, 0x92AC); w16(e, JIT_FRAME_STACK);      /* sub.l stack(a4),d1 */
	w16(e, 0xE481);                               /* asr.l #2,d1 */
	w16(e, 0x2941); w16(e, JIT_FRAME_STACKPTR);   /* move.l d1,stackPointer(a4) */
	w16(e, 0x2F3C); w32(e, (unsigned long)pc);    /* move.l #pc,-(sp) */
	w16(e, 0x2F0C);                               /* move.l a4,-(sp) */
	w16(e, 0x2F0D);                               /* move.l a5,-(sp) */
	w16(e, 0x4EB9); w32(e, helper);               /* jsr helper */
	w16(e, 0x4FEF); w16(e, 0x000C);               /* lea 12(sp),sp */
	w16(e, 0x4A80);                               /* tst.l d0 */
	w16(e, 0x6704);                               /* beq.s continue */
	w16(e, 0x6000);                               /* bra.w raw exit */
	w16(e, (rawExitPos - e->pos) & 0xFFFF);
	w16(e, 0x266C); w16(e, JIT_FRAME_STACK);      /* continue: movea.l stack(a4),a3 */
	w16(e, 0x202C); w16(e, JIT_FRAME_STACKPTR);   /* move.l stackPointer(a4),d0 */
	w16(e, 0xE588);                               /* lsl.l #2,d0 */
	w16(e, 0xD7C0);                               /* adda.l d0,a3 */
}

struct Fixup {
	int pos;      /* position of the 16 bit displacement */
	int target;   /* byte code pc of the branch target */
	int abs;      /* nonzero: store the target's offset in the code block
	                 (jump table) instead of a displacement */
};

/* Adds a fixup for a 16 bit word at the current position */
static int AddFixup(struct Emit *e, struct Fixup *fix, int *nfix, int maxfix,
                    int target, int codeLength, int abs) {
	if(target < 0 || target >= codeLength || *nfix >= maxfix) {
		e->err = 1;
		return 0;
	}
	fix[*nfix].pos = e->pos;
	fix[*nfix].target = target;
	fix[*nfix].abs = abs;
	(*nfix)++;
	w16(e, 0);
	return 1;
}

int JitCodeEstimate(int codeLength) {
	/* longest template per byte code byte is lastore (58 bytes) */
	long n = 64 + 64L * codeLength;
	if(n > JIT_MAXCODE) n = JIT_MAXCODE;
	return (int)n;
}

int JitScratchSize(int codeLength) {
	return (codeLength / 3 + 1) * (int)sizeof(struct Fixup) + 2 * codeLength;
}

int JitEmit(const unsigned char *code, int codeLength, const struct JitTarget *target,
            unsigned char *out, int outMax, unsigned short *entry, void *scratch,
            struct JitStats *stats) {
	struct Emit em, *e = &em;
	struct Fixup *fix;
	int nfix = 0, maxfix;
	int exitPos, rawExitPos, pc, len, op, n, i, wide;
	int nativeCount = 0, exitCount = 0;
	unsigned char *native;     /* per pc: 0 = no code, 1 = exit, 2 = native, 3 = branch */
	unsigned char *run;
	int result = -1;

	if(codeLength <= 0 || codeLength > 0x7FFF) return -1;
	if(outMax > JIT_MAXCODE) outMax = JIT_MAXCODE;

	e->buf = out;
	e->pos = 0;
	e->max = outMax;
	e->err = 0;

	for(i = 0; i < codeLength; i++) entry[i] = JIT_NOENTRY;

	/* scratch: fixup table, then two bytes per pc */
	fix = (struct Fixup *)scratch;
	maxfix = codeLength / 3 + 1;
	native = (unsigned char *)(fix + maxfix);
	run = native + codeLength;
	memset(native, 0, 2 * codeLength);

	/*
	 * Entry: long jitEnter(void *code, unsigned long *locals,
	 *                      unsigned long *stackTop, struct MethodFrame *frame,
	 *                      void *env)
	 * 11 registers saved (44 bytes) + return address: arguments at 48(sp)
	 */
	w16(e, 0x48E7); w16(e, 0x3F3E);   /* movem.l d2-d7/a2-a6,-(sp) */
	w16(e, 0x206F); w16(e, 0x0030);   /* move.l 48(sp),a0 */
	w16(e, 0x246F); w16(e, 0x0034);   /* move.l 52(sp),a2 */
	w16(e, 0x266F); w16(e, 0x0038);   /* move.l 56(sp),a3 */
	w16(e, 0x286F); w16(e, 0x003C);   /* move.l 60(sp),a4 */
	w16(e, 0x2A6F); w16(e, 0x0040);   /* move.l 64(sp),a5 */
	w16(e, 0x4ED0);                   /* jmp (a0) */

	/* Exit: d0 = pc. Store pc and stack pointer in the frame, return pc. */
	exitPos = e->pos;
	w16(e, 0x220B);                   /* move.l a3,d1 */
	w16(e, 0x92AC); w16(e, JIT_FRAME_STACK);    /* sub.l stack(a4),d1 */
	w16(e, 0xE481);                   /* asr.l #2,d1 */
	w16(e, 0x2941); w16(e, JIT_FRAME_STACKPTR); /* move.l d1,stackPointer(a4) */
	w16(e, 0x2940); w16(e, JIT_FRAME_PC);       /* move.l d0,pc(a4) */
	rawExitPos = e->pos;              /* frame already up to date */
	w16(e, 0x4CDF); w16(e, 0x7CFC);   /* movem.l (sp)+,d2-d7/a2-a6 */
	w16(e, 0x4E75);                   /* rts */

	for(pc = 0; pc < codeLength && !e->err; pc += len) {
		const unsigned char *p = code + pc;
		int cc = 0, handled = 1;

		len = InsnLength(code, codeLength, pc);
		if(!len) {
			e->err = 1;
			break;
		}
		op = *p;
		wide = 0;
		if(op == OP_WIDE) {
			wide = 1;
			op = p[1];
		}

		if(e->pos > 0x7FFF) {
			e->err = 1;
			break;
		}
		entry[pc] = (unsigned short)e->pos;

		/* local variable index */
		n = wide ? (int)rd16u(p + 2) : (int)p[1];

		switch(op) {
			case OP_NOP:
				break;

			case OP_ACONST_NULL:
				EmitPushConst(e, 0);
				break;

			case 0x02: case 0x03: case 0x04: case 0x05: case 0x06: case 0x07: case 0x08:
				EmitPushConst(e, (long)op - 3);   /* iconst_m1 .. iconst_5 */
				break;

			case OP_LCONST_0:
			case OP_LCONST_1:
				EmitPushConst(e, 0);
				EmitPushConst(e, op - OP_LCONST_0);
				break;

			case OP_FCONST_0:
				EmitPushConst(e, 0);
				break;

			case OP_FCONST_1:
				EmitPushConst(e, 0x3F800000L);
				break;

			case OP_FCONST_2:
				EmitPushConst(e, 0x40000000L);
				break;

			case OP_BIPUSH:
				EmitPushConst(e, (long)(signed char)p[1]);
				break;

			case OP_SIPUSH:
				EmitPushConst(e, (long)rd16s(p + 1));
				break;

			case OP_ILOAD: case OP_FLOAD: case OP_ALOAD:
				if(n > 8190) { handled = 0; break; }
				EmitLoadLocal(e, n);
				break;

			case OP_LLOAD: case OP_DLOAD:
				if(n > 8190) { handled = 0; break; }
				EmitLoadLocal(e, n);
				EmitLoadLocal(e, n + 1);
				break;

			case 0x1A: case 0x1B: case 0x1C: case 0x1D:   /* iload_n */
				EmitLoadLocal(e, op - 0x1A);
				break;
			case 0x22: case 0x23: case 0x24: case 0x25:   /* fload_n */
				EmitLoadLocal(e, op - 0x22);
				break;
			case 0x2A: case 0x2B: case 0x2C: case 0x2D:   /* aload_n */
				EmitLoadLocal(e, op - 0x2A);
				break;
			case 0x1E: case 0x1F: case 0x20: case 0x21:   /* lload_n */
				EmitLoadLocal(e, op - 0x1E);
				EmitLoadLocal(e, op - 0x1E + 1);
				break;
			case 0x26: case 0x27: case 0x28: case 0x29:   /* dload_n */
				EmitLoadLocal(e, op - 0x26);
				EmitLoadLocal(e, op - 0x26 + 1);
				break;

			case OP_ISTORE: case OP_FSTORE: case OP_ASTORE:
				if(n > 8190) { handled = 0; break; }
				EmitStoreLocal(e, n);
				break;

			case OP_LSTORE: case OP_DSTORE:
				if(n > 8190) { handled = 0; break; }
				EmitStoreLocal(e, n + 1);
				EmitStoreLocal(e, n);
				break;

			case 0x3B: case 0x3C: case 0x3D: case 0x3E:   /* istore_n */
				EmitStoreLocal(e, op - 0x3B);
				break;
			case 0x43: case 0x44: case 0x45: case 0x46:   /* fstore_n */
				EmitStoreLocal(e, op - 0x43);
				break;
			case 0x4B: case 0x4C: case 0x4D: case 0x4E:   /* astore_n */
				EmitStoreLocal(e, op - 0x4B);
				break;
			case 0x3F: case 0x40: case 0x41: case 0x42:   /* lstore_n */
				EmitStoreLocal(e, op - 0x3F + 1);
				EmitStoreLocal(e, op - 0x3F);
				break;
			case 0x47: case 0x48: case 0x49: case 0x4A:   /* dstore_n */
				EmitStoreLocal(e, op - 0x47 + 1);
				EmitStoreLocal(e, op - 0x47);
				break;

			case OP_POP:
				w16(e, 0x598B);               /* subq.l #4,a3 */
				break;

			case OP_POP2:
				w16(e, 0x518B);               /* subq.l #8,a3 */
				break;

			case OP_DUP:
				w16(e, 0x26EB); w16(e, 0xFFFC); /* move.l -4(a3),(a3)+ */
				break;

			case OP_DUP2:
				w16(e, 0x26EB); w16(e, 0xFFF8); /* move.l -8(a3),(a3)+ */
				w16(e, 0x26EB); w16(e, 0xFFF8);
				break;

			case OP_DUP_X1:                   /* a b -> b a b */
				w16(e, I_POP_D(0)); w16(e, I_POP_D(1));
				w16(e, I_PUSH_D(0)); w16(e, I_PUSH_D(1)); w16(e, I_PUSH_D(0));
				break;

			case OP_DUP_X2:                   /* a b c -> c a b c */
				w16(e, I_POP_D(0)); w16(e, I_POP_D(1)); w16(e, I_POP_D(2));
				w16(e, I_PUSH_D(0)); w16(e, I_PUSH_D(2)); w16(e, I_PUSH_D(1)); w16(e, I_PUSH_D(0));
				break;

			case OP_DUP2_X1:                  /* a b c -> b c a b c */
				w16(e, I_POP_D(0)); w16(e, I_POP_D(1)); w16(e, I_POP_D(2));
				w16(e, I_PUSH_D(1)); w16(e, I_PUSH_D(0)); w16(e, I_PUSH_D(2));
				w16(e, I_PUSH_D(1)); w16(e, I_PUSH_D(0));
				break;

			case OP_DUP2_X2:                  /* a b c d -> c d a b c d */
				w16(e, I_POP_D(0)); w16(e, I_POP_D(1)); w16(e, I_POP_D(2)); w16(e, I_POP_D(3));
				w16(e, I_PUSH_D(1)); w16(e, I_PUSH_D(0)); w16(e, I_PUSH_D(3));
				w16(e, I_PUSH_D(2)); w16(e, I_PUSH_D(1)); w16(e, I_PUSH_D(0));
				break;

			case OP_SWAP:                     /* a b -> b a */
				w16(e, I_POP_D(0)); w16(e, I_POP_D(1));
				w16(e, I_PUSH_D(0)); w16(e, I_PUSH_D(1));
				break;

			case OP_IADD:
				w16(e, I_POP_D(0)); w16(e, 0xD1AB); w16(e, 0xFFFC); /* add.l d0,-4(a3) */
				break;

			case OP_ISUB:
				w16(e, I_POP_D(0)); w16(e, 0x91AB); w16(e, 0xFFFC); /* sub.l d0,-4(a3) */
				break;

			case OP_IAND:
				w16(e, I_POP_D(0)); w16(e, 0xC1AB); w16(e, 0xFFFC); /* and.l d0,-4(a3) */
				break;

			case OP_IOR:
				w16(e, I_POP_D(0)); w16(e, 0x81AB); w16(e, 0xFFFC); /* or.l d0,-4(a3) */
				break;

			case OP_IXOR:
				w16(e, I_POP_D(0)); w16(e, 0xB1AB); w16(e, 0xFFFC); /* eor.l d0,-4(a3) */
				break;

			case OP_INEG:
				w16(e, 0x44AB); w16(e, 0xFFFC);                     /* neg.l -4(a3) */
				break;

			case OP_ISHL:
			case OP_ISHR:
			case OP_IUSHR:
				w16(e, I_POP_D(1));          /* shift count */
				w16(e, I_POP_D(0));          /* value */
				w16(e, I_MOVEQ(2, 31));
				w16(e, 0xC282);              /* and.l d2,d1 */
				if(op == OP_ISHL) w16(e, 0xE3A0);       /* asl.l d1,d0 */
				else if(op == OP_ISHR) w16(e, 0xE2A0);  /* asr.l d1,d0 */
				else w16(e, 0xE2A8);                    /* lsr.l d1,d0 */
				w16(e, I_PUSH_D(0));
				break;

			case OP_IMUL:
				w16(e, I_POP_D(1));
				w16(e, I_POP_D(0));
				if(target->cpu020) {
					w16(e, 0x4C01); w16(e, 0x0800);   /* muls.l d1,d0 */
				}
				else
					EmitMul000(e);
				w16(e, I_PUSH_D(0));
				break;

			case OP_IDIV:
			case OP_IREM:
				if(!target->cpu020 && !(op == OP_IDIV ? target->idivHelper : target->iremHelper)) {
					handled = 0;
					break;
				}
				/* division by zero: let the interpreter raise the exception */
				w16(e, 0x4AAB); w16(e, 0xFFFC);   /* tst.l -4(a3) */
				w16(e, 0x660A);                   /* bne.s +10 */
				EmitExit(e, pc, exitPos);
				w16(e, I_POP_D(1));               /* divisor */
				w16(e, I_POP_D(0));               /* dividend */
				if(target->cpu020) {
					/* MIN_VALUE / -1 overflows: the 68020 leaves the registers
					   unchanged, which gives the Java results (MIN_VALUE, 0) */
					if(op == OP_IDIV) {
						w16(e, 0x4C41); w16(e, 0x0800);   /* divs.l d1,d0 */
						w16(e, I_PUSH_D(0));
					}
					else {
						w16(e, I_MOVEQ(2, 0));
						w16(e, 0x4C41); w16(e, 0x0802);   /* divsl.l d1,d2:d0 */
						w16(e, I_PUSH_D(2));
					}
				}
				else {
					w16(e, 0x2F01);                   /* move.l d1,-(sp) */
					w16(e, 0x2F00);                   /* move.l d0,-(sp) */
					w16(e, 0x4EB9);                   /* jsr helper */
					w32(e, op == OP_IDIV ? target->idivHelper : target->iremHelper);
					w16(e, 0x508F);                   /* addq.l #8,sp */
					w16(e, I_PUSH_D(0));
				}
				break;

			case OP_IINC: {
				long d = wide ? (long)rd16s(p + 4) : (long)(signed char)p[2];
				if(n > 8190) { handled = 0; break; }
				if(d == 0) break;
				if(d >= 1 && d <= 8)
					w16(e, (n ? 0x50AA : 0x5092) | ((d & 7) << 9));   /* addq.l #d,n*4(a2) */
				else if(d >= -8 && d <= -1)
					w16(e, (n ? 0x51AA : 0x5192) | (((-d) & 7) << 9)); /* subq.l #-d,n*4(a2) */
				else {
					w16(e, n ? 0x06AA : 0x0692);                     /* addi.l #d,n*4(a2) */
					w32(e, (unsigned long)d);
				}
				if(n) w16(e, n * 4);
				break;
			}

			case OP_I2L:                          /* a -> sign(a) a */
				w16(e, 0x202B); w16(e, 0xFFFC);   /* move.l -4(a3),d0 */
				w16(e, I_PUSH_D(0));
				w16(e, 0xD080);                   /* add.l d0,d0  ; X = sign */
				w16(e, 0x9180);                   /* subx.l d0,d0 ; 0 or -1 */
				w16(e, 0x2740); w16(e, 0xFFF8);   /* move.l d0,-8(a3) */
				break;

			case OP_L2I:                          /* hi lo -> lo */
				w16(e, I_POP_D(0));
				w16(e, 0x2740); w16(e, 0xFFFC);   /* move.l d0,-4(a3) */
				break;

			case OP_I2B:
				w16(e, 0x102B); w16(e, 0xFFFF);   /* move.b -1(a3),d0 */
				w16(e, 0x4880);                   /* ext.w d0 */
				w16(e, 0x48C0);                   /* ext.l d0 */
				w16(e, 0x2740); w16(e, 0xFFFC);   /* move.l d0,-4(a3) */
				break;

			case OP_I2C:
				w16(e, 0x426B); w16(e, 0xFFFC);   /* clr.w -4(a3) */
				break;

			case OP_I2S:
				w16(e, 0x302B); w16(e, 0xFFFE);   /* move.w -2(a3),d0 */
				w16(e, 0x48C0);                   /* ext.l d0 */
				w16(e, 0x2740); w16(e, 0xFFFC);   /* move.l d0,-4(a3) */
				break;

			case OP_IFEQ: case OP_IFNULL:       cc = CC_EQ; goto zerocmp;
			case OP_IFNE: case OP_IFNONNULL:    cc = CC_NE; goto zerocmp;
			case OP_IFLT: cc = CC_LT; goto zerocmp;
			case OP_IFGE: cc = CC_GE; goto zerocmp;
			case OP_IFGT: cc = CC_GT; goto zerocmp;
			case OP_IFLE: cc = CC_LE;
			zerocmp:
				w16(e, 0x4AA3);                   /* tst.l -(a3) */
				goto branch;

			case OP_IF_ICMPEQ: case OP_IF_ACMPEQ: cc = CC_EQ; goto twocmp;
			case OP_IF_ICMPNE: case OP_IF_ACMPNE: cc = CC_NE; goto twocmp;
			case OP_IF_ICMPLT: cc = CC_LT; goto twocmp;
			case OP_IF_ICMPGE: cc = CC_GE; goto twocmp;
			case OP_IF_ICMPGT: cc = CC_GT; goto twocmp;
			case OP_IF_ICMPLE: cc = CC_LE;
			twocmp:
				w16(e, I_POP_D(1));
				w16(e, I_POP_D(0));
				w16(e, 0xB081);                   /* cmp.l d1,d0 */
				goto branch;

			case OP_GOTO:
			branch: {
				int t = pc + rd16s(p + 1);
				if(t < 0 || t >= codeLength || nfix >= maxfix) {
					e->err = 1;
					break;
				}
				w16(e, 0x6000 | (cc << 8));       /* bcc.w / bra.w */
				AddFixup(e, fix, &nfix, maxfix, t, codeLength, 0);
				native[pc] = 3;
				break;
			}

			case OP_TABLESWITCH: {
				const unsigned char *b = p + 1 + (3 - (pc & 3));
				long lo = rd32s(b + 4), hi = rd32s(b + 8);
				int k, cnt = (int)(hi - lo + 1);
				int lpos;
				w16(e, I_POP_D(0));
				w16(e, 0x0480); w32(e, (unsigned long)lo);       /* subi.l #lo,d0 */
				w16(e, 0x0C80); w32(e, (unsigned long)(cnt - 1)); /* cmpi.l #n-1,d0 */
				w16(e, 0x6200);                                  /* bhi.w default */
				AddFixup(e, fix, &nfix, maxfix, pc + (int)rd32s(b), codeLength, 0);
				w16(e, 0xD080);                                  /* add.l d0,d0 */
				w16(e, 0x41FA); w16(e, 14);                      /* lea table(pc),a0 */
				w16(e, 0x3030); w16(e, 0x0800);                  /* move.w 0(a0,d0.l),d0 */
				lpos = e->pos;
				w16(e, 0x41FA); w16(e, (-(lpos + 2)) & 0xFFFF);  /* lea codeblock(pc),a0 */
				w16(e, 0x4EF0); w16(e, 0x0000);                  /* jmp 0(a0,d0.w) */
				for(k = 0; k < cnt && !e->err; k++)              /* table: code offsets */
					AddFixup(e, fix, &nfix, maxfix, pc + (int)rd32s(b + 12 + 4 * k), codeLength, 1);
				native[pc] = 3;
				break;
			}

			case OP_LOOKUPSWITCH: {
				const unsigned char *b = p + 1 + (3 - (pc & 3));
				int k, cnt = (int)rd32s(b + 4);
				w16(e, I_POP_D(0));
				for(k = 0; k < cnt && !e->err; k++) {
					w16(e, 0x0C80); w32(e, (unsigned long)rd32s(b + 8 + 8 * k)); /* cmpi.l #key,d0 */
					w16(e, 0x6700);                                              /* beq.w target */
					AddFixup(e, fix, &nfix, maxfix, pc + (int)rd32s(b + 12 + 8 * k), codeLength, 0);
				}
				w16(e, 0x6000);                                  /* bra.w default */
				AddFixup(e, fix, &nfix, maxfix, pc + (int)rd32s(b), codeLength, 0);
				native[pc] = 3;
				break;
			}

			case OP_LDC:
			case OP_LDC_W: {
				unsigned long v;
				int idx = (op == OP_LDC) ? p[1] : (int)rd16u(p + 1);
				if(!target->resolveConst || !target->resolveConst(target->ctx, idx, &v)) {
					if(target->opHelper)               /* strings, classes */
						EmitHelperCall(e, target->opHelper, pc, rawExitPos);
					else
						handled = 0;
					break;
				}
				EmitPushConst(e, (long)v);
				break;
			}

			case OP_IALOAD: case OP_FALOAD: case OP_AALOAD:
			case OP_BALOAD: case OP_CALOAD: case OP_SALOAD:
			case OP_LALOAD: case OP_DALOAD: {
				struct Stub st;
				st.n = 0;
				EmitArrayAddr(e, &st, target, -8,
				              (op == OP_BALOAD) ? 0 : (op == OP_CALOAD || op == OP_SALOAD) ? 1 :
				              (op == OP_LALOAD || op == OP_DALOAD) ? 3 : 2);
				switch(op) {
					case OP_BALOAD:
						w16(e, 0x1030); w16(e, 0x1800);   /* move.b 0(a0,d1.l),d0 */
						w16(e, 0x4880); w16(e, 0x48C0);   /* ext.w d0; ext.l d0 */
						w16(e, 0x2740); w16(e, 0xFFF8);   /* move.l d0,-8(a3) */
						w16(e, 0x598B);                   /* subq.l #4,a3 */
						break;
					case OP_CALOAD:
					case OP_SALOAD:
						if(op == OP_CALOAD) w16(e, I_MOVEQ(0, 0));
						w16(e, 0x3030); w16(e, 0x1800);   /* move.w 0(a0,d1.l),d0 */
						if(op == OP_SALOAD) w16(e, 0x48C0);
						w16(e, 0x2740); w16(e, 0xFFF8);   /* move.l d0,-8(a3) */
						w16(e, 0x598B);
						break;
					case OP_LALOAD:
					case OP_DALOAD:
						w16(e, 0x2770); w16(e, 0x1800); w16(e, 0xFFF8); /* move.l 0(a0,d1.l),-8(a3) */
						w16(e, 0x2770); w16(e, 0x1804); w16(e, 0xFFFC); /* move.l 4(a0,d1.l),-4(a3) */
						break;
					default:
						w16(e, 0x2770); w16(e, 0x1800); w16(e, 0xFFF8); /* move.l 0(a0,d1.l),-8(a3) */
						w16(e, 0x598B);
						break;
				}
				StubEmit(e, &st, pc, exitPos);
				break;
			}

			case OP_IASTORE: case OP_FASTORE: case OP_AASTORE:
			case OP_BASTORE: case OP_CASTORE: case OP_SASTORE: {
				struct Stub st;
				st.n = 0;
				/* aastore: the interpreter does not check the element type either */
				EmitArrayAddr(e, &st, target, -12,
				              (op == OP_BASTORE) ? 0 : (op == OP_CASTORE || op == OP_SASTORE) ? 1 : 2);
				if(op == OP_BASTORE) {
					w16(e, 0x11AB); w16(e, 0xFFFF); w16(e, 0x1800);  /* move.b -1(a3),0(a0,d1.l) */
				}
				else if(op == OP_CASTORE || op == OP_SASTORE) {
					w16(e, 0x31AB); w16(e, 0xFFFE); w16(e, 0x1800);  /* move.w -2(a3),0(a0,d1.l) */
				}
				else {
					w16(e, 0x21AB); w16(e, 0xFFFC); w16(e, 0x1800);  /* move.l -4(a3),0(a0,d1.l) */
				}
				w16(e, 0x47EB); w16(e, 0xFFF4);                      /* lea -12(a3),a3 */
				StubEmit(e, &st, pc, exitPos);
				break;
			}

			case OP_LASTORE: case OP_DASTORE: {
				struct Stub st;
				st.n = 0;
				EmitArrayAddr(e, &st, target, -16, 3);
				w16(e, 0x21AB); w16(e, 0xFFF8); w16(e, 0x1800);      /* move.l -8(a3),0(a0,d1.l) */
				w16(e, 0x21AB); w16(e, 0xFFFC); w16(e, 0x1804);      /* move.l -4(a3),4(a0,d1.l) */
				w16(e, 0x47EB); w16(e, 0xFFF0);                      /* lea -16(a3),a3 */
				StubEmit(e, &st, pc, exitPos);
				break;
			}

			case OP_ARRAYLENGTH: {
				struct Stub st;
				st.n = 0;
				EmitDeref(e, &st, -4);
				w16(e, 0x2768); w16(e, target->arrayLengthOffset); w16(e, 0xFFFC); /* move.l length(a0),-4(a3) */
				StubEmit(e, &st, pc, exitPos);
				break;
			}

			case OP_GETFIELD:
			case OP_PUTFIELD: {
				struct JitField f;
				struct Stub st;
				int two, pos;
				if(!target->resolveField || !target->resolveField(target->ctx, (int)rd16u(p + 1), 0, &f) ||
				   f.addr > 0x7FF0) {
					handled = 0;
					break;
				}
				pos = (int)f.addr;
				two = (f.type == 'J' || f.type == 'D');
				st.n = 0;
				if(op == OP_GETFIELD) {
					EmitDeref(e, &st, -4);
					w16(e, 0xD1E8); w16(e, target->ivarStartOffset);   /* adda.l ivarStart(a0),a0 */
					switch(f.type) {
						case 'Z':
							w16(e, I_MOVEQ(0, 0));
							w16(e, I_MOVEQ(1, 1));
							w16(e, 0xB2A8); w16(e, pos);                 /* cmp.l pos(a0),d1 */
							w16(e, 0x6602);                              /* bne.s +2 */
							w16(e, I_MOVEQ(0, 1));
							w16(e, 0x2740); w16(e, 0xFFFC);              /* move.l d0,-4(a3) */
							break;
						case 'B':
							w16(e, 0x1028); w16(e, pos + 3);             /* move.b pos+3(a0),d0 */
							w16(e, 0x4880); w16(e, 0x48C0);
							w16(e, 0x2740); w16(e, 0xFFFC);
							break;
						case 'C':
						case 'S':
							if(f.type == 'C') w16(e, I_MOVEQ(0, 0));
							w16(e, 0x3028); w16(e, pos + 2);             /* move.w pos+2(a0),d0 */
							if(f.type == 'S') w16(e, 0x48C0);
							w16(e, 0x2740); w16(e, 0xFFFC);
							break;
						case 'J':
						case 'D':
							w16(e, 0x2768); w16(e, pos); w16(e, 0xFFFC); /* move.l pos(a0),-4(a3) */
							w16(e, 0x26E8); w16(e, pos + 4);             /* move.l pos+4(a0),(a3)+ */
							break;
						default:
							w16(e, 0x2768); w16(e, pos); w16(e, 0xFFFC); /* move.l pos(a0),-4(a3) */
							break;
					}
				}
				else {
					/* putfield stores every 32 bit type as a whole long */
					EmitDeref(e, &st, two ? -12 : -8);
					w16(e, 0xD1E8); w16(e, target->ivarStartOffset);
					if(two) {
						w16(e, 0x216B); w16(e, 0xFFF8); w16(e, pos);      /* move.l -8(a3),pos(a0) */
						w16(e, 0x216B); w16(e, 0xFFFC); w16(e, pos + 4);  /* move.l -4(a3),pos+4(a0) */
						w16(e, 0x47EB); w16(e, 0xFFF4);                   /* lea -12(a3),a3 */
					}
					else {
						w16(e, 0x216B); w16(e, 0xFFFC); w16(e, pos);      /* move.l -4(a3),pos(a0) */
						w16(e, 0x518B);                                   /* subq.l #8,a3 */
					}
				}
				StubEmit(e, &st, pc, exitPos);
				break;
			}

			case OP_GETSTATIC:
			case OP_PUTSTATIC: {
				struct JitField f;
				unsigned long a;
				if(!target->resolveField || !target->resolveField(target->ctx, (int)rd16u(p + 1), 1, &f)) {
					handled = 0;
					break;
				}
				a = f.addr;
				if(op == OP_GETSTATIC) {
					switch(f.type) {
						case 'Z':
						case 'B':
							if(f.type == 'Z') w16(e, I_MOVEQ(0, 0));
							w16(e, 0x1039); w32(e, a);                   /* move.b a,d0 */
							if(f.type == 'B') { w16(e, 0x4880); w16(e, 0x48C0); }
							w16(e, I_PUSH_D(0));
							break;
						case 'C':
						case 'S':
							if(f.type == 'C') w16(e, I_MOVEQ(0, 0));
							w16(e, 0x3039); w32(e, a);                   /* move.w a,d0 */
							if(f.type == 'S') w16(e, 0x48C0);
							w16(e, I_PUSH_D(0));
							break;
						case 'J':
						case 'D':
							w16(e, 0x26F9); w32(e, a);                   /* move.l a,(a3)+ */
							w16(e, 0x26F9); w32(e, a + 4);
							break;
						default:
							w16(e, 0x26F9); w32(e, a);
							break;
					}
				}
				else {
					switch(f.type) {
						case 'Z':
							w16(e, 0x4AA3);                              /* tst.l -(a3) */
							w16(e, 0x56C0);                              /* sne d0 */
							w16(e, 0x4400);                              /* neg.b d0 */
							w16(e, 0x13C0); w32(e, a);                   /* move.b d0,a */
							break;
						case 'B':
							w16(e, I_POP_D(0));
							w16(e, 0x13C0); w32(e, a);                   /* move.b d0,a */
							break;
						case 'C':
						case 'S':
							w16(e, I_POP_D(0));
							w16(e, 0x33C0); w32(e, a);                   /* move.w d0,a */
							break;
						case 'J':
						case 'D':
							w16(e, 0x23E3); w32(e, a + 4);               /* move.l -(a3),a+4 */
							w16(e, 0x23E3); w32(e, a);
							break;
						default:
							w16(e, 0x23E3); w32(e, a);                   /* move.l -(a3),a */
							break;
					}
				}
				break;
			}

			case OP_LADD: case OP_LSUB: case OP_LAND: case OP_LOR: case OP_LXOR:
				w16(e, I_POP_D(1));                           /* low b */
				w16(e, I_POP_D(0));                           /* high b */
				w16(e, I_POP_D(3));                           /* low a */
				w16(e, I_POP_D(2));                           /* high a */
				switch(op) {
					case OP_LADD: w16(e, 0xD681); w16(e, 0xD580); break;  /* add.l d1,d3; addx.l d0,d2 */
					case OP_LSUB: w16(e, 0x9681); w16(e, 0x9580); break;  /* sub.l d1,d3; subx.l d0,d2 */
					case OP_LAND: w16(e, 0xC681); w16(e, 0xC480); break;  /* and.l */
					case OP_LOR:  w16(e, 0x8681); w16(e, 0x8480); break;  /* or.l */
					default:      w16(e, 0xB383); w16(e, 0xB182); break;  /* eor.l */
				}
				w16(e, I_PUSH_D(2));
				w16(e, I_PUSH_D(3));
				break;

			case OP_LNEG:
				w16(e, I_POP_D(1));                           /* low */
				w16(e, I_POP_D(0));                           /* high */
				w16(e, 0x4481);                               /* neg.l d1 */
				w16(e, 0x4080);                               /* negx.l d0 */
				w16(e, I_PUSH_D(0));
				w16(e, I_PUSH_D(1));
				break;

			case OP_LCMP:
				w16(e, I_POP_D(1)); w16(e, I_POP_D(0));       /* b: d0:d1 */
				w16(e, I_POP_D(3)); w16(e, I_POP_D(2));       /* a: d2:d3 */
				w16(e, 0xB480);                               /* cmp.l d0,d2 (signed high) */
				w16(e, 0x6D0C);                               /* blt.s less */
				w16(e, 0x6E0E);                               /* bgt.s greater */
				w16(e, 0xB681);                               /* cmp.l d1,d3 (unsigned low) */
				w16(e, 0x6506);                               /* bcs.s less */
				w16(e, 0x6208);                               /* bhi.s greater */
				w16(e, I_MOVEQ(0, 0));
				w16(e, 0x6006);                               /* bra.s done */
				w16(e, I_MOVEQ(0, -1));                       /* less */
				w16(e, 0x6002);                               /* bra.s done */
				w16(e, I_MOVEQ(0, 1));                        /* greater */
				w16(e, I_PUSH_D(0));                          /* done */
				break;

			case OP_INVOKEVIRTUAL:
			case OP_INVOKESPECIAL:
			case OP_INVOKESTATIC:
			case OP_INVOKEINTERFACE:
				if(!target->invokeHelper) {
					handled = 0;
					break;
				}
				EmitHelperCall(e, target->invokeHelper, pc, rawExitPos);
				break;

			default:
				if(target->opHelper && !wide && IsHelperOp(op)) {
					EmitHelperCall(e, target->opHelper, pc, rawExitPos);
					break;
				}
				handled = 0;
				break;
		}

		if(!handled) {
			/* templates decide before they emit anything */
			EmitExit(e, pc, exitPos);
			native[pc] = 1;
			exitCount++;
		}
		else {
			if(!native[pc]) native[pc] = 2;
			nativeCount++;
		}
	}

	if(e->err || e->pos > 0x7FFF) goto done;

	/* resolve branches */
	for(i = 0; i < nfix; i++) {
		unsigned short t = entry[fix[i].target];
		long d;
		if(t == JIT_NOENTRY) goto done;
		t = JIT_OFFSET(t);
		d = fix[i].abs ? (long)t : (long)t - (long)fix[i].pos;
		if(d < -32768 || d > 32767) goto done;
		out[fix[i].pos] = (unsigned char)((d >> 8) & 0xFF);
		out[fix[i].pos + 1] = (unsigned char)(d & 0xFF);
	}

	/* Mark entries where native code would end after less than 3 byte codes:
	   entering and leaving costs more than interpreting them. */
	{
		int next = codeLength;
		for(pc = codeLength - 1; pc >= 0; pc--) {
			if(entry[pc] == JIT_NOENTRY) continue;
			switch(native[pc]) {
				case 1: run[pc] = 0; break;
				case 3: run[pc] = 3; break;
				default:
					n = next < codeLength ? run[next] : 0;
					run[pc] = (unsigned char)(n >= 3 ? 3 : n + 1);
					break;
			}
			/* pcs after a wide prefix have no entry; the wide pc does */
			next = pc;
		}
		/* pc 0 is entered on a call from native code (invokeHelper),
		   where the alternative is starting an interpreter: worth it
		   for short methods such as getters as well */
		for(pc = 0; pc < codeLength; pc++)
			if(entry[pc] != JIT_NOENTRY && run[pc] < 3 &&
			   !(pc == 0 && run[0] > 0 && target->invokeHelper))
				entry[pc] |= JIT_NOENTER;
	}

	result = e->pos;

done:
	if(stats) {
		stats->nativeOps = nativeCount;
		stats->exitOps = exitCount;
	}
	return result;
}
