/*
 * File:    ppc/jitemit.c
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
 * PowerPC code generator of the JIT compiler. Byte code by byte code. The
 * operands of a basic block are a list of values (struct Val), which are
 * constants, local variables or registers; they are only written to the
 * operand stack (Flush) where other code needs them there. A register that
 * holds a value is never changed, so values can be copied.
 *
 * Before that, Scan() finds the depth of the operand stack at every byte
 * code, and what each local variable is used for and how often; from that
 * AssignLocals() gives the most used ones a register. See jitemit.h.
 */

#include <string.h>
#include "jitemit.h"
#include "jitops.h"

#define R0  0
#define R11 11
#define R12 12
#define RSTACK  28
#define RLOCALS 29
#define RFRAME  30
#define RTHREAD 31

/* Conditions of a branch: BO << 5 | BI, with cr0 */
#define CC_LT (12 << 5 | 0)
#define CC_GT (12 << 5 | 1)
#define CC_EQ (12 << 5 | 2)
#define CC_UN (12 << 5 | 3)
#define CC_GE (4 << 5 | 0)
#define CC_LE (4 << 5 | 1)
#define CC_NE (4 << 5 | 2)
#define CC_NU (4 << 5 | 3)
#define CC_ALWAYS (20 << 5)
#define CC_NOT(cc) ((cc) ^ (8 << 5))

/* A value of the operand stack. Doubles: V_DREG or V_DLOC, then V_PAD */
enum { V_MEM,      /* only on the operand stack in memory, at v */
       V_CONST, V_LOCAL, V_REG,
       V_FREG,     /* float, in FPR r */
       V_DREG,     /* double, in FPR r */
       V_FLOC,     /* local variable v, a float in a register */
       V_DLOC, V_PAD };

struct Val {
	unsigned char t, r;
	unsigned char mem;         /* also in memory */
	unsigned char nonNull;
	long v;
};

/* What a local variable is used for */
#define USE_INT  1
#define USE_FLT  2
#define USE_DHI  4
#define USE_DLO  8
enum { K_MEM, K_GPR, K_FLT, K_DBL, K_DLO };

struct Local {
	long weight;               /* how often it is used */
	unsigned char uses, written;
	unsigned char kind, reg;
};

/* Code behind the method: exits to the interpreter, unusual calls */
struct Stub {
	int pc, depth;
	int first, count;          /* values to write to memory, in e->snap */
	int cont;                  /* a call: where it goes on, else -1 */
	int reg;                   /* the object */
	unsigned long ref;
	int used;
};
struct Snap { struct Val v; int slot; };
struct Ref { int pos, stub; };

/* A branch to a byte code. abs: a long with the address */
struct Fixup { int pos, target, abs; };

struct PoolRef { int pos, index; };

#define MAXSTUBS  32
#define MAXREFS   96
#define MAXSNAP   256
#define MAXPOOL   48
#define MAXPREFS  256

struct Emit {
	unsigned long *buf;
	int pos, max, err;
	const struct JitTarget *t;
	const unsigned char *code;
	int codeLength;
	void *ctx;

	/* per version */
	int leaf;
	unsigned int temps, ftemps;    /* registers for operands */
	int leave;                     /* where the code to leave starts */
	int epilogue;                  /* -1: not there yet */
	unsigned int saved, fsaved;    /* registers to be saved on the C stack */
	int frameBytes;

	struct Val *vals;
	int depth;
	unsigned int busy, fbusy;      /* registers in use by this byte code */
	unsigned int hold, fhold;      /* those that an exit of it needs */
	int hint;                      /* the local variable that gets the result, or -1 */
	unsigned int nonNull;          /* local variables that are not null */
	int thisSafe;
	struct { int reg, local; } deref[2];    /* reg = address of the object in local */

	struct Local *loc;
	struct Stub stubs[MAXSTUBS];
	int nstubs;
	struct Snap snap[MAXSNAP];
	int nsnap;
	struct Ref refs[MAXREFS];
	int nrefs;
	struct Fixup *fix;
	int nfix, maxfix;
	unsigned long pool[MAXPOOL][2];
	int npool;
	struct PoolRef prefs[MAXPREFS];
	int nprefs;

	/* per byte code */
	int *where;
	short *deep;                   /* depth of the operand stack, -1: never gets there */
	unsigned char *label, *loop;
};

/* -------------------------------------------------------- instructions */

static void W(struct Emit *e, unsigned long v) {
	if(e->pos >= e->max) {
		e->err = 1;
		return;
	}
	e->buf[e->pos++] = v;
}

/* op rt,ra,imm or op rt,imm(ra) */
static void D(struct Emit *e, int op, int rt, int ra, long imm) {
	W(e, (unsigned long)op << 26 | (unsigned long)rt << 21 | (unsigned long)ra << 16 | (imm & 0xFFFF));
}
enum { O_MULLI = 7, O_SUBFIC = 8, O_CMPLWI = 10, O_CMPWI = 11, O_ADDI = 14, O_ADDIS = 15,
       O_ORI = 24, O_ORIS = 25, O_XORI = 26, O_XORIS = 27, O_ANDI = 28, O_ANDIS = 29,
       O_LWZ = 32, O_LBZ = 34, O_STW = 36, O_STWU = 37, O_STB = 38, O_LHZ = 40, O_LHA = 42,
       O_STH = 44, O_LFS = 48, O_LFD = 50, O_STFS = 52, O_STFD = 54 };

/* XO form: op rt,ra,rb */
static void XO(struct Emit *e, int xo, int rt, int ra, int rb) {
	W(e, 31UL << 26 | (unsigned long)rt << 21 | (unsigned long)ra << 16 | (unsigned long)rb << 11 | xo << 1);
}
enum { X_CMPW = 0, X_SUBFC = 8, X_ADDC = 10, X_MULHWU = 11, X_CMPLW = 32, X_SUBF = 40,
       X_MULHW = 75, X_NEG = 104, X_SUBFE = 136, X_ADDE = 138, X_SUBFZE = 200, X_ADDZE = 202,
       X_MULLW = 235, X_ADD = 266, X_DIVW = 491 };

/* X form with the result in ra: op ra,rs,rb */
static void XL(struct Emit *e, int xo, int ra, int rs, int rb) {
	XO(e, xo, rs, ra, rb);
}
enum { L_SLW = 24, L_AND = 28, L_XOR = 316, L_OR = 444, L_SRW = 536, L_SRAW = 792, L_SRAWI = 824,
       L_EXTSH = 922, L_EXTSB = 954 };

static void Rlwinm(struct Emit *e, int ra, int rs, int sh, int mb, int me) {
	W(e, 21UL << 26 | (unsigned long)rs << 21 | (unsigned long)ra << 16 | sh << 11 | mb << 6 | me << 1);
}

static void Mr(struct Emit *e, int rd, int rs) {
	if(rd != rs) XL(e, L_OR, rd, rs, rs);
}

/* A form of the FPU, single = 0 or 1: op ft,fa,fb,fc */
static void FA(struct Emit *e, int single, int xo, int ft, int fa, int fb, int fc) {
	W(e, (single ? 59UL : 63UL) << 26 | (unsigned long)ft << 21 | (unsigned long)fa << 16 |
	     (unsigned long)fb << 11 | fc << 6 | xo << 1);
}
/* X form: op ft,fb */
static void FX(struct Emit *e, int xo, int ft, int fb) {
	W(e, 63UL << 26 | (unsigned long)ft << 21 | (unsigned long)fb << 11 | xo << 1);
}
enum { F_RSP = 12, F_CTIWZ = 15, F_NEG = 40, F_MR = 72 };

static void Li(struct Emit *e, int rd, long v) {
	if(v >= -32768 && v <= 32767) D(e, O_ADDI, rd, 0, v);
	else {
		D(e, O_ADDIS, rd, 0, (v >> 16) & 0xFFFF);
		if(v & 0xFFFF) D(e, O_ORI, rd, rd, v & 0xFFFF);
	}
}

/* The high half of an address whose low half goes into a signed offset */
#define HA(a) ((((unsigned long)(a) + 0x8000) >> 16) & 0xFFFF)
#define LO(a) ((unsigned long)(a) & 0xFFFF)

/* bl or b to a fixed address */
static void Go(struct Emit *e, unsigned long addr, int link) {
	long d = (long)(addr - (e->t->base + 4UL * e->pos));

	if(d >= -0x2000000L && d < 0x2000000L)
		W(e, 18UL << 26 | (d & 0x3FFFFFCUL) | link);
	else {
		/* (with r0: the stubs get values in r11 and r12) */
		D(e, O_ADDIS, R0, 0, addr >> 16);
		D(e, O_ORI, R0, R0, addr & 0xFFFF);
		W(e, 0x7C0903A6);                    /* mtctr r0 */
		W(e, 0x4E800420 | link);             /* bctr, bctrl */
	}
}

/* A branch in the code block, filled in by Patch() or here */
static int Branch(struct Emit *e, int cc) {
	W(e, cc == CC_ALWAYS ? 18UL << 26 : 16UL << 26 | (unsigned long)cc << 16);
	return e->pos - 1;
}

static void Patch(struct Emit *e, int pos, int target) {
	long d = (target - pos) * 4L;

	if(e->err) return;
	if((e->buf[pos] >> 26) == 16) {
		if(d < -32768 || d > 32767) e->err = 1;
		e->buf[pos] = (e->buf[pos] & 0xFFFF0003) | (d & 0xFFFC);
	}
	else e->buf[pos] = (e->buf[pos] & 0xFC000003) | (d & 0x3FFFFFC);
}

static void BranchTo(struct Emit *e, int cc, int target) {
	Patch(e, Branch(e, cc), target);
}

static void CmpConst(struct Emit *e, int r, long c) {
	if(c >= -32768 && c <= 32767) D(e, O_CMPWI, 0, r, c);
	else {
		Li(e, R12, c);
		XO(e, X_CMPW, 0, r, R12);
	}
}

/* ------------------------------------------------ places in the frame */

/* Bytes from r11 to the frame that a version without one would have */
#define LEAF_FRAME(e) (4 * ((e)->t->maxLocals - (e)->t->argSlots))

static int SlotBase(struct Emit *e) { return e->leaf ? R11 : RSTACK; }
static int SlotDisp(struct Emit *e, int slot) {
	return 4 * slot + (e->leaf ? LEAF_FRAME(e) + JIT_FRAME_SIZE : 0);
}
static int LocalBase(struct Emit *e) { return e->leaf ? R11 : RLOCALS; }
static int LocalDisp(struct Emit *e, int n) {
	return 4 * (e->leaf ? n - e->t->argSlots : n);
}
/* Two longs behind the operand stack */
#define SCRATCH(e) SlotDisp(e, (e)->t->maxStack)

/* ---------------------------------------------------------- registers */

static unsigned int UsedRegs(struct Emit *e) {
	unsigned int m = e->hold;
	int i;
	for(i = 0; i < e->depth; i++) if(e->vals[i].t == V_REG) m |= 1u << e->vals[i].r;
	return m;
}

static unsigned int UsedFps(struct Emit *e) {
	unsigned int m = e->fhold;
	int i;
	for(i = 0; i < e->depth; i++)
		if(e->vals[i].t == V_FREG || e->vals[i].t == V_DREG) m |= 1u << e->vals[i].r;
	return m;
}

static int PickReg(struct Emit *e, unsigned int used) {
	unsigned int free = e->temps & ~used, cached = 0;
	int i;

	for(i = 0; i < 2; i++) if(e->deref[i].reg) cached |= 1u << e->deref[i].reg;
	if(free & ~cached) free &= ~cached;
	for(i = 3; i <= 10; i++)
		if(free & (1u << i)) {
			if(e->deref[0].reg == i) e->deref[0].reg = 0;
			if(e->deref[1].reg == i) e->deref[1].reg = 0;
			return i;
		}
	e->err = 1;
	return 3;
}

/* A register for this byte code */
static int AllocReg(struct Emit *e) {
	int r = PickReg(e, UsedRegs(e) | e->busy);
	e->busy |= 1u << r;
	return r;
}

/* The register for a result which the last instruction writes, after it has
   read all operands */
static int ResultReg(struct Emit *e) {
	int i;

	if(e->hint >= 0 && e->loc[e->hint].kind == K_GPR) {
		for(i = 0; i < e->depth; i++)
			if(e->vals[i].t == V_LOCAL && e->vals[i].v == e->hint) break;
		if(i == e->depth) return e->loc[e->hint].reg;
	}
	return PickReg(e, UsedRegs(e));
}

static int AllocFp(struct Emit *e) {
	unsigned int free = e->ftemps & ~(UsedFps(e) | e->fbusy);
	int i;

	for(i = 1; i <= 13; i++)
		if(free & (1u << i)) {
			e->fbusy |= 1u << i;
			return i;
		}
	e->err = 1;
	return 1;
}

static int ResultFp(struct Emit *e, int dbl) {
	int i;

	if(e->hint >= 0 && e->loc[e->hint].kind == (dbl ? K_DBL : K_FLT)) {
		for(i = 0; i < e->depth; i++)
			if((e->vals[i].t == V_FLOC || e->vals[i].t == V_DLOC) && e->vals[i].v == e->hint) break;
		if(i == e->depth) return e->loc[e->hint].reg;
	}
	e->fbusy = 0;
	return AllocFp(e);
}

static void ForgetDeref(struct Emit *e) {
	e->deref[0].reg = e->deref[1].reg = 0;
}

/* ------------------------------------------------------------- values */

static struct Val MkVal(int t, int r, long v) {
	struct Val x;
	x.t = t; x.r = r; x.v = v;
	x.mem = x.nonNull = 0;
	return x;
}
#define MkConst(v) MkVal(V_CONST, 0, v)

static void Push(struct Emit *e, struct Val v) {
	if(e->depth >= e->t->maxStack + 2) {
		e->err = 1;
		return;
	}
	v.mem = 0;
	e->vals[e->depth++] = v;
}
static void PushReg(struct Emit *e, int r) { Push(e, MkVal(V_REG, r, 0)); }
static void PushFp(struct Emit *e, int f, int dbl) {
	Push(e, MkVal(dbl ? V_DREG : V_FREG, f, 0));
	if(dbl) Push(e, MkVal(V_PAD, 0, 0));
}

