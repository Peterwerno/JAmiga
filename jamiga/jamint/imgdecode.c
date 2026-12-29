/*
 * File:    jamiga/jamint/imgdecode.c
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

#include "imgdecode.h"

/* A 16 bit multiplication: one instruction on every 68k */
#define MUL(a, b) ((LONG)(WORD)(a) * (WORD)(b))
#define UMUL(a, b) ((ULONG)(UWORD)(a) * (UWORD)(b))

#define OPAQUE 0xFF000000

struct Input {
    const UBYTE *p, *end;
};

static void Clear(ULONG *row, int n, ULONG value) {
    while(n-- > 0) *row++ = value;
}

static ULONG Get32(const UBYTE *p) {
    return ((ULONG)p[0] << 24) | ((ULONG)p[1] << 16) | (p[2] << 8) | p[3];
}

static UWORD Get16(const UBYTE *p) {
    return (p[0] << 8) | p[1];
}

static BOOL GoodSize(ULONG w, ULONG h) {
    return w > 0 && h > 0 && w <= IMG_MAX_SIZE && h <= IMG_MAX_SIZE;
}

/* ------------------------------------------------------------------ GIF */

struct Gif {
    ULONG palette[256];
    ULONG row[1];		// of the whole picture; the tables follow
};

struct Lzw {
    UWORD prefix[4096];
    UBYTE suffix[4096];
    UBYTE stack[4097];
};

/*
 * Unpacks the pixels of a frame
 *
 * @return how many there were
 */
static ULONG GifPixels(struct Input *in, struct Lzw *t, int minBits, UBYTE *out, ULONG size) {
    const UBYTE *p = in->p, *end = in->end, *block = p;
    UBYTE *start = out, *last = out + size;
    ULONG bits = 0;
    int have = 0, clear = 1 << minBits, next = clear + 2, codeBits = minBits + 1, old = -1, i;
    UBYTE first = 0;

    for(i = 0; i < clear; i++) t->suffix[i] = i;
    while(out < last) {
        int code, c;
        UBYTE *sp;
        while(have < codeBits) {
            if(p >= block) {
                // The next block
                if(p >= end || *p == 0) return out - start;
                block = p + 1 + *p;
                p++;
                if(block > end) block = end;
                if(p >= block) return out - start;
            }
            bits |= (ULONG)*p++ << have;
            have += 8;
        }
        code = bits & ((1 << codeBits) - 1);
        bits >>= codeBits;
        have -= codeBits;
        if(code == clear) {
            next = clear + 2;
            codeBits = minBits + 1;
            old = -1;
            continue;
        }
        if(code == clear + 1) break;
        if(old < 0) {
            if(code >= clear) break;		// damaged
            *out++ = first = code;
            old = code;
            continue;
        }
        if(code > next) break;
        sp = t->stack;
        c = code;
        if(code == next) {
            // The string that is just being added
            *sp++ = first;
            c = old;
        }
        while(c >= clear) {
            *sp++ = t->suffix[c];
            c = t->prefix[c];
        }
        first = c;
        if(next < 4096) {
            t->prefix[next] = old;
            t->suffix[next] = first;
            next++;
            if(next == (1 << codeBits) && codeBits < 12) codeBits++;
        }
        else if(code == next) break;
        *out++ = first;
        while(sp > t->stack && out < last) *out++ = *--sp;
        old = code;
    }
    return out - start;
}

static BOOL GifPalette(struct Input *in, int flags, ULONG *palette) {
    int i, n = 2 << (flags & 7);
    if(in->end - in->p < 3 * n) return FALSE;
    for(i = 0; i < n; i++, in->p += 3)
        palette[i] = OPAQUE | ((ULONG)in->p[0] << 16) | (in->p[1] << 8) | in->p[2];
    return TRUE;
}

/* What comes before the pixels of a frame */
struct GifHead {
    int left, top, width, height;
    BOOL interlaced;
    int minBits;		// of the packed pixels
};

/* Reads it, and the palette if the frame has its own one */
static BOOL GifFrameHead(struct Input *in, struct GifHead *f, ULONG *palette) {
    int flags;
    if(in->end - in->p < 9) return FALSE;
    f->left = in->p[0] | (in->p[1] << 8);
    f->top = in->p[2] | (in->p[3] << 8);
    f->width = in->p[4] | (in->p[5] << 8);
    f->height = in->p[6] | (in->p[7] << 8);
    flags = in->p[8];
    f->interlaced = (flags & 0x40) != 0;
    in->p += 9;
    if(!GoodSize(f->width, f->height)) return FALSE;
    if((flags & 0x80) && !GifPalette(in, flags, palette)) return FALSE;
    if(in->p >= in->end) return FALSE;
    f->minBits = *in->p++;
    return f->minBits >= 1 && f->minBits <= 8;
}

/* Unpacks the pixels of a frame, *count: how many there are; must be freed */
static UBYTE *GifUnpack(struct Input *in, const struct GifHead *f, ULONG *count) {
    ULONG size = UMUL(f->width, f->height);
    struct Lzw *t = ImgAlloc(sizeof(struct Lzw));
    UBYTE *pixels = t ? ImgAlloc(size) : NULL;
    if(pixels) *count = GifPixels(in, t, f->minBits, pixels, size);
    if(t) ImgFree(t);
    return pixels;
}

/* Which of the unpacked rows a row of the frame is */
static int GifLine(const struct GifHead *f, int line) {
    if(!f->interlaced) return line;
    // Every 8th line first, then those between, ...
    if((line & 7) == 0) return line >> 3;
    if((line & 7) == 4) return ((f->height + 7) >> 3) + (line >> 3);
    if((line & 3) == 2) return ((f->height + 3) >> 2) + (line >> 2);
    return ((f->height + 1) >> 1) + (line >> 1);
}

/* Goes on behind a chain of blocks */
static void GifSkip(struct Input *in) {
    while(in->p < in->end && *in->p) {
        if(in->end - in->p <= *in->p) {
            in->p = in->end;
            return;
        }
        in->p += 1 + *in->p;
    }
    if(in->p < in->end) in->p++;
}

/* What the extension before a frame tells about it */
struct GifControl {
    int transparent;		// this colour is, -1: none
    int dispose, delay;
};

/* An extension; in->p is behind the 0x21 that starts it */
static void GifExtension(struct Input *in, struct GifControl *c) {
    const UBYTE *p = in->p;
    if(in->end - p >= 7 && p[0] == 0xF9 && p[1] >= 4) {
        c->transparent = (p[2] & 1) ? p[5] : -1;
        c->dispose = (p[2] >> 2) & 7;
        c->delay = p[3] | (p[4] << 8);
    }
    if(in->p < in->end) in->p++;
    GifSkip(in);
}

/* The first frame of a GIF */
static int DecodeGif(struct Input *in, struct ImageSink *sink) {
    int width, height, result = IMG_ERROR;
    struct GifControl control = { -1, 0, 0 };
    struct Gif *g;
    UBYTE *pixels = NULL;

    if(in->end - in->p < 13) return IMG_ERROR;
    width = in->p[6] | (in->p[7] << 8);
    height = in->p[8] | (in->p[9] << 8);
    if(!GoodSize(width, height)) return IMG_ERROR;
    g = ImgAlloc(sizeof(struct Gif) + (width << 2));
    if(!g) return IMG_NO_MEMORY;
    {
        int flags = in->p[10];
        in->p += 13;
        if((flags & 0x80) && !GifPalette(in, flags, g->palette)) goto end;
    }
    while(in->p < in->end) {
        int c = *in->p++;
        if(c == 0x21) GifExtension(in, &control);
        else if(c == 0x2C) {
            struct GifHead f;
            ULONG n = 0;
            int x, y;
            if(!GifFrameHead(in, &f, g->palette)) goto end;
            if(control.transparent >= 0) g->palette[control.transparent] = 0;
            if(!sink->size(sink, width, height)) {
                result = IMG_STOPPED;
                goto end;
            }
            result = IMG_NO_MEMORY;
            pixels = GifUnpack(in, &f, &n);
            if(!pixels) goto end;
            result = n > 0 ? IMG_OK : IMG_ERROR;
            for(y = 0; y < height; y++) {
                int line = y - f.top;
                Clear(g->row, width, 0);
                if(line >= 0 && line < f.height) {
                    ULONG at = UMUL(GifLine(&f, line), f.width);
                    UBYTE *s = pixels + at;
                    for(x = 0; x < f.width && f.left + x < width && at + x < n; x++) g->row[f.left + x] = g->palette[*s++];
                }
                sink->row(sink, y, g->row);
            }
            goto end;
        }
        else break;
    }
end:
    if(pixels) ImgFree(pixels);
    ImgFree(g);
    return result;
}

