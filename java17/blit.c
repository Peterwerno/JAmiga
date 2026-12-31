/*
 * File:    java17/blit.c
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
 * Drawing into pictures in memory: pictures onto pictures, also with alpha,
 * larger, smaller and turned, and colours through a mask (smooth edges).
 */

#include "draw.h"
#include <math.h>

#define DOUBLEARG(n) (((union { jlong l; double d; }){ .l = ARGLONG(n) }).d)

/* c * 255 / a for colours that were multiplied with a */
static __inline__ unsigned long Divide(unsigned long a, unsigned long c) {
	return c >= a ? 255 : (c * ((0xff000000UL + a / 2) / a) + 0x800000UL) >> 24;
}

static unsigned long Multiplied(unsigned long p) {
	unsigned long a = p >> 24;

	if(a == 255) return p;
	if(!a) return 0;
	return a << 24 | MUL(a, p >> 16 & 255) << 16 | MUL(a, p >> 8 & 255) << 8 | MUL(a, p & 255);
}

static unsigned long Divided(unsigned long p) {
	unsigned long a = p >> 24, n, r, g, b;

	if(a == 255 || !a) return p;
	n = (0xff000000UL + a / 2) / a;
	r = p >> 16 & 255;
	g = p >> 8 & 255;
	b = p & 255;
	r = r >= a ? 255 : (r * n + 0x800000UL) >> 24;
	g = g >= a ? 255 : (g * n + 0x800000UL) >> 24;
	b = b >= a ? 255 : (b * n + 0x800000UL) >> 24;
	return a << 24 | r << 16 | g << 8 | b;
}

/*
 * Rows
 */

int IsPremultiplied(int format) { return format == IntArgbPre || format == FourByteAbgrPre; }

static int HasAlpha(int format) { return format == IntArgb || format == IntArgbPre || format == FourByteAbgr || format == FourByteAbgrPre || format == IntArgbBm || format == ByteIndexed; }

static __inline__ unsigned char *PixelAt(struct Surface *s, long x, long y) {
	unsigned char *base = s->array ? (unsigned char *)ELEMENTS(s->array) + (long)s->base : s->base;
	return base + y * s->scanStride + x * s->pixelStride;
}

void PrepareRow(JNIEnv *env, struct Row *row, struct Surface *s) {
	static long rgb;
	jobject colours;

	row->colours = NULL;
	row->count = 0;
	if(!s->colours) return;
	if(!rgb) rgb = FieldOf(env, "java/awt/image/IndexColorModel", "rgb", "[I");
	colours = (jobject)FIELD(s->colours, rgb);
	if(!colours) return;
	row->colours = ELEMENTS(colours);
	row->count = LENGTH(colours);
}

/* The pixels are beside each other, except in parts of other pictures (stride) */
static void FetchPixels(const struct Row *row, int format, const unsigned char *p, long stride, unsigned long *to, long count) {
	unsigned long v;

#define EACH(expression) while(count-- > 0) { expression; p += stride; } break
	switch(format) {
	case IntRgb: EACH(*to++ = 0xff000000UL | *(const unsigned long *)p);
	case IntArgb:
	case IntArgbPre: EACH(*to++ = *(const unsigned long *)p);
	case IntBgr: EACH(v = *(const unsigned long *)p; *to++ = 0xff000000UL | (v & 255) << 16 | (v & 0xff00) | (v >> 16 & 255));
	case IntArgbBm: EACH(v = *(const unsigned long *)p; *to++ = v & 0x1000000 ? v | 0xff000000UL : 0);
	case IntRgbx: EACH(*to++ = 0xff000000UL | *(const unsigned long *)p >> 8);
	case ThreeByteBgr: EACH(*to++ = 0xff000000UL | p[2] << 16 | p[1] << 8 | p[0]);
	case FourByteAbgr:
	case FourByteAbgrPre: EACH(*to++ = (unsigned long)p[0] << 24 | p[3] << 16 | p[2] << 8 | p[1]);
	case Ushort565Rgb: EACH(v = *(const unsigned short *)p; *to++ = 0xff000000UL | (v & 0xf800) << 8 | (v & 0xe000) << 3 | (v & 0x7e0) << 5 | (v & 0x600) >> 1 | (v & 31) << 3 | (v & 28) >> 2);
	case Ushort555Rgb: EACH(v = *(const unsigned short *)p; *to++ = 0xff000000UL | (v & 0x7c00) << 9 | (v & 0x7000) << 4 | (v & 0x3e0) << 6 | (v & 0x380) << 1 | (v & 31) << 3 | (v & 28) >> 2);
	case ByteGray: EACH(*to++ = 0xff000000UL | *p * 0x10101UL);
	case UshortGray: EACH(*to++ = 0xff000000UL | (*(const unsigned short *)p >> 8) * 0x10101UL);
	case ByteIndexed: EACH(*to++ = *p < row->count ? row->colours[*p] : 0);
	}
}

void FetchRow(const struct Row *row, int format, const unsigned char *from, unsigned long *to, long count) {
	static const unsigned char sizes[FORMATS] = { 4, 4, 4, 4, 4, 4, 3, 4, 4, 2, 2, 1, 2, 1 };

	FetchPixels(row, format, from, sizes[format], to, count);
}

