/*
 * File:    m68k/jitemit.c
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
 * 68k code generator of the JIT compiler. Byte code by byte code, but the
 * operands of a basic block stay in registers: Pop() and Push() work on a
 * list of values that are constants, locals or data registers and are only
 * written to the operand stack (Flush) where other code needs it. Registers
 * also remember which local they hold (tag), and A0/A1 which local's object
 * they point to (atag). See jitemit.h.
 *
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


/* 68k condition codes */
#define CC_T  0x0
#define CC_HS 0x4
#define CC_NE 0x6
#define CC_EQ 0x7
#define CC_GE 0xC
#define CC_LT 0xD
#define CC_GT 0xE
#define CC_LE 0xF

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

/* A value of the operand stack that is not in memory yet. A double in an FPU
   register takes two of them, V_FHI and behind it V_FLO. */
enum { V_CONST, V_LOCAL, V_REG, V_FHI, V_FLO };

struct Val {
	unsigned char t;           /* V_... */
	unsigned char r;           /* V_REG: data register, V_FHI, V_FLO: FPU register */
	int v;                     /* V_CONST: value, V_LOCAL: number of the local */
};

#define MAXVALS   16

/* Inlined methods: memory behind the caller's operand stack (JIT_INLINE_SLOTS
   longs), first room for operands, then the locals. Local n of the caller
   has the number n, such a place ILOCAL + its number. */
#define JIT_FLUSHSLOTS 8
#define ILOCAL     0x4000
#define MAXARGS    8
#define MAXILOCALS 12
#define MAXILABELS 16
#define MAXDEPTH   5
#define MAXINLINE  500         /* bytes of native code for one call */
#define MAXBODY    600         /* bytes of byte code of a method */
#define MAXSTUBS  16

/* An exit behind the code that checks for it (null reference, index out of
   bounds, division by zero): puts the operands back on the operand stack
   as they were before the byte code and leaves to the interpreter, which
   raises the exception. */
struct Stub {
	int pc;
	int pops;                  /* operands popped from memory before the check */
	int nvals;
	struct Val vals[MAXVALS];
	int npos;
	int pos[4];                /* the branches to patch */

	/* The call behind an inlined method (see "inlining"), instead of an exit */
	const struct JitCall *call;
	struct JitCall callInfo;
	int nargs;                 /* where its arguments are */
	struct Val args[MAXARGS];
	int callOp;
	int cont;                  /* position of the code after the call */
	unsigned short bail[JIT_FLUSHSLOTS + 1];
	int tag[8];                /* what the registers have to hold again there */
	int atag[2];
};

struct Fixup {
	int pos;      /* position of the 16 bit displacement */
	int target;   /* byte code pc of the branch target */
	int abs;      /* nonzero: store the target's offset in the code block
	                 (jump table) instead of a displacement */
	int exit;     /* backwards: position of the exit to the interpreter at
	                 target, else 0 */
};

struct Emit {
	unsigned char *buf;
	int pos;
	int max;
	int err;
	const struct JitTarget *t;

	struct Val vals[MAXVALS];  /* top of the operand stack, the rest is in memory */
	int nvals;
	int pops;                  /* values this byte code popped from memory */
	int tag[8];                /* Dn holds the value of this local, or -1 */
	int atag[2];               /* An holds the address of the object in this local, or -1 */
	int ftag[8];               /* FPn holds the double in this local (and the next), or -1 */
	unsigned int fbusy;        /* FPU registers this byte code uses */
	int nextFp;
	unsigned int busy;         /* data registers this byte code uses */
	unsigned int shared;       /* registers it popped more than once */
	unsigned int abusy;
	int nextReg;
	int nextAddr;
	unsigned long nonNull;     /* locals 0-31 known not to be null here */
	int thisSafe;              /* local 0 is "this" and never stored to */
	void *ctx;                 /* for target->resolve...: the method the byte code is from */

	/* inlining */
	struct Inline *inl;        /* the inlined method, NULL: none */
	int inlErr;                /* cannot be inlined after all */
	int effect;                /* it has changed a field or an array: no way back */
	int sp;                    /* a3 in longs, 0 = operand stack without the arguments of the call */
	int slots;                 /* used for locals, from JIT_FLUSHSLOTS on */
	unsigned long nonNullIn;   /* like nonNull, bit n = local ILOCAL + n */
	int guardLocal;            /* the object in this local ... */
	unsigned long guardClass;  /* ... is known to be of this class */
	unsigned short bail[JIT_FLUSHSLOTS + 1];  /* branches to the call for each value of sp, see Chain() */
	int usedSlots;             /* some call was inlined */
	int frameSize;             /* position of the frame size in the direct entry */

	struct Stub *stubs;
	int nstubs;

	struct Fixup *fix;
	int nfix, maxfix;
	int codeLength;
};

/* A method that is being inlined */
struct ILabel {
	int pc;
	int sp;
	unsigned short chain;
	unsigned long nonNull, nonNullIn;
};

struct Inline {
	struct Val bind[MAXILOCALS];   /* its local variables: V_CONST, or V_LOCAL with the number */
	struct ILabel labels[MAXILABELS];
	int nlabels;
};