/* ----- animated GIFs ----- */

/* Reads up to the first block; FALSE: not a GIF that can be shown */
static BOOL GifStart(struct Input *in, const UBYTE *data, ULONG length, ULONG *palette) {
    int flags;
    in->p = data;
    in->end = data + length;
    if(length < 13 || data[0] != 'G' || data[1] != 'I' || data[2] != 'F') return FALSE;
    flags = data[10];
    in->p += 13;
    if(!(flags & 0x80)) return TRUE;
    if(palette) return GifPalette(in, flags, palette);
    if(in->end - in->p < 3 * (2 << (flags & 7))) return FALSE;
    in->p += 3 * (2 << (flags & 7));
    return TRUE;
}

int ImgGifFrames(const UBYTE *data, ULONG length, int *loops, BOOL *restores) {
    struct Input in;
    struct GifControl control = { -1, 0, 0 };
    int frames = 0;

    *loops = 1;
    *restores = FALSE;
    if(!GifStart(&in, data, length, NULL)) return 0;
    while(in.p < in.end) {
        int c = *in.p++;
        if(c == 0x21) {
            const UBYTE *p = in.p;
            static const char name[] = "NETSCAPE2.0";
            if(in.end - p >= 17 && p[0] == 0xFF && p[1] == 11 && p[13] == 3 && p[14] == 1) {
                int i = 0;
                while(i < 11 && p[2 + i] == name[i]) i++;
                // How often it is repeated, 0: for ever
                if(i == 11) {
                    *loops = p[15] | (p[16] << 8);
                    if(*loops) ++*loops;
                }
            }
            GifExtension(&in, &control);
        }
        else if(c == 0x2C) {
            int flags;
            if(in.end - in.p < 9) break;
            flags = in.p[8];
            in.p += 9;
            if(flags & 0x80) {
                if(in.end - in.p < 3 * (2 << (flags & 7))) break;
                in.p += 3 * (2 << (flags & 7));
            }
            if(in.p >= in.end) break;
            in.p++;
            GifSkip(&in);
            if(control.dispose == 3) *restores = TRUE;
            control.dispose = 0;
            frames++;
        }
        else break;
    }
    return frames;
}

/* Makes the rectangle of changes larger */
static void GifChanged(struct GifState *s, int x1, int x2, int y) {
    if(x1 < s->x1) s->x1 = x1;
    if(x2 > s->x2) s->x2 = x2;
    if(y < s->y1) s->y1 = y;
    if(y >= s->y2) s->y2 = y + 1;
}

int ImgGifNext(const UBYTE *data, ULONG length, struct GifState *s, ULONG *canvas, ULONG *saved, int width, int height) {
    struct Input in;
    struct GifControl control = { -1, 0, 0 };
    struct GifHead f;
    ULONG *palette, n = 0;
    UBYTE *pixels = NULL;
    int result = IMG_ERROR, x, y;

    palette = ImgAlloc(256 * sizeof(ULONG));
    if(!palette) return IMG_NO_MEMORY;
    if(!GifStart(&in, data, length, palette)) goto end;
    if(s->next) {
        if((ULONG)s->next >= length) goto end;
        in.p = data + s->next;
    }
    while(1) {
        int c;
        if(in.p >= in.end) goto end;
        c = *in.p++;
        if(c == 0x21) GifExtension(&in, &control);
        else if(c == 0x2C) break;
        else goto end;
    }
    if(!GifFrameHead(&in, &f, palette)) goto end;
    if(control.transparent >= 0) palette[control.transparent] = 0;
    pixels = GifUnpack(&in, &f, &n);
    if(!pixels) {
        result = IMG_NO_MEMORY;
        goto end;
    }
    if(n == 0) goto end;

    s->x1 = width;
    s->y1 = height;
    s->x2 = s->y2 = 0;
    if(!s->next) {
        Clear(canvas, UMUL(width, height), 0);
        s->x1 = s->y1 = 0;
        s->x2 = width;
        s->y2 = height;
    }
    else if(s->dispose == 2 || (s->dispose == 3 && saved)) {
        // Takes away the frame before
        for(y = s->top; y < s->bottom; y++) {
            ULONG *to = canvas + UMUL(y, width), *from = saved + (to - canvas);
            for(x = s->left; x < s->right; x++) {
                ULONG v = s->dispose == 2 ? 0 : from[x];
                if(to[x] != v) {
                    to[x] = v;
                    GifChanged(s, x, x + 1, y);
                }
            }
        }
    }
    s->left = f.left < width ? f.left : width;
    s->top = f.top < height ? f.top : height;
    s->right = f.left + f.width < width ? f.left + f.width : width;
    s->bottom = f.top + f.height < height ? f.top + f.height : height;
    s->dispose = control.dispose;
    s->delay = control.delay;
    for(y = s->top; y < s->bottom; y++) {
        ULONG at = UMUL(GifLine(&f, y - s->top), f.width);
        const UBYTE *from = pixels + at;
        ULONG *to = canvas + UMUL(y, width);
        int first = width, last = -1, end = s->right;
        if(s->dispose == 3 && saved) {
            ULONG *keep = saved + (to - canvas);
            for(x = s->left; x < end; x++) keep[x] = to[x];
        }
        if(at >= n) continue;			// a damaged file
        if((ULONG)(end - s->left) > n - at) end = s->left + (n - at);
        for(x = s->left; x < end; x++) {
            ULONG v = palette[*from++];
            if(v && to[x] != v) {
                to[x] = v;
                if(first > x) first = x;
                last = x;
            }
        }
        if(last >= 0) GifChanged(s, first, last + 1, y);
    }
    if(s->x2 <= s->x1) s->x1 = s->y1 = s->x2 = s->y2 = 0;
    GifSkip(&in);
    s->next = in.p - data;
    result = IMG_OK;
end:
    if(pixels) ImgFree(pixels);
    ImgFree(palette);
    return result;
}

/* ------------------------------------------------------------------ PNG */

#define FAST_BITS 9

struct Huffman {
    UWORD fast[1 << FAST_BITS];		// length << 12 | symbol (< 4096); 0: longer
    UWORD count[16], symbol[288];
};

struct Png {
    struct ImageSink *sink;
    struct Input in;
    const UBYTE *chunkEnd;		// of the IDAT chunk that is read
    ULONG bits;
    int have;
    BOOL ended;				// no more input
    BOOL stop;				// all rows are there
    int width, height, bitDepth, type;
    BOOL interlaced;
    ULONG palette[256];
    int transR, transG, transB;		// the transparent colour, -1: none
    // The row that is being filled
    int pass, passWidth, passHeight, y, rowBytes, fill, pixelBytes;
    UBYTE *row, *before;
    ULONG *argb;
    ULONG *all;				// interlaced: the whole picture
    int rows;
    struct Huffman lit, dist;
    UBYTE window[32768];
};

static void PngNextByte(struct Png *z) {
    struct Input *in = &z->in;
    while(in->p >= z->chunkEnd) {
        // The next IDAT chunk follows directly
        ULONG n;
        const UBYTE *p = z->chunkEnd + 4;
        if(in->end - z->chunkEnd < 12 || Get32(p + 4) != 0x49444154) {
            z->ended = TRUE;
            z->have += 8;		// zeros
            return;
        }
        n = Get32(p);
        in->p = p + 8;
        z->chunkEnd = n > (ULONG)(in->end - in->p) ? in->end : in->p + n;
    }
    z->bits |= (ULONG)*in->p++ << z->have;
    z->have += 8;
}

static int PngBits(struct Png *z, int n) {
    int v;
    while(z->have < n) PngNextByte(z);
    v = z->bits & (((ULONG)1 << n) - 1);
    z->bits >>= n;
    z->have -= n;
    return v;
}