void StoreRow(int format, unsigned char *p, const unsigned long *from, long count) {
	unsigned long v;

#undef EACH
#define EACH(size, expression) while(count-- > 0) { v = *from++; expression; p += size; } break
	switch(format) {
	case IntRgb:
	case IntArgb:
	case IntArgbPre: EACH(4, *(unsigned long *)p = v);
	case IntBgr: EACH(4, *(unsigned long *)p = (v & 255) << 16 | (v & 0xff00) | (v >> 16 & 255));
	case ThreeByteBgr: EACH(3, p[0] = v; p[1] = v >> 8; p[2] = v >> 16);
	case FourByteAbgr:
	case FourByteAbgrPre: EACH(4, p[0] = v >> 24; p[1] = v; p[2] = v >> 8; p[3] = v >> 16);
	case Ushort565Rgb: EACH(2, *(unsigned short *)p = (v >> 8 & 0xf800) | (v >> 5 & 0x7e0) | (v >> 3 & 31));
	case Ushort555Rgb: EACH(2, *(unsigned short *)p = (v >> 9 & 0x7c00) | (v >> 6 & 0x3e0) | (v >> 3 & 31));
	case ByteGray: EACH(1, *p = (77 * (v >> 16 & 255) + 150 * (v >> 8 & 255) + 29 * (v & 255) + 128) >> 8);
	case UshortGray: EACH(2, *(unsigned short *)p = (19672 * (v >> 16 & 255) + 38621 * (v >> 8 & 255) + 7500 * (v & 255)) >> 8);
	}
}

/*
 * Mixing
 */

void MixOf(JNIEnv *env, struct Mix *mix, jobject composite) {
	static long rule, alpha;

	mix->rule = 3;
	mix->alpha = 255;
	if(!composite || strcmp(CLASS((*env)->GetObjectClass(env, composite))->className, "java/awt/AlphaComposite")) return;
	if(!rule) {
		alpha = FieldOf(env, "java/awt/AlphaComposite", "extraAlpha", "F");
		rule = FieldOf(env, "java/awt/AlphaComposite", "rule", "I");
	}
	mix->rule = FIELD(composite, rule);
	mix->alpha = (int)(*(jfloat *)&FIELD(composite, alpha) * 255 + 0.5f);
}

/*
 * The rules of Porter and Duff: how much is taken of a picture depends on the
 * alpha of the other: none, all, alpha, or 255 - alpha.
 */
enum { None, All, Alpha, Rest };
static const unsigned char parts[13][2] = {
	{ None, None },
	{ None, None },	/* CLEAR */
	{ All, None },	/* SRC */
	{ All, Rest },	/* SRC_OVER */
	{ Rest, All },	/* DST_OVER */
	{ Alpha, None },	/* SRC_IN */
	{ None, Alpha },	/* DST_IN */
	{ Rest, None },	/* SRC_OUT */
	{ None, Rest },	/* DST_OUT */
	{ None, All },	/* DST */
	{ Alpha, Rest },	/* SRC_ATOP */
	{ Rest, Alpha },	/* DST_ATOP */
	{ Rest, Rest }	/* XOR */
};

static __inline__ unsigned long Part(int kind, unsigned long alpha) {
	return kind == None ? 0 : kind == All ? 255 : kind == Alpha ? alpha : 255 - alpha;
}

void MixRow(const struct Mix *mix, const unsigned long *from, int fromPremultiplied, unsigned long *to, int toPremultiplied, const unsigned char *mask, long count) {
	int fromPart = parts[mix->rule][0], toPart = parts[mix->rule][1];
	unsigned long extra = mix->alpha;

	for(; count > 0; count--, from++, to++) {
		unsigned long s = *from, d = *to, cover = mask ? *mask++ : 255;
		unsigned long sa, da, sf, df, a, r, g, b, m;

		if(!cover) continue;
		sa = s >> 24;
		if(extra != 255) sa = MUL(extra, sa);
		if(mix->rule == 3 && cover == 255) {
			if(sa == 255) {
				*to = s;
				continue;
			}
			if(!sa) continue;
		}
		da = d >> 24;
		sf = Part(fromPart, da);
		df = Part(toPart, sa);
		if(cover != 255) {
			sf = MUL(cover, sf);
			df = 255 - cover + MUL(cover, df);
		}
		if(sf) {
			a = MUL(sf, sa);
			m = fromPremultiplied ? MUL(sf, extra) : a;
			if(m == 255) {
				r = s >> 16 & 255;
				g = s >> 8 & 255;
				b = s & 255;
			} else {
				r = MUL(m, s >> 16 & 255);
				g = MUL(m, s >> 8 & 255);
				b = MUL(m, s & 255);
			}
		} else {
			if(df == 255) continue;
			a = r = g = b = 0;
		}
		if(df) {
			da = MUL(df, da);
			a += da;
			m = toPremultiplied ? df : da;
			if(m == 255) {
				r += d >> 16 & 255;
				g += d >> 8 & 255;
				b += d & 255;
			} else if(m) {
				r += MUL(m, d >> 16 & 255);
				g += MUL(m, d >> 8 & 255);
				b += MUL(m, d & 255);
			}
		}
		if(!toPremultiplied && a && a < 255) {
			r = Divide(a, r);
			g = Divide(a, g);
			b = Divide(a, b);
		}
		*to = a << 24 | r << 16 | g << 8 | b;
	}
}

