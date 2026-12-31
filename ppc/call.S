/*
 * File:    ppc/call.S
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
 * void JaCallNative(void *function, unsigned long gpr[8], double fpr[8],
 *                   unsigned long *stack, long words, void *results)
 *
 * Calls a C function with the arguments that CallJNIMethod() (src/runtime.c)
 * has sorted: the first ones for r3 to r10 and f1 to f8, and "words" longs
 * for the stack. results gets r3 and r4, and f1 behind them. r2 and r13,
 * which belong to the system, are not touched. System V ABI, 32 bits
 */

	.text
	.align	2
	.globl	JaCallNative
	.type	JaCallNative, @function
JaCallNative:
	stwu	1,-32(1)
	mflr	0
	stw	0,36(1)
	stw	30,24(1)
	stw	31,28(1)
	mr	31,1			/* this frame */
	mr	30,8			/* results */
	mr	11,3			/* function */
	mr	12,4			/* gpr */

	/* room for the longs on the stack, a multiple of 16 bytes */
	cmpwi	7,0
	beq	2f
	slwi	0,7,2
	addi	0,0,8+15
	rlwinm	0,0,0,0,27
	neg	0,0
	mr	9,1
	stwux	9,1,0
	addi	9,1,4
	addi	6,6,-4
	mtctr	7
1:	lwzu	0,4(6)
	stwu	0,4(9)
	bdnz	1b
2:
	lfd	1,0(5)
	lfd	2,8(5)
	lfd	3,16(5)
	lfd	4,24(5)
	lfd	5,32(5)
	lfd	6,40(5)
	lfd	7,48(5)
	lfd	8,56(5)
	mtlr	11
	lwz	3,0(12)
	lwz	4,4(12)
	lwz	5,8(12)
	lwz	6,12(12)
	lwz	7,16(12)
	lwz	8,20(12)
	lwz	9,24(12)
	lwz	10,28(12)
	blrl

	stw	3,0(30)
	stw	4,4(30)
	stfd	1,8(30)
	mr	1,31
	lwz	0,36(1)
	lwz	30,24(1)
	lwz	31,28(1)
	mtlr	0
	addi	1,1,32
	blr
	.size	JaCallNative, .-JaCallNative