static BOOL MakeHuffman(struct Huffman *h, const UBYTE *lengths, int n) {
    UWORD offs[16], next[16];
    int i, code = 0, left = 1;

    for(i = 0; i < 16; i++) h->count[i] = 0;
    for(i = 0; i < 1 << FAST_BITS; i++) h->fast[i] = 0;
    for(i = 0; i < n; i++) h->count[lengths[i]]++;
    h->count[0] = 0;
    offs[1] = 0;
    for(i = 1; i < 16; i++) {
        left = (left << 1) - h->count[i];
        if(left < 0) return FALSE;
        code = (code + (i > 1 ? h->count[i - 1] : 0)) << 1;
        next[i] = code;
        if(i < 15) offs[i + 1] = offs[i] + h->count[i];
    }
    for(i = 0; i < n; i++) {
        int len = lengths[i], c, r = 0, k;
        if(!len) continue;
        h->symbol[offs[len]++] = i;
        c = next[len]++;
        if(len > FAST_BITS) continue;
        for(k = 0; k < len; k++) if(c & (1 << k)) r |= 1 << (len - 1 - k);
        for(; r < 1 << FAST_BITS; r += 1 << len) h->fast[r] = (len << 12) | i;
    }
    return TRUE;
}

static int PngSymbol(struct Png *z, struct Huffman *h) {
    int v, code = 0, first = 0, index = 0, len;
    ULONG b;

    while(z->have < 15) PngNextByte(z);
    v = h->fast[z->bits & ((1 << FAST_BITS) - 1)];
    if(v) {
        z->bits >>= v >> 12;
        z->have -= v >> 12;
        return v & 0xFFF;
    }
    b = z->bits;
    for(len = 1; len < 16; len++) {
        int count = h->count[len];
        code |= b & 1;
        b >>= 1;
        if(code - count < first) {
            z->bits >>= len;
            z->have -= len;
            return h->symbol[index + (code - first)];
        }
        index += count;
        first = (first + count) << 1;
        code <<= 1;
    }
    return -1;
}

/* Adam7: where the pixels of each pass are */
static const UBYTE passX[7] = { 0, 4, 0, 2, 0, 1, 0 }, passY[7] = { 0, 0, 4, 0, 2, 0, 1 };
static const UBYTE shiftX[7] = { 3, 3, 2, 2, 1, 1, 0 }, shiftY[7] = { 3, 3, 3, 2, 2, 1, 1 };

/* Prepares the rows of a pass; a pass without pixels is left out */
static void PngPass(struct Png *z) {
    static const UBYTE channels[7] = { 1, 0, 3, 1, 2, 0, 4 };
    int bits = z->bitDepth * channels[z->type], i;

    for(;; z->pass++) {
        z->passWidth = z->width;
        z->passHeight = z->height;
        if(z->interlaced) {
            if(z->pass >= 7) {
                z->stop = TRUE;
                return;
            }
            z->passWidth = (z->width - passX[z->pass] + (1 << shiftX[z->pass]) - 1) >> shiftX[z->pass];
            z->passHeight = (z->height - passY[z->pass] + (1 << shiftY[z->pass]) - 1) >> shiftY[z->pass];
        }
        if(z->passWidth > 0 && z->passHeight > 0) break;
    }
    z->rowBytes = (UMUL(z->passWidth, bits) + 7) >> 3;
    z->pixelBytes = (bits + 7) >> 3;
    z->y = 0;
    z->fill = 0;
    for(i = 0; i <= z->rowBytes; i++) z->before[i] = 0;
}

/* Turns a row into colours */
static void PngColours(struct Png *z, ULONG *out, int step) {
    const UBYTE *s = z->row + 1;
    int n = z->passWidth, depth = z->bitDepth;
    int wide = depth == 16 ? 2 : 1;

    switch(z->type) {
        case 0:
        case 3:
            if(depth <= 8) {
                int shift = 8, mask = (1 << depth) - 1;
                for(; n > 0; n--, out += step) {
                    shift -= depth;
                    *out = z->palette[(*s >> shift) & mask];
                    if(shift == 0) {
                        shift = 8;
                        s++;
                    }
                }
            }
            else for(; n > 0; n--, s += 2, out += step)
                *out = (Get16(s) == z->transR ? 0 : OPAQUE) | ((ULONG)s[0] << 16) | (s[0] << 8) | s[0];
            break;
        case 2:
            for(; n > 0; n--, out += step) {
                ULONG c = OPAQUE | ((ULONG)s[0] << 16) | (s[wide] << 8) | s[wide << 1];
                if(z->transR >= 0) {
                    if(wide == 1 ? s[0] == z->transR && s[1] == z->transG && s[2] == z->transB :
                                   Get16(s) == z->transR && Get16(s + 2) == z->transG && Get16(s + 4) == z->transB) c = 0;
                }
                *out = c;
                s += wide + (wide << 1);
            }
            break;
        case 4:
            for(; n > 0; n--, s += wide << 1, out += step)
                *out = ((ULONG)s[wide] << 24) | ((ULONG)s[0] << 16) | (s[0] << 8) | s[0];
            break;
        case 6:
            for(; n > 0; n--, s += wide << 2, out += step)
                *out = ((ULONG)s[wide + (wide << 1)] << 24) | ((ULONG)s[0] << 16) | (s[wide] << 8) | s[wide << 1];
            break;
    }
}

/* A row is complete: takes the filter back and passes it on */
static void PngRow(struct Png *z) {
    UBYTE *row = z->row + 1, *up = z->before + 1, *end = row + z->rowBytes, *left = row, *p;
    int bpp = z->pixelBytes;

    switch(z->row[0]) {
        case 1:
            for(p = row + bpp; p < end; ) *p++ += *left++;
            break;
        case 2:
            for(p = row; p < end; ) *p++ += *up++;
            break;
        case 3:
            for(p = row; p < row + bpp; ) *p++ += *up++ >> 1;
            while(p < end) *p++ += (*left++ + *up++) >> 1;
            break;
        case 4: {
            UBYTE *corner = up;
            for(p = row; p < row + bpp; ) *p++ += *up++;
            while(p < end) {
                int a = *left++, b = *up++, c = *corner++;
                int pa = b - c, pb = a - c, pc = pa + pb;
                if(pa < 0) pa = -pa;
                if(pb < 0) pb = -pb;
                if(pc < 0) pc = -pc;
                *p++ += pa <= pb && pa <= pc ? a : pb <= pc ? b : c;
            }
            break;
        }
    }
    if(z->interlaced) {
        int line = passY[z->pass] + (z->y << shiftY[z->pass]);
        PngColours(z, z->all + UMUL(line, z->width) + passX[z->pass], 1 << shiftX[z->pass]);
    }
    else {
        PngColours(z, z->argb, 1);
        z->sink->row(z->sink, z->y, z->argb);
    }
    z->rows++;
    p = z->row;
    z->row = z->before;
    z->before = p;
    z->fill = 0;
    if(++z->y == z->passHeight) {
        if(z->interlaced) {
            z->pass++;
            PngPass(z);
        }
        else z->stop = TRUE;
    }
}

/* Unpacked bytes go to the rows */
static void PngWrite(struct Png *z, const UBYTE *s, int n) {
    while(n > 0 && !z->stop) {
        int k = z->rowBytes + 1 - z->fill;
        UBYTE *d = z->row + z->fill;
        if(k > n) k = n;
        z->fill += k;
        n -= k;
        while(k-- > 0) *d++ = *s++;
        if(z->fill > z->rowBytes) PngRow(z);
    }
}

static BOOL PngTables(struct Png *z, int kind) {
    UBYTE lengths[288 + 32];
    int i, nLit = 288, nDist = 30;

    if(kind == 1) {
        for(i = 0; i < 288; i++) lengths[i] = i < 144 ? 8 : i < 256 ? 9 : i < 280 ? 7 : 8;
        for(i = 0; i < 30; i++) lengths[288 + i] = 5;
    }
    else {
        static const UBYTE order[19] = { 16, 17, 18, 0, 8, 7, 9, 6, 10, 5, 11, 4, 12, 3, 13, 2, 14, 1, 15 };
        int nCode;
        nLit = PngBits(z, 5) + 257;
        nDist = PngBits(z, 5) + 1;
        nCode = PngBits(z, 4) + 4;
        if(nLit > 286) return FALSE;
        for(i = 0; i < 19; i++) lengths[order[i]] = i < nCode ? PngBits(z, 3) : 0;
        if(!MakeHuffman(&z->lit, lengths, 19)) return FALSE;
        for(i = 0; i < nLit + nDist; ) {
            int s = PngSymbol(z, &z->lit), v = 0, n;
            if(s < 0 || z->ended) return FALSE;
            if(s < 16) {
                lengths[i++] = s;
                continue;
            }
            if(s == 16) {
                if(i == 0) return FALSE;
                v = lengths[i - 1];
                n = 3 + PngBits(z, 2);
            }
            else n = s == 17 ? 3 + PngBits(z, 3) : 11 + PngBits(z, 7);
            if(i + n > nLit + nDist) return FALSE;
            while(n-- > 0) lengths[i++] = v;
        }
    }
    return MakeHuffman(&z->lit, lengths, nLit) && MakeHuffman(&z->dist, lengths + nLit, nDist);
}

