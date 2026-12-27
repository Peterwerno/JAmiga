/*
 * File:    java-ssl/bignum68k.S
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
 * The functions of bignum.h for the 68k, for the 68020 (ending with 20) and
 * for the 68000 (00). Products are added up column by column, beginning with
 * those for the lowest word of the result, so each word is written once.
 *
 * All parameters are on the stack, results in d0.
 */

	.text
	.even

/* --- 68020: 32 x 32 bits. The sum of a column is d4:d3:d2, d6 is 0 --- */

	.macro	STEP20
	move.l	-(a0),d0
	mulu.l	(a1)+,d1:d0
	add.l	d0,d2
	addx.l	d1,d3
	addx.l	d6,d4
	.endm

	.macro	NEXT20
	move.l	d2,-(a2)
	move.l	d3,d2
	move.l	d4,d3
	moveq	#0,d4
	.endm

/* void BigMul20(u32 *r, const u32 *a, const u32 *b, long n) */
	.globl	_BigMul20
_BigMul20:
	movem.l	d2-d7/a2-a4,-(sp)
	move.l	52(sp),d0
	lsl.l	#2,d0
	move.l	40(sp),a2
	add.l	d0,a2
	add.l	d0,a2
	move.l	44(sp),a3
	add.l	d0,a3
	move.l	48(sp),a4
	add.l	d0,a4
	moveq	#0,d2
	moveq	#0,d3
	moveq	#0,d4
	moveq	#0,d6
	moveq	#0,d7
	/* 1, 2, ... n products */
1:	subq.l	#4,a4
	move.l	a3,a0
	move.l	a4,a1
	move.w	d7,d5
2:	STEP20
	dbf	d5,2b
	NEXT20
	addq.w	#1,d7
	cmp.l	48(sp),a4
	bne.s	1b
	/* n - 1, ... 1 products */
	subq.w	#2,d7
	bmi.s	5f
3:	subq.l	#4,a3
	move.l	a3,a0
	move.l	a4,a1
	move.w	d7,d5
4:	STEP20
	dbf	d5,4b
	NEXT20
	subq.w	#1,d7
	bpl.s	3b
5:	move.l	d2,-(a2)
	movem.l	(sp)+,d2-d7/a2-a4
	rts

/* One column of a square: each product occurs twice but for the one in the
   middle, if the number of products (d7) is odd. a6:a5 is carried on.
   That one is not mulu.l d0,d1:d0, because AmigaOS 4 gets the upper half of
   the result wrong if the factor is the register for the lower half */
	.macro	COLUMN20
	move.l	a3,a0
	move.l	a4,a1
	moveq	#0,d2
	moveq	#0,d3
	moveq	#0,d4
	move.w	d7,d5
	lsr.w	#1,d5
	subq.w	#1,d5
	bmi.s	8f
7:	STEP20
	dbf	d5,7b
	add.l	d2,d2
	addx.l	d3,d3
	addx.l	d4,d4
8:	btst	#0,d7
	beq.s	9f
	move.l	-(a0),d0
	move.l	d0,d5
	mulu.l	d5,d1:d0
	add.l	d0,d2
	addx.l	d1,d3
	addx.l	d6,d4
9:	move.l	a5,d0
	add.l	d0,d2
	move.l	a6,d0
	addx.l	d0,d3
	addx.l	d6,d4
	move.l	d2,-(a2)
	move.l	d3,a5
	move.l	d4,a6
	.endm

/* void BigSquare20(u32 *r, const u32 *a, long n) */
	.globl	_BigSquare20
_BigSquare20:
	movem.l	d2-d7/a2-a6,-(sp)
	move.l	56(sp),d0
	lsl.l	#2,d0
	move.l	48(sp),a2
	add.l	d0,a2
	add.l	d0,a2
	move.l	52(sp),a3
	add.l	d0,a3
	move.l	a3,a4
	sub.l	a5,a5
	sub.l	a6,a6
	moveq	#0,d6
	moveq	#1,d7
1:	subq.l	#4,a4
	COLUMN20
	addq.w	#1,d7
	cmp.l	52(sp),a4
	bne.s	1b
	subq.w	#2,d7
	beq.s	3f
2:	subq.l	#4,a3
	COLUMN20
	subq.w	#1,d7
	bne.s	2b
3:	move.l	a5,-(a2)
	movem.l	(sp)+,d2-d7/a2-a6
	rts

/* u32 BigAddMul20(u32 *r, const u32 *a, long n, u32 b) */
	.globl	_BigAddMul20
