/*
 * File:    jamiga/jamint/de_jamiga_int_BitMap.c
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
 * This file contains the implementation of native methods of the class
 * de.jamiga.intuition.BitMap: the pictures of java.awt.Image.
 *
 * There are three kinds:
 *
 * - Pictures from files or from a Java program. Their colours are turned
 *   into the pens of the Workbench screen while they are loaded, so only
 *   the bitplanes stay in memory (320 x 200 with 4 colours: 16 KB), in fast
 *   memory if there is some. To draw one, the part in sight is copied to
 *   chip memory for a moment, for the blitter; one with transparent parts is
 *   drawn by the CPU where the screen has bitplanes (MaskPlanes()).
 * - The same on a screen with more than 256 colours: the colours stay as
 *   they are, 4 bytes for each pixel, with their alpha (DrawTrue()).
 * - Offscreen pictures, which a program draws into itself: a bitmap like that
 *   of the screen with a layer, so that all drawing is clipped to it.
 */

#include <string.h>
#include <exec/memory.h>
#include <utility/hooks.h>
#include <proto/exec.h>
#include <proto/intuition.h>
#include <proto/graphics.h>
#include <proto/layers.h>
#include <graphics/gfxbase.h>
#include <graphics/rastport.h>
#include <graphics/layers.h>
#include <graphics/view.h>
#include <intuition/screens.h>

#include "SDI_compiler.h"
#include "jni.h"
#include "imgdecode.h"
#include "de_jamiga_int_BitMap.h"

extern struct ExecBase *SysBase;
extern struct IntuitionBase *IntuitionBase;
extern struct GfxBase *GfxBase;
extern struct Library *LayersBase;

/* The most chip memory to use at once for drawing */
#define MAX_CHIP	32768

/* A 16 bit multiplication: one instruction on every 68k */
#define UMUL16(a, b) ((ULONG)(UWORD)(a) * (UWORD)(b))

/* A pixel is transparent below this alpha */
#define VISIBLE 0x80000000

/* What is only needed while the pixels arrive */
struct Loader {
    int srcWidth, srcHeight;	// of the pixels that come in
    BOOL smooth;		// mean values when it gets smaller
    int x, width, next;		// the last rectangle, and the row after it
    UWORD *pens;		// the pens of a row
    WORD *errors;		// red, green, blue of each column in the next row
    ULONG *line;		// a row of the picture (when it is scaled)
    ULONG *sums;		// alpha, red, green, blue, visible ones, all
    UWORD *columns;		// srcWidth + 1: where each column goes
    int target;			// the row the sums are for
};

struct JavaBitMap {
    struct MinNode node;
    int width, height, depth;
    int rowBytes;
    ULONG planeSize, size;
    UBYTE *planes;		// one after the other
    UBYTE *mask;		// 1: visible; NULL: all are
    struct Loader *loader;
    // The screen has more than 256 colours: 0xAARRGGBB instead of planes
    // and mask, except when offscreen
    BOOL trueColour;
    ULONG *argb;
    ULONG open;			// how many pixels of argb do not have alpha 255
    // Offscreen only
    struct BitMap *bitMap;
    struct Layer_Info *layerInfo;
    struct Layer *layer;
    // For the mask of one with transparent parts, else NULL
    struct BitMap *maskMap;
    struct Layer_Info *maskInfo;
    struct Layer *maskLayer;
};

/* All that exist: they are freed when the VM ends */
static struct SignalSemaphore lock;
static struct MinList bitMaps;

/* ----- the pens of the Workbench screen ----- */

static struct Screen *penScreen;	// locked while pens are obtained
static int nPens;
static struct Pen { WORD red, green, blue; UWORD number; } pens[256];
static UBYTE obtained[256];		// by pen number
/* Where the best entry of pens is for each colour with 4 bits per part:
 * its offset + 1, 0: not known */
static UWORD nearest[4096];
#define PEN(offset) ((const struct Pen *)((const UBYTE *)pens - 1 + (offset)))
/* A pen as bits in 4 bytes, one for each plane */
static ULONG spreadLow[256], spreadHigh[256];

static void AddPen(struct ColorMap *cm, int pen) {
    ULONG rgb[3];
    int i;

    for(i = 0; i < nPens; i++) if(pens[i].number == pen) return;
    if(nPens == 256) return;
    GetRGB32(cm, pen, 1, rgb);
    i = nPens++;
    pens[i].number = pen;
    pens[i].red = rgb[0] >> 24;
    pens[i].green = rgb[1] >> 24;
    pens[i].blue = rgb[2] >> 24;
}

/* Gets a shared pen that comes close to a colour, only once each */
static int SharedPen(struct ColorMap *cm, int r, int g, int b) {
    static const struct TagItem tags[] = {
        { OBP_Precision, PRECISION_IMAGE },
        { OBP_FailIfBad, FALSE },
        { TAG_END, 0 }
    };
    LONG pen;
    // Callers may leave other parts of the colour above the 8 bits
    r &= 255;
    g &= 255;
    b &= 255;
    pen = ObtainBestPenA(cm, (ULONG)r << 24 | (ULONG)r << 16, (ULONG)g << 24 | (ULONG)g << 16,
                         (ULONG)b << 24 | (ULONG)b << 16, tags);
    if(pen < 0 || pen > 255) {
        if(pen > 255) ReleasePen(cm, pen);
        return -1;
    }
    if(obtained[pen]) ReleasePen(cm, pen);
    obtained[pen] = 1;
    return pen;
}

/*
 * Chooses the pens for pictures. The four of the Workbench belong to it
 * already; on a screen with more colours free pens are set to colours
 * evenly spread, for all pictures together.
 */
static BOOL PreparePens(void) {
    struct ColorMap *cm;
    struct DrawInfo *di;
    int depth, i, steps, r, g, b;

    if(nPens) return TRUE;
    if(!penScreen) penScreen = LockPubScreen(NULL);
    if(!penScreen) return FALSE;
    cm = penScreen->ViewPort.ColorMap;
    depth = GetBitMapAttr(penScreen->RastPort.BitMap, BMA_DEPTH);
    if(depth <= 2) for(i = 0; i < 1 << depth; i++) AddPen(cm, i);
    else {
        if((di = GetScreenDrawInfo(penScreen))) {
            static const UBYTE which[] = { TEXTPEN, SHINEPEN, SHADOWPEN, FILLPEN, BACKGROUNDPEN };
            for(i = 0; i < (int)sizeof(which); i++)
                if(which[i] < di->dri_NumPens && di->dri_Pens[which[i]] < 256) AddPen(cm, di->dri_Pens[which[i]]);
            FreeScreenDrawInfo(penScreen, di);
        }
        // The corners of the colour cube first, then finer steps
        // (true colours: pictures need none, but if a program draws lines in
        // so many colours that no pen is left, something close is there)
        for(steps = 1; steps <= (depth > 8 && JamintHasTrueColour() ? 2 : depth >= 7 ? 4 : depth >= 5 ? 2 : 1); steps <<= 1) {
            for(r = 0; r <= steps; r++) for(g = 0; g <= steps; g++) for(b = 0; b <= steps; b++) {
                int pen;
                if(steps > 1 && !((r | g | b) & 1)) continue;	// there already
                pen = SharedPen(cm, UMUL16(255, r) / steps, UMUL16(255, g) / steps, UMUL16(255, b) / steps);
                if(pen >= 0) AddPen(cm, pen);
            }
        }
    }
    for(i = 0; i < 256; i++) {
        ULONG low = 0, high = 0;
        int p;
        for(p = 0; p < 4; p++) {
            if(i & (1 << p)) low |= (ULONG)1 << (p << 3);
            if(i & (16 << p)) high |= (ULONG)1 << (p << 3);
        }
        spreadLow[i] = low;
        spreadHigh[i] = high;
    }
    return nPens > 0;
}

/*
 * The pen for a colour that a program sets. Screens with more than the
 * four colours of the Workbench often have a free pen for it.
 */
int JamintFindPen(struct ViewPort *vp, int r, int g, int b) {
    int pen = -1;
    ObtainSemaphore(&lock);
    if(!penScreen) penScreen = LockPubScreen(NULL);
    if(penScreen && vp->ColorMap == penScreen->ViewPort.ColorMap &&
       GetBitMapAttr(penScreen->RastPort.BitMap, BMA_DEPTH) > 2) pen = SharedPen(vp->ColorMap, r, g, b);
    ReleaseSemaphore(&lock);
    if(pen < 0) pen = FindColor(vp->ColorMap, (ULONG)r << 24, (ULONG)g << 24, (ULONG)b << 24, -1);
    return pen;
}

int JamintScreenColours(struct Screen *scr, jint *colours) {
    int depth, i, n;
    depth = GetBitMapAttr(scr->RastPort.BitMap, BMA_DEPTH);
    n = depth < 8 ? 1 << depth : 256;
    for(i = 0; i < n; i++) {
        ULONG rgb[3];
        GetRGB32(scr->ViewPort.ColorMap, i, 1, rgb);
        colours[i] = 0xFF000000 | (rgb[0] >> 24) << 16 | (rgb[1] >> 24) << 8 | rgb[2] >> 24;
    }
    return depth;
}

/* The colours of the Workbench screen by pen; returns its depth */
static int ScreenColours(jint *colours) {
    struct Screen *scr = LockPubScreen(NULL);
    int depth;
    if(!scr) return 0;
    depth = JamintScreenColours(scr, colours);
    UnlockPubScreen(NULL, scr);
    return depth;
}

/* Finds the entry that is closest to a colour (key: 4 bits of each part) */
static UWORD Nearest(int key) {
    int r = ((key >> 8) & 15) * 17, g = ((key >> 4) & 15) * 17, b = (key & 15) * 17, i, best = 0;
    ULONG bestDistance = 0xFFFFFFFF;

    for(i = 0; i < nPens; i++) {
        WORD dr = r - pens[i].red, dg = g - pens[i].green, db = b - pens[i].blue;
        // The eye sees differences in green best and those in blue least
        ULONG d = 3 * ((LONG)dr * dr) + 6 * ((LONG)dg * dg) + ((LONG)db * db);
        if(d < bestDistance) {
            bestDistance = d;
            best = i;
        }
    }
    return nearest[key] = best * sizeof(struct Pen) + 1;
}

/* ----- memory ----- */

