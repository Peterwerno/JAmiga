/*
 * File:    java17/font.c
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
 * Letters from font files: the native half of sun.font, with FreeType.
 */

#include "draw.h"
#include <math.h>
#include <ft2build.h>
#include FT_FREETYPE_H
#include FT_OUTLINE_H
#include FT_ADVANCES_H
#include FT_BBOX_H
#include FT_GLYPH_H

#define POINTER(n) ((void *)ARG((n) + 1))	/* (a long in Java) */

/* A font file. It is read as a whole; from a large one the parts that are wanted */
#define LARGE 0x200000
struct Scaler {
	FT_Library library;
	FT_Face face;
	FT_StreamRec stream;
	unsigned char *data;
	JNIEnv *env;		/* while one of the methods runs */
	jobject font;		/* TrueTypeFont */
	struct Context *last;	/* the size that is set */
};

/* A size, with a direction and a style */
struct Context {
	FT_Matrix matrix;	/* without the size */
	long size;		/* 26.6 */
	int smooth, fractions;
	float bold;
};

/* SunHints.INTVAL_... */
#define SMOOTH_OFF 1
#define SMOOTH_LCD 4	/* and more */
#define FRACTIONS_ON 2

/* Characters that have no picture have numbers from here */
#define INVISIBLE 0xfffe

static struct GlyphInfo invisible;
static struct Context nothing;

static float Float(FT_Pos v) { return v / 64.0f; }
static unsigned long Bits(float v) {
	union { float f; unsigned long l; } u;
	u.f = v;
	return u.l;
}

/*
 * Reading
 */

static long ReadFont(struct Scaler *s, unsigned long at, unsigned char *to, long count) {
	JNIEnv *env = s->env;
	jclass clazz = (*env)->GetObjectClass(env, s->font);
	jmethodID read = (*env)->GetMethodID(env, clazz, "readBytes", "(II)[B");
	long done = 0;

	while(read && done < count) {
		jvalue args[2];
		jobject part;
		long n;

		args[0].i = at + done;
		args[1].i = count - done < 0x10000 ? count - done : 0x10000;
		part = (*env)->CallObjectMethodA(env, s->font, read, args);
		if(!part || (*env)->ExceptionOccurred(env)) break;
		n = LENGTH(part);
		if(n > count - done) n = count - done;
		if(n <= 0) break;
		memcpy(to + done, ELEMENTS(part), n);
		(*env)->DeleteLocalRef(env, part);
		done += n;
	}
	(*env)->DeleteLocalRef(env, clazz);
	return done;
}

static unsigned long StreamRead(FT_Stream stream, unsigned long at, unsigned char *to, unsigned long count) {
	if(!count) return at > stream->size;
	return ReadFont(stream->descriptor.pointer, at, to, count);
}

static void StreamClose(FT_Stream stream) { }

static void FreeScaler(struct Scaler *s) {
	if(s->face) FT_Done_Face(s->face);
	if(s->library) FT_Done_FreeType(s->library);
	free(s->data);
	free(s);
}

/* initNativeScaler(Font2D, int type, int index, boolean cjk, int size) */
static NATIVE(NewScaler) {
	struct Scaler *s = calloc(1, sizeof(struct Scaler));
	long size = ARG(5);
	FT_Open_Args args;

	if(!s) {
		RESULTLONG(0);
		return;
	}
	s->env = env;
	s->font = OBJ(1);
	memset(&args, 0, sizeof(args));
	if(size > 0 && size <= LARGE && ARG(2) == 1 && (s->data = malloc(size))) {
		args.flags = FT_OPEN_MEMORY;
		args.memory_base = s->data;
		args.memory_size = ReadFont(s, 0, s->data, size);
	} else {
		args.flags = FT_OPEN_STREAM;
		args.stream = &s->stream;
		s->stream.size = size;
		s->stream.descriptor.pointer = s;
		s->stream.read = StreamRead;
		s->stream.close = StreamClose;
	}
	if(size <= 0 || ARG(2) != 1 || FT_Init_FreeType(&s->library) || FT_Open_Face(s->library, &args, ARG(3), &s->face)) {
		FreeScaler(s);
		s = NULL;
	}
	RESULTLONG((unsigned long)s);
}