_BigAddMul20:
	movem.l	d2-d5,-(sp)
	move.l	20(sp),a1
	move.l	24(sp),a0
	move.l	28(sp),d5
	move.l	32(sp),d2
	move.l	d5,d0
	lsl.l	#2,d0
	add.l	d0,a0
	add.l	d0,a1
	moveq	#0,d3
	moveq	#0,d4
	subq.w	#1,d5
1:	move.l	-(a0),d0
	mulu.l	d2,d1:d0
	add.l	d3,d0
	addx.l	d4,d1
	add.l	d0,-(a1)
	addx.l	d4,d1
	move.l	d1,d3
	dbf	d5,1b
	move.l	d3,d0
	movem.l	(sp)+,d2-d5
	rts

/* --- 68000: 16 x 16 bits. The sum of a column is d3:d2 (48 bits) --- */

	.macro	STEP00
	move.w	-(a0),d0
	mulu.w	(a1)+,d0
	add.l	d0,d2
	addx.w	d6,d3
	.endm

	.macro	NEXT00
	move.w	d2,-(a2)
	clr.w	d2
	swap	d2
	swap	d3
	add.l	d3,d2
	moveq	#0,d3
	.endm

/* void BigMul00(u32 *r, const u32 *a, const u32 *b, long n) */
	.globl	_BigMul00
_BigMul00:
	movem.l	d2-d7/a2-a4,-(sp)
	move.l	52(sp),d0
	lsl.l	#2,d0
	move.l	40(sp),a2
	add.l	d0,a2
	add.l	d0,a2
	move.l	44(sp),a3
	add.l	d0,a3
	move.l	48(sp),a4
	add.l	d0,a4
	moveq	#0,d2
	moveq	#0,d3
	moveq	#0,d6
	moveq	#0,d7
1:	subq.l	#2,a4
	move.l	a3,a0
	move.l	a4,a1
	move.w	d7,d5
2:	STEP00
	dbf	d5,2b
	NEXT00
	addq.w	#1,d7
	cmp.l	48(sp),a4
	bne.s	1b
	subq.w	#2,d7
3:	subq.l	#2,a3
	move.l	a3,a0
	move.l	a4,a1
	move.w	d7,d5
4:	STEP00
	dbf	d5,4b
	NEXT00
	subq.w	#1,d7
	bpl.s	3b
	move.w	d2,-(a2)
	movem.l	(sp)+,d2-d7/a2-a4
	rts

	.macro	COLUMN00
	move.l	a3,a0
	move.l	a4,a1
	moveq	#0,d2
	moveq	#0,d3
	move.w	d7,d5
	lsr.w	#1,d5
	subq.w	#1,d5
	bmi.s	8f
7:	STEP00
	dbf	d5,7b
	add.l	d2,d2
	addx.w	d3,d3
8:	btst	#0,d7
	beq.s	9f
	move.w	-(a0),d0
	mulu.w	d0,d0
	add.l	d0,d2
	addx.w	d6,d3
9:	add.l	a5,d2
	addx.w	d6,d3
	NEXT00
	move.l	d2,a5
	.endm

/* void BigSquare00(u32 *r, const u32 *a, long n) */
	.globl	_BigSquare00
_BigSquare00:
	movem.l	d2-d7/a2-a6,-(sp)
	move.l	56(sp),d0
	lsl.l	#2,d0
	move.l	48(sp),a2
	add.l	d0,a2
	add.l	d0,a2
	move.l	52(sp),a3
	add.l	d0,a3
	move.l	a3,a4
	sub.l	a5,a5
	moveq	#0,d6
	moveq	#1,d7
1:	subq.l	#2,a4
	COLUMN00
	addq.w	#1,d7
	cmp.l	52(sp),a4
	bne.s	1b
	subq.w	#2,d7
2:	subq.l	#2,a3
	COLUMN00
	subq.w	#1,d7
	bne.s	2b
	move.w	a5,-(a2)
	movem.l	(sp)+,d2-d7/a2-a6
	rts

	.macro	ADD00
	move.w	-(a0),d0
	mulu.w	d2,d0
	add.l	d3,d0
	moveq	#0,d1
	move.w	-(a1),d1
	add.l	d1,d0
	move.w	d0,(a1)
	clr.w	d0
	swap	d0
	move.l	d0,d3
	.endm

/* u32 BigAddMul00(u32 *r, const u32 *a, long n, u32 b) */
	.globl	_BigAddMul00
_BigAddMul00:
	movem.l	d2-d6,-(sp)
	move.l	24(sp),a1
	move.l	28(sp),a0
	move.l	32(sp),d5
	move.l	36(sp),d2
	move.l	d5,d0
	lsl.l	#2,d0
	add.l	d0,a0
	add.l	d0,a1
	add.w	d5,d5
	move.w	d5,d4
	subq.w	#1,d5
	moveq	#0,d3
	/* the lower half of b */