/* Pixels for a row of a picture, which then has them */
static void PutRow(const struct Mix *mix, unsigned long *from, int fromFormat, unsigned char *p, int format, const unsigned char *mask, long count) {
	unsigned long to[PIXELS];
	long i;

	if(!mask && mix->rule == 2 && mix->alpha == 255) {
		// Only another format
		if(IsPremultiplied(fromFormat) && !IsPremultiplied(format)) for(i = 0; i < count; i++) from[i] = Divided(from[i]);
		else if(HasAlpha(fromFormat) && !IsPremultiplied(fromFormat) && IsPremultiplied(format)) for(i = 0; i < count; i++) from[i] = Multiplied(from[i]);
		StoreRow(format, p, from, count);
		return;
	}
	FetchRow(NULL, format, p, to, count);
	MixRow(mix, from, IsPremultiplied(fromFormat), to, IsPremultiplied(format), mask, count);
	StoreRow(format, p, to, count);
}

/*
 * One colour (not multiplied with its alpha) through a mask for area; with
 * a clip region or NULL
 */
void CoverMask(JNIEnv *env, struct Surface *s, int format, jobject region, unsigned long colour, const struct Mix *mix, struct Box *area, unsigned char *mask, long scan) {
	struct Clip clip;
	struct Box box;
	struct Mix plain;
	unsigned long from[PIXELS];
	long i, x, y, count;
	int opaque = (format == IntRgb || format == IntArgb || format == IntArgbPre) && colour >> 24 == 255 && (mix->rule == 3 || mix->rule == 2);

	plain.rule = mix->rule;
	plain.alpha = 255;
	colour = Multiplied(colour);
	StartClip(env, &clip, region, s, area->x1, area->y1, area->x2, area->y2);
	if(clip.bounds.x1 >= clip.bounds.x2) return;
	if(!opaque) for(i = 0; i < PIXELS && i < clip.bounds.x2 - clip.bounds.x1; i++) from[i] = colour;
	while(NextBox(&clip, &box)) {
		for(y = box.y1; y < box.y2; y++) {
			const unsigned char *m = mask ? mask + (y - area->y1) * scan - area->x1 : NULL;
			unsigned char *p = PixelAt(s, box.x1, y);

			if(opaque && m) {
				unsigned long *to = (unsigned long *)p;

				// (what text and most shapes are)
				for(x = box.x1; x < box.x2; x++, to++) {
					unsigned long cover = m[x], d, rest;

					if(!cover) continue;
					if(cover == 255) {
						*to = colour;
						continue;
					}
					d = *to;
					if(format != IntRgb && d >> 24 != 255) {
						MixRow(&plain, &colour, 1, to, format == IntArgbPre, &m[x], 1);
						continue;
					}
					rest = 255 - cover;
					*to = 0xff000000UL | (MUL(cover, colour >> 16 & 255) + MUL(rest, d >> 16 & 255)) << 16
						| (MUL(cover, colour >> 8 & 255) + MUL(rest, d >> 8 & 255)) << 8 | (MUL(cover, colour & 255) + MUL(rest, d & 255));
				}
				continue;
			}
			if(opaque) for(i = 0; i < PIXELS; i++) from[i] = colour;
			for(x = box.x1; x < box.x2; x += count) {
				count = box.x2 - x < PIXELS ? box.x2 - x : PIXELS;
				PutRow(&plain, from, IntArgbPre, p, format, m ? m + x : NULL, count);
				if(!m && plain.rule == 2 && !IsPremultiplied(format)) for(i = 0; i < count; i++) from[i] = colour;
				p += count * s->pixelStride;
			}
		}
		Touch(s, box.x1, box.y1, box.x2, box.y2);
	}
}

/*
 * Pictures
 */

struct Copy {
	struct Surface *from, *to;
	int fromFormat, toFormat;
	struct Row row;
	struct Mix mix;
	jobject region;
};

/* All loops with pictures begin with: this, SurfaceData from, SurfaceData to, Composite, Region */
static int StartCopy(JNIEnv *env, struct MethodFrame *frame, struct Copy *c) {
	long loop = LoopOf(env, OBJ(0));

	if(!(c->from = SurfaceOf(env, OBJ(1))) || !(c->to = SurfaceOf(env, OBJ(2)))) return 0;
	c->fromFormat = LOOP_FROM(loop);
	c->toFormat = LOOP_TO(loop);
	PrepareRow(env, &c->row, c->from);
	MixOf(env, &c->mix, OBJ(3));
	c->region = OBJ(4);
	if(c->mix.rule == 3 && c->mix.alpha == 255 && !HasAlpha(c->fromFormat)) c->mix.rule = 2;
	return 1;
}

/* Those formats that are copied as they are */
static int SameFormat(int from, int to) { return from == to || (to == IntRgb && from == IntArgb); }