static void FreeLoader(struct JavaBitMap *m) {
    struct Loader *l = m->loader;
    if(!l) return;
    if(l->errors) FreeVec(l->errors);
    if(l->pens) FreeVec(l->pens);
    if(l->line) FreeVec(l->line);
    if(l->sums) FreeVec(l->sums);
    if(l->columns) FreeVec(l->columns);
    FreeVec(l);
    m->loader = NULL;
}

static void FreeBitMapMemory(struct JavaBitMap *m) {
    FreeLoader(m);
    if(m->maskLayer) DeleteLayer(0, m->maskLayer);
    if(m->maskInfo) DisposeLayerInfo(m->maskInfo);
    if(m->maskMap) {
        WaitBlit();
        FreeBitMap(m->maskMap);
        m->mask = NULL;
    }
    if(m->layer) DeleteLayer(0, m->layer);
    if(m->layerInfo) DisposeLayerInfo(m->layerInfo);
    if(m->bitMap) {
        WaitBlit();
        FreeBitMap(m->bitMap);
    }
    if(m->planes) FreeVec(m->planes);
    if(m->argb) FreeVec(m->argb);
    if(m->mask) FreeVec(m->mask);
    FreeVec(m);
}

static struct JavaBitMap *NewBitMap(int width, int height) {
    struct JavaBitMap *m;
    int depth;

    if(width < 1 || height < 1 || width > 32000 || height > 32000) return NULL;
    ObtainSemaphore(&lock);
    depth = PreparePens() ? GetBitMapAttr(penScreen->RastPort.BitMap, BMA_DEPTH) : 0;
    ReleaseSemaphore(&lock);
    if(!depth) return NULL;
    m = AllocVec(sizeof(struct JavaBitMap), MEMF_PUBLIC | MEMF_CLEAR);
    if(!m) return NULL;
    m->width = width;
    m->height = height;
    m->trueColour = depth > 8 && JamintHasTrueColour();
    m->depth = depth > 8 ? 8 : depth;
    m->rowBytes = ((width + 15) >> 4) << 1;
    m->planeSize = UMUL16(m->rowBytes, height);
    m->size = m->planeSize * m->depth;
    return m;
}

static void Remember(struct JavaBitMap *m) {
    ObtainSemaphore(&lock);
    AddTail((struct List *)&bitMaps, (struct Node *)&m->node);
    ReleaseSemaphore(&lock);
}

static struct JavaBitMap *NewPicture(int width, int height) {
    struct JavaBitMap *m = NewBitMap(width, height);
    if(!m) return NULL;
    if(m->trueColour) {
        // Transparent until the pixels are there
        m->open = UMUL16(width, height);
        m->argb = AllocVec(m->open << 2, MEMF_ANY | MEMF_CLEAR);
    }
    else m->planes = AllocVec(m->size, MEMF_ANY | MEMF_CLEAR);
    if(!m->planes && !m->argb) {
        FreeBitMapMemory(m);
        return NULL;
    }
    return m;
}

/* Called when the library is opened first and closed last */
void JamintInitBitMaps(void) {
    JamintInitTrueColour();
    InitSemaphore(&lock);
    bitMaps.mlh_Head = (struct MinNode *)&bitMaps.mlh_Tail;
    bitMaps.mlh_Tail = NULL;
    bitMaps.mlh_TailPred = (struct MinNode *)&bitMaps.mlh_Head;
}

void JamintFreeBitMaps(void) {
    struct JavaBitMap *m;
    int i;

    while((m = (struct JavaBitMap *)RemHead((struct List *)&bitMaps))) FreeBitMapMemory(m);
    if(penScreen) {
        for(i = 0; i < 256; i++) {
            if(obtained[i]) ReleasePen(penScreen->ViewPort.ColorMap, i);
            obtained[i] = 0;
        }
        UnlockPubScreen(NULL, penScreen);
        penScreen = NULL;
    }
    nPens = 0;
    for(i = 0; i < 4096; i++) nearest[i] = 0;
    JamintFreeTrueColour();
}

/* ----- pixels come in ----- */

/*
 * The first pixel (of "to") that gets its colour from pixel i (of "from").
 * Without mean values that is the one under its middle, see Source().
 */
static int Edge(int i, int from, int to, BOOL smooth) {
    if(smooth) return UMUL16(i, to) / from;
    return (UMUL16(2 * i, to) + from - 1) / (2 * from);
}

/*
 * Prepares a picture for pixels
 *
 * @param srcWidth (int) the size of the pixels: they are scaled to the
 * @param srcHeight (int) size of the picture
 */
static BOOL StartLoading(struct JavaBitMap *m, int srcWidth, int srcHeight, BOOL smooth) {
    struct Loader *l = AllocVec(sizeof(struct Loader), MEMF_ANY | MEMF_CLEAR);
    int i;

    if(!l) return FALSE;
    m->loader = l;
    l->srcWidth = srcWidth;
    l->srcHeight = srcHeight;
    l->smooth = smooth;
    l->next = -1;
    l->target = -1;
    if(!m->trueColour) {
        // one column more on each side
        l->errors = AllocVec(UMUL16(m->width + 2, 6), MEMF_ANY | MEMF_CLEAR);
        l->pens = AllocVec(m->width << 1, MEMF_ANY);
        if(!l->errors || !l->pens) return FALSE;
    }
    if(srcWidth != m->width || srcHeight != m->height) {
        l->line = AllocVec(m->width << 2, MEMF_ANY);
        l->columns = AllocVec((srcWidth + 1) << 1, MEMF_ANY);
        if(smooth) l->sums = AllocVec(UMUL16(m->width, 24), MEMF_ANY | MEMF_CLEAR);
        if(!l->line || !l->columns || (smooth && !l->sums)) return FALSE;
        for(i = 0; i <= srcWidth; i++) l->columns[i] = Edge(i, srcWidth, m->width, smooth);
    }
    return TRUE;
}

/* The rows of a picture from its first transparent pixel on have a mask */
static BOOL NeedMask(struct JavaBitMap *m) {
    ULONG i, *p;
    if(m->mask) return TRUE;
    m->mask = AllocVec(m->planeSize + 2, MEMF_ANY);
    if(!m->mask) return FALSE;
    p = (ULONG *)m->mask;
    for(i = (m->planeSize + 3) >> 2; i > 0; i--) *p++ = 0xFFFFFFFF;
    return TRUE;
}

/*
 * Chooses the pens for a row of colours. The screen has other colours than
 * the picture, mostly far less: the difference is passed on to the pixels
 * on the right and below (half of it to the right).
 *
 * This runs for each pixel of a picture: 16 bit values, and few variables,
 * so that they stay in registers.
 *
 * @param err (WORD *) the differences from the row above for the first
 *                     pixel; there is a column more on both sides
 * @param out (UWORD *) the pen numbers, CLEAR for a transparent pixel
 * @return TRUE when there are transparent pixels
 */
#define CLEAR 0x8000
#define LIMIT(v) if((UWORD)v > 255) v = v < 0 ? 0 : 255

static BOOL ChoosePens(const UBYTE *argb, WORD *err, UWORD *out, int width) {
    WORD er = 0, eg = 0, eb = 0;
    UWORD offset;
    BOOL seen = FALSE;

    for(; width > 0; width--, argb += 4, err += 3) {
        if((BYTE)argb[0] < 0) {
            const struct Pen *pen;
            WORD r = argb[1] + er + err[0], g = argb[2] + eg + err[1], b = argb[3] + eb + err[2];
            LIMIT(r);
            LIMIT(g);
            LIMIT(b);
            offset = (UWORD)((UWORD)(r & 0xF0) << 4) | (UWORD)(g & 0xF0) | (UWORD)((UWORD)b >> 4);
            offset = nearest[offset] ? nearest[offset] : Nearest(offset);
            pen = PEN(offset);
            r -= pen->red;
            g -= pen->green;
            b -= pen->blue;
            *out++ = pen->number;
            er = r >> 1;
            eg = g >> 1;
            eb = b >> 1;
            r >>= 2;
            g >>= 2;
            b >>= 2;
            err[-3] += r;
            err[-2] += g;
            err[-1] += b;
            err[0] = r;
            err[1] = g;
            err[2] = b;
        }
        else {
            er = eg = eb = 0;
            err[0] = err[1] = err[2] = 0;
            *out++ = CLEAR;
            seen = TRUE;
        }
    }
    return seen;
}

#define OPAQUE 0xFF000000

/* The same when the colours stay as they are */
static void PutTrue(struct JavaBitMap *m, int x, int y, int width, const ULONG *argb) {
    ULONG *to = m->argb + UMUL16(y, m->width) + x, open = m->open;
    for(; width > 0; width--) {
        ULONG c = *argb++;
        if(*to < OPAQUE) open--;
        if(c < OPAQUE) {
            open++;
            if(c < 0x01000000) c = 0;
        }
        *to++ = c;
    }
    m->open = open;
}

/* Puts a row of colours into the bitplanes */
static void PutRow(struct JavaBitMap *m, int x, int y, int width, const ULONG *argb) {
    struct Loader *l = m->loader;
    WORD *err;
    const UWORD *in = l->pens;
    UBYTE *at, *maskAt = NULL;
    BOOL hidden;
    int i;

    if(y < 0 || y >= m->height || x < 0 || x + width > m->width) return;
    if(m->argb) {
        PutTrue(m, x, y, width, argb);
        return;
    }
    if(m->bitMap) return;
    err = l->errors + 3 * (x + 1);
    if(l->next != y || l->x != x || l->width != width) {
        // Not below the last row: nothing to pass on
        for(i = 0; i < 3 * (width + 2); i++) err[i - 3] = 0;
    }
    l->x = x;
    l->width = width;
    l->next = y + 1;
    err[-3] = err[-2] = err[-1] = 0;

    hidden = ChoosePens((const UBYTE *)argb, err, l->pens, width);
    if((hidden || m->mask) && !NeedMask(m)) hidden = FALSE;
    at = m->planes + UMUL16(y, m->rowBytes) + (x >> 3);
    if(m->mask) maskAt = m->mask + (at - m->planes);

    // The pixels of a byte: a byte of "low" for each plane
    x &= 7;
    while(width > 0) {
        int n = 8 - x < width ? 8 - x : width, rest = 8 - x - n, p;
        UBYTE keep = ~((0xFF >> x) & (0xFF << rest)), *d = at++;
        ULONG low = 0;
        if(m->depth > 4) {
            ULONG high = 0;
            for(i = 0; i < n; i++) high = high << 1 | spreadHigh[(UBYTE)in[i]];
            for(p = 4, high <<= rest, d += m->planeSize << 2; p < m->depth; p++, d += m->planeSize, high >>= 8)
                *d = (*d & keep) | (UBYTE)high;
            d = at - 1;
        }
        if(maskAt) {
            UWORD visible = 0;
            for(i = 0; i < n; i++) visible = visible << 1 | (in[i] & CLEAR ? 0 : 1);
            *maskAt = (*maskAt & keep) | (UBYTE)(visible << rest);
            maskAt++;
        }
        width -= n;
        if(n == 8) {
            // Mostly
            do low = low << 1 | spreadLow[(UBYTE)*in++];
            while(--n);
            for(p = m->depth < 4 ? m->depth : 4; p > 0; p--, d += m->planeSize, low >>= 8) *d = low;
        }
        else {
            for(i = 0; i < n; i++) low = low << 1 | spreadLow[(UBYTE)*in++];
            low <<= rest;
            for(p = m->depth < 4 ? m->depth : 4; p > 0; p--, d += m->planeSize, low >>= 8) *d = (*d & keep) | (UBYTE)low;
        }
        x = 0;
    }
}