static struct Val Pop(struct Emit *e) {
	if(e->depth <= 0) {
		e->err = 1;
		return MkConst(0);
	}
	--e->depth;
	/* no other operand gets its register before this byte code is done */
	if(e->vals[e->depth].t == V_REG) e->busy |= 1u << e->vals[e->depth].r;
	if(e->vals[e->depth].t == V_FREG || e->vals[e->depth].t == V_DREG) e->fbusy |= 1u << e->vals[e->depth].r;
	return e->vals[e->depth];
}

/* Writes a value to its place on the operand stack in memory */
static void WriteVal(struct Emit *e, const struct Val *v, int slot) {
	int b = SlotBase(e), d = SlotDisp(e, slot), r = R0;

	switch(v->t) {
		case V_CONST: Li(e, R0, v->v); break;
		case V_LOCAL:
			if(e->loc[v->v].kind == K_GPR) r = e->loc[v->v].reg;
			else D(e, O_LWZ, R0, LocalBase(e), LocalDisp(e, v->v));
			break;
		case V_REG: r = v->r; break;
		case V_FREG: D(e, O_STFS, v->r, b, d); return;
		case V_DREG: D(e, O_STFD, v->r, b, d); return;
		case V_FLOC: D(e, O_STFS, e->loc[v->v].reg, b, d); return;
		case V_DLOC: D(e, O_STFD, e->loc[v->v].reg, b, d); return;
		default: return;           /* V_MEM, V_PAD */
	}
	D(e, O_STW, r, b, d);
}

static void SaveVal(struct Emit *e, int i) {
	if(e->vals[i].mem) return;
	WriteVal(e, &e->vals[i], i);
	e->vals[i].mem = 1;
}

/* Writes all operands but the top ones to memory (they stay known) */
static void FlushBelow(struct Emit *e, int top) {
	int i;
	for(i = 0; i < e->depth - top; i++) SaveVal(e, i);
}
#define Flush(e) FlushBelow(e, 0)

/* After a label or an exit: all operands are in memory */
static void AllInMemory(struct Emit *e, int depth) {
	int i;
	e->depth = depth;
	for(i = 0; i < depth; i++) {
		e->vals[i] = MkVal(V_MEM, 0, i);
		e->vals[i].mem = 1;
	}
}

/* After a call: r0, r3-r12 and f0-f13 have changed. (All operands are in
   memory, too.) */
static void ForgetTemps(struct Emit *e) {
	int i;
	for(i = 0; i < e->depth; i++) {
		struct Val *v = &e->vals[i];
		if(v->t == V_REG || v->t == V_FREG || v->t == V_DREG) {
			if(v->t == V_DREG) {
				v[1].t = V_MEM;
				v[1].v = i + 1;
			}
			v->t = V_MEM;
			v->v = i;
		}
	}
	ForgetDeref(e);
}

/* So many registers have to be free: writes operands to memory if they
   are not, those deep in the stack first */
static void Reserve(struct Emit *e, int regs, int fps) {
	int i, k, n;
	unsigned int m;

	for(i = 0; i < e->depth; i++) {
		for(n = 0, m = e->temps & ~UsedRegs(e); m; m &= m - 1) n++;
		for(k = 0, m = e->ftemps & ~UsedFps(e); m; m &= m - 1) k++;
		if(n >= regs && k >= fps) return;
		SaveVal(e, i);
		if(e->vals[i].t == V_DREG) {
			e->vals[i + 1].t = V_MEM;
			e->vals[i + 1].v = i + 1;
			e->vals[i + 1].mem = 1;
		}
		if(e->vals[i].t == V_REG || e->vals[i].t == V_FREG || e->vals[i].t == V_DREG) {
			e->vals[i].t = V_MEM;
			e->vals[i].v = i;
		}
	}
}

/* Loads a value into the GPR rd */
static void LoadInto(struct Emit *e, int rd, struct Val v) {
	switch(v.t) {
		case V_CONST: Li(e, rd, v.v); break;
		case V_LOCAL:
			if(e->loc[v.v].kind == K_GPR) Mr(e, rd, e->loc[v.v].reg);
			else D(e, O_LWZ, rd, LocalBase(e), LocalDisp(e, v.v));
			break;
		case V_REG: Mr(e, rd, v.r); break;
		case V_MEM: D(e, O_LWZ, rd, SlotBase(e), SlotDisp(e, v.v)); break;
		case V_FREG:
		case V_FLOC:
			D(e, O_STFS, v.t == V_FREG ? v.r : e->loc[v.v].reg, SlotBase(e), SCRATCH(e));
			D(e, O_LWZ, rd, SlotBase(e), SCRATCH(e));
			break;
		default: e->err = 1;       /* halves of a double: byte code that mixes types */
	}
}

/* The value in a register that must not be changed */
static int ToReg(struct Emit *e, struct Val v) {
	int r;

	if(v.t == V_REG) r = v.r;
	else if(v.t == V_LOCAL && e->loc[v.v].kind == K_GPR) return e->loc[v.v].reg;
	else {
		r = AllocReg(e);
		LoadInto(e, r, v);
	}
	e->busy |= 1u << r;
	return r;
}

/* Loads a float or double from the constants behind the code */
static void LoadPool(struct Emit *e, int f, unsigned long hi, unsigned long lo, int dbl) {
	int i;

	if(!dbl) lo = 0xFFFFFFFF;
	for(i = 0; i < e->npool && (e->pool[i][0] != hi || e->pool[i][1] != lo); i++);
	if(i == e->npool) {
		if(i == MAXPOOL) {
			e->err = 1;
			return;
		}
		e->pool[i][0] = hi;
		e->pool[i][1] = lo;
		e->npool++;
	}
	if(e->nprefs == MAXPREFS) {
		e->err = 1;
		return;
	}
	e->prefs[e->nprefs].pos = e->pos;
	e->prefs[e->nprefs++].index = i;
	D(e, O_ADDIS, R12, 0, 0);
	D(e, dbl ? O_LFD : O_LFS, f, R12, 0);
}

/* The float v, or the double v, lo, in an FPR that must not be changed */
static int ToFp(struct Emit *e, struct Val v, struct Val lo, int dbl) {
	int f, b, d;

	if(v.t == V_FREG || v.t == V_DREG) {
		e->fbusy |= 1u << v.r;
		return v.r;
	}
	if(v.t == V_FLOC || v.t == V_DLOC) return e->loc[v.v].reg;
	f = AllocFp(e);
	if(v.t == V_CONST && (!dbl || lo.t == V_CONST)) {
		LoadPool(e, f, v.v & 0xFFFFFFFF, lo.v & 0xFFFFFFFF, dbl);
		return f;
	}
	if(v.t == V_MEM && (!dbl || (lo.t == V_MEM && lo.v == v.v + 1)))
		D(e, dbl ? O_LFD : O_LFS, f, SlotBase(e), SlotDisp(e, v.v));
	else if(v.t == V_LOCAL && e->loc[v.v].kind == K_MEM &&
	        (!dbl || (lo.t == V_LOCAL && lo.v == v.v + 1 && e->loc[lo.v].kind == K_MEM)))
		D(e, dbl ? O_LFD : O_LFS, f, LocalBase(e), LocalDisp(e, v.v));
	else {
		b = SlotBase(e); d = SCRATCH(e);
		LoadInto(e, R0, v);
		D(e, O_STW, R0, b, d);
		if(dbl) {
			LoadInto(e, R0, lo);
			D(e, O_STW, R0, b, d + 4);
		}
		D(e, dbl ? O_LFD : O_LFS, f, b, d);
	}
	return f;
}

static int PopFloat(struct Emit *e) {
	return ToFp(e, Pop(e), MkConst(0), 0);
}
static int PopDouble(struct Emit *e) {
	struct Val lo = Pop(e), hi = Pop(e);
	return ToFp(e, hi, lo, 1);
}
static int PopF(struct Emit *e, int dbl) {
	return dbl ? PopDouble(e) : PopFloat(e);
}

/* ---------------------------------------------------- local variables */

static void PushLocal(struct Emit *e, int n) {
	struct Val v = MkVal(e->loc[n].kind == K_FLT ? V_FLOC : V_LOCAL, 0, n);
	v.nonNull = n < 32 && (e->nonNull >> n & 1);
	Push(e, v);
}

static void PushLocal2(struct Emit *e, int n) {
	if(e->loc[n].kind == K_DBL) {
		Push(e, MkVal(V_DLOC, 0, n));
		Push(e, MkVal(V_PAD, 0, 0));
	}
	else {
		PushLocal(e, n);
		PushLocal(e, n + 1);
	}
}

/* The local variable n gets another value: operands that refer to it need
   their own */
static void KillLocal(struct Emit *e, int n) {
	int i, r = -1;                         /* (all of them get the same one) */

	for(i = 0; i < e->depth; i++) {
		struct Val *v = &e->vals[i];
		if(v->t != V_LOCAL && v->t != V_FLOC && v->t != V_DLOC) continue;
		if(v->v != n) continue;
		if(v->mem) {
			if(v->t == V_DLOC) {
				v[1].t = V_MEM;
				v[1].v = i + 1;
				v[1].mem = 1;
			}
			v->t = V_MEM;
			v->v = i;
		}
		else if(v->t == V_LOCAL) {
			if(r < 0) {
				r = AllocReg(e);
				LoadInto(e, r, *v);
			}
			v->t = V_REG;
			v->r = r;
		}
		else {
			if(r < 0) {
				r = AllocFp(e);
				FX(e, F_MR, r, e->loc[n].reg);
			}
			v->t = v->t == V_DLOC ? V_DREG : V_FREG;
			v->r = r;
		}
	}
	for(i = 0; i < 2; i++) if(e->deref[i].local == n) e->deref[i].reg = 0;
	if(n < 32) e->nonNull &= ~(1u << n);
}

static void StoreLocal(struct Emit *e, int n, struct Val v) {
	int r;

	if(v.t == V_LOCAL && v.v == n) return;
	KillLocal(e, n);
	switch(e->loc[n].kind) {
		case K_GPR: LoadInto(e, e->loc[n].reg, v); break;
		case K_FLT:
			r = ToFp(e, v, MkConst(0), 0);
			if(r != e->loc[n].reg) FX(e, F_MR, e->loc[n].reg, r);
			break;
		case K_MEM:
			if(v.t == V_FREG || v.t == V_FLOC)
				D(e, O_STFS, v.t == V_FREG ? v.r : e->loc[v.v].reg, LocalBase(e), LocalDisp(e, n));
			else {
				if(v.t == V_REG || (v.t == V_LOCAL && e->loc[v.v].kind == K_GPR)) r = ToReg(e, v);
				else LoadInto(e, r = R0, v);
				D(e, O_STW, r, LocalBase(e), LocalDisp(e, n));
			}
			break;
		default: e->err = 1;
	}
	if(v.nonNull && n < 32) e->nonNull |= 1u << n;
}

static void StoreLocal2(struct Emit *e, int n) {
	struct Val lo = Pop(e), hi = Pop(e);
	int f;

	if(e->loc[n].kind == K_DBL || hi.t == V_DREG || hi.t == V_DLOC) {
		if(hi.t == V_DLOC && hi.v == n) return;
		KillLocal(e, n);
		KillLocal(e, n + 1);
		f = ToFp(e, hi, lo, 1);
		if(e->loc[n].kind == K_DBL) {
			if(f != e->loc[n].reg) FX(e, F_MR, e->loc[n].reg, f);
		}
		else if(e->loc[n].kind == K_MEM && e->loc[n + 1].kind == K_MEM)
			D(e, O_STFD, f, LocalBase(e), LocalDisp(e, n));
		else e->err = 1;
		return;
	}
	/* hi may be the local that lo overwrites (lload n; lstore n+1) */
	if(hi.t == V_LOCAL && hi.v == n + 1) {
		f = AllocReg(e);
		LoadInto(e, f, hi);
		hi = MkVal(V_REG, f, 0);
	}
	StoreLocal(e, n + 1, lo);
	StoreLocal(e, n, hi);
}

/* -------------------------------------------------- exits and objects */

/* An exit to the interpreter at pc, with the operands as they are now. Has
   to be called before a byte code takes them */
static int NewExit(struct Emit *e, int pc) {
	struct Stub *s = &e->stubs[e->nstubs];
	int i;

	if(e->nstubs >= MAXSTUBS || e->nsnap + e->depth > MAXSNAP) {
		e->err = 1;
		return 0;
	}
	s->pc = pc;
	s->depth = e->depth;
	s->first = e->nsnap;
	s->cont = -1;
	s->used = 0;
	for(i = 0; i < e->depth; i++) {
		struct Val *v = &e->vals[i];
		if(v->mem || v->t == V_MEM || v->t == V_PAD) continue;
		e->snap[e->nsnap].v = *v;
		e->snap[e->nsnap++].slot = i;
		if(v->t == V_REG) e->hold |= 1u << v->r;
		if(v->t == V_FREG || v->t == V_DREG) e->fhold |= 1u << v->r;
	}
	s->count = e->nsnap - s->first;
	return e->nstubs++;
}

static void StubBranch(struct Emit *e, int stub, int cc) {
	if(e->nrefs >= MAXREFS) {
		e->err = 1;
		return;
	}
	e->refs[e->nrefs].pos = Branch(e, cc);
	e->refs[e->nrefs++].stub = stub;
	e->stubs[stub].used = 1;
}

/* To the interpreter: the operands are in memory */
static void GoLeave(struct Emit *e, int pc, int depth) {
	Li(e, R12, pc);
	Li(e, R0, depth);
	BranchTo(e, CC_ALWAYS, e->leave);
}

static void WriteStubs(struct Emit *e) {
	int i, k;

	for(i = 0; i < e->nstubs && !e->err; i++) {
		struct Stub *s = &e->stubs[i];
		if(!s->used) continue;
		for(k = 0; k < e->nrefs; k++)
			if(e->refs[k].stub == i) Patch(e, e->refs[k].pos, e->pos);
		if(s->cont >= 0) {
			Mr(e, 3, s->reg);
			Li(e, 4, s->ref);
			Go(e, e->t->callStub[0], 1);
			BranchTo(e, CC_ALWAYS, s->cont);
			continue;
		}
		for(k = 0; k < s->count; k++)
			WriteVal(e, &e->snap[s->first + k].v, e->snap[s->first + k].slot);
		GoLeave(e, s->pc, s->depth);
	}
	e->nstubs = e->nrefs = e->nsnap = 0;
}

