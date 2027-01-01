/*
 * File:    m68k/native.h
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
 * The compiler reads this before every source file of the version with the
 * classes of OpenJDK 17 for the 68k (gcc -include), as ppc/native.h for the
 * PowerPC.
 */

#ifndef JAMIGA_NATIVE_H
#define JAMIGA_NATIVE_H

#include <string.h>
#include <stdlib.h>

/* The C library's malloc() has no lock: JAmiga's threads are processes */
void *JaMalloc(size_t size);
void *JaCalloc(size_t count, size_t size);
void *JaRealloc(void *old, size_t size);
void JaFree(void *memory);
char *JaStrdup(const char *text);
void JaFreeBlocks(void);
#define malloc(size) JaMalloc(size)
#define calloc(count, size) JaCalloc(count, size)
#define realloc(old, size) JaRealloc(old, size)
#define free(memory) JaFree(memory)
#undef strdup
#define strdup(text) JaStrdup(text)

struct Hook;
/* A hook that calls function(hook, object, message) */
void JaInitHook(struct Hook *hook, void *function);

#endif /* JAMIGA_NATIVE_H */