/* The mean value of colours that count as much as their alpha: s[0] is the sum
 * of the alphas, s[1] to s[3] those of the colours times alpha / 255 */
static ULONG MeanValue(const ULONG *s) {
    ULONG c[3], n = s[0], alpha = s[5] ? (n + (s[5] >> 1)) / s[5] : 0;
    int i;

    if(!alpha) return 0;
    for(i = 0; i < 3; i++) {
        // (as exact as 32 bits allow)
        c[i] = n < 0x10000 ? s[i + 1] * 255 / n : s[i + 1] / (n / 255);
        if(c[i] > 255) c[i] = 255;
    }
    return alpha << 24 | c[0] << 16 | c[1] << 8 | c[2];
}

/* Writes the row whose mean values are complete */
static void PutSums(struct JavaBitMap *m) {
    struct Loader *l = m->loader;
    ULONG *s = l->sums;
    int x;

    for(x = 0; x < m->width; x++, s += 6) {
        ULONG n = s[4];
        if(m->argb && s[0]) l->line[x] = MeanValue(s);
        // More than half of it transparent
        else if(n << 1 <= s[5] || !n) l->line[x] = 0;
        else l->line[x] = 0xFF000000 | (s[1] / n) << 16 | (s[2] / n) << 8 | (s[3] / n);
        s[0] = s[1] = s[2] = s[3] = s[4] = s[5] = 0;
    }
    PutRow(m, 0, l->target, m->width, l->line);
}

/*
 * A row of a rectangle of pixels has arrived
 *
 * @param x (int) where it is in the pixels that come in
 * @param y (int)
 */
static void LoadRow(struct JavaBitMap *m, int x, int y, int width, const ULONG *argb) {
    struct Loader *l = m->loader;
    int i, k, first, last;

    if(x < 0) {
        width += x;
        argb -= x;
        x = 0;
    }
    if(x + width > l->srcWidth) width = l->srcWidth - x;
    if(width <= 0 || y < 0 || y >= l->srcHeight) return;
    if(!l->columns) {
        PutRow(m, x, y, width, argb);
        return;
    }
    // The rows of the picture that this one is for
    first = Edge(y, l->srcHeight, m->height, l->smooth);
    last = Edge(y + 1, l->srcHeight, m->height, l->smooth);
    if(l->smooth && x == 0 && width == l->srcWidth && m->width < l->srcWidth) {
        // Mean values
        if(l->target != first && l->target >= 0) PutSums(m);
        l->target = first;
        for(i = 0; i < width; i++) {
            ULONG c = argb[i], *s = l->sums + 6 * l->columns[i];
            s[5]++;
            if(m->argb && c < OPAQUE) {
                ULONG a = c >> 24;
                s[0] += a;
                s[1] += UMUL16((c >> 16) & 255, a) / 255;
                s[2] += UMUL16((c >> 8) & 255, a) / 255;
                s[3] += UMUL16(c & 255, a) / 255;
            }
            else if(c & VISIBLE) {
                if(m->argb) s[0] += 255;
                s[1] += (c >> 16) & 255;
                s[2] += (c >> 8) & 255;
                s[3] += c & 255;
                s[4]++;
            }
        }
        if(last > first || y == l->srcHeight - 1) {
            PutSums(m);
            l->target = -1;
            // Fewer rows came than are needed
            for(first++; first < last; first++) PutRow(m, 0, first, m->width, l->line);
        }
        return;
    }
    if(last == first) return;		// this row is left out
    // The columns that this rectangle fills, from the pixel to their left
    k = l->columns[x];
    for(i = 0; i < width; i++) while(k < l->columns[x + i + 1]) l->line[k++] = argb[i];
    for(; first < last; first++) PutRow(m, l->columns[x], first, k - l->columns[x], l->line + l->columns[x]);
}

/* ----- drawing ----- */

/* Copies the words of a plane; both have 16 bit alignment */
static void CopyRows(UBYTE *to, int toStep, const UBYTE *from, int fromStep, int words, int rows) {
    for(; rows > 0; rows--, to += toStep, from += fromStep) {
        const ULONG *s = (const ULONG *)from;
        ULONG *d = (ULONG *)to;
        int i;
        for(i = words >> 1; i > 0; i--) *d++ = *s++;
        if(words & 1) *(UWORD *)d = *(const UWORD *)s;
    }
}

/* A picture with a mask on its way into bitplanes, for MaskHook() */
struct Masked {
    UBYTE *planes[8];
    UBYTE *mask;		// 1: visible
    int depth, rowBytes;
    int x, y;			// the pixel of the source at 0, 0 of the layer
    int first, last;	// the columns of the source that may be read
    UBYTE write;		// the planes of the target to change
};

/* So many pairs of words of a row at once */
#define ROW_PAIRS	32

/* n * 32 pixels of a row from bit x on (may be negative); words of the source
 * that lie outside of first to last are 0 */
static void ShiftRow(ULONG *to, const UWORD *row, int x, int n, int first, int last) {
    int i = x >> 4, left = x & 15, right = 16 - left;
    while(n > 0) {
        if(i >= first && i + 2 <= last) {
            // In the middle: as many as possible without looking
            const UWORD *p = row + i;
            int k = (last - i) >> 1;
            if(k > n) k = n;
            n -= k;
            i += k << 1;
            if(left == 0) for(; k > 0; k--, p += 2) *to++ = *(const ULONG *)p;
            else for(; k > 0; k--) {
                ULONG v = *(const ULONG *)p << left;
                p += 2;
                *to++ = v | (UWORD)(*p >> right);
            }
        }
        else {
            ULONG v = i >= first && i <= last ? row[i] : 0;
            v <<= 16;
            if(i + 1 >= first && i + 1 <= last) v |= row[i + 1];
            v <<= left;
            if(i + 2 >= first && i + 2 <= last) v |= row[i + 2] >> right;
            *to++ = v;
            i += 2;
            n--;
        }
    }
}

/* The visible pixels of the source into the box of a bitmap; x, y: the pixel
 * of the source that belongs to its corner */
static void DrawMasked(const struct Masked *s, struct BitMap *bm, int x1, int y1, int x2, int y2, int x, int y) {
    int firstWord = x1 >> 4, words = (x2 >> 4) - firstWord + 1, pairs = (words + 1) >> 1, depth = bm->Depth, p, k, i;
    ULONG left = 0xFFFFFFFF >> (x1 & 15), right = 0xFFFFFFFF << (31 - ((x2 - (firstWord << 4)) & 31));

    if(depth > 8) depth = 8;
    x -= x1 & 15;
    for(; y1 <= y2; y1++, y++) {
        ULONG to = UMUL16(y1, bm->BytesPerRow) + (firstWord << 1), from = UMUL16(y, s->rowBytes);
        for(i = 0; i < pairs; i += ROW_PAIRS) {
            ULONG mask[ROW_PAIRS], bits[ROW_PAIRS], all = 0;
            int n = pairs - i < ROW_PAIRS ? pairs - i : ROW_PAIRS;
            // An odd word at the end: the one behind it is not ours
            BOOL odd = i + n == pairs && (words & 1);
            ShiftRow(mask, (const UWORD *)(s->mask + from), x + (i << 5), n, s->first, s->last);
            if(i == 0) mask[0] &= left;
            if(i + n == pairs) mask[n - 1] &= right;
            for(k = 0; k < n; k++) all |= mask[k];
            if(!all) continue;
            for(p = 0; p < depth; p++) {
                ULONG *d = (ULONG *)((UBYTE *)bm->Planes[p] + to) + i;
                const ULONG *m = mask, *b = bits;
                if(!(s->write & (1 << p))) continue;
                if(p < s->depth) ShiftRow(bits, (const UWORD *)(s->planes[p] + from), x + (i << 5), n, s->first, s->last);
                else for(k = 0; k < n; k++) bits[k] = 0;
                for(k = odd ? n - 1 : n; k > 0; k--, d++) {
                    ULONG v = *m++, w = *b++;
                    if(v == 0xFFFFFFFF) *d = w;
                    else if(v) *d ^= (*d ^ w) & v;
                }
                if(odd) *(UWORD *)d ^= (*(UWORD *)d ^ (UWORD)(*b >> 16)) & (UWORD)(*m >> 16);
            }
        }
    }
}

/* What DoHookClipRects() gives to the hook */
struct ClipMessage {
    struct Layer *layer;
    struct Rectangle bounds;	// in the bitmap
    LONG offsetX, offsetY;		// the same corner in the layer
};

static SAVEDS ASM ULONG MaskHook(REG(a0, struct Hook *hook), REG(a2, struct RastPort *rp), REG(a1, struct ClipMessage *c)) {
    struct Masked *s = hook->h_Data;
    // Another task may draw beside it, in the same words
    OwnBlitter();
    WaitBlit();
    DrawMasked(s, rp->BitMap, c->bounds.MinX, c->bounds.MinY, c->bounds.MaxX, c->bounds.MaxY, s->x + c->offsetX, s->y + c->offsetY);
    DisownBlitter();
    return 0;
}

