/*
 * File:    src/jitcode.h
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
 * What the code generators of the JIT compiler (m68k/jitemit.c,
 * ppc/jitemit.c) and the VM have in common. No Amiga dependencies.
 */

#ifndef JAMIGA_JITCODE_H
#define JAMIGA_JITCODE_H

/* Offsets used by the generated code and the stubs. jitvm.c checks them
   at compile time. The assembler sources use them too, so plain decimal
   numbers only. */
#define JIT_FRAME_PREV       4   /* struct MethodFrame */
#define JIT_FRAME_HANDLE     8
#define JIT_FRAME_PC        16
#define JIT_FRAME_STACKPTR  28
#define JIT_FRAME_LOCALS    32
#define JIT_FRAME_STACK     36
#define JIT_FRAME_SIZE      48
#define JIT_THREAD_FRAME    16   /* struct VMThread: currentFrame */
#define JIT_THREAD_JAVA     0    /* javaThread */
#define JIT_THREAD_ENV      4    /* env */
#define JIT_THREAD_LIMIT    20   /* frameLimit */


#ifndef __ASSEMBLER__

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
	int type;                 /* first char of its descriptor */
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
#ifdef __mc68000__
#define JIT_INLINE_SLOTS 16
#else
#define JIT_INLINE_SLOTS 0
#endif

#endif

#endif