/* A register with the address of the object: checks the reference */
static int Deref(struct Emit *e, struct Val v, int stub) {
	int i, r, a, n = v.t == V_LOCAL ? (int)v.v : -1;

	if(n >= 0)
		for(i = 0; i < 2; i++)
			if(e->deref[i].reg && e->deref[i].local == n) {
				e->busy |= 1u << e->deref[i].reg;
				return e->deref[i].reg;
			}
	r = ToReg(e, v);
	if(!v.nonNull && !(n >= 0 && n < 32 && (e->nonNull >> n & 1))) {
		D(e, O_CMPWI, 0, r, 0);
		StubBranch(e, stub, CC_EQ);
		if(n >= 0 && n < 32) e->nonNull |= 1u << n;
	}
	a = AllocReg(e);
	D(e, O_LWZ, a, r, 0);
	if(n >= 0) {
		i = !e->deref[0].reg ? 0 : 1;
		if(e->deref[i].reg) {
			e->deref[0] = e->deref[1];
			i = 1;
		}
		e->deref[i].reg = a;
		e->deref[i].local = n;
	}
	return a;
}

/* The object's class must be cls */
static void GuardClass(struct Emit *e, int reg, unsigned long cls, int stub) {
	D(e, O_LWZ, R12, reg, 0);
	D(e, O_LWZ, R12, R12, 0);
	D(e, O_XORIS, R12, R12, cls >> 16);
	D(e, O_CMPLWI, 0, R12, cls & 0xFFFF);
	StubBranch(e, stub, CC_NE);
}

/* The checks of an array access; the element is at disp(return value) */
static int Element(struct Emit *e, struct Val arr, struct Val idx, int shift, int stub, int *disp) {
	int a = Deref(e, arr, stub), i;
	const struct JitTarget *t = e->t;

	*disp = t->arrayDataOffset;
	D(e, O_LWZ, R0, a, t->arrayLengthOffset);
	if(idx.t == V_CONST && idx.v >= 0 && idx.v <= 0xFFF) {
		D(e, O_CMPLWI, 0, R0, idx.v);
		StubBranch(e, stub, CC_LE);
		*disp += idx.v << shift;
		return a;
	}
	i = ToReg(e, idx);
	XO(e, X_CMPLW, 0, i, R0);
	StubBranch(e, stub, CC_GE);
	if(shift) {
		Rlwinm(e, R12, i, shift, 0, 31 - shift);
		i = R12;
	}
	XO(e, X_ADD, R12, a, i);
	return R12;
}

/* ---------------------------------------------------------- branches */

static void AddFixup(struct Emit *e, int target, int abs) {
	if(target < 0 || target >= e->codeLength || e->nfix >= e->maxfix) {
		e->err = 1;
		return;
	}
	e->fix[e->nfix].pos = e->pos;
	e->fix[e->nfix].target = target;
	e->fix[e->nfix++].abs = abs;
}

static void GoTo(struct Emit *e, int cc, int target) {
	/* (a conditional branch reaches 32 KB) */
	if(cc != CC_ALWAYS && e->codeLength > 500) {
		int p = Branch(e, CC_NOT(cc));
		AddFixup(e, target, 0);
		Branch(e, CC_ALWAYS);
		Patch(e, p, e->pos);
		return;
	}
	AddFixup(e, target, 0);
	Branch(e, cc);
}

/* ifeq ... ifle, if_icmpeq ... if_icmple */
static const short condition[6] = { CC_EQ, CC_NE, CC_LT, CC_GE, CC_GT, CC_LE };

/* a <cc> b with the operands exchanged */
static int Swapped(int cc) {
	switch(cc) {
		case CC_LT: return CC_GT;
		case CC_GT: return CC_LT;
		case CC_LE: return CC_GE;
		case CC_GE: return CC_LE;
	}
	return cc;
}

static void CompareBranch(struct Emit *e, int cc, struct Val a, struct Val b, int target) {
	int r, s = 0;

	if(a.t == V_CONST && b.t != V_CONST) {
		struct Val x = a;
		a = b;
		b = x;
		cc = Swapped(cc);
	}
	r = ToReg(e, a);
	if(b.t != V_CONST) s = ToReg(e, b);
	Flush(e);                              /* (changes no register but r0) */
	if(b.t == V_CONST) CmpConst(e, r, b.v);
	else XO(e, X_CMPW, 0, r, s);
	GoTo(e, cc, target);
}

/* -------------------------------------------------------- arithmetic */

static int Log2(unsigned long v) {
	int k;
	if(!v || (v & (v - 1))) return -1;
	for(k = 0; !(v & 1); v >>= 1) k++;
	return k;
}

/* iadd, isub, iand, ior, ixor, also for the halves of a long */
static struct Val Binary(struct Emit *e, int op, struct Val a, struct Val b) {
	int ra, rb, rd, k;
	unsigned long u;
	long c;

	if(a.t == V_CONST && b.t == V_CONST) {
		switch(op) {
			case OP_IADD: return MkConst((long)((unsigned long)a.v + b.v));
			case OP_ISUB: return MkConst((long)((unsigned long)a.v - b.v));
			case OP_IAND: return MkConst(a.v & b.v);
			case OP_IOR: return MkConst(a.v | b.v);
			default: return MkConst(a.v ^ b.v);
		}
	}
	if(a.t == V_CONST) {
		if(op == OP_ISUB) {
			if(a.v >= -32768 && a.v <= 32767) {
				rb = ToReg(e, b);
				rd = ResultReg(e);
				D(e, O_SUBFIC, rd, rb, a.v);
				return MkVal(V_REG, rd, 0);
			}
		}
		else {
			struct Val x = a;
			a = b;
			b = x;
		}
	}
	if(b.t == V_CONST) {
		c = b.v;
		if(op == OP_ISUB) {
			op = OP_IADD;
			c = (long)(0UL - (unsigned long)c);
		}
		u = (unsigned long)c;
		k = -1;
		if(op == OP_IAND) {
			if(!u) return MkConst(0);
			if(!~u) u = 0;                 /* & -1, + 0, | 0, ^ 0 below */
			if(Log2(u + 1) > 0) k = 0;
			else if(!(u >> 16)) k = O_ANDI;
			else if(!(u & 0xFFFF)) k = O_ANDIS;
			else if(Log2(~u + 1) > 0) k = 1;
		}
		else if(op == OP_IADD) k = (c >= -32768 && c <= 32767) ? O_ADDI : !(u & 0xFFFF) ? O_ADDIS : 2;
		else k = !(u >> 16) ? (op == OP_IOR ? O_ORI : O_XORI) : !(u & 0xFFFF) ? (op == OP_IOR ? O_ORIS : O_XORIS) : 3;
		if(!u) return a.t == V_MEM ? MkVal(V_REG, ToReg(e, a), 0) : a;
		if(k >= 0) {
			ra = ToReg(e, a);
			rd = ResultReg(e);
			if(k == 0) Rlwinm(e, rd, ra, 0, 32 - Log2(u + 1), 31);
			else if(k == 1) Rlwinm(e, rd, ra, 0, 0, 31 - Log2(~u + 1));
			else if(k == 2) {
				D(e, O_ADDIS, R12, ra, HA(u));
				D(e, O_ADDI, rd, R12, LO(u));
			}
			else if(k == 3) {
				D(e, op == OP_IOR ? O_ORIS : O_XORIS, ra, R12, u >> 16);
				D(e, op == OP_IOR ? O_ORI : O_XORI, R12, rd, u & 0xFFFF);
			}
			else if(k == O_ADDI || k == O_ADDIS) D(e, k, rd, ra, k == O_ADDI ? c : (long)(u >> 16));
			else D(e, k, ra, rd, (k & 1) ? u >> 16 : u);  /* (the odd ones shift) */
			return MkVal(V_REG, rd, 0);
		}
	}
	ra = ToReg(e, a);
	rb = ToReg(e, b);
	rd = ResultReg(e);
	switch(op) {
		case OP_IADD: XO(e, X_ADD, rd, ra, rb); break;
		case OP_ISUB: XO(e, X_SUBF, rd, rb, ra); break;
		case OP_IAND: XL(e, L_AND, rd, ra, rb); break;
		case OP_IOR: XL(e, L_OR, rd, ra, rb); break;
		default: XL(e, L_XOR, rd, ra, rb); break;
	}
	return MkVal(V_REG, rd, 0);
}

/* The factor and shift that divide by d (Hacker's Delight, 10-1) */
static long Magic(long d, int *shift) {
	const unsigned long two31 = 0x80000000UL;
	unsigned long ad = d < 0 ? 0UL - (unsigned long)d : (unsigned long)d, anc, delta, q1, r1, q2, r2, t;
	int p = 31;

	t = two31 + ((unsigned long)d >> 31);
	anc = t - 1 - t % ad;
	q1 = two31 / anc; r1 = two31 - q1 * anc;
	q2 = two31 / ad; r2 = two31 - q2 * ad;
	do {
		p++;
		q1 = 2 * q1; r1 = 2 * r1;
		if(r1 >= anc) { q1++; r1 -= anc; }
		q2 = 2 * q2; r2 = 2 * r2;
		if(r2 >= ad) { q2++; r2 -= ad; }
		delta = ad - r2;
	} while(q1 < delta || (q1 == delta && r1 == 0));
	*shift = p - 32;
	return d < 0 ? (long)(0UL - (q2 + 1)) : (long)(q2 + 1);
}

static void Divide(struct Emit *e, int isRem, int pc) {
	int ra, rb, rd, k, s, p, q;
	long c, m;
	struct Val a, b;

	if(e->vals[e->depth - 1].t == V_CONST && (c = e->vals[e->depth - 1].v) != 0) {
		Pop(e);
		a = Pop(e);
		if(c == 1 || c == -1) {
			if(isRem) Push(e, MkConst(0));
			else if(c == 1) Push(e, a.t == V_MEM ? MkVal(V_REG, ToReg(e, a), 0) : a);
			else {
				ra = ToReg(e, a);
				rd = ResultReg(e);
				XO(e, X_NEG, rd, ra, 0);
				PushReg(e, rd);
			}
			return;
		}
		ra = ToReg(e, a);
		if((k = Log2((unsigned long)c)) > 0 && k < 31) {
			XL(e, L_SRAWI, R0, ra, k);
			if(isRem) {
				XO(e, X_ADDZE, R0, R0, 0);
				Rlwinm(e, R0, R0, k, 0, 31 - k);
			}
			rd = ResultReg(e);
			if(isRem) XO(e, X_SUBF, rd, R0, ra);
			else XO(e, X_ADDZE, rd, R0, 0);
			PushReg(e, rd);
			return;
		}
		if(c == (long)0x80000000UL) goto plain;
		m = Magic(c, &s);
		Li(e, R12, m);
		XO(e, X_MULHW, R12, R12, ra);
		if(c > 0 && m < 0) XO(e, X_ADD, R12, R12, ra);
		if(c < 0 && m > 0) XO(e, X_SUBF, R12, ra, R12);
		if(s) XL(e, L_SRAWI, R12, R12, s);
		Rlwinm(e, R0, R12, 1, 31, 31);
		if(isRem) {
			XO(e, X_ADD, R12, R12, R0);
			if(c >= -32768 && c <= 32767) D(e, O_MULLI, R12, R12, c);
			else {
				Li(e, R0, c);
				XO(e, X_MULLW, R12, R12, R0);
			}
		}
		rd = ResultReg(e);
		if(isRem) XO(e, X_SUBF, rd, R12, ra);
		else XO(e, X_ADD, rd, R12, R0);
		PushReg(e, rd);
		return;
	plain:
		Push(e, a);
		Push(e, MkConst(c));
	}
	s = NewExit(e, pc);
	b = Pop(e);
	a = Pop(e);
	rb = ToReg(e, b);
	ra = ToReg(e, a);
	D(e, O_CMPWI, 0, rb, 0);
	StubBranch(e, s, CC_EQ);
	/* MIN_VALUE / -1 has no result in divw */
	D(e, O_CMPWI, 0, rb, -1);
	rd = ResultReg(e);
	p = Branch(e, CC_EQ);
	if(isRem) {
		XO(e, X_DIVW, R0, ra, rb);
		XO(e, X_MULLW, R0, R0, rb);
		XO(e, X_SUBF, rd, R0, ra);
	}
	else XO(e, X_DIVW, rd, ra, rb);
	q = Branch(e, CC_ALWAYS);
	Patch(e, p, e->pos);
	if(isRem) Li(e, rd, 0);
	else XO(e, X_NEG, rd, ra, 0);
	Patch(e, q, e->pos);
	PushReg(e, rd);
}