static void CopyArea(JNIEnv *env, struct Copy *c, long sx, long sy, long x, long y, long width, long height, const unsigned char *mask, long scan, const unsigned long *background) {
	struct Clip clip;
	struct Box box;
	unsigned long from[PIXELS];
	long row, at, count, i, x2 = x + width, y2 = y + height;
	long dx = sx - x, dy = sy - y;
	int copies, upwards;

	// What there is of the source
	if(sx < 0) x -= sx;
	if(sy < 0) y -= sy;
	if(x2 + dx > c->from->width) x2 = c->from->width - dx;
	if(y2 + dy > c->from->height) y2 = c->from->height - dy;
	copies = !mask && !background && c->mix.rule == 2 && c->mix.alpha == 255 && SameFormat(c->fromFormat, c->toFormat);
	// (within one picture, from the other end if necessary)
	upwards = c->from->array == c->to->array && c->from->base == c->to->base && dy < 0;
	StartClip(env, &clip, c->region, c->to, x, y, x2, y2);
	while(NextBox(&clip, &box)) {
		for(i = 0; i < box.y2 - box.y1; i++) {
			unsigned char *p;
			const unsigned char *q;

			row = upwards ? box.y2 - 1 - i : box.y1 + i;
			p = PixelAt(c->to, box.x1, row);
			q = PixelAt(c->from, box.x1 + dx, row + dy);
			if(copies) {
				memmove(p, q, (box.x2 - box.x1) * c->to->pixelStride);
				continue;
			}
			for(at = box.x1; at < box.x2; at += count) {
				count = box.x2 - at < PIXELS ? box.x2 - at : PIXELS;
				FetchPixels(&c->row, c->fromFormat, q, c->from->pixelStride, from, count);
				if(background) {
					// The colour (of all bits) is behind the pixels
					static const struct Mix over = { 3, 255 };
					unsigned long colour[PIXELS];
					long k;

					for(k = 0; k < count; k++) colour[k] = *background;
					MixRow(&over, from, IsPremultiplied(c->fromFormat), colour, 0, NULL, count);
					PutRow(&c->mix, colour, IntArgb, p, c->toFormat, NULL, count);
				} else
				PutRow(&c->mix, from, c->fromFormat, p, c->toFormat, mask ? mask + row * scan + at : NULL, count);
				p += count * c->to->pixelStride;
				q += count * c->from->pixelStride;
			}
		}
		Touch(c->to, box.x1, box.y1, box.x2, box.y2);
	}
}

/* Blit(from, to, composite, region, int sx, int sy, int x, int y, int w, int h) */
static NATIVE(BlitPicture) {
	struct Copy c;

	if(StartCopy(env, frame, &c)) CopyArea(env, &c, ARG(5), ARG(6), ARG(7), ARG(8), ARG(9), ARG(10), NULL, 0, NULL);
}

/* BlitBg(from, to, composite, region, int background, int sx, int sy, int x, int y, int w, int h) */
static NATIVE(BlitBackground) {
	struct Copy c;
	unsigned long background = ARG(5);

	if(StartCopy(env, frame, &c)) CopyArea(env, &c, ARG(6), ARG(7), ARG(8), ARG(9), ARG(10), ARG(11), NULL, 0, &background);
}

/* MaskBlit(from, to, composite, region, int sx, int sy, int x, int y, int w, int h, byte[] mask, int offset, int scan) */
static NATIVE(BlitMask) {
	struct Copy c;
	const unsigned char *mask = OBJ(11) ? (unsigned char *)ELEMENTS(ARG(11)) + ARG(12) : NULL;
	long scan = ARG(13);

	if(!StartCopy(env, frame, &c)) return;
	// (so that the pixel at x, y of the picture is at y * scan + x)
	if(mask) mask -= (long)ARG(8) * scan + (long)ARG(7);
	CopyArea(env, &c, ARG(5), ARG(6), ARG(7), ARG(8), ARG(9), ARG(10), mask, scan, NULL);
}

/* Scale(from, to, composite, region, int sx1, sy1, sx2, sy2, double dx1, dy1, dx2, dy2): the nearest pixels */
static NATIVE(BlitScaled) {
	struct Copy c;
	struct Clip clip;
	struct Box box;
	long sx1 = ARG(5), sy1 = ARG(6), sx2 = ARG(7), sy2 = ARG(8), x, y, i, count, sx, sy, *columns;
	double dx1 = DOUBLEARG(9), dy1 = DOUBLEARG(11), dx2 = DOUBLEARG(13), dy2 = DOUBLEARG(15), scaleX, scaleY;
	unsigned long from[PIXELS];

	if(!StartCopy(env, frame, &c) || !(dx2 > dx1) || !(dy2 > dy1) || sx1 >= sx2 || sy1 >= sy2) return;
	scaleX = (sx2 - sx1) / (dx2 - dx1);
	scaleY = (sy2 - sy1) / (dy2 - dy1);
/* between two pixels: the left one, as the JDK does */
#define NEAREST(v) ((long)ceil((v) - 1e-9) - 1)
#define ROUND(v) ((long)ceil((v) < -1e9 ? -1e9 : (v) > 1e9 ? 1e9 : (v) - 0.5))
	StartClip(env, &clip, c.region, c.to, ROUND(dx1), ROUND(dy1), ROUND(dx2), ROUND(dy2));
	if(clip.bounds.x1 >= clip.bounds.x2) return;
	columns = malloc((clip.bounds.x2 - clip.bounds.x1) * sizeof(long));
	if(!columns) {
		RaiseException(env, "java/lang/OutOfMemoryError", NULL);
		return;
	}
	box.x1 = clip.bounds.x1;
	for(x = clip.bounds.x1; x < clip.bounds.x2; x++) {
		sx = sx1 + NEAREST((x + 0.5 - dx1) * scaleX);
		if(sx < sx1) sx = sx1;
		if(sx >= sx2) sx = sx2 - 1;
		columns[x - clip.bounds.x1] = sx * c.from->pixelStride;
	}
	{
		long left = clip.bounds.x1;

		while(NextBox(&clip, &box)) {
			for(y = box.y1; y < box.y2; y++) {
				unsigned char *p = PixelAt(c.to, box.x1, y);
				const unsigned char *q;

				sy = sy1 + NEAREST((y + 0.5 - dy1) * scaleY);
				if(sy < sy1) sy = sy1;
				if(sy >= sy2) sy = sy2 - 1;
				q = PixelAt(c.from, 0, sy);
				for(x = box.x1; x < box.x2; x += count) {
					count = box.x2 - x < PIXELS ? box.x2 - x : PIXELS;
					if(c.from->pixelStride == 4) {
						unsigned long pixels[PIXELS];

						for(i = 0; i < count; i++) pixels[i] = *(const unsigned long *)(q + columns[x - left + i]);
						FetchPixels(&c.row, c.fromFormat, (const unsigned char *)pixels, 4, from, count);
					} else for(i = 0; i < count; i++) FetchPixels(&c.row, c.fromFormat, q + columns[x - left + i], 0, &from[i], 1);
					PutRow(&c.mix, from, c.fromFormat, p, c.toFormat, NULL, count);
					p += count * c.to->pixelStride;
				}
			}
			Touch(c.to, box.x1, box.y1, box.x2, box.y2);
		}
	}
	free(columns);
}

