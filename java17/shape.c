/*
 * File:    java17/shape.c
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
 * sun.java2d.pipe.ShapeSpanIterator: any shape as pieces of rows, for drawing
 * without smooth edges and for clip regions. A pixel belongs to the shape if
 * its middle is inside.
 */

#include "draw.h"
#include <math.h>

struct Edge17 {
	double x, step;		/* in the middle of the row now, and how it moves */
	long first, last;	/* rows; last is the first one below */
	int direction;		/* 1: down, -1: up */
};

struct Crossing {
	double x;
	int direction;
};

struct ShapeSpans {
	struct Edge17 *segments;
	long count, space;
	long active, next;	/* those before next begin above the row; active of them may still be there */
	struct Crossing *crossings;
	long crossingCount, at, crossingSpace;
	int winding;		/* the inside is where the sum is not 0 (or odd) */
	int normalize, ready, failed, any;
	long row;
	struct Box area;
	double startX, startY, x, y;	/* the path so far */
	double lowX, lowY, highX, highY;
	double moveX, moveY;	/* of the last point by Normal() */
	double startMoveX, startMoveY;
};

static void AddLine(struct ShapeSpans *s, double x1, double y1, double x2, double y2) {
	struct Edge17 *g;
	int direction = 1;
	long first, last;

	if(y1 > y2) {
		double t = y1;
		y1 = y2;
		y2 = t;
		t = x1;
		x1 = x2;
		x2 = t;
		direction = -1;
	}
	if(y2 <= s->area.y1 || y1 >= s->area.y2) return;
	first = y1 < s->area.y1 ? s->area.y1 : (long)ceil(y1 - 0.5);
	last = y2 > s->area.y2 ? s->area.y2 : (long)ceil(y2 - 0.5);
	if(first >= last) return;
	if(x1 >= s->area.x2 && x2 >= s->area.x2) return;
	if(s->count == s->space) {
		long space = s->space ? s->space * 2 : 32;
		struct Edge17 *more = realloc(s->segments, space * sizeof(struct Edge17));

		if(!more) {
			s->failed = 1;
			return;
		}
		s->segments = more;
		s->space = space;
	}
	g = &s->segments[s->count++];
	g->step = (x2 - x1) / (y2 - y1);
	if(x1 <= s->area.x1 && x2 <= s->area.x1) {
		// (left of the area it does not matter where)
		g->step = 0;
		x1 = s->area.x1;
	}
	g->x = x1 + (first + 0.5 - y1) * g->step;
	g->first = first;
	g->last = last;
	g->direction = direction;
}

static void Bounds(struct ShapeSpans *s, double x, double y) {
	if(!s->any) {
		s->any = 1;
		s->lowX = s->highX = x;
		s->lowY = s->highY = y;
		return;
	}
	if(x < s->lowX) s->lowX = x;
	if(x > s->highX) s->highX = x;
	if(y < s->lowY) s->lowY = y;
	if(y > s->highY) s->highY = y;
}

/* Lines that are drawn to look even: points go to the same place in their pixel */
static void Normal(struct ShapeSpans *s, double *x, double *y, double *moveX, double *moveY) {
	double nx, ny;

	*moveX = *moveY = 0;
	if(!s->normalize) return;
	nx = floor(*x) + 0.25;
	ny = floor(*y) + 0.25;
	*moveX = nx - *x;
	*moveY = ny - *y;
	*x = nx;
	*y = ny;
}

static void ClosePath(struct ShapeSpans *s) {
	if(s->x != s->startX || s->y != s->startY) AddLine(s, s->x, s->y, s->startX, s->startY);
	s->x = s->startX;
	s->y = s->startY;
	s->moveX = s->startMoveX;
	s->moveY = s->startMoveY;
}

static void MoveTo(struct ShapeSpans *s, double x, double y) {
	ClosePath(s);
	Normal(s, &x, &y, &s->moveX, &s->moveY);
	s->startMoveX = s->moveX;
	s->startMoveY = s->moveY;
	s->x = s->startX = x;
	s->y = s->startY = y;
	Bounds(s, x, y);
}

static void LineTo(struct ShapeSpans *s, double x, double y) {
	Normal(s, &x, &y, &s->moveX, &s->moveY);
	AddLine(s, s->x, s->y, x, y);
	s->x = x;
	s->y = y;
	Bounds(s, x, y);
}