/* lshl (kind 0), lshr (1), lushr (2) */
static void LongShift(struct Emit *e, int kind) {
	struct Val n = Pop(e), lo = Pop(e), hi = Pop(e);
	int k, h, l, rh, rl, rn, p;

	if(n.t == V_CONST) {
		k = n.v & 63;
		if(!k) {
			Push(e, hi.t == V_MEM ? MkVal(V_REG, ToReg(e, hi), 0) : hi);
			Push(e, lo.t == V_MEM ? MkVal(V_REG, ToReg(e, lo), 0) : lo);
			return;
		}
		if(k >= 32) {
			/* (Push() for the half that only moves: it may be a local) */
			if(kind == 0) {
				h = ToReg(e, lo);
				if(k > 32) {
					l = AllocReg(e);
					Rlwinm(e, l, h, k - 32, 0, 63 - k);
					lo = MkVal(V_REG, l, 0);
				}
				else if(lo.t == V_MEM) lo = MkVal(V_REG, h, 0);
				Push(e, lo);
				Push(e, MkConst(0));
				return;
			}
			h = ToReg(e, hi);
			if(k > 32) {
				l = AllocReg(e);
				if(kind == 1) XL(e, L_SRAWI, l, h, k - 32);
				else Rlwinm(e, l, h, 64 - k, k - 32, 31);
				hi = MkVal(V_REG, l, 0);
			}
			else if(hi.t == V_MEM) hi = MkVal(V_REG, h, 0);
			if(kind == 1) {
				rh = AllocReg(e);
				XL(e, L_SRAWI, rh, h, 31);
				PushReg(e, rh);
			}
			else Push(e, MkConst(0));
			Push(e, hi);
			return;
		}
		h = ToReg(e, hi);
		l = ToReg(e, lo);
		rh = AllocReg(e);
		rl = AllocReg(e);
		if(kind == 0) {
			Rlwinm(e, rh, h, k, 0, 31 - k);
			Rlwinm(e, R0, l, k, 32 - k, 31);
			XL(e, L_OR, rh, rh, R0);
			Rlwinm(e, rl, l, k, 0, 31 - k);
		}
		else {
			Rlwinm(e, rl, l, 32 - k, k, 31);
			Rlwinm(e, R0, h, 32 - k, 0, k - 1);
			XL(e, L_OR, rl, rl, R0);
			if(kind == 1) XL(e, L_SRAWI, rh, h, k);
			else Rlwinm(e, rh, h, 32 - k, k, 31);
		}
		PushReg(e, rh);
		PushReg(e, rl);
		return;
	}
	rn = ToReg(e, n);
	h = ToReg(e, hi);
	l = ToReg(e, lo);
	rh = AllocReg(e);
	rl = AllocReg(e);
	/* slw, srw and sraw use 6 bits of the number */
	W(e, 21UL << 26 | (unsigned long)rn << 21 | 12UL << 16 | 26 << 6 | 31 << 1);   /* clrlwi r12,rn,26 */
	D(e, O_SUBFIC, R0, R12, 32);
	if(kind == 0) {
		XL(e, L_SLW, rh, h, R12);
		XL(e, L_SRW, R0, l, R0);
		XL(e, L_OR, rh, rh, R0);
		D(e, O_ADDI, R0, R12, -32);
		XL(e, L_SLW, R0, l, R0);
		XL(e, L_OR, rh, rh, R0);
		XL(e, L_SLW, rl, l, R12);
	}
	else {
		XL(e, L_SRW, rl, l, R12);
		XL(e, L_SLW, R0, h, R0);
		XL(e, L_OR, rl, rl, R0);
		D(e, O_CMPWI, 0, R12, 32);
		D(e, O_ADDI, R0, R12, -32);
		if(kind == 1) {
			p = Branch(e, CC_LT);
			XL(e, L_SRAW, rl, h, R0);
			Patch(e, p, e->pos);
			XL(e, L_SRAW, rh, h, R12);
		}
		else {
			XL(e, L_SRW, R0, h, R0);
			XL(e, L_OR, rl, rl, R0);
			XL(e, L_SRW, rh, h, R12);
		}
	}
	PushReg(e, rh);
	PushReg(e, rl);
}

/* -1, 0 or 1 from cr0; nan = what "unordered" gives */
static void PushCompared(struct Emit *e, int nan) {
	int r = AllocReg(e), p, q;

	Li(e, r, nan > 0 ? -1 : 1);
	p = Branch(e, nan > 0 ? CC_LT : CC_GT);
	Li(e, r, 0);
	q = Branch(e, CC_EQ);
	Li(e, r, nan > 0 ? 1 : -1);
	Patch(e, p, e->pos);
	Patch(e, q, e->pos);
	PushReg(e, r);
}

/* Is the next byte code an if.. that belongs to a comparison at pc? */
static int FusedBranch(struct Emit *e, int pc) {
	return pc + 4 <= e->codeLength && !e->label[pc + 1] &&
	       e->code[pc + 1] >= OP_IFEQ && e->code[pc + 1] <= OP_IFLE;
}

/* ------------------------------------------------------ calls, fields */

static void LoadField(struct Emit *e, int type, int base, long disp, int isStatic) {
	int r;

	if(type == 'F' || type == 'D') {
		r = ResultFp(e, type == 'D');
		D(e, type == 'D' ? O_LFD : O_LFS, r, base, disp);
		PushFp(e, r, type == 'D');
		return;
	}
	if(type == 'J') {
		r = AllocReg(e);
		D(e, O_LWZ, r, base, disp);
		PushReg(e, r);
		r = AllocReg(e);
		D(e, O_LWZ, r, base, disp + 4);
		PushReg(e, r);
		return;
	}
	r = ResultReg(e);
	/* (every field of an object takes a long, a static one is a jvalue) */
	switch(type) {
		case 'Z': D(e, isStatic ? O_LBZ : O_LWZ, r, base, disp); break;
		case 'B':
			D(e, O_LBZ, r, base, disp + (isStatic ? 0 : 3));
			XL(e, L_EXTSB, r, r, 0);
			break;
		case 'C': D(e, O_LHZ, r, base, disp + (isStatic ? 0 : 2)); break;
		case 'S': D(e, O_LHA, r, base, disp + (isStatic ? 0 : 2)); break;
		default: D(e, O_LWZ, r, base, disp); break;
	}
	PushReg(e, r);
}

/* hi, lo: the value, lo only if it has two halves. base must not be r12 for
   a constant */
static void StoreValue(struct Emit *e, int type, struct Val hi, struct Val lo, int base, long disp, int isStatic) {
	int r;

	if(type == 'F' || type == 'D') {
		r = ToFp(e, hi, lo, type == 'D');
		D(e, type == 'D' ? O_STFD : O_STFS, r, base, disp);
		return;
	}
	r = ToReg(e, hi);
	if(isStatic && (type == 'Z' || type == 'B')) D(e, O_STB, r, base, disp);
	else if(isStatic && (type == 'C' || type == 'S')) D(e, O_STH, r, base, disp);
	else D(e, O_STW, r, base, disp);
	if(type == 'J') D(e, O_STW, ToReg(e, lo), base, disp + 4);
}

static int Field(struct Emit *e, void *ctx, int op, int cpIndex, int pc) {
	struct JitField f;
	struct Val hi, lo = MkConst(0);
	int s, a, isStatic = op <= OP_PUTSTATIC;

	if(!e->t->resolveField(ctx, cpIndex, isStatic, &f)) return 0;
	if(!isStatic && f.addr > 0x7FF0) return 0;
	switch(op) {
		case OP_GETSTATIC:
			D(e, O_ADDIS, R12, 0, HA(f.addr));
			if(LO(f.addr) >= 0x7FF8 && LO(f.addr) < 0x8000) {   /* the second half needs the same base */
				D(e, O_ADDI, R12, R12, LO(f.addr));
				f.addr = 0;
			}
			LoadField(e, f.type, R12, LO(f.addr), 1);
			break;
		case OP_PUTSTATIC:
			if(f.type == 'J' || f.type == 'D') lo = Pop(e);
			hi = Pop(e);
			if(f.type == 'F' || f.type == 'D') hi = MkVal(f.type == 'D' ? V_DREG : V_FREG, ToFp(e, hi, lo, f.type == 'D'), 0);
			else {
				hi = MkVal(V_REG, ToReg(e, hi), 0);
				if(f.type == 'J') lo = MkVal(V_REG, ToReg(e, lo), 0);
			}
			D(e, O_ADDIS, R12, 0, HA(f.addr));
			if(LO(f.addr) >= 0x7FF8 && LO(f.addr) < 0x8000) {
				D(e, O_ADDI, R12, R12, LO(f.addr));
				f.addr = 0;
			}
			StoreValue(e, f.type, hi, lo, R12, LO(f.addr), 1);
			break;
		case OP_GETFIELD:
			s = NewExit(e, pc);
			a = Deref(e, Pop(e), s);
			LoadField(e, f.type, a, f.addr, 0);
			break;
		case OP_PUTFIELD:
			s = NewExit(e, pc);
			if(f.type == 'J' || f.type == 'D') lo = Pop(e);
			hi = Pop(e);
			a = Deref(e, Pop(e), s);
			StoreValue(e, f.type, hi, lo, a, f.addr, 0);
			break;
	}
	return 1;
}

/* Methods that only return, or only read or write a field. Returns 0 if it
   is not one of them, before anything has changed */
static int ShortCall(struct Emit *e, int op, const struct JitDirect *d, const struct JitCall *c, int pc) {
	const unsigned char *p = d->byteCode;
	int s, o;

	if(!p || d->synchronized || d->guard) return 0;
	if(p[0] == OP_RETURN) {
		if(op != OP_INVOKESTATIC) {
			s = NewExit(e, pc);
			o = e->depth - 1 - c->args;
			if(!e->vals[o].nonNull) {
				int r = ToReg(e, e->vals[o]);
				D(e, O_CMPWI, 0, r, 0);
				StubBranch(e, s, CC_EQ);
			}
		}
		for(o = c->args + (op != OP_INVOKESTATIC); o > 0; o--) Pop(e);
		return 1;
	}
	if(op != OP_INVOKESTATIC && c->args == 0 && d->codeLength == 5 && p[0] == OP_ALOAD_0 && p[1] == OP_GETFIELD &&
	   p[4] >= OP_IRETURN && p[4] <= OP_ARETURN)
		return Field(e, d->ctx, OP_GETFIELD, (int)rd16u(p + 2), pc);
	if(op != OP_INVOKESTATIC && c->args >= 1 && c->result == 0 && d->codeLength == 6 && p[0] == OP_ALOAD_0 &&
	   p[2] == OP_PUTFIELD && p[5] == OP_RETURN &&
	   (p[1] == OP_ILOAD_0 + 1 || p[1] == OP_LLOAD_0 + 1 || p[1] == OP_FLOAD_0 + 1 || p[1] == OP_DLOAD_0 + 1 || p[1] == OP_ALOAD_0 + 1) &&
	   c->args == ((p[1] == OP_LLOAD_0 + 1 || p[1] == OP_DLOAD_0 + 1) ? 2 : 1))
		return Field(e, d->ctx, OP_PUTFIELD, (int)rd16u(p + 3), pc);
	if(op == OP_INVOKESTATIC && c->args == 0 && d->codeLength == 4 && p[0] == OP_GETSTATIC &&
	   p[3] >= OP_IRETURN && p[3] <= OP_ARETURN)
		return Field(e, d->ctx, OP_GETSTATIC, (int)rd16u(p + 1), pc);
	return 0;
}

static void Result(struct Emit *e, const struct JitCall *c) {
	if(c->type == 'F' || c->type == 'D') PushFp(e, 1, c->type == 'D');
	else if(c->result) {
		PushReg(e, 3);
		if(c->result == 2) PushReg(e, 4);
	}
}

static void Call(struct Emit *e, int op, const struct JitCall *c, const struct JitDirect *d, int pc) {
	int o = 0, s = -1, i, slots = c->args + (op != OP_INVOKESTATIC);
	struct Val obj = MkConst(0);

	Flush(e);
	if(op != OP_INVOKESTATIC) {
		obj = e->vals[e->depth - slots];
		o = ToReg(e, obj);
	}
	D(e, O_ADDI, R0, 0, pc + 3);
	D(e, O_STW, R0, RFRAME, JIT_FRAME_PC);
	D(e, O_ADDI, R11, RSTACK, 4 * e->depth);
	if(d) {
		if(op != OP_INVOKESTATIC) {
			/* null, or another class: the stub */
			s = NewExit(e, pc);
			e->stubs[s].reg = o;
			e->stubs[s].ref = c->ref;
			e->stubs[s].cont = 0;
			if(!obj.nonNull) {
				D(e, O_CMPWI, 0, o, 0);
				StubBranch(e, s, CC_EQ);
			}
			if(d->guard) GuardClass(e, o, d->guard, s);
		}
		if(d->code) Go(e, d->code, 1);
		else {
			Li(e, 4, d->method);
			D(e, O_LWZ, R12, 4, JIT_METHOD_DIRECT);
			W(e, 0x7D8903A6);            /* mtctr r12 */
			W(e, 0x4E800421);            /* bctrl */
		}
		if(s >= 0) e->stubs[s].cont = e->pos;
	}
	else {
		if(op != OP_INVOKESTATIC) Mr(e, 3, o);
		Li(e, 4, c->ref);
		Go(e, e->t->callStub[op - OP_INVOKEVIRTUAL], 1);
	}
	if(obj.t == V_LOCAL && obj.v < 32) e->nonNull |= 1u << obj.v;
	for(i = 0; i < slots; i++) Pop(e);
	ForgetTemps(e);
	Result(e, c);
}

/* Results of a call that are on the operand stack in memory */
static void PushMem(struct Emit *e, int n) {
	while(n-- > 0) {
		Push(e, MkVal(V_MEM, 0, e->depth));
		if(!e->err) e->vals[e->depth - 1].mem = 1;
	}
}

/* A byte code that JitSlowOp() does */
static void HelperOp(struct Emit *e, int pc, int pops, int pushes) {
	Flush(e);
	Li(e, 5, pc);
	Li(e, 6, e->depth);
	Go(e, e->t->opStub, 1);
	while(pops-- > 0) Pop(e);
	ForgetTemps(e);
	PushMem(e, pushes);
}

/* ------------------------------------------------- start and end code */

static void SaveRegs(struct Emit *e, int save) {
	int i, d = 16;

	for(i = 14; i < 32; i++)
		if(e->fsaved >> i & 1) {
			D(e, save ? O_STFD : O_LFD, i, 1, d);
			d += 8;
		}
	for(i = 14; i < 31; i++)
		if(e->saved >> i & 1) {
			D(e, save ? O_STW : O_LWZ, i, 1, d);
			d += 4;
		}
}

static void Prologue(struct Emit *e) {
	W(e, 0x7C0802A6);                                /* mflr r0 */
	D(e, O_STWU, 1, 1, -e->frameBytes);
	D(e, O_STW, R0, 1, e->frameBytes + 4);
	SaveRegs(e, 1);
}

static void Epilogue(struct Emit *e) {
	D(e, O_LWZ, R0, 1, e->frameBytes + 4);
	SaveRegs(e, 0);
	W(e, 0x7C0803A6);                                /* mtlr r0 */
	D(e, O_ADDI, 1, 1, e->frameBytes);
}

/* Reads the local variables that have registers from the frame, or writes
   them back: the first n */
static void MoveLocals(struct Emit *e, int load, int n) {
	int i;

	for(i = 0; i < n; i++) {
		struct Local *l = &e->loc[i];
		if(l->kind == K_MEM || l->kind == K_DLO || (!load && !l->written)) continue;
		D(e, l->kind == K_GPR ? (load ? O_LWZ : O_STW) : l->kind == K_FLT ? (load ? O_LFS : O_STFS) : (load ? O_LFD : O_STFD),
		  l->reg, LocalBase(e), LocalDisp(e, i));
	}
}

