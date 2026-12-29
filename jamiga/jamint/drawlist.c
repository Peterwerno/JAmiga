/*
 * File:    jamiga/jamint/drawlist.c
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
 * RastPort.nativePaint(): draws a control from a list of commands
 *
 * A control (button, list, text field ...) is 5 to 25 small rectangles and
 * texts. Each of them used to be one native call and one call of
 * graphics.library, and those cost 1.4 to 6 ms each on a 14 MHz 68020 with
 * AROS however small the rectangle is. So the CPU now draws the control
 * into bitplanes of its own and one blit puts them into the window, which
 * does not flicker either.
 *
 * On screens with more than 8 planes (graphics cards), with colour fonts
 * and when chip memory is short, the commands are carried out one by one
 * with graphics.library. If there is a picture among them, that happens in
 * a bitmap of its own: an animation would flicker otherwise, because its
 * background is drawn first.
 *
 * No 32 bit multiplications and divisions here, see Mul16() (and gcc makes
 * one from a loop that adds up the same number).
 */

#include <proto/intuition.h>
#include <proto/graphics.h>
#include <graphics/gfxmacros.h>
#include <graphics/rastport.h>
#include <graphics/text.h>
#include <graphics/layers.h>
#include <proto/layers.h>
#include <proto/exec.h>

#include "jni.h"
#include "de_jamiga_int_RastPort.h"
#include "de_jamiga_int_BitMap.h"

extern struct SysBase *SysBase;
extern struct IntuitionBase *IntuitionBase;
extern struct GfxBase *GfxBase;
extern struct Library *LayersBase;

/* The list: a head and commands of five ints each. The same numbers are
 * in de/jamiga/intuition/DrawList.java. */
#define HEAD_ORIGIN_X	0	// the control in the RastPort
#define HEAD_ORIGIN_Y	1
#define HEAD_CLIP	2	// x1, y1, x2, y2 in the RastPort
#define HEAD_REGION	6	// x, y, width, height of the part to draw
#define HEAD_BACK	10	// pen for its background, -1: draw over what is there
#define HEAD_SIZE	11

#define COMMAND_SIZE	5	// command and pens, then x, y, width, height
#define CMD_FILL	1
#define CMD_BEVEL	2	// pen: left and top, pen2: right and bottom
#define CMD_TEXT	3	// takes the next string
#define CMD_LINE	4	// x1, y1, x2, y2
#define CMD_GHOST	5	// dots over a disabled control
#define CMD_CLIP	6	// limits the commands that follow
#define CMD_ORIGIN	7	// the next control: x, y in the RastPort
#define CMD_FONT	8	// for the texts that follow: struct TextFont * (0: the window's), style
#define CMD_PICTURE	9	// takes two commands, see PICTURE_BOX

/* CMD_PICTURE: pointer, then x1, y1, x2, y2 in the picture, x, y, width, height */
#define PICTURE_BOX	2

#define TEXT_CENTER	1	// in the width (from the left otherwise)
#define TEXT_RIGHT	2
#define TEXT_MIDDLE	4	// in the height
#define TEXT_UNDERLINE	8	// the focus: a line below the text
#define TEXT_FIT	16	// leave out the characters that do not fit

/* The most chip memory to use at once; larger controls are drawn in bands */
#define MAX_PLANES	32768
#define MAX_DEPTH	8

/* What a list is drawn into: rows y1 - y2 of the window at a time.
 * x and y of planes start at (x1, y1). */
struct Canvas {
    struct RastPort *rp;
    struct TextFont *font;
    int style;			// FSF_BOLD and FSF_ITALIC that the font does not have itself
    UWORD *plane[MAX_DEPTH];	// plane[0] == NULL: use graphics.library
    int depth;
    int rowBytes;
    int x1, y1, x2, y2;		// the part to draw (RastPort coordinates)
    int cx1, cy1, cx2, cy2;	// the part CMD_CLIP leaves of it
    int left, top;		// what rp shows at 0, 0 (a bitmap of its own), else 0
    struct RastPort target;	// draws into the planes
};

