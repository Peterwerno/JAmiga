/*
 * File:    jamiga/jamint/truecolour.c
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
 * Pixels on screens with more than 256 colours (graphics cards): a library for
 * graphics cards reads and writes them, cybergraphics.library or
 * Picasso96API.library. MorphOS and AmigaOS 4 have the first one, too.
 */

#include <exec/semaphores.h>
#include <graphics/rastport.h>
#include <cybergraphx/cybergraphics.h>
#include <libraries/Picasso96.h>
#include <proto/exec.h>
#include <proto/graphics.h>
#include <proto/cybergraphics.h>
#include <proto/Picasso96.h>

#include "jni.h"
#include "de_jamiga_int_BitMap.h"

extern struct SysBase *SysBase;
extern struct GfxBase *GfxBase;

static struct SignalSemaphore lock;
static struct Library *CyberGfxBase, *P96Base;

/* The libraries take the distance between two rows as 16 bits */
#define MAX_ROW	65532

/* Called when the library is opened first and closed last */
void JamintInitTrueColour(void) {
    InitSemaphore(&lock);
    CyberGfxBase = P96Base = NULL;
}

void JamintFreeTrueColour(void) {
    if(CyberGfxBase) CloseLibrary(CyberGfxBase);
    if(P96Base) CloseLibrary(P96Base);
    CyberGfxBase = P96Base = NULL;
}

BOOL JamintHasTrueColour(void) {
    ObtainSemaphore(&lock);
    if(!CyberGfxBase && !P96Base) {
        CyberGfxBase = OpenLibrary((CONST_STRPTR)"cybergraphics.library", 40);
        if(!CyberGfxBase) P96Base = OpenLibrary((CONST_STRPTR)"Picasso96API.library", 2);
    }
    ReleaseSemaphore(&lock);
    return CyberGfxBase || P96Base;
}

static void P96Info(struct RenderInfo *info, APTR pixels, int rowBytes) {
    info->Memory = pixels;
    info->BytesPerRow = rowBytes;
    info->pad = 0;
    info->RGBFormat = RGBFB_A8R8G8B8;
}

BOOL JamintReadPixels(struct RastPort *rp, int x, int y, int w, int h, ULONG *out) {
    int rows = h, rowBytes = w << 2;

    if(!JamintHasTrueColour()) return FALSE;
    if(rowBytes > MAX_ROW) {
        rows = 1;
        rowBytes = MAX_ROW;
    }
    for(; h > 0; h -= rows, y += rows, out += w) {
        if(CyberGfxBase) {
            if(!ReadPixelArray(out, 0, 0, rowBytes, rp, x, y, w, rows, RECTFMT_ARGB)) return FALSE;
        }
        else {
            struct RenderInfo info;
            P96Info(&info, out, rowBytes);
            p96ReadPixelArray(&info, 0, 0, rp, x, y, w, rows);
        }
    }
    return TRUE;
}

/* rowBytes: from one row of the pixels to the next */
void JamintWritePixels(struct RastPort *rp, int x, int y, int w, int h, ULONG *pixels, ULONG rowBytes) {
    int rows = h;
    ULONG step = rowBytes;

    if(!JamintHasTrueColour()) return;
    if(rowBytes > MAX_ROW) {
        rows = 1;
        rowBytes = MAX_ROW;
    }
    for(; h > 0; h -= rows, y += rows, pixels = (ULONG *)((UBYTE *)pixels + step)) {
        if(CyberGfxBase) WritePixelArray(pixels, 0, 0, rowBytes, rp, x, y, w, rows, RECTFMT_ARGB);
        else {
            struct RenderInfo info;
            P96Info(&info, pixels, rowBytes);
            p96WritePixelArray(&info, 0, 0, rp, x, y, w, rows);
        }
    }
}

BOOL JamintReadTrueColour(struct BitMap *bitMap, int x, int y, int w, int h, jint *out) {
    struct RastPort rp;
    InitRastPort(&rp);
    rp.BitMap = bitMap;
    return JamintReadPixels(&rp, x, y, w, h, (ULONG *)out);
}
