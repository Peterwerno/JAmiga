/*
 * File:    m68k/jitmath.S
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
 * Floating point without an FPU: add, subtract, multiply, divide, compare
 * and convert, on the IEEE bits, rounded to nearest even as Java wants it.
 * NaN results are always 0x7ff80000 00000000 (0x7fc00000).
 *
 * Three layers:
 *   dadd ...        operands in D0:D1 and D2:D3 (floats D0, D1), result in
 *                   D0:D1 (D0). Change D0-D7, A0, A1.
 *   JitDAdd ...     for native code of the JIT: operands on the operand stack
 *                   (A3), which they take off; result in D1:D2 (D1).
 *   JaDAdd ...      for C, usual calling convention.
 *
 * Only 68000 instructions, except in dmul020, fmul020, ddiv020 and fdiv020,
 * which use the 64 bit forms of mulu.l and divu.l that the 68060 does not
 * have; JaMathInit() chooses. ci/fpmath.c compares everything with the
 * arithmetic of the build host.
 */

	.text
	.even

/* The assembler only gets 68000 code; numbers of data registers here.
   MULU64 s,h,l: Dh:Dl = Dl * Ds. AmigaOS 4 does it wrong if s = l.
   DIVU64 s,r,q: Dq = Dr:Dq / Ds, Dr = the remainder */
#define MULU64(s, h, l)	.short 0x4C00 + (s), 0x0400 + ((l) << 12) + (h)
#define DIVU64(s, r, q)	.short 0x4C40 + (s), 0x0400 + ((q) << 12) + (r)

#define DINF	0x7ff00000
#define DNAN	0x7ff80000
#define FINF	0x7f800000
#define FNAN	0x7fc00000

/* ------------------------------------------------------- double: add, sub */

dsub:
	bchg	#31,d2
dadd:
	/* |a| >= |b|, else exchange them */
	move.l	d0,d5
	add.l	d5,d5
	move.l	d2,d6
	add.l	d6,d6
	cmp.l	d6,d5
	bhi.s	1f
	bcs.s	2f
	cmp.l	d3,d1
	bcc.s	1f
2:	exg	d0,d2
	exg	d1,d3
	exg	d5,d6
1:	move.l	d0,a0			| sign of the result
	move.l	d0,d4
	eor.l	d2,d4			| negative: subtract
	swap	d5
	lsr.w	#5,d5			| exponents
	swap	d6
	lsr.w	#5,d6
	cmp.w	#0x7ff,d5
	beq	daddspecial
	and.l	#0x000fffff,d0
	and.l	#0x000fffff,d2
	tst.w	d5
	beq	daddsmall
	bset	#20,d0
	tst.w	d6
	beq.s	3f
	bset	#20,d2
	bra.s	4f
3:	moveq	#1,d6
4:	/* b to the exponent of a; what falls out goes to d7 */
	moveq	#0,d7
	sub.w	d5,d6
	neg.w	d6			| places to shift
	beq.s	daligned
	cmp.w	#32,d6
	bcc.s	dalign32
	cmp.w	#1,d6
	beq.s	dalign1
dalign:
	move.l	d3,d7
	lsr.l	d6,d3
	move.l	d2,a1
	lsr.l	d6,d2
	exg	d2,a1
	neg.w	d6
	add.w	#32,d6
	lsl.l	d6,d7
	lsl.l	d6,d2
	or.l	d2,d3
	move.l	a1,d2
daligned:
	tst.l	d4
	bmi.s	dsubtract
	add.l	d3,d1
	addx.l	d2,d0
	btst	#21,d0
	beq	dround
	lsr.l	#1,d0
	roxr.l	#1,d1
	roxr.l	#1,d7
	bcc.s	5f
	or.b	#1,d7
5:	addq.w	#1,d5
	bra	dround

dalign1:
	lsr.l	#1,d2
	roxr.l	#1,d3
	roxr.l	#1,d7
	bra.s	daligned

dalign32:
	cmp.w	#64,d6
	bcc.s	6f
	/* by one long first, then the rest */
	moveq	#0,d7
	sub.w	#32,d6
	beq.s	7f
	move.l	d3,d7
	lsr.l	d6,d3
	move.l	d2,a1
	lsr.l	d6,d2
	exg	d2,a1
	neg.w	d6
	add.w	#32,d6
	lsl.l	d6,d7
	lsl.l	d6,d2
	or.l	d2,d3
	move.l	a1,d2
7:	tst.l	d7			| the lost bits: only whether there were some
	beq.s	8f
	moveq	#1,d7
8:	or.l	d3,d7
	move.l	d2,d3
	moveq	#0,d2
	bra.s	daligned
6:	moveq	#1,d7
	moveq	#0,d2
	moveq	#0,d3
	bra.s	daligned

dsubtract:
	neg.l	d7
	subx.l	d3,d1
	subx.l	d2,d0
	btst	#20,d0
	bne	dround
	move.l	d0,d4
	or.l	d1,d4
	or.l	d7,d4
	beq	dzero			| x - x = +0
dnormalize:
	/* here d0 < 2^20 */
	cmp.l	#0x20,d0
	bcc.s	2f
1:	cmp.w	#17,d5
	bcs.s	2f
	swap	d0			| 16 at once
	swap	d1
	move.w	d1,d0
	swap	d7
	move.w	d7,d1
	clr.w	d7
	sub.w	#16,d5
	cmp.l	#0x20,d0
	bcs.s	1b