/*
 * Turned pictures. Each pixel of the target asks for its place in the source;
 * between pixels there the colours are mixed (kind 2: of four, 3: of sixteen).
 */

struct Turn {
	struct Surface *from;
	struct Row row;
	int format, kind;
	long x1, y1, x2, y2;	/* the part of the source */
};

static unsigned long Sample(const struct Turn *t, long x, long y) {
	unsigned long p;

	x = x < t->x1 ? t->x1 : x >= t->x2 ? t->x2 - 1 : x;
	y = y < t->y1 ? t->y1 : y >= t->y2 ? t->y2 - 1 : y;
	FetchPixels(&t->row, t->format, PixelAt(t->from, x, y), 0, &p, 1);
	return IsPremultiplied(t->format) ? p : Multiplied(p);
}

static unsigned long Smooth(const struct Turn *t, long x, long y, long fx, long fy) {
	unsigned long p[4], result = 0;
	int shift;

	p[0] = Sample(t, x, y);
	p[1] = Sample(t, x + 1, y);
	p[2] = Sample(t, x, y + 1);
	p[3] = Sample(t, x + 1, y + 1);
	if(p[0] == p[1] && p[0] == p[2] && p[0] == p[3]) return p[0];
	for(shift = 0; shift < 32; shift += 8) {
		long a = p[0] >> shift & 255, b = p[1] >> shift & 255, c = p[2] >> shift & 255, d = p[3] >> shift & 255;

		a = (a << 8) + (b - a) * fx;
		c = (c << 8) + (d - c) * fx;
		result |= (unsigned long)(((a << 8) + (c - a) * fy + 0x8000) >> 16) << shift;
	}
	return result;
}

/* The weight of a pixel at a distance of d / 256 (Catmull-Rom), times 256 */
static double Weight(double d) {
	if(d < 0) d = -d;
	return d < 1 ? (1.5 * d - 2.5) * d * d + 1 : d < 2 ? ((-0.5 * d + 2.5) * d - 4) * d + 2 : 0;
}

static unsigned long Smoother(const struct Turn *t, long x, long y, long fx, long fy) {
	double sum[4] = { 0, 0, 0, 0 }, wx[4], w;
	unsigned long p, result = 0;
	long limit = 255;
	int i, k, n;

	for(i = 0; i < 4; i++) wx[i] = Weight(i - 1 - fx / 256.0);
	for(k = 0; k < 4; k++) {
		w = Weight(k - 1 - fy / 256.0);
		for(i = 0; i < 4; i++) {
			p = Sample(t, x + i - 1, y + k - 1);
			for(n = 0; n < 4; n++) sum[n] += (p >> 8 * n & 255) * w * wx[i];
		}
	}
	for(n = 3; n >= 0; n--) {
		long v = (long)floor(sum[n] + 0.5);

		if(v < 0) v = 0;
		if(v > limit) v = limit;
		if(n == 3) limit = v;	// (no colour is more than alpha)
		result |= (unsigned long)v << 8 * n;
	}
	return result;
}