/* The fields of the frame at fd(r11), whose end is in r12. Changes r0, r3 */
static void WriteFrame(struct Emit *e, int fd) {
	const struct JitTarget *t = e->t;

	Li(e, 3, t->method);
	D(e, O_STW, 3, R11, fd);
	D(e, O_STW, RFRAME, R11, fd + JIT_FRAME_PREV);
	D(e, O_STW, RFRAME, R11, fd + JIT_FRAME_CALLER);
	Li(e, R0, 0);
	D(e, O_STW, R0, R11, fd + JIT_FRAME_HANDLE);
	Li(e, 3, 1);
	D(e, O_STW, 3, R11, fd + JIT_FRAME_FLAGS);
	Li(e, 3, t->maxLocals);
	D(e, O_STW, 3, R11, fd + JIT_FRAME_LOCALSIZE);
	Li(e, 3, t->maxStack + 2);
	D(e, O_STW, 3, R11, fd + JIT_FRAME_STACKSIZE);
	D(e, O_STW, R12, R11, fd + JIT_FRAME_END);
}

static void Return(struct Emit *e) {
	int p;

	if(e->leaf) {
		W(e, 0x4E800020);                            /* blr */
		return;
	}
	if(e->epilogue >= 0) {
		BranchTo(e, CC_ALWAYS, e->epilogue);
		return;
	}
	e->epilogue = e->pos;
	if(e->t->isSync) {
		/* locked by the entry for calls? */
		D(e, O_LWZ, R12, 1, 8);
		D(e, O_CMPWI, 0, R12, 0);
		p = Branch(e, CC_EQ);
		Go(e, e->t->unlockStub, 1);
		Patch(e, p, e->pos);
	}
	Epilogue(e);
	D(e, O_STW, RFRAME, RTHREAD, JIT_THREAD_FRAME);
	W(e, 0x4E800020);
}

/* The code that leaves to the interpreter, and the entries. Returns the
   entry for calls or -1 */
static int StartCode(struct Emit *e) {
	const struct JitTarget *t = e->t;
	int extra = t->maxLocals - t->argSlots, fd = 4 * extra, end = fd + JIT_FRAME_SIZE + 4 * (t->maxStack + 2);
	int direct, p1;

	e->leave = e->pos;
	if(e->leaf) {
		D(e, O_STW, R12, R11, fd + JIT_FRAME_PC);
		D(e, O_STW, R0, R11, fd + JIT_FRAME_STACKPTR);
		MoveLocals(e, 0, t->maxLocals);
		D(e, O_ADDI, R12, R11, end);
		WriteFrame(e, fd);
		D(e, O_ADDI, R0, R11, -4 * t->argSlots);
		D(e, O_STW, R0, R11, fd + JIT_FRAME_LOCALS);
		D(e, O_ADDI, R0, R11, fd + JIT_FRAME_SIZE);
		D(e, O_STW, R0, R11, fd + JIT_FRAME_STACK);
		D(e, O_ADDI, 3, R11, fd);
		D(e, O_STW, 3, RTHREAD, JIT_THREAD_FRAME);
		Go(e, t->leaveStub, 0);
		direct = e->pos;
		MoveLocals(e, 1, t->argSlots);
		return direct;
	}

	Patch(e, 0, e->pos);
	D(e, O_STW, R12, RFRAME, JIT_FRAME_PC);
	D(e, O_STW, R0, RFRAME, JIT_FRAME_STACKPTR);
	Patch(e, 1, e->pos);
	MoveLocals(e, 0, t->maxLocals);
	Mr(e, 3, RFRAME);
	Epilogue(e);
	Go(e, t->leaveStub, 0);

	/* from JitEnterStub: r3 = where to, r4 = the frame */
	Patch(e, 2, e->pos);
	Prologue(e);
	W(e, 0x7C6903A6);                                /* mtctr r3 */
	Mr(e, RFRAME, 4);
	D(e, O_LWZ, RLOCALS, 4, JIT_FRAME_LOCALS);
	D(e, O_LWZ, RSTACK, 4, JIT_FRAME_STACK);
	if(t->isSync) {
		Li(e, R0, 0);
		D(e, O_STW, R0, 1, 8);
	}
	MoveLocals(e, 1, t->maxLocals);
	W(e, 0x4E800420);                                /* bctr */

	if(!t->direct || extra < 0) return -1;
	/* no room: the VM makes the call */
	p1 = e->pos;
	Go(e, t->slowStub, 0);
	direct = e->pos;
	D(e, O_ADDI, R12, R11, end);
	D(e, O_LWZ, R0, RTHREAD, JIT_THREAD_LIMIT);
	XO(e, X_CMPLW, 0, R12, R0);
	BranchTo(e, CC_GT, p1);
	D(e, O_LWZ, R0, RTHREAD, JIT_THREAD_STACK);
	XO(e, X_CMPLW, 0, 1, R0);
	BranchTo(e, CC_LT, p1);
	Prologue(e);
	WriteFrame(e, fd);                               /* (leaves 0 in r0) */
	D(e, O_STW, R0, R11, fd + JIT_FRAME_PC);
	D(e, O_STW, R0, R11, fd + JIT_FRAME_STACKPTR);
	D(e, O_ADDI, RLOCALS, R11, -4 * t->argSlots);
	D(e, O_STW, RLOCALS, R11, fd + JIT_FRAME_LOCALS);
	D(e, O_ADDI, RSTACK, R11, fd + JIT_FRAME_SIZE);
	D(e, O_STW, RSTACK, R11, fd + JIT_FRAME_STACK);
	D(e, O_ADDI, RFRAME, R11, fd);
	D(e, O_STW, RFRAME, RTHREAD, JIT_THREAD_FRAME);
	if(t->isSync) {
		if(t->syncClass) Li(e, 3, t->syncClass);
		else D(e, O_LWZ, 3, RLOCALS, 0);
		D(e, O_STW, 3, 1, 8);
		Go(e, t->lockStub, 1);
	}
	MoveLocals(e, 1, t->argSlots);
	return direct;
}

/* ---------------------------------------------------- the byte codes */

/* What a byte code does to the depth of the operand stack */
static int StackDelta(struct Emit *e, int pc, int *ok) {
	const unsigned char *p = e->code + pc;
	int op = *p, type;
	struct JitCall c;

	if(op == OP_WIDE) op = p[1];
	if(op == 0) return 0;
	if(op <= 0x08) return 1;                          /* constants */
	if(op <= 0x0A) return 2;
	if(op <= 0x0D) return 1;
	if(op <= 0x0F) return 2;
	if(op <= 0x13) return 1;
	if(op == 0x14) return 2;
	if(op <= OP_ALOAD) return op == OP_LLOAD || op == OP_DLOAD ? 2 : 1;
	if(op < OP_IALOAD) return ((op - OP_ILOAD_0) >> 2) & 1 ? 2 : 1;
	if(op < OP_ISTORE) return op == OP_LALOAD || op == OP_DALOAD ? 0 : -1;
	if(op <= OP_ASTORE) return op == OP_LSTORE || op == OP_DSTORE ? -2 : -1;
	if(op < OP_IASTORE) return ((op - OP_ISTORE_0) >> 2) & 1 ? -2 : -1;
	if(op < OP_POP) return op == OP_LASTORE || op == OP_DASTORE ? -4 : -3;
	switch(op) {
		case OP_POP: return -1;
		case OP_POP2: return -2;
		case OP_DUP: case OP_DUP_X1: case OP_DUP_X2: return 1;
		case OP_DUP2: case OP_DUP2_X1: case OP_DUP2_X2: return 2;
		case OP_SWAP: return 0;
		case OP_I2L: case 0x87: case 0x8C: case 0x8D: return 1;      /* i2d f2l f2d */
		case OP_L2I: case 0x89: case 0x8E: case 0x90: return -1;     /* l2f d2i d2f */
		case 0x86: case 0x8A: case 0x8B: case 0x8F: return 0;        /* i2f l2d f2i d2l */
		case OP_I2B: case OP_I2C: case OP_I2S: case OP_IINC: return 0;
		case OP_LCMP: case 0x97: case 0x98: return -3;
		case 0x95: case 0x96: return -1;
		case OP_GOTO: case 0xA8: case OP_RET: return 0;
		case OP_TABLESWITCH: case OP_LOOKUPSWITCH: return -1;
		case OP_IFNULL: case OP_IFNONNULL: return -1;
		case OP_GETSTATIC: case OP_PUTSTATIC: case OP_GETFIELD: case OP_PUTFIELD:
			type = e->t->fieldType(e->t->ctx, (int)rd16u(p + 1));
			if(!type) *ok = 0;
			type = type == 'J' || type == 'D' ? 2 : 1;
			return op == OP_GETSTATIC ? type : op == OP_PUTSTATIC ? -type : op == OP_GETFIELD ? type - 1 : -type - 1;
		case OP_INVOKEVIRTUAL: case OP_INVOKESPECIAL: case OP_INVOKESTATIC: case OP_INVOKEINTERFACE:
			if(!e->t->resolveCall(e->t->ctx, (int)rd16u(p + 1), &c)) {
				*ok = 0;
				return 0;
			}
			return c.result - c.args - (op != OP_INVOKESTATIC);
#ifdef JAMIGA_JDK17
		case OP_INVOKEDYNAMIC:
			if(!e->t->resolveCall(e->t->ctx, (int)rd16u(p + 1), &c)) {
				*ok = 0;
				return 0;
			}
			return c.result - c.args;
#endif
		case OP_NEW: return 1;
		case OP_NEWARRAY: case OP_ANEWARRAY: case OP_ARRAYLENGTH: return 0;
		case OP_CHECKCAST: case OP_INSTANCEOF: return 0;
		case OP_MONITORENTER: case OP_MONITOREXIT: return -1;
		case OP_MULTIANEWARRAY: return 1 - p[3];
	}
	if(op >= OP_IFEQ && op <= OP_IFLE) return -1;
	if(op >= OP_IF_ICMPEQ && op <= OP_IF_ACMPNE) return -2;
	if(op >= OP_IADD && op < OP_INEG) return op & 1 ? -2 : -1;
	if(op >= OP_INEG && op < OP_ISHL) return 0;
	if(op >= OP_ISHL && op <= OP_LUSHR) return -1;
	if(op >= OP_IAND && op <= OP_LXOR) return op & 1 ? -2 : -1;
	if((op >= OP_IRETURN && op <= OP_RETURN) || op == OP_ATHROW) return 0;
	*ok = 0;
	return 0;
}

/* Is it a byte code after which the next one does not run? */
static int Ends(int op) {
	return op == OP_GOTO || op == OP_RET || op == OP_TABLESWITCH || op == OP_LOOKUPSWITCH ||
	       (op >= OP_IRETURN && op <= OP_RETURN) || op == OP_ATHROW;
}

/* The nth target of the byte code at pc, -1 = no more */
static int Target(const unsigned char *code, int pc, int n) {
	const unsigned char *p = code + pc, *b;
	int op = *p;

	if((op >= OP_IFEQ && op <= 0xA8) || op == OP_IFNULL || op == OP_IFNONNULL)
		return n ? -1 : pc + rd16s(p + 1);
	if(op != OP_TABLESWITCH && op != OP_LOOKUPSWITCH) return -1;
	b = p + 1 + (3 - (pc & 3));
	if(n == 0) return pc + (int)rd32s(b);
	n--;
	if(op == OP_TABLESWITCH) return n <= rd32s(b + 8) - rd32s(b + 4) ? pc + (int)rd32s(b + 12 + 4 * n) : -1;
	return n < rd32s(b + 4) ? pc + (int)rd32s(b + 12 + 8 * n) : -1;
}

/* The local variable and type of a load or store: number, or -1 */
static int LocalOp(const unsigned char *p, int *use, int *store) {
	int op = *p, n, type, wide = 0;

	if(op == OP_WIDE) {
		wide = 1;
		op = p[1];
	}
	*store = 0;
	if(op == OP_RET || op == OP_IINC) {
		*use = USE_INT;
		*store = op == OP_IINC;
		return wide ? (int)rd16u(p + 2) : p[1];
	}
	if(op >= OP_ILOAD && op <= OP_ALOAD) type = op - OP_ILOAD;
	else if(op >= OP_ISTORE && op <= OP_ASTORE) {
		type = op - OP_ISTORE;
		*store = 1;
	}
	else if(op >= OP_ILOAD_0 && op <= OP_ALOAD_3) {
		n = (op - OP_ILOAD_0) & 3;
		type = (op - OP_ILOAD_0) >> 2;
		goto found;
	}
	else if(op >= OP_ISTORE_0 && op <= OP_ASTORE_3) {
		*store = 1;
		n = (op - OP_ISTORE_0) & 3;
		type = (op - OP_ISTORE_0) >> 2;
		goto found;
	}
	else return -1;
	n = wide ? (int)rd16u(p + 2) : p[1];
found:
	*use = type == 2 ? USE_FLT : type == 3 ? USE_DHI : type == 1 ? USE_INT << 4 : USE_INT;   /* (<< 4: a long) */
	return n;
}

/*
 * The first look at the byte code: branch targets, loops, local variables
 * and the depth of the operand stack. Returns 0 if it cannot be translated.
 */
static int Scan(struct Emit *e) {
	const unsigned char *code = e->code;
	int pc, len, n, k, t, use, store, ok = 1, depth, again, rounds = 0, loops = 0;

	for(pc = 0; pc < e->codeLength; pc += len) {
		len = InsnLength(code, e->codeLength, pc);
		if(!len) return 0;
		for(k = 0; (t = Target(code, pc, k)) != -1; k++) {
			if(t < 0 || t >= e->codeLength) return 0;
			e->label[t] = 1;
			if(t <= pc && loops++ < 100)
				for(n = t; n <= pc; n++) if(e->loop[n] < 5) e->loop[n]++;
		}
		e->deep[pc] = -1;
	}
	for(k = 0; (t = e->t->handler(e->t->ctx, k)) >= 0; k++) {
		if(t >= e->codeLength) return 0;
		e->label[t] = 1;
		e->deep[t] = 1;
	}
	for(pc = 0; pc < e->codeLength; pc += len) {
		long weight = 1L << (3 * e->loop[pc]);
		len = InsnLength(code, e->codeLength, pc);
		n = LocalOp(code + pc, &use, &store);
		if(n < 0) continue;
		if(n + (use > USE_FLT) >= e->t->maxLocals) return 0;
		if(use == USE_INT << 4) {
			e->loc[n + 1].uses |= USE_INT;
			e->loc[n + 1].weight += weight;
			e->loc[n + 1].written |= store;
			use = USE_INT;
		}
		if(use == USE_DHI) {
			e->loc[n + 1].uses |= USE_DLO;
			e->loc[n + 1].written |= store;
		}
		e->loc[n].uses |= use;
		e->loc[n].weight += weight;
		e->loc[n].written |= store;
		if(n == 0 && store) e->thisSafe = 0;
	}

	/* the depth */
	do {
		again = 0;
		depth = rounds ? -1 : 0;
		for(pc = 0; pc < e->codeLength; pc += len) {
			int op = code[pc];
			len = InsnLength(code, e->codeLength, pc);
			if(depth >= 0) {
				if(e->deep[pc] < 0) {
					e->deep[pc] = depth;
					e->label[pc] |= 2;           /* (new in this round) */
				}
				else if(e->deep[pc] != depth) return 0;
			}
			depth = e->deep[pc];
			if(depth < 0) continue;
			n = depth;
			depth += StackDelta(e, pc, &ok);
			if(!ok || depth < 0 || depth > e->t->maxStack) return 0;
			for(k = 0; (t = Target(code, pc, k)) != -1; k++) {
				n = depth + (op == 0xA8);            /* jsr */
				if(e->deep[t] < 0) {
					e->deep[t] = n;
					if(t < pc) again = 1;
				}
				else if(e->deep[t] != n) return 0;
			}
			if(Ends(op == OP_WIDE ? code[pc + 1] : op)) depth = -1;
		}
	} while(again && ++rounds < 20);
	for(pc = 0; pc < e->codeLength; pc++) e->label[pc] &= 1;
	return !again;
}