/*
 * Draws a picture with a mask into bitplanes, with the CPU. Not with the
 * blitter: on an A1200 in vAmiga 5.1, BltMaskBitMapRastPort() and BltTemplate()
 * drew up to the next word boundary on both sides, even out of the window.
 * The source may lie in any memory. For the mask of a
 * target, "planes" is the mask itself.
 */
static void MaskPlanes(UBYTE **planes, int depth, UBYTE *mask, int rowBytes, int sx, int sy, struct RastPort *rp, int dx, int dy, int w, int h) {
    struct Masked s;
    struct Hook hook;
    struct Rectangle box;
    int i;

    for(i = 0; i < depth; i++) s.planes[i] = planes[i];
    s.mask = mask;
    s.depth = depth;
    s.rowBytes = rowBytes;
    s.x = sx - dx;
    s.y = sy - dy;
    s.first = sx >> 4;
    s.last = (sx + w - 1) >> 4;
    s.write = rp->Mask;
    box.MinX = dx;
    box.MinY = dy;
    box.MaxX = dx + w - 1;
    box.MaxY = dy + h - 1;
    memset(&hook, 0, sizeof(hook));
#ifdef JA_NATIVE_PPC
    JaInitHook(&hook, MaskHook);
#else
    hook.h_Entry = (APTR)MaskHook;
#endif
    hook.h_Data = &s;
    DoHookClipRects(&hook, rp, &box);
}

/* Whether the CPU can draw there */
static BOOL HasPlanes(struct RastPort *rp) {
    return (GetBitMapAttr(rp->BitMap, BMA_FLAGS) & BMF_STANDARD) != 0;
}

/* mask: the visible pixels, or NULL; shape: draws only this mask, into that of
 * the target */
static void Blit(struct BitMap *bm, UBYTE *mask, int sx, int sy, struct RastPort *rp, int dx, int dy, int w, int h, BOOL shape) {
    if(mask && HasPlanes(rp)) MaskPlanes(shape ? &mask : (UBYTE **)bm->Planes, shape ? 1 : bm->Depth, mask, bm->BytesPerRow, sx, sy, rp, dx, dy, w, h);
    else if(shape) {
        SetAPen(rp, 1);
        SetDrMd(rp, JAM1);
        if(mask) BltTemplate((PLANEPTR)(mask + UMUL16(sy, bm->BytesPerRow) + ((sx >> 4) << 1)), sx & 15, bm->BytesPerRow, rp, dx, dy, w, h);
        else RectFill(rp, dx, dy, dx + w - 1, dy + h - 1);
    }
    else if(mask) BltMaskBitMapRastPort(bm, sx, sy, rp, dx, dy, w, h, 0xE0, mask);
    else BltBitMapRastPort(bm, sx, sy, rp, dx, dy, w, h, 0xC0);
}

/* Finds chip memory for as many rows as possible */
static UBYTE *BandMemory(int rowBytes, int planes, int *rows, ULONG *size) {
    int n = *rows;
    while(n > 0) {
        *size = UMUL16(rowBytes, n) * planes;
        if(*size <= MAX_CHIP || n == 1) {
            UBYTE *mem = AllocMem(*size, MEMF_CHIP);
            if(mem) {
                *rows = n;
                return mem;
            }
        }
        n >>= 1;
    }
    return NULL;
}

/* ----- drawing in true colours ----- */

/* Which source pixel belongs to pixel i of n; s2 < s1: mirrored */
static int Source(int i, int n, int s1, int s2) {
    // From the middle of pixel i, as in the JDK
    return s2 >= s1 ? s1 + (int)(UMUL16(2 * i + 1, s2 - s1) / (2 * n)) : s1 - 1 - (int)(UMUL16(2 * i + 1, s1 - s2) / (2 * n));
}

/* What a picture is drawn into, see BitMap.java */
#define DRAW_PIXELS	0
#define DRAW_SHAPE	1	// only which pixels are visible, into a mask
#define DRAW_MASKED	2	// a picture that has a mask: no mixed colours

/* So many pixels at once, but at least one row */
#define MAX_PIXELS	32768

/* A part of a picture as 0xAARRGGBB */
static BOOL GetPart(struct JavaBitMap *m, int x, int y, int w, int h, ULONG *out) {
    int i;

    if(m->argb) {
        const ULONG *from = m->argb + UMUL16(y, m->width) + x;
        for(; h > 0; h--, from += m->width, out += w) CopyMemQuick((APTR)from, out, w << 2);
        return TRUE;
    }
    if(!JamintReadTrueColour(m->bitMap, x, y, w, h, (jint *)out)) return FALSE;
    if(m->maskMap) WaitBlit();
    for(; h > 0; h--, y++) {
        const UBYTE *mask = m->maskMap ? m->mask + UMUL16(y, m->maskMap->BytesPerRow) : NULL;
        for(i = x; i < x + w; i++, out++) {
            if(!mask || (mask[i >> 3] & (0x80 >> (i & 7)))) *out |= OPAQUE;
            else *out = 0;
        }
    }
    return TRUE;
}

/* A part of a colour, the lower one with (255 - a) / 255 */
static UWORD Mix(UWORD over, UWORD under, UWORD a) {
    UWORD v = UMUL16(over, a) + UMUL16(under, 255 - a) + 128;
    return (UWORD)(v + (v >> 8)) >> 8;
}

/* Puts colours over others */
static void Blend(ULONG *to, const ULONG *from, ULONG n, BOOL masked) {
    for(; n > 0; n--, to++) {
        ULONG c = *from++, d = *to;
        if(c >= OPAQUE || (masked && (c & VISIBLE))) *to = c | OPAQUE;
        else if(masked || c < 0x01000000) *to = d | OPAQUE;
        else {
            UWORD a = c >> 24;
            *to = OPAQUE | (ULONG)Mix((c >> 16) & 255, (d >> 16) & 255, a) << 16 |
                  (ULONG)Mix((c >> 8) & 255, (d >> 8) & 255, a) << 8 | Mix(c & 255, d & 255, a);
        }
    }
}

/* Draws the visible pixels into the mask of a target. pixels is overwritten. */
static void DrawShape(ULONG *pixels, struct RastPort *rp, int x, int y, int w, int h) {
    struct BitMap bm;
    int rowBytes = ((w + 15) >> 4) << 1, i, j;
    UBYTE *mask = AllocVec(UMUL16(rowBytes, h) + 4, MEMF_CHIP);

    if(!mask) return;
    InitBitMap(&bm, 1, rowBytes << 3, h);
    bm.Planes[0] = mask;
    for(j = 0; j < h; j++) {
        UWORD *d = (UWORD *)(mask + UMUL16(j, rowBytes));
        for(i = w; i > 0; i -= 16) {
            UWORD v = 0;
            int k = i < 16 ? i : 16, rest = 16 - k;
            for(; k > 0; k--) v = v << 1 | (*pixels++ & VISIBLE ? 1 : 0);
            *d++ = v << rest;
        }
    }
    Blit(&bm, mask, 0, 0, rp, x, y, w, h, TRUE);
    WaitBlit();
    FreeVec(mask);
}

/*
 * Draws a part of a picture in true colours (see DrawScaled()), also in the
 * same size. If pixels are partly transparent, what is there is read first.
 */
static void DrawTrue(struct JavaBitMap *m, struct RastPort *rp, const jint *s, int dx, int dy, int dw, int dh, const jint *c, int mode) {
    int x1 = dx > c[0] ? dx : c[0], y1 = dy > c[1] ? dy : c[1];
    int x2 = dx + dw - 1 < c[2] ? dx + dw - 1 : c[2], y2 = dy + dh - 1 < c[3] ? dy + dh - 1 : c[3];
    int right, bottom, w, h, rows, i, n, first = 0, last = 0;
    BOOL same = s[2] - s[0] == dw && s[3] - s[1] == dh;
    ULONG *pixels, *under = NULL, *line = NULL;
    UWORD *xs = NULL;

    // The libraries for graphics cards take no negative coordinates
    if(rp->Layer) {
        right = rp->Layer->bounds.MaxX - rp->Layer->bounds.MinX + rp->Layer->Scroll_X;
        bottom = rp->Layer->bounds.MaxY - rp->Layer->bounds.MinY + rp->Layer->Scroll_Y;
    }
    else {
        right = GetBitMapAttr(rp->BitMap, BMA_WIDTH) - 1;
        bottom = GetBitMapAttr(rp->BitMap, BMA_HEIGHT) - 1;
    }
    if(x1 < 0) x1 = 0;
    if(y1 < 0) y1 = 0;
    if(x2 > right) x2 = right;
    if(y2 > bottom) y2 = bottom;
    w = x2 - x1 + 1;
    h = y2 - y1 + 1;
    if(w <= 0 || h <= 0) return;

    if(mode == DRAW_SHAPE && !(m->argb ? m->open != 0 : m->maskMap != NULL)) {
        SetAPen(rp, 1);
        SetDrMd(rp, JAM1);
        RectFill(rp, x1, y1, x2, y2);
        return;
    }
    if(same && mode != DRAW_SHAPE) {
        // As it is
        int sx = s[0] + x1 - dx, sy = s[1] + y1 - dy;
        if(m->bitMap && !m->maskMap) {
            BltBitMapRastPort(m->bitMap, sx, sy, rp, x1, y1, w, h, 0xC0);
            return;
        }
        if(m->argb && !m->open) {
            JamintWritePixels(rp, x1, y1, w, h, m->argb + UMUL16(sy, m->width) + sx, (ULONG)m->width << 2);
            return;
        }
    }

    rows = MAX_PIXELS / w;
    if(rows < 1) rows = 1;
    if(rows > h) rows = h;
    pixels = AllocVec(UMUL16(w, rows) << 2, MEMF_ANY);
    if(!pixels) return;
    if(!same) {
        xs = AllocVec(w << 1, MEMF_ANY);
        line = AllocVec(m->width << 2, MEMF_ANY);
        if(!xs || !line) goto end;
        for(i = 0; i < w; i++) xs[i] = Source(x1 - dx + i, dw, s[0], s[2]);
        first = xs[0] < xs[w - 1] ? xs[0] : xs[w - 1];
        last = xs[0] < xs[w - 1] ? xs[w - 1] : xs[0];
        if(last >= m->width) goto end;
        for(i = 0; i < w; i++) xs[i] -= first;
    }
    for(; y1 <= y2; y1 += n) {
        ULONG count, k;
        n = y2 - y1 + 1 < rows ? y2 - y1 + 1 : rows;
        if(same) {
            if(!GetPart(m, s[0] + x1 - dx, s[1] + y1 - dy, w, n, pixels)) break;
        }
        else {
            int before = -1;
            ULONG *out = pixels;
            for(i = 0; i < n; i++, out += w) {
                int y = Source(y1 - dy + i, dh, s[1], s[3]), x;
                if(y == before) {
                    // The same as the row above
                    CopyMemQuick(out - w, out, w << 2);
                    continue;
                }
                if(y < 0 || y >= m->height || !GetPart(m, first, y, last - first + 1, 1, line)) goto end;
                for(x = 0; x < w; x++) out[x] = line[xs[x]];
                before = y;
            }
        }
        if(mode == DRAW_SHAPE) {
            DrawShape(pixels, rp, x1, y1, w, n);
            continue;
        }
        count = UMUL16(w, n);
        for(k = 0; k < count && pixels[k] >= OPAQUE; k++) ;
        if(k == count) {
            JamintWritePixels(rp, x1, y1, w, n, pixels, (ULONG)w << 2);
            continue;
        }
        if(!under) under = AllocVec(UMUL16(w, rows) << 2, MEMF_ANY);
        if(!under) break;
        // Nobody may draw there between reading and writing
        if(rp->Layer) LockLayer(0, rp->Layer);
        if(JamintReadPixels(rp, x1, y1, w, n, under)) {
            Blend(under, pixels, count, mode == DRAW_MASKED);
            JamintWritePixels(rp, x1, y1, w, n, under, (ULONG)w << 2);
        }
        if(rp->Layer) UnlockLayer(rp->Layer);
    }
end:
    if(under) FreeVec(under);
    if(line) FreeVec(line);
    if(xs) FreeVec(xs);
    FreeVec(pixels);
}