static ULONG Mul16(UWORD a, UWORD b) {
    ULONG r = a;
#if defined(__mc68000__) || defined(__m68k__)
    __asm__("mulu.w %1,%0" : "+d"(r) : "d"(b));
#else
    r *= b;
#endif
    return r;
}

/* Every fourth pixel of a rectangle in one plane. The dots keep their
 * place in the window (x, y) when a part is drawn again. */
static void FillDots(UBYTE *row, int step, int rows, UWORD first, UWORD last, int words, int x, int y, BOOL set) {
    for(; rows > 0; rows--, y++, row += step) {
        UWORD *d = (UWORD *)row;
        UWORD m = (y & 1) ? 0x1111 : 0x4444;
        int i;
        m = (m << (x & 3)) | (m >> (4 - (x & 3)));
        for(i = 0; i <= words; i++, d++) {
            UWORD b = i == 0 ? m & first : i == words ? m & last : m;
            if(set) *d |= b;
            else *d &= ~b;
        }
    }
}

/* A rectangle (corners included); dots: only every fourth pixel */
static void Fill(struct Canvas *c, int pen, int x1, int y1, int x2, int y2, BOOL dots) {
    int p, words, rows, i, y;
    UWORD first, last;
    ULONG start;

    if(x1 < c->cx1) x1 = c->cx1;
    if(y1 < c->cy1) y1 = c->cy1;
    if(x2 > c->cx2) x2 = c->cx2;
    if(y2 > c->cy2) y2 = c->cy2;
    if(x1 > x2 || y1 > y2) return;

    if(!c->plane[0]) {
        SetAPen(c->rp, pen);
        RectFill(c->rp, x1, y1, x2, y2);
        return;
    }

    y = y1;
    x1 -= c->x1;
    x2 -= c->x1;
    y1 -= c->y1;
    rows = y2 - y + 1;
    first = 0xFFFF >> (x1 & 15);
    last = 0xFFFF << (15 - (x2 & 15));
    words = (x2 >> 4) - (x1 >> 4);
    if(words == 0) first &= last;
    start = Mul16(y1, c->rowBytes) + ((x1 >> 4) << 1);

    for(p = 0; p < c->depth; p++) {
        UBYTE *row = (UBYTE *)c->plane[p] + start;
        int step = c->rowBytes, n;
        if(dots) FillDots(row, step, rows, first, last, words, c->x1, y, (pen >> p) & 1);
        else if(words == 0) {
            // Upright lines and other small things
            UWORD f = first;
            if((pen >> p) & 1) for(n = rows; n > 0; n--, row += step) *(UWORD *)row |= f;
            else {
                f = ~f;
                for(n = rows; n > 0; n--, row += step) *(UWORD *)row &= f;
            }
        }
        else {
            BOOL set = (pen >> p) & 1;
            ULONG all = set ? 0xFFFFFFFF : 0;
            for(n = rows; n > 0; n--, row += step) {
                UWORD *d = (UWORD *)row;
                if(set) *d++ |= first;
                else *d++ &= ~first;
                i = words - 1;
                if(i & 1) *d++ = (UWORD)all;
                for(i >>= 1; i > 0; i--) {
                    *(ULONG *)d = all;
                    d += 2;
                }
                if(set) *d |= last;
                else *d &= ~last;
            }
        }
    }
}

static void Ghost(struct Canvas *c, int pen, int x1, int y1, int x2, int y2) {
    // The blitter reads the pattern, so it must be in chip memory
    static const UWORD dots[2] = { 0x4444, 0x1111 };
    UWORD *pattern;

    if(c->plane[0]) {
        Fill(c, pen, x1, y1, x2, y2, TRUE);
        return;
    }
    pattern = AllocVec(sizeof(dots), MEMF_CHIP);
    if(!pattern) return;
    pattern[0] = dots[0];
    pattern[1] = dots[1];
    SetAfPt(c->rp, pattern, 1);
    Fill(c, pen, x1, y1, x2, y2, FALSE);
    SetAfPt(c->rp, NULL, 0);
    WaitBlit();
    FreeVec(pattern);
}