/* Gives registers to the local variables that are used most */
static void AssignLocals(struct Emit *e) {
	int i, best, isFp, ngpr = 0, nfpr = 0;
	int maxGpr = e->leaf ? 4 : 14, maxFpr = e->leaf ? 6 : 18;
	struct Local *l = e->loc;

	e->saved = 7u << 28;                             /* r28-r30 */
	e->fsaved = 0;
	e->temps = 0x7F8;                                /* r3-r10 */
	e->ftemps = 0x3FFE;                              /* f1-f13 */
	for(i = 0; i < e->t->maxLocals; i++) l[i].kind = K_MEM;
	for(;;) {
		best = -1;
		for(i = 0; i < e->t->maxLocals; i++) {
			/* what a register costs: to save and restore it, and to load it */
			long min = e->leaf ? (i < e->t->argSlots) : 3;
			if(l[i].kind != K_MEM || l[i].weight <= min) continue;
			if(l[i].uses == USE_DHI) {
				if(l[i + 1].uses != USE_DLO) continue;
				isFp = 1;
			}
			else if(l[i].uses == USE_FLT) isFp = 1;
			else if(l[i].uses == USE_INT) isFp = 0;
			else continue;
			if(isFp ? nfpr >= maxFpr : ngpr >= maxGpr) continue;
			if(best < 0 || l[i].weight > l[best].weight) best = i;
		}
		if(best < 0) break;
		l += best;
		if(l->uses == USE_INT) {
			l->kind = K_GPR;
			if(e->leaf) {
				l->reg = 10 - ngpr++;
				e->temps &= ~(1u << l->reg);
			}
			else {
				l->reg = 27 - ngpr++;
				e->saved |= 1u << l->reg;
			}
		}
		else {
			l->kind = l->uses == USE_FLT ? K_FLT : K_DBL;
			if(l->kind == K_DBL) l[1].kind = K_DLO;
			if(e->leaf) {
				l->reg = 13 - nfpr++;
				e->ftemps &= ~(1u << l->reg);
			}
			else {
				l->reg = 31 - nfpr++;
				e->fsaved |= 1u << l->reg;
			}
		}
		l = e->loc;
	}
	e->frameBytes = (16 + 8 * nfpr + 4 * (ngpr + 3) + 15) & ~15;
}

static int IsConst(const struct Val *v) { return v->t == V_CONST; }