2:	btst	#20,d0
	bne	dround
3:	cmp.w	#1,d5
	beq	dround			| subnormal
	subq.w	#1,d5
	add.l	d7,d7
	addx.l	d1,d1
	addx.l	d0,d0
	btst	#20,d0
	beq.s	3b

/* d0:d1:d7 = mantissa with the 1 at bit 20 of d0 (or a subnormal one and d5 =
   1), d5.w = exponent >= 1, a0 = sign */
dround:
	add.l	d7,d7
	bcc.s	dpack
	bne.s	1f
	btst	#0,d1
	beq.s	dpack
1:	addq.l	#1,d1
	bcc.s	dpack
	addq.l	#1,d0
dpack:	/* a carry of the mantissa goes to the exponent */
	subq.w	#1,d5
	cmp.w	#0x7fe,d5
	bcc.s	dinf
	swap	d5
	clr.w	d5
	lsl.l	#4,d5
	add.l	d5,d0
	cmp.l	#DINF,d0
	bcc.s	dinf
dsign:	add.l	d0,d0
	move.l	a0,d2
	add.l	d2,d2
	roxr.l	#1,d0
	rts
dinf:	move.l	#DINF,d0
	moveq	#0,d1
	bra.s	dsign
dsigned0:
	moveq	#0,d0
	moveq	#0,d1
	bra.s	dsign
dzero:	moveq	#0,d0
	moveq	#0,d1
	rts
dnan:	move.l	#DNAN,d0
	moveq	#0,d1
	rts

/* both subnormal or 0 */
daddsmall:
	tst.l	d4
	bmi.s	1f
	add.l	d3,d1
	addx.l	d2,d0
	bra.s	dsign
1:	sub.l	d3,d1
	subx.l	d2,d0
	move.l	d0,d2
	or.l	d1,d2
	beq.s	dzero
	bra.s	dsign

/* a is infinite or NaN */
daddspecial:
	move.l	d0,d7
	and.l	#0x000fffff,d7
	or.l	d1,d7
	bne.s	dnan
	cmp.w	#0x7ff,d6
	bne.s	1f
	tst.l	d4
	bmi.s	dnan
1:	rts

/* ------------------------------------------------------------ double: mul */

/* d5 = exponent, d0:d1 = mantissa of the subnormal number d0:d1, or Z if 0 */
dsubnormal:
	move.l	d0,d7
	or.l	d1,d7
	beq.s	2f
	moveq	#1,d5
1:	subq.w	#1,d5
	add.l	d1,d1
	addx.l	d0,d0
	btst	#20,d0
	beq.s	1b
2:	rts

/* Takes the operands of mul and div apart: a0 = sign of the result, d0:d1
   and d2:d3 mantissas with the 1, d5.w and d6.w exponents. If there is a 0,
   infinity or NaN to \special, with d5, d6 = the exponents as they are, and
   the mantissas without the 1 */
	.macro	DUNPACK special
	move.l	d0,d5
	eor.l	d2,d5
	move.l	d5,a0
	move.l	d0,d5
	add.l	d5,d5
	swap	d5
	lsr.w	#5,d5
	move.l	d2,d6
	add.l	d6,d6
	swap	d6
	lsr.w	#5,d6
	and.l	#0x000fffff,d0
	and.l	#0x000fffff,d2
	cmp.w	#0x7ff,d5
	beq	\special
	cmp.w	#0x7ff,d6
	beq	\special
	tst.w	d5
	bne.s	1f
	bsr	dsubnormal
	beq	\special
	bra.s	2f
1:	bset	#20,d0
2:	tst.w	d6
	bne.s	3f
	exg	d0,d2
	exg	d1,d3
	exg	d5,d6
	bsr	dsubnormal
	exg	d0,d2			| (keep Z)
	exg	d1,d3
	exg	d5,d6
	beq	\special
	bra.s	4f
3:	bset	#20,d2
4:
	.endm

/* d0:d1 <<= 11, d2:d3 <<= 1: the product then has its 1 at bit 20 or 21 of
   the highest long */
	.macro	DMULSHIFT
	move.l	d5,a1
	moveq	#11,d7
	lsl.l	d7,d0
	move.l	d1,d5
	lsl.l	d7,d1
	swap	d5
	lsr.w	#5,d5
	and.l	#0x7ff,d5
	or.l	d5,d0
	add.l	d3,d3
	addx.l	d2,d2
	.endm

dmul020:
	DUNPACK	dmulspecial
	add.w	d6,d5
	sub.w	#1023,d5
	DMULSHIFT
	move.l	d1,d5
	MULU64(3, 4, 5)			| al * bl -> d4:d5
	move.l	d0,d6
	MULU64(3, 7, 6)			| ah * bl -> d7:d6
	add.l	d6,d4
	moveq	#0,d3
	addx.l	d3,d7
	MULU64(2, 3, 1)			| al * bh -> d3:d1
	add.l	d1,d4
	addx.l	d3,d7
	moveq	#0,d6
	addx.l	d6,d6
	MULU64(2, 1, 0)			| ah * bh -> d1:d0
	add.l	d0,d7
	addx.l	d6,d1
dmulend:	/* d1:d7:d4:d5 = product, a1 = exponent */
	move.l	d1,d0
	move.l	d7,d1
	move.l	d4,d7
	tst.l	d5
	beq.s	1f
	or.b	#1,d7
