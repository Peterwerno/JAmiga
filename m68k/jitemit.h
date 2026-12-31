/*
 * File:    m68k/jitemit.h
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
 * 68k code generator of the JIT compiler. This file has no Amiga
 * dependencies, so the generator can also be built and tested on the
 * build host (see ci/jit-test.py).
 *
 * Generated code works directly on the interpreter's frame:
 *   A2 = frame->locals, A3 = next free slot of frame->stack, A4 = frame,
 *   A5 = env, A6 = the thread (struct VMThread).
 * Inside a basic block operands are kept in D0-D7 instead of on the operand
 * stack, doubles in FP0-FP7 if there is an FPU, and A0/A1 hold object addresses. At every label, call and exit the
 * operand stack in memory is complete again.
 *
 * The code is called with jsr. It returns in D0:
 *   0, 1, 2  the method returned; the result (0, 1 or 2 slots) is in D1, or
 *            D1 (high) and D2 (low)
 *   -1       the interpreter has to continue at frame->pc; frame->pc and
 *            frame->stackPointer are set
 * D0-D7, A0, A1 and FP0-FP7 are not preserved, A2-A4 only on a return through the
 * call stubs.
 *
 * Fixed pieces of code ("stubs") live in the VM (jit68k.c), the generated
 * code gets their addresses in struct JitTarget.
 */

#ifndef JAMIGA_JITEMIT_H
#define JAMIGA_JITEMIT_H

/* Entry table: one unsigned short per byte code pc, the offset of the native
   code for that pc in the code block. JIT_NOENTER marks pcs where entering
   the native code does not pay off (it would exit again at once).
   JIT_NOENTRY: the interpreter cannot enter there (operands in registers). */
#define JIT_NOENTRY 0xFFFF
#define JIT_NOENTER 0x8000
#define JIT_OFFSET(e) ((e) & 0x7FFF)

/* Largest code block (16 bit branches, 15 bit entry offsets) */
#define JIT_MAXCODE 0x7FF0

/* Offsets used by the generated code and the stubs. jit68k.c checks them
   at compile time and pastes them into its assembler source, so plain
   decimal numbers only. */
#define JIT_FRAME_PREV       4   /* struct MethodFrame */
#define JIT_FRAME_HANDLE     8
#define JIT_FRAME_PC        16
#define JIT_FRAME_STACKPTR  28
#define JIT_FRAME_LOCALS    32
#define JIT_FRAME_STACK     36
#define JIT_FRAME_SIZE      48
#define JIT_THREAD_FRAME    16   /* struct VMThread: currentFrame */
#define JIT_THREAD_JAVA     0    /* javaThread */
#define JIT_THREAD_LIMIT    20   /* frameLimit */

/* A resolved field (getfield/putfield/getstatic/putstatic) */
struct JitField {
	int type;                 /* first char of the descriptor: Z B C S I F L [ J D */
	unsigned long addr;       /* static: address of the value (a jvalue),
	                             instance: offset in the object */
};

/* A method call */
struct JitCall {
	unsigned long ref;        /* passed to the call stub in A1 (constant pool entry) */
	int args;                 /* slots of the arguments, without the object */
	int result;               /* slots of the result: 0, 1, 2 */
	int intrinsic;            /* a method that native code does itself, or 0 */
};
#define JIT_SQRT 1                /* Math.sqrt() */

/* A method that can be inlined, see resolveInline */
struct JitInline {
	const unsigned char *code;
	int codeLength;
	int maxLocals;
	int args;                 /* slots of the arguments, with the object */
	int result;               /* slots of the result: 0, 1, 2 */
	unsigned long guard;      /* only for objects of this class (what the first long of the
	                             object must be), 0 = for every object */
	void *ctx;                /* for resolveField, ... in its byte code */
	unsigned char *never;     /* counts the failed attempts. JIT_INLINE_NEVER: do not try again */
};
#define JIT_INLINE_NEVER 2

/* Longs behind the operand stack of every frame, for inlined methods */
#define JIT_INLINE_SLOTS 16

struct JitTarget {
	int cpu020;               /* nonzero: 68020+ instructions allowed */
	int mul64;                /* nonzero: MULU.L with 64 bit result allowed (not on a 68060) */
	int fpu;                  /* nonzero: 68881, 68882 or the FPU of a 68040, 68060 */
	unsigned long idivHelper; /* 68000: long f(long a, long b) = a / b */
	unsigned long iremHelper; /* 68000: long f(long a, long b) = a % b */

	/* Object layout. A reference is a handle: a pointer to a pointer to
	   the object (struct JavaHeapEntry, address first). Objects never move. */
	int arrayLengthOffset;    /* offsetof(struct ArrayObjectInfo, arrayLength) */
	int arrayDataOffset;      /* offset of the first element */

	/* Constant pool access, may be NULL. Return 0 when the entry is not
	   (yet) resolved. */
	int (*resolveField)(void *ctx, int cpIndex, int isStatic, struct JitField *field);
	/* ldc, ldc2_w: returns the number of slots (1 or 2), high part first */
	int (*resolveConst)(void *ctx, int cpIndex, unsigned long *value);
	int (*resolveCall)(void *ctx, int cpIndex, struct JitCall *call);
	void *ctx;

