/*
 * File:    ppc/native.h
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
 * The compiler reads this before every source file of the native versions
 * for AmigaOS 4 and MorphOS (gcc -include). The sources are those of the 68k
 * version. What these two systems call differently is translated here, so
 * that the sources stay readable.
 */

#ifndef JAMIGA_NATIVE_H
#define JAMIGA_NATIVE_H

#include <string.h>
#include <stdlib.h>

#include <exec/types.h>
#include <exec/execbase.h>
#include <exec/memory.h>
#include <dos/dos.h>
#include <dos/dosextens.h>
#include <devices/timer.h>

/* The C library's malloc() takes its memory from lists of the process that
   calls it, or without a lock. JAmiga's threads are processes (native.c) */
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

/* A process for C code of ours: AmigaOS 4 looks at the code itself, MorphOS
   has to be told that it is not 68k code */
#ifdef __MORPHOS__
#include <dos/dostags.h>
#define JA_NP_NATIVE NP_CodeType, CODETYPE_PPC,
#define JA_NP_STACK(size) NP_PPCStackSize, 4 * (size), NP_StackSize, 16384
#else
#define JA_NP_NATIVE
#define JA_NP_STACK(size) NP_StackSize, 4 * (size)
#endif

#include "config.h"

struct Hook;
/* A hook that calls function(hook, object, message) */
void JaInitHook(struct Hook *hook, void *function);

#if defined(JA_PLAIN_C)

/* Sources that call no library of the system (Makefile) */

#elif defined(__amigaos4__)

/* The interfaces with the names of the old functions as macros. All of them
   are included now, so that those that clash with JAmiga's names are gone */
#include <proto/exec.h>
#include <proto/dos.h>
#include <proto/intuition.h>
#include <proto/graphics.h>
#include <proto/layers.h>
#include <proto/gadtools.h>
#include <proto/diskfont.h>
#include <proto/asl.h>
#include <proto/keymap.h>
#include <proto/locale.h>
#include <proto/timer.h>
#include <proto/wb.h>
#include <proto/utility.h>

#undef FindClass
#undef NewObject
#undef NewObjectA
#undef GetVersion

/* OpenLibrary() also gets the library's interface for the macros */
struct Library *JaOpenLibrary(CONST_STRPTR name, ULONG version);
void JaCloseLibrary(struct Library *base);
#ifndef JA_NATIVE_C
#undef OpenLibrary
#undef CloseLibrary
#define OpenLibrary(name, version) JaOpenLibrary((CONST_STRPTR)(name), version)
#define CloseLibrary(base) JaCloseLibrary((struct Library *)(base))
#endif
struct SocketIFace *JaSocketInterface(struct Library *base);
#define ISocket JaSocketInterface(SocketBase)
/* The same for timer.device: ITimer */
void JaOpenedDevice(CONST_STRPTR name, struct IORequest *io);
static __inline__ LONG JaOpenDevice(CONST_STRPTR name, ULONG unit, struct IORequest *io, ULONG flags) {
	LONG error = OpenDevice(name, unit, io, flags);

	if(!error) JaOpenedDevice(name, io);
	return error;
}
#undef OpenDevice
#define OpenDevice(name, unit, io, flags) JaOpenDevice((CONST_STRPTR)(name), unit, io, flags)

/* dos.library: renamed, but still there */
#define Seek(file, position, mode) OBSOLETESeek(file, position, mode)
#define SetFileSize(file, position, mode) OBSOLETESetFileSize(file, position, mode)
#define Examine(lock, info) OBSOLETEExamine(lock, info)
#define ExNext(lock, info) OBSOLETEExNext(lock, info)
#define ExamineFH(file, info) OBSOLETEExamineFH(file, info)
#undef Flush
#define Flush(file) FFlush(file)
#undef DeleteFile
#undef Delete
#define DeleteFile(name) IDOS->Delete(name)
#undef CurrentDir
#define CurrentDir(lock) SetCurrentDir(lock)
#undef SetFileDate
#define SetFileDate(name, date) SetDate(name, date)
#undef SetProgramName
#define SetProgramName(name) SetCliProgramName(name)

/* Fields with another name */
#define fh_Type fh_MsgPort
#define cli_CommandDir cli_PathList

#ifndef ACCESS_READ
#define ACCESS_READ	SHARED_LOCK
#define ACCESS_WRITE	EXCLUSIVE_LOCK
#endif
#ifndef FIBF_READ
#define FIBF_DELETE	(1 << 0)
#define FIBF_EXECUTE	(1 << 1)
#define FIBF_WRITE	(1 << 2)
#define FIBF_READ	(1 << 3)
#define FIBF_ARCHIVE	(1 << 4)
#endif
#ifndef ID_WRITE_PROTECTED
#define ID_WRITE_PROTECTED	80
#define ID_VALIDATING		81
#define ID_VALIDATED		82
#endif

#else /* MorphOS */

#include <proto/exec.h>
#include <proto/dos.h>
/* (the sources declare the bases themselves, with the types of the Amiga) */
#define __NOLIBBASE__
#include <graphics/gfxbase.h>
#include <intuition/intuitionbase.h>
#include <proto/intuition.h>
#include <proto/graphics.h>
#include <proto/layers.h>
#include <proto/gadtools.h>
#include <proto/diskfont.h>
#include <proto/asl.h>
#include <proto/keymap.h>
#include <proto/locale.h>
#include <proto/timer.h>
#include <proto/wb.h>
#include <proto/cybergraphics.h>
#include <proto/socket.h>
#undef __NOLIBBASE__
#undef FindClass
#undef NewObject
#undef NewObjectA

#endif

#undef NOT

#endif /* JAMIGA_NATIVE_H */