/* ----- both ----- */

static void DrawPicture(struct JavaBitMap *m, struct RastPort *rp, int sx, int sy, int dx, int dy, int w, int h, int mode) {
    struct BitMap bm;
    BOOL shape = mode == DRAW_SHAPE;
    int words, rowBytes, planes, rows, i;
    ULONG size;
    UBYTE *mem;

    if(sx < 0) { w += sx; dx -= sx; sx = 0; }
    if(sy < 0) { h += sy; dy -= sy; sy = 0; }
    if(sx + w > m->width) w = m->width - sx;
    if(sy + h > m->height) h = m->height - sy;
    if(w <= 0 || h <= 0) return;

    if(m->trueColour) {
        jint s[4], c[4];
        s[0] = sx;
        s[1] = sy;
        s[2] = sx + w;
        s[3] = sy + h;
        c[0] = dx;
        c[1] = dy;
        c[2] = dx + w - 1;
        c[3] = dy + h - 1;
        DrawTrue(m, rp, s, dx, dy, w, h, c, mode);
        return;
    }
    if(m->bitMap) {
        Blit(m->bitMap, m->mask, sx, sy, rp, dx, dy, w, h, shape);
        return;
    }
    if(m->mask && HasPlanes(rp)) {
        // Without a copy in chip memory
        UBYTE *from[8];
        for(i = 0; i < m->depth; i++) from[i] = m->planes + m->planeSize * i;
        MaskPlanes(shape ? &m->mask : from, shape ? 1 : m->depth, m->mask, m->rowBytes, sx, sy, rp, dx, dy, w, h);
        return;
    }
    words = ((sx + w + 15) >> 4) - (sx >> 4);
    rowBytes = words << 1;
    planes = m->depth + (m->mask ? 1 : 0);
    rows = h;
    mem = BandMemory(rowBytes, planes, &rows, &size);
    if(!mem) return;
    while(h > 0) {
        ULONG plane = UMUL16(rowBytes, rows), from = UMUL16(sy, m->rowBytes) + ((sx >> 4) << 1);
        UBYTE *to = mem;
        int n = h < rows ? h : rows;
        InitBitMap(&bm, m->depth, rowBytes << 3, rows);
        for(i = 0; i < m->depth; i++, to += plane, from += m->planeSize) {
            bm.Planes[i] = (PLANEPTR)to;
            CopyRows(to, rowBytes, m->planes + from, m->rowBytes, words, n);
        }
        if(m->mask) CopyRows(to, rowBytes, m->mask + UMUL16(sy, m->rowBytes) + ((sx >> 4) << 1), m->rowBytes, words, n);
        Blit(&bm, m->mask ? to : NULL, sx & 15, 0, rp, dx, dy, w, n, shape);
        WaitBlit();		// the CPU writes there again, or it is freed
        sy += n;
        dy += n;
        h -= n;
    }
    FreeMem(mem, size);
}

/* The planes of a picture for the CPU; "copy" must be freed afterwards */
static BOOL ReadablePlanes(struct JavaBitMap *m, UBYTE **planes, int *rowBytes, struct BitMap **copy) {
    struct BitMap *bm = m->bitMap;
    int i;

    *copy = NULL;
    if(!bm) {
        for(i = 0; i < m->depth; i++) planes[i] = m->planes + m->planeSize * i;
        *rowBytes = m->rowBytes;
        return TRUE;
    }
    if(!(GetBitMapAttr(bm, BMA_FLAGS) & BMF_STANDARD)) {
        // On a graphics card: the system knows how to turn it into planes
        *copy = AllocBitMap(m->width, m->height, m->depth, BMF_CLEAR, NULL);
        if(!*copy) return FALSE;
        BltBitMap(bm, 0, 0, *copy, 0, 0, m->width, m->height, 0xC0, 0xFF, NULL);
        bm = *copy;
    }
    WaitBlit();
    for(i = 0; i < m->depth; i++) planes[i] = (UBYTE *)bm->Planes[i];
    *rowBytes = bm->BytesPerRow;
    return TRUE;
}

/* Draws a part (source corners s, second ones exclusive) into the box at dx,
 * dy; only what is inside of the corners c (inclusive) */
static void DrawScaled(struct JavaBitMap *m, struct RastPort *rp, const jint *s, int dx, int dy, int dw, int dh, const jint *c, int mode) {
    int x1 = dx > c[0] ? dx : c[0], y1 = dy > c[1] ? dy : c[1];
    int x2 = dx + dw - 1 < c[2] ? dx + dw - 1 : c[2], y2 = dy + dh - 1 < c[3] ? dy + dh - 1 : c[3];
    int w = x2 - x1 + 1, rowBytes = ((w + 15) >> 4) << 1, planes = m->depth + (m->mask ? 1 : 0), rows = y2 - y1 + 1;
    int fromBytes, i, p;
    UBYTE *from[9], *mem;
    UWORD *xs;
    struct BitMap bm, *copy;
    ULONG size;
    BOOL shape = mode == DRAW_SHAPE;

    if(w <= 0 || rows <= 0) return;
    if(m->trueColour) {
        DrawTrue(m, rp, s, dx, dy, dw, dh, c, mode);
        return;
    }
    xs = AllocVec(w << 1, MEMF_ANY);
    if(!xs) return;
    for(i = 0; i < w; i++) xs[i] = Source(x1 - dx + i, dw, s[0], s[2]);
    mem = BandMemory(rowBytes, planes, &rows, &size);
    if(mem) {
        if(ReadablePlanes(m, from, &fromBytes, &copy)) {
            ULONG plane = UMUL16(rowBytes, rows);
            if(m->mask) from[m->depth] = m->mask;
            InitBitMap(&bm, m->depth, rowBytes << 3, rows);
            for(p = 0; p < m->depth; p++) bm.Planes[p] = (PLANEPTR)(mem + plane * p);
            while(y1 <= y2) {
                int n = 0, before = -1;
                for(; n < rows && y1 + n <= y2; n++) {
                    int line = Source(y1 - dy + n, dh, s[1], s[3]);
                    UBYTE *to = mem + UMUL16(n, rowBytes);
                    for(p = 0; p < planes; p++, to += plane) {
                        const UBYTE *row = from[p] + UMUL16(line, fromBytes);
                        const UWORD *at = xs;
                        UWORD *d = (UWORD *)to;
                        if(line == before) {
                            // The same as the row above
                            CopyRows(to, 0, to - rowBytes, 0, rowBytes >> 1, 1);
                            continue;
                        }
                        for(i = w; i > 0; i -= 16) {
                            ULONG v = 0;
                            int k = i < 16 ? i : 16, rest = 16 - k;
                            for(; k > 0; k--) {
                                int sx = *at++;
                                v <<= 1;
                                if(row[sx >> 3] & (0x80 >> (sx & 7))) v |= 1;
                            }
                            *d++ = v << rest;
                        }
                    }
                    before = line;
                }
                Blit(&bm, m->mask ? mem + plane * m->depth : NULL, 0, 0, rp, x1, y1, w, n, shape);
                WaitBlit();
                y1 += n;
            }
            if(copy) FreeBitMap(copy);
        }
        FreeMem(mem, size);
    }
    FreeVec(xs);
}

/* For the lists of commands (drawlist.c) */
void JamintDrawPicture(APTR picture, struct RastPort *rp, const LONG *box, const LONG *clip) {
    struct JavaBitMap *m = picture;
    int x = box[4], y = box[5], w = box[6], h = box[7], x1 = x, y1 = y, x2 = x + w - 1, y2 = y + h - 1;

    if(box[2] - box[0] != w || box[3] - box[1] != h) {
        jint s[4], c[4];
        int i;
        for(i = 0; i < 4; i++) {
            s[i] = box[i];
            c[i] = clip[i];
        }
        DrawScaled(m, rp, s, x, y, w, h, c, DRAW_PIXELS);
        return;
    }
    if(x1 < clip[0]) x1 = clip[0];
    if(y1 < clip[1]) y1 = clip[1];
    if(x2 > clip[2]) x2 = clip[2];
    if(y2 > clip[3]) y2 = clip[3];
    if(x1 <= x2 && y1 <= y2) DrawPicture(m, rp, box[0] + x1 - x, box[1] + y1 - y, x1, y1, x2 - x1 + 1, y2 - y1 + 1, DRAW_PIXELS);
}

