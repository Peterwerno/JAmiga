/*
 * File:    java-ssl/cipher68k.S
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
 * The inner parts of cipher.c for the 68k. Parameters are on the stack.
 */

	.text
	.even

/* --- Poly1305 for the 68020 --- */

/* struct Poly */
R	=	0
H	=	28

	/* The next word of the data, highest byte last */
	.macro	WORD
	move.l	(a2)+,d0
	rol.w	#8,d0
	swap	d0
	rol.w	#8,d0
	.endm

	/* One product for the column d4:d3:d2; d6 = 0 */
	.macro	STEP
	move.l	(a0)+,d0
	mulu.l	(a1)+,d1:d0
	add.l	d0,d2
	addx.l	d1,d3
	addx.l	d6,d4
	.endm

/* void PolyBlocks20(struct Poly *poly, const unsigned char *data, long blocks) */
	.globl	_PolyBlocks20
_PolyBlocks20:
	movem.l	d2-d7/a2-a6,-(sp)
	move.l	48(sp),a3
	move.l	52(sp),a2
	move.l	56(sp),d7
	beq	9f
	moveq	#0,d6
1:	/* h = h + data + 2^128 */
	WORD
	add.l	d0,H(a3)
	WORD
	move.l	H+4(a3),d1
	addx.l	d0,d1
	move.l	d1,H+4(a3)
	WORD
	move.l	H+8(a3),d1
	addx.l	d0,d1
	move.l	d1,H+8(a3)
	WORD
	move.l	H+12(a3),d1
	addx.l	d0,d1
	move.l	d1,H+12(a3)
	moveq	#1,d0
	move.l	H+16(a3),d5
	addx.l	d0,d5
	move.l	d5,H+16(a3)
	/* times r; what is above 2^130 comes back in times 5 */
	moveq	#0,d2
	moveq	#0,d3
	moveq	#0,d4
	lea	H(a3),a0
	lea	R+12(a3),a1
	STEP
	STEP
	STEP
	STEP
	move.l	d2,a4
	move.l	d3,d2
	move.l	d4,d3
	moveq	#0,d4
	lea	H(a3),a0
	lea	R+8(a3),a1
	STEP
	STEP
	STEP
	STEP
	STEP
	move.l	d2,a5
	move.l	d3,d2
	move.l	d4,d3
	moveq	#0,d4
	lea	H(a3),a0
	lea	R+4(a3),a1
	STEP
	STEP
	STEP
	STEP
	STEP
	move.l	d2,a6
	move.l	d3,d2
	move.l	d4,d3
	moveq	#0,d4
	lea	H(a3),a0
	move.l	a3,a1
	STEP
	STEP
	STEP
	STEP
	STEP
	/* d2 is word 3, d3 the start of word 4 */
	mulu.l	R+12(a3),d5
	add.l	d5,d3
	move.l	d3,d0
	moveq	#3,d1
	and.l	d1,d3
	move.l	d0,d1
	lsr.l	#2,d1
	sub.l	d3,d0
	add.l	d1,d0
	move.l	a4,d1
	add.l	d0,d1
	move.l	d1,H(a3)
	move.l	a5,d1
	addx.l	d6,d1
	move.l	d1,H+4(a3)
	move.l	a6,d1
	addx.l	d6,d1
	move.l	d1,H+8(a3)
	addx.l	d6,d2
	move.l	d2,H+12(a3)
	addx.l	d6,d3
	move.l	d3,H+16(a3)
	subq.l	#1,d7
	bne	1b
9:	movem.l	(sp)+,d2-d7/a2-a6
	rts

/* --- GHASH for any 68k --- */

/*
 * void GhashBlocks(u32 *z, const u32 *tables, const unsigned short *reduce,
 *                  const unsigned char *data, long blocks)
 *
 * z is d0-d3. x, the last z plus the data, is on the stack.
 */

	.globl	_GhashBlocks
_GhashBlocks:
	movem.l	d2-d7/a2-a6,-(sp)
	lea	-20(sp),sp
	move.l	68(sp),a0
	movem.l	(a0),d0-d3
	move.l	72(sp),a2
	lea	256(a2),a3
	move.l	76(sp),a4
	move.l	#0xFF000000,d6
1:	movem.l	d0-d3,(sp)
	move.l	80(sp),a5
	lea	16(a5),a5
	move.l	a5,80(sp)
	lea	16(sp),a6
	moveq	#0,d0
	moveq	#0,d1
	moveq	#0,d2
	moveq	#0,d3
	moveq	#15,d7
2:	/* z = z * x^8 */
	moveq	#0,d5
	move.b	d3,d5
	add.w	d5,d5
	lsr.l	#8,d3
	ror.l	#8,d2
	move.l	d2,d4
	and.l	d6,d4
	or.l	d4,d3
	eor.l	d4,d2
	ror.l	#8,d1
	move.l	d1,d4
	and.l	d6,d4
	or.l	d4,d2
	eor.l	d4,d1
	ror.l	#8,d0
	move.l	d0,d4
	and.l	d6,d4
	or.l	d4,d1
	eor.l	d4,d0
	swap	d0
	move.w	0(a4,d5.w),d4
	eor.w	d4,d0
	swap	d0
	/* z = z + h * byte */
	move.b	-(a6),d4
	move.b	-(a5),d5
	eor.b	d4,d5
	moveq	#0,d4
	move.b	d5,d4
	and.w	#0xF0,d4
	lsl.w	#4,d5
	and.w	#0xF0,d5
	lea	0(a2,d5.w),a0
	lea	0(a3,d4.w),a1
	move.l	(a0)+,d4
	eor.l	d4,d0
	move.l	(a0)+,d4
	eor.l	d4,d1
	move.l	(a0)+,d4
	eor.l	d4,d2
	move.l	(a0)+,d4
	eor.l	d4,d3
	move.l	(a1)+,d4
	eor.l	d4,d0
	move.l	(a1)+,d4
	eor.l	d4,d1
	move.l	(a1)+,d4
	eor.l	d4,d2
	move.l	(a1)+,d4
	eor.l	d4,d3
	dbf	d7,2b
	subq.l	#1,84(sp)
	bne	1b
	move.l	68(sp),a0
	movem.l	d0-d3,(a0)
	lea	20(sp),sp
	movem.l	(sp)+,d2-d7/a2-a6
	rts