1:	move.l	a1,d5
	btst	#21,d0
	beq.s	dmulcheck
	addq.w	#1,d5
	lsr.l	#1,d0
	roxr.l	#1,d1
	roxr.l	#1,d7
	bcc.s	dmulcheck
	or.b	#1,d7
dmulcheck:
	cmp.w	#1,d5
	bge	dround			| (too large: dpack)
	/* subnormal */
	cmp.w	#-56,d5
	blt	dsigned0
2:	lsr.l	#1,d0
	roxr.l	#1,d1
	roxr.l	#1,d7
	bcc.s	3f
	or.b	#1,d7
3:	addq.w	#1,d5
	cmp.w	#1,d5
	bne.s	2b
	bra	dround

dmul000:
	DUNPACK	dmulspecial
	add.w	d6,d5
	sub.w	#1023,d5
	DMULSHIFT
	/* the same with 16 bit multiplications */
	movem.l	d0-d1/a0/a2,-(sp)
	move.l	d2,a2
	move.l	d3,a0
	move.l	d1,d0
	move.l	d3,d1
	bsr	mul32			| al * bl
	move.l	d0,d4
	move.l	d1,d5
	move.l	(sp),d0
	move.l	a0,d1
	bsr	mul32			| ah * bl
	move.l	d0,d7
	add.l	d1,d4
	moveq	#0,d0
	addx.l	d0,d7
	move.l	4(sp),d0
	move.l	a2,d1
	bsr	mul32			| al * bh
	add.l	d1,d4
	addx.l	d0,d7
	moveq	#0,d1
	addx.l	d1,d1
	move.l	(sp),d0
	move.l	d1,(sp)
	move.l	a2,d1
	bsr	mul32			| ah * bh
	add.l	d1,d7
	move.l	(sp),d1
	addx.l	d0,d1
	addq.l	#8,sp
	movem.l	(sp)+,a0/a2
	bra	dmulend

/* d0:d1 = d0 * d1. Changes d2, d3, d6 */
mul32:
	move.l	d0,d2
	swap	d2			| ah
	move.l	d1,d3
	swap	d3			| bh
	move.w	d2,d6
	mulu	d1,d6			| ah * bl
	mulu	d3,d2			| ah * bh
	mulu	d0,d3			| al * bh
	mulu	d1,d0			| al * bl
	move.l	d0,d1
	moveq	#0,d0
	add.l	d6,d3
	addx.w	d0,d0			| carry of the middle
	swap	d0
	swap	d3
	move.w	d3,d0
	clr.w	d3
	add.l	d3,d1
	addx.l	d2,d0
	rts

/* a 0, infinity or NaN; d0:d1, d2:d3 without sign and exponent */
dmulspecial:
	cmp.w	#0x7ff,d5
	beq.s	1f
	cmp.w	#0x7ff,d6
	bne	dsigned0		| none of the two: 0 * something
	exg	d0,d2
	exg	d1,d3
	exg	d5,d6
1:	/* a is infinite or NaN, b anything */
	or.l	d1,d0
	bne	dnan
	or.l	d3,d2
	tst.w	d6
	bne.s	2f
	tst.l	d2
	beq	dnan			| infinity * 0
	bra	dinf
2:	cmp.w	#0x7ff,d6
	bne	dinf
	tst.l	d2
	bne	dnan
	bra	dinf

/* ------------------------------------------------------------ double: div */

/* d0:d1 = a, d2:d3 = b, a >= b, d5 = exponent; then the quotient is between 1 and 2 */
	.macro	DDIVSTART
	DUNPACK	ddivspecial
	sub.w	d6,d5
	add.w	#1023,d5
	cmp.l	d2,d0
	bhi.s	2f
	bcs.s	1f
	cmp.l	d3,d1
	bcc.s	2f
1:	add.l	d1,d1
	addx.l	d0,d0
	subq.w	#1,d5
2:
	.endm

ddiv020:
	DDIVSTART
	move.l	d5,a1
	/* b <<= 11: 1 at bit 31; a <<= 10: less than b */
	moveq	#11,d7
	moveq	#21,d6
	lsl.l	d7,d2
	move.l	d3,d4
	lsl.l	d7,d3
	lsr.l	d6,d4
	or.l	d4,d2
	subq.w	#1,d7
	addq.w	#1,d6
	lsl.l	d7,d0
	move.l	d1,d4
	lsl.l	d7,d1
	lsr.l	d6,d4
	or.l	d4,d0
	bsr.s	ddigit
	move.l	d4,-(sp)
	bsr.s	ddigit
	move.l	(sp)+,d2
	/* d2:d4 = quotient, 1 at bit 31; d0:d1 = remainder */
	or.l	d1,d0
	move.l	d0,d6
	/* >> 11 */
	moveq	#11,d3
	moveq	#21,d5
	move.l	d4,d7
	lsl.l	d5,d7
	move.l	d4,d1
	lsr.l	d3,d1
	move.l	d2,d0
	lsr.l	d3,d0
	lsl.l	d5,d2
	or.l	d2,d1
	tst.l	d6
	beq.s	1f
	or.b	#1,d7
1:	move.l	a1,d5
	bra	dmulcheck

