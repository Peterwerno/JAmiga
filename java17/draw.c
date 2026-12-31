/*
 * File:    java17/draw.c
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
 * Drawing into pictures in memory: the native half of sun.java2d.loops. A
 * GraphicsPrimitive draws one kind of thing for one kind of pixel; OpenJDK has
 * slow ones in Java for all of them, those made here (RegisterLoops()) are for
 * the formats that matter. Lines, areas and text are here, pictures in blit.c.
 */

#include "draw.h"
#include <math.h>

/* The place of a field in an object, for FIELD() */
long FieldOf(JNIEnv *env, const char *clazz, const char *name, const char *type) {
	jclass c = (*env)->FindClass(env, clazz);
	return c ? (long)(*env)->GetFieldID(env, c, name, type) : 0;
}

/* (each caller keeps what it found) */
#define FIND(variable, clazz, name, type) if(!(variable)) (variable) = FieldOf(env, clazz, name, type)
#define GRAPHICS "sun/java2d/SunGraphics2D"

/*
 * Surfaces
 */

static long dataField;

struct Surface *SurfaceOf(JNIEnv *env, jobject data) {
	struct Surface *s;

	if(!data) {
		RaiseException(env, "java/lang/NullPointerException", "Surface");
		return NULL;
	}
	FIND(dataField, "sun/java2d/SurfaceData", "pData", "J");
	s = (struct Surface *)(&FIELD(data, dataField))[1];
	if(!s) {
		// (somebody has closed it)
		RaiseException(env, "sun/java2d/InvalidPipeException", "no pixels");
		return NULL;
	}
	return s;
}

static __inline__ unsigned char *PixelAt(struct Surface *s, long x, long y) {
	unsigned char *base = s->array ? (unsigned char *)ELEMENTS(s->array) + (long)s->base : s->base;
	return base + y * s->scanStride + x * s->pixelStride;
}

/* Something was drawn there */
void Touch(struct Surface *s, long x1, long y1, long x2, long y2) {
	int first;

	s->drawn = 1;
	if(!s->watched || x1 >= x2 || y1 >= y2) return;
	Forbid();
	if((first = s->dirty.x1 >= s->dirty.x2)) {
		s->dirty.x1 = x1;
		s->dirty.y1 = y1;
		s->dirty.x2 = x2;
		s->dirty.y2 = y2;
	} else {
		if(x1 < s->dirty.x1) s->dirty.x1 = x1;
		if(y1 < s->dirty.y1) s->dirty.y1 = y1;
		if(x2 > s->dirty.x2) s->dirty.x2 = x2;
		if(y2 > s->dirty.y2) s->dirty.y2 = y2;
	}
	Permit();
	if(first) SurfaceIsDirty();
}

static void FreeSurface(void *data) {
	SurfaceIsGone(data);
	free(data);
}

/* initRaster(Object array, int bitOffset, int offset, int width, int height, int pixelStride, int scanStride, IndexColorModel) */
static NATIVE(NewSurface) {
	struct Surface *s = calloc(1, sizeof(struct Surface));
	jclass disposer;
	jvalue args[3];

	if(!s) {
		RaiseException(env, "java/lang/OutOfMemoryError", NULL);
		return;
	}
	s->array = OBJ(1);
	s->base = (unsigned char *)(ARG(3) + ARG(2) / 8);
	s->width = ARG(4);
	s->height = ARG(5);
	s->pixelStride = ARG(6);
	s->scanStride = ARG(7);
	s->colours = OBJ(8);
	FIND(dataField, "sun/java2d/SurfaceData", "pData", "J");
	(&FIELD(OBJ(0), dataField))[0] = 0;
	(&FIELD(OBJ(0), dataField))[1] = (unsigned long)s;
	// The thread "Java2D Disposer" gives it back
	disposer = (*env)->FindClass(env, "sun/java2d/Disposer");
	args[0].l = OBJ(0);
	args[1].j = (jlong)(unsigned long)FreeSurface;
	args[2].j = (jlong)(unsigned long)s;
	if(disposer) (*env)->CallStaticVoidMethodA(env, disposer, (*env)->GetStaticMethodID(env, disposer, "addRecord", "(Ljava/lang/Object;JJ)V"), args);
}

/* DefaultDisposerRecord.invokeNativeDispose(long function, long data) */
static NATIVE(Dispose) { ((void (*)(void *))ARG(1))((void *)ARG(3)); }

/* isOpaqueGray(IndexColorModel) */
static NATIVE(IsOpaqueGray) {
	static long field;

	FIND(field, "java/awt/image/IndexColorModel", "allgrayopaque", "Z");
	RESULT(OBJ(0) && FIELD(OBJ(0), field));
}

/*
 * Clip regions
 */

