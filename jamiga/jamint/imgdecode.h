/*
 * File:    jamiga/jamint/imgdecode.h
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
 * Decoders for picture files: GIF, PNG, JPEG and IFF ILBM. They only use
 * what is in this header, so they can be tested on any computer (see
 * ci/imgtest.c).
 */

#ifndef JAMIGA_IMGDECODE_H
#define JAMIGA_IMGDECODE_H

#ifdef IMGTEST
#include <stdint.h>
#include <stdlib.h>
typedef uint8_t UBYTE;
typedef uint16_t UWORD;
typedef int16_t WORD;
typedef uint32_t ULONG;
typedef int32_t LONG;
typedef int BOOL;
#define TRUE 1
#define FALSE 0
#define ImgAlloc(size) calloc(1, size)
#define ImgFree(mem) free(mem)
#else
#include <exec/types.h>
#include <exec/memory.h>
#include <proto/exec.h>
extern struct SysBase *SysBase;
#define ImgAlloc(size) AllocVec(size, MEMF_ANY | MEMF_CLEAR)
#define ImgFree(mem) FreeVec(mem)
#endif

/* Larger pictures are refused */
#define IMG_MAX_SIZE	8192

/* Who gets the picture */
struct ImageSink {
    /* Called once, before the first row; FALSE: stop */
    BOOL (*size)(struct ImageSink *sink, int width, int height);
    /* The rows from top to bottom, 0xAARRGGBB; the sink may change them */
    void (*row)(struct ImageSink *sink, int y, ULONG *argb);
};

/* Results of ImgDecode() */
#define IMG_OK		1
#define IMG_ERROR	0	// not a picture, damaged, or a kind not supported
#define IMG_STOPPED	2	// size() returned FALSE
#define IMG_NO_MEMORY	3

/* A file that ends too early still is IMG_OK when some of it can be shown */
int ImgDecode(const UBYTE *data, ULONG length, struct ImageSink *sink);

#endif /* JAMIGA_IMGDECODE_H */