/* Transform(MaskBlit, from, to, composite, region, AffineTransform, int kind, int sx1, sy1, sx2, sy2, dx1, dy1, dx2, dy2, int[] edges, int dx, int dy) */
static NATIVE(Transform) {
	static long fields[6];
	static const char *names[] = { "m00", "m10", "m01", "m11", "m02", "m12" };
	struct Surface *to = SurfaceOf(env, OBJ(3));
	struct Turn t;
	struct Clip clip;
	struct Box box;
	struct Mix mix = { 2, 255 };
	double m[6], px, py;
	long i, x, y, y1 = ARG(13), y2 = ARG(15), left = ARG(12), dx = ARG(17), dy = ARG(18), format = IntArgbPre;
	jint *edges = OBJ(16) ? ELEMENTS(ARG(16)) : NULL;
	unsigned long pixels[PIXELS];

	if(!to || !(t.from = SurfaceOf(env, OBJ(2)))) return;
	if(!OBJ(6)) {
		RaiseException(env, "java/lang/NullPointerException", "transform");
		return;
	}
	if(edges && LENGTH(ARG(16)) < (y2 - y1) * 2 + 2) {
		RaiseException(env, "java/lang/ArrayIndexOutOfBoundsException", "edges");
		return;
	}
	t.format = LOOP_FROM(LoopOf(env, OBJ(0)));
	t.kind = ARG(7);
	t.x1 = ARG(8);
	t.y1 = ARG(9);
	t.x2 = ARG(10);
	t.y2 = ARG(11);
	PrepareRow(env, &t.row, t.from);
	if(OBJ(1)) {
		format = LOOP_TO(LoopOf(env, OBJ(1)));
		MixOf(env, &mix, OBJ(4));
	}
	for(i = 0; i < 6; i++) {
		union { unsigned long l[2]; double d; } v;

		if(!fields[i]) fields[i] = FieldOf(env, "java/awt/geom/AffineTransform", names[i], "D");
		v.l[0] = (&FIELD(OBJ(6), fields[i]))[0];
		v.l[1] = (&FIELD(OBJ(6), fields[i]))[1];
		m[i] = v.d;
	}
	if(edges) {
		edges[0] = y1;
		edges[1] = y2;
		for(y = 0; y < y2 - y1; y++) edges[2 + 2 * y] = edges[3 + 2 * y] = left;
	}
	StartClip(env, &clip, OBJ(5), to, left, y1, ARG(14), y2);
	while(NextBox(&clip, &box)) {
		for(y = box.y1; y < box.y2; y++) {
			long first = -1, count = 0, last = box.x1;

			for(x = box.x1; x <= box.x2; x++) {
				int inside = 0;
				long sx = 0, sy = 0;

				if(x < box.x2) {
					px = m[0] * (x + dx + 0.5) + m[2] * (y + dy + 0.5) + m[4];
					py = m[1] * (x + dx + 0.5) + m[3] * (y + dy + 0.5) + m[5];
					inside = px >= t.x1 && px < t.x2 && py >= t.y1 && py < t.y2;
				}
				if(inside) {
					if(count == 0) first = x;
					if(t.kind == 1) {
						sx = (long)px;
						sy = (long)py;
						pixels[count] = Sample(&t, sx, sy);
					} else {
						px -= 0.5;
						py -= 0.5;
						sx = (long)floor(px);
						sy = (long)floor(py);
						pixels[count] = (t.kind == 2 ? Smooth : Smoother)(&t, sx, sy, (long)((px - sx) * 256), (long)((py - sy) * 256));
					}
					if(edges) {
						if(last == box.x1 && edges[2 + 2 * (y - y1)] == edges[3 + 2 * (y - y1)]) edges[2 + 2 * (y - y1)] = x;
						edges[3 + 2 * (y - y1)] = x + 1;
					}
					count++;
				}
				if(count && (!inside || count == PIXELS)) {
					PutRow(&mix, pixels, IntArgbPre, PixelAt(to, first, y), format, NULL, count);
					count = 0;
					if(!inside) break;	// (a row has only one part)
				}
			}
		}
		Touch(to, box.x1, box.y1, box.x2, box.y2);
	}
}

/*
 * A colour through a mask
 */

static unsigned long ColourOf(JNIEnv *env, jobject graphics) {
	static long argb;

	if(!argb) argb = FieldOf(env, "sun/java2d/SunGraphics2D", "eargb", "I");
	return FIELD(graphics, argb);
}

/* MaskFill(sg2d, surface, composite, int x, int y, int w, int h, byte[] mask, int offset, int scan) */
static NATIVE(FillMask) {
	struct Surface *s = SurfaceOf(env, OBJ(2));
	struct Mix mix;
	struct Box area = { ARG(4), ARG(5), ARG(4) + ARG(6), ARG(5) + ARG(7) };

	if(!s) return;
	MixOf(env, &mix, OBJ(3));
	CoverMask(env, s, LOOP_TO(LoopOf(env, OBJ(0))), NULL, ColourOf(env, OBJ(1)), &mix, &area, OBJ(8) ? (unsigned char *)ELEMENTS(ARG(8)) + ARG(9) : NULL, ARG(10));
}

/*
 * Parallelograms with smooth edges. For each row an edge adds the area to its
 * right to a pixel and those behind it (as differences); the sum along the row
 * is how much of a pixel is covered.
 */
struct Edge {
	double x1, y1, x2, y2;	/* y1 < y2 */
	double sign;
};

static void AddEdges(struct Edge *edges, int *count, double x, double y, double dx1, double dy1, double dx2, double dy2, double sign) {
	double px[5], py[5];
	int i;

	px[0] = px[4] = x;
	py[0] = py[4] = y;
	px[1] = x + dx1;
	py[1] = y + dy1;
	px[2] = px[1] + dx2;
	py[2] = py[1] + dy2;
	px[3] = x + dx2;
	py[3] = y + dy2;
	for(i = 0; i < 4; i++) {
		struct Edge *e = &edges[*count];
		int down = py[i] < py[i + 1];

		if(py[i] == py[i + 1]) continue;
		e->x1 = px[i + !down];
		e->y1 = py[i + !down];
		e->x2 = px[i + down];
		e->y2 = py[i + down];
		e->sign = down ? sign : -sign;
		(*count)++;
	}
}