void StartClip(JNIEnv *env, struct Clip *c, jobject region, struct Surface *s, long x1, long y1, long x2, long y2) {
	static long lox, loy, hix, hiy, bands, end;
	long v;

	c->bands = NULL;
	c->end = c->band = c->span = 0;
	if(x1 < 0) x1 = 0;
	if(y1 < 0) y1 = 0;
	if(x2 > s->width) x2 = s->width;
	if(y2 > s->height) y2 = s->height;
	if(region) {
		if(!end) {
			lox = FieldOf(env, "sun/java2d/pipe/Region", "lox", "I");
			loy = FieldOf(env, "sun/java2d/pipe/Region", "loy", "I");
			hix = FieldOf(env, "sun/java2d/pipe/Region", "hix", "I");
			hiy = FieldOf(env, "sun/java2d/pipe/Region", "hiy", "I");
			bands = FieldOf(env, "sun/java2d/pipe/Region", "bands", "[I");
			end = FieldOf(env, "sun/java2d/pipe/Region", "endIndex", "I");
		}
		if((v = (long)FIELD(region, lox)) > x1) x1 = v;
		if((v = (long)FIELD(region, loy)) > y1) y1 = v;
		if((v = (long)FIELD(region, hix)) < x2) x2 = v;
		if((v = (long)FIELD(region, hiy)) < y2) y2 = v;
		if(FIELD(region, bands)) {
			c->bands = ELEMENTS(FIELD(region, bands));
			c->end = (long)FIELD(region, end);
		}
	}
	c->bounds.x1 = x1;
	c->bounds.y1 = y1;
	c->bounds.x2 = x2;
	c->bounds.y2 = y2;
}

int NextBox(struct Clip *c, struct Box *box) {
	const jint *b;

	if(c->bounds.x1 >= c->bounds.x2 || c->bounds.y1 >= c->bounds.y2) return 0;
	if(!c->bands) {
		*box = c->bounds;
		c->bounds.x2 = c->bounds.x1;	// (that was all)
		return 1;
	}
	while(c->band < c->end) {
		// top, bottom, count, then left and right of each part
		b = c->bands + c->band;
		if(b[0] >= c->bounds.y2) return 0;
		if(b[1] <= c->bounds.y1 || c->span >= b[2]) {
			c->band += 3 + 2 * b[2];
			c->span = 0;
			continue;
		}
		box->y1 = b[0] > c->bounds.y1 ? b[0] : c->bounds.y1;
		box->y2 = b[1] < c->bounds.y2 ? b[1] : c->bounds.y2;
		box->x1 = b[3 + 2 * c->span];
		box->x2 = b[4 + 2 * c->span];
		c->span++;
		if(box->x1 < c->bounds.x1) box->x1 = c->bounds.x1;
		if(box->x2 > c->bounds.x2) box->x2 = c->bounds.x2;
		if(box->x1 < box->x2) return 1;
	}
	return 0;
}

/*
 * One colour. A pixel of more than two bytes that is no int has its lowest
 * byte first.
 */

static __inline__ void PutPixel(unsigned char *p, const struct Pen *pen) {
	unsigned long pixel = pen->pixel;

	switch(pen->size) {
	case 1: *p = pixel; break;
	case 2: *(unsigned short *)p = pixel; break;
	case 4: *(unsigned long *)p = pixel; break;
	case 5: p[3] = pixel >> 24;	/* four bytes */
	case 3:
		p[0] = pixel;
		p[1] = pixel >> 8;
		p[2] = pixel >> 16;
	}
}

static void FillRow(unsigned char *p, const struct Pen *pen, long count) {
	unsigned long pixel = pen->pixel;

	switch(pen->size) {
	case 1:
		memset(p, pixel, count);
		break;
	case 2:
		while(count-- > 0) {
			*(unsigned short *)p = pixel;
			p += 2;
		}
		break;
	case 4:
		{
			unsigned long *to = (unsigned long *)p;

			for(; count >= 4; count -= 4) {
				to[0] = to[1] = to[2] = to[3] = pixel;
				to += 4;
			}
			while(count-- > 0) *to++ = pixel;
		}
		break;
	default:
		while(count-- > 0) {
			PutPixel(p, pen);
			p += pen->size == 3 ? 3 : 4;
		}
	}
}

void FillBox(struct Surface *s, const struct Pen *pen, long x1, long y1, long x2, long y2) {
	unsigned char *p;
	long y;

	if(x1 >= x2 || y1 >= y2) return;
	p = PixelAt(s, x1, y1);
	for(y = y1; y < y2; y++) {
		FillRow(p, pen, x2 - x1);
		p += s->scanStride;
	}
	Touch(s, x1, y1, x2, y2);
}

/* What all loops of one colour begin with: this, SunGraphics2D, SurfaceData */
struct Work {
	struct Surface *surface;
	jobject region;
	struct Pen pen;
};

long LoopOf(JNIEnv *env, jobject primitive) {
	static long field;

	FIND(field, "sun/java2d/loops/GraphicsPrimitive", "pNativePrim", "J");
	return (long)(&FIELD(primitive, field))[1];
}