static void Inflate(struct Png *z) {
    static const UWORD lenBase[29] = { 3, 4, 5, 6, 7, 8, 9, 10, 11, 13, 15, 17, 19, 23, 27, 31, 35, 43, 51, 59,
                                       67, 83, 99, 115, 131, 163, 195, 227, 258 };
    static const UBYTE lenBits[29] = { 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 2, 2, 2, 2, 3, 3, 3, 3, 4, 4, 4, 4, 5, 5, 5, 5, 0 };
    static const UWORD distBase[30] = { 1, 2, 3, 4, 5, 7, 9, 13, 17, 25, 33, 49, 65, 97, 129, 193, 257, 385, 513, 769,
                                        1025, 1537, 2049, 3073, 4097, 6145, 8193, 12289, 16385, 24577 };
    UBYTE *window = z->window;
    int at = 0, last;

    PngBits(z, 16);			// the header of zlib
    do {
        int kind;
        last = PngBits(z, 1);
        kind = PngBits(z, 2);
        if(kind == 0) {
            int n;
            PngBits(z, z->have & 7);
            n = PngBits(z, 16);
            PngBits(z, 16);
            while(n-- > 0 && !z->ended && !z->stop) {
                window[at++] = PngBits(z, 8);
                if(at == 32768) {
                    PngWrite(z, window, at);
                    at = 0;
                }
            }
        }
        else {
            if(kind == 3 || !PngTables(z, kind)) break;
            while(!z->ended && !z->stop) {
                int s = PngSymbol(z, &z->lit), n, d;
                if(s < 256) {
                    if(s < 0) {
                        z->ended = TRUE;
                        break;
                    }
                    window[at++] = s;
                    if(at == 32768) {
                        PngWrite(z, window, at);
                        at = 0;
                    }
                    continue;
                }
                if(s == 256) break;
                s -= 257;
                if(s > 28) {
                    z->ended = TRUE;
                    break;
                }
                n = lenBase[s] + PngBits(z, lenBits[s]);
                s = PngSymbol(z, &z->dist);
                if(s < 0 || s > 29) {
                    z->ended = TRUE;
                    break;
                }
                d = distBase[s] + (s > 3 ? PngBits(z, (s >> 1) - 1) : 0);
                d = at - d;
                if(d < 0) d += 32768;
                while(n-- > 0) {
                    window[at++] = window[d++];
                    if(d == 32768) d = 0;
                    if(at == 32768) {
                        PngWrite(z, window, at);
                        at = 0;
                    }
                }
            }
        }
    } while(!last && !z->ended && !z->stop);
    PngWrite(z, window, at);
}

static int DecodePng(struct Input *in, struct ImageSink *sink) {
    static const UBYTE scale[9] = { 0, 255, 85, 0, 17, 0, 0, 0, 1 };
    struct Png *z;
    ULONG w, h, bytes;
    int i, depth, type, result = IMG_ERROR;
    const UBYTE *p = in->p + 8;

    if(in->end - p < 25 || Get32(p + 4) != 0x49484452) return IMG_ERROR;
    w = Get32(p + 8);
    h = Get32(p + 12);
    depth = p[16];
    type = p[17];
    if(!GoodSize(w, h) || (depth != 1 && depth != 2 && depth != 4 && depth != 8 && depth != 16)) return IMG_ERROR;
    if(type > 6 || type == 1 || type == 5 || (type != 0 && depth < 8 && type != 3) || (type == 3 && depth > 8)) return IMG_ERROR;
    z = ImgAlloc(sizeof(struct Png));
    if(!z) return IMG_NO_MEMORY;
    z->sink = sink;
    z->in = *in;
    z->width = w;
    z->height = h;
    z->bitDepth = depth;
    z->type = type;
    z->interlaced = p[20] != 0;
    z->transR = -1;
    if(type == 0 && depth <= 8) for(i = 0; i < 1 << depth; i++) {
        ULONG v = UMUL(i, scale[depth]);
        z->palette[i] = OPAQUE | (v << 16) | (v << 8) | v;
    }
    p += 25;
    while(TRUE) {
        ULONG n, id;
        if(in->end - p < 12) goto end;
        n = Get32(p);
        id = Get32(p + 4);
        p += 8;
        if(id == 0x49444154) {
            z->in.p = p;
            z->chunkEnd = n > (ULONG)(in->end - p) ? in->end : p + n;
            break;
        }
        if(n > (ULONG)(in->end - p) - 4) goto end;
        if(id == 0x504C5445 && type == 3) {
            for(i = 0; i < 256 && 3 * i + 2 < (int)n; i++)
                z->palette[i] = OPAQUE | ((ULONG)p[3 * i] << 16) | (p[3 * i + 1] << 8) | p[3 * i + 2];
        }
        else if(id == 0x74524E53) {
            if(type == 3) for(i = 0; i < 256 && i < (int)n; i++)
                z->palette[i] = (z->palette[i] & 0xFFFFFF) | ((ULONG)p[i] << 24);
            else if(type == 0 && n >= 2) {
                z->transR = Get16(p);
                if(depth <= 8) z->palette[z->transR & 255] = 0;
            }
            else if(type == 2 && n >= 6) {
                z->transR = Get16(p);
                z->transG = Get16(p + 2);
                z->transB = Get16(p + 4);
            }
        }
        p += n + 4;
    }
    if(!sink->size(sink, w, h)) {
        result = IMG_STOPPED;
        goto end;
    }
    result = IMG_NO_MEMORY;
    bytes = (w << 3) + 2;		// the most that a row can have
    z->row = ImgAlloc(bytes);
    z->before = ImgAlloc(bytes);
    z->argb = ImgAlloc(w << 2);
    if(z->interlaced) z->all = ImgAlloc(UMUL(w, h) << 2);
    if(!z->row || !z->before || !z->argb || (z->interlaced && !z->all)) goto end;
    PngPass(z);
    Inflate(z);
    result = z->rows > 0 ? IMG_OK : IMG_ERROR;
    if(result == IMG_OK) {
        if(z->interlaced) {
            ULONG *row = z->all;
            for(i = 0; i < (int)h; i++, row += w) sink->row(sink, i, row);
        }
        else for(i = z->rows; i < (int)h; i++) {
            // The file ended too early
            Clear(z->argb, w, 0);
            sink->row(sink, i, z->argb);
        }
    }
end:
    if(z->row) ImgFree(z->row);
    if(z->before) ImgFree(z->before);
    if(z->argb) ImgFree(z->argb);
    if(z->all) ImgFree(z->all);
    ImgFree(z);
    return result;
}

/* ----------------------------------------------------------------- JPEG */

struct JpegCode {
    UWORD fast[256];			// length << 8 | value, 0: longer
    LONG maxCode[18];			// the first code that is longer, 16 bits
    int delta[17];
    UBYTE values[256];
    BOOL there;
};

struct Component {
    int id, h, v, quant, dc, ac;
    int pred;
    int blocksX, blocksY;		// that the picture needs
    int storeX, storeY;			// with those that only fill up an MCU
    WORD *coefs;			// all blocks, only when needed
    UBYTE *strip;			// the pixels of one row of MCUs
    int stripBytes;			// per line
};

struct Jpeg {
    struct Input in;
    ULONG bits;				// from the top
    int have;
    ULONG zeros;			// bits put in after the end of the data
    int marker;				// found in the data, 0: none
    int width, height, n, hMax, vMax, mcusX, mcusY;
    BOOL progressive;
    int restart;			// MCUs between two RST markers, 0: none
    int eobRun;
    int start, stop, high, low;		// of the scan
    int adobe;				// colour transform, -1: not known
    UWORD quant[4][64];			// in the order of the picture
    struct JpegCode dcCodes[4], acCodes[4];
    struct Component c[3];
    WORD block[64];
    LONG red[256], green1[256], green2[256], blue[256];
    UBYTE clamp[768];			// numbers from -256 to 511 as 0 to 255
};