/* d4 = d0:d1 * 2^32 / d2:d3, d0:d1 = the remainder. Changes d5-d7 */
ddigit:
	cmp.l	d2,d0
	bcc.s	4f
	move.l	d1,d4
	DIVU64(2, 0, 4)			| d4 = estimate, d0 = remainder
	move.l	d4,d5
	MULU64(3, 6, 5)			| d6:d5 = d4 * bl
	moveq	#0,d1
	sub.l	d5,d1
	subx.l	d6,d0
	bcc.s	2f
1:	subq.l	#1,d4			| too large, at most twice
	add.l	d3,d1
	addx.l	d2,d0
	bcc.s	1b
2:	rts
4:	/* d0 = d2: the estimate is 2^32 - 1, its remainder d1 + d2 */
	moveq	#-1,d4
	move.l	d4,d5
	MULU64(3, 6, 5)
	move.l	d1,d0
	moveq	#0,d1
	moveq	#0,d7
	add.l	d2,d0
	addx.l	d7,d7			| bit 64
	sub.l	d5,d1
	subx.l	d6,d0
	bcc.s	2b
	subq.l	#1,d7
	bcs.s	1b
	rts

ddiv000:
	DDIVSTART
	/* bit by bit: 53 and one to round, the rest of the remainder counts as
	   "not zero" */
	move.l	d5,a1
	moveq	#20,d6			| the bits of the high long of the mantissa
	bsr.s	ddivbits
	move.l	d4,-(sp)
	moveq	#31,d6
	bsr.s	ddivbits
	move.l	d4,d5
	moveq	#0,d6
	bsr.s	ddivbits		| the bit behind the point
	move.l	d4,d7
	ror.l	#1,d7
	or.l	d1,d0
	beq.s	1f
	or.b	#1,d7
1:	move.l	d5,d1
	move.l	(sp)+,d0
	move.l	a1,d5
	bra	dmulcheck

/* d6 + 1 bits of d0:d1 / d2:d3 to d4; d0:d1 = remainder * 2 */
ddivbits:
	moveq	#0,d4
1:	add.l	d4,d4
	cmp.l	d2,d0
	bcs.s	3f
	bne.s	2f
	cmp.l	d3,d1
	bcs.s	3f
2:	sub.l	d3,d1
	subx.l	d2,d0
	addq.b	#1,d4
3:	add.l	d1,d1
	addx.l	d0,d0
	dbra	d6,1b
	rts

ddivspecial:
	or.l	d1,d0
	or.l	d3,d2
	cmp.w	#0x7ff,d5
	bne.s	1f
	tst.l	d0
	bne	dnan
	cmp.w	#0x7ff,d6
	beq	dnan			| infinity / infinity or NaN
	bra	dinf
1:	cmp.w	#0x7ff,d6
	bne.s	2f
	tst.l	d2
	bne	dnan
	bra	dsigned0		| x / infinity
2:	/* a 0. The exponents of subnormal numbers may have changed, those of 0 not */
	tst.l	d2
	bne	dsigned0
	tst.w	d6
	bne	dsigned0
	tst.l	d0
	bne	dinf
	tst.w	d5
	bne	dinf			| (1.0, only the exponent)
	bra	dnan			| 0 / 0

/* ------------------------------------------------------------------ float */

fsub:
	bchg	#31,d1
fadd:
	move.l	d0,d2
	add.l	d2,d2
	move.l	d1,d3
	add.l	d3,d3
	cmp.l	d3,d2
	bcc.s	1f
	exg	d0,d1
	exg	d2,d3
1:	move.l	d0,a0
	move.l	d0,d4
	eor.l	d1,d4
	move.l	#0xff000000,d6
	cmp.l	d6,d2
	bcc	faddspecial
	/* d2, d3 = the numbers * 2: exponents to d5, d6 */
	rol.l	#8,d2
	moveq	#0,d5
	move.b	d2,d5
	rol.l	#8,d3
	moveq	#0,d6
	move.b	d3,d6
	/* mantissas with the 1 at bit 30 */
	move.b	#0,d2
	move.b	#0,d3
	lsr.l	#2,d2
	lsr.l	#2,d3
	tst.b	d5
	beq	faddsmall
	bset	#30,d2
	tst.b	d6
	beq.s	2f
	bset	#30,d3
	bra.s	3f
2:	moveq	#1,d6
3:	sub.w	d5,d6
	neg.w	d6
	beq.s	5f
	cmp.w	#32,d6
	bcc.s	4f
	move.l	d3,d7
	lsr.l	d6,d3
	neg.w	d6
	add.w	#32,d6
	lsl.l	d6,d7
	beq.s	5f
	or.b	#1,d3
	bra.s	5f
4:	moveq	#1,d3
5:	tst.l	d4
	bmi.s	6f
	add.l	d3,d2
	bpl.s	fround
	lsr.l	#1,d2
	bcc.s	7f
	or.b	#1,d2
7:	addq.w	#1,d5
	bra.s	fround
6:	sub.l	d3,d2
	beq.s	fzero
	btst	#30,d2
	bne.s	fround
8:	cmp.w	#1,d5
	beq.s	fround
	subq.w	#1,d5
	add.l	d2,d2
	btst	#30,d2
	beq.s	8b

/* d2 = mantissa with the 1 at bit 30, d5 = exponent >= 1, a0 = sign */
fround:
	move.b	d2,d3
	lsr.l	#7,d2
	and.b	#0x7f,d3
	cmp.b	#0x40,d3
	bcs.s	fpack
	bne.s	1f
	btst	#0,d2
	beq.s	fpack