static int StartWork(JNIEnv *env, struct MethodFrame *frame, struct Work *w) {
	static long pixel, region;

	if(!(w->surface = SurfaceOf(env, OBJ(2)))) return 0;
	FIND(pixel, GRAPHICS, "pixel", "I");
	FIND(region, GRAPHICS, "clipRegion", "Lsun/java2d/pipe/Region;");
	w->pen.size = LoopOf(env, OBJ(0)) & 7;
	w->pen.pixel = FIELD(OBJ(1), pixel);
	w->region = (jobject)FIELD(OBJ(1), region);
	return 1;
}

static void FillClipped(JNIEnv *env, struct Work *w, long x1, long y1, long x2, long y2) {
	struct Clip clip;
	struct Box box;

	StartClip(env, &clip, w->region, w->surface, x1, y1, x2, y2);
	while(NextBox(&clip, &box)) FillBox(w->surface, &w->pen, box.x1, box.y1, box.x2, box.y2);
}

/* start + length + more, but not over the end of the numbers */
static long End(long start, long length, long more) {
	jlong end = (jlong)start + length + more;
	return end > 0x7fffffff ? 0x7fffffff : (long)end;
}

/* FillRect(sg2d, surface, int x, int y, int w, int h) */
static NATIVE(FillRect) {
	struct Work w;
	long x = ARG(3), y = ARG(4), width = ARG(5), height = ARG(6);

	if(width > 0 && height > 0 && StartWork(env, frame, &w)) FillClipped(env, &w, x, y, End(x, width, 0), End(y, height, 0));
}

/* DrawRect(sg2d, surface, int x, int y, int w, int h) */
static NATIVE(DrawRect) {
	struct Work w;
	long x = ARG(3), y = ARG(4), width = ARG(5), height = ARG(6), x2, y2;

	if(width < 0 || height < 0 || !StartWork(env, frame, &w)) return;
	x2 = End(x, width, 1);
	y2 = End(y, height, 1);
	if(width < 2 || height < 2) {
		FillClipped(env, &w, x, y, x2, y2);
		return;
	}
	FillClipped(env, &w, x, y, x2, y + 1);
	FillClipped(env, &w, x, y + 1, x + 1, y2 - 1);
	FillClipped(env, &w, x2 - 1, y + 1, x2, y2 - 1);
	FillClipped(env, &w, x, y2 - 1, x2, y2);
}

/*
 * A line in a rectangle. After n steps along its longer side a the line is
 * (2 * n * b + a) / (2 * a) steps to the side, so it can begin anywhere.
 */
static void LineInBox(struct Surface *s, const struct Pen *pen, const struct Box *box, long x1, long y1, long x2, long y2) {
	jlong dx = (jlong)x2 - x1, dy = (jlong)y2 - y1, a, b, first = 0, last, rest, side, low, high, start;
	long majorStep, minorStep, minor, lowest, highest, count;
	int wide, sign = 1, sideSign;
	unsigned char *p;

	wide = (dx < 0 ? -dx : dx) >= (dy < 0 ? -dy : dy);
	if(wide) {
		if(dx < 0) sign = -1;
		sideSign = dy < 0 ? -1 : 1;
		a = dx * sign;
		b = dy * sideSign;
		start = x1;
		low = box->x1;
		high = box->x2 - 1;
		minor = y1;
		lowest = box->y1;
		highest = box->y2 - 1;
		majorStep = s->pixelStride * sign;
		minorStep = s->scanStride * sideSign;
	} else {
		if(dy < 0) sign = -1;
		sideSign = dx < 0 ? -1 : 1;
		a = dy * sign;
		b = dx * sideSign;
		start = y1;
		low = box->y1;
		high = box->y2 - 1;
		minor = x1;
		lowest = box->x1;
		highest = box->x2 - 1;
		majorStep = s->scanStride * sign;
		minorStep = s->pixelStride * sideSign;
	}
	last = a;
	// The steps that are inside
	if(sign > 0) {
		if(start < low) first = low - start;
		if(start + last > high) last = high - start;
	} else {
		if(start > high) first = start - high;
		if(start - last < low) last = start - low;
	}
	if(a) {
		// steps to the side before it comes in, and after which it is out
		jlong in = sideSign > 0 ? (jlong)lowest - minor : (jlong)minor - highest;
		jlong out = sideSign > 0 ? (jlong)highest - minor : (jlong)minor - lowest;

		if(out < 0 || in > b) return;
		if(in > 0) {
			// the first n with 2nb + a >= 2a * in
			jlong n = ((2 * in - 1) * a + 2 * b - 1) / (2 * b);
			if(n > first) first = n;
		}
		if(out < b) {
			// the last n with 2nb + a < 2a * (out + 1)
			jlong n = ((2 * out + 1) * a - 1) / (2 * b);
			if(n < last) last = n;
		}
		if(first > last) return;
		side = (2 * first * b + a) / (2 * a);
		rest = (2 * first * b + a) % (2 * a) - 2 * a;
	} else {
		if(first > last || minor < lowest || minor > highest) return;
		side = 0;
		rest = -1;
	}
	count = (long)(last - first) + 1;
	{
		long major = (long)(start + sign * first), other = (long)(minor + sideSign * side);
		long majorEnd = (long)(start + sign * last), otherEnd = (long)(minor + sideSign * (a ? (2 * last * b + a) / (2 * a) : 0));

		p = wide ? PixelAt(s, major, other) : PixelAt(s, other, major);
		if(s->watched) {
			long l = major < majorEnd ? major : majorEnd, h = major < majorEnd ? majorEnd : major;
			long ol = other < otherEnd ? other : otherEnd, oh = other < otherEnd ? otherEnd : other;
			if(wide) Touch(s, l, ol, h + 1, oh + 1);
			else Touch(s, ol, l, oh + 1, h + 1);
		}
	}
	if(!b && wide) {
		if(sign < 0) p -= (count - 1) * s->pixelStride;
		if(s->pixelStride == (pen->size == 5 ? 4 : pen->size)) {
			FillRow(p, pen, count);
			return;
		}
		if(sign < 0) majorStep = -majorStep;
	}
	while(count-- > 0) {
		PutPixel(p, pen);
		p += majorStep;
		rest += 2 * b;
		if(rest >= 0) {
			p += minorStep;
			rest -= 2 * a;
		}
	}
}