/* The part of an edge in one row: from xa to xb while it goes h down */
static void AddArea(float *sums, long width, double xa, double xb, double h) {
	double low = xa < xb ? xa : xb, high = xa < xb ? xb : xa, slope, x1, x2, part;
	long i;

	if(low < 0) {
		// All of it, or a part, is left of the area: it covers whole pixels
		if(high <= 0) {
			sums[0] += h;
			return;
		}
		part = h * -low / (high - low);
		sums[0] += part;
		h -= part;
		low = 0;
	}
	if(low >= width) return;
	if(high > width) {
		h *= (width - low) / (high - low);
		high = width;
	}
	i = (long)low;
	if(high <= i + 1) {
		part = (low + high) / 2 - i;
		sums[i] += h * (1 - part);
		sums[i + 1] += h * part;
		return;
	}
	slope = h / (high - low);
	for(x1 = low; x1 < high; x1 = x2, i++) {
		x2 = i + 1 < high ? i + 1 : high;
		part = (x1 + x2) / 2 - i;
		sums[i] += slope * (x2 - x1) * (1 - part);
		sums[i + 1] += slope * (x2 - x1) * part;
	}
}

static void FillEdges(JNIEnv *env, struct MethodFrame *frame, const struct Edge *edges, int count) {
	static long region;
	struct Surface *s = SurfaceOf(env, OBJ(2));
	struct Mix mix;
	struct Clip clip;
	struct Box area;
	double x1 = 1e9, y1 = 1e9, x2 = -1e9, y2 = -1e9;
	unsigned long colour;
	float *sums;
	unsigned char *mask;
	long i, y, width, format;
	jobject r;

	if(!s) return;
	if(!region) region = FieldOf(env, "sun/java2d/SunGraphics2D", "clipRegion", "Lsun/java2d/pipe/Region;");
	r = (jobject)FIELD(OBJ(1), region);
	for(i = 0; i < count; i++) {
		if(edges[i].y1 < y1) y1 = edges[i].y1;
		if(edges[i].y2 > y2) y2 = edges[i].y2;
		if(edges[i].x1 < x1) x1 = edges[i].x1;
		if(edges[i].x2 < x1) x1 = edges[i].x2;
		if(edges[i].x1 > x2) x2 = edges[i].x1;
		if(edges[i].x2 > x2) x2 = edges[i].x2;
	}
	if(!(x1 < x2) || !(y1 < y2)) return;
#define WITHIN(v) ((v) < -1e9 ? -1e9 : (v) > 1e9 ? 1e9 : (v))
	StartClip(env, &clip, r, s, (long)floor(WITHIN(x1)), (long)floor(WITHIN(y1)), (long)ceil(WITHIN(x2)), (long)ceil(WITHIN(y2)));
	area = clip.bounds;
	width = area.x2 - area.x1;
	if(width <= 0 || area.y1 >= area.y2) return;
	sums = malloc((width + 2) * sizeof(float) + width);
	if(!sums) {
		RaiseException(env, "java/lang/OutOfMemoryError", NULL);
		return;
	}
	mask = (unsigned char *)&sums[width + 2];
	MixOf(env, &mix, OBJ(3));
	colour = ColourOf(env, OBJ(1));
	format = LOOP_TO(LoopOf(env, OBJ(0)));
	for(y = area.y1; y < area.y2; y++) {
		struct Box row = { area.x1, y, area.x2, y + 1 };
		float sum = 0;

		for(i = 0; i < width + 2; i++) sums[i] = 0;
		for(i = 0; i < count; i++) {
			const struct Edge *e = &edges[i];
			double top = e->y1 > y ? e->y1 : y, bottom = e->y2 < y + 1 ? e->y2 : y + 1, step;

			if(top >= bottom) continue;
			step = (e->x2 - e->x1) / (e->y2 - e->y1);
			AddArea(sums, width, e->x1 + (top - e->y1) * step - area.x1, e->x1 + (bottom - e->y1) * step - area.x1, (bottom - top) * e->sign);
		}
		for(i = 0; i < width; i++) {
			long v;

			sum += sums[i];
			v = (long)((sum < 0 ? -sum : sum) * 255.5f);
			mask[i] = v > 255 ? 255 : v;
		}
		CoverMask(env, s, format, r, colour, &mix, &row, mask, width);
	}
	free(sums);
}

/* FillAAPgram(sg2d, surface, composite, double x, y, dx1, dy1, dx2, dy2) */
static NATIVE(FillSmooth) {
	struct Edge edges[4];
	int count = 0;

	AddEdges(edges, &count, DOUBLEARG(4), DOUBLEARG(6), DOUBLEARG(8), DOUBLEARG(10), DOUBLEARG(12), DOUBLEARG(14), 1);
	FillEdges(env, frame, edges, count);
}