/* A thin line, pixel by pixel: only for the arrows and check marks */
static void Line(struct Canvas *c, int pen, int x, int y, int x2, int y2) {
    int dx = x2 > x ? x2 - x : x - x2, dy = y2 > y ? y2 - y : y - y2;
    int sx = x2 > x ? 1 : -1, sy = y2 > y ? 1 : -1, e = dx - dy, e2;

    while(TRUE) {
        if(!c->plane[0]) Fill(c, pen, x, y, x, y, FALSE);
        else if(x >= c->cx1 && x <= c->cx2 && y >= c->cy1 && y <= c->cy2) {
            int px = x - c->x1, p;
            ULONG at = Mul16(y - c->y1, c->rowBytes) + (px >> 3);
            UBYTE bit = 0x80 >> (px & 7);
            for(p = 0; p < c->depth; p++) {
                if((pen >> p) & 1) ((UBYTE *)c->plane[p])[at] |= bit;
                else ((UBYTE *)c->plane[p])[at] &= ~bit;
            }
        }
        if(x == x2 && y == y2) break;
        e2 = e << 1;
        if(e2 > -dy) {
            e -= dy;
            x += sx;
        }
        if(e2 < dx) {
            e += dx;
            y += sy;
        }
    }
}

/* The index of a character in the tables of the font */
static int GlyphIndex(struct TextFont *f, UBYTE ch) {
    if(ch < f->tf_LoChar || ch > f->tf_HiChar) return f->tf_HiChar - f->tf_LoChar + 1;
    return ch - f->tf_LoChar;
}

static int GlyphKern(struct TextFont *f, int g) {
    return f->tf_CharKern ? ((WORD *)f->tf_CharKern)[g] : 0;
}

/* How far a character moves the pen, as TextLength() */
static int GlyphWidth(struct TextFont *f, int g) {
    return (f->tf_CharSpace ? ((WORD *)f->tf_CharSpace)[g] : f->tf_XSize) + GlyphKern(f, g);
}

/* The rows row1 - row2 of a character with its left edge at x and its top at y */
static void GlyphRows(struct Canvas *c, int pen, int g, int x, int y, int row1, int row2) {
    struct TextFont *f = c->font;
    ULONG loc = ((ULONG *)f->tf_CharLoc)[g];
    int bit = loc >> 16, width = loc & 0xFFFF;

    if(y + row1 < c->cy1) row1 = c->cy1 - y;
    if(y + row2 > c->cy2) row2 = c->cy2 - y;
    if(row1 > row2) return;

    // up to 16 pixels at a time
    for(; width > 0; width -= 16, bit += 16, x += 16) {
        ULONG mask = width >= 16 ? 0xFFFF0000 : 0xFFFFFFFF << (32 - width);
        int shift = bit & 15, dx = x - c->x1, p, n, right;
        UBYTE *src;
        ULONG start;

        if(x > c->cx2) return;
        if(x < c->cx1) {
            if(c->cx1 - x >= 16) continue;
            mask &= 0xFFFF0000 >> (c->cx1 - x);
        }
        right = c->cx2 - x;
        if(right < 15) mask &= 0xFFFFFFFF << (31 - right);
        if(!mask) continue;

        src = (UBYTE *)f->tf_CharData + ((bit >> 4) << 1) + Mul16(row1, f->tf_Modulo);
        start = Mul16(y + row1 - c->y1, c->rowBytes);
        for(p = 0; p < c->depth; p++) {
            UBYTE *s = src, *d = (UBYTE *)c->plane[p] + start;
            int from = f->tf_Modulo, to = c->rowBytes;
            BOOL set = (pen >> p) & 1;
            // The bits in the upper half of a long word; the planes have a
            // spare word at the end of each row for the lower half
            if(dx >= 0) {
                int right16 = dx & 15;
                d += (dx >> 4) << 1;
                for(n = row2 - row1; n >= 0; n--, s += from, d += to) {
                    ULONG v = ((*(ULONG *)s << shift) & mask) >> right16;
                    if(!v) continue;
                    if(set) *(ULONG *)d |= v;
                    else *(ULONG *)d &= ~v;
                }
            }
            else {
                // starts left of the planes: mask has taken those bits
                for(n = row2 - row1; n >= 0; n--, s += from, d += to) {
                    ULONG v = ((*(ULONG *)s << shift) & mask) << -dx;
                    if(set) *(ULONG *)d |= v;
                    else *(ULONG *)d &= ~v;
                }
            }
        }
    }
}