/* A curve in halves until they are straight */
static void Curve(struct ShapeSpans *s, double x0, double y0, double x1, double y1, double x2, double y2, double x3, double y3, int level) {
	double dx = x3 - x0, dy = y3 - y0, d1, d2, length;
	double ax, ay, bx, by, cx, cy, mx, my;
	double low = y0, high = y0;

	if(y1 < low) low = y1;
	if(y2 < low) low = y2;
	if(y3 < low) low = y3;
	if(y1 > high) high = y1;
	if(y2 > high) high = y2;
	if(y3 > high) high = y3;
	d1 = fabs((x1 - x0) * dy - (y1 - y0) * dx);
	d2 = fabs((x2 - x0) * dy - (y2 - y0) * dx);
	length = dx * dx + dy * dy;
	if(level >= 10 || high <= s->area.y1 || low >= s->area.y2
		|| (length > 1e-6 ? (d1 + d2) * (d1 + d2) < 0.003 * length && fabs(x0 - x1 - x1 + x2) + fabs(y0 - y1 - y1 + y2) + fabs(x1 - x2 - x2 + x3) + fabs(y1 - y2 - y2 + y3) < 2
			: fabs(x1 - x0) + fabs(y1 - y0) + fabs(x2 - x0) + fabs(y2 - y0) < 0.1)) {
		AddLine(s, x0, y0, x3, y3);
		return;
	}
	ax = (x0 + x1) / 2;
	ay = (y0 + y1) / 2;
	mx = (x1 + x2) / 2;
	my = (y1 + y2) / 2;
	cx = (x2 + x3) / 2;
	cy = (y2 + y3) / 2;
	x1 = ax;
	y1 = ay;
	x2 = cx;
	y2 = cy;
	ax = (ax + mx) / 2;
	ay = (ay + my) / 2;
	bx = (mx + cx) / 2;
	by = (my + cy) / 2;
	mx = (ax + bx) / 2;
	my = (ay + by) / 2;
	Curve(s, x0, y0, x1, y1, ax, ay, mx, my, level + 1);
	Curve(s, mx, my, bx, by, x2, y2, x3, y3, level + 1);
}

static void CurveTo(struct ShapeSpans *s, double x1, double y1, double x2, double y2, double x3, double y3) {
	double moveX = s->moveX, moveY = s->moveY;

	Normal(s, &x3, &y3, &s->moveX, &s->moveY);
	x1 += moveX;
	y1 += moveY;
	x2 += s->moveX;
	y2 += s->moveY;
	Bounds(s, x1, y1);
	Bounds(s, x2, y2);
	Bounds(s, x3, y3);
	Curve(s, s->x, s->y, x1, y1, x2, y2, x3, y3, 0);
	s->x = x3;
	s->y = y3;
}

static void QuadTo(struct ShapeSpans *s, double x1, double y1, double x2, double y2) {
	double moveX = s->moveX, moveY = s->moveY, x0 = s->x, y0 = s->y;

	Normal(s, &x2, &y2, &s->moveX, &s->moveY);
	x1 += (moveX + s->moveX) / 2;
	y1 += (moveY + s->moveY) / 2;
	Bounds(s, x1, y1);
	Bounds(s, x2, y2);
	Curve(s, x0, y0, x0 + (x1 - x0) * 2 / 3, y0 + (y1 - y0) * 2 / 3, x2 + (x1 - x2) * 2 / 3, y2 + (y1 - y2) * 2 / 3, x2, y2, 0);
	s->x = x2;
	s->y = y2;
}

/*
 * The spans
 */

static int ByRow(const void *a, const void *b) {
	long x = ((const struct Edge17 *)a)->first, y = ((const struct Edge17 *)b)->first;
	return x < y ? -1 : x > y;
}

/* What the shape crosses in the row, from left to right */
static int Cross(struct ShapeSpans *s) {
	long i, k, n = 0, kept = 0;

	if(s->crossingSpace < s->count) {
		free(s->crossings);
		s->crossings = malloc(s->count * sizeof(struct Crossing));
		s->crossingSpace = s->crossings ? s->count : 0;
		if(!s->crossings) return 0;
	}
	while(s->next < s->count && s->segments[s->next].first <= s->row) {
		struct Edge17 *g = &s->segments[s->next++];

		// (after going down to a lower row)
		g->x += (s->row - g->first) * g->step;
		s->segments[s->active++] = *g;
	}
	for(i = 0; i < s->active; i++) {
		struct Edge17 *g = &s->segments[i];
		double x = g->x;

		if(g->last <= s->row) continue;
		for(k = n++; k > 0 && s->crossings[k - 1].x > x; k--) s->crossings[k] = s->crossings[k - 1];
		s->crossings[k].x = x;
		s->crossings[k].direction = g->direction;
		g->x += g->step;
		s->segments[kept++] = *g;
	}
	s->active = kept;
	s->crossingCount = n;
	s->at = 0;
	return 1;
}

static long Pixel(double x) { return x < -1e9 ? -1000000000 : x > 1e9 ? 1000000000 : (long)ceil(x - 0.5); }