/* ----- native methods ----- */

/**
 * This method makes an empty picture
 *
 * Class:   de_jamiga_int_BitMap
 * Method:  nativeCreate
 * Type:    (II)I
 *
 * @param env (JNIEnv *) the environment
 * @param clazz (jclass) the BitMap class
 * @param width (jint)
 * @param height (jint)
 * @return a pointer for the other methods, 0 when out of memory
 */
JNIEXPORT jint JNICALL Java_de_jamiga_intuition_BitMap_nativeCreate(JNIEnv *env, jclass clazz, jint width, jint height) {
    struct JavaBitMap *m = NewPicture(width, height);
    if(m) Remember(m);
    return (jint)m;
}

/**
 * This method makes a picture that a program can draw into
 *
 * Class:   de_jamiga_int_BitMap
 * Method:  nativeCreateOffscreen
 * Type:    (IIZ)I
 *
 * @param env (JNIEnv *) the environment
 * @param clazz (jclass) the BitMap class
 * @param width (jint)
 * @param height (jint)
 * @param masked (jboolean) with transparent parts
 * @return a pointer for the other methods, 0 when out of memory
 */
JNIEXPORT jint JNICALL Java_de_jamiga_intuition_BitMap_nativeCreateOffscreen(JNIEnv *env, jclass clazz, jint width, jint height, jboolean masked) {
    struct JavaBitMap *m = NewBitMap(width, height);
    struct BitMap *friend;
    ULONG depth;

    if(!m) return 0;
    friend = penScreen->RastPort.BitMap;
    depth = GetBitMapAttr(friend, BMA_DEPTH);
    // The blitter needs planes and a mask of the same layout; one with more
    // colours is only like the screen's with BMF_MINPLANES on MorphOS
    // (in true colours, DrawTrue() does without the blitter)
    m->bitMap = masked && !m->trueColour ? AllocBitMap(width, height, depth > 8 ? 8 : depth, BMF_CLEAR, NULL) : AllocBitMap(width, height, depth, depth > 8 ? BMF_CLEAR | BMF_MINPLANES : BMF_CLEAR, friend);
    if(m->bitMap) m->layerInfo = NewLayerInfo();
    if(m->layerInfo) m->layer = CreateUpfrontLayer(m->layerInfo, m->bitMap, 0, 0, width - 1, height - 1, LAYERSIMPLE, NULL);
    if(m->layer && masked) {
        m->maskMap = AllocBitMap(width, height, 1, BMF_CLEAR, NULL);
        if(m->maskMap) m->maskInfo = NewLayerInfo();
        if(m->maskInfo) m->maskLayer = CreateUpfrontLayer(m->maskInfo, m->maskMap, 0, 0, width - 1, height - 1, LAYERSIMPLE, NULL);
        if(m->maskLayer) {
            m->mask = (UBYTE *)m->maskMap->Planes[0];
            SetFont(m->maskLayer->rp, GfxBase->DefaultFont);
            SetDrMd(m->maskLayer->rp, JAM1);
        }
    }
    if(!m->layer || (masked && !m->maskLayer)) {
        FreeBitMapMemory(m);
        return 0;
    }
    SetFont(m->layer->rp, GfxBase->DefaultFont);
    SetDrMd(m->layer->rp, JAM1);
    Remember(m);
    return (jint)m;
}

/**
 * This method frees a picture
 *
 * Class:   de_jamiga_int_BitMap
 * Method:  nativeFree
 * Type:    (I)V
 */
JNIEXPORT void JNICALL Java_de_jamiga_intuition_BitMap_nativeFree(JNIEnv *env, jclass clazz, jint ptr) {
    struct JavaBitMap *m = (struct JavaBitMap *)ptr;
    ObtainSemaphore(&lock);
    Remove((struct Node *)&m->node);
    ReleaseSemaphore(&lock);
    FreeBitMapMemory(m);
}

/**
 * This method returns the RastPort of an offscreen picture or of its mask
 *
 * Class:   de_jamiga_int_BitMap
 * Method:  nativeRastPort
 * Type:    (IZ)I
 */
JNIEXPORT jint JNICALL Java_de_jamiga_intuition_BitMap_nativeRastPort(JNIEnv *env, jclass clazz, jint ptr, jboolean mask) {
    struct JavaBitMap *m = (struct JavaBitMap *)ptr;
    if(mask) return m->maskLayer ? (jint)m->maskLayer->rp : 0;
    return m->layer ? (jint)m->layer->rp : 0;
}

/* Only the size of a file */
static BOOL SizeOnly(struct ImageSink *sink, int width, int height) {
    jint *size = (jint *)(sink + 1);
    size[0] = width;
    size[1] = height;
    return FALSE;
}

/**
 * This method finds out the size of a picture file
 *
 * Class:   de_jamiga_int_BitMap
 * Method:  nativeSize
 * Type:    ([BI[I)Z
 *
 * @param env (JNIEnv *) the environment
 * @param clazz (jclass) the BitMap class
 * @param data (jbyteArray) the file
 * @param length (jint) its length
 * @param size (jintArray) receives width and height
 * @return false when it is no picture that can be shown
 */
JNIEXPORT jboolean JNICALL Java_de_jamiga_intuition_BitMap_nativeSize(JNIEnv *env, jclass clazz, jbyteArray data, jint length, jintArray size) {
    struct { struct ImageSink sink; jint size[2]; } s;
    jbyte *bytes = (*env)->GetByteArrayElements(env, data, NULL);
    int result;

    if(!bytes) return JNI_FALSE;
    s.sink.size = SizeOnly;
    s.sink.row = NULL;
    result = ImgDecode((const UBYTE *)bytes, length, &s.sink);
    (*env)->ReleaseByteArrayElements(env, data, bytes, 0);
    if(result != IMG_STOPPED) return JNI_FALSE;
    (*env)->SetIntArrayRegion(env, size, 0, 2, s.size);
    return JNI_TRUE;
}

struct PictureSink {
    struct ImageSink sink;
    struct JavaBitMap *m;
    BOOL smooth;
    ULONG *pixels;
    ULONG size;				// of pixels
    int width, height;
};

static BOOL PictureSize(struct ImageSink *sink, int width, int height) {
    struct PictureSink *s = (struct PictureSink *)sink;
    if(s->pixels && (width > 0x7FFF || height > 0x7FFF || UMUL16(width, height) != s->size)) s->pixels = NULL;
    s->width = width;
    return StartLoading(s->m, width, height, s->smooth);
}

static void PixelsRow(struct ImageSink *sink, int y, ULONG *argb) {
    struct PictureSink *s = (struct PictureSink *)sink;
    CopyMemQuick(argb, s->pixels + UMUL16(y, s->width), s->width << 2);
}

static void PictureRow(struct ImageSink *sink, int y, ULONG *argb) {
    struct PictureSink *s = (struct PictureSink *)sink;
    if(s->pixels) PixelsRow(sink, y, argb);
    LoadRow(s->m, 0, y, s->m->loader->srcWidth, argb);
}

/**
 * This method loads a picture file
 *
 * Class:   de_jamiga_int_BitMap
 * Method:  nativeDecode
 * Type:    (I[BIZ[I)I
 *
 * @param env (JNIEnv *) the environment
 * @param clazz (jclass) the BitMap class
 * @param ptr (jint) the picture; the file is scaled to its size
 * @param data (jbyteArray) the file
 * @param length (jint) its length
 * @param smooth (jboolean) mean values when it gets smaller
 * @param pixels (jintArray) receives the colours as well if it has the
 *        size of the file, may be NULL
 * @return IMG_OK, IMG_ERROR, IMG_NO_MEMORY
 */
JNIEXPORT jint JNICALL Java_de_jamiga_intuition_BitMap_nativeDecode(JNIEnv *env, jclass clazz, jint ptr, jbyteArray data, jint length, jboolean smooth, jintArray pixels) {
    struct PictureSink s;
    jbyte *bytes = (*env)->GetByteArrayElements(env, data, NULL);
    jint *array;
    int result;

    if(!bytes) return IMG_ERROR;
    s.sink.size = PictureSize;
    s.sink.row = PictureRow;
    s.m = (struct JavaBitMap *)ptr;
    s.smooth = smooth;
    array = pixels ? (*env)->GetIntArrayElements(env, pixels, NULL) : NULL;
    s.pixels = (ULONG *)array;
    if(array) s.size = (*env)->GetArrayLength(env, pixels);
    result = ImgDecode((const UBYTE *)bytes, length, &s.sink);
    if(array) (*env)->ReleaseIntArrayElements(env, pixels, array, 0);
    (*env)->ReleaseByteArrayElements(env, data, bytes, 0);
    FreeLoader(s.m);
    return result == IMG_STOPPED ? IMG_NO_MEMORY : result;
}

static BOOL PixelsSize(struct ImageSink *sink, int width, int height) {
    struct PictureSink *s = (struct PictureSink *)sink;
    return width == s->width && height == s->height;
}

/**
 * This method returns the colours of a picture file as they are, for
 * image filters and java.awt.image.PixelGrabber
 *
 * Class:   de_jamiga_int_BitMap
 * Method:  nativeDecodePixels
 * Type:    ([BI[III)Z
 *
 * @param env (JNIEnv *) the environment
 * @param clazz (jclass) the BitMap class
 * @param data (jbyteArray) the file
 * @param length (jint) its length
 * @param pixels (jintArray) receives width * height times 0xAARRGGBB
 * @param width (jint) the size from nativeSize()
 * @param height (jint)
 */
JNIEXPORT jboolean JNICALL Java_de_jamiga_intuition_BitMap_nativeDecodePixels(JNIEnv *env, jclass clazz, jbyteArray data, jint length, jintArray pixels, jint width, jint height) {
    struct PictureSink s;
    jbyte *bytes;
    int result = IMG_ERROR;

    if((*env)->GetArrayLength(env, pixels) < (jint)UMUL16(width, height)) return JNI_FALSE;
    bytes = (*env)->GetByteArrayElements(env, data, NULL);
    s.pixels = (ULONG *)(*env)->GetIntArrayElements(env, pixels, NULL);
    if(bytes && s.pixels) {
        s.sink.size = PixelsSize;
        s.sink.row = PixelsRow;
        s.width = width;
        s.height = height;
        result = ImgDecode((const UBYTE *)bytes, length, &s.sink);
    }
    if(s.pixels) (*env)->ReleaseIntArrayElements(env, pixels, (jint *)s.pixels, 0);
    if(bytes) (*env)->ReleaseByteArrayElements(env, data, bytes, 0);
    return result == IMG_OK ? JNI_TRUE : JNI_FALSE;
}