static const UBYTE zigzag[64 + 16] = {
    0, 1, 8, 16, 9, 2, 3, 10, 17, 24, 32, 25, 18, 11, 4, 5, 12, 19, 26, 33, 40, 48, 41, 34, 27, 20, 13, 6, 7, 14, 21, 28,
    35, 42, 49, 56, 57, 50, 43, 36, 29, 22, 15, 23, 30, 37, 44, 51, 58, 59, 52, 45, 38, 31, 39, 46, 53, 60, 61, 54, 47, 55, 62, 63,
    // damaged files can count further
    63, 63, 63, 63, 63, 63, 63, 63, 63, 63, 63, 63, 63, 63, 63, 63
};

static void JpegFill(struct Jpeg *j) {
    while(j->have <= 24) {
        ULONG b = 0;
        if(!j->marker) {
            if(j->in.p >= j->in.end) j->marker = 0xD9;
            else {
                b = *j->in.p++;
                if(b == 0xFF) {
                    int m = 0xFF;
                    while(m == 0xFF && j->in.p < j->in.end) m = *j->in.p++;
                    if(m != 0) {
                        j->marker = m;
                        b = 0;
                    }
                }
            }
        }
        j->bits |= b << (24 - j->have);
        j->have += 8;
        if(j->marker) j->zeros += 8;
    }
}

static int JpegBits(struct Jpeg *j, int n) {
    int v;
    if(n == 0) return 0;
    if(j->have < n) JpegFill(j);
    v = j->bits >> (32 - n);
    j->bits <<= n;
    j->have -= n;
    return v;
}

/* A number of n bits with its sign, as JPEG stores it */
static int JpegNumber(struct Jpeg *j, int n) {
    int v;
    if(n == 0) return 0;
    v = JpegBits(j, n);
    return v < 1 << (n - 1) ? v - (1 << n) + 1 : v;
}

static int JpegSymbol(struct Jpeg *j, struct JpegCode *t) {
    int v, n;
    LONG code;
    if(j->have < 16) JpegFill(j);
    v = t->fast[j->bits >> 24];
    if(v) {
        n = v >> 8;
        j->bits <<= n;
        j->have -= n;
        return v & 255;
    }
    code = j->bits >> 16;
    for(n = 9; n <= 16 && code >= t->maxCode[n]; n++);
    if(n > 16) {
        // Not a code: skip it, the picture is damaged
        j->bits <<= 8;
        j->have -= 8;
        return 0;
    }
    code = (code >> (16 - n)) + t->delta[n];
    j->bits <<= n;
    j->have -= n;
    return t->values[code & 255];
}

static BOOL JpegCodes(struct JpegCode *t, const UBYTE *counts, const UBYTE *values, int n) {
    int i, k = 0, len, code = 0;
    for(i = 0; i < 256; i++) t->fast[i] = 0;
    for(i = 0; i < n; i++) t->values[i] = values[i];
    for(len = 1; len <= 16; len++) {
        t->delta[len] = k - code;
        for(i = counts[len - 1]; i > 0; i--, code++, k++) {
            if(code >= 1 << len) return FALSE;
            if(len <= 8) {
                int first = code << (8 - len), m = 1 << (8 - len);
                while(m-- > 0) t->fast[first + m] = (len << 8) | t->values[k];
            }
        }
        t->maxCode[len] = (LONG)code << (16 - len);
        code <<= 1;
    }
    t->there = TRUE;
    return TRUE;
}

/* A block of a file that is not progressive */
static void JpegBlock(struct Jpeg *j, struct Component *c, WORD *b) {
    struct JpegCode *ac = &j->acCodes[c->ac];
    int k, n = JpegSymbol(j, &j->dcCodes[c->dc]) & 15;

    c->pred += JpegNumber(j, n);
    b[0] = c->pred;
    for(k = 1; k < 64; k++) {
        int s = JpegSymbol(j, ac);
        n = s & 15;
        if(n == 0) {
            if(s != 0xF0) break;
            k += 15;
            continue;
        }
        k += s >> 4;
        b[zigzag[k]] = JpegNumber(j, n);
    }
}

/* Adds the bits of a scan of a progressive file to a block */
static void JpegRefine(struct Jpeg *j, struct Component *c, WORD *b) {
    struct JpegCode *ac = &j->acCodes[c->ac];
    int k = j->start, bit = 1 << j->low;

    if(k == 0) {
        if(j->high == 0) {
            c->pred += JpegNumber(j, JpegSymbol(j, &j->dcCodes[c->dc]) & 15);
            b[0] = c->pred << j->low;
        }
        else if(JpegBits(j, 1)) b[0] |= bit;
        return;
    }
    if(j->high == 0) {
        if(j->eobRun > 0) {
            j->eobRun--;
            return;
        }
        for(; k <= j->stop; k++) {
            int s = JpegSymbol(j, ac), r = s >> 4;
            s &= 15;
            if(s == 0) {
                if(r < 15) {
                    j->eobRun = (1 << r) - 1 + JpegBits(j, r);
                    return;
                }
                k += 15;
                continue;
            }
            k += r;
            b[zigzag[k]] = (WORD)(JpegNumber(j, s) << j->low);
        }
        return;
    }
    if(j->eobRun == 0) {
        for(; k <= j->stop; k++) {
            int s = JpegSymbol(j, ac), r = s >> 4, v = 0;
            if((s & 15) == 0) {
                if(r < 15) {
                    j->eobRun = (1 << r) + JpegBits(j, r);
                    break;
                }
            }
            else v = JpegBits(j, 1) ? bit : -bit;
            for(; k <= j->stop; k++) {
                WORD *p = b + zigzag[k];
                if(*p) {
                    if(JpegBits(j, 1) && !(*p & bit)) *p += *p > 0 ? bit : -bit;
                }
                else if(r-- == 0) {
                    if(v) *p = v;
                    break;
                }
            }
        }
    }
    if(j->eobRun > 0) {
        for(; k <= j->stop; k++) {
            WORD *p = b + zigzag[k];
            if(*p && JpegBits(j, 1) && !(*p & bit)) *p += *p > 0 ? bit : -bit;
        }
        j->eobRun--;
    }
}

/* The inverse cosine transform (Loeffler, Ligtenberg, Moschytz) with
 * 16 x 16 bit multiplications; constants are times 8192. TRANSFORM works
 * out the parts of the 8 results from the numbers s0 to s7; most often
 * there are only low frequencies, which takes fewer multiplications.
 */
#define C(x) ((WORD)((x) * 8192 + ((x) < 0 ? -0.5 : 0.5)))

#define TRANSFORM(round) \
    if(!(s4 | s5 | s6 | s7)) { \
        e0 = (s0 << 13) + round; \
        z1 = MUL(s2, C(0.541196100)); \
        z2 = MUL(s2, C(0.541196100) + C(0.765366865)); \
        e3 = e0 - z2; \
        e2 = e0 - z1; \
        e1 = e0 + z1; \
        e0 += z2; \
        if(s3) { \
            z5 = MUL(s3 + s1, C(1.175875602)); \
            o0 = z5 + MUL(s1, C(-0.899976223)) + MUL(s3, C(-1.961570560)); \
            o1 = z5 + MUL(s3, C(-2.562915447)) + MUL(s1, C(-0.390180644)); \
            o2 = z5 + MUL(s3, C(3.072711026) + C(-2.562915447) + C(-1.961570560)); \
            o3 = z5 + MUL(s1, C(1.501321110) + C(-0.899976223) + C(-0.390180644)); \
        } \
        else { \
            o0 = MUL(s1, C(1.175875602) + C(-0.899976223)); \
            o1 = MUL(s1, C(1.175875602) + C(-0.390180644)); \
            o2 = MUL(s1, C(1.175875602)); \
            o3 = MUL(s1, C(1.175875602) + C(1.501321110) + C(-0.899976223) + C(-0.390180644)); \
        } \
    } \
    else { \
        z1 = MUL(s2 + s6, C(0.541196100)); \
        z2 = z1 + MUL(s6, C(-1.847759065)); \
        z1 += MUL(s2, C(0.765366865)); \
        e2 = ((s0 - s4) << 13) + round; \
        e3 = ((s0 + s4) << 13) + round; \
        e0 = e3 + z1; \
        e3 -= z1; \
        e1 = e2 + z2; \
        e2 -= z2; \
        z1 = MUL(s7 + s1, C(-0.899976223)); \
        z2 = MUL(s5 + s3, C(-2.562915447)); \
        z3 = s7 + s3; \
        z4 = s5 + s1; \
        z5 = MUL(z3 + z4, C(1.175875602)); \
        z3 = MUL(z3, C(-1.961570560)) + z5; \
        z4 = MUL(z4, C(-0.390180644)) + z5; \
        o0 = MUL(s7, C(0.298631336)) + z1 + z3; \
        o1 = MUL(s5, C(2.053119869)) + z2 + z4; \
        o2 = MUL(s3, C(3.072711026)) + z2 + z3; \
        o3 = MUL(s1, C(1.501321110)) + z1 + z4; \
    }