static void Line(JNIEnv *env, struct Work *w, long x1, long y1, long x2, long y2) {
	struct Clip clip;
	struct Box box;

	StartClip(env, &clip, w->region, w->surface, x1 < x2 ? x1 : x2, y1 < y2 ? y1 : y2, End(x1 < x2 ? x2 : x1, 1, 0), End(y1 < y2 ? y2 : y1, 1, 0));
	while(NextBox(&clip, &box)) LineInBox(w->surface, &w->pen, &box, x1, y1, x2, y2);
}

/* DrawLine(sg2d, surface, int x1, int y1, int x2, int y2) */
static NATIVE(DrawLine) {
	struct Work w;

	if(StartWork(env, frame, &w)) Line(env, &w, ARG(3), ARG(4), ARG(5), ARG(6));
}

/* DrawPolygons(sg2d, surface, int[] x, int[] y, int[] counts, int polygons, int dx, int dy, boolean close) */
static NATIVE(DrawPolygons) {
	struct Work w;
	const jint *x, *y, *counts;
	long i, n, dx = ARG(7), dy = ARG(8), points;

	if(!StartWork(env, frame, &w)) return;
	if(!ARG(3) || !ARG(4) || !ARG(5)) {
		RaiseException(env, "java/lang/NullPointerException", "coordinate array");
		return;
	}
	points = LENGTH(ARG(3)) < LENGTH(ARG(4)) ? LENGTH(ARG(3)) : LENGTH(ARG(4));
	if(LENGTH(ARG(5)) < (long)ARG(6)) {
		RaiseException(env, "java/lang/ArrayIndexOutOfBoundsException", "polygon length array size");
		return;
	}
	x = ELEMENTS(ARG(3));
	y = ELEMENTS(ARG(4));
	counts = ELEMENTS(ARG(5));
	for(i = 0; i < (long)ARG(6); i++) {
		n = counts[i];
		if(n <= 0) continue;
		if(n > points) {
			RaiseException(env, "java/lang/ArrayIndexOutOfBoundsException", "coordinate array length");
			return;
		}
		points -= n;
		if(n == 1) {
			// (a point, if it is closed)
			x++;
			y++;
			continue;
		}
		{
			long k;

			for(k = 1; k < n; k++) Line(env, &w, x[k - 1] + dx, y[k - 1] + dy, x[k] + dx, y[k] + dy);
			if(ARG(9) && (x[0] != x[n - 1] || y[0] != y[n - 1])) Line(env, &w, x[n - 1] + dx, y[n - 1] + dy, x[0] + dx, y[0] + dy);
		}
		x += n;
		y += n;
	}
}

/* FillSpans(sg2d, surface, int pixel, long iterator, SpanIterator) */
static NATIVE(FillSpans) {
	struct Work w;
	struct ShapeSpans *shape = (struct ShapeSpans *)ARG(5);
	jmethodID next = NULL;
	jintArray place = NULL;
	jvalue arg;
	jint span[4];

	if(!StartWork(env, frame, &w)) return;
	w.pen.pixel = ARG(3);
	if(!shape) {
		next = (*env)->GetMethodID(env, (*env)->GetObjectClass(env, OBJ(6)), "nextSpan", "([I)Z");
		place = (*env)->NewIntArray(env, 4);
		if(!next || !place) return;
	}
	for(;;) {
		struct Box box;

		if(shape) {
			if(!NextSpan(shape, span)) return;
		} else {
			arg.l = place;
			if(!(*env)->CallBooleanMethodA(env, OBJ(6), next, &arg) || (*env)->ExceptionOccurred(env)) return;
			memcpy(span, ELEMENTS(place), sizeof(span));
		}
		// (the iterator knows the clip region)
		box.x1 = span[0] < 0 ? 0 : span[0];
		box.y1 = span[1] < 0 ? 0 : span[1];
		box.x2 = span[2] > w.surface->width ? w.surface->width : span[2];
		box.y2 = span[3] > w.surface->height ? w.surface->height : span[3];
		FillBox(w.surface, &w.pen, box.x1, box.y1, box.x2, box.y2);
	}
}