/**
 * This method tells how much memory the Amiga has left.
 * (Runtime.freeMemory() only knows the limit of the Java heap.)
 *
 * Class:   de_jamiga_int_BitMap
 * Method:  nativeAvailable
 * Type:    ()I
 */
JNIEXPORT jint JNICALL Java_de_jamiga_intuition_BitMap_nativeAvailable(JNIEnv *env, jclass clazz) {
    ULONG n = AvailMem(MEMF_ANY);
    return n > 0x7FFFFFFF ? 0x7FFFFFFF : n;
}

/**
 * This method looks for the frames of an animated GIF
 *
 * Class:   de_jamiga_int_BitMap
 * Method:  nativeFrames
 * Type:    ([BI[I)I
 *
 * @param env (JNIEnv *) the environment
 * @param clazz (jclass) the BitMap class
 * @param data (jbyteArray) the file
 * @param length (jint) its length
 * @param info (jintArray) receives how often they are shown (0: for ever)
 *                         and whether nativeNextFrame() needs "saved"
 * @return their number, 0 when it is not a GIF
 */
JNIEXPORT jint JNICALL Java_de_jamiga_intuition_BitMap_nativeFrames(JNIEnv *env, jclass clazz, jbyteArray data, jint length, jintArray info) {
    jbyte *bytes = (*env)->GetByteArrayElements(env, data, NULL);
    int frames, loops;
    BOOL restores;
    jint values[2];

    if(!bytes) return 0;
    frames = ImgGifFrames((const UBYTE *)bytes, length, &loops, &restores);
    (*env)->ReleaseByteArrayElements(env, data, bytes, 0);
    values[0] = loops;
    values[1] = restores;
    (*env)->SetIntArrayRegion(env, info, 0, 2, values);
    return frames;
}

/**
 * This method draws the next frame of an animated GIF over the one before
 *
 * Class:   de_jamiga_int_BitMap
 * Method:  nativeNextFrame
 * Type:    ([BI[I[I[III)I
 *
 * @param env (JNIEnv *) the environment
 * @param clazz (jclass) the BitMap class
 * @param data (jbyteArray) the file
 * @param length (jint) its length
 * @param state (jintArray) a struct GifState
 * @param canvas (jintArray) width * height times 0xAARRGGBB
 * @param saved (jintArray) the same size, may be NULL
 * @param width (jint) the size from nativeSize()
 * @param height (jint)
 * @return IMG_OK, IMG_ERROR (no more frames) or IMG_NO_MEMORY
 */
JNIEXPORT jint JNICALL Java_de_jamiga_intuition_BitMap_nativeNextFrame(JNIEnv *env, jclass clazz, jbyteArray data, jint length, jintArray state, jintArray canvas, jintArray saved, jint width, jint height) {
    struct GifState s;
    jint size = UMUL16(width, height), *pixels, *old = NULL;
    jbyte *bytes;
    int result = IMG_ERROR;

    if((*env)->GetArrayLength(env, canvas) < size || (saved && (*env)->GetArrayLength(env, saved) < size)) return IMG_ERROR;
    (*env)->GetIntArrayRegion(env, state, 0, sizeof(s) / sizeof(jint), (jint *)&s);
    if((*env)->ExceptionOccurred(env)) return IMG_ERROR;
    bytes = (*env)->GetByteArrayElements(env, data, NULL);
    pixels = (*env)->GetIntArrayElements(env, canvas, NULL);
    if(saved) old = (*env)->GetIntArrayElements(env, saved, NULL);
    if(bytes && pixels) result = ImgGifNext((const UBYTE *)bytes, length, &s, (ULONG *)pixels, (ULONG *)old, width, height);
    if(old) (*env)->ReleaseIntArrayElements(env, saved, old, 0);
    if(pixels) (*env)->ReleaseIntArrayElements(env, canvas, pixels, 0);
    if(bytes) (*env)->ReleaseByteArrayElements(env, data, bytes, 0);
    if(result == IMG_OK) (*env)->SetIntArrayRegion(env, state, 0, sizeof(s) / sizeof(jint), (jint *)&s);
    return result;
}

/**
 * This method makes a picture look like another one of the same size;
 * neither of them is offscreen
 *
 * Class:   de_jamiga_int_BitMap
 * Method:  nativeCopy
 * Type:    (II)Z
 *
 * @param env (JNIEnv *) the environment
 * @param clazz (jclass) the BitMap class
 * @param ptr (jint) the picture
 * @param from (jint) the other one
 * @return false when out of memory
 */
JNIEXPORT jboolean JNICALL Java_de_jamiga_intuition_BitMap_nativeCopy(JNIEnv *env, jclass clazz, jint ptr, jint from) {
    struct JavaBitMap *m = (struct JavaBitMap *)ptr, *f = (struct JavaBitMap *)from;

    if(m->argb && f->argb && m->width == f->width && m->height == f->height) {
        CopyMemQuick(f->argb, m->argb, UMUL16(m->width, m->height) << 2);
        m->open = f->open;
        return JNI_TRUE;
    }
    if(!m->planes || !f->planes || m->size != f->size || m->rowBytes != f->rowBytes) return JNI_FALSE;
    if(f->mask) {
        if(!NeedMask(m)) return JNI_FALSE;
        CopyMem(f->mask, m->mask, f->planeSize);
    }
    else if(m->mask) {
        FreeVec(m->mask);
        m->mask = NULL;
    }
    CopyMem(f->planes, m->planes, f->size);
    return JNI_TRUE;
}

struct ByteSink {
    struct ImageSink sink;
    UBYTE *out;
    LONG x, y, stepX, stepY, w, h, scan, stride, red, green, blue, alpha;	// box
    LONG next, left;			// the next row that is wanted, how many
};

static BOOL BytesSize(struct ImageSink *sink, int width, int height) {
    struct ByteSink *s = (struct ByteSink *)sink;
    return s->x + UMUL16(s->w - 1, s->stepX) < width && s->y + UMUL16(s->h - 1, s->stepY) < height;
}

static void BytesRow(struct ImageSink *sink, int y, ULONG *argb) {
    struct ByteSink *s = (struct ByteSink *)sink;
    UBYTE *g;
    LONG n = s->w, stepX = s->stepX, stride = s->stride, red, blue, alpha;

    if(y != s->next || !s->left) return;
    argb += s->x;
    g = s->out + s->green;
    if(s->red < 0) for(; n > 0; n--, argb += stepX, g += stride) *g = *argb >> 8;
    else {
	red = s->red - s->green;
	blue = s->blue - s->green;
	if(s->alpha < 0) for(; n > 0; n--, argb += stepX, g += stride) {
	    ULONG c = *argb;
	    g[blue] = c;
	    c >>= 8;
	    *g = c;
	    c >>= 8;
	    g[red] = c;
	}
	else for(alpha = s->alpha - s->green; n > 0; n--, argb += stepX, g += stride) {
	    ULONG c = *argb;
	    g[blue] = c;
	    c >>= 8;
	    *g = c;
	    c >>= 8;
	    g[red] = c;
	    c >>= 8;
	    g[alpha] = c;
	}
    }
    s->out += s->scan;
    s->next += s->stepY;
    s->left--;
}

/**
 * This method puts a part of a picture file into the array of a program
 *
 * Class:   de_jamiga_int_BitMap
 * Method:  nativeDecodeBytes
 * Type:    ([BI[B[I)I
 *
 * @param env (JNIEnv *) the environment
 * @param clazz (jclass) the BitMap class
 * @param data (jbyteArray) the file
 * @param length (jint) its length
 * @param out (jbyteArray) receives the colours
 * @param box (jintArray) see BitMap.decodeBytes(); each row and pixel in it
 *        must be inside of out
 * @return IMG_OK, IMG_ERROR, IMG_NO_MEMORY
 */
JNIEXPORT jint JNICALL Java_de_jamiga_intuition_BitMap_nativeDecodeBytes(JNIEnv *env, jclass clazz, jbyteArray data, jint length, jbyteArray out, jintArray box) {
    struct ByteSink s;
    jbyte *bytes;
    LONG size = (*env)->GetArrayLength(env, out), last;
    int i, result = IMG_ERROR;

    if((*env)->GetArrayLength(env, box) != 12 || (*env)->GetArrayLength(env, data) < length) return IMG_ERROR;
    (*env)->GetIntArrayRegion(env, box, 0, 12, (jint *)&s.x);
    if(s.x < 0 || s.y < 0 || s.stepX < 1 || s.stepY < 1 || s.w < 1 || s.h < 1 || s.stride < 1 || s.stride > 0x7FFF ||
       s.x > 0x7FFF || s.y > 0x7FFF || s.stepX > 0x7FFF || s.stepY > 0x7FFF || s.w > 0x7FFF || s.h > 0x7FFF || s.scan < 0 || s.scan > size) return IMG_ERROR;
    // The distances are small, so nothing gets too large here
    last = UMUL16(s.w - 1, s.stride);
    for(i = 1; i < s.h; i++) if((last += s.scan) > size) return IMG_ERROR;
    for(i = 0; i < 4; i++) {
	LONG at = (&s.red)[i];
	if(at < 0 ? i == 1 : at >= size - last) return IMG_ERROR;
    }
    if((s.red < 0) != (s.blue < 0)) return IMG_ERROR;
    bytes = (*env)->GetByteArrayElements(env, data, NULL);
    s.out = (UBYTE *)(*env)->GetByteArrayElements(env, out, NULL);
    if(bytes && s.out) {
	UBYTE *start = s.out;
	s.sink.size = BytesSize;
	s.sink.row = BytesRow;
	s.next = s.y;
	s.left = s.h;
	result = ImgDecode((const UBYTE *)bytes, length, &s.sink);
	s.out = start;
    }
    if(s.out) (*env)->ReleaseByteArrayElements(env, out, (jbyte *)s.out, 0);
    if(bytes) (*env)->ReleaseByteArrayElements(env, data, bytes, 0);
    return result == IMG_STOPPED ? IMG_ERROR : result;
}