static NATIVE(DisposeScaler) {
	struct Scaler *s = POINTER(2);

	if(!s) return;
	s->env = env;
	s->font = OBJ(1);
	FreeScaler(s);
}

/*
 * Sizes
 */

/* createScalerContextNative(long scaler, double[] matrix, int smooth, int fractions, float bold, float italic) */
static NATIVE(NewContext) {
	struct Context *c = calloc(1, sizeof(struct Context));
	const jdouble *m = ELEMENTS(ARG(3));
	double size = sqrt(m[2] * m[2] + m[3] * m[3]), lean;

	if(!c) {
		RESULTLONG(0);
		return;
	}
	if(size < 1) size = 1;
	if(size > 16384) size = 16384;
	c->size = (long)(size * 64);
	// (FreeType looks upwards, Java downwards)
	c->matrix.xx = (FT_Fixed)(m[0] / size * 65536);
	c->matrix.yx = -(FT_Fixed)(m[1] / size * 65536);
	c->matrix.xy = -(FT_Fixed)(m[2] / size * 65536);
	c->matrix.yy = (FT_Fixed)(m[3] / size * 65536);
	c->smooth = ARG(4);
	c->fractions = ARG(5) == FRACTIONS_ON;
	c->bold = *(jfloat *)&ARG(6);
	lean = *(jfloat *)&ARG(7);
	if(lean != 0) {
		// A slanted font that has no file: about 12 degrees
		FT_Matrix slant = { 0x10000, (FT_Fixed)(lean * 0x4d00), 0, 0x10000 };
		FT_Matrix_Multiply(&c->matrix, &slant);
		c->matrix = slant;
	}
	RESULTLONG((unsigned long)c);
}

static int SetSize(JNIEnv *env, struct Scaler *s, struct Context *c, jobject font) {
	s->env = env;
	s->font = font;
	if(s->last != c || s->face->size->metrics.y_ppem == 0) {
		FT_Set_Transform(s->face, &c->matrix, NULL);
		if(FT_Set_Char_Size(s->face, 0, c->size, 72, 72)) return 0;
		s->last = c;
	}
	return 1;
}

static int LoadFlags(const struct Context *c) {
	return FT_LOAD_NO_BITMAP | (c->smooth == SMOOTH_OFF ? FT_LOAD_TARGET_MONO : c->fractions ? FT_LOAD_NO_HINTING : FT_LOAD_DEFAULT);
}

/* A letter, with hints, or as it is in the file */
static FT_GlyphSlot Load(JNIEnv *env, struct Scaler *s, struct Context *c, jobject font, unsigned long glyph, int flags) {
	FT_GlyphSlot slot;

	if(!s || !c || c == &nothing || glyph >= INVISIBLE || !SetSize(env, s, c, font) || FT_Load_Glyph(s->face, glyph, flags)) return NULL;
	slot = s->face->glyph;
	if(c->bold > 1 && slot->format == FT_GLYPH_FORMAT_OUTLINE) {
		// A bold font that has no file: the lines get wider
		long more = FT_MulFix(s->face->units_per_EM, s->face->size->metrics.y_scale) / 24;

		FT_Outline_Embolden(&slot->outline, more);
		if(slot->advance.x) slot->advance.x += more;
		slot->linearHoriAdvance += more << 10;
	}
	return slot;
}

/* How far to go after a letter */
static void Advance(const struct Context *c, FT_GlyphSlot slot, float *x, float *y) {
	if(c->fractions) {
		float advance = slot->linearHoriAdvance / 65536.0f;

		*x = advance * c->matrix.xx / 65536.0f;
		*y = -advance * c->matrix.yx / 65536.0f;
	} else if(!slot->advance.y) {
		*x = (slot->advance.x + 32) >> 6;
		*y = 0;
	} else {
		*x = Float(slot->advance.x);
		*y = -Float(slot->advance.y);
	}
}