/*
 * Parallelograms without smooth edges: in each row the pixels whose middle is
 * inside, as in all shapes.
 */
struct Side {
	double x, y1, y2, step;	/* x at y1, and how much it moves in a row */
};

static void AddSide(struct Side *sides, int *count, double x1, double y1, double x2, double y2) {
	struct Side *s = &sides[*count];

	if(y1 == y2) return;
	if(y1 > y2) {
		double t = y1;
		y1 = y2;
		y2 = t;
		t = x1;
		x1 = x2;
		x2 = t;
	}
	s->x = x1;
	s->y1 = y1;
	s->y2 = y2;
	s->step = (x2 - x1) / (y2 - y1);
	(*count)++;
}

static double Limit(double v) { return v < -1e9 ? -1e9 : v > 1e9 ? 1e9 : v; }

/* Even-odd, so an inner parallelogram is a hole */
static void FillSides(JNIEnv *env, struct Work *w, const struct Side *sides, int count) {
	double low = 1e10, high = -1e10, x[8], t;
	long y, y1, y2;
	int i, k, n;

	for(i = 0; i < count; i++) {
		if(sides[i].y1 < low) low = sides[i].y1;
		if(sides[i].y2 > high) high = sides[i].y2;
	}
	if(low >= high) return;
	y1 = (long)ceil(Limit(low) - 0.5);
	y2 = (long)ceil(Limit(high) - 0.5);
	if(y1 < 0) y1 = 0;
	if(y2 > w->surface->height) y2 = w->surface->height;
	for(y = y1; y < y2; y++) {
		n = 0;
		for(i = 0; i < count; i++) {
			if(y + 0.5 < sides[i].y1 || y + 0.5 >= sides[i].y2) continue;
			t = sides[i].x + (y + 0.5 - sides[i].y1) * sides[i].step;
			for(k = n++; k > 0 && x[k - 1] > t; k--) x[k] = x[k - 1];
			x[k] = t;
		}
		for(i = 0; i + 1 < n; i += 2) FillClipped(env, w, (long)ceil(Limit(x[i]) - 0.5), y, (long)ceil(Limit(x[i + 1]) - 0.5), y + 1);
	}
}

#define DOUBLEARG(n) (((union { jlong l; double d; }){ .l = ARGLONG(n) }).d)

static void AddSides(struct Side *sides, int *count, double x, double y, double dx1, double dy1, double dx2, double dy2) {
	AddSide(sides, count, x, y, x + dx1, y + dy1);
	AddSide(sides, count, x + dx1, y + dy1, x + dx1 + dx2, y + dy1 + dy2);
	AddSide(sides, count, x + dx1 + dx2, y + dy1 + dy2, x + dx2, y + dy2);
	AddSide(sides, count, x + dx2, y + dy2, x, y);
}

/* FillParallelogram(sg2d, surface, double x, double y, double dx1, double dy1, double dx2, double dy2) */
static NATIVE(FillParallelogram) {
	struct Work w;
	struct Side sides[4];
	int count = 0;

	if(!StartWork(env, frame, &w)) return;
	AddSides(sides, &count, DOUBLEARG(3), DOUBLEARG(5), DOUBLEARG(7), DOUBLEARG(9), DOUBLEARG(11), DOUBLEARG(13));
	FillSides(env, &w, sides, count);
}

/* DrawParallelogram(..., double lw1, double lw2): the line has that width, as parts of the sides */
static NATIVE(DrawParallelogram) {
	struct Work w;
	struct Side sides[8];
	double x = DOUBLEARG(3), y = DOUBLEARG(5), dx1 = DOUBLEARG(7), dy1 = DOUBLEARG(9), dx2 = DOUBLEARG(11), dy2 = DOUBLEARG(13);
	double lw1 = DOUBLEARG(15), lw2 = DOUBLEARG(17), ox, oy;
	int count = 0;

	if(!StartWork(env, frame, &w)) return;
	ox = x - (dx1 * lw1 + dx2 * lw2) / 2;
	oy = y - (dy1 * lw1 + dy2 * lw2) / 2;
	AddSides(sides, &count, ox, oy, dx1 * (1 + lw1), dy1 * (1 + lw1), dx2 * (1 + lw2), dy2 * (1 + lw2));
	if(lw1 < 1 && lw2 < 1) {
		ox = x + (dx1 * lw1 + dx2 * lw2) / 2;
		oy = y + (dy1 * lw1 + dy2 * lw2) / 2;
		AddSides(sides, &count, ox, oy, dx1 * (1 - lw1), dy1 * (1 - lw1), dx2 * (1 - lw2), dy2 * (1 - lw2));
	}
	FillSides(env, &w, sides, count);
}

/*
 * Text: the pictures of the letters are in memory (struct GlyphInfo, font.c)
 */