/* A row of a block; the results become a column of d */
static void TransformRow(const WORD *b, const UWORD *quant, LONG *d) {
    LONG s0, z1, z2, z3, z4, z5, e0, e1, e2, e3, o0, o1, o2, o3;
    WORD s1 = b[1], s2 = b[2], s3 = b[3], s4 = b[4], s5 = b[5], s6 = b[6], s7 = b[7];

    s0 = MUL(b[0], quant[0]);
    if(!(s1 | s2 | s3 | s4 | s5 | s6 | s7)) {
        d[0] = d[8] = d[16] = d[24] = d[32] = d[40] = d[48] = d[56] = s0 << 2;
        return;
    }
    if(s1) s1 = MUL(s1, quant[1]);
    if(s2) s2 = MUL(s2, quant[2]);
    if(s3) s3 = MUL(s3, quant[3]);
    if(s4) s4 = MUL(s4, quant[4]);
    if(s5) s5 = MUL(s5, quant[5]);
    if(s6) s6 = MUL(s6, quant[6]);
    if(s7) s7 = MUL(s7, quant[7]);
    TRANSFORM((1 << 10))
    d[0] = (e0 + o3) >> 11;
    d[56] = (e0 - o3) >> 11;
    d[8] = (e1 + o2) >> 11;
    d[48] = (e1 - o2) >> 11;
    d[16] = (e2 + o1) >> 11;
    d[40] = (e2 - o1) >> 11;
    d[24] = (e3 + o0) >> 11;
    d[32] = (e3 - o0) >> 11;
}

/* A line of pixels from what TransformRow() has left: the rows of that
 * are the columns of the picture, so out goes down */
#define PIXEL(x) v = (x) >> 18; if(v & ~255) v = v < 0 ? 0 : 255; *out = v; out += stripBytes

static void TransformColumn(const LONG *s, UBYTE *out, int stripBytes) {
    LONG s0 = s[0], z1, z2, z3, z4, z5, e0, e1, e2, e3, o0, o1, o2, o3, v;
    WORD s1 = s[1], s2 = s[2], s3 = s[3], s4 = s[4], s5 = s[5], s6 = s[6], s7 = s[7];

    if(!(s1 | s2 | s3 | s4 | s5 | s6 | s7)) {
        int i;
        v = (s0 + (128 << 5) + 16) >> 5;
        if(v & ~255) v = v < 0 ? 0 : 255;
        for(i = 0; i < 8; i++, out += stripBytes) *out = v;
        return;
    }
    TRANSFORM(((LONG)128 << 18) + ((LONG)1 << 17))
    PIXEL(e0 + o3);
    PIXEL(e1 + o2);
    PIXEL(e2 + o1);
    PIXEL(e3 + o0);
    PIXEL(e3 - o0);
    PIXEL(e2 - o1);
    PIXEL(e1 - o2);
    PIXEL(e0 - o3);
}

static void JpegPixels(const WORD *b, const UWORD *quant, UBYTE *out, int stripBytes) {
    LONG half[64];
    int i, k;

    for(i = 1; i < 64 && !b[i]; i++);
    if(i == 64) {
        // One colour
        int v = ((MUL(b[0], quant[0]) + 4) >> 3) + 128;
        ULONG c = v < 0 ? 0 : v > 255 ? 255 : v;
        c |= c << 8;
        c |= c << 16;
        for(i = 0; i < 8; i++, out += stripBytes) ((ULONG *)out)[0] = ((ULONG *)out)[1] = c;
        return;
    }
    for(i = 0; i < 8; i++, b += 8, quant += 8) {
        if(b[0] | b[1] | b[2] | b[3] | b[4] | b[5] | b[6] | b[7]) TransformRow(b, quant, half + i);
        else for(k = 0; k < 64; k += 8) half[i + k] = 0;
    }
    for(i = 0; i < 64; i += 8) TransformColumn(half + i, out++, stripBytes);
}

/* Passes on the lines of a row of MCUs */
static void JpegRows(struct Jpeg *j, struct ImageSink *sink, int mcuY, ULONG *argb) {
    int line, x, n = j->vMax << 3, y = mcuY * n;

    for(line = 0; line < n && y < j->height; line++, y++) {
        const UBYTE *s[3];
        int i, shift[3];
        for(i = 0; i < j->n; i++) {
            struct Component *c = &j->c[i];
            int l = line;
            // 1, 2 or 4 times as many pixels as the component has
            for(x = c->v; x < j->vMax; x <<= 1) l >>= 1;
            shift[i] = 0;
            for(x = c->h; x < j->hMax; x <<= 1) shift[i]++;
            s[i] = c->strip + UMUL(l, c->stripBytes);
        }
        if(j->n == 1) for(x = 0; x < j->width; x++) {
            ULONG v = s[0][x];
            argb[x] = OPAQUE | (v << 16) | (v << 8) | v;
        }
        else if(j->adobe == 0) for(x = 0; x < j->width; x++)
            argb[x] = OPAQUE | ((ULONG)s[0][x >> shift[0]] << 16) | (s[1][x >> shift[1]] << 8) | s[2][x >> shift[2]];
        else if(shift[0] == 0 && shift[1] == shift[2]) {
            // As in most files: 1, 2 or 4 pixels have the same colour
            const UBYTE *lum = s[0], *cb = s[1], *cr = s[2], *stop;
            ULONG *p = argb;
            int left = j->width, count = 1 << shift[1];
            while(left > 0) {
                int blue = *cb++, red = *cr++;
                const UBYTE *r = j->clamp + 256 + j->red[red], *b = j->clamp + 256 + j->blue[blue],
                            *g = j->clamp + 256 + ((j->green1[blue] + j->green2[red]) >> 16);
                stop = lum + (count < left ? count : left);
                left -= count;
                while(lum != stop) {
                    ULONG l = *lum++;
#ifdef IMGTEST
                    *p++ = OPAQUE | ((ULONG)r[l] << 16) | (g[l] << 8) | b[l];
#else
                    // Quicker on the 68000 than shifting
                    UBYTE *c = (UBYTE *)p++;
                    *c++ = 0xFF;
                    *c++ = r[l];
                    *c++ = g[l];
                    *c = b[l];
#endif
                }
            }
        }
        else for(x = 0; x < j->width; x++) {
            int l = s[0][x >> shift[0]], cb = s[1][x >> shift[1]], cr = s[2][x >> shift[2]];
            int r = l + j->red[cr], g = l + ((j->green1[cb] + j->green2[cr]) >> 16), b = l + j->blue[cb];
            if((r | g | b) & ~255) {
                if(r < 0) r = 0; else if(r > 255) r = 255;
                if(g < 0) g = 0; else if(g > 255) g = 255;
                if(b < 0) b = 0; else if(b > 255) b = 255;
            }
            argb[x] = OPAQUE | ((ULONG)r << 16) | (g << 8) | b;
        }
        sink->row(sink, y, argb);
    }
}

static WORD *JpegStored(struct Component *c, int x, int y) {
    return c->coefs + ((UMUL(y, c->storeX) + x) << 6);
}

/* An RST marker is due: the numbers start again */
static BOOL JpegRestart(struct Jpeg *j) {
    int i;
    j->bits = 0;
    j->have = 0;
    j->zeros = 0;
    j->eobRun = 0;
    for(i = 0; i < j->n; i++) j->c[i].pred = 0;
    if(!j->marker) {
        while(j->in.end - j->in.p >= 2 && (j->in.p[0] != 0xFF || j->in.p[1] == 0 || j->in.p[1] == 0xFF)) j->in.p++;
        if(j->in.end - j->in.p < 2) return FALSE;
        j->marker = j->in.p[1];
        j->in.p += 2;
    }
    if(j->marker < 0xD0 || j->marker > 0xD7) return FALSE;
    j->marker = 0;
    return TRUE;
}

