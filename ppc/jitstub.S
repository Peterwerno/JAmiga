/*
 * File:    ppc/jitstub.S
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
 * Stubs of the JIT compiler: the fixed code between the VM and the generated
 * code. See jitemit.h for the registers and for how calls work.
 *
 * Calls. JitCallVirtual/Special/Static get r4 = constant pool entry, r3 =
 * object, r11 = end of the arguments. The entry knows the method once the VM
 * has made the call for the first time (inline cache for virtual calls, then
 * the table jitMethodCache). They jump to the direct entry of the method (r4
 * = the method), which returns to the generated code. JitSlowStub is the
 * entry of the methods that are not translated: JitInvoke() makes the call.
 */

#include "jitemit.h"
#include "jitcache.h"

#define RFRAME	30
#define RTHREAD	31

	.macro	function name
	.align	2
	.globl	\name
	.type	\name, @function
\name:
	.endm

	.macro	address reg, name
	lis	\reg,\name@ha
	addi	\reg,\reg,\name@l
	.endm

	.text

/* long JitEnterStub(void *code, void *target, struct MethodFrame *frame,
                     struct VMThread *thrd, struct JitResult *result) */
	function JitEnterStub
	stwu	1,-32(1)
	mflr	0
	stw	0,36(1)
	stw	30,24(1)
	stw	31,28(1)
	stw	7,8(1)
	addi	3,3,JIT_ENTER
	mtctr	3
	mr	3,4
	mr	4,5
	mr	RFRAME,5
	mr	RTHREAD,6
	bctrl
/* the method has returned here */
JitEntered:
	lwz	7,8(1)
	stw	3,0(7)
	stw	4,4(7)
	stfd	1,8(7)
	stfs	1,16(7)
	li	3,0
	b	1f
/* it goes on in the interpreter: from JitLeaveStub */
JitEnteredLeft:
	li	3,-1
1:	lwz	0,36(1)
	lwz	30,24(1)
	lwz	31,28(1)
	mtlr	0
	addi	1,1,32
	blr

/* A method goes on in the interpreter. r3 = its frame, all the rest is as if
   it had returned */
	function JitLeaveStub
	mflr	0
	address	12,JitEntered
	cmplw	0,12
	beq	JitEnteredLeft
	stwu	1,-16(1)
	stw	0,20(1)
	mr	4,3
	lwz	3,JIT_THREAD_ENV(RTHREAD)
	bl	JitFinish
/* r3 = slots of the result, which is on the operand stack, or -1 */
JitDone:
	lwz	0,20(1)
	addi	1,1,16
	mtlr	0
	cmpwi	3,0
	blt	JitUnwind
	beqlr
	lwz	5,JIT_FRAME_STACKPTR(RFRAME)
	lwz	6,JIT_FRAME_STACK(RFRAME)
	slwi	5,5,2
	add	6,6,5
	cmpwi	3,1
	bne	1f
	lwz	3,-4(6)
	lfs	1,-4(6)
	blr
1:	lwz	3,-8(6)
	lwz	4,-4(6)
	lfd	1,-8(6)
	blr

/* The caller (r30 = its frame) must not go on: to its code that leaves. pc
   and stackPointer of the frame are set */
	function JitUnwind
	lwz	12,0(RFRAME)
	lwz	12,JIT_METHOD_CODE(12)
	addi	12,12,JIT_LEAVE
	mtctr	12
	bctr

/* The VM makes the call */
	function JitSlowStub
	lwz	12,JIT_FRAME_STACK(RFRAME)
	mflr	0
	stwu	1,-16(1)
	stw	0,20(1)
	subf	0,12,11
	srawi	0,0,2
	stw	0,JIT_FRAME_STACKPTR(RFRAME)
	lwz	3,JIT_THREAD_ENV(RTHREAD)
	mr	4,RFRAME
	lwz	5,JIT_FRAME_PC(RFRAME)
	addi	5,5,-3
	bl	JitInvoke
	b	JitDone

	function JitCallVirtual
	cmpwi	3,0
	beq	JitSlowStub
	lwz	5,0(3)
	lwz	5,0(5)				/* its class */
	lwz	6,JIT_REF_CACHECLASS(4)
	cmplw	5,6
	bne	2f
	lwz	4,JIT_REF_CACHEMETHOD(4)