/* One character in the style of the canvas, which looks the same as with
 * SetSoftStyle(): bold letters are drawn twice, slanted ones move by a pixel
 * every two rows. */
static void Glyph(struct Canvas *c, int pen, int g, int x, int y) {
    int last = c->font->tf_YSize - 1, row, next, dx;

    if(!(c->style & FSF_ITALIC)) {
        GlyphRows(c, pen, g, x, y, 0, last);
        if(c->style & FSF_BOLD) GlyphRows(c, pen, g, x + 1, y, 0, last);
        return;
    }
    for(row = 0; row <= last; row = next + 1) {
        dx = (c->font->tf_Baseline - row) >> 1;
        next = c->font->tf_Baseline - (dx << 1);
        if(next > last) next = last;
        GlyphRows(c, pen, g, x + dx, y, row, next);
        if(c->style & FSF_BOLD) GlyphRows(c, pen, g, x + dx + 1, y, row, next);
    }
}

/* A text in a box; underline: distance of the line from its bottom */
static void DrawText(struct Canvas *c, int pen, int flags, int underline, const jchar *s, int n,
                     int x, int y, int w, int h) {
    struct TextFont *f = c->font;
    int i, width = 0;

    for(i = 0; i < n; i++) {
        int cw = GlyphWidth(f, GlyphIndex(f, s[i] < 256 ? s[i] : '?'));
        if((flags & TEXT_FIT) && width + cw > w) break;
        width += cw;
    }
    n = i;
    if(flags & TEXT_CENTER) x += (w - width) / 2;
    else if(flags & TEXT_RIGHT) x += w - width;
    if(flags & TEXT_UNDERLINE) {
        int uy = y + h - underline, below = ((flags & TEXT_MIDDLE) ? y + (h - f->tf_YSize) / 2 : y) + f->tf_YSize;
        if(below < uy) uy = below;
        Fill(c, pen, x, uy, x + width - 1, uy, FALSE);
    }
    if(flags & TEXT_MIDDLE) y += (h - f->tf_YSize) / 2;
    if(y > c->cy2 || y + f->tf_YSize <= c->cy1) return;

    if(c->plane[0]) {
        for(i = 0; i < n && x <= c->cx2; i++) {
            int g = GlyphIndex(f, s[i] < 256 ? s[i] : '?');
            x += GlyphKern(f, g);
            Glyph(c, pen, g, x, y);
            x += f->tf_CharSpace ? ((WORD *)f->tf_CharSpace)[g] : f->tf_XSize;
        }
    }
    else {
        struct Region *region = NULL, *old = NULL;
        char buf[128];
        int done, k;

        if(x < c->cx1 || x + width - 1 > c->cx2 || y < c->cy1 || y + f->tf_YSize - 1 > c->cy2) {
            // Only partly in sight
            struct Rectangle rect;
            if(!c->rp->Layer || !LayersBase || !(region = NewRegion())) return;
            rect.MinX = c->cx1;
            rect.MinY = c->cy1;
            rect.MaxX = c->cx2;
            rect.MaxY = c->cy2;
            if(!OrRectRegion(region, &rect)) {
                DisposeRegion(region);
                return;
            }
            old = InstallClipRegion(c->rp->Layer, region);
        }
        SetAPen(c->rp, pen);
        Move(c->rp, x, y + f->tf_Baseline);
        for(done = 0; done < n; done += k) {
            k = n - done;
            if(k > (int)sizeof(buf)) k = sizeof(buf);
            for(i = 0; i < k; i++) buf[i] = s[done + i] < 256 ? (char)s[done + i] : '?';
            Text(c->rp, (CONST_STRPTR)buf, k);
        }
        if(region) {
            InstallClipRegion(c->rp->Layer, old);
            DisposeRegion(region);
        }
    }
}