/* getFontMetricsNative(font, long context, long scaler) */
static NATIVE(FontMetrics) {
	struct Context *c = POINTER(2);
	struct Scaler *s = POINTER(4);
	float up = 0, down = 0, gap = 0, widest = 0, scale, xx, yx, xy, yy;
	jclass clazz;
	jvalue args[10];
	int i;

	if(s && c && c != &nothing && SetSize(env, s, c, OBJ(1))) {
		FT_Face face = s->face;

		scale = c->size / 64.0f / face->units_per_EM;
		up = -face->ascender * scale;
		down = -face->descender * scale;
		gap = (face->height - face->ascender + face->descender) * scale;
		widest = Float(face->size->metrics.max_advance);
		if(c->bold > 1) widest += c->size / 64.0f / 24;
	}
	xx = c->matrix.xx / 65536.0f;
	yx = -c->matrix.yx / 65536.0f;
	xy = -c->matrix.xy / 65536.0f;
	yy = c->matrix.yy / 65536.0f;
	args[0].f = up * xy;
	args[1].f = up * yy;
	args[2].f = down * xy;
	args[3].f = down * yy;
	args[4].f = args[5].f = 0;
	args[6].f = gap * xy;
	args[7].f = gap * yy;
	args[8].f = widest * xx;
	args[9].f = widest * yx;
	for(i = 0; i < 10; i++) if(args[i].f == 0) args[i].f = 0;	// (no -0)
	clazz = (*env)->FindClass(env, "sun/font/StrikeMetrics");
	RESULT(clazz ? (*env)->NewObjectA(env, clazz, (*env)->GetMethodID(env, clazz, "<init>", "(FFFFFFFFFF)V"), args) : NULL);
}

/* getGlyphAdvanceNative(font, long context, long scaler, int glyph) */
static NATIVE(GlyphAdvance) {
	struct Context *c = POINTER(2);
	FT_GlyphSlot slot = Load(env, POINTER(4), c, OBJ(1), ARG(6), LoadFlags(c));
	float x = 0, y;

	if(slot) Advance(c, slot, &x, &y);
	RESULT(Bits(x));
}

/* A Point2D.Float */
static void SetPoint(JNIEnv *env, jobject point, float x, float y) {
	static long fx, fy;

	if(!fx) {
		fy = FieldOf(env, "java/awt/geom/Point2D$Float", "y", "F");
		fx = FieldOf(env, "java/awt/geom/Point2D$Float", "x", "F");
	}
	*(jfloat *)&FIELD(point, fx) = x;
	*(jfloat *)&FIELD(point, fy) = y;
}

/* getGlyphMetricsNative(font, long context, long scaler, int glyph, Point2D.Float) */
static NATIVE(GlyphMetrics) {
	struct Context *c = POINTER(2);
	FT_GlyphSlot slot = Load(env, POINTER(4), c, OBJ(1), ARG(6), LoadFlags(c));
	float x = 0, y = 0;

	if(slot) Advance(c, slot, &x, &y);
	SetPoint(env, OBJ(7), x, y);
}

/*
 * Pictures
 */