1:	lwz	12,JIT_METHOD_DIRECT(4)
	cmpwi	12,0
	beq	JitSlowStub
	mtctr	12
	bctr
/* Another class than the first one: jitMethodCache, see JitCacheSlot() */
2:	slwi	6,4,1
	srwi	7,5,2
	xor	6,6,7
	andi.	6,6,JIT_CACHE_MASK
	address	7,jitMethodCache
	lwzx	6,7,6
3:	cmpwi	6,0
	beq	JitSlowStub
	lwz	0,0(6)
	cmplw	0,5
	bne	4f
	lwz	0,4(6)
	cmplw	0,4
	bne	4f
	lwz	4,8(6)
	b	1b
4:	lwz	6,12(6)
	b	3b

	function JitCallSpecial
	cmpwi	3,0
	beq	JitSlowStub
	lwz	4,JIT_REF_SPECIAL(4)
	b	5f
	function JitCallStatic
	lwz	4,JIT_REF_REFERENCE(4)
5:	cmpwi	4,0
	beq	JitSlowStub
	lwz	12,JIT_METHOD_DIRECT(4)
	cmpwi	12,0
	beq	JitSlowStub
	mtctr	12
	bctr

/* Direct entries of native methods. JitNative() makes a frame and calls the
   C function */
	function JitNativeStub
	mflr	0
	stwu	1,-48(1)
	stw	0,52(1)
	stw	11,8(1)
	mr	5,4
	lwz	3,JIT_THREAD_ENV(RTHREAD)
	mr	4,RTHREAD
	mr	6,11
	addi	7,1,16
	bl	JitNative
	lwz	0,52(1)
	lwz	11,8(1)
	mtlr	0
	cmpwi	3,0
	lwz	3,16(1)
	lwz	4,20(1)
	lfd	1,24(1)
	addi	1,1,48
	beqlr
	bgt	JitSlowStub			/* no room */
	b	JitUnwind

/* System.arraycopy() */
	function JitCopyStub
	mflr	0
	stwu	1,-16(1)
	stw	0,20(1)
	stw	11,8(1)
	addi	3,11,-20
	bl	JitArrayCopy
	lwz	0,20(1)
	lwz	11,8(1)
	mtlr	0
	addi	1,1,16
	cmpwi	3,0
	beq	JitSlowStub
	blr

/* VMThread.currentThread(), VMSystem.identityHashCode() */
	function JitThreadStub
	lwz	3,JIT_THREAD_JAVA(RTHREAD)
	blr
	function JitHashStub
	lwz	3,-4(11)
	blr

/* A byte code done by JitSlowOp(): r5 = pc, r6 = depth of the operand stack */
	function JitOpStub
	mflr	0
	stwu	1,-16(1)
	stw	0,20(1)
	stw	6,JIT_FRAME_STACKPTR(RFRAME)
	lwz	3,JIT_THREAD_ENV(RTHREAD)
	mr	4,RFRAME
	bl	JitSlowOp
	lwz	0,20(1)
	addi	1,1,16
	mtlr	0
	cmpwi	3,0
	beqlr
	b	JitUnwind

/* The same with the result, one slot, in r3 */
JitOpResult:
	mflr	0
	stwu	1,-16(1)
	stw	0,20(1)
	bl	1f
	lwz	0,20(1)
	addi	1,1,16
	mtlr	0
	lwz	5,JIT_FRAME_STACKPTR(RFRAME)
	lwz	6,JIT_FRAME_STACK(RFRAME)
	slwi	5,5,2
	add	6,6,5
	lwz	3,-4(6)
	blr
