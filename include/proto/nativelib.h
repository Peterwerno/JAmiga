/*
 * File:    include/proto/nativelib.h
 * Project: JAmiga
 *
 * Calling stub for the one function every JAmiga native library exports
 * (see fd/nativelib.fd). The original build generated this file with
 * fd2pragma; it is written by hand here so that the cross build does not
 * need that tool.
 *
 * Copyright (C) 2003-2005 Peter Werno
 * Licensed under the GNU General Public License, version 2 or later.
 */
#ifndef PROTO_NATIVELIB_H
#define PROTO_NATIVELIB_H

#include <exec/types.h>
#include <exec/libraries.h>
#include <clib/nativelib_protos.h>

extern struct Library *NativeLibBase;

#if defined(__amigaos4__)

/* OS4 libraries export an interface; JAmiga's libraries use "main". */
#include <interfaces/exec.h>
struct NativeLibIFace {
    struct InterfaceData Data;
    ULONG APICALL (*Obtain)(struct NativeLibIFace *Self);
    ULONG APICALL (*Release)(struct NativeLibIFace *Self);
    void APICALL (*Expunge)(struct NativeLibIFace *Self);
    struct Interface * APICALL (*Clone)(struct NativeLibIFace *Self);
    APTR APICALL (*GetLibraryContent)(struct NativeLibIFace *Self);
};
extern struct NativeLibIFace *INativeLib;
#define GetLibraryContent() INativeLib->GetLibraryContent(INativeLib)

#elif defined(__mc68000__) && defined(__GNUC__)

/* Library function at offset -30, no arguments, base in a6. */
static __inline APTR __GetLibraryContent(struct Library *base)
{
    register APTR _res __asm("d0");
    register struct Library *_base __asm("a6") = base;
    __asm volatile ("jsr -30(a6)"
        : "=r" (_res)
        : "r" (_base)
        : "d1", "a0", "a1", "fp0", "fp1", "cc", "memory");
    return _res;
}
#define GetLibraryContent() __GetLibraryContent(NativeLibBase)

#else
#error "proto/nativelib.h: unsupported compiler/target"
#endif

#endif /* PROTO_NATIVELIB_H */