/* getGlyphImageNative(font, long context, long scaler, int glyph) */
static NATIVE(GlyphImage) {
	struct Context *c = POINTER(2);
	FT_GlyphSlot slot = Load(env, POINTER(4), c, OBJ(1), ARG(6), LoadFlags(c));
	struct GlyphInfo *g;
	float x = 0, y = 0;
	long width = 0, height = 0, wide, row, i, k;

	if(slot) {
		Advance(c, slot, &x, &y);
		if(slot->format != FT_GLYPH_FORMAT_BITMAP && FT_Render_Glyph(slot, c->smooth == SMOOTH_OFF ? FT_RENDER_MODE_MONO : FT_RENDER_MODE_NORMAL)) slot = NULL;
	}
	if(slot) {
		width = slot->bitmap.width;
		height = slot->bitmap.rows;
	}
	// For displays whose colours are beside each other there are three values for a pixel
	wide = c->smooth >= SMOOTH_LCD ? 3 : 1;
	g = calloc(1, sizeof(struct GlyphInfo) + width * wide * height);
	if(!g) {
		RESULTLONG((unsigned long)&invisible);
		return;
	}
	g->advanceX = x;
	g->advanceY = y;
	g->width = width;
	g->height = height;
	g->rowBytes = width * wide;
	if(slot) {
		g->topLeftX = slot->bitmap_left;
		g->topLeftY = -slot->bitmap_top;
	}
	if(width && height) {
		g->image = (unsigned char *)(g + 1);
		for(row = 0; row < height; row++) {
			const unsigned char *from = slot->bitmap.buffer + row * slot->bitmap.pitch;
			unsigned char *to = g->image + row * g->rowBytes;

			for(i = 0; i < width; i++) {
				int v = slot->bitmap.pixel_mode == FT_PIXEL_MODE_MONO ? (from[i >> 3] & 0x80 >> (i & 7) ? 255 : 0) : from[i];
				for(k = 0; k < wide; k++) *to++ = v;
			}
		}
	}
	RESULTLONG((unsigned long)g);
}

static NATIVE(NullImage) { RESULTLONG((unsigned long)calloc(1, sizeof(struct GlyphInfo))); }
static NATIVE(NullContext) { RESULTLONG((unsigned long)&nothing); }

/* StrikeCache.getGlyphCacheDescription(long[]) */
static NATIVE(Description) {
	jlong *info = ELEMENTS(ARG(0));

#define PLACE(field) ((long)&((struct GlyphInfo *)0)->field)
	info[0] = sizeof(void *);
	info[1] = sizeof(struct GlyphInfo);
	info[2] = PLACE(advanceX);
	info[3] = PLACE(advanceY);
	info[4] = PLACE(width);
	info[5] = PLACE(height);
	info[6] = PLACE(rowBytes);
	info[7] = PLACE(topLeftX);
	info[8] = PLACE(topLeftY);
	info[9] = PLACE(image);
	info[10] = (unsigned long)&invisible;
	info[11] = PLACE(cell);
	info[12] = PLACE(managed);
}

static void FreeGlyph(void *g) { if(g != &invisible) free(g); }
static void FreeContext(void *c) { if(c != &nothing) free(c); }

static NATIVE(FreeInt) { FreeGlyph((void *)ARG(0)); }
static NATIVE(FreeLong) { FreeGlyph(POINTER(0)); }

/* freeIntMemory(int[] glyphs, long context), and with long[] */
static NATIVE(FreeInts) {
	void **g = ELEMENTS(ARG(0));
	long i;

	for(i = 0; i < LENGTH(ARG(0)); i++) FreeGlyph(g[i]);
	FreeContext(POINTER(1));
}

static NATIVE(FreeLongs) {
	jlong *g = ELEMENTS(ARG(0));
	long i;

	for(i = 0; i < LENGTH(ARG(0)); i++) FreeGlyph((void *)(unsigned long)g[i]);
	FreeContext(POINTER(1));
}

/*
 * Outlines
 */

struct Path {
	unsigned char *types;
	float *numbers;
	long typeCount, typeSpace, count, space;
	float x, y;
	int open, failed;
};

static void AddPoint(struct Path *p, const FT_Vector *v) {
	if(p->count + 2 > p->space) {
		long space = p->space ? p->space * 2 : 128;
		float *more = realloc(p->numbers, space * sizeof(float));

		if(!more) {
			p->failed = 1;
			return;
		}
		p->numbers = more;
		p->space = space;
	}
	p->numbers[p->count++] = Float(v->x) + p->x;
	p->numbers[p->count++] = -Float(v->y) + p->y;
}