1:	addq.l	#1,d2
fpack:	subq.w	#1,d5
	cmp.w	#0xfe,d5
	bcc.s	finf
	swap	d5
	clr.w	d5
	lsl.l	#7,d5
	add.l	d5,d2
	cmp.l	#FINF,d2
	bcc.s	finf
	move.l	d2,d0
fsign:	add.l	d0,d0
	move.l	a0,d2
	add.l	d2,d2
	roxr.l	#1,d0
	rts
finf:	move.l	#FINF,d0
	bra.s	fsign
fsigned0:
	moveq	#0,d0
	bra.s	fsign
fzero:	moveq	#0,d0
	rts
fnan:	move.l	#FNAN,d0
	rts
faddsmall:
	lsr.l	#7,d2
	lsr.l	#7,d3
	move.l	d2,d0
	tst.l	d4
	bmi.s	1f
	add.l	d3,d0
	bra.s	fsign
1:	sub.l	d3,d0
	bne.s	fsign
	rts
faddspecial:
	bne.s	fnan			| a = NaN
	cmp.l	d6,d3
	bne.s	1f
	tst.l	d4
	bmi.s	fnan			| infinity - infinity
1:	rts

/* As DUNPACK: d2, d3 = mantissas with the 1 at bit 23, d5, d6 = exponents */
	.macro	FUNPACK special
	move.l	d0,d2
	eor.l	d1,d2
	move.l	d2,a0
	move.l	d0,d2
	move.l	d1,d3
	move.l	d0,d5
	add.l	d5,d5
	rol.l	#8,d5
	and.l	#0xff,d5
	move.l	d1,d6
	add.l	d6,d6
	rol.l	#8,d6
	and.l	#0xff,d6
	move.l	#0x007fffff,d7
	and.l	d7,d2
	and.l	d7,d3
	cmp.w	#0xff,d5
	beq	\special
	cmp.w	#0xff,d6
	beq	\special
	tst.w	d5
	bne.s	1f
	tst.l	d2
	beq	\special
	moveq	#1,d5
5:	subq.w	#1,d5
	add.l	d2,d2
	btst	#23,d2
	beq.s	5b
	bra.s	2f
1:	bset	#23,d2
2:	tst.w	d6
	bne.s	3f
	tst.l	d3
	beq	\special
	moveq	#1,d6
6:	subq.w	#1,d6
	add.l	d3,d3
	btst	#23,d3
	beq.s	6b
	bra.s	4f
3:	bset	#23,d3
4:
	.endm

fmul020:
	FUNPACK	fmulspecial
	add.w	d6,d5
	sub.w	#127,d5
	/* 2^(23+8) * 2^(23+8) = bit 30 of the high long, or 31 */
	lsl.l	#8,d2
	lsl.l	#8,d3
	MULU64(3, 4, 2)			| d4:d2
	tst.l	d2
	beq.s	fmulend
	or.b	#1,d4
fmulend:
	move.l	d4,d2
	bpl.s	fmulcheck
	addq.w	#1,d5
	lsr.l	#1,d2
	bcc.s	fmulcheck
	or.b	#1,d2
fmulcheck:
	cmp.w	#1,d5
	bge	fround
	cmp.w	#-30,d5
	blt	fsigned0
2:	lsr.l	#1,d2
	bcc.s	3f
	or.b	#1,d2
3:	addq.w	#1,d5
	cmp.w	#1,d5
	bne.s	2b
	bra	fround

fmul000:
	FUNPACK	fmulspecial
	add.w	d6,d5
	sub.w	#127,d5
	move.l	d2,d0
	move.l	d3,d1
	lsl.l	#8,d0
	lsl.l	#8,d1
	bsr	mul32
	move.l	d0,d4
	tst.l	d1
	beq	fmulend
	or.b	#1,d4
	bra	fmulend

fmulspecial:
	cmp.w	#0xff,d5
	beq.s	1f
	cmp.w	#0xff,d6
	bne	fsigned0
	exg	d2,d3
	exg	d5,d6
1:	tst.l	d2
	bne	fnan
	tst.w	d6
	bne.s	2f
	tst.l	d3
	beq	fnan
	bra	finf
2:	cmp.w	#0xff,d6
	bne	finf
	tst.l	d3
	bne	fnan
	bra	finf

	.macro	FDIVSTART
	FUNPACK	fdivspecial
	sub.w	d6,d5
	add.w	#127,d5
	cmp.l	d3,d2
	bcc.s	1f
	add.l	d2,d2
	subq.w	#1,d5
1:
	.endm

fdiv020:
	FDIVSTART
	/* a / b between 1 and 2; * 2^30 */
	moveq	#0,d4
	lsr.l	#1,d2
	roxr.l	#1,d4
	lsr.l	#1,d2
	roxr.l	#1,d4
	DIVU64(3, 2, 4)			| d4 = quotient, d2 = remainder
	tst.l	d2
	beq.s	1f
	or.b	#1,d4
1:	move.l	d4,d2
	bra	fmulcheck

fdiv000:
	FDIVSTART
	moveq	#0,d4
	moveq	#24,d6			| 24 bits and one to round
1:	add.l	d4,d4
	cmp.l	d3,d2
	bcs.s	2f
	sub.l	d3,d2
	addq.b	#1,d4
2:	add.l	d2,d2
	dbra	d6,1b
	lsl.l	#6,d4
	tst.l	d2
	beq.s	3f
	or.b	#1,d4