/* DrawAAPgram(..., double lw1, double lw2) */
static NATIVE(DrawSmooth) {
	struct Edge edges[8];
	double x = DOUBLEARG(4), y = DOUBLEARG(6), dx1 = DOUBLEARG(8), dy1 = DOUBLEARG(10), dx2 = DOUBLEARG(12), dy2 = DOUBLEARG(14), lw1 = DOUBLEARG(16), lw2 = DOUBLEARG(18);
	double hx = (dx1 * lw1 + dx2 * lw2) / 2, hy = (dy1 * lw1 + dy2 * lw2) / 2;
	int count = 0;

	AddEdges(edges, &count, x - hx, y - hy, dx1 * (1 + lw1), dy1 * (1 + lw1), dx2 * (1 + lw2), dy2 * (1 + lw2), 1);
	if(lw1 < 1 && lw2 < 1) AddEdges(edges, &count, x + hx, y + hy, dx1 * (1 - lw1), dy1 * (1 - lw1), dx2 * (1 - lw2), dy2 * (1 - lw2), -1);
	FillEdges(env, frame, edges, count);
}

/*
 * sun.java2d.pipe.SpanClipRenderer: a mask for a tile, only what is in a
 * region. band has the tile (x1, y1, x2, y2), and gets what remains.
 * fillTile(RegionIterator, byte[] mask, int offset, int scan, int[] band)
 */
static void ClipTile(JNIEnv *env, struct MethodFrame *frame, int fill) {
	static long region;
	unsigned char *mask = (unsigned char *)ELEMENTS(ARG(2)) + ARG(3);
	long scan = ARG(4), x, y, width, height;
	jint *band = ELEMENTS(ARG(5));
	struct Box tile = { band[0], band[1], band[2], band[3] }, got = { band[2], band[3], band[0], band[1] }, box;
	struct Surface all = { NULL };
	struct Clip clip;
	unsigned char *keep;

	if(!region) region = FieldOf(env, "sun/java2d/pipe/RegionIterator", "region", "Lsun/java2d/pipe/Region;");
	width = tile.x2 - tile.x1;
	height = tile.y2 - tile.y1;
	if(width <= 0 || height <= 0) return;
	keep = calloc(1, width * height);
	if(!keep) {
		RaiseException(env, "java/lang/OutOfMemoryError", NULL);
		return;
	}
	all.width = all.height = 0x7fffffff;
	StartClip(env, &clip, (jobject)FIELD(OBJ(1), region), &all, tile.x1, tile.y1, tile.x2, tile.y2);
	while(NextBox(&clip, &box)) {
		for(y = box.y1; y < box.y2; y++) memset(keep + (y - tile.y1) * width + box.x1 - tile.x1, 1, box.x2 - box.x1);
		if(box.x1 < got.x1) got.x1 = box.x1;
		if(box.y1 < got.y1) got.y1 = box.y1;
		if(box.x2 > got.x2) got.x2 = box.x2;
		if(box.y2 > got.y2) got.y2 = box.y2;
	}
	for(y = 0; y < height; y++) for(x = 0; x < width; x++) {
		if(!keep[y * width + x]) mask[y * scan + x] = 0;
		else if(fill) mask[y * scan + x] = 255;
	}
	free(keep);
	band[0] = got.x1;
	band[1] = got.y1;
	band[2] = got.x2;
	band[3] = got.y2;
}

static NATIVE(FillTile) { ClipTile(env, frame, 1); }
static NATIVE(EraseTile) { ClipTile(env, frame, 0); }

#define PICTURES "Lsun/java2d/SurfaceData;Lsun/java2d/SurfaceData;Ljava/awt/Composite;Lsun/java2d/pipe/Region;"
#define COVER "(Lsun/java2d/SunGraphics2D;Lsun/java2d/SurfaceData;Ljava/awt/Composite;"
#define TILE "(Lsun/java2d/pipe/RegionIterator;[BII[I)V"

static struct JNINativeMethod methods[] = {
	{ "sun/java2d/loops/Blit", "Blit", "(" PICTURES "IIIIII)V", BlitPicture, SPECIAL },
	{ "sun/java2d/loops/BlitBg", "BlitBg", "(" PICTURES "IIIIIII)V", BlitBackground, SPECIAL },
	{ "sun/java2d/loops/MaskBlit", "MaskBlit", "(" PICTURES "IIIIII[BII)V", BlitMask, SPECIAL },
	{ "sun/java2d/loops/ScaledBlit", "Scale", "(" PICTURES "IIIIDDDD)V", BlitScaled, SPECIAL },
	{ "sun/java2d/loops/TransformHelper", "Transform", "(Lsun/java2d/loops/MaskBlit;" PICTURES "Ljava/awt/geom/AffineTransform;IIIIIIIII[III)V", Transform, SPECIAL },
	{ "sun/java2d/loops/MaskFill", "MaskFill", COVER "IIII[BII)V", FillMask, SPECIAL },
	{ "sun/java2d/loops/MaskFill", "FillAAPgram", COVER "DDDDDD)V", FillSmooth, SPECIAL },
	{ "sun/java2d/loops/MaskFill", "DrawAAPgram", COVER "DDDDDDDD)V", DrawSmooth, SPECIAL },
	{ "sun/java2d/pipe/SpanClipRenderer", "initIDs", "(Ljava/lang/Class;Ljava/lang/Class;)V", J17_Nothing, SPECIAL },
	{ "sun/java2d/pipe/SpanClipRenderer", "fillTile", TILE, FillTile, SPECIAL },
	{ "sun/java2d/pipe/SpanClipRenderer", "eraseTile", TILE, EraseTile, SPECIAL },
};

struct JNINativeLibrary java17Blit = { "java17Blit", 1, COUNT(methods), methods };