static void Type(struct Path *p, int type) {
	if(p->typeCount == p->typeSpace) {
		long space = p->typeSpace ? p->typeSpace * 2 : 64;
		unsigned char *more = realloc(p->types, space);

		if(!more) {
			p->failed = 1;
			return;
		}
		p->types = more;
		p->typeSpace = space;
	}
	p->types[p->typeCount++] = type;
}

/* PathIterator.SEG_MOVETO is 0, then LINETO, QUADTO, CUBICTO, CLOSE */
static void CloseIt(struct Path *p) {
	if(p->open) Type(p, 4);
	p->open = 0;
}

static int MoveIt(const FT_Vector *to, void *p) {
	CloseIt(p);
	Type(p, 0);
	AddPoint(p, to);
	((struct Path *)p)->open = 1;
	return ((struct Path *)p)->failed;
}

static int LineIt(const FT_Vector *to, void *p) {
	Type(p, 1);
	AddPoint(p, to);
	return ((struct Path *)p)->failed;
}

static int QuadIt(const FT_Vector *a, const FT_Vector *to, void *p) {
	Type(p, 2);
	AddPoint(p, a);
	AddPoint(p, to);
	return ((struct Path *)p)->failed;
}

static int CurveIt(const FT_Vector *a, const FT_Vector *b, const FT_Vector *to, void *p) {
	Type(p, 3);
	AddPoint(p, a);
	AddPoint(p, b);
	AddPoint(p, to);
	return ((struct Path *)p)->failed;
}

static void AddOutline(struct Path *p, FT_GlyphSlot slot) {
	static const FT_Outline_Funcs functions = { MoveIt, LineIt, QuadIt, CurveIt, 0, 0 };

	if(!slot || slot->format != FT_GLYPH_FORMAT_OUTLINE) return;
	FT_Outline_Decompose(&slot->outline, &functions, p);
	CloseIt(p);
}

/* The GeneralPath of it */
static void PathResult(JNIEnv *env, struct MethodFrame *frame, struct Path *p) {
	jclass clazz = (*env)->FindClass(env, "java/awt/geom/GeneralPath");
	jobject types = (*env)->NewByteArray(env, p->typeCount), numbers = (*env)->NewFloatArray(env, p->count), path = NULL;
	jvalue args[5];

	if(p->failed) RaiseException(env, "java/lang/OutOfMemoryError", NULL);
	else if(clazz && types && numbers) {
		memcpy(ELEMENTS(types), p->types, p->typeCount);
		memcpy(ELEMENTS(numbers), p->numbers, p->count * sizeof(float));
		args[0].i = 1;	// WIND_NON_ZERO
		args[1].l = types;
		args[2].i = p->typeCount;
		args[3].l = numbers;
		args[4].i = p->count;
		path = (*env)->NewObjectA(env, clazz, (*env)->GetMethodID(env, clazz, "<init>", "(I[BI[FI)V"), args);
	}
	free(p->types);
	free(p->numbers);
	RESULT(path);
}

#define AS_IT_IS (FT_LOAD_NO_HINTING | FT_LOAD_NO_BITMAP)

/* getGlyphOutlineNative(font, long context, long scaler, int glyph, float x, float y) */
static NATIVE(GlyphOutline) {
	struct Path p;

	memset(&p, 0, sizeof(p));
	p.x = *(jfloat *)&ARG(7);
	p.y = *(jfloat *)&ARG(8);
	AddOutline(&p, Load(env, POINTER(4), POINTER(2), OBJ(1), ARG(6), AS_IT_IS));
	PathResult(env, frame, &p);
}

/* getGlyphVectorOutlineNative(font, long context, long scaler, int[] glyphs, int count, float x, float y) */
static NATIVE(GlyphsOutline) {
	struct Path p;
	struct Context *c = POINTER(2);
	long i, count = ARG(7);

	memset(&p, 0, sizeof(p));
	p.x = *(jfloat *)&ARG(8);
	p.y = *(jfloat *)&ARG(9);
	if(count > LENGTH(ARG(6))) count = LENGTH(ARG(6));
	for(i = 0; i < count; i++) {
		FT_GlyphSlot slot = Load(env, POINTER(4), c, OBJ(1), ((jint *)ELEMENTS(ARG(6)))[i], AS_IT_IS);
		float x = 0, y = 0;

		if(!slot) continue;
		AddOutline(&p, slot);
		Advance(c, slot, &x, &y);
		p.x += x;
		p.y += y;
	}
	PathResult(env, frame, &p);
}