	/* Stubs. D0.W = pc of the byte code for all of them. */
	unsigned long exitStub;   /* jumped to: leave to the interpreter at pc, operand stack in memory */
	unsigned long opStub;     /* called: a byte code that needs the VM (see IsHelperOp
	                             in jitemit.c), operands and result on the operand
	                             stack in memory; 0 = leave them to the interpreter */
	/* Called for invokevirtual, invokespecial, invokestatic, invokeinterface
	   with A1 = JitCall.ref, D1 = the object (not for invokestatic),
	   arguments on the operand stack; the result comes back in D1/D2.
	   callStub[0] = 0: leave calls to the interpreter. */
	unsigned long callStub[4];

	/* The method, for its direct entry (see below) */
	unsigned long method;     /* struct MethodInfo *, 0 = no direct entry */
	unsigned long noRoomStub; /* jumped to when the frame does not fit into the frame area */
	int argSlots;             /* parameters, with the object */
	int maxLocals;
	int maxStack;
	int isInstance;           /* local 0 is "this" */

	/* checkcast, instanceof: called like opStub, with A1 = resolveClass().
	   0 or no entry: opStub. */
	unsigned long castStub[2];
	unsigned long (*resolveClass)(void *ctx, int cpIndex);

	/* Synchronized methods: the direct entry calls syncStub once the frame
	   is there, with A0 = the handle of the object to lock (static methods:
	   syncClass, otherwise local 0). The method starts behind that call. */
	unsigned long syncStub;   /* 0 = not synchronized */
	unsigned long syncClass;  /* static methods: handle of the class, else 0 */

	/* monitorenter, monitorexit: called like opStub, 0 = opStub */
	unsigned long monitorStub[2];

	/* new, newarray, anewarray: called like opStub. A1 = resolveClass(),
	   newarray: the type code. 0 or no entry: opStub. */
	unsigned long newStub[3];

	/* Float and double operations, for each byte code from JIT_MATH_FIRST to
	   JIT_MATH_LAST, 0 = none: called with the operands on the operand
	   stack, which they take off; the result comes back in D1/D2. With an
	   FPU only a few of them are needed. */
#define JIT_MATH_FIRST 0x62
#define JIT_MATH_LAST  0x98
	unsigned long mathStub[JIT_MATH_LAST - JIT_MATH_FIRST + 1];
	unsigned long sqrtStub;

	/* 0, or for an FPU of an emulator that takes Infinity == Infinity for a
	   comparison with NaN: called when one gave "unordered", with the
	   operands on the stack as doubles; takes them and corrects the FPSR */
	unsigned long fpCompareStub;

	/* The method an invoke (op) calls: 1 = in is set, 0 = not to be inlined,
	   -1 = this call was never made so far. May be NULL. */
	int (*resolveInline)(void *ctx, int op, int cpIndex, struct JitInline *in);

	/* aastore, the class of the element. storeStub: called with the address
	   of the array's class and the handle of the object's class on the
	   stack; sets Z if the interpreter has to do the byte code, changes no
	   register. 0 = no check. The offsets are in the class of the array:
	   storeAny is not 0 if any object may be stored (Object[]), storePass
	   is the class of the last object that passed the check. */
	unsigned long storeStub;
	int storeAnyOffset;
	int storePassOffset;

	/* 0, or the address of a long: every branch backwards looks at it and
	   leaves to the interpreter if it is not 0. For systems that translate
	   68k code themselves, where the code of a running loop must not be
	   changed (struct JitLoop); there are no JitLoops then. */
	unsigned long pollFlag;
};

/* A branch backwards: every loop has one. The word at pos in the code (a
   displacement or, in the jump table of a switch, an offset) goes to an exit
   to the interpreter instead when it is replaced by other. */
struct JitLoop {
	unsigned short pos;
	unsigned short other;
};

struct JitStats {
	int nativeOps;            /* byte codes translated to native code */
	int exitOps;              /* byte codes that leave the native code */
	int directEntry;          /* offset of the direct entry or -1: called by the
	                             call stubs with the caller's registers and D0 = pc of
	                             the call; creates the method's frame. Its locals start
	                             with the arguments on the caller's operand stack. */
	int returnPc;             /* pc of a return byte code or -1 */
	int loopCount;            /* the branches backwards, in the scratch memory */
	struct JitLoop *loops;
};

/* Upper bound of the code size for a method with codeLength bytes of byte code */
int JitCodeEstimate(int codeLength);

/* Size of the scratch memory JitEmit needs (long aligned) */
int JitScratchSize(int codeLength);

/*
 * Translate a method. out holds outMax bytes (JitCodeEstimate(codeLength)),
 * entry must hold codeLength entries, scratch JitScratchSize(codeLength)
 * bytes. Returns the code size or -1 if the method cannot be translated.
 */
int JitEmit(const unsigned char *code, int codeLength, const struct JitTarget *target,
            unsigned char *out, int outMax, unsigned short *entry, void *scratch,
            struct JitStats *stats);

#endif