3:	move.l	d4,d2
	bra	fmulcheck

fdivspecial:
	cmp.w	#0xff,d5
	bne.s	1f
	tst.l	d2
	bne	fnan
	cmp.w	#0xff,d6
	beq	fnan
	bra	finf
1:	cmp.w	#0xff,d6
	bne.s	2f
	tst.l	d3
	bne	fnan
	bra	fsigned0
2:	tst.w	d6
	bne	fsigned0
	tst.l	d3
	bne	fsigned0
	tst.w	d5
	bne	finf
	tst.l	d2
	bne	finf
	bra	fnan

/* ------------------------------------------------------------ comparisons */

/* d0:d1 <=> d2:d3 -> d0 = -1, 0, 1; NaN: d4 */
dcmp:
	move.l	d0,d5
	add.l	d5,d5
	cmp.l	#0xffe00000,d5
	bcs.s	1f
	bne.s	9f
	tst.l	d1
	bne.s	9f
1:	move.l	d2,d6
	add.l	d6,d6
	cmp.l	#0xffe00000,d6
	bcs.s	2f
	bne.s	9f
	tst.l	d3
	bne.s	9f
2:	move.l	d0,d7
	eor.l	d2,d7
	bmi.s	5f
	/* the same sign: as integers, negative numbers the other way round */
	cmp.l	d2,d0
	bne.s	3f
	cmp.l	d3,d1
	beq.s	8f
	bcs.s	4f
	bra.s	6f
3:	blt.s	4f			| (the signs are the same)
6:	/* bits of a > bits of b */
	tst.l	d0
	bmi.s	7f
10:	moveq	#1,d0
	rts
4:	tst.l	d0
	bmi.s	10b
7:	moveq	#-1,d0
	rts
5:	/* different signs: equal if both are 0 */
	or.l	d6,d5
	or.l	d1,d5
	or.l	d3,d5
	beq.s	8f
	tst.l	d0
	bmi.s	7b
	bra.s	10b
8:	moveq	#0,d0
	rts
9:	move.l	d4,d0
	rts

/* d0 <=> d1 */
fcmp:
	move.l	d0,d5
	add.l	d5,d5
	move.l	d1,d6
	add.l	d6,d6
	cmp.l	#0xff000000,d5
	bhi.s	9b
	cmp.l	#0xff000000,d6
	bhi.s	9b
	move.l	d0,d7
	eor.l	d1,d7
	bmi.s	5f
	cmp.l	d1,d0
	beq.s	8b
	blt.s	4b
	bra.s	6b
5:	or.l	d6,d5
	beq.s	8b
	tst.l	d0
	bmi.s	7b
	bra.s	10b

/* ------------------------------------------------------------ conversions */

/* Number of zeros in front of the first 1 of d0 (not 0) to d2, d0 shifted */
	.macro	NORM32
	moveq	#0,d2
	cmp.l	#0x10000,d0
	bcc.s	1f
	swap	d0
	moveq	#16,d2
1:	cmp.l	#0x1000000,d0
	bcc.s	2f
	lsl.l	#8,d0
	addq.w	#8,d2
2:	tst.l	d0
	bmi.s	4f
3:	addq.w	#1,d2
	add.l	d0,d0
	bpl.s	3b
4:
	.endm

/* int d0 -> d0:d1 */
i2d:
	moveq	#0,d1
	move.l	d0,a0
	tst.l	d0
	beq.s	9f
	bpl.s	5f
	neg.l	d0
5:	NORM32
	move.w	#1023+31-1,d3		| (the 1 adds one to the exponent)
	sub.w	d2,d3
	move.l	d0,d1
	moveq	#11,d2
	lsr.l	d2,d0
	moveq	#21,d2
	lsl.l	d2,d1
	swap	d3
	clr.w	d3
	lsl.l	#4,d3
	add.l	d3,d0
	bra	dsign
9:	rts

/* int d0 -> float d0 */
i2f:
	move.l	d0,a0
	tst.l	d0
	beq.s	9b
	bpl.s	5f
	neg.l	d0
5:	NORM32
	move.w	#127+31,d5
	sub.w	d2,d5
	move.l	d0,d2
	lsr.l	#1,d2
	bcc	fround
	or.b	#1,d2
	bra	fround

/* float d0 -> d0:d1 */
f2d:
	move.l	d0,a0
	moveq	#0,d1
	add.l	d0,d0
	cmp.l	#0x01000000,d0
	bcs.s	3f
	cmp.l	#0xff000000,d0
	bcc.s	2f
	lsr.l	#1,d0
1:	lsr.l	#1,d0
	roxr.l	#1,d1
	lsr.l	#1,d0
	roxr.l	#1,d1
	lsr.l	#1,d0
	roxr.l	#1,d1
	add.l	#(1023-127)<<20,d0
	bra	dsign
2:	bhi	dnan
	bra	dinf
3:	tst.l	d0
	beq	dsign
	/* subnormal; d0 = mantissa * 2 */
	lsr.l	#1,d0
	move.w	#1023-126-1,d3
4:	subq.w	#1,d3
	add.l	d0,d0
	btst	#23,d0
	beq.s	4b
	swap	d3
	clr.w	d3
	lsl.l	#4,d3
	lsr.l	#1,d0
	roxr.l	#1,d1
	lsr.l	#1,d0
	roxr.l	#1,d1
	lsr.l	#1,d0
	roxr.l	#1,d1
	add.l	d3,d0
	bra	dsign

