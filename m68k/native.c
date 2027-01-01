/*
 * File:    m68k/native.c
 * Project: JAmiga
 *
 * Copyright (C) 2027 Peter Werno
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
 * What the version for OpenJDK 17 on the 68k needs besides the VM
 */

#include "java-lang/jdouble.h"
#include <exec/types.h>
#include <exec/memory.h>
#include <utility/hooks.h>
#include <proto/exec.h>

#undef malloc
#undef calloc
#undef realloc
#undef free
#undef strdup

/* The headers have functions that ask for it; every thread has its own */
struct Library *SocketBase = NULL;

/* --- memory --- */

/* The size is in front of the block, for realloc() */
#define BLOCK_HEAD	16

void *JaMalloc(size_t size) {
	char *block = size < 0x7fffff00 ? AllocVec(size + BLOCK_HEAD, MEMF_ANY) : NULL;

	if(!block) return NULL;
	*(size_t *)block = size;
	return block + BLOCK_HEAD;
}

void *JaCalloc(size_t count, size_t size) {
	void *memory = size && count > 0x7fffff00 / size ? NULL : JaMalloc(count * size);

	return memory ? memset(memory, 0, count * size) : NULL;
}

void JaFree(void *memory) {
	if(memory) FreeVec((char *)memory - BLOCK_HEAD);
}

void *JaRealloc(void *old, size_t size) {
	void *memory;
	size_t before;

	if(!old) return JaMalloc(size);
	memory = JaMalloc(size);
	if(!memory) return NULL;
	before = *(size_t *)((char *)old - BLOCK_HEAD);
	memcpy(memory, old, before < size ? before : size);
	JaFree(old);
	return memory;
}

char *JaStrdup(const char *text) {
	char *copy = JaMalloc(strlen(text) + 1);

	return copy ? strcpy(copy, text) : NULL;
}

/* --- hooks --- */

/* The system passes the hook in A0, the object in A2 and the message in A1 */
__asm__(
	"	.text\n"
	"	.even\n"
	"_JaCallHook:\n"
	"	move.l	a1,-(sp)\n"
	"	move.l	a2,-(sp)\n"
	"	move.l	a0,-(sp)\n"
	"	move.l	12(a0),a0\n"
	"	jsr	(a0)\n"
	"	lea	12(sp),sp\n"
	"	rts\n"
);
ULONG JaCallHook(void);

void JaInitHook(struct Hook *hook, void *function) {
	hook->h_Entry = (void *)JaCallHook;
	hook->h_SubEntry = function;
}

/*
 * Rounding, instead of the functions of the C library: they call
 * mathieeedoubbas.library, and ceil() of the one in AROS cuts off
 */

union DoubleBits {
	double value;
	unsigned int bits[2];
};

double floor(double x) {
	union DoubleBits d;

	d.value = x;
	jd_floor(&d.bits[0], &d.bits[1]);
	return d.value;
}

double ceil(double x) {
	union DoubleBits d;

	d.value = x;
	jd_ceil(&d.bits[0], &d.bits[1]);
	return d.value;
}

#ifdef __HAVE_68881__
/* The start code of the C library calls this. Its own one knows only the
 * 68881 and 68882, and ends with an alert; see CheckSystem() in main.c */
void __fpucheck(void) { }
#endif