static void Ready(struct ShapeSpans *s) {
	if(s->ready) return;
	ClosePath(s);
	qsort(s->segments, s->count, sizeof(struct Edge17), ByRow);
	s->active = s->next = s->crossingCount = s->at = 0;
	s->row = s->area.y1 - 1;
	s->ready = 1;
}

int NextSpan(struct ShapeSpans *s, jint *box) {
	Ready(s);
	for(;;) {
		while(s->at < s->crossingCount) {
			long left = Pixel(s->crossings[s->at].x), right;
			int sum = 0;

			do {
				sum += s->winding ? s->crossings[s->at].direction : 1;
				s->at++;
			} while(s->at < s->crossingCount && (s->winding ? sum : sum & 1));
			right = Pixel(s->crossings[s->at - 1].x);
			// (nothing between this piece and the next)
			while(s->at < s->crossingCount && Pixel(s->crossings[s->at].x) <= right) {
				sum = 0;
				do {
					sum += s->winding ? s->crossings[s->at].direction : 1;
					s->at++;
				} while(s->at < s->crossingCount && (s->winding ? sum : sum & 1));
				right = Pixel(s->crossings[s->at - 1].x);
			}
			if(s->winding ? sum : sum & 1) right = s->area.x2;	// (the rest is right of the area)
			if(left < s->area.x1) left = s->area.x1;
			if(right > s->area.x2) right = s->area.x2;
			if(left >= right) continue;
			box[0] = left;
			box[1] = s->row;
			box[2] = right;
			box[3] = s->row + 1;
			return 1;
		}
		s->row++;
		if(!s->active) {
			if(s->next >= s->count) return 0;
			if(s->segments[s->next].first > s->row) s->row = s->segments[s->next].first;
		}
		if(s->row >= s->area.y2 || !Cross(s)) return 0;
	}
}

/*
 * The methods
 */

static long dataField;

static struct ShapeSpans *Shape(JNIEnv *env, struct MethodFrame *frame) {
	struct ShapeSpans *s;

	if(!dataField) dataField = FieldOf(env, "sun/java2d/pipe/ShapeSpanIterator", "pData", "J");
	s = (struct ShapeSpans *)(&FIELD(OBJ(0), dataField))[1];
	if(!s) RaiseException(env, "java/lang/InternalError", "private data not initialized");
	return s;
}

static NATIVE(SetNormalize) {
	struct ShapeSpans *s = calloc(1, sizeof(struct ShapeSpans));

	if(!s) {
		RaiseException(env, "java/lang/OutOfMemoryError", NULL);
		return;
	}
	if(!dataField) dataField = FieldOf(env, "sun/java2d/pipe/ShapeSpanIterator", "pData", "J");
	(&FIELD(OBJ(0), dataField))[0] = 0;
	(&FIELD(OBJ(0), dataField))[1] = (unsigned long)s;
	s->normalize = ARG(1) != 0;
	s->area.x1 = s->area.y1 = -1000000000;
	s->area.x2 = s->area.y2 = 1000000000;
}

static NATIVE(DisposeShape) {
	struct ShapeSpans *s;

	if(!dataField) return;
	s = (struct ShapeSpans *)(&FIELD(OBJ(0), dataField))[1];
	if(!s) return;
	(&FIELD(OBJ(0), dataField))[1] = 0;
	free(s->segments);
	free(s->crossings);
	free(s);
}

#define SHAPE struct ShapeSpans *s = Shape(env, frame); if(!s) return
#define FLOATARG(n) (*(jfloat *)&frame->locals[n])

static NATIVE(SetArea) {
	SHAPE;
	s->area.x1 = ARG(1);
	s->area.y1 = ARG(2);
	s->area.x2 = ARG(3);
	s->area.y2 = ARG(4);
}

static NATIVE(IntersectArea) {
	SHAPE;
	if((long)ARG(1) > s->area.x1) s->area.x1 = ARG(1);
	if((long)ARG(2) > s->area.y1) s->area.y1 = ARG(2);
	if((long)ARG(3) < s->area.x2) s->area.x2 = ARG(3);
	if((long)ARG(4) < s->area.y2) s->area.y2 = ARG(4);
}

static NATIVE(SetRule) {
	SHAPE;
	s->winding = ARG(1) != 0;
}

/* addSegment(int type, float[] coords) */
static NATIVE(AppendSegment) {
	const jfloat *c = ELEMENTS(ARG(2));
	SHAPE;
	switch(ARG(1)) {
	case 0: MoveTo(s, c[0], c[1]); break;
	case 1: LineTo(s, c[0], c[1]); break;
	case 2: QuadTo(s, c[0], c[1], c[2], c[3]); break;
	case 3: CurveTo(s, c[0], c[1], c[2], c[3], c[4], c[5]); break;
	case 4: ClosePath(s); break;
	default: RaiseException(env, "java/lang/InternalError", "bad path segment type");
	}
	if(s->failed) RaiseException(env, "java/lang/OutOfMemoryError", "path segment data");
}

