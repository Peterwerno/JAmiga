/*
 * File:    java17/draw.h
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
 * Drawing into pictures in memory (sun.java2d): what draw.c, shape.c, blit.c
 * and font.c share.
 */

#ifndef JAMIGA_DRAW_H
#define JAMIGA_DRAW_H

#include "java17.h"

/* How a pixel looks in memory */
enum Format {
	IntRgb, IntArgb, IntArgbPre, IntBgr, IntArgbBm, IntRgbx, ThreeByteBgr, FourByteAbgr, FourByteAbgrPre,
	Ushort565Rgb, Ushort555Rgb, ByteGray, UshortGray, ByteIndexed, FORMATS
};

struct Box {
	long x1, y1, x2, y2;	/* x2 and y2 are the first ones outside */
};

/* The picture (or window) behind a SurfaceData; its field pData has the address */
struct Surface {
	jobject array;		/* of the pixels, or null: base is the address */
	unsigned char *base;	/* of the pixel at 0, 0; or the offset in the array */
	long width, height;
	long pixelStride, scanStride;
	jobject colours;	/* an IndexColorModel, or null */
	struct Box dirty;	/* for windows: what was drawn since the last look */
	int watched;		/* a window shows it */
	int drawn;
	struct Box later;	/* where Java draws, without the loops */
	int again;		/* how often it is copied */
};

struct Surface *SurfaceOf(JNIEnv *env, jobject data);
void Touch(struct Surface *s, long x1, long y1, long x2, long y2);
/* window.c */
void SurfaceIsDirty(void);
void SurfaceIsGone(struct Surface *s);
long FieldOf(JNIEnv *env, const char *clazz, const char *name, const char *type);

/* A clip region (sun.java2d.pipe.Region), one rectangle after the other */
struct Clip {
	struct Box bounds;	/* the part that is wanted */
	const jint *bands;	/* or NULL: a rectangle */
	long end, band, span;
};
void StartClip(JNIEnv *env, struct Clip *c, jobject region, struct Surface *s, long x1, long y1, long x2, long y2);
int NextBox(struct Clip *c, struct Box *box);

/* Mixes colours as java.awt.AlphaComposite */
struct Mix {
	int rule;		/* those of AlphaComposite: 1 to 12 */
	int alpha;		/* 0 to 255 */
};
void MixOf(JNIEnv *env, struct Mix *mix, jobject composite);

/* Rows of pixels as 0xAARRGGBB. Some formats have the colours already
   multiplied with alpha (IsPremultiplied), then the result has, too */
struct Row {
	const unsigned long *colours;	/* of an indexed picture */
	long count;
};
int IsPremultiplied(int format);
void PrepareRow(JNIEnv *env, struct Row *row, struct Surface *s);
void FetchRow(const struct Row *row, int format, const unsigned char *from, unsigned long *to, long count);
void StoreRow(int format, unsigned char *to, const unsigned long *from, long count);
/* mask: coverage of each pixel, or NULL */
void MixRow(const struct Mix *mix, const unsigned long *from, int fromPremultiplied, unsigned long *to, int toPremultiplied, const unsigned char *mask, long count);

/* a * b / 255, rounded; exact */
#define MUL(a, b) (((unsigned long)(a) * (unsigned long)(b) * 0x10101UL + 0x800000UL) >> 24)

#define PIXELS 256	/* of a row at a time */

/* The formats of a native loop are in its number */
#define LOOP(from, to) (0x1000 | (from) << 6 | (to))
#define LOOP_FROM(n) ((n) >> 6 & 0x3f)
#define LOOP_TO(n) ((n) & 0x3f)
long LoopOf(JNIEnv *env, jobject primitive);

/* Pixels that are all the same */
struct Pen {
	int size;		/* bytes of a pixel */
	unsigned long pixel;
};
void FillBox(struct Surface *s, const struct Pen *pen, long x1, long y1, long x2, long y2);

/* The picture of a letter, as sun.font.StrikeCache gets it from font.c */
struct GlyphInfo {
	float advanceX, advanceY;
	unsigned short width, height, rowBytes;
	unsigned char managed;
	float topLeftX, topLeftY;
	void *cell;		/* (accelerated pipelines) */
	unsigned char *image;	/* coverage, 0 to 255 */
};

/* shape.c */
struct ShapeSpans;
int NextSpan(struct ShapeSpans *shape, jint *box);
/* blit.c */
void CoverMask(JNIEnv *env, struct Surface *s, int format, jobject region, unsigned long colour, const struct Mix *mix, struct Box *area, unsigned char *mask, long scan);

#endif