/* DrawGlyphList(sg2d, surface, GlyphList, int from, int to), also with smooth edges */
static void DrawGlyphs(JNIEnv *env, struct MethodFrame *frame, int smooth) {
	static long images, positions, use, gx, gy, argb, region;
	struct Surface *s = SurfaceOf(env, OBJ(2));
	jobject list = OBJ(3), clipRegion;
	const jlong *image;
	const jfloat *position;
	float x, y;
	long i, format = LOOP_TO(LoopOf(env, OBJ(0)));
	unsigned long colour;
	struct Work w;
	struct Mix over = { 3, 255 };

	if(!s) return;
	if(!images) {
		positions = FieldOf(env, "sun/font/GlyphList", "positions", "[F");
		use = FieldOf(env, "sun/font/GlyphList", "usePositions", "Z");
		gx = FieldOf(env, "sun/font/GlyphList", "x", "F");
		gy = FieldOf(env, "sun/font/GlyphList", "y", "F");
		argb = FieldOf(env, GRAPHICS, "eargb", "I");
		region = FieldOf(env, GRAPHICS, "clipRegion", "Lsun/java2d/pipe/Region;");
		images = FieldOf(env, "sun/font/GlyphList", "images", "[J");
	}
	if(!smooth && !StartWork(env, frame, &w)) return;
	colour = FIELD(OBJ(1), argb);
	clipRegion = (jobject)FIELD(OBJ(1), region);
	image = ELEMENTS(FIELD(list, images));
	position = FIELD(list, use) && FIELD(list, positions) ? ELEMENTS(FIELD(list, positions)) : NULL;
	x = *(jfloat *)&FIELD(list, gx);
	y = *(jfloat *)&FIELD(list, gy);
	for(i = 0; i < (long)ARG(5); i++) {
		const struct GlyphInfo *g = (const struct GlyphInfo *)(unsigned long)image[i];
		float px = x, py = y;
		struct Box area;

		if(!g) continue;
		if(position) {
			px += position[2 * i];
			py += position[2 * i + 1];
		} else {
			x += g->advanceX;
			y += g->advanceY;
		}
		if(i < (long)ARG(4) || !g->image) continue;
		area.x1 = (long)floor(px + g->topLeftX + 0.5f);
		area.y1 = (long)floor(py + g->topLeftY + 0.5f);
		area.x2 = area.x1 + g->width;
		area.y2 = area.y1 + g->height;
		if(smooth) CoverMask(env, s, format, clipRegion, colour, &over, &area, g->image, g->rowBytes);
		else {
			struct Clip clip;
			struct Box box;
			long row, column;

			StartClip(env, &clip, clipRegion, s, area.x1, area.y1, area.x2, area.y2);
			while(NextBox(&clip, &box)) {
				for(row = box.y1; row < box.y2; row++) {
					const unsigned char *mask = g->image + (row - area.y1) * g->rowBytes - area.x1;
					unsigned char *p = PixelAt(s, box.x1, row);

					for(column = box.x1; column < box.x2; column++) {
						if(mask[column]) PutPixel(p, &w.pen);
						p += s->pixelStride;
					}
				}
				Touch(s, box.x1, box.y1, box.x2, box.y2);
			}
		}
	}
}

static NATIVE(DrawGlyphList) { DrawGlyphs(env, frame, 0); }
static NATIVE(DrawGlyphListAA) { DrawGlyphs(env, frame, 1); }

/*
 * The loops there are. GraphicsPrimitiveMgr.registerNativeLoops()
 */

static const char *formatNames[FORMATS] = {
	"IntRgb", "IntArgb", "IntArgbPre", "IntBgr", "IntArgbBm", "IntRgbx", "ThreeByteBgr", "FourByteAbgr", "FourByteAbgrPre",
	"Ushort565Rgb", "Ushort555Rgb", "ByteGray", "UshortGray", "ByteIndexed"
};

struct Kinds {
	const char *name;
	int kind;
};
#define SOLID 0		/* the same for all pixels of a size */
#define COLOURED 1	/* a colour is mixed with a pixel */
#define PICTURE 2	/* a picture onto another */
#define MASKED 3	/* the same from pictures where some pixels are missing */
#define HELPER 4	/* only to IntArgbPre */

static const struct Kinds kinds[] = {
	{ "FillRect", SOLID }, { "DrawRect", SOLID }, { "DrawLine", SOLID }, { "DrawPolygons", SOLID }, { "FillSpans", SOLID },
	{ "FillParallelogram", SOLID }, { "DrawParallelogram", SOLID }, { "DrawGlyphList", SOLID },
	{ "DrawGlyphListAA", COLOURED }, { "MaskFill", COLOURED },
	{ "Blit", PICTURE }, { "ScaledBlit", PICTURE }, { "MaskBlit", PICTURE }, { "BlitBg", MASKED }, { "TransformHelper", HELPER }
};
static const struct Kinds sizes[] = { { "AnyByte", 1 }, { "AnyShort", 2 }, { "AnyInt", 4 }, { "Any3Byte", 3 }, { "Any4Byte", 5 } };