/* getGlyphOutlineBoundsNative(font, long context, long scaler, int glyph) */
static NATIVE(OutlineBounds) {
	FT_GlyphSlot slot = Load(env, POINTER(4), POINTER(2), OBJ(1), ARG(6), AS_IT_IS);
	jclass clazz = (*env)->FindClass(env, "java/awt/geom/Rectangle2D$Float");
	FT_BBox box = { 0, 0, 0, 0 };
	jvalue args[4];

	if(slot && slot->format == FT_GLYPH_FORMAT_OUTLINE && slot->outline.n_points) FT_Outline_Get_BBox(&slot->outline, &box);
	args[0].f = Float(box.xMin);
	args[1].f = -Float(box.yMax);
	if(!box.yMax) args[1].f = 0;
	args[2].f = Float(box.xMax - box.xMin);
	args[3].f = Float(box.yMax - box.yMin);
	RESULT(clazz ? (*env)->NewObjectA(env, clazz, (*env)->GetMethodID(env, clazz, "<init>", "(FFFF)V"), args) : NULL);
}

/* getGlyphPointNative(font, long context, long scaler, int glyph, int point) */
static NATIVE(GlyphPoint) {
	FT_GlyphSlot slot = Load(env, POINTER(4), POINTER(2), OBJ(1), ARG(6), AS_IT_IS);
	jclass clazz = (*env)->FindClass(env, "java/awt/geom/Point2D$Float");
	jobject point = clazz ? (*env)->NewObjectA(env, clazz, (*env)->GetMethodID(env, clazz, "<init>", "()V"), NULL) : NULL;

	if(point && slot && slot->format == FT_GLYPH_FORMAT_OUTLINE && (long)ARG(7) >= 0 && (long)ARG(7) < slot->outline.n_points)
		SetPoint(env, point, Float(slot->outline.points[ARG(7)].x), -Float(slot->outline.points[ARG(7)].y));
	RESULT(point);
}

/*
 * About the font
 */

/* getGlyphCodeNative(font, long scaler, char) */
static NATIVE(GlyphCode) {
	struct Scaler *s = POINTER(2);

	s->env = env;
	s->font = OBJ(1);
	RESULT(FT_Get_Char_Index(s->face, ARG(4)));
}
static NATIVE(GlyphCount) { RESULT(((struct Scaler *)POINTER(1))->face->num_glyphs); }
static NATIVE(MissingGlyph) { RESULT(0); }
static NATIVE(UnitsPerEm) {
	struct Scaler *s = POINTER(1);
	RESULTLONG(s ? s->face->units_per_EM : 2048);
}

/*
 * SunLayoutEngine: where the letters of a text go. sun.font.AmigaLayout does
 * it in Java.
 */
static NATIVE(NewFace) { RESULTLONG(1); }

static NATIVE(Layout) {
	jclass clazz = (*env)->FindClass(env, "sun/font/AmigaLayout");
	jvalue args[13];
	int i;

	for(i = 0; i < 13; i++) args[i].j = 0;
	args[0].l = OBJ(0);
	args[1].l = OBJ(1);
	args[2].l = OBJ(6);
	args[3].l = OBJ(7);
	args[4].i = ARG(9);
	args[5].i = ARG(10);
	args[6].i = ARG(11);
	args[7].l = OBJ(12);
	args[8].i = ARG(13);
	args[9].i = ARG(14);
	if(clazz) (*env)->CallStaticVoidMethodA(env, clazz, (*env)->GetStaticMethodID(env, clazz, "layout",
		"(Lsun/font/Font2D;Lsun/font/FontStrike;[CLsun/font/GlyphLayout$GVData;IIILjava/awt/geom/Point2D$Float;II)V"), args);
	RESULT(clazz != NULL);
}

