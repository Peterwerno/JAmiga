/*
 * File:    src/blocks.h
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
 * malloc() and the like of the VM, for ppc/native.c and m68k/native.c (which
 * include this once). The C library's own have no lock, but JAmiga's threads
 * are processes. Whatever is still there when the VM ends is given back to
 * the system then: exec does not do it, and NetBeans left 6 MB and more
 * behind each time.
 */

#undef malloc
#undef calloc
#undef realloc
#undef free
#undef strdup

/* In front of each block; the size is for realloc() */
struct Block {
	struct Block *next, *before;
	size_t size, unused;
};
static struct Block *blocks = NULL;
static int blocksEnded = 0;

void *JaMalloc(size_t size) {
	struct Block *b = size < 0x7fffff00 ? AllocVec(size + sizeof(struct Block), MEMF_ANY) : NULL;

	if(!b) return NULL;
	b->size = size;
	b->before = NULL;
	Forbid();
	b->next = blocks;
	if(blocks) blocks->before = b;
	blocks = b;
	Permit();
	return b + 1;
}

void *JaCalloc(size_t count, size_t size) {
	void *memory = size && count > 0x7fffff00 / size ? NULL : JaMalloc(count * size);

	return memory ? memset(memory, 0, count * size) : NULL;
}

void JaFree(void *memory) {
	struct Block *b = (struct Block *)memory - 1;

	if(!memory || blocksEnded) return;
	Forbid();
	if(b->before) b->before->next = b->next;
	else blocks = b->next;
	if(b->next) b->next->before = b->before;
	Permit();
	FreeVec(b);
}

void *JaRealloc(void *old, size_t size) {
	void *memory;
	size_t before;

	if(!old) return JaMalloc(size);
	memory = JaMalloc(size);
	if(!memory) return NULL;
	before = ((struct Block *)old - 1)->size;
	memcpy(memory, old, before < size ? before : size);
	JaFree(old);
	return memory;
}

char *JaStrdup(const char *text) {
	char *copy = JaMalloc(strlen(text) + 1);

	return copy ? strcpy(copy, text) : NULL;
}

/* The last call, when no other thread of the VM runs any more */
void JaFreeBlocks(void) {
	struct Block *b;

	blocksEnded = 1;
	while((b = blocks) != NULL) {
		blocks = b->next;
		FreeVec(b);
	}
}
