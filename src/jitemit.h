/*
 * File:    src/jitemit.h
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
 *   A2 = frame->locals, A3 = next free slot of frame->stack, A4 = frame.
 * Byte codes that are not translated end the native code: the code stores
 * the byte code pc and stack pointer in the frame and returns, and the
 * interpreter carries on with that byte code.
 *
 * Code block layout:
 *   offset 0:   long jitEnter(void *code, unsigned long *locals,
 *                             unsigned long *stackTop, struct MethodFrame *frame,
 *                             void *env)
 *               saves registers, jumps to code; returns the pc to continue at
 *   afterwards: shared exit, then the translated byte codes
 */

#ifndef JAMIGA_JITEMIT_H
#define JAMIGA_JITEMIT_H

/* Entry table: one unsigned short per byte code pc, the offset of the native
   code for that pc in the code block. JIT_NOENTER marks pcs where entering
   the native code does not pay off (it would exit again at once); the offset
   is still valid for branches then. JIT_NOENTRY: no native code at that pc. */
#define JIT_NOENTRY 0xFFFF
#define JIT_NOENTER 0x8000
#define JIT_OFFSET(e) ((e) & 0x7FFF)

/* Largest code block (16 bit branches, 15 bit entry offsets) */
#define JIT_MAXCODE 0x7FF0

/* Frame offsets used by the generated code (struct MethodFrame on 68k) */
#define JIT_FRAME_PC        16
#define JIT_FRAME_STACKPTR  28
#define JIT_FRAME_STACK     36

/* A resolved field (getfield/putfield/getstatic/putstatic) */
struct JitField {
	int type;                 /* first char of the descriptor: Z B C S I F L [ J D */
	unsigned long addr;       /* static: address of the value (a jvalue),
	                             instance: offset in the instance variables */
};

struct JitTarget {
	int cpu020;               /* nonzero: 68020+ (MULS.L/DIVS.L) allowed */
	unsigned long idivHelper; /* 68000: long f(long a, long b) = a / b */
	unsigned long iremHelper; /* 68000: long f(long a, long b) = a % b */

	/* Object layout. A reference is a handle: a pointer to a pointer to
	   the object (struct JavaHeapEntry, address first). */
	int ivarStartOffset;      /* offsetof(struct ObjectInfo, instanceVarStart) */
	int arrayLengthOffset;    /* offsetof(struct ArrayObjectInfo, arrayLength) */
	int arrayStartOffset;     /* offsetof(struct ArrayObjectInfo, arrayStartOffset) */

	/* Constant pool access, may be NULL. Return 0 when the entry is not
	   (yet) resolved; the byte code then leaves the native code. */
	int (*resolveField)(void *ctx, int cpIndex, int isStatic, struct JitField *field);
	int (*resolveConst)(void *ctx, int cpIndex, unsigned long *value);  /* ldc int/float */
	void *ctx;

	/* Method calls (invokevirtual/special/static/interface), 0 = leave them
	   to the interpreter. Called as long f(void *env, frame, long pc) with
	   frame->stackPointer up to date. It returns 0 when the call is done
	   (the code reloads A3 from frame->stackPointer and goes on) or nonzero
	   when the interpreter has to continue at frame->pc (exception, or the
	   helper did not make the call). env is the fifth argument of jitEnter,
	   kept in A5. */
	unsigned long invokeHelper;

	/* Other byte codes that need the VM (see IsHelperOp in jitemit.c),
	   0 = leave them to the interpreter. Same calling convention as
	   invokeHelper; the helper also sets frame->pc behind the byte code. */
	unsigned long opHelper;
};

struct JitStats {
	int nativeOps;            /* byte codes translated to native code */
	int exitOps;              /* byte codes that leave the native code */
};

/* Upper bound of the code size for a method with codeLength bytes of byte code */
int JitCodeEstimate(int codeLength);

/* Size of the scratch memory JitEmit needs (long aligned) */
int JitScratchSize(int codeLength);

/*
 * Translate a method. out holds outMax bytes (JitCodeEstimate(codeLength) is
 * always enough), entry must hold codeLength entries, scratch
 * JitScratchSize(codeLength) bytes. Returns the code size or -1 if the
 * method cannot be translated.
 */
int JitEmit(const unsigned char *code, int codeLength, const struct JitTarget *target,
            unsigned char *out, int outMax, unsigned short *entry, void *scratch,
            struct JitStats *stats);

#endif