/* The data has ended in the middle of a scan */
static BOOL JpegEnded(struct Jpeg *j) {
    return (j->marker < 0xD0 || j->marker > 0xD7) && j->have < (LONG)j->zeros;
}

/*
 * Reads a scan
 *
 * @param parts (struct Component **) its components
 * @param sink (struct ImageSink *) gets the rows, NULL: only stored
 * @param rows (int *) counts the rows of MCUs that were passed on
 */
static void JpegScan(struct Jpeg *j, struct Component **parts, int n, struct ImageSink *sink, ULONG *argb, int *rows) {
    int nx = j->mcusX, ny = j->mcusY, x, y, i, bx, by, left = j->restart;

    if(n == 1) {
        nx = parts[0]->blocksX;
        ny = parts[0]->blocksY;
        if(sink) {
            // A single component: an MCU is one block, whatever h and v are
            nx = j->mcusX;
            ny = j->mcusY;
        }
    }
    j->bits = 0;
    j->have = 0;
    j->zeros = 0;
    j->marker = 0;
    j->eobRun = 0;
    for(i = 0; i < n; i++) parts[i]->pred = 0;

    for(y = 0; y < ny; y++) {
        for(x = 0; x < nx; x++) {
            if(j->restart && left-- == 0) {
                if(!JpegRestart(j)) return;
                left = j->restart - 1;
            }
            if(n == 1 && !sink) {
                WORD *b = JpegStored(parts[0], x, y);
                if(j->progressive) JpegRefine(j, parts[0], b);
                else JpegBlock(j, parts[0], b);
                continue;
            }
            for(i = 0; i < n; i++) {
                struct Component *c = parts[i];
                for(by = 0; by < c->v; by++) for(bx = 0; bx < c->h; bx++) {
                    int px = MUL(x, c->h) + bx;
                    if(!sink) {
                        WORD *b = JpegStored(c, px, MUL(y, c->v) + by);
                        if(j->progressive) JpegRefine(j, c, b);
                        else JpegBlock(j, c, b);
                    }
                    else {
                        int k;
                        for(k = 0; k < 64; k++) j->block[k] = 0;
                        JpegBlock(j, c, j->block);
                        JpegPixels(j->block, j->quant[c->quant], c->strip + (UMUL(by, c->stripBytes) << 3) + (px << 3), c->stripBytes);
                    }
                }
            }
        }
        if(sink) {
            JpegRows(j, sink, y, argb);
            (*rows)++;
        }
        if(JpegEnded(j)) return;
    }
}

static int DecodeJpeg(struct Input *in, struct ImageSink *sink) {
    struct Jpeg *j = ImgAlloc(sizeof(struct Jpeg));
    ULONG *argb = NULL;
    BOOL stored = FALSE, scans = FALSE;
    int i, rows = 0, result = IMG_ERROR;

    if(!j) return IMG_NO_MEMORY;
    j->in = *in;
    j->in.p += 2;
    j->adobe = -1;
    while(TRUE) {
        const UBYTE *p, *end;
        int m = j->marker, n;
        j->marker = 0;
        if(!m) {
            // Look for the next marker
            while(j->in.end - j->in.p >= 2 && (j->in.p[0] != 0xFF || j->in.p[1] == 0 || j->in.p[1] == 0xFF)) j->in.p++;
            if(j->in.end - j->in.p < 2) break;
            m = j->in.p[1];
            j->in.p += 2;
        }
        if(m == 0xD9) break;
        if(m == 0x01 || (m >= 0xD0 && m <= 0xD8)) continue;
        if(j->in.end - j->in.p < 2) break;
        p = j->in.p + 2;
        n = Get16(j->in.p);
        if(n < 2 || n > j->in.end - j->in.p) break;
        end = j->in.p += n;

        if(m == 0xDB) {
            while(end - p >= 65) {
                int wide = *p >> 4, t = *p & 3;
                p++;
                if(wide && end - p < 128) break;
                for(i = 0; i < 64; i++) {
                    j->quant[t][zigzag[i]] = wide ? Get16(p) : *p;
                    p += wide ? 2 : 1;
                }
            }
        }
        else if(m == 0xC4) {
            while(end - p >= 17) {
                struct JpegCode *t = (*p & 0x10) ? &j->acCodes[*p & 3] : &j->dcCodes[*p & 3];
                int k = 0;
                for(i = 1; i <= 16; i++) k += p[i];
                if(k > 256 || end - p < 17 + k) goto end;
                if(!JpegCodes(t, p + 1, p + 17, k)) goto end;
                p += 17 + k;
            }
        }
        else if(m == 0xDD && end - p >= 2) j->restart = Get16(p);
        else if(m == 0xEE && end - p >= 12 && Get32(p) == 0x41646F62) j->adobe = p[11];
        else if(m == 0xC0 || m == 0xC1 || m == 0xC2) {
            if(j->n || end - p < 6) goto end;
            j->progressive = m == 0xC2;
            j->height = Get16(p + 1);
            j->width = Get16(p + 3);
            n = p[5];
            if(p[0] != 8 || !GoodSize(j->width, j->height) || (n != 1 && n != 3) || end - p < 6 + 3 * n) goto end;
            j->hMax = j->vMax = 1;
            for(i = 0; i < n; i++) {
                struct Component *c = &j->c[i];
                c->id = p[6 + 3 * i];
                c->h = p[7 + 3 * i] >> 4;
                c->v = p[7 + 3 * i] & 15;
                c->quant = p[8 + 3 * i] & 3;
                if(n == 1) c->h = c->v = 1;	// means nothing then
                if((c->h != 1 && c->h != 2 && c->h != 4) || (c->v != 1 && c->v != 2 && c->v != 4)) goto end;
                if(c->h > j->hMax) j->hMax = c->h;
                if(c->v > j->vMax) j->vMax = c->v;
            }
            j->n = n;
            {
                int hs = j->hMax == 4 ? 5 : j->hMax == 2 ? 4 : 3, vs = j->vMax == 4 ? 5 : j->vMax == 2 ? 4 : 3;
                j->mcusX = (j->width + (1 << hs) - 1) >> hs;
                j->mcusY = (j->height + (1 << vs) - 1) >> vs;
                for(i = 0; i < n; i++) {
                    struct Component *c = &j->c[i];
                    // pixels of the component, then blocks
                    c->blocksX = (((MUL(j->width, c->h) + j->hMax - 1) >> (hs - 3)) + 7) >> 3;
                    c->blocksY = (((MUL(j->height, c->v) + j->vMax - 1) >> (vs - 3)) + 7) >> 3;
                    c->storeX = MUL(j->mcusX, c->h);
                    c->storeY = MUL(j->mcusY, c->v);
                }
            }
            if(!sink->size(sink, j->width, j->height)) {
                result = IMG_STOPPED;
                goto end;
            }
            result = IMG_NO_MEMORY;
            argb = ImgAlloc(j->width << 2);
            if(!argb) goto end;
            for(i = 0; i < n; i++) {
                struct Component *c = &j->c[i];
                c->stripBytes = c->storeX << 3;
                c->strip = ImgAlloc(UMUL(c->stripBytes, c->v) << 3);
                if(!c->strip) goto end;
            }
            result = IMG_ERROR;
            for(i = 0; i < 256; i++) {
                int d = i - 128;
                j->clamp[256 + i] = i;		// the ones before it stay 0
                j->clamp[512 + i] = 255;
                j->red[i] = (((MUL(d, 22970) << 2) + 32768) >> 16);	// 1.402
                j->blue[i] = (((MUL(d, 29032) << 2) + 32768) >> 16);	// 1.772
                j->green1[i] = -MUL(d, 22554);			// 0.344136
                j->green2[i] = -(MUL(d, 23401) << 1) + 32768;	// 0.714136
            }
        }
        else if(m == 0xDA) {
            struct Component *parts[3];
            int k, count;
            if(!j->n || p >= end) goto end;
            count = *p++;
            if(count < 1 || count > j->n || end - p < 2 * count + 3) goto end;
            for(i = 0; i < count; i++, p += 2) {
                for(k = 0; k < j->n && j->c[k].id != p[0]; k++);
                if(k == j->n) goto end;
                parts[i] = &j->c[k];
                parts[i]->dc = (p[1] >> 4) & 3;
                parts[i]->ac = p[1] & 3;
            }
            j->start = p[0];
            j->stop = p[1];
            j->high = p[2] >> 4;
            j->low = p[2] & 15;
            if(j->start > 63 || j->stop > 63 || j->low > 13) goto end;
            if(!j->progressive && !stored && count == j->n) {
                // The usual kind: needs only a strip of the picture
                JpegScan(j, parts, count, sink, argb, &rows);
                scans = TRUE;
                break;
            }
            if(j->progressive && j->start > 0 && count > 1) goto end;
            if(!stored) {
                stored = TRUE;
                for(i = 0; i < j->n; i++) {
                    struct Component *c = &j->c[i];
                    c->coefs = ImgAlloc(UMUL(c->storeX, c->storeY) << 7);
                    if(!c->coefs) {
                        result = IMG_NO_MEMORY;
                        goto end;
                    }
                }
            }
            JpegScan(j, parts, count, NULL, NULL, NULL);
            scans = TRUE;
            if(j->marker >= 0xD0 && j->marker <= 0xD7) j->marker = 0;
        }
        else if(m >= 0xC3 && m <= 0xCF && m != 0xC8 && m != 0xCC) goto end;	// lossless, arithmetic
    }
end:
    if(scans && result == IMG_ERROR) {
        if(stored) for(rows = 0; rows < j->mcusY; rows++) {
            for(i = 0; i < j->n; i++) {
                struct Component *c = &j->c[i];
                int x, y;
                for(y = 0; y < c->v; y++) for(x = 0; x < c->storeX; x++)
                    JpegPixels(JpegStored(c, x, MUL(rows, c->v) + y), j->quant[c->quant],
                               c->strip + (UMUL(y, c->stripBytes) << 3) + (x << 3), c->stripBytes);
            }
            JpegRows(j, sink, rows, argb);
        }
        else {
            // The file ended too early
            for(i = MUL(rows, j->vMax << 3); i < j->height; i++) {
                Clear(argb, j->width, 0);
                sink->row(sink, i, argb);
            }
        }
        result = IMG_OK;
    }
    for(i = 0; i < 3; i++) {
        if(j->c[i].coefs) ImgFree(j->c[i].coefs);
        if(j->c[i].strip) ImgFree(j->c[i].strip);
    }
    if(argb) ImgFree(argb);
    ImgFree(j);
    return result;
}