/* (JitUnwind needs the stack of the method) */
1:	mflr	0
	stwu	1,-16(1)
	stw	0,20(1)
	stw	6,JIT_FRAME_STACKPTR(RFRAME)
	lwz	3,JIT_THREAD_ENV(RTHREAD)
	mr	4,RFRAME
	bl	JitSlowOp
	lwz	0,20(1)
	addi	1,1,16
	mtlr	0
	cmpwi	3,0
	beqlr
	addi	1,1,16
	b	JitUnwind

/* new, newarray, anewarray: r4 = the class entry or type code, r5 = pc, r6 =
   depth. The function returns NULL if JitSlowOp() has to do it */
	.macro	newstub name, function
	function \name
	mflr	0
	stwu	1,-16(1)
	stw	0,20(1)
	stw	5,8(1)
	stw	6,12(1)
	lwz	12,JIT_FRAME_STACK(RFRAME)
	slwi	6,6,2
	add	12,12,6
	lwz	3,JIT_THREAD_ENV(RTHREAD)
	lwz	5,-4(12)			/* the length of an array */
	bl	\function
	lwz	0,20(1)
	lwz	5,8(1)
	lwz	6,12(1)
	addi	1,1,16
	mtlr	0
	cmpwi	3,0
	bnelr
	b	JitOpResult
	.endm
	newstub	JitNewStub, JitNew
	newstub	JitNewArrayStub, JitNewArray
	newstub	JitAnewArrayStub, JitAnewArray

/* checkcast, instanceof: r3 = the object, r4 = the class entry */
	function JitCastStub
	cmpwi	3,0
	beqlr
	lwz	7,0(3)
	lwz	7,0(7)
	lwz	0,JIT_CLASS_PASS(4)
	cmplw	7,0
	beqlr
	b	JitOpStub
	function JitInstanceStub
	cmpwi	3,0
	beqlr
	lwz	7,0(3)
	lwz	7,0(7)
	lwz	0,JIT_CLASS_PASS(4)
	cmplw	7,0
	li	3,1
	beqlr
	lwz	0,JIT_CLASS_FAIL(4)
	cmplw	7,0
	li	3,0
	beqlr
	b	JitOpResult

/* aastore: r11 = the class of the array, r12 = the handle of the element's
   class. cr0 is "equal" if the interpreter has to do it. Keeps r3-r10 and
   f0-f13 */
	function JitStoreStub
	lwz	0,JIT_ARRAY_MORE(11)
	cmplw	0,12
	beq	1f
	lwz	0,JIT_ARRAY_MORE+4(11)
	cmplw	0,12
	beq	1f
	lwz	0,JIT_ARRAY_MORE+8(11)
	cmplw	0,12
	bne	2f
1:	cmpwi	1,0				/* not equal */
	blr
2:	mflr	0
	stwu	1,-160(1)
	stw	0,164(1)
	stw	3,8(1)
	stw	4,12(1)
	stw	5,16(1)
	stw	6,20(1)
	stw	7,24(1)
	stw	8,28(1)
	stw	9,32(1)
	stw	10,36(1)
	.irp	n,0,1,2,3,4,5,6,7,8,9,10,11,12,13
	stfd	\n,(40+8*\n)(1)
	.endr
	lwz	3,JIT_THREAD_ENV(RTHREAD)
	mr	4,11
	mr	5,12
	bl	JitStoreCheck
	cmpwi	3,0
	.irp	n,0,1,2,3,4,5,6,7,8,9,10,11,12,13
	lfd	\n,(40+8*\n)(1)
	.endr
	lwz	0,164(1)
	lwz	3,8(1)
	lwz	4,12(1)
	lwz	5,16(1)
	lwz	6,20(1)
	lwz	7,24(1)
	lwz	8,28(1)
	lwz	9,32(1)
	lwz	10,36(1)
	mtlr	0
	addi	1,1,160
	blr