/**
 * This method prepares a picture for nativePixels()
 *
 * Class:   de_jamiga_int_BitMap
 * Method:  nativeStart
 * Type:    (IIIZ)Z
 *
 * @param env (JNIEnv *) the environment
 * @param clazz (jclass) the BitMap class
 * @param ptr (jint) the picture
 * @param width (jint) the size of the pixels; they are scaled to its size
 * @param height (jint)
 * @param smooth (jboolean) mean values when it gets smaller
 * @return false when out of memory
 */
JNIEXPORT jboolean JNICALL Java_de_jamiga_intuition_BitMap_nativeStart(JNIEnv *env, jclass clazz, jint ptr, jint width, jint height, jboolean smooth) {
    struct JavaBitMap *m = (struct JavaBitMap *)ptr;
    FreeLoader(m);
    if(StartLoading(m, width, height, smooth)) return JNI_TRUE;
    FreeLoader(m);
    return JNI_FALSE;
}

/**
 * This method ends what nativeStart() has begun
 *
 * Class:   de_jamiga_int_BitMap
 * Method:  nativeFinish
 * Type:    (I)V
 */
JNIEXPORT void JNICALL Java_de_jamiga_intuition_BitMap_nativeFinish(JNIEnv *env, jclass clazz, jint ptr) {
    FreeLoader((struct JavaBitMap *)ptr);
}

/**
 * This method puts a rectangle of pixels into a picture
 *
 * Class:   de_jamiga_int_BitMap
 * Method:  nativePixels
 * Type:    (IIIII[I[B[III)V
 *
 * @param env (JNIEnv *) the environment
 * @param clazz (jclass) the BitMap class
 * @param ptr (jint) the picture
 * @param x (jint) the rectangle
 * @param y (jint)
 * @param w (jint)
 * @param h (jint)
 * @param colours (jintArray) 0xAARRGGBB for each pixel, or NULL
 * @param indices (jbyteArray) otherwise: a palette index for each pixel
 * @param palette (jintArray) 256 times 0xAARRGGBB
 * @param offset (jint) where the pixels start in their array
 * @param scan (jint) how far the next row is
 */
JNIEXPORT void JNICALL Java_de_jamiga_intuition_BitMap_nativePixels(JNIEnv *env, jclass clazz, jint ptr, jint x, jint y, jint w, jint h, jintArray colours, jbyteArray indices, jintArray palette, jint offset, jint scan) {
    struct JavaBitMap *m = (struct JavaBitMap *)ptr;
    jint length = (*env)->GetArrayLength(env, colours ? (jarray)colours : (jarray)indices);

    if(!m->loader || w <= 0 || h <= 0) return;
    if(offset < 0 || scan < 0 || offset + (h - 1) * scan + w > length) {
        (*env)->ThrowNew(env, (*env)->FindClass(env, "java/lang/ArrayIndexOutOfBoundsException"), "pixels");
        return;
    }
    if(colours) {
        jint *p = (*env)->GetIntArrayElements(env, colours, NULL), *s = p + offset;
        if(!p) return;
        for(; h > 0; h--, y++, s += scan) LoadRow(m, x, y, w, (ULONG *)s);
        (*env)->ReleaseIntArrayElements(env, colours, p, 0);
    }
    else {
        ULONG *line = AllocVec(w << 2, MEMF_ANY);
        jint *table = AllocVec(256 << 2, MEMF_ANY);
        jbyte *p = (*env)->GetByteArrayElements(env, indices, NULL), *s = p + offset;
        if(line && table && p) {
            (*env)->GetIntArrayRegion(env, palette, 0, 256, table);
            for(; h > 0; h--, y++, s += scan) {
                int i;
                for(i = 0; i < w; i++) line[i] = table[(UBYTE)s[i]];
                LoadRow(m, x, y, w, line);
            }
        }
        if(p) (*env)->ReleaseByteArrayElements(env, indices, p, 0);
        if(table) FreeVec(table);
        if(line) FreeVec(line);
    }
}

/**
 * This method draws a part of a picture
 *
 * Class:   de_jamiga_int_BitMap
 * Method:  nativeDraw
 * Type:    (IIIIIIIII)V
 *
 * @param env (JNIEnv *) the environment
 * @param clazz (jclass) the BitMap class
 * @param ptr (jint) the picture
 * @param rastPort (jint) where to draw
 * @param sx (jint) the part of the picture
 * @param sy (jint)
 * @param dx (jint) its place in the RastPort
 * @param dy (jint)
 * @param w (jint)
 * @param h (jint)
 * @param mode (jint) see DRAW_PIXELS
 */
JNIEXPORT void JNICALL Java_de_jamiga_intuition_BitMap_nativeDraw(JNIEnv *env, jclass clazz, jint ptr, jint rastPort, jint sx, jint sy, jint dx, jint dy, jint w, jint h, jint mode) {
    DrawPicture((struct JavaBitMap *)ptr, (struct RastPort *)rastPort, sx, sy, dx, dy, w, h, mode);
}

/**
 * This method draws a part of a picture in another size
 *
 * Class:   de_jamiga_int_BitMap
 * Method:  nativeDrawScaled
 * Type:    (II[II)V
 *
 * @param env (JNIEnv *) the environment
 * @param clazz (jclass) the BitMap class
 * @param ptr (jint) the picture
 * @param rastPort (jint) where to draw
 * @param box (jintArray) x1, y1, x2, y2 in the picture (x2, y2 exclusive;
 *                        x2 < x1: mirrored), x, y, width, height in the
 *                        RastPort, x1, y1, x2, y2 to clip to (inclusive)
 * @param mode (jint) see DRAW_PIXELS
 */
JNIEXPORT void JNICALL Java_de_jamiga_intuition_BitMap_nativeDrawScaled(JNIEnv *env, jclass clazz, jint ptr, jint rastPort, jintArray box, jint mode) {
    jint b[12];
    (*env)->GetIntArrayRegion(env, box, 0, 12, b);
    if((*env)->ExceptionOccurred(env)) return;
    DrawScaled((struct JavaBitMap *)ptr, (struct RastPort *)rastPort, b, b[4], b[5], b[6], b[7], b + 8, mode);
}

/**
 * This method reads the colours of a picture as it is on the screen
 *
 * Class:   de_jamiga_int_BitMap
 * Method:  nativeGetPixels
 * Type:    (I[I)Z
 *
 * @param env (JNIEnv *) the environment
 * @param clazz (jclass) the BitMap class
 * @param ptr (jint) the picture
 * @param pixels (jintArray) receives width * height times 0xAARRGGBB
 */
JNIEXPORT jboolean JNICALL Java_de_jamiga_intuition_BitMap_nativeGetPixels(JNIEnv *env, jclass clazz, jint ptr, jintArray pixels) {
    struct JavaBitMap *m = (struct JavaBitMap *)ptr;
    UBYTE *planes[8];
    int rowBytes, x, y, p;
    struct BitMap *copy;
    jint *colours, *out, *d;

    if((*env)->GetArrayLength(env, pixels) < (jint)UMUL16(m->width, m->height)) return JNI_FALSE;
    if(m->trueColour) {
        BOOL ok = FALSE;
        out = (*env)->GetIntArrayElements(env, pixels, NULL);
        if(out) {
            ok = GetPart(m, 0, 0, m->width, m->height, (ULONG *)out);
            (*env)->ReleaseIntArrayElements(env, pixels, out, 0);
        }
        return ok ? JNI_TRUE : JNI_FALSE;
    }
    colours = AllocVec(256 << 2, MEMF_ANY | MEMF_CLEAR);
    if(!colours) return JNI_FALSE;
    if(!ReadablePlanes(m, planes, &rowBytes, &copy)) {
        FreeVec(colours);
        return JNI_FALSE;
    }
    ScreenColours(colours);
    out = d = (*env)->GetIntArrayElements(env, pixels, NULL);
    if(out) {
        for(y = 0; y < m->height; y++) {
            ULONG row = UMUL16(y, rowBytes);
            for(x = 0; x < m->width; x++) {
                ULONG at = row + (x >> 3);
                int bit = 0x80 >> (x & 7), pen = 0;
                for(p = 0; p < m->depth; p++) if(planes[p][at] & bit) pen |= 1 << p;
                *d++ = m->mask && !(m->mask[UMUL16(y, m->bitMap ? rowBytes : m->rowBytes) + (x >> 3)] & bit) ? 0 : colours[pen];
            }
        }
        (*env)->ReleaseIntArrayElements(env, pixels, out, 0);
    }
    if(copy) FreeBitMap(copy);
    FreeVec(colours);
    return out ? JNI_TRUE : JNI_FALSE;
}

/**
 * This method returns the colours of the Workbench screen
 *
 * Class:   de_jamiga_int_BitMap
 * Method:  nativeScreenColours
 * Type:    ([I)I
 *
 * @param env (JNIEnv *) the environment
 * @param clazz (jclass) the BitMap class
 * @param colours (jintArray) receives up to 256 times 0xFFRRGGBB
 * @return the depth of the screen
 */
JNIEXPORT jint JNICALL Java_de_jamiga_intuition_BitMap_nativeScreenColours(JNIEnv *env, jclass clazz, jintArray colours) {
    jint *buf = AllocVec(256 << 2, MEMF_ANY | MEMF_CLEAR);
    int depth;
    if(!buf) return 0;
    depth = ScreenColours(buf);
    (*env)->SetIntArrayRegion(env, colours, 0, 256, buf);
    FreeVec(buf);
    return depth;
}

/**
 * This method tells whether pictures keep their colours, because the
 * Workbench screen has more than 256
 *
 * Class:   de_jamiga_int_BitMap
 * Method:  nativeTrueColour
 * Type:    ()Z
 */
JNIEXPORT jboolean JNICALL Java_de_jamiga_intuition_BitMap_nativeTrueColour(JNIEnv *env, jclass clazz) {
    struct Screen *scr = LockPubScreen(NULL);
    BOOL result;
    if(!scr) return JNI_FALSE;
    result = GetBitMapAttr(scr->RastPort.BitMap, BMA_DEPTH) > 8 && JamintHasTrueColour();
    UnlockPubScreen(NULL, scr);
    return result ? JNI_TRUE : JNI_FALSE;
}