static NATIVE(False) { RESULT(0); }

#define SCALER(name, type, function) { "sun/font/FreetypeFontScaler", name, type, function, SPECIAL }
#define CACHE(name, type, function) { "sun/font/StrikeCache", name, type, function, SPECIAL }
#define FONT "(Lsun/font/Font2D;JJ"

static struct JNINativeMethod methods[] = {
	{ "sun/font/FreetypeFontScaler", "initIDs", "(Ljava/lang/Class;)V", J17_Nothing, SPECIAL },
	SCALER("initNativeScaler", "(Lsun/font/Font2D;IIZI)J", NewScaler),
	SCALER("disposeNativeScaler", "(Lsun/font/Font2D;J)V", DisposeScaler),
	SCALER("createScalerContextNative", "(J[DIIFF)J", NewContext),
	SCALER("getFontMetricsNative", FONT ")Lsun/font/StrikeMetrics;", FontMetrics),
	SCALER("getGlyphAdvanceNative", FONT "I)F", GlyphAdvance),
	SCALER("getGlyphMetricsNative", FONT "ILjava/awt/geom/Point2D$Float;)V", GlyphMetrics),
	SCALER("getGlyphImageNative", FONT "I)J", GlyphImage),
	SCALER("getGlyphOutlineBoundsNative", FONT "I)Ljava/awt/geom/Rectangle2D$Float;", OutlineBounds),
	SCALER("getGlyphOutlineNative", FONT "IFF)Ljava/awt/geom/GeneralPath;", GlyphOutline),
	SCALER("getGlyphVectorOutlineNative", FONT "[IIFF)Ljava/awt/geom/GeneralPath;", GlyphsOutline),
	SCALER("getGlyphPointNative", FONT "II)Ljava/awt/geom/Point2D$Float;", GlyphPoint),
	SCALER("getGlyphCodeNative", "(Lsun/font/Font2D;JC)I", GlyphCode),
	SCALER("getNumGlyphsNative", "(J)I", GlyphCount),
	SCALER("getMissingGlyphCodeNative", "(J)I", MissingGlyph),
	SCALER("getUnitsPerEMNative", "(J)J", UnitsPerEm),
	CACHE("getGlyphCacheDescription", "([J)V", Description),
	CACHE("freeIntPointer", "(I)V", FreeInt),
	CACHE("freeLongPointer", "(J)V", FreeLong),
	CACHE("freeIntMemory", "([IJ)V", FreeInts),
	CACHE("freeLongMemory", "([JJ)V", FreeLongs),
	{ "sun/font/NullFontScaler", "getNullScalerContext", "()J", NullContext, SPECIAL },
	{ "sun/font/NullFontScaler", "getGlyphImage", "(JI)J", NullImage, SPECIAL },
	{ "sun/font/FileFontStrike", "initNative", "()Z", False, SPECIAL },
	{ "sun/font/ColorGlyphSurfaceData", "initOps", "()V", J17_Nothing, SPECIAL },
	{ "sun/font/ColorGlyphSurfaceData", "setCurrentGlyph", "(J)V", J17_Nothing, SPECIAL },
	{ "sun/font/SunLayoutEngine", "createFace", "(Lsun/font/Font2D;J)J", NewFace, SPECIAL },
	{ "sun/font/SunLayoutEngine", "disposeFace", "(J)V", J17_Nothing, SPECIAL },
	{ "sun/font/SunLayoutEngine", "shape", "(Lsun/font/Font2D;Lsun/font/FontStrike;F[FJ[CLsun/font/GlyphLayout$GVData;IIIILjava/awt/geom/Point2D$Float;II)Z", Layout, SPECIAL },
};

struct JNINativeLibrary java17Font = { "java17Font", 1, COUNT(methods), methods };