#define SURFACE "Lsun/java2d/loops/SurfaceType;"
#define COMPOSITE "Lsun/java2d/loops/CompositeType;"

static jobject Constant(JNIEnv *env, const char *clazz, const char *type, const char *name) {
	jclass c = (*env)->FindClass(env, clazz);
	return c ? (*env)->GetStaticObjectField(env, c, (*env)->GetStaticFieldID(env, c, name, type)) : NULL;
}

struct Loops {
	jobjectArray array;
	long count;
};

static void AddLoop(JNIEnv *env, struct Loops *loops, jclass clazz, jmethodID make, long number, jobject from, jobject mix, jobject to) {
	jvalue args[4];
	jobject loop;

	if((*env)->ExceptionOccurred(env)) return;
	if(!loops->array) {
		loops->count++;
		return;
	}
	args[0].j = number;
	args[1].l = from;
	args[2].l = mix;
	args[3].l = to;
	loop = (*env)->NewObjectA(env, clazz, make, args);
	if(loop) {
		(*env)->SetObjectArrayElement(env, loops->array, loops->count++, loop);
		(*env)->DeleteLocalRef(env, loop);
	}
}

static NATIVE(RegisterLoops) {
	jobject formats[FORMATS], bySize[COUNT(sizes)], colour, copy, any;
	jclass manager = (*env)->FindClass(env, "sun/java2d/loops/GraphicsPrimitiveMgr");
	jclass base = (*env)->FindClass(env, "sun/java2d/loops/GraphicsPrimitive"), clazz;
	struct Loops loops = { NULL, 0 };
	char name[64];
	jmethodID make;
	jvalue arg;
	int i, k, n;

	for(i = 0; i < FORMATS; i++) formats[i] = Constant(env, "sun/java2d/loops/SurfaceType", SURFACE, formatNames[i]);
	for(i = 0; i < COUNT(sizes); i++) bySize[i] = Constant(env, "sun/java2d/loops/SurfaceType", SURFACE, sizes[i].name);
	colour = Constant(env, "sun/java2d/loops/SurfaceType", SURFACE, "AnyColor");
	copy = Constant(env, "sun/java2d/loops/CompositeType", COMPOSITE, "SrcNoEa");
	any = Constant(env, "sun/java2d/loops/CompositeType", COMPOSITE, "AnyAlpha");
	// (counts them first)
	for(;;) {
		for(k = 0; k < COUNT(kinds); k++) {
			sprintf(name, "sun/java2d/loops/%s", kinds[k].name);
			clazz = (*env)->FindClass(env, name);
			make = clazz ? (*env)->GetMethodID(env, clazz, "<init>", "(J" SURFACE COMPOSITE SURFACE ")V") : NULL;
			if(!make) return;
			if(kinds[k].kind == SOLID) for(i = 0; i < COUNT(sizes); i++) AddLoop(env, &loops, clazz, make, 0x1000 | sizes[i].kind, colour, copy, bySize[i]);
			else if(kinds[k].kind == HELPER) for(i = 0; i < FORMATS; i++) AddLoop(env, &loops, clazz, make, LOOP(i, IntArgbPre), formats[i], copy, formats[IntArgbPre]);
			else for(i = 0; i < FORMATS; i++) {
				// Into pictures with a palette: Java looks for the colours
				if(i == ByteIndexed || i == IntArgbBm || i == IntRgbx) continue;
				if(kinds[k].kind == COLOURED) AddLoop(env, &loops, clazz, make, LOOP(0, i), colour, kinds[k].name[0] == 'D' ? copy : any, formats[i]);
				else for(n = 0; n < FORMATS; n++) {
					if(kinds[k].kind == MASKED && n != IntArgbBm && n != ByteIndexed && n != IntArgb) continue;
					AddLoop(env, &loops, clazz, make, LOOP(n, i), formats[n], any, formats[i]);
				}
			}
		}
		if((*env)->ExceptionOccurred(env)) return;
		if(loops.array) break;
		loops.array = (*env)->NewObjectArray(env, loops.count, base, NULL);
		loops.count = 0;
		if(!loops.array) return;
	}
	arg.l = loops.array;
	(*env)->CallStaticVoidMethodA(env, manager, (*env)->GetStaticMethodID(env, manager, "register", "([Lsun/java2d/loops/GraphicsPrimitive;)V"), &arg);
	// (those for shapes are in Java)
	clazz = (*env)->FindClass(env, "sun/java2d/loops/AmigaPaths");
	if(clazz) (*env)->CallStaticVoidMethodA(env, clazz, (*env)->GetStaticMethodID(env, clazz, "register", "()V"), NULL);
}

#define DRAWN "(Lsun/java2d/SunGraphics2D;Lsun/java2d/SurfaceData;"
#define DRAW(name, type, function) { "sun/java2d/loops/" name, name, DRAWN type ")V", function, SPECIAL }
#define NO_IDS(clazz) { clazz, "initIDs", "()V", J17_Nothing, SPECIAL }