/* A picture or a part of it, maybe in another size */
static void Picture(struct Canvas *c, const jint *cmd, int ox, int oy) {
    struct RastPort *rp = c->rp;
    LONG box[8], clip[4];
    int i;

    if(c->cx1 > c->cx2 || c->cy1 > c->cy2) return;
    for(i = 0; i < 8; i++) box[i] = cmd[PICTURE_BOX + i];
    clip[0] = c->cx1;
    clip[1] = c->cy1;
    clip[2] = c->cx2;
    clip[3] = c->cy2;
    if(c->plane[0]) {
        rp = &c->target;
        ox -= c->x1;
        oy -= c->y1;
        clip[0] -= c->x1;
        clip[1] -= c->y1;
        clip[2] -= c->x1;
        clip[3] -= c->y1;
    }
    box[4] += ox;
    box[5] += oy;
    JamintDrawPicture((APTR)cmd[1], rp, box, clip);
}

/* Is there a picture in the list? */
static BOOL HasPicture(const jint *list, int n) {
    const jint *cmd = list + HEAD_SIZE;
    for(; n > 0; n--, cmd += COMMAND_SIZE) if((cmd[0] & 0xFF) == CMD_PICTURE) return TRUE;
    return FALSE;
}

/* Carries out the commands for the rows c->y1 - c->y2 */
static void Commands(JNIEnv *env, struct Canvas *c, const jint *list, int n, jobjectArray texts) {
    int text = 0, ox = list[HEAD_ORIGIN_X] - c->left, oy = list[HEAD_ORIGIN_Y] - c->top;
    const jint *cmd = list + HEAD_SIZE;
    struct TextFont *font = c->font;

    c->cx1 = c->x1;
    c->cy1 = c->y1;
    c->cx2 = c->x2;
    c->cy2 = c->y2;
    if(list[HEAD_BACK] >= 0) Fill(c, list[HEAD_BACK], c->x1, c->y1, c->x2, c->y2, FALSE);

    for(; n > 0; n--, cmd += COMMAND_SIZE) {
        int pen = (cmd[0] >> 8) & 0xFF, pen2 = (cmd[0] >> 16) & 0xFF;
        int x = cmd[1] + ox, y = cmd[2] + oy, w = cmd[3], h = cmd[4];
        switch(cmd[0] & 0xFF) {
            case CMD_FILL:
                Fill(c, pen, x, y, x + w - 1, y + h - 1, FALSE);
                break;
            case CMD_BEVEL:
                Fill(c, pen, x, y, x + w - 2, y, FALSE);
                Fill(c, pen, x, y, x + 1, y + h - 1, FALSE);
                Fill(c, pen2, x + w - 2, y + 1, x + w - 1, y + h - 1, FALSE);
                Fill(c, pen2, x + 1, y + h - 1, x + w - 1, y + h - 1, FALSE);
                break;
            case CMD_TEXT: {
                jstring str;
                const jchar *chars;
                text++;
                // Nothing of its rows here (the next band or a clipped one)
                if(y > c->cy2 || (h > 0 && y + h <= c->cy1)) break;
                str = (jstring)(*env)->GetObjectArrayElement(env, texts, text - 1);
                chars = str ? (*env)->GetStringChars(env, str, NULL) : NULL;
                if(chars) {
                    DrawText(c, pen, pen2, (cmd[0] >> 24) & 0xFF, chars, (*env)->GetStringLength(env, str), x, y, w, h);
                    (*env)->ReleaseStringChars(env, str, chars);
                }
                break;
            }
            case CMD_LINE:
                Line(c, pen, x, y, w + ox, h + oy);
                break;
            case CMD_GHOST:
                Ghost(c, pen, x, y, x + w - 1, y + h - 1);
                break;
            case CMD_ORIGIN:
                ox = cmd[1] - c->left;
                oy = cmd[2] - c->top;
                break;
            case CMD_PICTURE:
                Picture(c, cmd, ox, oy);
                // it takes two
                cmd += COMMAND_SIZE;
                n--;
                break;
            case CMD_FONT:
                c->font = cmd[1] ? (struct TextFont *)cmd[1] : font;
                c->style = cmd[2];
                if(!c->plane[0]) {
                    SetFont(c->rp, c->font);
                    SetSoftStyle(c->rp, c->style, FSF_BOLD | FSF_ITALIC);
                }
                break;
            case CMD_CLIP:
                c->cx1 = x > c->x1 ? x : c->x1;
                c->cy1 = y > c->y1 ? y : c->y1;
                c->cx2 = x + w - 1 < c->x2 ? x + w - 1 : c->x2;
                c->cy2 = y + h - 1 < c->y2 ? y + h - 1 : c->y2;
                break;
        }
    }
    // The window's own font again
    if(!c->plane[0] && (c->font != font || c->style)) {
        SetFont(c->rp, font);
        SetSoftStyle(c->rp, 0, FSF_BOLD | FSF_ITALIC);
    }
    c->font = font;
    c->style = 0;
}

