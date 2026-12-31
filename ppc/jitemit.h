/*
 * File:    ppc/jitemit.h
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
 * PowerPC code generator of the JIT compiler.
 *
 * Generated code works on the interpreter's frame, as the 68k version does,
 * but the local variables that a method uses most live in registers from
 * the beginning to the end of the method. Their places in the frame are only
 * up to date when the native code has stopped.
 *
 * Every method has two versions:
 *
 * - The usual one has a frame (struct MethodFrame) and a frame on the C
 *   stack, so that it can call anything:
 *     r31 = the thread (struct VMThread), r30 = the frame,
 *     r29 = frame->locals, r28 = frame->stack,
 *     r14-r27, f14-f31 = local variables, r3-r10, f1-f13 = operands,
 *     r0, r11, r12, f0 = scratch
 *   The interpreter can enter it at every byte code whose operands are in
 *   memory.
 * - A short method that calls nothing also gets a version without any frame,
 *   for calls from native code. Its local variables are in r7-r10 and
 *   f8-f13, or stay where the caller put them; r11 = the end of the
 *   arguments, r30 = the frame of the caller. Only when it has to go on in
 *   the interpreter (exceptions), a frame is made.
 *
 * Calls in native code: r11 = the end of the arguments on the operand stack
 * of the caller, whose frame is in r30 and has its pc behind the call. The
 * result comes back in r3, r3/r4 or f1; LR leads directly behind the call.
 * When the caller must not go on there (exceptions), JitUnwind (jitstub.S)
 * jumps to its "leave" code instead, which is at JIT_LEAVE in every code
 * block.
 *
 * Start of a code block: a branch to the code that sets pc (r12) and
 * stackPointer (r0) of the frame and leaves, one to the code that only
 * leaves, and one to the code that enters for JitEnterStub.
 */

#ifndef JAMIGA_JITEMIT_H
#define JAMIGA_JITEMIT_H

#include "jitcode.h"

#define JIT_LEAVE 4
#define JIT_ENTER 8

/* More offsets, for the stubs (jitppc.c checks them) */
#define JIT_FRAME_FLAGS     12   /* struct MethodFrame */
#define JIT_FRAME_LOCALSIZE 20
#define JIT_FRAME_STACKSIZE 24
#define JIT_FRAME_CALLER    40
#define JIT_FRAME_END       44
#define JIT_THREAD_ENV       4   /* struct VMThread */
#define JIT_THREAD_STACK    40
#define JIT_THREAD_LOCK     44
#define JIT_REF_REFERENCE    4   /* struct ConstPoolRefContent */
#define JIT_REF_CACHECLASS   8
#define JIT_REF_CACHEMETHOD 12
#define JIT_REF_SPECIAL     16
#define JIT_CLASS_PASS      12   /* struct ConstPoolClassContent */
#define JIT_CLASS_FAIL      16
#define JIT_METHOD_DIRECT   44   /* struct MethodInfo */
#define JIT_METHOD_CODE     48
#define JIT_HANDLE_LOCK     12   /* struct JavaHeapEntry */
#ifdef JAMIGA_JDK17
#define JIT_ARRAY_MORE     156   /* struct ClassInfo: storeMore */
#else
#define JIT_ARRAY_MORE     120
#endif

#ifndef __ASSEMBLER__

/* Entry table: one unsigned short per byte code pc, the offset of the native
   code for that pc in longs. JIT_NOENTER marks pcs where entering does not
   pay off, JIT_NOENTRY those where it is not possible. */
#define JIT_NOENTRY 0xFFFF
#define JIT_NOENTER 0x8000
#define JIT_OFFSET(e) (((e) & 0x7FFF) * 4)

/* Largest code block, in longs */
#define JIT_MAXCODE 0x7FF0

/* Room behind frameLimit for the versions without a frame, in bytes */
#define JIT_LEAF_ROOM 512

/* The method that a call runs, as far as it is known now */
struct JitDirect {
	unsigned long method;     /* struct MethodInfo * */
	unsigned long code;       /* its direct entry, 0 = not translated yet */
	unsigned long guard;      /* only for objects of this class, 0 = for every object */
	int synchronized;
	const unsigned char *byteCode;    /* NULL: native */
	int codeLength;
	void *ctx;                /* for resolveField in its byte code */
};

struct JitTarget {
	unsigned long base;       /* where the code will be */

	/* Object layout. A reference is a handle: a pointer to a pointer to
	   the object (struct JavaHeapEntry, address first). Objects never move. */
	int arrayLengthOffset;
	int arrayDataOffset;
	int storeAnyOffset;       /* struct ClassInfo of an array, see the 68k version */
	int storePassOffset;

	/* Constant pool access. Return 0 when the entry is not resolved yet */
	int (*resolveField)(void *ctx, int cpIndex, int isStatic, struct JitField *field);
	int (*fieldType)(void *ctx, int cpIndex);     /* first char of the descriptor or 0 */
	int (*resolveConst)(void *ctx, int cpIndex, unsigned long *value);
	int (*resolveCall)(void *ctx, int cpIndex, struct JitCall *call);
	int (*resolveDirect)(void *ctx, int op, int cpIndex, struct JitDirect *d);
	unsigned long (*resolveClass)(void *ctx, int cpIndex);
	/* The start of the nth exception handler, -1 = no more */
	int (*handler)(void *ctx, int n);
	void *ctx;

	/* The method */
	unsigned long method;     /* struct MethodInfo * */
	int direct;               /* 0: no version for calls from native code */
	int argSlots;             /* parameters, with the object */
	int maxLocals;
	int maxStack;
	int isInstance;           /* local 0 is "this" */
	int isSync;
	unsigned long syncClass;  /* static synchronized methods: handle of the class */

	/* Stubs, see jitstub.S */
	unsigned long leaveStub, slowStub;
	unsigned long callStub[4];        /* virtual, special, static, interface; 0: no calls */
	unsigned long opStub;             /* 0: the interpreter does what needs the VM */
	unsigned long castStub, instanceStub;
	unsigned long newStub[3];
	unsigned long monitorStub[2];
	unsigned long lockStub, unlockStub;
	unsigned long storeStub;
	unsigned long sqrt;               /* double f(double) */

	unsigned long pollFlag;   /* address of a long: every branch backwards looks at it
	                             and goes on in the interpreter if it is not 0 */
};

struct JitStats {
	int nativeOps;            /* byte codes translated to native code */
	int exitOps;              /* byte codes that leave the native code */
	int directEntry;          /* offset of the entry for calls or -1 */
	int leaf;                 /* it needs no frame */
	int returnPc;             /* pc of a return byte code or -1 */
};

/* Upper bound of the code size in bytes */
int JitCodeEstimate(int codeLength);

/* Size of the scratch memory JitEmit needs (long aligned) */
int JitScratchSize(int codeLength, int maxLocals, int maxStack);

/*
 * Translate a method. entry must hold codeLength entries. Returns the code
 * size in bytes, or -1 if the method cannot be translated.
 */
int JitEmit(const unsigned char *code, int codeLength, const struct JitTarget *target,
            unsigned long *out, int outMax, unsigned short *entry, void *scratch,
            struct JitStats *stats);

#endif

#endif