/* d0:d1 -> float d0 */
d2f:
	move.l	d0,a0
	move.l	d0,d5
	add.l	d5,d5
	cmp.l	#0xffe00000,d5
	bcc.s	3f
	swap	d5
	lsr.w	#5,d5
	sub.w	#1023-127,d5
	/* 1 at bit 30, what falls out counts as "not zero" */
	and.l	#0x000fffff,d0
	bset	#20,d0
	moveq	#10,d3
	lsl.l	d3,d0
	move.l	d1,d2
	lsl.l	d3,d1
	moveq	#22,d3
	lsr.l	d3,d2
	or.l	d0,d2
	tst.l	d1
	beq.s	1f
	or.b	#1,d2
1:	bra	fmulcheck
3:	bne	fnan
	tst.l	d1
	bne	fnan
	bra	finf

/* d0:d1 -> int d0 */
d2i:
	move.l	d0,d2
	add.l	d2,d2
	swap	d2
	lsr.w	#5,d2
	sub.w	#1023,d2
	bcs.s	i0			| less than 1
	cmp.w	#31,d2
	bcc.s	3f
	move.l	d0,d3
	moveq	#11,d4
	lsl.l	d4,d3
	moveq	#21,d4
	lsr.l	d4,d1
	or.l	d1,d3
	bset	#31,d3
	bra.s	f2iend
3:	cmp.w	#1024,d2
	bne.s	ilimit
	move.l	d0,d2
	and.l	#0x000fffff,d2
	or.l	d1,d2
	bne.s	i0
ilimit:	tst.l	d0
	bmi.s	4f
	move.l	#0x7fffffff,d0
	rts
4:	move.l	#0x80000000,d0
	rts
i0:	moveq	#0,d0
	rts

/* float d0 -> int d0 */
f2i:
	move.l	d0,d2
	add.l	d2,d2
	rol.l	#8,d2
	and.w	#0xff,d2
	sub.w	#127,d2
	bcs.s	i0
	cmp.w	#31,d2
	bcc.s	3f
	move.l	d0,d3
	lsl.l	#8,d3
	bset	#31,d3
f2iend:	/* d3 = mantissa with the 1 at bit 31, d2 = exponent */
	neg.w	d2
	add.w	#31,d2
	lsr.l	d2,d3
	tst.l	d0
	bpl.s	1f
	neg.l	d3
1:	move.l	d3,d0
	rts
3:	cmp.w	#128,d2
	bne.s	ilimit
	move.l	d0,d2
	and.l	#0x007fffff,d2
	bne.s	i0
	bra.s	ilimit

/* ------------------------------------------------------------ square root */

/* sqrt(d0:d1), bit by bit: d2:d3 = twice the root so far, d6:d7 = the root
   with one more bit to round, d0:d1 = what is left. The first long of the
   root needs the first long of the rest only. */
dsqrt:
	move.l	d0,d5
	add.l	d5,d5
	cmp.l	#0xffe00000,d5
	bcc	8f			| infinity or NaN
	move.l	d5,d4
	or.l	d1,d4
	beq	9f			| 0, -0
	tst.l	d0
	bmi	dnan
	swap	d5
	lsr.w	#5,d5
	bne.s	1f
	bsr	dsubnormal
	bra.s	2f
1:	and.l	#0x000fffff,d0
	bset	#20,d0
2:	sub.w	#1023,d5
	asr.w	#1,d5
	bcc.s	3f			| even exponent
	add.l	d1,d1
	addx.l	d0,d0
3:	move.w	d5,a1
	add.l	d1,d1
	addx.l	d0,d0
	moveq	#0,d2
	moveq	#0,d6
	move.l	#0x200000,d4
4:	move.l	d2,d5
	add.l	d4,d5
	cmp.l	d5,d0
	bcs.s	5f
	sub.l	d5,d0
	move.l	d5,d2
	add.l	d4,d2
	add.l	d4,d6
5:	add.l	d1,d1
	addx.l	d0,d0
	lsr.l	#1,d4
	bne.s	4b
	moveq	#0,d3
	moveq	#0,d7
	move.l	#0x80000000,d4
6:	move.l	d3,d5
	add.l	d4,d5			| (never a carry here)
	cmp.l	d2,d0
	bcs.s	7f
	bne.s	10f
	cmp.l	d5,d1
	bcs.s	7f
10:	sub.l	d5,d1
	subx.l	d2,d0
	move.l	d5,d3
	add.l	d4,d3
	bcc.s	11f
	addq.l	#1,d2
11:	add.l	d4,d7
7:	add.l	d1,d1
	addx.l	d0,d0
	lsr.l	#1,d4
	bne.s	6b
	/* never halfway between two numbers: the last bit decides */
	addq.l	#1,d7
	bcc.s	12f
	addq.l	#1,d6
12:	lsr.l	#1,d6
	roxr.l	#1,d7
	move.w	a1,d5
	add.w	#1022,d5		| (the 1 adds one)
	swap	d5
	clr.w	d5
	lsl.l	#4,d5
	move.l	d6,d0
	add.l	d5,d0
	move.l	d7,d1
	rts
8:	bne	dnan
	tst.l	d1
	bne	dnan
	tst.l	d0
	bmi	dnan
9:	rts