1:	ADD00
	dbf	d5,1b
	move.l	d3,d6
	/* the upper one, 16 bits further left */
	move.l	32(sp),d0
	lsl.l	#2,d0
	move.l	24(sp),a1
	add.l	d0,a1
	subq.l	#2,a1
	add.l	d0,a0
	swap	d2
	moveq	#0,d3
	subq.w	#2,d4
2:	ADD00
	dbf	d4,2b
	move.w	-(a0),d0
	mulu.w	d2,d0
	add.l	d3,d0
	add.l	d6,d0
	movem.l	(sp)+,d2-d6
	rts

/* --- any 68k --- */

/* u32 BigAdd(u32 *r, const u32 *a, const u32 *b, long n) */
	.globl	_BigAdd
_BigAdd:
	movem.l	d2/a2,-(sp)
	move.l	24(sp),d2
	move.l	d2,d0
	lsl.l	#2,d0
	move.l	12(sp),a2
	add.l	d0,a2
	move.l	16(sp),a0
	add.l	d0,a0
	move.l	20(sp),a1
	add.l	d0,a1
	subq.w	#1,d2
	sub.l	d0,d0			/* X = 0 */
1:	move.l	-(a0),d0
	move.l	-(a1),d1
	addx.l	d1,d0
	move.l	d0,-(a2)
	dbf	d2,1b
	moveq	#0,d0
	addx.l	d0,d0
	movem.l	(sp)+,d2/a2
	rts

/* u32 BigSub(u32 *r, const u32 *a, const u32 *b, long n) */
	.globl	_BigSub
_BigSub:
	movem.l	d2/a2,-(sp)
	move.l	24(sp),d2
	move.l	d2,d0
	lsl.l	#2,d0
	move.l	12(sp),a2
	add.l	d0,a2
	move.l	16(sp),a0
	add.l	d0,a0
	move.l	20(sp),a1
	add.l	d0,a1
	subq.w	#1,d2
	sub.l	d0,d0
1:	move.l	-(a0),d0
	move.l	-(a1),d1
	subx.l	d1,d0
	move.l	d0,-(a2)
	dbf	d2,1b
	moveq	#0,d0
	addx.l	d0,d0
	movem.l	(sp)+,d2/a2
	rts

/* --- one step of RSA --- */

/*
 * u32 BigMontgomery20(u32 *r, u32 *t, const u32 *m, long n, u32 inverse)
 *
 * A multiple q * m is added to t (2 * n words), so that its lower half gets
 * 0; r is the upper half, and the word above is returned. Each word of q
 * takes the place of the word of t that it makes 0. inverse is -1 / m modulo
 * 2^32.
 */
	.globl	_BigMontgomery20
_BigMontgomery20:
	movem.l	d2-d7/a2-a5,-(sp)
	move.l	56(sp),d0
	lsl.l	#2,d0
	move.l	44(sp),a5
	add.l	d0,a5
	move.l	48(sp),a2
	add.l	d0,a2
	add.l	d0,a2
	move.l	a2,a3
	move.l	52(sp),a4
	add.l	d0,a4
	moveq	#0,d2
	moveq	#0,d3
	moveq	#0,d4
	moveq	#0,d6
	moveq	#0,d7
1:	subq.l	#4,a4
	move.l	a3,a0
	move.l	a4,a1
	move.w	d7,d5
	bra.s	3f
2:	STEP20
3:	dbf	d5,2b
	add.l	-(a2),d2
	addx.l	d6,d3
	addx.l	d6,d4
	move.l	d2,d0
	mulu.l	60(sp),d0
	move.l	d0,(a2)
	mulu.l	(a1),d1:d0
	add.l	d0,d2
	addx.l	d1,d3
	addx.l	d6,d4
	move.l	d3,d2
	move.l	d4,d3
	moveq	#0,d4
	addq.w	#1,d7
	cmp.l	52(sp),a4
	bne.s	1b
	subq.w	#1,d7
4:	subq.l	#4,a3
	move.l	a3,a0
	move.l	a4,a1
	move.w	d7,d5
	bra.s	6f
5:	STEP20
6:	dbf	d5,5b
	add.l	-(a2),d2
	addx.l	d6,d3
	addx.l	d6,d4
	move.l	d2,-(a5)
	move.l	d3,d2
	move.l	d4,d3
	moveq	#0,d4
	dbf	d7,4b
	move.l	d2,d0
	movem.l	(sp)+,d2-d7/a2-a5
	rts