/* appendPoly(int[] x, int[] y, int n, int dx, int dy) */
static NATIVE(AppendPolygon) {
	const jint *x = ELEMENTS(ARG(1)), *y = ELEMENTS(ARG(2));
	long i, n = ARG(3);
	double dx = (long)ARG(4), dy = (long)ARG(5);
	SHAPE;
	if(n > LENGTH(ARG(1)) || n > LENGTH(ARG(2))) {
		RaiseException(env, "java/lang/ArrayIndexOutOfBoundsException", "polygon");
		return;
	}
	if(s->normalize) {
		dx += 0.25;
		dy += 0.25;
	}
	s->winding = 0;
	for(i = 0; i < n; i++) if(i) LineTo(s, x[i] + dx, y[i] + dy); else MoveTo(s, x[i] + dx, y[i] + dy);
	ClosePath(s);
	if(s->failed) RaiseException(env, "java/lang/OutOfMemoryError", "path segment data");
}

static NATIVE(PathMoveTo) { SHAPE; MoveTo(s, FLOATARG(1), FLOATARG(2)); }
static NATIVE(PathLineTo) { SHAPE; LineTo(s, FLOATARG(1), FLOATARG(2)); }
static NATIVE(PathQuadTo) { SHAPE; QuadTo(s, FLOATARG(1), FLOATARG(2), FLOATARG(3), FLOATARG(4)); }
static NATIVE(PathCurveTo) { SHAPE; CurveTo(s, FLOATARG(1), FLOATARG(2), FLOATARG(3), FLOATARG(4), FLOATARG(5), FLOATARG(6)); }
static NATIVE(PathClosed) { SHAPE; ClosePath(s); }
static NATIVE(PathDone) { SHAPE; ClosePath(s); }

static NATIVE(GetPathBox) {
	jint *box = ELEMENTS(ARG(1));
	SHAPE;
	box[0] = box[1] = box[2] = box[3] = 0;
	if(!s->any) return;
	box[0] = Pixel(s->lowX);
	box[1] = Pixel(s->lowY);
	box[2] = Pixel(s->highX);
	box[3] = Pixel(s->highY);
}

static NATIVE(NextShapeSpan) {
	int found;
	SHAPE;
	found = NextSpan(s, ELEMENTS(ARG(1)));
	RESULT(found);
}

/* skipDownTo(int y): the next span is in that row or below */
static NATIVE(SkipDownTo) {
	long i, y = ARG(1);
	SHAPE;
	Ready(s);
	if(s->row >= y) return;
	// (x of the active ones is that of the next row)
	for(i = 0; i < s->active; i++) s->segments[i].x += (y - 1 - s->row) * s->segments[i].step;
	s->crossingCount = s->at = 0;
	s->row = y - 1;
}

static NATIVE(GetIterator) { SHAPE; RESULTLONG((unsigned long)s); }

#define METHOD(name, type, function) { "sun/java2d/pipe/ShapeSpanIterator", name, type, function, SPECIAL }

static struct JNINativeMethod methods[] = {
	METHOD("initIDs", "()V", J17_Nothing),
	METHOD("appendPoly", "([I[IIII)V", AppendPolygon),
	METHOD("setNormalize", "(Z)V", SetNormalize),
	METHOD("setOutputAreaXYXY", "(IIII)V", SetArea),
	METHOD("setRule", "(I)V", SetRule),
	METHOD("addSegment", "(I[F)V", AppendSegment),
	METHOD("getPathBox", "([I)V", GetPathBox),
	METHOD("intersectClipBox", "(IIII)V", IntersectArea),
	METHOD("nextSpan", "([I)Z", NextShapeSpan),
	METHOD("skipDownTo", "(I)V", SkipDownTo),
	METHOD("getNativeIterator", "()J", GetIterator),
	METHOD("dispose", "()V", DisposeShape),
	METHOD("moveTo", "(FF)V", PathMoveTo),
	METHOD("lineTo", "(FF)V", PathLineTo),
	METHOD("quadTo", "(FFFF)V", PathQuadTo),
	METHOD("curveTo", "(FFFFFF)V", PathCurveTo),
	METHOD("closePath", "()V", PathClosed),
	METHOD("pathDone", "()V", PathDone),
	METHOD("getNativeConsumer", "()J", J17_ZeroLong),
};

struct JNINativeLibrary java17Shape = { "java17Shape", 1, COUNT(methods), methods };