/* ------------------------------------------------------------- IFF ILBM */

static int DecodeIlbm(struct Input *in, struct ImageSink *sink) {
    const UBYTE *p = in->p + 12, *bmhd = NULL, *cmap = NULL;
    ULONG palette[256], camg = 0, *argb = NULL;
    UBYTE *line = NULL;
    int nColours = 0, i, result = IMG_ERROR;

    while(in->end - p >= 8) {
        ULONG id = Get32(p), n = Get32(p + 4);
        p += 8;
        if(n > (ULONG)(in->end - p)) n = in->end - p;
        if(id == 0x424D4844 && n >= 20) bmhd = p;
        else if(id == 0x434D4150) {
            cmap = p;
            for(nColours = 0; nColours < 256 && 3 * nColours + 2 < (int)n; nColours++);
        }
        else if(id == 0x43414D47 && n >= 4) camg = Get32(p);
        else if(id == 0x424F4459) {
            int w, h, depth, masking, packed, planes, rowBytes, y, x, transparent = -1;
            const UBYTE *end = p + n;
            BOOL ham, ended = FALSE;
            if(!bmhd) return IMG_ERROR;
            w = Get16(bmhd);
            h = Get16(bmhd + 2);
            depth = bmhd[8];
            masking = bmhd[9];
            packed = bmhd[10];
            if(!GoodSize(w, h) || packed > 1 || depth < 1 || (depth > 8 && depth != 24)) return IMG_ERROR;
            for(i = 0; i < 256; i++) {
                ULONG v = 0;
                if(i < nColours) v = ((ULONG)cmap[3 * i] << 16) | (cmap[3 * i + 1] << 8) | cmap[3 * i + 2];
                else if(!cmap && depth <= 8) {
                    v = (i << (8 - depth)) & 255;
                    v |= (v << 16) | (v << 8);
                }
                palette[i] = OPAQUE | v;
            }
            ham = (camg & 0x800) && (depth == 6 || depth == 8);
            if((camg & 0x80) && depth == 6 && !ham)	// Extra Halfbrite
                for(i = 0; i < 32; i++) palette[32 + i] = OPAQUE | ((palette[i] >> 1) & 0x7F7F7F);
            if(masking == 2) transparent = Get16(bmhd + 12);
            if(transparent >= 0 && transparent < 256 && !ham && depth <= 8) palette[transparent] = 0;
            if(!sink->size(sink, w, h)) return IMG_STOPPED;
            planes = depth + (masking == 1 ? 1 : 0);
            rowBytes = ((w + 15) >> 4) << 1;
            line = ImgAlloc(UMUL(rowBytes, planes));
            argb = ImgAlloc(w << 2);
            if(!line || !argb) {
                result = IMG_NO_MEMORY;
                break;
            }
            for(y = 0; y < h; y++) {
                ULONG colour = palette[0];
                if(!ended) for(i = 0; i < planes; i++) {
                    UBYTE *d = line + UMUL(i, rowBytes), *stop = d + rowBytes;
                    while(d < stop) {
                        int k = 0, v;
                        if(!packed) {
                            if(p >= end) break;
                            *d++ = *p++;
                            continue;
                        }
                        if(p >= end) break;
                        k = *p++;
                        if(k < 128) {
                            for(k++; k > 0 && p < end; k--, p++) if(d < stop) *d++ = *p;
                        }
                        else if(k > 128 && p < end) {
                            v = *p++;
                            for(k = 257 - k; k > 0 && d < stop; k--) *d++ = v;
                        }
                    }
                    if(d < stop) ended = TRUE;
                }
                if(ended) {
                    Clear(argb, w, 0);
                    sink->row(sink, y, argb);
                    continue;
                }
                result = IMG_OK;
                for(x = 0; x < w; x++) {
                    int at = x >> 3, bit = 0x80 >> (x & 7);
                    const UBYTE *s = line + at;
                    if(depth == 24) {
                        ULONG v = 0;
                        for(i = 0; i < 24; i++, s += rowBytes) {
                            // red, green, blue; each from the lowest bit
                            if(*s & bit) v |= (ULONG)1 << (i < 8 ? 16 + i : i < 16 ? i : i - 16);
                        }
                        argb[x] = OPAQUE | v;
                    }
                    else {
                        int v = 0;
                        for(i = 0; i < depth; i++, s += rowBytes) if(*s & bit) v |= 1 << i;
                        if(!ham) argb[x] = palette[v];
                        else {
                            int low = v & ((1 << (depth - 2)) - 1);
                            int c = depth == 6 ? (low << 4) | low : (low << 2) | (low >> 4);
                            switch(v >> (depth - 2)) {
                                case 0: colour = palette[low]; break;
                                case 1: colour = (colour & 0xFFFFFF00) | c; break;
                                case 2: colour = (colour & 0xFF00FFFF) | ((ULONG)c << 16); break;
                                case 3: colour = (colour & 0xFFFF00FF) | (c << 8); break;
                            }
                            argb[x] = colour;
                        }
                    }
                    if(masking == 1 && !(line[UMUL(depth, rowBytes) + at] & bit)) argb[x] = 0;
                }
                sink->row(sink, y, argb);
            }
            break;
        }
        p += n + (n & 1);
    }
    if(line) ImgFree(line);
    if(argb) ImgFree(argb);
    return result;
}

/* ---------------------------------------------------------------------- */

int ImgDecode(const UBYTE *data, ULONG length, struct ImageSink *sink) {
    struct Input in;
    in.p = data;
    in.end = data + length;
    if(length < 12) return IMG_ERROR;
    if(data[0] == 'G' && data[1] == 'I' && data[2] == 'F') return DecodeGif(&in, sink);
    if(Get32(data) == 0x89504E47) return DecodePng(&in, sink);
    if(data[0] == 0xFF && data[1] == 0xD8) return DecodeJpeg(&in, sink);
    if(Get32(data) == 0x464F524D && Get32(data + 8) == 0x494C424D) return DecodeIlbm(&in, sink);
    return IMG_ERROR;
}