/* Carries out the commands in a bitmap like that of the window and copies
 * the result there. FALSE: no memory, nothing was drawn */
static BOOL PaintBuffered(JNIEnv *env, struct Canvas *c, const jint *list, int n, jobjectArray texts) {
    // Ghost() needs the same dots as in the window
    int left = c->x1 & ~15, top = c->y1 & ~1, w = c->x2 - c->x1 + 1, h = c->y2 - c->y1 + 1;
    struct RastPort *rp = c->rp;
    struct BitMap *bm;
    struct Layer_Info *info = NULL;
    struct Layer *layer = NULL;
    struct Canvas b = *c;

    if(!LayersBase) return FALSE;
    // Without BMF_MINPLANES, MorphOS makes one that is not like that of the
    // window, and ClipBlit() from there copies nothing
    bm = AllocBitMap(c->x2 - left + 1, c->y2 - top + 1, c->depth, BMF_MINPLANES, rp->BitMap);
    if(!bm) return FALSE;
    info = NewLayerInfo();
    // (a layer is needed to clip texts)
    if(info) layer = CreateUpfrontLayer(info, bm, 0, 0, c->x2 - left, c->y2 - top, LAYERSIMPLE, NULL);
    if(layer) {
        b.rp = layer->rp;
        b.left = left;
        b.top = top;
        b.x1 -= left;
        b.y1 -= top;
        b.x2 -= left;
        b.y2 -= top;
        SetFont(b.rp, c->font);
        SetDrMd(b.rp, JAM1);
        b.rp->TxSpacing = rp->TxSpacing;
        if(list[HEAD_BACK] < 0) ClipBlit(rp, c->x1, c->y1, b.rp, b.x1, b.y1, w, h, 0xC0);
        Commands(env, &b, list, n, texts);
        BltBitMapRastPort(bm, b.x1, b.y1, rp, c->x1, c->y1, w, h, 0xC0);
        WaitBlit();
        DeleteLayer(0, layer);
    }
    if(info) DisposeLayerInfo(info);
    FreeBitMap(bm);
    return layer != NULL;
}

/**
 * This method draws a control from a list of commands
 *
 * Class:   de_jamiga_int_RastPort
 * Method:  nativePaint
 * Type:    (I[II[Ljava/lang/String;)V
 *
 * @param env (JNIEnv *) the environment
 * @param clazz (jclass) the RastPort class
 * @param rastPortPtr (jint) a pointer to the rastport
 * @param list (jintArray) the head and the commands (see DrawList.java)
 * @param n (jint) the number of commands
 * @param texts (jobjectArray) the strings for the CMD_TEXT commands
 */