/*
 * Locks: what ObjectLock() and ObjectUnlock() do (src/monitor.c), as long as
 * no other thread wants the lock. The lock word changes with lwarx and
 * stwcx., the functions do it under Forbid(); on one processor that fits
 * together.
 */
	function JitLockStub			/* r3 = the handle */
	addi	11,3,JIT_HANDLE_LOCK
1:	lwarx	0,0,11
	cmpwi	0,0
	bne	2f
	lwz	12,JIT_THREAD_LOCK(RTHREAD)
	cmpwi	12,0
	beq	3f				/* a thread without a number */
	stwcx.	12,0,11
	bne-	1b
	blr
2:	andi.	12,0,1
	beq	3f				/* a semaphore */
	lwz	12,JIT_THREAD_LOCK(RTHREAD)
	xor	12,12,0
	srwi.	12,12,16
	bne	3f
	clrlwi	12,0,16
	cmplwi	12,0xFFFD
	bgt	3f
	addic	0,0,2				/* once more */
	stwcx.	0,0,11
	bne-	1b
	blr
3:	mflr	0
	stwu	1,-16(1)
	stw	0,20(1)
	mr	4,3
	lwz	3,JIT_THREAD_ENV(RTHREAD)
	bl	ObjectLock
	lwz	0,20(1)
	addi	1,1,16
	mtlr	0
	blr

/* r12 = the handle. Keeps r3, r4 and f1; cr0 is "equal" if the thread had
   the lock */
	function JitUnlockStub
	addi	11,12,JIT_HANDLE_LOCK
	lwz	5,JIT_THREAD_LOCK(RTHREAD)
	cmpwi	5,0
	beq	3f
1:	lwarx	0,0,11
	cmplw	0,5
	bne	2f
	li	6,0
	stwcx.	6,0,11
	bne-	1b
	blr					/* (stwcx. has set "equal") */
2:	andi.	6,0,1
	beq	3f
	xor	6,0,5
	srwi.	6,6,16
	bne	3f
	addic	0,0,-2
	stwcx.	0,0,11
	bne-	1b
	blr
3:	mflr	0
	stwu	1,-32(1)
	stw	0,36(1)
	stw	3,8(1)
	stw	4,12(1)
	stfd	1,16(1)
	mr	4,12
	lwz	3,JIT_THREAD_ENV(RTHREAD)
	bl	ObjectUnlock
	cmpwi	3,0
	lwz	0,36(1)
	lwz	3,8(1)
	lwz	4,12(1)
	lfd	1,16(1)
	mtlr	0
	addi	1,1,32
	blr

/* r3 = the object, r5 = pc, r6 = depth of the operand stack */
	function JitEnterMonitor
	cmpwi	3,0
	beq	JitOpStub
	b	JitLockStub
	function JitExitMonitor
	cmpwi	3,0
	beq	JitOpStub
	mflr	0
	stwu	1,-16(1)
	stw	0,20(1)
	stw	5,8(1)
	stw	6,12(1)
	mr	12,3
	bl	JitUnlockStub
	lwz	0,20(1)
	lwz	5,8(1)
	lwz	6,12(1)
	mtlr	0
	addi	1,1,16
	beqlr
	b	JitOpStub			/* not locked: an exception */

/* void JitNewCode(void *start, unsigned long size): makes new code visible to
   the processor (a cache line has 32 bytes or more, with a few exceptions
   16) */
	function JitNewCode
	add	4,3,4
	clrrwi	3,3,4
	mr	5,3
1:	dcbst	0,5
	addi	5,5,16
	cmplw	5,4
	blt	1b
	sync
	mr	5,3
2:	icbi	0,5
	addi	5,5,16
	cmplw	5,4
	blt	2b
	sync
	isync
	blr