static struct JNINativeMethod methods[] = {
	{ "sun/java2d/loops/GraphicsPrimitiveMgr", "initIDs", "(Ljava/lang/Class;Ljava/lang/Class;Ljava/lang/Class;Ljava/lang/Class;Ljava/lang/Class;Ljava/lang/Class;Ljava/lang/Class;Ljava/lang/Class;Ljava/lang/Class;Ljava/lang/Class;Ljava/lang/Class;)V", J17_Nothing, SPECIAL },
	{ "sun/java2d/loops/GraphicsPrimitiveMgr", "registerNativeLoops", "()V", RegisterLoops, SPECIAL },
	DRAW("FillRect", "IIII", FillRect),
	DRAW("DrawRect", "IIII", DrawRect),
	DRAW("DrawLine", "IIII", DrawLine),
	DRAW("DrawPolygons", "[I[I[IIIIZ", DrawPolygons),
	DRAW("FillSpans", "IJLsun/java2d/pipe/SpanIterator;", FillSpans),
	DRAW("FillParallelogram", "DDDDDD", FillParallelogram),
	DRAW("DrawParallelogram", "DDDDDDDD", DrawParallelogram),
	DRAW("DrawGlyphList", "Lsun/font/GlyphList;II", DrawGlyphList),
	DRAW("DrawGlyphListAA", "Lsun/font/GlyphList;II", DrawGlyphListAA),
	{ "sun/awt/image/BufImgSurfaceData", "initIDs", "(Ljava/lang/Class;Ljava/lang/Class;)V", J17_Nothing, SPECIAL },
	{ "sun/awt/image/BufImgSurfaceData", "initRaster", "(Ljava/lang/Object;IIIIIILjava/awt/image/IndexColorModel;)V", NewSurface, SPECIAL },
	{ "sun/java2d/SurfaceData", "isOpaqueGray", "(Ljava/awt/image/IndexColorModel;)Z", IsOpaqueGray, SPECIAL },
	{ "sun/java2d/DefaultDisposerRecord", "invokeNativeDispose", "(JJ)V", Dispose, SPECIAL },
	NO_IDS("sun/java2d/SurfaceData"), NO_IDS("sun/java2d/Disposer"), NO_IDS("sun/java2d/pipe/Region"),
	NO_IDS("sun/awt/image/IntegerComponentRaster"), NO_IDS("sun/awt/image/ByteComponentRaster"), NO_IDS("sun/awt/image/ShortComponentRaster"), NO_IDS("sun/awt/image/BytePackedRaster"),
	NO_IDS("java/awt/image/SampleModel"), NO_IDS("java/awt/image/Raster"), NO_IDS("java/awt/image/IndexColorModel"), NO_IDS("java/awt/image/BufferedImage"),
	NO_IDS("java/awt/image/SinglePixelPackedSampleModel"), NO_IDS("java/awt/image/ColorModel"), NO_IDS("java/awt/image/Kernel"),
	NO_IDS("java/awt/TextField"), NO_IDS("java/awt/AWTEvent"), NO_IDS("java/awt/MenuItem"), NO_IDS("java/awt/MenuBar"), NO_IDS("java/awt/Button"), NO_IDS("java/awt/TrayIcon"),
	NO_IDS("java/awt/Choice"), NO_IDS("java/awt/MenuComponent"), NO_IDS("java/awt/Component"), NO_IDS("java/awt/Container"), NO_IDS("java/awt/Insets"), NO_IDS("java/awt/Color"),
	NO_IDS("java/awt/Label"), NO_IDS("java/awt/Menu"), NO_IDS("java/awt/ScrollPane"), NO_IDS("java/awt/FontMetrics"), NO_IDS("java/awt/Rectangle"), NO_IDS("java/awt/CheckboxMenuItem"),
	NO_IDS("java/awt/KeyboardFocusManager"), NO_IDS("java/awt/TextArea"), NO_IDS("java/awt/Window"), NO_IDS("java/awt/Cursor"), NO_IDS("java/awt/Font"), NO_IDS("java/awt/Scrollbar"),
	NO_IDS("java/awt/Event"), NO_IDS("java/awt/ScrollPaneAdjustable"), NO_IDS("java/awt/Frame"), NO_IDS("java/awt/Dialog"), NO_IDS("java/awt/Checkbox"), NO_IDS("java/awt/Dimension"),
	NO_IDS("java/awt/FileDialog"), NO_IDS("java/awt/event/KeyEvent"), NO_IDS("java/awt/event/MouseEvent"), NO_IDS("java/awt/event/InputEvent"), NO_IDS("java/awt/Toolkit"),
	NO_IDS("sun/awt/FontDescriptor"), NO_IDS("sun/awt/PlatformFont"), NO_IDS("sun/font/SunFontManager"),
	{ "sun/awt/SunToolkit", "closeSplashScreen", "()V", J17_Nothing, SPECIAL },
	{ "java/awt/Cursor", "finalizeImpl", "(J)V", J17_Nothing, SPECIAL },
};

struct JNINativeLibrary java17Draw = { "java17Draw", 1, COUNT(methods), methods };