JNIEXPORT void JNICALL Java_de_jamiga_intuition_RastPort_nativePaint(JNIEnv *env, jclass clazz, jint rastPortPtr, jintArray list, jint n, jobjectArray texts) {
    struct RastPort *rp = (struct RastPort *)rastPortPtr;
    struct Canvas c;
    struct BitMap bm;
    jint *l;
    UBYTE *mem = NULL;
    ULONG planeSize = 0, size = 0;
    int width, bottom, band, x, y, i;

    if(!rp || !list || !texts) return;
    l = (*env)->GetIntArrayElements(env, list, NULL);
    if(!l) return;

    // What is in sight of the part to draw
    x = l[HEAD_ORIGIN_X] + l[HEAD_REGION];
    y = l[HEAD_ORIGIN_Y] + l[HEAD_REGION + 1];
    c.x1 = x > l[HEAD_CLIP] ? x : l[HEAD_CLIP];
    c.y1 = y > l[HEAD_CLIP + 1] ? y : l[HEAD_CLIP + 1];
    c.x2 = x + l[HEAD_REGION + 2] - 1;
    if(c.x2 > l[HEAD_CLIP + 2]) c.x2 = l[HEAD_CLIP + 2];
    bottom = y + l[HEAD_REGION + 3] - 1;
    if(bottom > l[HEAD_CLIP + 3]) bottom = l[HEAD_CLIP + 3];
    // RectFill() draws nothing at all with a negative corner
    if(c.x1 < 0) c.x1 = 0;
    if(c.y1 < 0) c.y1 = 0;

    if(c.x1 <= c.x2 && c.y1 <= bottom) {
        c.rp = rp;
        c.font = rp->Font;
        c.style = 0;
        c.left = c.top = 0;
        c.depth = GetBitMapAttr(rp->BitMap, BMA_DEPTH);
        c.plane[0] = NULL;
        width = c.x2 - c.x1 + 1;
        band = bottom - c.y1 + 1;
        // one spare word, see Glyph()
        c.rowBytes = (((width + 15) >> 4) + 1) << 1;
        if(c.depth <= MAX_DEPTH && !(c.font->tf_Style & FSF_COLORFONT) && !rp->AlgoStyle && !rp->TxSpacing) {
            while(TRUE) {
                planeSize = Mul16(band, c.rowBytes);
                size = planeSize <= MAX_PLANES ? Mul16(planeSize, c.depth) : planeSize;
                if((planeSize <= MAX_PLANES && size <= MAX_PLANES) || band < 2) break;
                band = (band + 1) >> 1;
            }
            mem = AllocMem(size, MEMF_CHIP);
        }
        if(mem) {
            InitBitMap(&bm, c.depth, c.rowBytes << 3, band);
            InitRastPort(&c.target);
            c.target.BitMap = &bm;
            for(i = 0; i < c.depth; i++) {
                c.plane[i] = (UWORD *)mem;
                bm.Planes[i] = (PLANEPTR)mem;
                mem += planeSize;
            }
            for(; c.y1 <= bottom; c.y1 += band) {
                c.y2 = c.y1 + band - 1;
                if(c.y2 > bottom) c.y2 = bottom;
                if(l[HEAD_BACK] < 0) {
                    ClipBlit(rp, c.x1, c.y1, &c.target, 0, 0, width, c.y2 - c.y1 + 1, 0xC0);
                    WaitBlit();
                }
                Commands(env, &c, l, n, texts);
                BltBitMapRastPort(&bm, 0, 0, rp, c.x1, c.y1, width, c.y2 - c.y1 + 1, 0xC0);
                // the CPU draws into the planes again, or they are freed
                WaitBlit();
            }
            FreeMem(c.plane[0], size);
        }
        else {
            c.y2 = bottom;
            if(!HasPicture(l, n) || !PaintBuffered(env, &c, l, n, texts)) {
                SetDrMd(rp, JAM1);
                Commands(env, &c, l, n, texts);
            }
        }
    }
    (*env)->ReleaseIntArrayElements(env, list, l, 0);
}