/* C code for an FPU wants results in FP0 */
#ifdef __HAVE_68881__
#define RETURND	move.l	d1,-(sp); move.l d0,-(sp); fmove.d (sp)+,fp0; rts
#define RETURNF	fmove.s	d0,fp0; rts
#else
#define RETURND	rts
#define RETURNF	rts
#endif

/* ------------------------------------------- entries for the native code */

	.globl	_JitSqrt, _JaSqrt
_JitSqrt:
	move.l	-(a3),d1
	move.l	-(a3),d0
	bsr	dsqrt
	move.l	d1,d2
	move.l	d0,d1
	rts
_JaSqrt:
	movem.l	d2-d7,-(sp)
	movem.l	28(sp),d0-d1
	bsr	dsqrt
	movem.l	(sp)+,d2-d7
	RETURND

	.macro	DD name, function
	.globl	_Jit\name
_Jit\name:
	movem.l	-16(a3),d0-d3
	lea	-16(a3),a3
	bsr	\function
	move.l	d1,d2
	move.l	d0,d1
	rts
	.globl	_Ja\name
_Ja\name:
	movem.l	d2-d7,-(sp)
	movem.l	28(sp),d0-d3
	bsr	\function
	movem.l	(sp)+,d2-d7
	RETURND
	.endm

	.macro	FF name, function
	.globl	_Jit\name
_Jit\name:
	movem.l	-8(a3),d0-d1
	subq.l	#8,a3
	bsr	\function
	move.l	d0,d1
	rts
	.globl	_Ja\name
_Ja\name:
	movem.l	d2-d7,-(sp)
	movem.l	28(sp),d0-d1
	bsr	\function
	movem.l	(sp)+,d2-d7
	RETURNF
	.endm

	/* through a pointer, see JaMathInit() */
	.macro	VIA name, pointer
\name:
	move.l	\pointer,a1
	jmp	(a1)
	.endm

	VIA	dmul, dmulp
	VIA	ddiv, ddivp
	VIA	fmul, fmulp
	VIA	fdiv, fdivp

	DD	DAdd, dadd
	DD	DSub, dsub
	DD	DMul, dmul
	DD	DDiv, ddiv
	FF	FAdd, fadd
	FF	FSub, fsub
	FF	FMul, fmul
	FF	FDiv, fdiv

	.globl	_JitDCmpL, _JitDCmpG, _JitFCmpL, _JitFCmpG
_JitDCmpL:
	moveq	#-1,d4
	bra.s	1f
_JitDCmpG:
	moveq	#1,d4
1:	movem.l	-16(a3),d0-d3
	lea	-16(a3),a3
	bsr	dcmp
	move.l	d0,d1
	rts
_JitFCmpL:
	moveq	#-1,d4
	bra.s	1f
_JitFCmpG:
	moveq	#1,d4
1:	movem.l	-8(a3),d0-d1
	subq.l	#8,a3
	bsr	fcmp
	move.l	d0,d1
	rts

	.globl	_JitI2D, _JitI2F, _JitF2D, _JitD2F, _JitD2I, _JitF2I
_JitI2D:
	move.l	-(a3),d0
	bsr	i2d
	bra.s	1f
_JitF2D:
	move.l	-(a3),d0
	bsr	f2d
1:	move.l	d1,d2
	move.l	d0,d1
	rts
_JitI2F:
	move.l	-(a3),d0
	bsr	i2f
	move.l	d0,d1
	rts
_JitF2I:
	move.l	-(a3),d0
	bsr	f2i
	move.l	d0,d1
	rts
_JitD2F:
	move.l	-(a3),d1
	move.l	-(a3),d0
	bsr	d2f
	move.l	d0,d1
	rts
_JitD2I:
	move.l	-(a3),d1
	move.l	-(a3),d0
	bsr	d2i
	move.l	d0,d1
	rts

/* C: result, value for NaN on the stack */
	.globl	_JaDCmp, _JaFCmp
_JaDCmp:
	movem.l	d2-d7,-(sp)
	movem.l	28(sp),d0-d4
	bsr	dcmp
	movem.l	(sp)+,d2-d7
	rts
_JaFCmp:
	movem.l	d2-d7,-(sp)
	movem.l	28(sp),d0-d1
	move.l	36(sp),d4
	bsr	fcmp
	movem.l	(sp)+,d2-d7
	rts

	.macro	CONV name, function
	.globl	_Ja\name
_Ja\name:
	movem.l	d2-d5,-(sp)
	movem.l	20(sp),d0-d1
	bsr	\function
	movem.l	(sp)+,d2-d5
	.endm

	CONV	I2D, i2d
	RETURND
	CONV	I2F, i2f
	RETURNF
	CONV	F2D, f2d
	RETURND
	CONV	D2F, d2f
	RETURNF
	CONV	D2I, d2i
	rts
	CONV	F2I, f2i
	rts

/* void JaMathInit(long mul64): nonzero = the processor has mulu.l and divu.l
   with 64 bits */
	.globl	_JaMathInit
_JaMathInit:
	tst.l	4(sp)
	beq.s	1f
	move.l	#dmul020,dmulp
	move.l	#ddiv020,ddivp
	move.l	#fmul020,fmulp
	move.l	#fdiv020,fdivp
1:	rts

	.data
	.even
dmulp:	.long	dmul000
ddivp:	.long	ddiv000
fmulp:	.long	fmul000
fdivp:	.long	fdiv000