/* 1 = translated, 0 = the interpreter has to do it */
static int EmitOp(struct Emit *e, int pc, int op, int wide, int n) {
	const struct JitTarget *t = e->t;
	const unsigned char *p = e->code + pc;
	struct Val a, b, c, d;
	int i, r, s, k, dbl, disp;

	switch(op) {
		case OP_NOP: break;
		case OP_ACONST_NULL: case OP_FCONST_0: Push(e, MkConst(0)); break;
		case 0x02: case 0x03: case 0x04: case 0x05: case 0x06: case 0x07: case 0x08:
			Push(e, MkConst((long)op - 3));
			break;
		case OP_LCONST_0: case OP_LCONST_1:
			Push(e, MkConst(0));
			Push(e, MkConst(op - OP_LCONST_0));
			break;
		case OP_FCONST_1: Push(e, MkConst(0x3F800000L)); break;
		case OP_FCONST_2: Push(e, MkConst(0x40000000L)); break;
		case OP_DCONST_0: case OP_DCONST_1:
			Push(e, MkConst(op == OP_DCONST_1 ? 0x3FF00000L : 0));
			Push(e, MkConst(0));
			break;
		case OP_BIPUSH: Push(e, MkConst((long)(signed char)p[1])); break;
		case OP_SIPUSH: Push(e, MkConst((long)rd16s(p + 1))); break;

		case OP_LDC: case OP_LDC_W: case OP_LDC2_W: {
			unsigned long v[2];
			i = t->resolveConst(t->ctx, op == OP_LDC ? p[1] : (int)rd16u(p + 1), v);
			if(!i) {
				if(!t->opStub || e->leaf) return 0;
				HelperOp(e, pc, 0, op == OP_LDC2_W ? 2 : 1);
				break;
			}
			Push(e, MkConst((long)v[0]));
			if(i == 2) Push(e, MkConst((long)v[1]));
			break;
		}

		case 0x1A: case 0x1B: case 0x1C: case 0x1D: case 0x22: case 0x23: case 0x24: case 0x25:
		case 0x2A: case 0x2B: case 0x2C: case 0x2D:
			n = (op - OP_ILOAD_0) & 3;           /* fall through */
		case OP_ILOAD: case OP_FLOAD: case OP_ALOAD:
			PushLocal(e, n);
			break;
		case 0x1E: case 0x1F: case 0x20: case 0x21: case 0x26: case 0x27: case 0x28: case 0x29:
			n = (op - OP_ILOAD_0) & 3;           /* fall through */
		case OP_LLOAD: case OP_DLOAD:
			PushLocal2(e, n);
			break;
		case 0x3B: case 0x3C: case 0x3D: case 0x3E: case 0x43: case 0x44: case 0x45: case 0x46:
		case 0x4B: case 0x4C: case 0x4D: case 0x4E:
			n = (op - OP_ISTORE_0) & 3;          /* fall through */
		case OP_ISTORE: case OP_FSTORE: case OP_ASTORE:
			a = Pop(e);
			StoreLocal(e, n, a);
			break;
		case 0x3F: case 0x40: case 0x41: case 0x42: case 0x47: case 0x48: case 0x49: case 0x4A:
			n = (op - OP_ISTORE_0) & 3;          /* fall through */
		case OP_LSTORE: case OP_DSTORE:
			StoreLocal2(e, n);
			break;

		case OP_POP2: Pop(e);                    /* fall through */
		case OP_POP: Pop(e); break;

		case OP_DUP: case OP_DUP_X1: case OP_DUP_X2: case OP_DUP2: case OP_DUP2_X1: case OP_DUP2_X2: case OP_SWAP: {
			/* what comes out: numbers of the operands, 0 = the one on top */
			static const char *const order[] = { "00", "010", "0210", "1010", "10210", "103210", "01" };
			const char *o = order[op - OP_DUP];
			struct Val v[4];
			k = op == OP_DUP ? 1 : op == OP_DUP_X1 || op == OP_DUP2 || op == OP_SWAP ? 2 : op == OP_DUP2_X2 ? 4 : 3;
			for(i = 0; i < k; i++) v[i] = Pop(e);
			for(i = k - 1; i >= 0; i--) {
				if(v[i].t != V_MEM) continue;
				v[i] = MkVal(V_REG, ToReg(e, v[i]), 0);
			}
			for(; *o; o++) Push(e, v[*o - '0']);
			break;
		}

		case OP_IADD: case OP_ISUB: case OP_IAND: case OP_IOR: case OP_IXOR:
			b = Pop(e); a = Pop(e);
			Push(e, Binary(e, op, a, b));
			break;
		case OP_INEG:
			i = ToReg(e, Pop(e));
			r = ResultReg(e);
			XO(e, X_NEG, r, i, 0);
			PushReg(e, r);
			break;
		case OP_IMUL:
			b = Pop(e); a = Pop(e);
			if(IsConst(&a)) { c = a; a = b; b = c; }
			i = ToReg(e, a);
			if(IsConst(&b) && ((k = Log2((unsigned long)b.v & 0xFFFFFFFF)) >= 0 || (b.v >= -32768 && b.v <= 32767))) {
				r = ResultReg(e);
				if(k >= 0) Rlwinm(e, r, i, k, 0, 31 - k);
				else D(e, O_MULLI, r, i, b.v);
			}
			else {
				k = ToReg(e, b);
				r = ResultReg(e);
				XO(e, X_MULLW, r, i, k);
			}
			PushReg(e, r);
			break;
		case OP_IDIV: case OP_IREM:
			Divide(e, op == OP_IREM, pc);
			break;
		case OP_ISHL: case OP_ISHR: case OP_IUSHR:
			b = Pop(e); a = Pop(e);
			i = ToReg(e, a);
			if(IsConst(&b)) {
				k = b.v & 31;
				r = ResultReg(e);
				if(op == OP_ISHL) Rlwinm(e, r, i, k, 0, 31 - k);
				else if(op == OP_ISHR) XL(e, L_SRAWI, r, i, k);
				else Rlwinm(e, r, i, (32 - k) & 31, k, 31);
			}
			else {
				Rlwinm(e, R0, ToReg(e, b), 0, 27, 31);
				r = ResultReg(e);
				XL(e, op == OP_ISHL ? L_SLW : op == OP_ISHR ? L_SRAW : L_SRW, r, i, R0);
			}
			PushReg(e, r);
			break;
		case OP_IINC: {
			long v = wide ? (long)rd16s(p + 4) : (long)(signed char)p[2];
			if(!v) break;
			KillLocal(e, n);
			if(e->loc[n].kind == K_GPR) D(e, O_ADDI, e->loc[n].reg, e->loc[n].reg, v);
			else {
				D(e, O_LWZ, R12, LocalBase(e), LocalDisp(e, n));
				D(e, O_ADDI, R12, R12, v);
				D(e, O_STW, R12, LocalBase(e), LocalDisp(e, n));
			}
			break;
		}
		case OP_I2L:
			a = Pop(e);
			if(IsConst(&a)) Push(e, MkConst(a.v < 0 ? -1 : 0));
			else {
				i = ToReg(e, a);
				if(a.t == V_MEM) a = MkVal(V_REG, i, 0);
				r = AllocReg(e);
				XL(e, L_SRAWI, r, i, 31);
				PushReg(e, r);
			}
			Push(e, a);
			break;
		case OP_L2I:
			a = Pop(e);
			if(a.t == V_MEM) a = MkVal(V_REG, ToReg(e, a), 0);
			Pop(e);
			Push(e, a);
			break;
		case OP_I2B: case OP_I2C: case OP_I2S:
			i = ToReg(e, Pop(e));
			r = ResultReg(e);
			if(op == OP_I2C) Rlwinm(e, r, i, 0, 16, 31);
			else XL(e, op == OP_I2B ? L_EXTSB : L_EXTSH, r, i, 0);
			PushReg(e, r);
			break;

		case OP_LADD: case OP_LSUB: case OP_LMUL: {
			int ah, al, bh, bl, h, l;
			d = Pop(e); c = Pop(e); b = Pop(e); a = Pop(e);
			ah = ToReg(e, a); al = ToReg(e, b);
			bh = ToReg(e, c); bl = ToReg(e, d);
			l = AllocReg(e);
			if(op == OP_LMUL) {
				XO(e, X_MULLW, R12, ah, bl);
				XO(e, X_MULLW, R0, al, bh);
				XO(e, X_ADD, R12, R12, R0);
				XO(e, X_MULHWU, R0, al, bl);
				XO(e, X_MULLW, l, al, bl);
				h = PickReg(e, UsedRegs(e) | 1u << l);
				XO(e, X_ADD, h, R12, R0);
			}
			else {
				XO(e, op == OP_LADD ? X_ADDC : X_SUBFC, l, op == OP_LADD ? al : bl, op == OP_LADD ? bl : al);
				h = PickReg(e, UsedRegs(e) | 1u << l);
				XO(e, op == OP_LADD ? X_ADDE : X_SUBFE, h, op == OP_LADD ? ah : bh, op == OP_LADD ? bh : ah);
			}
			PushReg(e, h);
			PushReg(e, l);
			break;
		}
		case OP_LNEG:
			b = Pop(e); a = Pop(e);
			i = ToReg(e, a); k = ToReg(e, b);
			r = AllocReg(e);
			D(e, O_SUBFIC, r, k, 0);
			s = AllocReg(e);
			XO(e, X_SUBFZE, s, i, 0);
			PushReg(e, s);
			PushReg(e, r);
			break;
		case OP_LAND: case OP_LOR: case OP_LXOR:
			i = op == OP_LAND ? OP_IAND : op == OP_LOR ? OP_IOR : OP_IXOR;
			d = Pop(e); c = Pop(e); b = Pop(e); a = Pop(e);
			if(b.t == V_REG) e->hold |= 1u << b.r;       /* still needed for the second half */
			if(d.t == V_REG) e->hold |= 1u << d.r;
			a = Binary(e, i, a, c);
			Push(e, a);
			b = Binary(e, i, b, d);
			Push(e, b);
			break;
		case OP_LSHL: case OP_LSHR: case OP_LUSHR:
			LongShift(e, op == OP_LSHL ? 0 : op == OP_LSHR ? 1 : 2);
			break;

		/* float and double. A float is kept as the FPU does it, as a double;
		   fadds etc. round as Java wants it */
		case 0x62: case 0x63: case 0x66: case 0x67: case 0x6A: case 0x6B: case 0x6E: case 0x6F: {
			int fa, fb;
			dbl = op & 1;
			fb = PopF(e, dbl);
			fa = PopF(e, dbl);
			r = ResultFp(e, dbl);
			if(op < 0x64) FA(e, !dbl, 21, r, fa, fb, 0);
			else if(op < 0x68) FA(e, !dbl, 20, r, fa, fb, 0);
			else if(op < 0x6C) FA(e, !dbl, 25, r, fa, 0, fb);
			else FA(e, !dbl, 18, r, fa, fb, 0);
			PushFp(e, r, dbl);
			break;
		}
		case 0x76: case 0x77:                    /* fneg, dneg */
			dbl = op & 1;
			i = PopF(e, dbl);
			r = ResultFp(e, dbl);
			FX(e, F_NEG, r, i);
			PushFp(e, r, dbl);
			break;
		case 0x8D:                               /* f2d */
			i = PopFloat(e);
			r = i;
			if(r > 13 || !(e->ftemps >> r & 1)) {
				r = ResultFp(e, 1);
				FX(e, F_MR, r, i);
			}
			PushFp(e, r, 1);
			break;
		case 0x90:                               /* d2f */
			i = PopDouble(e);
			r = ResultFp(e, 0);
			FX(e, F_RSP, r, i);
			PushFp(e, r, 0);
			break;
		case 0x86: case 0x87:                    /* i2f, i2d */
			i = ToReg(e, Pop(e));
			D(e, O_XORIS, i, R0, 0x8000);
			D(e, O_STW, R0, SlotBase(e), SCRATCH(e) + 4);
			D(e, O_ADDIS, R0, 0, 0x4330);
			D(e, O_STW, R0, SlotBase(e), SCRATCH(e));
			k = AllocFp(e);
			LoadPool(e, k, 0x43300000UL, 0x80000000UL, 1);
			D(e, O_LFD, 0, SlotBase(e), SCRATCH(e));
			dbl = op & 1;
			r = ResultFp(e, dbl);
			FA(e, !dbl, 20, r, 0, k, 0);
			PushFp(e, r, dbl);
			break;
		case 0x8B: case 0x8E:                    /* f2i, d2i: fctiwz is right but for NaN */
			i = PopF(e, op == 0x8E);
			FX(e, F_CTIWZ, 0, i);
			D(e, O_STFD, 0, SlotBase(e), SCRATCH(e));
			W(e, 63UL << 26 | (unsigned long)i << 16 | (unsigned long)i << 11);   /* fcmpu cr0,fi,fi */
			r = AllocReg(e);
			D(e, O_LWZ, r, SlotBase(e), SCRATCH(e) + 4);
			k = Branch(e, CC_NU);
			Li(e, r, 0);
			Patch(e, k, e->pos);
			PushReg(e, r);
			break;
		case 0x95: case 0x96: case 0x97: case 0x98: {      /* fcmpl fcmpg dcmpl dcmpg */
			int fa, fb;
			dbl = op >= 0x97;
			fb = PopF(e, dbl);
			fa = PopF(e, dbl);
			Flush(e);
			W(e, 63UL << 26 | (unsigned long)fa << 16 | (unsigned long)fb << 11);
			if(FusedBranch(e, pc)) {
				int cc = condition[p[1] - OP_IFEQ], lt = cc == CC_LT || cc == CC_GE;
				/* "unordered" is less for ...l, greater for ...g */
				if((lt && (op & 1)) || (!(op & 1) && (cc == CC_GT || cc == CC_LE))) {
					W(e, 19UL << 26 | 3UL << 21 | (lt ? 0UL : 1UL) << 16 | 3UL << 11 | 449 << 1);  /* cror un,cc,un */
					cc = cc == CC_LT || cc == CC_GT ? CC_UN : CC_NU;
				}
				GoTo(e, cc, pc + 1 + rd16s(p + 2));
				return 2;
			}
			PushCompared(e, op & 1 ? -1 : 1);
			break;
		}

		case OP_LCMP: {
			int ah, al, bh, bl;
			d = Pop(e); c = Pop(e); b = Pop(e); a = Pop(e);
			ah = ToReg(e, a);
			al = ToReg(e, b);
			bh = c.t == V_CONST && c.v >= -32768 && c.v <= 32767 ? -1 : ToReg(e, c);
			bl = d.t == V_CONST && d.v >= 0 && d.v <= 0xFFFF ? -1 : ToReg(e, d);
			Flush(e);
			if(bh < 0) D(e, O_CMPWI, 0, ah, c.v);
			else XO(e, X_CMPW, 0, ah, bh);
			k = Branch(e, CC_NE);
			if(bl < 0) D(e, O_CMPLWI, 0, al, d.v);
			else XO(e, X_CMPLW, 0, al, bl);
			Patch(e, k, e->pos);
			if(FusedBranch(e, pc)) {
				GoTo(e, condition[p[1] - OP_IFEQ], pc + 1 + rd16s(p + 2));
				return 2;
			}
			PushCompared(e, -1);
			break;
		}

		case OP_IALOAD: case OP_FALOAD: case OP_AALOAD: case OP_BALOAD: case OP_CALOAD: case OP_SALOAD:
		case OP_LALOAD: case OP_DALOAD: {
			static const char shift[] = { 2, 3, 2, 3, 2, 0, 1, 1 }, load[] = { O_LWZ, 0, 0, 0, O_LWZ, O_LBZ, O_LHZ, O_LHA };
			s = NewExit(e, pc);
			b = Pop(e); a = Pop(e);
			i = Element(e, a, b, shift[op - OP_IALOAD], s, &disp);
			if(op == OP_FALOAD || op == OP_DALOAD || op == OP_LALOAD) {
				LoadField(e, op == OP_FALOAD ? 'F' : op == OP_DALOAD ? 'D' : 'J', i, disp, 0);
				break;
			}
			r = ResultReg(e);
			D(e, load[op - OP_IALOAD], r, i, disp);
			if(op == OP_BALOAD) XL(e, L_EXTSB, r, r, 0);
			PushReg(e, r);
			break;
		}

		case OP_IASTORE: case OP_FASTORE: case OP_AASTORE: case OP_BASTORE: case OP_CASTORE: case OP_SASTORE:
		case OP_LASTORE: case OP_DASTORE: {
			static const char shift[] = { 2, 3, 2, 3, 2, 0, 1, 1 };
			int rl = 0, q = 0, q2 = 0;
			if(op == OP_AASTORE && e->leaf && !IsConst(&e->vals[e->depth - 1])) return 0;
			s = NewExit(e, pc);
			c = MkConst(0);
			dbl = op == OP_DASTORE;
			if(op == OP_LASTORE || dbl) c = Pop(e);
			d = Pop(e); b = Pop(e); a = Pop(e);
			if(dbl || op == OP_FASTORE) r = ToFp(e, d, c, dbl);
			else {
				r = ToReg(e, d);
				if(op == OP_LASTORE) rl = ToReg(e, c);
			}
			if(op == OP_AASTORE && !IsConst(&d)) {
				/* the checks first, the class of the element after them */
				i = Deref(e, a, s);
				rl = ToReg(e, b);
				D(e, O_LWZ, R0, i, t->arrayLengthOffset);
				XO(e, X_CMPLW, 0, rl, R0);
				StubBranch(e, s, CC_GE);
				if(!d.nonNull) {
					D(e, O_CMPWI, 0, r, 0);
					q = Branch(e, CC_EQ);
				}
				D(e, O_LWZ, R11, i, 0);
				D(e, O_LWZ, R11, R11, 0);
				D(e, O_LWZ, R0, R11, t->storeAnyOffset);
				D(e, O_CMPWI, 0, R0, 0);
				q2 = Branch(e, CC_NE);
				D(e, O_LWZ, R12, r, 0);
				D(e, O_LWZ, R12, R12, 0);
				D(e, O_LWZ, R0, R11, t->storePassOffset);
				XO(e, X_CMPW, 0, R0, R12);
				k = Branch(e, CC_EQ);
				Go(e, t->storeStub, 1);
				StubBranch(e, s, CC_EQ);
				Patch(e, k, e->pos);
				Patch(e, q2, e->pos);
				if(!d.nonNull) Patch(e, q, e->pos);
				Rlwinm(e, R12, rl, 2, 0, 29);
				XO(e, X_ADD, R12, i, R12);
				D(e, O_STW, r, R12, t->arrayDataOffset);
				break;
			}
			i = Element(e, a, b, shift[op - OP_IASTORE], s, &disp);
			switch(op) {
				case OP_FASTORE: D(e, O_STFS, r, i, disp); break;
				case OP_DASTORE: D(e, O_STFD, r, i, disp); break;
				case OP_BASTORE: D(e, O_STB, r, i, disp); break;
				case OP_CASTORE: case OP_SASTORE: D(e, O_STH, r, i, disp); break;
				default: D(e, O_STW, r, i, disp); break;
			}
			if(op == OP_LASTORE) D(e, O_STW, rl, i, disp + 4);
			break;
		}

		case OP_ARRAYLENGTH:
			s = NewExit(e, pc);
			i = Deref(e, Pop(e), s);
			r = ResultReg(e);
			D(e, O_LWZ, r, i, t->arrayLengthOffset);
			PushReg(e, r);
			break;

		case OP_GETSTATIC: case OP_PUTSTATIC: case OP_GETFIELD: case OP_PUTFIELD:
			if(Field(e, t->ctx, op, (int)rd16u(p + 1), pc)) break;
			if(!t->opStub || e->leaf) return 0;
			k = t->fieldType(t->ctx, (int)rd16u(p + 1));
			k = k == 'J' || k == 'D' ? 2 : 1;
			HelperOp(e, pc, (op >= OP_GETFIELD) + (op & 1 ? k : 0), op & 1 ? 0 : k);
			break;

		case OP_IFEQ: case OP_IFNE: case OP_IFLT: case OP_IFGE: case OP_IFGT: case OP_IFLE:
			a = Pop(e);
			CompareBranch(e, condition[op - OP_IFEQ], a, MkConst(0), pc + rd16s(p + 1));
			break;
		case OP_IFNULL: case OP_IFNONNULL:
			a = Pop(e);
			CompareBranch(e, op == OP_IFNULL ? CC_EQ : CC_NE, a, MkConst(0), pc + rd16s(p + 1));
			/* (what follows ifnull has an object) */
			if(op == OP_IFNULL && a.t == V_LOCAL && a.v < 32) e->nonNull |= 1u << a.v;
			break;
		case OP_IF_ICMPEQ: case OP_IF_ICMPNE: case OP_IF_ICMPLT: case OP_IF_ICMPGE: case OP_IF_ICMPGT:
		case OP_IF_ICMPLE: case OP_IF_ACMPEQ: case OP_IF_ACMPNE:
			b = Pop(e); a = Pop(e);
			CompareBranch(e, condition[(op - OP_IF_ICMPEQ) % 6], a, b, pc + rd16s(p + 1));
			break;
		case OP_GOTO:
			Flush(e);
			GoTo(e, CC_ALWAYS, pc + rd16s(p + 1));
			break;

		case OP_TABLESWITCH: {
			const unsigned char *q = p + 1 + (3 - (pc & 3));
			long lo = rd32s(q + 4), cnt = rd32s(q + 8) - lo + 1, addr;
			i = ToReg(e, Pop(e));
			Flush(e);
			D(e, O_ADDIS, R12, i, HA(0UL - (unsigned long)lo));
			D(e, O_ADDI, R12, R12, LO(0UL - (unsigned long)lo));
			if(cnt <= 0xFFFF) D(e, O_CMPLWI, 0, R12, cnt);
			else return 0;
			GoTo(e, CC_GE, pc + (int)rd32s(q));
			Rlwinm(e, R12, R12, 2, 0, 29);
			addr = (long)(t->base + 4UL * (e->pos + 4));
			D(e, O_ADDIS, R12, R12, HA(addr));
			D(e, O_LWZ, R12, R12, LO(addr));
			W(e, 0x7D8903A6);                            /* mtctr r12 */
			W(e, 0x4E800420);                            /* bctr */
			for(k = 0; k < cnt && !e->err; k++) {
				AddFixup(e, pc + (int)rd32s(q + 12 + 4 * k), 1);
				W(e, 0);
			}
			break;
		}
		case OP_LOOKUPSWITCH: {
			const unsigned char *q = p + 1 + (3 - (pc & 3));
			struct { int lo, hi, from; } todo[20];
			int cnt = (int)rd32s(q + 4), m = 1;
			i = ToReg(e, Pop(e));
			Flush(e);
			/* the keys are sorted: halves the list until few are left */
			todo[0].lo = 0; todo[0].hi = cnt; todo[0].from = -1;
			while(m > 0 && !e->err) {
				int lo = todo[--m].lo, hi = todo[m].hi;
				if(todo[m].from >= 0) Patch(e, todo[m].from, e->pos);
				while(hi - lo > 4) {
					k = (lo + hi) / 2;
					CmpConst(e, i, rd32s(q + 8 + 8 * k));
					GoTo(e, CC_EQ, pc + (int)rd32s(q + 12 + 8 * k));
					todo[m].lo = k + 1; todo[m].hi = hi;
					todo[m++].from = Branch(e, CC_GT);
					hi = k;
				}
				for(k = lo; k < hi; k++) {
					CmpConst(e, i, rd32s(q + 8 + 8 * k));
					GoTo(e, CC_EQ, pc + (int)rd32s(q + 12 + 8 * k));
				}
				GoTo(e, CC_ALWAYS, pc + (int)rd32s(q));
			}
			break;
		}

		case OP_IRETURN: case OP_ARETURN:
			LoadInto(e, 3, Pop(e));
			Return(e);
			break;
		case OP_LRETURN:
			b = Pop(e); a = Pop(e);
			if(b.t == V_REG && b.r == 3) {
				Mr(e, R12, 3);
				b.r = R12;
			}
			LoadInto(e, 3, a);
			LoadInto(e, 4, b);
			Return(e);
			break;
		case OP_FRETURN: case OP_DRETURN:
			i = PopF(e, op == OP_DRETURN);
			if(i != 1) FX(e, F_MR, 1, i);
			Return(e);
			break;
		case OP_RETURN:
			Return(e);
			break;

		case OP_INVOKEVIRTUAL: case OP_INVOKESPECIAL: case OP_INVOKESTATIC: case OP_INVOKEINTERFACE: {
			struct JitCall call;
			struct JitDirect dir;
			int cp = (int)rd16u(p + 1);
			if(!t->resolveCall(t->ctx, cp, &call)) return 0;
			if(call.intrinsic == JIT_SQRT && t->sqrt && !e->leaf) {
				i = PopDouble(e);
				if(i != 1) FX(e, F_MR, 0, i);
				Flush(e);
				if(i != 1) FX(e, F_MR, 1, 0);
				Go(e, t->sqrt, 1);
				ForgetTemps(e);
				PushFp(e, 1, 1);
				break;
			}
			i = t->resolveDirect && t->resolveDirect(t->ctx, op, cp, &dir);
			if(i && ShortCall(e, op, &dir, &call, pc)) break;
			if(e->leaf || !t->callStub[0]) return 0;
			Call(e, op, &call, i ? &dir : NULL, pc);
			break;
		}
#ifdef JAMIGA_JDK17
		case OP_INVOKEDYNAMIC: {
			struct JitCall call;
			/* no method is known for it: the stub leaves it to JitInvoke() */
			if(e->leaf || !t->callStub[0] || !t->resolveCall(t->ctx, (int)rd16u(p + 1), &call)) return 0;
			Call(e, OP_INVOKESTATIC, &call, NULL, pc);
			break;
		}
#endif

		case OP_NEW: case OP_NEWARRAY: case OP_ANEWARRAY: {
			unsigned long ref = op == OP_NEWARRAY ? p[1] : t->resolveClass(t->ctx, (int)rd16u(p + 1));
			if(!t->opStub || !ref || e->leaf) return 0;
			Flush(e);
			Li(e, 4, ref);
			Li(e, 5, pc);
			Li(e, 6, e->depth);
			Go(e, t->newStub[op - OP_NEW], 1);
			if(op != OP_NEW) Pop(e);
			ForgetTemps(e);
			a = MkVal(V_REG, 3, 0);
			a.nonNull = 1;
			Push(e, a);
			break;
		}
		case OP_CHECKCAST: case OP_INSTANCEOF: {
			unsigned long ref = t->resolveClass(t->ctx, (int)rd16u(p + 1));
			if(!t->opStub || !ref || e->leaf) return 0;
			Flush(e);
			LoadInto(e, 3, e->vals[e->depth - 1]);
			Li(e, 4, ref);
			Li(e, 5, pc);
			Li(e, 6, e->depth);
			Go(e, op == OP_CHECKCAST ? t->castStub : t->instanceStub, 1);
			if(op == OP_INSTANCEOF) Pop(e);
			ForgetTemps(e);
			if(op == OP_INSTANCEOF) PushReg(e, 3);
			break;
		}
		case OP_MONITORENTER: case OP_MONITOREXIT:
			if(!t->opStub || e->leaf) return 0;
			Flush(e);
			LoadInto(e, 3, e->vals[e->depth - 1]);
			Li(e, 5, pc);
			Li(e, 6, e->depth);
			Go(e, t->monitorStub[op - OP_MONITORENTER], 1);
			Pop(e);
			ForgetTemps(e);
			break;

		case 0x6D: case 0x71: case 0x73: i = 4; k = 2; goto helper;      /* ldiv lrem drem */
		case 0x72: i = 2; k = 1; goto helper;                            /* frem */
		case 0x89: i = 2; k = 1; goto helper;                            /* l2f */
		case 0x8A: case 0x8F: i = 2; k = 2; goto helper;                 /* l2d d2l */
		case 0x8C: i = 1; k = 2; goto helper;                            /* f2l */
		case OP_MULTIANEWARRAY: i = p[3]; k = 1; goto helper;
		case OP_ATHROW: i = 1; k = 0;
		helper:
			if(!t->opStub || e->leaf) return 0;
			HelperOp(e, pc, i, k);
			break;

		default:
			return 0;
	}
	return 1;
}