/* The same with words of 16 bits */
	.macro	SHIFT00
	clr.w	d2
	swap	d2
	swap	d3
	add.l	d3,d2
	moveq	#0,d3
	.endm

	.globl	_BigMontgomery00
_BigMontgomery00:
	movem.l	d2-d7/a2-a5,-(sp)
	move.l	56(sp),d0
	lsl.l	#2,d0
	move.l	44(sp),a5
	add.l	d0,a5
	move.l	48(sp),a2
	add.l	d0,a2
	add.l	d0,a2
	move.l	a2,a3
	move.l	52(sp),a4
	add.l	d0,a4
	moveq	#0,d2
	moveq	#0,d3
	moveq	#0,d6
	moveq	#0,d7
1:	subq.l	#2,a4
	move.l	a3,a0
	move.l	a4,a1
	move.w	d7,d5
	bra.s	3f
2:	STEP00
3:	dbf	d5,2b
	moveq	#0,d0
	move.w	-(a2),d0
	add.l	d0,d2
	addx.w	d6,d3
	move.w	d2,d0
	mulu.w	62(sp),d0
	move.w	d0,(a2)
	mulu.w	(a1),d0
	add.l	d0,d2
	addx.w	d6,d3
	SHIFT00
	addq.w	#1,d7
	cmp.l	52(sp),a4
	bne.s	1b
	subq.w	#1,d7
4:	subq.l	#2,a3
	move.l	a3,a0
	move.l	a4,a1
	move.w	d7,d5
	bra.s	6f
5:	STEP00
6:	dbf	d5,5b
	moveq	#0,d0
	move.w	-(a2),d0
	add.l	d0,d2
	addx.w	d6,d3
	move.w	d2,-(a5)
	SHIFT00
	dbf	d7,4b
	move.l	d2,d0
	movem.l	(sp)+,d2-d7/a2-a5
	rts

/* --- numbers modulo p, only roughly: they stay below 2^(32 * n) --- */

/* void ModAdd(u32 *r, const u32 *a, const u32 *b, long n, const u32 *p) */
	.globl	_ModAdd
_ModAdd:
	movem.l	d2/a2,-(sp)
	move.l	24(sp),d2
	move.l	d2,d0
	lsl.l	#2,d0
	move.l	12(sp),a2
	add.l	d0,a2
	move.l	16(sp),a0
	add.l	d0,a0
	move.l	20(sp),a1
	add.l	d0,a1
	subq.w	#1,d2
	sub.l	d0,d0
1:	move.l	-(a0),d0
	move.l	-(a1),d1
	addx.l	d1,d0
	move.l	d0,-(a2)
	dbf	d2,1b
	moveq	#0,d0
	addx.l	d0,d0
	beq.s	4f
	/* 2^(32 * n) too much */
2:	move.l	24(sp),d2
	move.l	d2,d0
	lsl.l	#2,d0
	add.l	d0,a2
	move.l	28(sp),a1
	add.l	d0,a1
	subq.w	#1,d2
	sub.l	d0,d0
3:	move.l	-(a2),d0
	move.l	-(a1),d1
	subx.l	d1,d0
	move.l	d0,(a2)
	dbf	d2,3b
	moveq	#0,d0
	addx.l	d0,d0
	beq.s	2b
4:	movem.l	(sp)+,d2/a2
	rts

/* void ModSub(u32 *r, const u32 *a, const u32 *b, long n, const u32 *p) */
	.globl	_ModSub
_ModSub:
	movem.l	d2/a2,-(sp)
	move.l	24(sp),d2
	move.l	d2,d0
	lsl.l	#2,d0
	move.l	12(sp),a2
	add.l	d0,a2
	move.l	16(sp),a0
	add.l	d0,a0
	move.l	20(sp),a1
	add.l	d0,a1
	subq.w	#1,d2
	sub.l	d0,d0
1:	move.l	-(a0),d0
	move.l	-(a1),d1
	subx.l	d1,d0
	move.l	d0,-(a2)
	dbf	d2,1b
	moveq	#0,d0
	addx.l	d0,d0
	beq.s	4f
2:	move.l	24(sp),d2
	move.l	d2,d0
	lsl.l	#2,d0
	add.l	d0,a2
	move.l	28(sp),a1
	add.l	d0,a1
	subq.w	#1,d2
	sub.l	d0,d0
3:	move.l	-(a2),d0
	move.l	-(a1),d1
	addx.l	d1,d0
	move.l	d0,(a2)
	dbf	d2,3b
	moveq	#0,d0
	addx.l	d0,d0
	beq.s	2b
4:	movem.l	(sp)+,d2/a2
	rts