static void w16(struct Emit *e, unsigned long v) {
	if(e->pos + 2 > e->max) {
		e->err = 1;
		return;
	}
#ifdef __mc68000__
	*(unsigned short *)(e->buf + e->pos) = (unsigned short)v;
#else
	e->buf[e->pos] = (unsigned char)(v >> 8);
	e->buf[e->pos + 1] = (unsigned char)v;
#endif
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

/* Length of the byte code at pc, 0 if invalid. Most have a fixed length. */
static int LongInsnLength(const unsigned char *code, int codeLength, int pc) {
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


/* ------------------------------------------------------------ registers */

/* Effective addresses of the operand sources */
#define EA_LOCAL0  0x12        /* (a2) */
#define EA_LOCAL   0x2A        /* d16(a2) */
#define EA_ILOCAL  0x2B        /* d16(a3): inlined methods */
#define EA_POP     0x23        /* -(a3) */
#define EA_IMM     0x3C
#define EA_ABS     0x39

/* Data registers that hold values of the operand stack */
static unsigned int UsedRegs(struct Emit *e) {
	unsigned int m = e->busy;
	int i;
	for(i = 0; i < e->nvals; i++)
		if(e->vals[i].t == V_REG) m |= 1u << e->vals[i].r;
	return m;
}

/* A free data register, for this byte code or a value it pushes. Registers
   that do not hold the value of a local go first. */
static int AllocReg(struct Emit *e) {
	unsigned int used = UsedRegs(e);
	int i, r, found = -1;
	for(i = 0; i < 8; i++) {
		r = (e->nextReg + i) & 7;
		if(used & (1u << r)) continue;
		if(e->tag[r] < 0) {
			found = r;
			break;
		}
		if(found < 0) found = r;
	}
	if(found < 0) {                    /* cannot happen, see BeginOp() */
		e->err = 1;
		return 0;
	}
	e->nextReg = (found + 1) & 7;
	e->tag[found] = -1;
	e->busy |= 1u << found;
	return found;
}

/* Forget what the registers hold: at labels and after calls */
static void ForgetRegs(struct Emit *e) {
	int i;
	for(i = 0; i < 8; i++) e->tag[i] = e->ftag[i] = -1;
	e->atag[0] = e->atag[1] = -1;
	e->guardLocal = -1;
}

static struct Val MkConst(long v) {
	struct Val x;
	x.t = V_CONST;
	x.r = 0;
	x.v = (int)v;
	return x;
}

static struct Val MkReg(int r) {
	struct Val x;
	x.t = V_REG;
	x.r = (unsigned char)r;
	x.v = 0;
	return x;
}

static struct Val MkLocal(int n) {
	struct Val x;
	x.t = V_LOCAL;
	x.r = 0;
	x.v = n;
	return x;
}

/* A local that is in a register already comes from there */
static struct Val Simplify(struct Emit *e, struct Val v) {
	int i;
	if(v.t == V_LOCAL)
		for(i = 0; i < 8; i++)
			if(e->tag[i] == v.v) return MkReg(i);
	return v;
}

#define INLINED(n) ((n) >= ILOCAL)

static unsigned int LocalEA(int n) {
	return n == 0 ? EA_LOCAL0 : INLINED(n) ? EA_ILOCAL : EA_LOCAL;
}

/* The displacement that follows */
static void LocalDisp(struct Emit *e, int n) {
	if(INLINED(n)) w16(e, ((n - ILOCAL - e->sp) * 4) & 0xFFFF);
	else if(n) w16(e, n * 4);
}

/* move.l Dr,<local n> */
static void RegToLocal(struct Emit *e, int r, int n) {
	w16(e, (n == 0 ? 0x2480 : INLINED(n) ? 0x2740 : 0x2540) | r);
	LocalDisp(e, n);
}

/* Local variable n of the byte code that is being translated */
static struct Val LocalVal(struct Emit *e, int n) {
	return e->inl ? e->inl->bind[n] : MkLocal(n);
}

static int LocalNum(struct Emit *e, int n) {
	return e->inl ? e->inl->bind[n].v : n;
}

static int KnownNonNull(struct Emit *e, int n) {
	if(n < 0) return 0;
	if(n == 0 && e->thisSafe) return 1;
	if(INLINED(n)) return (e->nonNullIn >> (n - ILOCAL)) & 1;
	return n < 32 && ((e->nonNull >> n) & 1);
}

static void SetNonNull(struct Emit *e, int n) {
	if(INLINED(n)) e->nonNullIn |= 1UL << (n - ILOCAL);
	else if(n >= 0 && n < 32) e->nonNull |= 1UL << n;
}

/* opcode with a 32 bit source operand (move.l, add.l, cmp.l ... <v>,Dn) */
static void OpVal(struct Emit *e, unsigned int opcode, struct Val v) {
	switch(v.t) {
		case V_REG:
			w16(e, opcode | v.r);
			break;
		case V_CONST:
			w16(e, opcode | EA_IMM);
			w32(e, (unsigned long)(long)v.v);
			break;
		default:
			w16(e, opcode | LocalEA(v.v));
			LocalDisp(e, v.v);
			break;
	}
}

#define MOVE_L(r)  (0x2000 | ((r) << 9))      /* move.l <ea>,Dr */
#define MOVE_REG(e, from, to)  w16(e, MOVE_L(to) | (from))
#define MOVEQ(e, r, v)  w16(e, 0x7000 | ((r) << 9) | ((v) & 0xFF))

static void LoadInto(struct Emit *e, int r, struct Val v) {
	if(v.t == V_REG && v.r == r) return;
	if(v.t == V_CONST && v.v >= -128 && v.v <= 127)
		MOVEQ(e, r, v.v);
	else
		OpVal(e, MOVE_L(r), v);
}

/* Pushes a value onto the operand stack in memory */
static void PushMem(struct Emit *e, struct Val v) {
	if(v.t == V_CONST && v.v == 0)
		w16(e, 0x429B);                /* clr.l (a3)+ */
	else if(v.t == V_FHI) {
		w16(e, 0xF21B);                /* fmove.d FPn,(a3)+ */
		w16(e, 0x7400 | (v.r << 7));
	}
	else if(v.t == V_FLO)
		;                              /* (went with the high half) */
	else
		OpVal(e, 0x26C0, v);           /* move.l <v>,(a3)+ */
	if(++e->sp > JIT_FLUSHSLOTS) e->inlErr = 1;
}

/* subq.l #4,a3 */
static void DropMem(struct Emit *e) {
	w16(e, 0x598B);
	e->sp--;
}

/* Writes the lowest n operands to memory. Leaves the registers alone. */
static void FlushLow(struct Emit *e, int n) {
	int i;
	if(n > 0 && n < e->nvals && e->vals[n - 1].t == V_FHI) n++;
	for(i = 0; i < n; i++) PushMem(e, e->vals[i]);
	for(; i < e->nvals; i++) e->vals[i - n] = e->vals[i];
	e->nvals -= n;
}

static void Flush(struct Emit *e) {
	FlushLow(e, e->nvals);
}

static void Push(struct Emit *e, struct Val v) {
	if(e->nvals >= MAXVALS) {          /* cannot happen, see BeginOp() */
		e->err = 1;
		return;
	}
	e->vals[e->nvals++] = v;
}

static void PushReg(struct Emit *e, int r) {
	Push(e, MkReg(r));
}

static void FpToRegs(struct Emit *e, int f);

static struct Val Pop(struct Emit *e) {
	struct Val v;
	if(e->nvals > 0) {
		if(e->vals[e->nvals - 1].t == V_FLO) FpToRegs(e, e->vals[e->nvals - 1].r);
		v = Simplify(e, e->vals[--e->nvals]);
		if(v.t == V_REG) {
			if(e->busy & (1u << v.r)) e->shared |= 1u << v.r;
			e->busy |= 1u << v.r;
		}
		return v;
	}
	v = MkReg(AllocReg(e));
	w16(e, MOVE_L(v.r) | EA_POP);      /* move.l -(a3),Dr */
	e->pops++;
	e->sp--;
	return v;
}

/* Takes a value that nobody needs */
static void Drop(struct Emit *e) {
	if(!e->nvals) {
		DropMem(e);
		return;
	}
	if(e->vals[e->nvals - 1].t == V_FLO) FpToRegs(e, e->vals[e->nvals - 1].r);
	e->nvals--;
}

/* The value in a register, not to be changed */
static int ToReg(struct Emit *e, struct Val v) {
	int r;
	v = Simplify(e, v);
	if(v.t == V_REG) {
		e->busy |= 1u << v.r;
		return v.r;
	}
	r = AllocReg(e);
	LoadInto(e, r, v);
	if(v.t == V_LOCAL) e->tag[r] = v.v;
	return r;
}

/* The value in a register the byte code may change */
static int ToOwnReg(struct Emit *e, struct Val v) {
	int r, i, shared;
	if(v.t == V_REG) {
		shared = (e->shared >> v.r) & 1;
		for(i = 0; i < e->nvals; i++)
			if(e->vals[i].t == V_REG && e->vals[i].r == v.r) shared = 1;
		if(!shared) {
			unsigned int used = UsedRegs(e);
			int room = 0;
			if(e->tag[v.r] < 0) return v.r;
			/* keep the copy of the local if there is room for it */
			for(i = 0; i < 8; i++)
				if(!(used & (1u << i)) && e->tag[i] < 0) room = 1;
			if(!room) {
				e->tag[v.r] = -1;
				return v.r;
			}
		}
	}
	r = AllocReg(e);
	LoadInto(e, r, v);
	return r;
}

/* The most operands a byte code may want in registers */
static int Operands(int op) {
	switch(op) {
		case OP_LADD: case OP_LSUB: case OP_LMUL: case OP_LAND: case OP_LOR: case OP_LXOR:
		case OP_LCMP: case OP_LASTORE: case OP_DASTORE: case OP_AASTORE:
			return 4;
		case OP_PUTFIELD: case OP_IASTORE: case OP_FASTORE: case OP_BASTORE:
		case OP_CASTORE: case OP_SASTORE: case OP_LSHL: case OP_LSHR: case OP_LUSHR:
			return 3;
		default:
			return 2;
	}
}

/* FPU registers that hold values of the operand stack */
static unsigned int UsedFpRegs(struct Emit *e) {
	unsigned int m = e->fbusy;
	int i;
	for(i = 0; i < e->nvals; i++)
		if(e->vals[i].t == V_FHI) m |= 1u << e->vals[i].r;
	return m;
}

/* Start of a byte code: makes sure it finds enough registers. The longest
   templates need three besides their operands, lmul four. */
static void BeginOp(struct Emit *e, int op) {
	unsigned int m;
	int n, i, operands, limit = (op == OP_LMUL ? 4 : 5);
	e->busy = e->shared = 0;
	e->abusy = e->fbusy = 0;
	e->pops = 0;
	if(e->t->fpu) {
		/* a byte code takes up to three FPU registers */
		for(;;) {
			for(n = 0, m = UsedFpRegs(e); m; m &= m - 1) n++;
			if(n <= 5) break;
			FlushLow(e, 1);
		}
	}
	if(e->nvals > MAXVALS - 4) FlushLow(e, e->nvals - (MAXVALS - 4));
	if(e->nvals <= limit) return;
	operands = Operands(op);
	while(e->nvals > limit) {
		for(n = 0, m = UsedRegs(e); m; m &= m - 1) n++;
		for(i = e->nvals - 1; i >= 0 && i >= e->nvals - operands; i--)
			if(e->vals[i].t != V_REG) n++;
		if(n <= limit) break;
		FlushLow(e, 1);
	}
}

/* ------------------------------------------------- exits behind the code */

/* move.w #pc,d0 in the shortest form */
static void LoadPc(struct Emit *e, int pc) {
	if(pc <= 127)
		MOVEQ(e, 0, pc);
	else {
		w16(e, 0x303C);
		w16(e, pc);
	}
}

/* Leave to the interpreter at pc; the operand stack is in memory. The
   code block starts with a jump to the exit stub. */
static void EmitExit(struct Emit *e, int pc) {
	LoadPc(e, pc);
	w16(e, 0x6000);                    /* bra.w 0 */
	w16(e, (-e->pos) & 0xFFFF);
}

static void Patch16(struct Emit *e, int pos, int v) {
	e->buf[pos] = (unsigned char)(v >> 8);
	e->buf[pos + 1] = (unsigned char)v;
}

/* Branches whose target is not known yet: the displacement of each holds
   the position of the one before, *chain that of the last (0 = none) */
static void Chain(struct Emit *e, int cc, unsigned short *chain) {
	w16(e, 0x6000 | (cc << 8));        /* bcc.w */
	w16(e, *chain);
	*chain = (unsigned short)(e->pos - 2);
}

/* Their target is here */
static void PatchChain(struct Emit *e, unsigned short *chain) {
	int pos = *chain, next;
	while(pos && !e->err) {
		next = rd16u(e->buf + pos);
		Patch16(e, pos, e->pos - pos);
		pos = next;
	}
	*chain = 0;
}

/* The call through the VM's stub; the arguments are in memory */
static void EmitCall(struct Emit *e, int op, const struct JitCall *c, int pc) {
	w16(e, 0x227C); w32(e, c->ref);                          /* movea.l #ref,a1 */
	LoadPc(e, pc);
	if(op != OP_INVOKESTATIC) {
		w16(e, 0x222B); w16(e, (-4 * (c->args + 1)) & 0xFFFF);   /* move.l obj(a3),d1 */
	}
	w16(e, 0x4EB9); w32(e, e->t->callStub[op - OP_INVOKEVIRTUAL]);   /* jsr stub */
}

/* An inlined method that gives up: puts the arguments onto the operand
   stack, makes the call, brings back the registers and goes on behind the inlined code */
static void WriteCallStub(struct Emit *e, struct Stub *s) {
	int i;
	for(i = JIT_FLUSHSLOTS; i > 0; i--) {
		int k, used = 0;
		for(k = i; k <= JIT_FLUSHSLOTS; k++) used |= s->bail[k];
		if(!used) continue;
		PatchChain(e, &s->bail[i]);
		s->bail[i] = 1;                          /* (goes on with the next one) */
		w16(e, 0x598B);                          /* subq.l #4,a3 */
	}
	PatchChain(e, &s->bail[0]);
	e->sp = 0;
	for(i = 0; i < s->nargs; i++) PushMem(e, s->args[i]);
	EmitCall(e, s->callOp, &s->callInfo, s->pc);
	for(i = 0; i < 8; i++)
		if(s->tag[i] >= 0) OpVal(e, MOVE_L(i), MkLocal(s->tag[i]));
	for(i = 0; i < 2; i++)
		if(s->atag[i] >= 0) {
			OpVal(e, 0x2040 | (i << 9), MkLocal(s->atag[i]));   /* movea.l <local>,Ai */
			w16(e, 0x2050 | (i << 9) | i);                      /* movea.l (Ai),Ai */
		}
	w16(e, 0x6000);                              /* bra.w */
	w16(e, (s->cont - e->pos) & 0xFFFF);
}

/* Writes the pending stubs. Only where the code before does not fall through. */
static void WriteStubs(struct Emit *e) {
	int i, k, d;
	for(i = 0; i < e->nstubs && !e->err; i++) {
		struct Stub *s = &e->stubs[i];
		if(s->call) {
			WriteCallStub(e, s);
			continue;
		}
		if(!s->npos) continue;
		for(k = 0; k < s->npos; k++) {
			d = e->pos - s->pos[k];
			if(d > 32767) {
				e->err = 1;
				return;
			}
			e->buf[s->pos[k]] = (unsigned char)(d >> 8);
			e->buf[s->pos[k] + 1] = (unsigned char)d;
		}
		if(s->pops) {
			w16(e, 0x47EB);            /* lea pops*4(a3),a3: the values are still there */
			w16(e, s->pops * 4);
		}
		for(k = 0; k < s->nvals; k++) PushMem(e, s->vals[k]);
		EmitExit(e, s->pc);
	}
	e->nstubs = 0;
}

/* A new stub for this byte code. Call before the operands are popped. */
static struct Stub *NewStub(struct Emit *e, int pc) {
	struct Stub *s;
	int i;
	if(e->inl) return NULL;            /* see StubBranch() */
	if(e->nstubs >= MAXSTUBS) {
		int skip;
		w16(e, 0x6000);                /* bra.w over the stubs */
		skip = e->pos;
		w16(e, 0);
		WriteStubs(e);
		if(!e->err) {
			e->buf[skip] = (unsigned char)((e->pos - skip) >> 8);
			e->buf[skip + 1] = (unsigned char)(e->pos - skip);
		}
		e->nstubs = 0;
	}
	s = &e->stubs[e->nstubs++];
	s->pc = pc;
	s->call = NULL;
	s->pops = 0;
	s->npos = 0;
	s->nvals = e->nvals;
	for(i = 0; i < e->nvals; i++) s->vals[i] = e->vals[i];
	return s;
}

/* An inlined method gives up: the VM makes the whole call from the start.
   That only works as long as it has not changed anything. */
static void BailBranch(struct Emit *e, int cc) {
	if(e->effect || e->sp < 0 || e->sp > JIT_FLUSHSLOTS)
		e->inlErr = 1;
	else
		Chain(e, cc, &e->bail[e->sp]);
}

/* Branch to the stub. All operands from memory have to be popped, and the
   registers of the operands unchanged. */
static void StubBranch(struct Emit *e, struct Stub *s, int cc) {
	if(e->inl) {
		BailBranch(e, cc);
		return;
	}
	if(s->npos >= 4 || (s->npos && s->pops != e->pops)) {
		e->err = 1;
		return;
	}
	s->pops = e->pops;
	w16(e, 0x6000 | (cc << 8));        /* bcc.w stub */
	s->pos[s->npos++] = e->pos;
	w16(e, 0);
}

/* ------------------------------------------------------------- templates */

/* The local a value came from, or -1 */
static int LocalOf(struct Emit *e, struct Val v) {
	if(v.t == V_LOCAL) return v.v;
	if(v.t == V_REG) return e->tag[v.r];
	return -1;
}

/* Address of the object a reference points to, in A0 or A1 (returns 0 or
   1); null -> stub */
static int Deref(struct Emit *e, struct Val v, struct Stub *s) {
	int n, k;

	v = Simplify(e, v);
	n = LocalOf(e, v);

	if(n >= 0)
		for(k = 0; k < 2; k++)
			if(e->atag[k] == n) {
				e->abusy |= 1u << k;
				return k;
			}
	k = e->nextAddr;
	if(e->atag[k] >= 0 && e->atag[k ^ 1] < 0) k ^= 1;
	if(e->abusy & (1u << k)) k ^= 1;
	e->nextAddr = k ^ 1;
	e->abusy |= 1u << k;

	if(KnownNonNull(e, n))
		OpVal(e, 0x2040 | (k << 9), v);          /* movea.l <v>,Ak */
	else {
		int inReg = (v.t == V_REG);
		int r = ToReg(e, v);
		if(inReg) w16(e, 0x4A80 | r);            /* tst.l Dr (a load sets the flags) */
		StubBranch(e, s, CC_EQ);
		w16(e, 0x2040 | (k << 9) | r);           /* movea.l Dr,Ak */
		SetNonNull(e, n);
	}
	w16(e, 0x2050 | (k << 9) | k);               /* movea.l (Ak),Ak */
	e->atag[k] = n;
	return k;
}

/* Before local n changes: operands that still refer to it get its value */
static void KillLocal(struct Emit *e, int n) {
	int i, r = -1;
	for(i = 0; i < e->nvals; i++)
		if(e->vals[i].t == V_LOCAL && e->vals[i].v == n) {
			if(r < 0) r = ToReg(e, e->vals[i]);
			e->vals[i] = MkReg(r);
		}
	for(i = 0; i < 8; i++)
		if(e->tag[i] == n) e->tag[i] = -1;
	for(i = 0; i < 8; i++)
		if(e->ftag[i] >= 0 && (e->ftag[i] == n || e->ftag[i] == n - 1)) e->ftag[i] = -1;
	for(i = 0; i < 2; i++)
		if(e->atag[i] == n) e->atag[i] = -1;
	if(INLINED(n)) e->nonNullIn &= ~(1UL << (n - ILOCAL));
	else if(n < 32) e->nonNull &= ~(1UL << n);
	if(e->guardLocal == n) e->guardLocal = -1;
}

/* move.l <v>,n*4(a2) */
static void StoreLocal(struct Emit *e, int n, struct Val v) {
	KillLocal(e, n);
	if(v.t == V_CONST && v.v == 0) {
		OpVal(e, 0x4280, MkLocal(n));            /* clr.l */
		return;
	}
	if(v.t != V_CONST || (v.v >= -128 && v.v <= 127)) {
		int r = ToReg(e, v);
		RegToLocal(e, r, n);
		if(e->tag[r] < 0) e->tag[r] = n;
	}
	else {
		w16(e, (n == 0 ? 0x2480 : INLINED(n) ? 0x2740 : 0x2540) | EA_IMM);
		w32(e, (unsigned long)(long)v.v);
		LocalDisp(e, n);
	}
}

/* move.l <v>,disp(Ak) */
static void StoreMem(struct Emit *e, int k, int disp, struct Val v) {
	if(v.t == V_CONST && v.v == 0) {
		w16(e, 0x42A8 | k);                      /* clr.l disp(Ak) */
		w16(e, disp);
		return;
	}
	OpVal(e, 0x2140 | (k << 9), v);
	w16(e, disp);
}

/* ------------------------------------------------------------------- FPU */

/*
 * With an FPU (target->fpu) the results of double operations stay in FP0-FP7
 * until something else needs them; ftag[] tells which local a register
 * holds as well. Floats live in the data registers like an int, and only
 * go through the FPU for one operation. JitEnterStub sets the FPU to double
 * precision, so every result is rounded as Java wants it; float results are
 * rounded once more when they leave, which gives the same as rounding once.
 *
 * Only what every FPU from the 68881 to that of the 68060 has in hardware is
 * used: no fintrz, no fmovecr, no fsglmul.
 */
#define FP_MOVE 0x00
#define FP_SQRT 0x04
#define FP_NEG  0x1A
#define FP_DIV  0x20
#define FP_ADD  0x22
#define FP_MUL  0x23
#define FP_SUB  0x28
#define FP_CMP  0x38
#define FP_TST  0x3A

/* Formats of operands in memory */
#define FP_L 0x4000
#define FP_S 0x4400
#define FP_D 0x5400

/* An operand. S_PAIR: the halves are two values anywhere */
enum { S_FP, S_LOCAL, S_IMMS, S_IMMD, S_PAIR };

struct FpSrc {
	int kind;
	int n;                     /* S_FP: register, S_LOCAL: local */
	struct Val hi, lo;
};

static int AllocFp(struct Emit *e) {
	unsigned int used = UsedFpRegs(e);
	int i, r, found = -1;
	for(i = 0; i < 8; i++) {
		r = (e->nextFp + i) & 7;
		if(used & (1u << r)) continue;
		if(e->ftag[r] < 0) {
			found = r;
			break;
		}
		if(found < 0) found = r;
	}
	if(found < 0) {                              /* cannot happen, see BeginOp() */
		e->err = 1;
		return 0;
	}
	e->nextFp = (found + 1) & 7;
	e->ftag[found] = -1;
	e->fbusy |= 1u << found;
	return found;
}

static void PushFp(struct Emit *e, int f) {
	struct Val v = MkReg(f);
	v.t = V_FHI;
	Push(e, v);
	v.t = V_FLO;
	Push(e, v);
}

/* A double that a byte code wants in data registers after all: all values in
   FPf move to two of them */
static void FpToRegs(struct Emit *e, int f) {
	int h = AllocReg(e), l = AllocReg(e), i;
	w16(e, 0xF227); w16(e, 0x7400 | (f << 7));   /* fmove.d FPf,-(sp) */
	w16(e, MOVE_L(h) | 0x1F);                    /* move.l (sp)+,Dh */
	w16(e, MOVE_L(l) | 0x1F);
	for(i = 0; i < e->nvals; i++) {
		if(e->vals[i].r != f) continue;
		if(e->vals[i].t == V_FHI) e->vals[i] = MkReg(h);
		else if(e->vals[i].t == V_FLO) e->vals[i] = MkReg(l);
	}
	if(e->ftag[f] >= 0) {
		e->tag[h] = e->ftag[f];
		e->tag[l] = e->ftag[f] + 1;
	}
	e->fbusy |= 1u << f;                         /* (a stub may need it) */
	/* Pop() marks what the byte code takes */
	e->busy &= ~((1u << h) | (1u << l));
}

/* Takes the double on top if it is in an FPU register, else -1 */
static int PopFp(struct Emit *e) {
	int f;
	if(!e->nvals || e->vals[e->nvals - 1].t != V_FLO) return -1;
	f = e->vals[e->nvals - 1].r;
	e->nvals -= 2;
	e->fbusy |= 1u << f;
	return f;
}

/* Is the double a float as well? Then in *s, as bits */
static int FitsFloat(unsigned int hi, unsigned int lo, unsigned long *s) {
	int exp = (int)((hi >> 20) & 0x7FF);
	if(lo & 0x1FFFFFFF) return 0;
	if(!exp && !(hi & 0xFFFFF) && !lo) {
		*s = hi;
		return 1;
	}
	if(exp <= 1023 - 127 || exp >= 1023 + 128) return 0;
	*s = (hi & 0x80000000U) | ((unsigned int)(exp - 1023 + 127) << 23) | ((hi & 0xFFFFF) << 3) | (lo >> 29);
	return 1;
}

/* Takes the double on top; writes code only if it is in memory */
static struct FpSrc PopD(struct Emit *e) {
	struct FpSrc s;
	unsigned long bits;
	int n;

	s.n = PopFp(e);
	s.kind = S_FP;
	s.hi = s.lo = MkConst(0);
	if(s.n >= 0) return s;
	if(!e->nvals) {
		s.n = AllocFp(e);
		w16(e, 0xF223); w16(e, FP_D | (s.n << 7));   /* fmove.d -(a3),FPn */
		e->pops += 2;
		e->sp -= 2;
		return s;
	}
	s.lo = Pop(e);
	s.hi = Pop(e);
	if(s.lo.t == V_CONST && s.hi.t == V_CONST) {
		s.kind = S_IMMD;
		if(FitsFloat((unsigned int)s.hi.v, (unsigned int)s.lo.v, &bits)) {
			s.kind = S_IMMS;
			s.hi.v = (int)bits;
		}
		return s;
	}
	n = LocalOf(e, s.hi);                        /* (every local is in memory, too) */
	if(n >= 0 && LocalOf(e, s.lo) == n + 1) {
		s.kind = S_LOCAL;
		s.n = n;
	}
	else
		s.kind = S_PAIR;
	return s;
}

/* f<op>.d <s>,FPd. The first two values pushed for S_PAIR are its halves */
static void FpOp(struct Emit *e, int op, struct FpSrc *s, int d) {
	int ext = (d << 7) | op;
	switch(s->kind) {
		case S_FP:
			w16(e, 0xF200); w16(e, (s->n << 10) | ext);
			break;
		case S_LOCAL:
			w16(e, 0xF200 | LocalEA(s->n)); w16(e, FP_D | ext);
			LocalDisp(e, s->n);
			break;
		case S_IMMS:
			w16(e, 0xF23C); w16(e, FP_S | ext);
			w32(e, (unsigned long)(long)s->hi.v);
			break;
		case S_IMMD:
			w16(e, 0xF23C); w16(e, FP_D | ext);
			w32(e, (unsigned long)(long)s->hi.v);
			w32(e, (unsigned long)(long)s->lo.v);
			break;
		default:
			OpVal(e, 0x2F00, s->lo);             /* move.l <lo>,-(sp) */
			OpVal(e, 0x2F00, s->hi);
			w16(e, 0xF21F); w16(e, FP_D | ext);  /* f<op>.d (sp)+,FPd */
			break;
	}
}

/* May the byte code change FPf, which it has popped? */
static int OwnFp(struct Emit *e, int f) {
	unsigned int used = UsedFpRegs(e);
	int i;
	for(i = 0; i < e->nvals; i++)
		if(e->vals[i].t == V_FHI && e->vals[i].r == f) return 0;
	if(e->ftag[f] < 0) return 1;
	/* keep the copy of the local if there is room for it */
	for(i = 0; i < 8; i++)
		if(!(used & (1u << i)) && e->ftag[i] < 0) return 0;
	return 1;
}

/* The operand in an FPU register. own: the byte code changes it */
static int FpLoad(struct Emit *e, struct FpSrc *s, int own) {
	int d;
	if(s->kind == S_FP && (!own || OwnFp(e, s->n))) {
		if(own) e->ftag[s->n] = -1;
		return s->n;
	}
	d = AllocFp(e);
	FpOp(e, FP_MOVE, s, d);
	if(s->kind == S_LOCAL && !own) e->ftag[d] = s->n;
	return d;
}

/* f<op>.<format> <v>,FPd for an int or a float */
static void FpOpVal(struct Emit *e, int op, int format, struct Val v, int d) {
	unsigned int ea = v.t == V_REG ? v.r : v.t == V_CONST ? EA_IMM : LocalEA(v.v);
	w16(e, 0xF200 | ea);
	w16(e, format | (d << 7) | op);
	if(v.t == V_CONST) w32(e, (unsigned long)(long)v.v);
	else if(v.t == V_LOCAL) LocalDisp(e, v.v);
}

/* FPf as a float into a data register, on the operand stack */
static void PushFloat(struct Emit *e, int f) {
	int r = AllocReg(e);
	w16(e, 0xF200 | r); w16(e, 0x6400 | (f << 7));   /* fmove.s FPf,Dr */
	PushReg(e, r);
}

/* fmove.d FPf,<local n> */
static void StoreFp(struct Emit *e, int n, int f) {
	KillLocal(e, n);
	KillLocal(e, n + 1);
	w16(e, 0xF200 | LocalEA(n)); w16(e, 0x7400 | (f << 7));
	LocalDisp(e, n);
	e->ftag[f] = n;
}

/* The conditions of fbcc for iflt, ... behind fcmpg/dcmpg; NaN: the result is 1 */
static const unsigned char fpConditionG[6] = {
	0x01, 0x0E, 0x04, 0x0B, 0x0A, 0x05           /* eq ne olt uge ugt ole */
};
/* fcmpl/dcmpl; NaN: -1 */
static const unsigned char fpConditionL[6] = {
	0x01, 0x0E, 0x0C, 0x03, 0x02, 0x0D           /* eq ne ult oge ogt ule */
};
/* The same with the operands exchanged */
static const unsigned char fpSwapped[16] = {
	0x00, 0x01, 0x04, 0x05, 0x02, 0x03, 0x06, 0x07, 0x08, 0x09, 0x0C, 0x0D, 0x0A, 0x0B, 0x0E, 0x0F
};

/* fcmp FPs,FPd, where FCMP needs help, see fpCompareStub */
static void FpCompareFixed(struct Emit *e, int s, int d) {
	w16(e, 0xF200); w16(e, (s << 10) | (d << 7) | FP_CMP);
	w16(e, 0xF287); w16(e, 16);                  /* fbor.w behind it */
	w16(e, 0xF227); w16(e, 0x7400 | (d << 7));   /* fmove.d FPd,-(sp) */
	w16(e, 0xF227); w16(e, 0x7400 | (s << 7));
	w16(e, 0x4EB9); w32(e, e->t->fpCompareStub); /* jsr */
}

/* Compares the two operands of fcmpl, fcmpg, dcmpl, dcmpg. The other operands
   go to memory before if flush is set. Returns 1 if they were exchanged */
static int FpCompare(struct Emit *e, int op, int flush) {
	int d;
	if(op >= 0x97) {
		struct FpSrc b = PopD(e), a = PopD(e);
		if(flush) Flush(e);
		if(b.kind == S_IMMS && !b.hi.v) {
			FpOp(e, FP_TST, &a, 0);
			return 0;
		}
		if(e->t->fpCompareStub) {
			d = FpLoad(e, &a, 0);
			FpCompareFixed(e, FpLoad(e, &b, 0), d);
			return 0;
		}
		if(b.kind == S_FP && a.kind != S_FP) {
			FpOp(e, FP_CMP, &a, b.n);
			return 1;
		}
		d = FpLoad(e, &a, 0);
		FpOp(e, FP_CMP, &b, d);
	}
	else {
		struct Val b = Pop(e), a = Pop(e);
		if(flush) Flush(e);
		if(b.t == V_CONST && !b.v) {
			FpOpVal(e, FP_TST, FP_S, a, 0);
			return 0;
		}
		d = AllocFp(e);
		FpOpVal(e, FP_MOVE, FP_S, a, d);
		if(e->t->fpCompareStub) {
			int s = AllocFp(e);
			FpOpVal(e, FP_MOVE, FP_S, b, s);
			FpCompareFixed(e, s, d);
		}
		else
			FpOpVal(e, FP_CMP, FP_S, b, d);
	}
	return 0;
}

/* Byte codes that EmitFpu() translates */
static int IsFpuOp(int op) {
	switch(op) {
		case 0x62: case 0x63: case 0x66: case 0x67: case 0x6A: case 0x6B: case 0x6E: case 0x6F:
		case 0x77: case 0x86: case 0x87: case 0x8D: case 0x90:
		case 0x95: case 0x96: case 0x97: case 0x98:
			return 1;
	}
	return 0;
}

static void EmitFpu(struct Emit *e, int op) {
	int d, i, fop;

	switch(op) {
		case 0x62: case 0x66: case 0x6A: case 0x6E: {    /* fadd fsub fmul fdiv */
			struct Val b = Pop(e), a = Pop(e);
			fop = op == 0x62 ? FP_ADD : op == 0x66 ? FP_SUB : op == 0x6A ? FP_MUL : FP_DIV;
			d = AllocFp(e);
			FpOpVal(e, FP_MOVE, FP_S, a, d);
			FpOpVal(e, fop, FP_S, b, d);
			PushFloat(e, d);
			break;
		}
		case 0x63: case 0x67: case 0x6B: case 0x6F: {    /* dadd dsub dmul ddiv */
			struct FpSrc b = PopD(e), a = PopD(e);
			fop = op == 0x63 ? FP_ADD : op == 0x67 ? FP_SUB : op == 0x6B ? FP_MUL : FP_DIV;
			if((fop == FP_ADD || fop == FP_MUL) && b.kind == S_FP && OwnFp(e, b.n) &&
			   !(a.kind == S_FP && OwnFp(e, a.n) && e->ftag[a.n] < 0)) {
				struct FpSrc x = a;
				a = b;
				b = x;
			}
			d = FpLoad(e, &a, 1);
			FpOp(e, fop, &b, d);
			PushFp(e, d);
			break;
		}
		case 0x77: {                                     /* dneg */
			struct FpSrc a = PopD(e);
			d = (a.kind == S_FP && OwnFp(e, a.n)) ? a.n : AllocFp(e);
			e->ftag[d] = -1;
			FpOp(e, FP_NEG, &a, d);
			PushFp(e, d);
			break;
		}
		case 0x86: case 0x87: case 0x8D: {               /* i2f i2d f2d */
			struct Val a = Pop(e);
			d = AllocFp(e);
			FpOpVal(e, FP_MOVE, op == 0x8D ? FP_S : FP_L, a, d);
			if(op == 0x86) PushFloat(e, d);
			else PushFp(e, d);
			break;
		}
		case 0x90: {                                     /* d2f */
			struct FpSrc a = PopD(e);
			PushFloat(e, FpLoad(e, &a, 0));
			break;
		}
		default: {                                       /* fcmpl fcmpg dcmpl dcmpg */
			int swapped = FpCompare(e, op, 0);
			i = AllocReg(e);
			d = (op & 1) ? 0x0C : 0x04;                  /* less: with NaN for fcmpl, dcmpl */
			if(swapped) d = fpSwapped[d];
			w16(e, 0xF280 | d); w16(e, 14);              /* fbcc.w less */
			w16(e, 0xF281); w16(e, 6);                   /* fbeq.w equal */
			MOVEQ(e, i, 1);
			w16(e, 0x6006);                              /* bra.s done */
			MOVEQ(e, i, 0);                              /* equal */
			w16(e, 0x6002);                              /* bra.s done */
			MOVEQ(e, i, -1);                             /* less */
			PushReg(e, i);                               /* done */
			break;
		}
	}
}

/* Shift by a constant 1-31. op: 0 left, 1 arithmetic right, 2 logical right */
static void ShiftConst(struct Emit *e, int op, int r, int count) {
	static const unsigned int byImm[3] = { 0xE188, 0xE080, 0xE088 };
	static const unsigned int byReg[3] = { 0xE1A8, 0xE0A0, 0xE0A8 };

	if(op == 0 && count == 1) {
		w16(e, 0xD080 | (r << 9) | r);           /* add.l Dr,Dr */
		return;
	}
	if(count >= 16 && count < 25) {
		if(op == 0) {
			w16(e, 0x4840 | r);                  /* swap */
			w16(e, 0x4240 | r);                  /* clr.w */
		}
		else if(op == 1) {
			w16(e, 0x4840 | r);
			w16(e, 0x48C0 | r);                  /* ext.l */
		}
		else {
			w16(e, 0x4240 | r);
			w16(e, 0x4840 | r);
		}
		count -= 16;
	}
	if(count == 0) return;
	if(count <= 8)
		w16(e, byImm[op] | ((count & 7) << 9) | r);
	else {
		int t = AllocReg(e);
		MOVEQ(e, t, count);
		w16(e, byReg[op] | (t << 9) | r);
		e->busy &= ~(1u << t);
	}
}

/* 32x32 -> 32 bit multiplication Da = Da * Db with 68000 instructions */
static void Mul000(struct Emit *e, int a, int b) {
	int t = AllocReg(e), u = AllocReg(e);
	MOVE_REG(e, a, t);
	w16(e, 0x4840 | t);                          /* swap t         ; high(a) */
	w16(e, 0xC0C0 | (t << 9) | b);               /* mulu.w b,t     ; high(a) * low(b) */
	MOVE_REG(e, b, u);
	w16(e, 0x4840 | u);                          /* swap u         ; high(b) */
	w16(e, 0xC0C0 | (u << 9) | a);               /* mulu.w a,u     ; low(a) * high(b) */
	w16(e, 0xD040 | (t << 9) | u);               /* add.w u,t */
	w16(e, 0x4840 | t);
	w16(e, 0x4240 | t);                          /* t = cross products << 16 */
	w16(e, 0xC0C0 | (a << 9) | b);               /* mulu.w b,a     ; low(a) * low(b) */
	w16(e, 0xD080 | (a << 9) | t);               /* add.l t,a */
}

/* log2 of a power of two, else -1 */
static int Log2(unsigned int v) {
	int n = 0;
	if(!v || (v & (v - 1))) return -1;
	while(v >>= 1) n++;
	return n;
}

static struct Val EmitMul(struct Emit *e, struct Val a, struct Val b) {
	int ra, t, i, k;
	if(a.t == V_CONST) {
		struct Val x = a;
		a = b;
		b = x;
	}
	if(b.t == V_CONST) {
		unsigned int c = (unsigned int)b.v;
		if(c == 0) return b;
		if(c == 1) return a;
		i = Log2(c & (0u - c));                  /* c = m << i, m odd */
		c >>= i;
		if(c == 1) {
			ra = ToOwnReg(e, a);
			ShiftConst(e, 0, ra, i);
			return MkReg(ra);
		}
		/* m = 2^k + 1 or 2^k - 1: a shift and an add or sub */
		if((k = Log2(c - 1)) > 0 || (k = Log2(c + 1)) > 0) {
			t = ToReg(e, a);
			ra = AllocReg(e);
			MOVE_REG(e, t, ra);
			ShiftConst(e, 0, ra, k);
			w16(e, ((c - 1) == (1u << k) ? 0xD080 : 0x9080) | (ra << 9) | t);
			if(i) ShiftConst(e, 0, ra, i);
			return MkReg(ra);
		}
	}
	ra = ToOwnReg(e, a);
	if(e->t->cpu020) {
		OpVal(e, 0x4C00, MkReg(ToReg(e, b)));
		w16(e, 0x0800 | (ra << 12));             /* muls.l Db,Da */
	}
	else
		Mul000(e, ra, ToReg(e, b));
	return MkReg(ra);
}

/* a op b for iadd, isub, iand, ior, ixor */
static struct Val EmitBinary(struct Emit *e, int op, struct Val a, struct Val b) {
	unsigned int opcode;
	int ra;

	if(a.t == V_CONST && op != OP_ISUB) {
		struct Val x = a;
		a = b;
		b = x;
	}
	if(b.t == V_CONST) {
		if(op == OP_IAND) {
			if(b.v == -1) return a;
			if(b.v == 0) return b;
		}
		else if(b.v == 0) return a;
		if((op == OP_IADD || op == OP_ISUB) && b.v >= -8 && b.v <= 8) {
			int add = (op == OP_IADD) == (b.v > 0);
			int q = b.v < 0 ? -b.v : b.v;
			ra = ToOwnReg(e, a);
			w16(e, (add ? 0x5080 : 0x5180) | ((q & 7) << 9) | ra);  /* addq.l/subq.l */
			return MkReg(ra);
		}
		if(b.v >= -128 && b.v <= 127) b = MkReg(ToReg(e, b));
	}
	switch(op) {
		case OP_IADD: opcode = 0xD080; break;
		case OP_ISUB: opcode = 0x9080; break;
		case OP_IAND: opcode = 0xC080; break;
		case OP_IOR:  opcode = 0x8080; break;
		default:                                 /* eor.l only takes a register */
			b = MkReg(ToReg(e, b));
			ra = ToOwnReg(e, a);
			w16(e, 0xB180 | (b.r << 9) | ra);
			return MkReg(ra);
	}
	/* the other operand order may save a copy */
	if(op != OP_ISUB && b.t == V_REG && e->tag[b.r] < 0 && (a.t != V_REG || e->tag[a.r] >= 0)) {
		struct Val x = a;
		a = b;
		b = x;
	}
	ra = ToOwnReg(e, a);
	b = Simplify(e, b);
	OpVal(e, opcode | (ra << 9), b);
	return MkReg(ra);
}

/* idiv and irem with a constant power of two >= 2; other divisors: -1 */
static int EmitDivPow2(struct Emit *e, int isRem, struct Val a, int k) {
	int ra = ToOwnReg(e, a), t = ra;
	unsigned int mask = (1u << k) - 1;

	if(isRem) {
		t = AllocReg(e);
		MOVE_REG(e, ra, t);
	}
	else
		w16(e, 0x4A80 | ra);                     /* tst.l */
	/* round towards zero: negative values get mask added first */
	if(mask <= 8) {
		w16(e, 0x6A02);                          /* bpl.s +2 */
		w16(e, 0x5080 | ((mask & 7) << 9) | ra); /* addq.l #mask,Da */
	}
	else {
		w16(e, 0x6A06);                          /* bpl.s +6 */
		w16(e, 0x0680 | ra);                     /* addi.l #mask,Da */
		w32(e, mask);
	}
	if(!isRem) {
		ShiftConst(e, 1, ra, k);
		return ra;
	}
	w16(e, 0x0280 | ra);                         /* andi.l #~mask,Da */
	w32(e, ~(unsigned long)mask & 0xFFFFFFFFUL);
	w16(e, 0x9080 | (t << 9) | ra);              /* sub.l Da,t */
	return t;
}

/* Long shift by a constant 0-63. op as in ShiftConst */
static void EmitLongShift(struct Emit *e, int op, struct Val hi, struct Val lo, int count) {
	int h, l, t;
	if(count == 0) {
		Push(e, hi);
		Push(e, lo);
		return;
	}
	if(count >= 32) {
		if(op == 0) {
			l = ToOwnReg(e, lo);
			if(count > 32) ShiftConst(e, 0, l, count - 32);
			PushReg(e, l);
			Push(e, MkConst(0));
			return;
		}
		h = ToOwnReg(e, hi);
		if(op == 1) {
			t = AllocReg(e);                     /* sign */
			MOVE_REG(e, h, t);
			w16(e, 0xD080 | (t << 9) | t);       /* add.l t,t */
			w16(e, 0x9180 | (t << 9) | t);       /* subx.l t,t */
			PushReg(e, t);
		}
		else
			Push(e, MkConst(0));
		if(count > 32) ShiftConst(e, op, h, count - 32);
		PushReg(e, h);
		return;
	}
	h = ToOwnReg(e, hi);
	l = ToOwnReg(e, lo);
	if(op == 0 && count == 1) {
		w16(e, 0xD080 | (l << 9) | l);           /* add.l l,l */
		w16(e, 0xD180 | (h << 9) | h);           /* addx.l h,h */
	}
	else {
		/* bits that move from one half into the other */
		t = AllocReg(e);
		if(op == 0) {
			MOVE_REG(e, l, t);
			ShiftConst(e, 2, t, 32 - count);
			ShiftConst(e, 0, l, count);
			ShiftConst(e, 0, h, count);
			w16(e, 0x8080 | (h << 9) | t);       /* or.l t,h */
		}
		else {
			MOVE_REG(e, h, t);
			ShiftConst(e, 0, t, 32 - count);
			ShiftConst(e, 2, l, count);
			ShiftConst(e, op, h, count);
			w16(e, 0x8080 | (l << 9) | t);       /* or.l t,l */
		}
	}
	PushReg(e, h);
	PushReg(e, l);
}

/* The address of an array element: checks the array and the index, returns
   the address register (0/1) and the extension word for d8(An,Xn). keep: the
   byte code may still be left through the stub afterwards, which needs the index */
static int EmitElement(struct Emit *e, struct Val arr, struct Val idx, int shift,
                       struct Stub *s, unsigned int *ext, int keep) {
	int k, ri;

	ri = ToReg(e, idx);
	k = Deref(e, arr, s);
	w16(e, 0xB0A8 | (ri << 9) | k);              /* cmp.l length(Ak),Di */
	w16(e, e->t->arrayLengthOffset);
	StubBranch(e, s, CC_HS);                     /* unsigned: also index < 0 */
	if(shift && e->t->cpu020)
		*ext = (ri << 12) | 0x0800 | (shift << 9);
	else {
		if(shift) {
			if(keep) {
				idx = MkReg(ri);
				ri = AllocReg(e);
				LoadInto(e, ri, idx);
			}
			else ri = ToOwnReg(e, MkReg(ri));
			while(shift-- > 0) w16(e, 0xD080 | (ri << 9) | ri);   /* add.l Di,Di */
		}
		*ext = (ri << 12) | 0x0800;
	}
	*ext |= e->t->arrayDataOffset & 0xFF;
	return k;
}

/* A short branch forward, and its target */
static int Skip(struct Emit *e, int cc) {
	w16(e, 0x6000 | (cc << 8));
	return e->pos;
}

static void SkipTo(struct Emit *e, int from) {
	if(!e->err) e->buf[from - 1] = (unsigned char)(e->pos - from);
}

/* aastore: may the object in Dr be stored in the array at Ak? If not, the
   interpreter makes the exception. Needs the other address register. */
static void StoreCheck(struct Emit *e, int k, int r, struct Stub *s) {
	int m = k ^ 1, t = AllocReg(e), any, null, same;

	e->abusy |= 1u << m;
	e->atag[m] = -1;
	w16(e, 0x2050 | (m << 9) | k);               /* movea.l (Ak),Am */
	w16(e, 0x2050 | (m << 9) | m);               /* movea.l (Am),Am: the class of the array */
	w16(e, 0x4AA8 | m);                          /* tst.l storeAny(Am) */
	w16(e, e->t->storeAnyOffset);
	any = Skip(e, CC_NE);
	w16(e, 0x4A80 | r);                          /* tst.l Dr */
	null = Skip(e, CC_EQ);
	w16(e, 0x2040 | (m << 9) | r);               /* movea.l Dr,Am */
	w16(e, 0x2050 | (m << 9) | m);               /* movea.l (Am),Am */
	w16(e, 0x2010 | (t << 9) | m);               /* move.l (Am),Dt: the class of the object */
	w16(e, 0x2050 | (m << 9) | k);
	w16(e, 0x2050 | (m << 9) | m);
	w16(e, 0xB0A8 | (t << 9) | m);               /* cmp.l storePass(Am),Dt */
	w16(e, e->t->storePassOffset);
	same = Skip(e, CC_EQ);
	w16(e, 0x2F00 | t);                          /* move.l Dt,-(sp) */
	w16(e, 0x4850 | m);                          /* pea (Am) */
	w16(e, 0x4EB9); w32(e, e->t->storeStub);     /* jsr storeStub */
	w16(e, 0x504F);                              /* addq.w #8,sp (keeps the flags) */
	StubBranch(e, s, CC_EQ);
	SkipTo(e, any);
	SkipTo(e, null);
	SkipTo(e, same);
}

/* Sign extends the low byte or word of a register */
static void ExtendByte(struct Emit *e, int r) {
	if(e->t->cpu020)
		w16(e, 0x49C0 | r);                      /* extb.l */
	else {
		w16(e, 0x4880 | r);                      /* ext.w */
		w16(e, 0x48C0 | r);                      /* ext.l */
	}
}

/* Adds a fixup for a 16 bit word at the current position */
static void AddFixup(struct Emit *e, int target, int abs) {
	if(target < 0 || target >= e->codeLength || e->nfix >= e->maxfix) {
		e->err = 1;
		return;
	}
	e->fix[e->nfix].pos = e->pos;
	e->fix[e->nfix].target = target;
	e->fix[e->nfix].abs = abs;
	e->fix[e->nfix].exit = 0;
	e->nfix++;
	w16(e, 0);
}

/* Compares a and b, returns the condition of the branch. flush: writes the
   other operands to memory before */
static int CompareFlags(struct Emit *e, int cc, struct Val a, struct Val b, int flush) {
	int ra, pos;
	if(a.t == V_CONST && b.t != V_CONST) {
		struct Val x = a;
		a = b;
		b = x;
		switch(cc) {
			case CC_LT: cc = CC_GT; break;
			case CC_GT: cc = CC_LT; break;
			case CC_LE: cc = CC_GE; break;
			case CC_GE: cc = CC_LE; break;
		}
	}
	a = Simplify(e, a);
	ra = ToReg(e, a);
	if(b.t == V_CONST && b.v == 0) {
		pos = e->pos;
		if((e->nvals == 0 || !flush) && a.t == V_LOCAL) pos = -1;    /* the load set the flags */
		if(flush) Flush(e);
		if(pos >= 0) w16(e, 0x4A80 | ra);        /* tst.l Da */
	}
	else {
		if(b.t == V_CONST && b.v >= -128 && b.v <= 127) b = MkReg(ToReg(e, b));
		b = Simplify(e, b);
		if(flush) Flush(e);
		OpVal(e, 0xB080 | (ra << 9), b);         /* cmp.l <b>,Da */
	}
	return cc;
}

static void EmitCompare(struct Emit *e, int cc, struct Val a, struct Val b, int target) {
	cc = CompareFlags(e, cc, a, b, 1);
	w16(e, 0x6000 | (cc << 8));
	AddFixup(e, target, 0);
}

/* The branch condition of ifeq..ifle and if_icmpeq..if_icmple (op - first) */
static const unsigned char condition[6] = { CC_EQ, CC_NE, CC_LT, CC_GE, CC_GT, CC_LE };

/*
 * Byte codes that native code hands to target->opStub (long multiply,
 * divide and shifts, float and double, object creation, type checks,
 * monitors, athrow, and ldc and fields whose constant pool entry is not
 * resolved yet).
 */
static int IsHelperOp(int op) {
	switch(op) {
		case 0x12: case 0x13: case 0x14:             /* ldc, ldc_w, ldc2_w */
		case 0xB2: case 0xB3: case 0xB4: case 0xB5:  /* fields not resolved yet */
		case 0xC5:                                   /* multianewarray */
		case 0x69: case 0x6D: case 0x71:             /* lmul ldiv lrem */
		case 0x72: case 0x73:                        /* frem drem */
		case 0x79: case 0x7B: case 0x7D:             /* lshl lshr lushr */
		case 0x89: case 0x8A: case 0x8C: case 0x8F:  /* l2f l2d f2l d2l */
		case 0xBB: case 0xBC: case 0xBD:             /* new newarray anewarray */
		case 0xBF: case 0xC0: case 0xC1:             /* athrow checkcast instanceof */
		case 0xC2: case 0xC3:                        /* monitorenter monitorexit */
			return 1;
	}
	return 0;
}

/* Slots of the result of the byte codes that have a mathStub */
static int MathResult(int op) {
	if(op < 0x86) return 1 + (op & 1);           /* fadd dadd ... */
	return (op == 0x87 || op == 0x8D) ? 2 : 1;   /* i2d f2d */
}

static void CallMath(struct Emit *e, unsigned long stub, int result) {
	Flush(e);
	w16(e, 0x4EB9); w32(e, stub);                /* jsr stub */
	ForgetRegs(e);
	PushReg(e, 1);
	if(result == 2) PushReg(e, 2);
}

/*
 * Direct entry: called by the call stubs (jsr) with the registers of the
 * caller. Creates the frame of the method behind the arguments:
 *   arguments (on the caller's operand stack) = first locals,
 *   other locals, struct MethodFrame, operand stack
 */
static int EmitDirectEntry(struct Emit *e) {
	const struct JitTarget *t = e->t;
	int extra = t->maxLocals - t->argSlots;
	long size = extra * 4L + JIT_FRAME_SIZE + (t->maxStack + 2) * 4L;
	int fail, start, k;

	if(!t->method || extra < 0 || size > 0x6000 || t->argSlots > 255) return -1;

	fail = e->pos;
	w16(e, 0x4EF9); w32(e, t->noRoomStub);       /* jmp noRoomStub */
	start = e->pos;
	w16(e, 0x4AAC); w16(e, JIT_FRAME_HANDLE);    /* tst.l ownHandle(a4): caller in the frame area? */
	w16(e, 0x6600 | ((fail - e->pos - 2) & 0xFF)); /* bne.s fail */
	w16(e, 0x41EB);                              /* lea size(a3),a0 */
	e->frameSize = e->pos;
	w16(e, (unsigned int)size);
	w16(e, 0xB1EE); w16(e, JIT_THREAD_LIMIT);    /* cmpa.l frameLimit(a6),a0 */
	w16(e, 0x6200 | ((fail - e->pos - 2) & 0xFF)); /* bhi.s fail */
	w16(e, 0x5680);                              /* addq.l #3,d0 */
	w16(e, 0x2940); w16(e, JIT_FRAME_PC);        /* move.l d0,pc(a4) */
	if(t->argSlots) {
		w16(e, 0x45EB); w16(e, (-4 * t->argSlots) & 0xFFFF);  /* lea -args*4(a3),a2 */
	}
	else
		w16(e, 0x244B);                          /* movea.l a3,a2 */
	w16(e, 0x7200);                              /* moveq #0,d1 */
	if(extra <= 8)
		for(k = 0; k < extra; k++) w16(e, 0x26C1);   /* move.l d1,(a3)+ */
	else {
		w16(e, 0x303C); w16(e, extra - 1);       /* move.w #extra-1,d0 */
		w16(e, 0x26C1);                          /* 1: move.l d1,(a3)+ */
		w16(e, 0x51C8); w16(e, 0xFFFC);          /* dbra d0,1b */
	}
	/* struct MethodFrame, see runtime.h */
	w16(e, 0x26FC); w32(e, t->method);           /* runningMethod */
	w16(e, 0x26CC);                              /* prev = a4 */
	w16(e, 0x26C1);                              /* ownHandle = NULL */
	w16(e, 0x7001);                              /* moveq #1,d0 */
	w16(e, 0x26C0);                              /* flags = METHODFRAME_FLAG_RETURN */
	w16(e, 0x26C1);                              /* pc = 0 */
	w16(e, 0x303C); w16(e, t->maxLocals);        /* move.w #maxLocals,d0 */
	w16(e, 0x26C0);                              /* localSize */
	w16(e, 0x303C); w16(e, t->maxStack + 2);
	w16(e, 0x26C0);                              /* stackSize */
	w16(e, 0x26C1);                              /* stackPointer = 0 */
	w16(e, 0x26CA);                              /* locals = a2 */
	w16(e, 0x43EB); w16(e, 12);                  /* lea 12(a3),a1 */
	w16(e, 0x26C9);                              /* stack = a1 */
	w16(e, 0x26CC);                              /* caller = a4 */
	w16(e, 0x26C8);                              /* end = a0 */
	w16(e, 0x49EB); w16(e, (-JIT_FRAME_SIZE) & 0xFFFF);  /* lea -48(a3),a4 */
	w16(e, 0x2D4C); w16(e, JIT_THREAD_FRAME);    /* move.l a4,currentFrame(a6) */
	if(t->syncStub) {
		if(t->syncClass) {
			w16(e, 0x207C); w32(e, t->syncClass);    /* movea.l #class,a0 */
		}
		else
			w16(e, 0x2052);                          /* movea.l (a2),a0 */
		w16(e, 0x4EB9); w32(e, t->syncStub);         /* jsr syncStub */
	}
	return start;
}

/* Room for inlined methods in short ones; long ones never need their 64
   bytes of native code per byte */
#define INLINEROOM 2048

int JitCodeEstimate(int codeLength) {
	long n = 256 + 64L * codeLength + INLINEROOM;
	if(n > JIT_MAXCODE) n = JIT_MAXCODE;
	return (int)n;
}

int JitScratchSize(int codeLength) {
	return MAXSTUBS * (int)sizeof(struct Stub) +
	       (codeLength / 3 + 1) * (int)sizeof(struct Fixup) + 3 * codeLength;
}

/* Marks the targets of all branches; also finds out whether "this" is
   ever overwritten. Returns 0 if the byte code is not valid. */
static int FindLabels(struct Emit *e, const unsigned char *code, unsigned char *label) {
	int pc, len, op, k, t, codeLength = e->codeLength;

	for(pc = 0; pc < codeLength; pc += len) {
		const unsigned char *p = code + pc;
		len = InsnLength(code, codeLength, pc);
		if(!len) return 0;
		op = *p;
		if((op >= OP_IFEQ && op <= OP_GOTO) || op == 0xA8 || op == OP_IFNULL || op == OP_IFNONNULL) {
			t = pc + rd16s(p + 1);
			if(t < 0 || t >= codeLength) return 0;
			label[t] = 1;
		}
		else if(op == OP_TABLESWITCH || op == OP_LOOKUPSWITCH) {
			const unsigned char *b = p + 1 + (3 - (pc & 3));
			int n = (op == OP_TABLESWITCH) ? (int)(rd32s(b + 8) - rd32s(b + 4) + 1) : (int)rd32s(b + 4);
			for(k = -1; k < n; k++) {
				if(k < 0) t = pc + (int)rd32s(b);
				else if(op == OP_TABLESWITCH) t = pc + (int)rd32s(b + 12 + 4 * k);
				else t = pc + (int)rd32s(b + 12 + 8 * k);
				if(t < 0 || t >= codeLength) return 0;
				label[t] = 1;
			}
		}
		else if((op >= OP_ISTORE && op <= OP_ASTORE && p[1] == 0) || op == OP_ISTORE_0 ||
		        op == OP_LSTORE_0 || op == OP_FSTORE_0 || op == OP_DSTORE_0 || op == OP_ASTORE_0 ||
		        op == OP_WIDE)
			e->thisSafe = 0;
	}
	return 1;
}

/*
 * The byte codes that only work on operands, locals, fields and arrays; n =
 * number of the local variable. Returns 0, before anything is popped, for
 * those that need more: branches, calls, helpers.
 */
static int EmitOp(struct Emit *e, const unsigned char *code, int pc, int op, int wide, int n) {
	const struct JitTarget *target = e->t;
	const unsigned char *p = code + pc;
	struct Val a, b;
	int i;

	switch(op) {
		case OP_NOP:
			break;

		case OP_ACONST_NULL:
		case OP_FCONST_0:
			Push(e, MkConst(0));
			break;

		case 0x02: case 0x03: case 0x04: case 0x05: case 0x06: case 0x07: case 0x08:
			Push(e, MkConst((long)op - 3));  /* iconst_m1 .. iconst_5 */
			break;

		case OP_LCONST_0:
		case OP_LCONST_1:
			Push(e, MkConst(0));
			Push(e, MkConst(op - OP_LCONST_0));
			break;

		case OP_FCONST_1:
			Push(e, MkConst(0x3F800000L));
			break;

		case OP_FCONST_2:
			Push(e, MkConst(0x40000000L));
			break;

		case OP_DCONST_0:
		case OP_DCONST_1:
			Push(e, MkConst(op == OP_DCONST_1 ? 0x3FF00000L : 0));
			Push(e, MkConst(0));
			break;

		case OP_BIPUSH:
			Push(e, MkConst((long)(signed char)p[1]));
			break;

		case OP_SIPUSH:
			Push(e, MkConst((long)rd16s(p + 1)));
			break;

		case 0x1A: case 0x1B: case 0x1C: case 0x1D: n = op - 0x1A; goto load1; /* iload_n */
		case 0x22: case 0x23: case 0x24: case 0x25: n = op - 0x22; goto load1;  /* fload_n */
		case 0x2A: case 0x2B: case 0x2C: case 0x2D: n = op - 0x2A; /* fall through */
		case OP_ILOAD: case OP_FLOAD: case OP_ALOAD:
		load1:
			Push(e, Simplify(e, LocalVal(e, n)));
			break;

		case 0x1E: case 0x1F: case 0x20: case 0x21: n = op - 0x1E; goto load2;  /* lload_n */
		case 0x26: case 0x27: case 0x28: case 0x29: n = op - 0x26; /* fall through */
		case OP_LLOAD: case OP_DLOAD:
		load2:
			if(target->fpu && LocalVal(e, n).t == V_LOCAL && (op == OP_DLOAD || op >= OP_DLOAD_0)) {
				struct Val v = LocalVal(e, n);
				for(i = 0; i < 8 && e->ftag[i] != v.v; i++);
				if(i < 8 && LocalVal(e, n + 1).t == V_LOCAL && LocalVal(e, n + 1).v == v.v + 1) {
					PushFp(e, i);
					break;
				}
			}
			Push(e, Simplify(e, LocalVal(e, n)));
			Push(e, Simplify(e, LocalVal(e, n + 1)));
			break;

		case 0x3B: case 0x3C: case 0x3D: case 0x3E: n = op - 0x3B; goto store1; /* istore_n */
		case 0x43: case 0x44: case 0x45: case 0x46: n = op - 0x43; goto store1; /* fstore_n */
		case 0x4B: case 0x4C: case 0x4D: case 0x4E: n = op - 0x4B; /* fall through */
		case OP_ISTORE: case OP_FSTORE: case OP_ASTORE:
		store1:
			a = Pop(e);
			StoreLocal(e, LocalNum(e, n), a);
			break;

		case 0x3F: case 0x40: case 0x41: case 0x42: n = op - 0x3F; goto store2; /* lstore_n */
		case 0x47: case 0x48: case 0x49: case 0x4A: n = op - 0x47; /* fall through */
		case OP_LSTORE: case OP_DSTORE:
		store2:
			if((i = PopFp(e)) >= 0) {
				if(LocalNum(e, n + 1) == LocalNum(e, n) + 1) {
					StoreFp(e, LocalNum(e, n), i);
					break;
				}
				PushFp(e, i);
			}
			b = Pop(e);
			a = Pop(e);
			/* a may be the local that b overwrites (lload n; lstore n+1) */
			if(a.t == V_LOCAL) a = MkReg(ToReg(e, a));
			StoreLocal(e, LocalNum(e, n + 1), b);
			StoreLocal(e, LocalNum(e, n), a);
			break;

		case OP_POP2:
			if(e->nvals == 0) {
				w16(e, 0x518B);              /* subq.l #8,a3 */
				e->sp -= 2;
				break;
			}
			if(PopFp(e) >= 0) break;
			e->nvals--;
			/* fall through */
		case OP_POP:
			Drop(e);
			break;

		case OP_DUP:
			a = Pop(e);
			Push(e, a); Push(e, a);
			break;

		case OP_DUP_X1: {                    /* a b -> b a b */
			b = Pop(e); a = Pop(e);
			Push(e, b); Push(e, a); Push(e, b);
			break;
		}

		case OP_DUP2:                        /* a b -> a b a b */
			if((i = PopFp(e)) >= 0) {
				PushFp(e, i); PushFp(e, i);
				break;
			}
			b = Pop(e); a = Pop(e);
			Push(e, a); Push(e, b); Push(e, a); Push(e, b);
			break;

		case OP_DUP_X2: {                    /* a b c -> c a b c */
			struct Val c = Pop(e);
			b = Pop(e); a = Pop(e);
			Push(e, c); Push(e, a); Push(e, b); Push(e, c);
			break;
		}

		case OP_DUP2_X1: {                   /* a b c -> b c a b c */
			struct Val c = Pop(e);
			b = Pop(e); a = Pop(e);
			Push(e, b); Push(e, c); Push(e, a); Push(e, b); Push(e, c);
			break;
		}

		case OP_DUP2_X2: {                   /* a b c d -> c d a b c d */
			struct Val d = Pop(e), c = Pop(e);
			b = Pop(e); a = Pop(e);
			Push(e, c); Push(e, d); Push(e, a); Push(e, b); Push(e, c); Push(e, d);
			break;
		}

		case OP_SWAP:                        /* a b -> b a */
			b = Pop(e); a = Pop(e);
			Push(e, b); Push(e, a);
			break;

		case OP_IADD: case OP_ISUB: case OP_IAND: case OP_IOR: case OP_IXOR:
			b = Pop(e); a = Pop(e);
			Push(e, EmitBinary(e, op, a, b));
			break;

		case OP_INEG:
			i = ToOwnReg(e, Pop(e));
			w16(e, 0x4480 | i);              /* neg.l */
			PushReg(e, i);
			break;

		case OP_ISHL: case OP_ISHR: case OP_IUSHR: {
			int kind = (op == OP_ISHL) ? 0 : (op == OP_ISHR) ? 1 : 2;
			b = Pop(e); a = Pop(e);
			if(b.t == V_CONST) {
				if((b.v & 31) == 0) {
					Push(e, a);
					break;
				}
				i = ToOwnReg(e, a);
				ShiftConst(e, kind, i, b.v & 31);
			}
			else {
				static const unsigned int byReg[3] = { 0xE1A8, 0xE0A0, 0xE0A8 };
				int c = ToOwnReg(e, b), m;
				i = ToOwnReg(e, a);
				m = AllocReg(e);
				MOVEQ(e, m, 31);
				w16(e, 0xC080 | (c << 9) | m);   /* and.l #31,Dc */
				w16(e, byReg[kind] | (c << 9) | i);
			}
			PushReg(e, i);
			break;
		}

		case OP_IMUL:
			b = Pop(e); a = Pop(e);
			Push(e, EmitMul(e, a, b));
			break;

		case OP_IDIV:
		case OP_IREM: {
			struct Stub *s;
			int isRem = (op == OP_IREM), k, r, c = 0;

			if(e->nvals > 0 && e->vals[e->nvals - 1].t == V_CONST) c = e->vals[e->nvals - 1].v;
			if((k = Log2((unsigned int)c)) > 0 && k < 31) {
				Pop(e);
				a = Pop(e);
				PushReg(e, EmitDivPow2(e, isRem, a, k));
				break;
			}
			if(!target->cpu020 && (e->inl || !(isRem ? target->iremHelper : target->idivHelper))) {
				return 0;
			}
			if(!target->cpu020) {
				/* a C function: operands in D1 and D0 */
				Flush(e);
				s = NewStub(e, pc);
				w16(e, 0x2223);                  /* move.l -(a3),d1 */
				e->pops = 1;
				if(!c) StubBranch(e, s, CC_EQ);
				w16(e, 0x2F01);                  /* move.l d1,-(sp) */
				w16(e, 0x2F23);                  /* move.l -(a3),-(sp) */
				w16(e, 0x4EB9);                  /* jsr helper */
				w32(e, isRem ? target->iremHelper : target->idivHelper);
				w16(e, 0x508F);                  /* addq.l #8,sp */
				ForgetRegs(e);
				PushReg(e, 0);
				break;
			}
			s = NewStub(e, pc);
			b = Pop(e); a = Pop(e);
			r = ToReg(e, b);
			if(!c) {
				/* division by zero: the interpreter raises the exception */
				w16(e, 0x4A80 | r);              /* tst.l */
				StubBranch(e, s, CC_EQ);
			}
			/* MIN_VALUE / -1 overflows: the 68020 leaves the registers
			   unchanged, which gives the Java results (MIN_VALUE, 0) */
			i = ToOwnReg(e, a);
			if(isRem) {
				k = AllocReg(e);
				MOVEQ(e, k, 0);
				w16(e, 0x4C40 | r); w16(e, 0x0800 | (i << 12) | k);  /* divsl.l Db,Dk:Da */
				i = k;
			}
			else {
				w16(e, 0x4C40 | r); w16(e, 0x0800 | (i << 12) | i);  /* divs.l Db,Da */
			}
			PushReg(e, i);
			break;
		}

		case OP_IINC: {
			long d = wide ? (long)rd16s(p + 4) : (long)(signed char)p[2];
			int r = -1, q;
			if(d == 0) break;
			n = LocalNum(e, n);
			/* operands that hold the old value */
			for(i = 0; i < e->nvals; i++)
				if(e->vals[i].t == V_LOCAL && e->vals[i].v == n) {
					KillLocal(e, n);
					break;
				}
			for(i = 0; i < 8; i++)
				if(e->tag[i] == n && !(UsedRegs(e) & (1u << i))) r = i;
			KillLocal(e, n);
			q = (d >= -8 && d <= 8) ? (d > 0 ? 0x5080 | (((int)d & 7) << 9) : 0x5180 | (((int)-d & 7) << 9)) : 0x0680;
			if(r >= 0) {
				/* in a register and in memory */
				w16(e, q | r);
				if(q == 0x0680) w32(e, (unsigned long)d);
				RegToLocal(e, r, n);
				e->tag[r] = n;
			}
			else {
				w16(e, q | LocalEA(n));
				if(q == 0x0680) w32(e, (unsigned long)d);
				LocalDisp(e, n);
			}
			break;
		}

		case OP_I2L:                             /* a -> sign(a) a */
			a = Pop(e);
			if(a.t == V_CONST)
				Push(e, MkConst(a.v < 0 ? -1 : 0));
			else {
				i = ToReg(e, a);
				a = MkReg(i);
				n = AllocReg(e);
				MOVE_REG(e, i, n);
				w16(e, 0xD080 | (n << 9) | n);   /* add.l Dn,Dn  ; X = sign */
				w16(e, 0x9180 | (n << 9) | n);   /* subx.l Dn,Dn ; 0 or -1 */
				PushReg(e, n);
			}
			Push(e, a);
			break;

		case OP_L2I:                             /* hi lo -> lo */
			a = Pop(e);
			Drop(e);
			Push(e, a);
			break;

		case OP_I2B:
			i = ToOwnReg(e, Pop(e));
			ExtendByte(e, i);
			PushReg(e, i);
			break;

		case OP_I2C:
			i = ToOwnReg(e, Pop(e));
			w16(e, 0x0280 | i); w32(e, 0xFFFF);  /* andi.l #$ffff,Di */
			PushReg(e, i);
			break;

		case OP_I2S:
			i = ToOwnReg(e, Pop(e));
			w16(e, 0x48C0 | i);                  /* ext.l */
			PushReg(e, i);
			break;

		case OP_LDC:
		case OP_LDC_W:
		case OP_LDC2_W: {
			unsigned long v[2];
			int idx = (op == OP_LDC) ? p[1] : (int)rd16u(p + 1);
			if(!target->resolveConst || !(i = target->resolveConst(e->ctx, idx, v)))
				return 0;
			Push(e, MkConst((long)v[0]));
			if(i == 2) Push(e, MkConst((long)v[1]));
			break;
		}

		case OP_IALOAD: case OP_FALOAD: case OP_AALOAD:
		case OP_BALOAD: case OP_CALOAD: case OP_SALOAD:
		case OP_LALOAD: case OP_DALOAD: {
			struct Stub *s = NewStub(e, pc);
			unsigned int ext;
			int k;
			b = Pop(e); a = Pop(e);
			k = EmitElement(e, a, b, (op == OP_BALOAD) ? 0 : (op == OP_CALOAD || op == OP_SALOAD) ? 1 :
			                (op == OP_LALOAD || op == OP_DALOAD) ? 3 : 2, s, &ext, 0);
			if(op == OP_DALOAD && target->fpu && !e->inl) {
				i = AllocFp(e);
				w16(e, 0xF230 | k); w16(e, FP_D | (i << 7)); w16(e, ext);   /* fmove.d d(Ak,Di.l),FPi */
				PushFp(e, i);
				break;
			}
			i = AllocReg(e);
			switch(op) {
				case OP_BALOAD:
					w16(e, 0x1030 | (i << 9) | k); w16(e, ext);     /* move.b d(Ak,Di.l),Dr */
					ExtendByte(e, i);
					break;
				case OP_CALOAD:
					MOVEQ(e, i, 0);
					w16(e, 0x3030 | (i << 9) | k); w16(e, ext);     /* move.w */
					break;
				case OP_SALOAD:
					w16(e, 0x3030 | (i << 9) | k); w16(e, ext);
					w16(e, 0x48C0 | i);
					break;
				case OP_LALOAD:
				case OP_DALOAD:
					w16(e, 0x2030 | (i << 9) | k); w16(e, ext);     /* move.l */
					PushReg(e, i);
					i = AllocReg(e);
					w16(e, 0x2030 | (i << 9) | k); w16(e, ext + 4);
					break;
				default:
					w16(e, 0x2030 | (i << 9) | k); w16(e, ext);
					break;
			}
			PushReg(e, i);
			break;
		}

		case OP_IASTORE: case OP_FASTORE: case OP_AASTORE:
		case OP_BASTORE: case OP_CASTORE: case OP_SASTORE:
		case OP_LASTORE: case OP_DASTORE: {
			struct Stub *s = NewStub(e, pc);
			int f = PopFp(e);
			struct Val v = MkConst(0), v2 = v;
			int two = (op == OP_LASTORE || op == OP_DASTORE), k;
			unsigned int ext;
			if(f < 0) {
				v2 = v = Pop(e);
				if(two) v = Pop(e);
			}
			b = Pop(e); a = Pop(e);
			k = EmitElement(e, a, b, (op == OP_BASTORE) ? 0 : (op == OP_CASTORE || op == OP_SASTORE) ? 1 :
			                two ? 3 : 2, s, &ext, op == OP_AASTORE);
			if(op == OP_AASTORE && target->storeStub && !(v.t == V_CONST && v.v == 0)) {
				i = ToReg(e, v);
				StoreCheck(e, k, i, s);
				v = MkReg(i);
			}
			if(f >= 0) {
				w16(e, 0xF230 | k); w16(e, 0x7400 | (f << 7)); w16(e, ext);   /* fmove.d FPf,d(Ak,Di.l) */
			}
			else if(op == OP_BASTORE) {
				w16(e, 0x1180 | (k << 9) | ToReg(e, v)); w16(e, ext);   /* move.b Dv,d(Ak,Di.l) */
			}
			else if(op == OP_CASTORE || op == OP_SASTORE) {
				w16(e, 0x3180 | (k << 9) | ToReg(e, v)); w16(e, ext);
			}
			else {
				OpVal(e, 0x2180 | (k << 9), Simplify(e, v)); w16(e, ext);
				if(two) {
					OpVal(e, 0x2180 | (k << 9), Simplify(e, v2)); w16(e, ext + 4);
				}
			}
			break;
		}

		case OP_ARRAYLENGTH: {
			struct Stub *s = NewStub(e, pc);
			int k = Deref(e, Pop(e), s);
			i = AllocReg(e);
			w16(e, MOVE_L(i) | 0x28 | k); w16(e, target->arrayLengthOffset);
			PushReg(e, i);
			break;
		}

		case OP_GETFIELD: {
			struct JitField f;
			struct Stub *s;
			int k, pos;
			if(!target->resolveField || !target->resolveField(e->ctx, (int)rd16u(p + 1), 0, &f) ||
			   f.addr > 0x7FF0)
				return 0;
			pos = (int)f.addr;
			s = NewStub(e, pc);
			k = Deref(e, Pop(e), s);
			if(f.type == 'D' && target->fpu && !e->inl) {
				i = AllocFp(e);
				w16(e, 0xF228 | k); w16(e, FP_D | (i << 7)); w16(e, pos);   /* fmove.d pos(Ak),FPi */
				PushFp(e, i);
				break;
			}
			i = AllocReg(e);
			switch(f.type) {
				case 'Z':                        /* 1 = true, as the interpreter does it */
					MOVEQ(e, i, 1);
					w16(e, 0xB0A8 | (i << 9) | k); w16(e, pos);  /* cmp.l pos(Ak),Di */
					w16(e, 0x6702);              /* beq.s +2 */
					MOVEQ(e, i, 0);
					break;
				case 'B':
					w16(e, 0x1028 | (i << 9) | k); w16(e, pos + 3);
					ExtendByte(e, i);
					break;
				case 'C':
					MOVEQ(e, i, 0);
					w16(e, 0x3028 | (i << 9) | k); w16(e, pos + 2);
					break;
				case 'S':
					w16(e, 0x3028 | (i << 9) | k); w16(e, pos + 2);
					w16(e, 0x48C0 | i);
					break;
				case 'J':
				case 'D':
					w16(e, 0x2028 | (i << 9) | k); w16(e, pos);
					PushReg(e, i);
					i = AllocReg(e);
					w16(e, 0x2028 | (i << 9) | k); w16(e, pos + 4);
					break;
				default:
					w16(e, 0x2028 | (i << 9) | k); w16(e, pos);
					break;
			}
			PushReg(e, i);
			break;
		}

		case OP_PUTFIELD: {
			struct JitField f;
			struct Stub *s;
			struct Val v2 = MkConst(0);
			int k, two, fp;
			if(!target->resolveField || !target->resolveField(e->ctx, (int)rd16u(p + 1), 0, &f) ||
			   f.addr > 0x7FF0)
				return 0;
			two = (f.type == 'J' || f.type == 'D');
			s = NewStub(e, pc);
			if((fp = PopFp(e)) >= 0) {
				k = Deref(e, Pop(e), s);
				w16(e, 0xF228 | k); w16(e, 0x7400 | (fp << 7)); w16(e, (int)f.addr);
				break;
			}
			if(two) v2 = Pop(e);
			b = Pop(e); a = Pop(e);
			k = Deref(e, a, s);
			/* every 32 bit type is stored as a whole long */
			StoreMem(e, k, (int)f.addr, Simplify(e, b));
			if(two) StoreMem(e, k, (int)f.addr + 4, Simplify(e, v2));
			break;
		}

		case OP_GETSTATIC: {
			struct JitField f;
			if(!target->resolveField || !target->resolveField(e->ctx, (int)rd16u(p + 1), 1, &f))
				return 0;
			if(f.type == 'D' && target->fpu && !e->inl) {
				i = AllocFp(e);
				w16(e, 0xF239); w16(e, FP_D | (i << 7)); w32(e, f.addr);    /* fmove.d a,FPi */
				PushFp(e, i);
				break;
			}
			i = AllocReg(e);
			switch(f.type) {
				case 'Z':
					MOVEQ(e, i, 0);
					w16(e, 0x1039 | (i << 9)); w32(e, f.addr);   /* move.b a,Di */
					break;
				case 'B':
					w16(e, 0x1039 | (i << 9)); w32(e, f.addr);
					ExtendByte(e, i);
					break;
				case 'C':
					MOVEQ(e, i, 0);
					w16(e, 0x3039 | (i << 9)); w32(e, f.addr);
					break;
				case 'S':
					w16(e, 0x3039 | (i << 9)); w32(e, f.addr);
					w16(e, 0x48C0 | i);
					break;
				case 'J':
				case 'D':
					w16(e, 0x2039 | (i << 9)); w32(e, f.addr);
					PushReg(e, i);
					i = AllocReg(e);
					w16(e, 0x2039 | (i << 9)); w32(e, f.addr + 4);
					break;
				default:
					w16(e, 0x2039 | (i << 9)); w32(e, f.addr);
					break;
			}
			PushReg(e, i);
			break;
		}

		case OP_PUTSTATIC: {
			struct JitField f;
			if(!target->resolveField || !target->resolveField(e->ctx, (int)rd16u(p + 1), 1, &f))
				return 0;
			if((i = PopFp(e)) >= 0) {
				w16(e, 0xF239); w16(e, 0x7400 | (i << 7)); w32(e, f.addr);
				break;
			}
			b = Pop(e);
			switch(f.type) {
				case 'Z':
					n = ToReg(e, b);
					i = AllocReg(e);
					w16(e, 0x4A80 | n);                          /* tst.l Dn */
					w16(e, 0x56C0 | i);                          /* sne Di */
					w16(e, 0x4400 | i);                          /* neg.b Di */
					w16(e, 0x13C0 | i); w32(e, f.addr);          /* move.b Di,a */
					break;
				case 'B':
					w16(e, 0x13C0 | ToReg(e, b)); w32(e, f.addr);
					break;
				case 'C':
				case 'S':
					w16(e, 0x33C0 | ToReg(e, b)); w32(e, f.addr);
					break;
				case 'J':
				case 'D':
					a = Pop(e);
					OpVal(e, 0x23C0, a); w32(e, f.addr);
					OpVal(e, 0x23C0, b); w32(e, f.addr + 4);
					break;
				default:
					OpVal(e, 0x23C0, b); w32(e, f.addr);         /* move.l <v>,a */
					break;
			}
			break;
		}

		case OP_LADD: case OP_LSUB: {
			struct Val ah, al, bh, bl;
			int h, l;
			bl = Pop(e); bh = Pop(e); al = Pop(e); ah = Pop(e);
			i = ToReg(e, bh);
			l = ToOwnReg(e, al);
			h = ToOwnReg(e, ah);
			if(op == OP_LADD) {
				OpVal(e, 0xD080 | (l << 9), Simplify(e, bl));    /* add.l */
				w16(e, 0xD180 | (h << 9) | i);                   /* addx.l */
			}
			else {
				OpVal(e, 0x9080 | (l << 9), Simplify(e, bl));    /* sub.l */
				w16(e, 0x9180 | (h << 9) | i);                   /* subx.l */
			}
			PushReg(e, h);
			PushReg(e, l);
			break;
		}

		case OP_LAND: case OP_LOR: case OP_LXOR: {
			struct Val ah, al, bh, bl;
			int iop = (op == OP_LAND) ? OP_IAND : (op == OP_LOR) ? OP_IOR : OP_IXOR;
			bl = Pop(e); bh = Pop(e); al = Pop(e); ah = Pop(e);
			al = EmitBinary(e, iop, al, bl);
			if(al.t == V_REG) e->busy |= 1u << al.r;
			ah = EmitBinary(e, iop, Simplify(e, ah), Simplify(e, bh));
			Push(e, ah);
			Push(e, al);
			break;
		}

		case OP_LNEG: {
			int h, l;
			b = Pop(e); a = Pop(e);
			l = ToOwnReg(e, b);
			h = ToOwnReg(e, a);
			w16(e, 0x4480 | l);                                  /* neg.l */
			w16(e, 0x4080 | h);                                  /* negx.l */
			PushReg(e, h);
			PushReg(e, l);
			break;
		}

		case OP_LMUL: {
			struct Val ah, al, bh, bl;
			int ral, rbl, rah, rbh, h;
			if(!target->cpu020 || !target->mul64) return 0;
			bl = Pop(e); bh = Pop(e); al = Pop(e); ah = Pop(e);
			rah = ToOwnReg(e, ah);
			rbh = ToOwnReg(e, bh);
			rbl = ToReg(e, bl);
			ral = ToOwnReg(e, al);
			h = AllocReg(e);
			w16(e, 0x4C00 | rbl); w16(e, 0x0800 | (rah << 12));       /* muls.l bl,ah */
			w16(e, 0x4C00 | ral); w16(e, 0x0800 | (rbh << 12));       /* muls.l al,bh */
			w16(e, 0x4C00 | rbl); w16(e, 0x0400 | (ral << 12) | h);   /* mulu.l bl,h:al */
			w16(e, 0xD080 | (h << 9) | rah);
			w16(e, 0xD080 | (h << 9) | rbh);
			PushReg(e, h);
			PushReg(e, ral);
			break;
		}

		case OP_LSHL: case OP_LSHR: case OP_LUSHR:
			if(!e->nvals || e->vals[e->nvals - 1].t != V_CONST) return 0;
			i = Pop(e).v & 63;
			b = Pop(e); a = Pop(e);
			EmitLongShift(e, op == OP_LSHL ? 0 : op == OP_LSHR ? 1 : 2, a, b, i);
			break;

		case 0x76:                               /* fneg */
			i = ToOwnReg(e, Pop(e));
			w16(e, 0x0A80 | i); w32(e, 0x80000000UL);            /* eori.l #$80000000,Di */
			PushReg(e, i);
			break;

		default:
			if(target->fpu && IsFpuOp(op)) {
				EmitFpu(e, op);
				break;
			}
			if(op == 0x77) {                     /* dneg */
				b = Pop(e);
				i = ToOwnReg(e, Pop(e));
				w16(e, 0x0A80 | i); w32(e, 0x80000000UL);
				PushReg(e, i);
				Push(e, b);
				break;
			}
			return 0;
	}
	return 1;
}

/* A long result into D1 (high), D2 (low) */
static void ResultLong(struct Emit *e, struct Val a, struct Val b) {
	if(b.t == V_REG && b.r == 1) {
		if(a.t == V_REG && a.r == 2)
			w16(e, 0xC342);              /* exg d1,d2 */
		else {
			MOVE_REG(e, 1, 2);
			LoadInto(e, 1, a);
		}
	}
	else {
		LoadInto(e, 1, a);
		LoadInto(e, 2, b);
	}
}

/* ------------------------------------------------------------- inlining */

/*
 * A call of a short method costs a few hundred cycles for its frame, the
 * work of a getter only a few. InlineCall() puts the code of such a method
 * into the caller, and that of the methods it calls.
 *
 * There is no frame then, so inlined code never does anything that needs
 * one: exceptions, new objects, calls that are not inlined. Where that would
 * be necessary it branches to a stub (BailBranch), and the VM makes the
 * call as usual, from its start. This is right as long as nothing outside
 * of registers and the method's own locals has changed. So once a field or an array is written,
 * the rest must not have such a branch, otherwise there is no inlining.
 *
 * The arguments that are constants or locals of the caller are used where
 * they are (Inline.bind). The others, and locals the method writes to, get a
 * place behind the caller's operand stack. Only branches forward are
 * allowed: loops must be able to stop (struct JitLoop).
 */

/* A place for a local of an inlined method, returns its number */
static int NewSlot(struct Emit *e) {
	if(e->slots >= JIT_INLINE_SLOTS) {
		e->inlErr = 1;
		return ILOCAL;
	}
	KillLocal(e, ILOCAL + e->slots);
	return ILOCAL + e->slots++;
}

/* Byte codes that only run in unusual cases, mostly to throw an exception */
static int IsColdOp(int op) {
	return op == OP_NEW || op == OP_ATHROW;
}

/* The label at pc, a new one if there is none and make is set */
static struct ILabel *FindILabel(struct Emit *e, struct Inline *s, int pc, int make) {
	struct ILabel *l;
	int i;
	for(i = 0; i < s->nlabels; i++)
		if(s->labels[i].pc == pc) return &s->labels[i];
	if(!make) return NULL;
	if(s->nlabels >= MAXILABELS) {
		e->inlErr = 1;
		return &s->labels[0];
	}
	l = &s->labels[s->nlabels++];
	l->pc = pc;
	l->sp = e->sp;
	l->chain = 0;
	l->nonNull = l->nonNullIn = ~0UL;
	return l;
}

/* Branch to a label; the operands are in memory */
static void LabelBranch(struct Emit *e, struct Inline *s, int cc, int pc) {
	struct ILabel *l = FindILabel(e, s, pc, 1);
	if(l->sp != e->sp) e->inlErr = 1;
	l->nonNull &= e->nonNull;
	l->nonNullIn &= e->nonNullIn;
	Chain(e, cc, &l->chain);
}

/* a <cc> b for constants */
static int CompareConst(int cc, int a, int b) {
	switch(cc) {
		case CC_EQ: return a == b;
		case CC_NE: return a != b;
		case CC_LT: return a < b;
		case CC_GE: return a >= b;
		case CC_GT: return a > b;
		default:    return a <= b;
	}
}

/* The byte codes that inlined code cannot have, one bit each: float and
   double arithmetic, lcmp, ldiv, lrem, switches, monitors, type checks, new
   arrays, wide forms, jsr and ret */
static const unsigned char notInlined[32] = {
	0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0xCC,0xEC,0xCE,0x00,
	0xC0,0xFE,0xF1,0x01,0x00,0x0F,0x00,0x34,0x3F,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF
};

/*
 * A look at the method before any code is written, because most attempts
 * would fail: marks the locals it writes to. Returns 0 if it cannot be
 * inlined. What only runs after a cold byte code does not matter.
 */
static int ScanMethod(struct Emit *e, const struct JitInline *in, unsigned char *written) {
	const unsigned char *code = in->code;
	int pc, len, op, n, i, two, live = 1, returns = 0, ntargets = 0;
	short targets[MAXILABELS];

	memset(written, 0, MAXILOCALS);
	for(pc = 0; pc < in->codeLength; pc += len) {
		len = InsnLength(code, in->codeLength, pc);
		if(!len) return 0;
		if(!live) {
			for(i = 0; i < ntargets && targets[i] != pc; i++);
			if(i == ntargets) continue;
			live = 1;
		}
		op = code[pc];
		if((notInlined[op >> 3] & (1 << (op & 7))) && !(e->t->fpu && IsFpuOp(op))) return 0;
		if(op < OP_ISTORE) continue;
		if(op <= OP_ASTORE_3) {
			if(op <= OP_ASTORE) {
				n = code[pc + 1];
				two = (op == OP_LSTORE || op == OP_DSTORE);
			}
			else {
				n = (op - OP_ISTORE_0) & 3;
				two = ((op - OP_ISTORE_0) >> 2) & 1;
			}
		}
		else if(op == OP_IINC) {
			n = code[pc + 1];
			two = 0;
		}
		else {
			if((op >= OP_IFEQ && op <= OP_GOTO) || op == OP_IFNULL || op == OP_IFNONNULL) {
				n = pc + rd16s(code + pc + 1);
				if(n <= pc || n >= in->codeLength) return 0;
				if(op == OP_GOTO) live = 0;
				if(!IsColdOp(code[n])) {
					if(ntargets == MAXILABELS) return 0;
					targets[ntargets++] = n;
				}
			}
			else if(op >= OP_IRETURN && op <= OP_RETURN) {
				returns = 1;
				live = 0;
			}
			else if(IsColdOp(op)) live = 0;
			else if(op >= OP_INVOKEVIRTUAL && op <= OP_INVOKEINTERFACE) {
				struct JitInline nested;
				i = e->t->resolveInline(in->ctx, op, (int)rd16u(code + pc + 1), &nested);
				if(!i) return 0;
				if(i < 0) live = 0;
			}
			continue;
		}
		if(n + two >= in->maxLocals) return 0;
		written[n] = 1;
		if(two) written[n + 1] = 1;
	}
	return returns;
}

static int InlineNested(struct Emit *e, int op, int cpIndex, int depth);

/*
 * The code of the method, whose locals are in s. The result is left on the
 * operand stack. Returns 0 if it cannot be inlined.
 */
static int InlineBody(struct Emit *e, struct Inline *s, const struct JitInline *in, int depth) {
	const unsigned char *code = in->code;
	int pc, len, op, n, r, cc, i;
	int base = e->sp + e->nvals;       /* operands of the callers */
	int live = 1, jump = -1;           /* jump: where a goto leads that is not written yet */
	unsigned short ends = 0;           /* branches to the end */
	unsigned long endNonNull = ~0UL, endNonNullIn = ~0UL;
	struct Val a, b;

	for(pc = 0; pc < in->codeLength; pc += len) {
		struct ILabel *l = FindILabel(e, s, pc, 0);

		if(e->inlErr || e->err) return 0;
		len = InsnLength(code, in->codeLength, pc);
		op = code[pc];
		if(jump == pc) {
			live = 1;
			jump = -1;
		}
		if(l) {
			if(jump >= 0) {
				/* other code in between: the goto is needed */
				Flush(e);
				LabelBranch(e, s, CC_T, jump);
				jump = -1;
			}
			if(live) {
				Flush(e);
				if(e->sp != l->sp) return 0;
				l->nonNull &= e->nonNull;
				l->nonNullIn &= e->nonNullIn;
			}
			e->nvals = 0;
			e->sp = l->sp;
			PatchChain(e, &l->chain);
			ForgetRegs(e);
			e->nonNull = l->nonNull;
			e->nonNullIn = l->nonNullIn;
			l->pc = -1;
			live = 1;
		}
		if(!live) continue;

		BeginOp(e, op);
		if(IsColdOp(op)) {
			BailBranch(e, CC_T);
			live = 0;
			continue;
		}

		/* conditional branches */
		cc = -1;
		if(op >= OP_IFEQ && op <= OP_IFLE) cc = condition[op - OP_IFEQ];
		else if(op >= OP_IF_ICMPEQ && op <= OP_IF_ACMPNE) cc = condition[(op - OP_IF_ICMPEQ) % 6];
		else if(op == OP_IFNULL) cc = CC_EQ;
		else if(op == OP_IFNONNULL) cc = CC_NE;
		if(cc >= 0 || op == OP_GOTO) {
			int target = pc + rd16s(code + pc + 1);
			if(target <= pc || target >= in->codeLength || pc + 3 >= in->codeLength) return 0;
			if(op == OP_GOTO) {
				live = 0;
				jump = target;
				continue;
			}
			b = (op >= OP_IF_ICMPEQ && op <= OP_IF_ACMPNE) ? Pop(e) : MkConst(0);
			a = Pop(e);
			if(a.t == V_CONST && b.t == V_CONST) {
				if(CompareConst(cc, a.v, b.v)) {
					live = 0;
					jump = target;
				}
			}
			else if((op == OP_IFNULL || op == OP_IFNONNULL) && KnownNonNull(e, LocalOf(e, a))) {
				if(cc == CC_NE) {
					live = 0;
					jump = target;
				}
			}
			else if(IsColdOp(code[target]))
				BailBranch(e, CompareFlags(e, cc, a, b, 0));
			else if(IsColdOp(code[pc + 3])) {
				BailBranch(e, CompareFlags(e, cc, a, b, 0) ^ 1);
				live = 0;
				jump = target;
			}
			else {
				cc = CompareFlags(e, cc, a, b, 1);
				LabelBranch(e, s, cc, target);
			}
			continue;
		}

		if(op >= OP_IRETURN && op <= OP_RETURN) {
			int more = 0;
			if(e->sp + e->nvals != base + in->result) return 0;
			for(i = 0; i < s->nlabels; i++)
				if(s->labels[i].pc >= 0) more = 1;
			if(!more && !ends) return 1;       /* the only one */
			Flush(e);
			endNonNull &= e->nonNull;
			endNonNullIn &= e->nonNullIn;
			if(!more) break;
			Chain(e, CC_T, &ends);
			live = 0;
			continue;
		}

		if(op >= OP_INVOKEVIRTUAL && op <= OP_INVOKEINTERFACE) {
			r = InlineNested(e, op, (int)rd16u(code + pc + 1), depth + 1);
			if(!r) return 0;
			if(r < 0) {
				BailBranch(e, CC_T);
				live = 0;
			}
			continue;
		}

		n = (pc + 1 < in->codeLength) ? code[pc + 1] : 0;
		if(!EmitOp(e, code, pc, op, 0, n)) {
			/* not resolved: it never came here so far */
			if(!(op == OP_LDC || op == OP_LDC_W || (op >= OP_GETSTATIC && op <= OP_PUTFIELD))) return 0;
			BailBranch(e, CC_T);
			live = 0;
			continue;
		}
		if(op == OP_PUTFIELD || op == OP_PUTSTATIC || (op >= OP_IASTORE && op <= OP_SASTORE))
			e->effect = 1;
	}
	if(!ends || e->inlErr || jump >= 0) return 0;
	for(i = 0; i < s->nlabels; i++)
		if(s->labels[i].pc >= 0) return 0;

	/* several returns: the result is in memory */
	e->nvals = 0;
	e->sp = base + in->result;
	PatchChain(e, &ends);
	ForgetRegs(e);
	e->nonNull = endNonNull;
	e->nonNullIn = endNonNullIn;
	return 1;
}

/* Checks the object, if there is one, then writes the code of the method */
static int InlineMethod(struct Emit *e, struct Inline *s, const struct JitInline *in,
                        const unsigned char *written, int op, int depth) {
	void *ctx = e->ctx;
	struct Inline *outer = e->inl;
	int i, n, k, ok;

	s->nlabels = 0;
	e->inl = s;
	e->busy = e->shared = 0;
	e->abusy = e->fbusy = 0;
	if(op != OP_INVOKESTATIC) {
		n = LocalOf(e, s->bind[0]);
		if(in->guard && !(n >= 0 && e->guardLocal == n && e->guardClass == in->guard)) {
			k = Deref(e, s->bind[0], NULL);
			w16(e, 0x0C90 | k); w32(e, in->guard);       /* cmpi.l #class,(Ak) */
			BailBranch(e, CC_NE);
			e->guardLocal = n;
			e->guardClass = in->guard;
		}
		else if(!KnownNonNull(e, n))
			Deref(e, s->bind[0], NULL);
	}
	for(i = 0; i < in->maxLocals; i++)
		if(written[i]) {
			e->busy = e->shared = 0;
			n = NewSlot(e);
			if(i < in->args) StoreLocal(e, n, Simplify(e, s->bind[i]));
			s->bind[i] = MkLocal(n);
		}
	e->ctx = in->ctx;
	ok = !e->inlErr && InlineBody(e, s, in, depth);
	e->ctx = ctx;
	e->inl = outer;
	return ok && !e->inlErr && !e->err;
}

/* Asks the VM for the method: 1 = can be inlined, 0 = no, -1 = the call
   was never made */
static int ResolveInline(struct Emit *e, int op, int cpIndex, struct JitInline *in, unsigned char *written) {
	int r;
	if(!e->t->resolveInline) return 0;
	r = e->t->resolveInline(e->ctx, op, cpIndex, in);
	if(r <= 0) return r;
	if(in->args > MAXARGS || in->maxLocals > MAXILOCALS || in->args > in->maxLocals ||
	   in->codeLength <= 0 || in->codeLength > MAXBODY || !ScanMethod(e, in, written)) {
		*in->never = JIT_INLINE_NEVER;
		return 0;
	}
	return 1;
}

/* Takes the arguments from the operand stack */
static void BindArguments(struct Emit *e, struct Inline *s, const struct JitInline *in) {
	int i, n;
	for(i = in->maxLocals; i-- > in->args; ) s->bind[i] = MkConst(0);
	for(i = in->args; i-- > 0; ) {
		struct Val v;
		e->busy = e->shared = 0;
		e->fbusy = 0;
		if((n = PopFp(e)) >= 0) {
			/* a double: its halves side by side */
			int hi = NewSlot(e), lo = NewSlot(e);
			if(i < 1 || lo != hi + 1) {
				e->inlErr = 1;
				return;
			}
			s->bind[i] = MkLocal(lo);
			s->bind[--i] = MkLocal(hi);
			StoreFp(e, hi, n);
			continue;
		}
		v = Pop(e);
		n = LocalOf(e, v);
		if(v.t == V_CONST) s->bind[i] = v;
		else if(n >= 0) s->bind[i] = MkLocal(n);
		else {
			n = NewSlot(e);
			StoreLocal(e, n, v);
			s->bind[i] = MkLocal(n);
		}
	}
}

/* A call in an inlined method. Returns 1, 0 = nothing can be inlined, -1 =
   the call was never made */
static int InlineNested(struct Emit *e, int op, int cpIndex, int depth) {
	struct Inline s;
	struct JitInline in;
	unsigned char written[MAXILOCALS];
	int r, slots = e->slots;

	if(depth > MAXDEPTH) return 0;
	r = ResolveInline(e, op, cpIndex, &in, written);
	if(r <= 0) return r;
	BindArguments(e, &s, &in);
	if(e->inlErr) return 0;
	r = InlineMethod(e, &s, &in, written, op, depth);
	e->slots = slots;              /* (NewSlot() saves what is still used) */
	return r;
}

/* A call of the method that is being translated. Returns 0 if it has to be
   made as usual */
static int InlineCall(struct Emit *e, int op, int cpIndex, const struct JitCall *c, int pc) {
	struct Inline s;
	struct JitInline in;
	struct Emit saved;
	struct Stub *stub;
	unsigned char written[MAXILOCALS];
	struct Val args[MAXARGS];
	int i, k;

	/* room for this one and the rest of the method? */
	if(e->pos + 2 * MAXINLINE + 64L * (e->codeLength - pc) > e->max) return 0;
	if(ResolveInline(e, op, cpIndex, &in, written) <= 0) return 0;
	if(in.args != c->args + (op != OP_INVOKESTATIC) || in.result != c->result) return 0;

	saved = *e;
	if(e->nvals > in.args) FlushLow(e, e->nvals - in.args);
	e->sp = in.args - e->nvals;                  /* those in memory */
	e->slots = JIT_FLUSHSLOTS;
	e->effect = e->inlErr = 0;
	e->nonNullIn = 0;
	memset(e->bail, 0, sizeof(e->bail));
	BindArguments(e, &s, &in);
	for(i = 0; i < in.args; i++) args[i] = s.bind[i];
	if(e->inlErr) goto fail;

	if(!InlineMethod(e, &s, &in, written, op, 1)) goto fail;

	/* the result as after a call: in D1, D2 */
	e->inl = &s;                                 /* (Pop() and Deref() as in there) */
	e->busy = e->shared = 0;
	if(in.result == 2) {
		struct Val lo = Pop(e), hi = Pop(e);
		ResultLong(e, hi, lo);
		e->tag[1] = e->tag[2] = -1;
	}
	else if(in.result) {
		LoadInto(e, 1, Pop(e));
		e->tag[1] = -1;
	}
	if(e->sp) {
		w16(e, 0x47EB); w16(e, (-4 * e->sp) & 0xFFFF);   /* lea -sp*4(a3),a3 */
	}
	e->inl = NULL;
	if(e->inlErr || e->err || e->nvals || e->pos - saved.pos > MAXINLINE) goto fail;

	/* What is known on both ways: registers can be loaded again after the
	   call, but the rest depends on the inlined code */
	e->nonNull = saved.nonNull;
	e->guardLocal = -1;
	for(i = 0; i < 8; i++) {
		if(INLINED(e->tag[i])) e->tag[i] = -1;
		e->ftag[i] = -1;                         /* (the call changes the FPU registers) */
	}
	for(i = 0; i < 2; i++)
		if(e->atag[i] >= 0 && (INLINED(e->atag[i]) || !KnownNonNull(e, e->atag[i]))) e->atag[i] = -1;
	e->usedSlots = 1;
	for(i = k = 0; i <= JIT_FLUSHSLOTS; i++) k |= e->bail[i];
	if(k) {
		stub = NewStub(e, pc);
		stub->callInfo = *c;
		stub->call = &stub->callInfo;
		stub->callOp = op;
		stub->nargs = in.args;
		memcpy(stub->args, args, sizeof(args));
		stub->cont = e->pos;
		memcpy(stub->bail, e->bail, sizeof(stub->bail));
		memcpy(stub->tag, e->tag, sizeof(stub->tag));
		memcpy(stub->atag, e->atag, sizeof(stub->atag));
	}
	return 1;

fail:
	if(!e->err) ++*in.never;
	*e = saved;
	return 0;
}

int JitEmit(const unsigned char *code, int codeLength, const struct JitTarget *target,
            unsigned char *out, int outMax, unsigned short *entry, void *scratch,
            struct JitStats *stats) {
	struct Emit em, *e = &em;
	int pc, len, op, n, i, wide, clean;
	int nativeCount = 0, exitCount = 0, direct = -1, returnPc = -1;
	unsigned char *native;     /* per pc: 0 = no byte code, 1 = exit or return, 2 = native, 3 = branch */
	unsigned char *run, *label;
	int result = -1;

	if(stats) {
		stats->nativeOps = stats->exitOps = 0;
		stats->directEntry = stats->returnPc = -1;
		stats->loopCount = 0;
		stats->loops = NULL;
	}
	if(codeLength <= 0 || codeLength > 0x7FFF) return -1;
	if(outMax > JIT_MAXCODE) outMax = JIT_MAXCODE;

	e->buf = out;
	e->pos = 0;
	e->max = outMax;
	e->err = 0;
	e->t = target;
	e->nvals = 0;
	e->pops = 0;
	e->busy = e->shared = e->abusy = 0;
	e->nextReg = e->nextAddr = e->nextFp = 0;
	e->fbusy = 0;
	e->nonNull = 0;
	e->thisSafe = target->isInstance;
	e->ctx = target->ctx;
	e->inl = NULL;
	e->inlErr = e->effect = 0;
	e->sp = e->slots = 0;
	e->nonNullIn = 0;
	e->guardClass = 0;
	e->usedSlots = 0;
	e->frameSize = 0;
	ForgetRegs(e);
	e->nstubs = 0;
	e->nfix = 0;
	e->maxfix = codeLength / 3 + 1;
	e->codeLength = codeLength;

	for(i = 0; i < codeLength; i++) entry[i] = JIT_NOENTRY;

	/* scratch: stubs, fixup table, then three bytes per pc */
	e->stubs = (struct Stub *)scratch;
	e->fix = (struct Fixup *)(e->stubs + MAXSTUBS);
	native = (unsigned char *)(e->fix + e->maxfix);
	run = native + codeLength;
	label = run + codeLength;
	memset(native, 0, 3 * codeLength);

	if(!FindLabels(e, code, label)) return -1;

	w16(e, 0x4EF9); w32(e, target->exitStub);    /* jmp exitStub, see EmitExit() */
	direct = EmitDirectEntry(e);

	clean = 1;     /* the byte code before does not fall through */
	for(pc = 0; pc < codeLength && !e->err; pc += len) {
		const unsigned char *p = code + pc;
		int handled = 1, ends = 0;
		struct Val a, b;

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

		BeginOp(e, op);
		if(clean || label[pc]) {
			Flush(e);
			ForgetRegs(e);
			e->nonNull = 0;
		}
		if(e->pos > 0x7FFF) {
			e->err = 1;
			break;
		}
		/* The interpreter can come in where no register is in use */
		i = (e->nvals == 0 && e->atag[0] < 0 && e->atag[1] < 0);
		for(n = 0; i && n < 8; n++) if(e->tag[n] >= 0 || e->ftag[n] >= 0) i = 0;
		entry[pc] = i ? (unsigned short)e->pos : JIT_NOENTRY;
		native[pc] = 2;

		/* local variable index */
		n = wide ? (int)rd16u(p + 2) : (pc + 1 < codeLength ? (int)p[1] : 0);
		if(n > 8190 && wide) {
			handled = 0;
			goto done_op;
		}

		if(target->fpu && op >= 0x95 && op <= 0x98 && pc + 3 < codeLength && !label[pc + 1] &&
		   p[1] >= OP_IFEQ && p[1] <= OP_IFLE) {
			/* a comparison followed by its branch */
			i = ((op & 1) ? fpConditionL : fpConditionG)[p[1] - OP_IFEQ];
			if(FpCompare(e, op, 1)) i = fpSwapped[i];
			w16(e, 0xF280 | i);                      /* fbcc.w */
			AddFixup(e, pc + 1 + rd16s(p + 2), 0);
			nativeCount++;
			native[pc] = native[pc + 1] = 3;
			len = 4;
		}
		else if(!EmitOp(e, code, pc, op, wide, n)) switch(op) {
			case OP_IFNULL: case OP_IFNONNULL:
				a = Pop(e);
				EmitCompare(e, op == OP_IFNULL ? CC_EQ : CC_NE, a, MkConst(0), pc + rd16s(p + 1));
				native[pc] = 3;
				break;

			case OP_IFEQ: case OP_IFNE: case OP_IFLT: case OP_IFGE: case OP_IFGT: case OP_IFLE:
				a = Pop(e);
				EmitCompare(e, condition[op - OP_IFEQ], a, MkConst(0), pc + rd16s(p + 1));
				native[pc] = 3;
				break;

			case OP_IF_ICMPEQ: case OP_IF_ICMPNE: case OP_IF_ICMPLT:
			case OP_IF_ICMPGE: case OP_IF_ICMPGT: case OP_IF_ICMPLE:
			case OP_IF_ACMPEQ: case OP_IF_ACMPNE:
				b = Pop(e); a = Pop(e);
				EmitCompare(e, condition[(op - OP_IF_ICMPEQ) % 6], a, b, pc + rd16s(p + 1));
				native[pc] = 3;
				break;

			case OP_GOTO:
				Flush(e);
				w16(e, 0x6000);                      /* bra.w */
				AddFixup(e, pc + rd16s(p + 1), 0);
				native[pc] = 3;
				ends = 1;
				break;

			case OP_TABLESWITCH: {
				const unsigned char *t = p + 1 + (3 - (pc & 3));
				long lo = rd32s(t + 4), hi = rd32s(t + 8);
				int k, cnt = (int)(hi - lo + 1);
				i = ToOwnReg(e, Pop(e));
				Flush(e);
				if(lo) { w16(e, 0x0480 | i); w32(e, (unsigned long)lo); }   /* subi.l #lo,Di */
				w16(e, 0x0C80 | i); w32(e, (unsigned long)(cnt - 1));      /* cmpi.l #n-1,Di */
				w16(e, 0x6200);                                  /* bhi.w default */
				AddFixup(e, pc + (int)rd32s(t), 0);
				w16(e, 0xD080 | (i << 9) | i);                   /* add.l Di,Di */
				w16(e, 0x41FA); w16(e, 14);                      /* lea table(pc),a0 */
				w16(e, 0x3030 | (i << 9)); w16(e, 0x0800 | (i << 12));  /* move.w 0(a0,Di.l),Di */
				k = e->pos;
				w16(e, 0x41FA); w16(e, (-(k + 2)) & 0xFFFF);     /* lea codeblock(pc),a0 */
				w16(e, 0x4EF0); w16(e, i << 12);                 /* jmp 0(a0,Di.w) */
				for(k = 0; k < cnt && !e->err; k++)              /* table: code offsets */
					AddFixup(e, pc + (int)rd32s(t + 12 + 4 * k), 1);
				native[pc] = 3;
				ends = 1;
				break;
			}

			case OP_LOOKUPSWITCH: {
				const unsigned char *t = p + 1 + (3 - (pc & 3));
				int k, cnt = (int)rd32s(t + 4);
				i = ToReg(e, Pop(e));
				Flush(e);
				for(k = 0; k < cnt && !e->err; k++) {
					w16(e, 0x0C80 | i); w32(e, (unsigned long)rd32s(t + 8 + 8 * k)); /* cmpi.l #key,Di */
					w16(e, 0x6700);                                              /* beq.w target */
					AddFixup(e, pc + (int)rd32s(t + 12 + 8 * k), 0);
				}
				w16(e, 0x6000);                                  /* bra.w default */
				AddFixup(e, pc + (int)rd32s(t), 0);
				native[pc] = 3;
				ends = 1;
				break;
			}

			case OP_IRETURN: case OP_FRETURN: case OP_ARETURN:
				LoadInto(e, 1, Pop(e));
				MOVEQ(e, 0, 1);
				goto do_return;

			case OP_LRETURN: case OP_DRETURN:
				if((i = PopFp(e)) >= 0) {
					w16(e, 0xF227); w16(e, 0x7400 | (i << 7));   /* fmove.d FPi,-(sp) */
					w16(e, 0x221F);                              /* move.l (sp)+,d1 */
					w16(e, 0x241F);
					MOVEQ(e, 0, 2);
					goto do_return;
				}
				b = Pop(e); a = Pop(e);              /* b = low, a = high */
				ResultLong(e, a, b);
				MOVEQ(e, 0, 2);
				goto do_return;

			case OP_RETURN:
				MOVEQ(e, 0, 0);
			do_return:
				w16(e, 0x4E75);                      /* rts */
				e->nvals = 0;
				returnPc = pc;
				native[pc] = 1;
				ends = 1;
				break;

			/* The Z flag that subx leaves for all 64 bits is not used: the 68k
			   emulation of MorphOS now and then translates a branch on it wrong,
			   and then this method stays wrong. Equality takes an or.l, > and <=
			   are < and >= with the operands exchanged. */
			case OP_LCMP: {
				struct Val ah, al, bh, bl;
				int h, l, nop = (pc + 1 < codeLength) ? p[1] : 0, cc;
				bl = Pop(e); bh = Pop(e); al = Pop(e); ah = Pop(e);
				if(nop >= OP_IFEQ && nop <= OP_IFLE && !label[pc + 1] && pc + 3 < codeLength) {
					/* followed by a branch: the flags of a - b are all it needs */
					cc = condition[nop - OP_IFEQ];
					if(cc == CC_EQ || cc == CC_NE) {
						int zero = (bl.t == V_CONST && bl.v == 0);
						if(bh.t == V_CONST && bh.v == 0)
							h = ToOwnReg(e, ah);
						else {
							i = ToReg(e, bh);
							h = ToOwnReg(e, ah);
							w16(e, 0x9080 | (h << 9) | i);           /* sub.l bh,ah */
						}
						l = zero ? ToReg(e, al) : ToOwnReg(e, al);
						Flush(e);
						if(!zero) OpVal(e, 0x9080 | (l << 9), Simplify(e, bl)); /* sub.l bl,al */
						w16(e, 0x8080 | (h << 9) | l);               /* or.l al,ah */
					}
					else {
						if(cc == CC_GT || cc == CC_LE) {
							struct Val v;
							v = al; al = bl; bl = v;
							v = ah; ah = bh; bh = v;
							cc = (cc == CC_GT) ? CC_LT : CC_GE;
						}
						i = ToReg(e, bh);
						l = ToOwnReg(e, al);
						h = ToOwnReg(e, ah);
						Flush(e);
						OpVal(e, 0x9080 | (l << 9), Simplify(e, bl)); /* sub.l bl,al */
						w16(e, 0x9180 | (h << 9) | i);               /* subx.l bh,ah */
					}
					w16(e, 0x6000 | (cc << 8));
					AddFixup(e, pc + 1 + rd16s(p + 2), 0);
					nativeCount++;
					native[pc + 1] = 3;
					len = 4;
					native[pc] = 3;
					break;
				}
				i = ToReg(e, bh);
				l = ToOwnReg(e, al);
				h = ToOwnReg(e, ah);
				OpVal(e, 0x9080 | (l << 9), Simplify(e, bl));
				w16(e, 0x9180 | (h << 9) | i);
				w16(e, 0x6D0C);                                      /* blt.s less */
				w16(e, 0x8080 | (l << 9) | h);                       /* or.l ah,al */
				w16(e, 0x6704);                                      /* beq.s equal */
				MOVEQ(e, l, 1);
				w16(e, 0x6006);                                      /* bra.s done */
				MOVEQ(e, l, 0);                                      /* equal */
				w16(e, 0x6002);                                      /* bra.s done */
				MOVEQ(e, l, -1);                                     /* less */
				PushReg(e, l);                                       /* done */
				break;
			}

			case OP_INVOKEVIRTUAL:
			case OP_INVOKESPECIAL:
			case OP_INVOKESTATIC:
			case OP_INVOKEINTERFACE: {
				struct JitCall c;
				if(!target->callStub[0] || !target->resolveCall ||
				   !target->resolveCall(target->ctx, (int)rd16u(p + 1), &c)) {
					handled = 0;
					break;
				}
				if(c.intrinsic == JIT_SQRT && !target->fpu && target->sqrtStub) {
					CallMath(e, target->sqrtStub, 2);
					break;
				}
				if(c.intrinsic == JIT_SQRT && target->fpu) {
					struct FpSrc x = PopD(e);
					i = AllocFp(e);
					FpOp(e, FP_SQRT, &x, i);
					PushFp(e, i);
					break;
				}
				if(!InlineCall(e, op, (int)rd16u(p + 1), &c, pc)) {
					Flush(e);
					EmitCall(e, op, &c, pc);
					ForgetRegs(e);
				}
				if(c.result) PushReg(e, 1);
				if(c.result == 2) PushReg(e, 2);
				break;
			}

			default:
				if(op >= JIT_MATH_FIRST && op <= JIT_MATH_LAST && !wide && target->mathStub[op - JIT_MATH_FIRST]) {
					CallMath(e, target->mathStub[op - JIT_MATH_FIRST], MathResult(op));
					break;
				}
				if(target->opStub && !wide && IsHelperOp(op)) {
					unsigned long stub = target->opStub, ref = 0;

					if((op == OP_CHECKCAST || op == OP_INSTANCEOF) &&
					   target->castStub[op - OP_CHECKCAST] && target->resolveClass)
						ref = target->resolveClass(target->ctx, (code[pc + 1] << 8) | code[pc + 2]);
					else if(op == OP_NEWARRAY && target->newStub[1])
						ref = code[pc + 1];
					else if((op == OP_NEW || op == OP_ANEWARRAY) && target->newStub[0] && target->resolveClass)
						ref = target->resolveClass(target->ctx, (code[pc + 1] << 8) | code[pc + 2]);
					Flush(e);
					if(ref) {
						w16(e, 0x227C); w32(e, ref);             /* movea.l #ref,a1 */
						stub = op >= OP_CHECKCAST ? target->castStub[op - OP_CHECKCAST] : target->newStub[op - OP_NEW];
					}
					if((op == OP_MONITORENTER || op == OP_MONITOREXIT) && target->monitorStub[op - OP_MONITORENTER])
						stub = target->monitorStub[op - OP_MONITORENTER];
					LoadPc(e, pc);
					w16(e, 0x4EB9); w32(e, stub);                    /* jsr stub */
					ForgetRegs(e);
					if(op == OP_ATHROW) ends = 1;
					break;
				}
				handled = 0;
				break;
		}

	done_op:
		if(!handled) {
			/* templates decide before they pop anything */
			Flush(e);
			EmitExit(e, pc);
			native[pc] = 1;
			exitCount++;
			ends = 1;
		}
		else
			nativeCount++;
		if(ends) WriteStubs(e);
		clean = ends;
	}
	if(!e->err) WriteStubs(e);

	/* Exits for the loops, see struct JitLoop. The operand stack is in
	   memory at the target of a branch. */
	for(i = 0; i < e->nfix && !e->err; i++) {
		unsigned short t = entry[e->fix[i].target];
		if(t == JIT_NOENTRY || t > e->fix[i].pos) continue;
		for(n = 0; n < i; n++)
			if(e->fix[n].exit && e->fix[n].target == e->fix[i].target) break;
		if(n < i)
			e->fix[i].exit = e->fix[n].exit;
		else {
			e->fix[i].exit = e->pos;
			if(target->pollFlag) {
				w16(e, 0x4AB9);                      /* tst.l pollFlag */
				w32(e, target->pollFlag);
				w16(e, 0x6700);                      /* beq.w target */
				w16(e, (t - e->pos) & 0xFFFF);
			}
			EmitExit(e, e->fix[i].target);
		}
	}

	if(e->err || e->pos > 0x7FFF) goto done;

	/* resolve branches */
	for(i = 0; i < e->nfix; i++) {
		unsigned short t = entry[e->fix[i].target];
		long d;
		if(t == JIT_NOENTRY) goto done;
		if(e->fix[i].exit && target->pollFlag) t = (unsigned short)e->fix[i].exit;
		d = e->fix[i].abs ? (long)t : (long)t - (long)e->fix[i].pos;
		if(d < -32768 || d > 32767) goto done;
		out[e->fix[i].pos] = (unsigned char)((d >> 8) & 0xFF);
		out[e->fix[i].pos + 1] = (unsigned char)(d & 0xFF);
	}
	if(e->usedSlots && e->frameSize)
		Patch16(e, e->frameSize, rd16u(out + e->frameSize) + 4 * JIT_INLINE_SLOTS);
	if(stats) {
		/* (shorter than the fixups it is written over) */
		struct JitLoop *loops = (struct JitLoop *)e->fix;
		for(i = n = 0; i < e->nfix; i++) {
			struct Fixup f = e->fix[i];
			if(!f.exit || target->pollFlag) continue;
			loops[n].pos = (unsigned short)f.pos;
			loops[n++].other = (unsigned short)(f.abs ? f.exit : f.exit - f.pos);
		}
		stats->loopCount = n;
		stats->loops = loops;
	}

	/* Mark entries where native code would end after less than 3 byte codes:
	   entering and leaving costs more than interpreting them. */
	{
		int next = codeLength;
		for(pc = codeLength - 1; pc >= 0; pc--) {
			switch(native[pc]) {
				case 0: continue;          /* no byte code starts here */
				case 1: run[pc] = 0; break;
				case 3: run[pc] = 3; break;
				default:
					n = next < codeLength ? run[next] : 0;
					run[pc] = (unsigned char)(n >= 3 ? 3 : n + 1);
					break;
			}
			next = pc;
		}
		/* pc 0 is entered on a call from native code, where the
		   alternative is starting an interpreter: worth it for short
		   methods such as getters as well */
		for(pc = 0; pc < codeLength; pc++)
			if(entry[pc] != JIT_NOENTRY && run[pc] < 3 &&
			   !(pc == 0 && target->callStub[0] && (run[0] > 0 || code[0] == OP_RETURN)))
				entry[pc] |= JIT_NOENTER;
	}

	result = e->pos;

done:
	if(stats) {
		stats->nativeOps = nativeCount;
		stats->exitOps = exitCount;
		stats->directEntry = direct;
		stats->returnPc = returnPc;
	}
	return result;
}