/* Registers that a byte code may need besides its operands */
static int Needs(int op) {
	if(op == OP_LADD || op == OP_LSUB || op == OP_LMUL || op == OP_LCMP || op == OP_LASTORE ||
	   (op >= OP_LSHL && op <= OP_LUSHR && (op & 1)) || op == OP_LAND || op == OP_LOR || op == OP_LXOR ||
	   op == OP_DUP2_X2 || op == OP_LNEG) return 6;
	return 4;
}

/* Version without a frame: can this byte code be left to the interpreter,
   because it only runs before an exception? */
static int IsCold(struct Emit *e, int pc) {
	int n, len;

	for(n = 0; n < 20 && pc < e->codeLength; n++, pc += len) {
		int op = e->code[pc];
		len = InsnLength(e->code, e->codeLength, pc);
		if(op == OP_ATHROW) return 1;
		if(!len || (n && e->label[pc]) || Target(e->code, pc, 0) != -1 || Ends(op)) return 0;
	}
	return 0;
}

/*
 * One version of the method. Returns its entry for calls, -1 = none, or -2 if
 * it cannot be translated this way.
 */
static int Body(struct Emit *e, unsigned short *entry, unsigned char *native, struct JitStats *stats) {
	const unsigned char *code = e->code;
	int pc, len, op, n, i, wide, clean = 1, direct, fix = e->nfix, r;

	e->epilogue = -1;
	e->depth = 0;
	e->busy = e->hold = e->fbusy = e->fhold = 0;
	e->hint = -1;
	e->nstubs = e->nrefs = e->nsnap = 0;
	ForgetDeref(e);
	AssignLocals(e);
	direct = StartCode(e);
	for(pc = 0; pc < e->codeLength && !e->err; pc += len) {
		const unsigned char *p = code + pc;
		int stop;

		len = InsnLength(code, e->codeLength, pc);
		op = *p;
		wide = op == OP_WIDE;
		if(wide) op = p[1];
		e->where[pc] = -1;
		/* never gets there */
		if(e->deep[pc] < 0 || (e->leaf && clean && pc && !e->label[pc])) {
			clean = 1;
			continue;
		}
		e->busy = e->hold = e->fbusy = e->fhold = 0;
		if(clean || e->label[pc]) {
			if(!clean) {
				Flush(e);
				if(e->depth != e->deep[pc]) e->err = 1;
			}
			AllInMemory(e, e->deep[pc]);
			ForgetDeref(e);
			e->nonNull = e->thisSafe;
		}
		else if(e->depth != e->deep[pc]) {
			e->err = 1;
			break;
		}
		/* exits that are still to be written: not too far away */
		if(e->nrefs && (e->nrefs > MAXREFS - 24 || e->nstubs > MAXSTUBS - 4 || e->nsnap > MAXSNAP / 2 ||
		                e->pos - e->refs[0].pos > 5000)) {
			n = Branch(e, CC_ALWAYS);
			WriteStubs(e);
			Patch(e, n, e->pos);
		}
		else if(!e->nrefs) e->nstubs = e->nsnap = 0;
		Reserve(e, Needs(op), 3);

		e->where[pc] = e->pos;
		if(!e->leaf) {
			for(i = 0; i < e->depth && e->vals[i].mem; i++);
			entry[pc] = (i == e->depth && !e->deref[0].reg && !e->deref[1].reg && e->pos < 0x7FFF) ? (unsigned short)e->pos : JIT_NOENTRY;
			native[pc] = 2;
		}

		/* does the next byte code only store the result? */
		e->hint = -1;
		if(pc + len < e->codeLength && !e->label[pc + len] && !Ends(op)) {
			int use, store;
			n = LocalOp(code + pc + len, &use, &store);
			if(n >= 0 && store && code[pc + len] != OP_IINC && use != USE_INT << 4 && code[pc + len] != OP_WIDE &&
			   e->loc[n].kind != K_MEM) e->hint = n;
		}

		n = wide ? (int)rd16u(p + 2) : (pc + 1 < e->codeLength ? (int)p[1] : 0);
		stop = Ends(op);
		if(e->leaf && (op == OP_NEW || op == OP_ATHROW || op == OP_INVOKESTATIC) && IsCold(e, pc)) {
			r = 0;
			stop = 1;
		}
		else {
			r = EmitOp(e, pc, op, wide, n);
			if(e->leaf && !r && !e->err) return -2;
		}
		if(r == 2) {                                 /* with the branch behind it */
			if(!e->leaf) native[pc] = native[pc + 1] = 3;
			len = 4;
			stats->nativeOps += !e->leaf * 2;
		}
		else if(!r) {
			Flush(e);
			GoLeave(e, pc, e->depth);
			stop = 1;
			if(!e->leaf) {
				native[pc] = 1;
				stats->exitOps++;
			}
		}
		else if(!e->leaf) {
			stats->nativeOps++;
			if(op >= OP_IRETURN && op <= OP_RETURN) {
				native[pc] = 1;
				stats->returnPc = pc;
			}
			else if(Target(code, pc, 0) != -1) native[pc] = 3;
		}
		if(stop) WriteStubs(e);
		clean = stop;
	}
	if(e->err) return -2;
	WriteStubs(e);

	/* Branches backwards look at pollFlag. The operands are in memory */
	for(i = fix; i < e->nfix && !e->err; i++) {
		int to = e->fix[i].target, at = e->where[to];

		if(at < 0) return -2;
		if(at <= e->fix[i].pos) {
			for(n = fix; n < i; n++)
				if(e->fix[n].target == to && e->fix[n].abs < 0) break;
			if(n < i) at = -e->fix[n].abs;
			else {
				n = e->pos;
				D(e, O_ADDIS, R12, 0, HA(e->t->pollFlag));
				D(e, O_LWZ, R0, R12, LO(e->t->pollFlag));
				D(e, O_CMPWI, 0, R0, 0);
				r = Branch(e, CC_NE);
				BranchTo(e, CC_ALWAYS, at);
				Patch(e, r, e->pos);
				GoLeave(e, to, e->deep[to]);
				at = n;
			}
			if(e->fix[i].abs == 1) e->buf[e->fix[i].pos] = e->t->base + 4UL * at;
			else Patch(e, e->fix[i].pos, at);
			e->fix[i].abs = -at;                     /* (for the others that go there) */
		}
		else if(e->fix[i].abs) e->buf[e->fix[i].pos] = e->t->base + 4UL * at;
		else Patch(e, e->fix[i].pos, at);
	}
	return e->err ? -2 : direct;
}

int JitCodeEstimate(int codeLength) {
	long n = 4096 + 96L * codeLength;
	return n > JIT_MAXCODE * 4L ? (int)(JIT_MAXCODE * 4L) : (int)n;
}

static int MaxFix(int codeLength) { return codeLength + 16; }

int JitScratchSize(int codeLength, int maxLocals, int maxStack) {
	return (sizeof(struct Emit) + maxLocals * sizeof(struct Local) + (maxStack + 4) * sizeof(struct Val) +
	        MaxFix(codeLength) * sizeof(struct Fixup) + codeLength * (sizeof(int) + sizeof(short) + 4) + 32);
}

int JitEmit(const unsigned char *code, int codeLength, const struct JitTarget *target,
            unsigned long *out, int outMax, unsigned short *entry, void *scratch,
            struct JitStats *stats) {
	struct Emit *e = (struct Emit *)scratch;
	unsigned char *native, *run;
	int pc, i, n, next, direct;

	stats->nativeOps = stats->exitOps = stats->leaf = 0;
	stats->directEntry = stats->returnPc = -1;
	if(codeLength <= 0 || codeLength > 0x7FFF || target->maxLocals > 2000 || target->maxStack > 2000 ||
	   target->maxLocals < target->argSlots) return -1;
	memset(scratch, 0, JitScratchSize(codeLength, target->maxLocals, target->maxStack));
	e->loc = (struct Local *)(e + 1);
	e->vals = (struct Val *)(e->loc + target->maxLocals + 1);
	e->fix = (struct Fixup *)(e->vals + target->maxStack + 2);
	e->maxfix = MaxFix(codeLength);
	e->where = (int *)(e->fix + e->maxfix);
	e->deep = (short *)(e->where + codeLength);
	e->label = (unsigned char *)(e->deep + codeLength);
	e->loop = e->label + codeLength;
	native = e->loop + codeLength;
	run = native + codeLength;
	e->buf = out;
	e->max = outMax / 4;
	if(e->max > JIT_MAXCODE) e->max = JIT_MAXCODE;
	e->t = target;
	e->code = code;
	e->codeLength = codeLength;
	e->thisSafe = target->isInstance;
	for(i = 0; i < codeLength; i++) entry[i] = JIT_NOENTRY;

	if(!Scan(e)) return -1;

	for(i = 0; i < 3; i++) Branch(e, CC_ALWAYS);

	if(target->direct && !target->isSync && codeLength <= 200 &&
	   4 * (target->maxLocals + target->maxStack + 2) + JIT_FRAME_SIZE <= JIT_LEAF_ROOM) {
		int pos = e->pos;

		e->leaf = 1;
		direct = Body(e, entry, native, stats);
		if(direct >= 0) {
			stats->leaf = 1;
			stats->directEntry = 4 * direct;
		}
		else {
			e->pos = pos;
			e->nfix = e->npool = e->nprefs = 0;
			e->err = 0;
		}
		e->leaf = 0;
	}
	direct = Body(e, entry, native, stats);
	if(direct == -2) return -1;
	if(direct >= 0 && !stats->leaf) stats->directEntry = 4 * direct;

	/* the constants, at a multiple of 8 bytes */
	if((e->t->base + 4UL * e->pos) & 4) W(e, 0);
	for(i = 0; i < e->nprefs && !e->err; i++) {
		unsigned long at = e->t->base + 4UL * (e->pos + 2 * e->prefs[i].index);
		e->buf[e->prefs[i].pos] |= HA(at);
		e->buf[e->prefs[i].pos + 1] |= LO(at);
	}
	for(i = 0; i < e->npool; i++) {
		W(e, e->pool[i][0]);
		W(e, e->pool[i][1]);
	}
	if(e->err) return -1;

	/* Marks entries where native code would end after less than 3 byte codes:
	   entering and leaving costs more than interpreting them */
	next = codeLength;
	for(pc = codeLength - 1; pc >= 0; pc--) {
		if(!native[pc]) continue;
		if(native[pc] == 1) run[pc] = 0;
		else if(native[pc] == 3) run[pc] = 3;
		else {
			n = next < codeLength ? run[next] : 0;
			run[pc] = (unsigned char)(n >= 3 ? 3 : n + 1);
		}
		next = pc;
	}
	for(pc = 0; pc < codeLength; pc++)
		if(entry[pc] != JIT_NOENTRY && run[pc] < 3 && !(pc == 0 && target->callStub[0] && (run[0] > 0 || code[0] == OP_RETURN)))
			entry[pc] |= JIT_NOENTER;
	return 4 * e->pos;
}