/*
 * long Reduce256(u32 *r, const u32 *c), long Reduce384(...): a product back
 * to the size of the prime, see curves.c. The sum of a column is d1:d0, with
 * a sign; P and M add and subtract a word of c, counted from the right.
 */
	.macro	P	i
	add.l	4*(LAST-(\i))(a0),d0
	addx.l	d2,d1
	.endm

	.macro	M	i
	sub.l	4*(LAST-(\i))(a0),d0
	subx.l	d2,d1
	.endm

	.macro	CARRY
	move.l	d1,d0
	add.l	d1,d1
	subx.l	d1,d1
	.endm

	.macro	WORD
	move.l	d0,-(a1)
	CARRY
	.endm

	/* The carry of the last column is d4:d3; it goes to some words */
	.macro	PLUS
	add.l	d3,d0
	addx.l	d4,d1
	.endm

	.macro	MINUS
	sub.l	d3,d0
	subx.l	d4,d1
	.endm

	.macro	AGAIN
	add.l	-(a1),d0
	addx.l	d2,d1
	move.l	d0,(a1)
	CARRY
	.endm

LAST	=	15
	.globl	_Reduce256
_Reduce256:
	movem.l	d2-d4,-(sp)
	move.l	16(sp),a1
	move.l	20(sp),a0
	lea	32(a1),a1
	moveq	#0,d0
	moveq	#0,d1
	moveq	#0,d2
	P	0
	P	8
	P	9
	M	11
	M	12
	M	13
	M	14
	WORD
	P	1
	P	9
	P	10
	M	12
	M	13
	M	14
	M	15
	WORD
	P	2
	P	10
	P	11
	M	13
	M	14
	M	15
	WORD
	P	3
	P	11
	P	11
	P	12
	P	12
	P	13
	M	15
	M	8
	M	9
	WORD
	P	4
	P	12
	P	12
	P	13
	P	13
	P	14
	M	9
	M	10
	WORD
	P	5
	P	13
	P	13
	P	14
	P	14
	P	15
	M	10
	M	11
	WORD
	P	6
	P	14
	P	14
	P	15
	P	15
	P	14
	P	13
	M	8
	M	9
	WORD
	P	7
	P	15
	P	15
	P	15
	P	8
	M	10
	M	11
	M	12
	M	13
	WORD
	/* 2^256 = 2^224 - 2^192 - 2^96 + 1 */
	move.l	d0,d3
	beq.s	1f
	move.l	d1,d4
	lea	32(a1),a1
	AGAIN
	AGAIN
	AGAIN
	MINUS
	AGAIN
	AGAIN
	AGAIN
	MINUS
	AGAIN
	PLUS
	AGAIN
1:	movem.l	(sp)+,d2-d4
	rts

LAST	=	23
	.globl	_Reduce384
_Reduce384:
	movem.l	d2-d4,-(sp)
	move.l	16(sp),a1
	move.l	20(sp),a0
	lea	48(a1),a1
	moveq	#0,d0
	moveq	#0,d1
	moveq	#0,d2
	P	0
	P	12
	P	21
	P	20
	M	23
	WORD
	P	1
	P	13
	P	22
	P	23
	M	12
	M	20
	WORD
	P	2
	P	14
	P	23
	M	13
	M	21
	WORD
	P	3
	P	15
	P	12
	P	20
	P	21
	M	14
	M	22
	M	23
	WORD
	P	4
	P	21
	P	21
	P	16
	P	13
	P	12
	P	20
	P	22
	M	15
	M	23
	M	23
	WORD
	P	5
	P	22
	P	22
	P	17
	P	14
	P	13
	P	21
	P	23
	M	16
	WORD
	P	6
	P	23
	P	23
	P	18
	P	15
	P	14
	P	22
	M	17
	WORD
	P	7
	P	19
	P	16
	P	15
	P	23
	M	18
	WORD
	P	8
	P	20
	P	17
	P	16
	M	19
	WORD
	P	9
	P	21
	P	18
	P	17
	M	20
	WORD
	P	10
	P	22
	P	19
	P	18
	M	21
	WORD
	P	11
	P	23
	P	20
	P	19
	M	22
	WORD
	/* 2^384 = 2^128 + 2^96 - 2^32 + 1 */
	move.l	d0,d3
	beq.s	3f
	move.l	d1,d4
	lea	48(a1),a1
	AGAIN
	MINUS
	AGAIN
	AGAIN
	PLUS
	AGAIN
	PLUS
	AGAIN
	moveq	#6,d3
2:	tst.l	d0
	beq.s	3f
	AGAIN
	dbf	d3,2b
3:	movem.l	(sp)+,d2-d4
	rts
