/*
 * File:    java17/picture.c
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
 * Pictures that come in pieces: the data of GIF files, and palette pixels
 * for java.awt.Image (sun.awt.image).
 */

#include "draw.h"

/* boolean setICMpixels(int x, int y, int w, int h, int[] lut, byte[] pix, int off, int scansize, IntegerComponentRaster):
   the caller has checked all but the raster */
static NATIVE(PalettePixels) {
	static long data, offsets, stride, step;
	long x = ARG(1), y = ARG(2), w = ARG(3), h = ARG(4), off = ARG(7), scan = ARG(8), line, pixel, first, i;
	jobject lut = OBJ(5), pix = OBJ(6), raster = OBJ(9), array, start;

	if(!step) {
		data = FieldOf(env, "sun/awt/image/IntegerComponentRaster", "data", "[I");
		offsets = FieldOf(env, "sun/awt/image/IntegerComponentRaster", "dataOffsets", "[I");
		stride = FieldOf(env, "sun/awt/image/IntegerComponentRaster", "scanlineStride", "I");
		step = FieldOf(env, "sun/awt/image/IntegerComponentRaster", "pixelStride", "I");
	}
	if(!lut || !pix || !raster || !(array = (jobject)FIELD(raster, data)) || !(start = (jobject)FIELD(raster, offsets))) {
		RESULT(0);
		return;
	}
	line = FIELD(raster, stride);
	pixel = FIELD(raster, step);
	first = *(jint *)ELEMENTS(start) + y * line + x * pixel;
	if(LENGTH(lut) < 256 || first < 0 || line < 0 || pixel < 0 || first + (h - 1) * line + (w - 1) * pixel >= LENGTH(array)) {
		RESULT(0);
		return;
	}
	for(; h > 0; h--, first += line, off += scan) {
		const unsigned char *from = (unsigned char *)ELEMENTS(pix) + off;
		const jint *colours = ELEMENTS(lut);
		jint *to = (jint *)ELEMENTS(array) + first;

		for(i = 0; i < w; i++, to += pixel) *to = colours[from[i]];
	}
	RESULT(1);
}

/* boolean setDiffICM(int x, int y, int w, int h, int[] lut, int transPix, int numLut, IndexColorModel icm, byte[] pix,
   int off, int scansize, ByteComponentRaster bct, int chanOff): these pixels have another palette than the picture.
   Colours that are missing in lut are added; false if there is no more room */
static NATIVE(OtherPalette) {
	static long data, stride, step, colours, size, clear, bits, used, usedClear;
	long x = ARG(1), y = ARG(2), w = ARG(3), h = ARG(4), clearNow = ARG(6), count = ARG(7), off = ARG(10), scan = ARG(11);
	long line, pixel, first, most, newSize, newClear, i, k;
	jobject lut = OBJ(5), icm = OBJ(8), pix = OBJ(9), raster = OBJ(12), array, palette;
	short map[256];

	RESULT(0);
	if(!usedClear) {
		data = FieldOf(env, "sun/awt/image/ByteComponentRaster", "data", "[B");
		stride = FieldOf(env, "sun/awt/image/ByteComponentRaster", "scanlineStride", "I");
		step = FieldOf(env, "sun/awt/image/ByteComponentRaster", "pixelStride", "I");
		colours = FieldOf(env, "java/awt/image/IndexColorModel", "rgb", "[I");
		size = FieldOf(env, "java/awt/image/IndexColorModel", "map_size", "I");
		clear = FieldOf(env, "java/awt/image/IndexColorModel", "transparent_index", "I");
		bits = FieldOf(env, "java/awt/image/ColorModel", "pixel_bits", "I");
		used = FieldOf(env, "sun/awt/image/ImageRepresentation", "numSrcLUT", "I");
		usedClear = FieldOf(env, "sun/awt/image/ImageRepresentation", "srcLUTtransIndex", "I");
	}
	if(!lut || !icm || !pix || !raster || !(array = (jobject)FIELD(raster, data)) || !(palette = (jobject)FIELD(icm, colours))) return;
	line = FIELD(raster, stride);
	pixel = FIELD(raster, step);
	first = (long)ARG(13) + y * line + x * pixel;
	most = 1L << (FIELD(icm, bits) > 8 ? 8 : FIELD(icm, bits));
	if(most > LENGTH(lut)) most = LENGTH(lut);
	newSize = FIELD(icm, size);
	if(newSize > LENGTH(palette)) newSize = LENGTH(palette);
	newClear = FIELD(icm, clear);
	if(first < 0 || line < 0 || pixel < 0 || first + (h - 1) * line + (w - 1) * pixel >= LENGTH(array)) return;
	for(i = 0; i < 256; i++) map[i] = -1;
	for(k = 0; k < h; k++) {
		const unsigned char *from = (unsigned char *)ELEMENTS(pix) + off + k * scan;

		for(i = 0; i < w; i++) if(map[from[i]] < 0) {
			long c = from[i], n;
			jint colour = c < newSize ? ((jint *)ELEMENTS(palette))[c] : 0, *known = ELEMENTS(lut);

			if(c == newClear && clearNow >= 0) n = clearNow;
			else {
				for(n = 0; n < count; n++) if(n != clearNow && known[n] == colour) break;
				if(n == count) {
					if(count >= most) return;
					known[count++] = colour;
					if(c == newClear) clearNow = n;
				}
			}
			map[c] = n;
		}
	}
	for(; h > 0; h--, first += line, off += scan) {
		const unsigned char *from = (unsigned char *)ELEMENTS(pix) + off;
		unsigned char *to = (unsigned char *)ELEMENTS(array) + first;

		for(i = 0; i < w; i++, to += pixel) *to = map[from[i]];
	}
	FIELD(OBJ(0), used) = count;
	FIELD(OBJ(0), usedClear) = clearNow;
	frame->stack[frame->stackPointer - 1] = 1;
}

/* boolean parseImage(int x, int y, int width, int height, boolean interlace, int initCodeSize, byte[] block, byte[] rasline,
   IndexColorModel): the packed data (LZW) of a picture in a GIF file */
static NATIVE(GifPixels) {
	static jmethodID read, send;
	static long prefixes, suffixes, turned;
	static const char firstOf[] = { 0, 4, 2, 1 }, stepOf[] = { 8, 8, 4, 2 };
	long x = ARG(1), y = ARG(2), width = ARG(3), height = ARG(4), pass = 0, row = 0, column = 0, i;
	int interlace = ARG(5), start = ARG(6), size, clear, next, last = -1, first = 0, ended = 0, done = height <= 0;
	unsigned long bits = 0;
	int have = 0, left = 0, at = 0;
	jobject block = OBJ(7), line = OBJ(8), model = OBJ(9), decoder = OBJ(0);
	unsigned char *in, *out, *suffix, *stack;
	unsigned short *prefix;

	RESULT(0);
	if(!turned) {
		jclass clazz = (*env)->FindClass(env, "sun/awt/image/GifImageDecoder");

		read = (*env)->GetMethodID(env, clazz, "readBytes", "([BII)I");
		send = (*env)->GetMethodID(env, clazz, "sendPixels", "(IIII[BLjava/awt/image/ColorModel;)I");
		prefixes = FieldOf(env, "sun/awt/image/GifImageDecoder", "prefix", "[S");
		suffixes = FieldOf(env, "sun/awt/image/GifImageDecoder", "suffix", "[B");
		turned = FieldOf(env, "sun/awt/image/GifImageDecoder", "outCode", "[B");
	}
	if(start < 1 || start > 11 || !block || !line || LENGTH(line) < width || width < 1) return;
	in = ELEMENTS(block);
	out = ELEMENTS(line);
	prefix = ELEMENTS((jobject)FIELD(decoder, prefixes));
	suffix = ELEMENTS((jobject)FIELD(decoder, suffixes));
	stack = ELEMENTS((jobject)FIELD(decoder, turned));
	clear = 1 << start;
	for(i = 0; i < clear; i++) suffix[i] = i;
	next = clear + 2;
	size = start + 1;
	for(;;) {
		int code, c, n = 0;

		while(have < size && !ended) {
			if(at >= left) {
				// The next piece of the file: its length and as many bytes
				if((*env)->CallIntMethod(env, decoder, read, block, 0, 1) || (*env)->ExceptionOccurred(env)) return;
				left = in[0];
				at = 0;
				if(!left) {
					ended = 1;
					break;
				}
				if((*env)->CallIntMethod(env, decoder, read, block, 0, left) || (*env)->ExceptionOccurred(env)) return;
			}
			bits |= (unsigned long)in[at++] << have;
			have += 8;
		}
		if(have < size) break;
		code = bits & ((1 << size) - 1);
		bits >>= size;
		have -= size;
		if(code == clear) {
			next = clear + 2;
			size = start + 1;
			last = -1;
			continue;
		}
		if(code == clear + 1) break;
		if(done) continue;
		if(last < 0) {
			if(code > clear) return;
			first = code;
			stack[n++] = code;
		} else {
			c = code;
			if(code >= next) {
				// The one that is made just now
				if(code > next) return;
				stack[n++] = first;
				c = last;
			}
			while(c > clear && n < 4096) {
				stack[n++] = suffix[c];
				c = prefix[c];
			}
			first = c;
			stack[n++] = c;
			if(next < 4096) {
				prefix[next] = last;
				suffix[next++] = first;
				if(next == 1 << size && size < 12) size++;
			}
		}
		last = code;
		while(n > 0 && !done) {
			out[column++] = stack[--n];
			if(column < width) continue;
			column = 0;
			if((*env)->CallIntMethod(env, decoder, send, x, y + row, width, 1, line, model) <= 0 || (*env)->ExceptionOccurred(env)) return;
			if(!interlace) done = ++row >= height;
			else {
				row += stepOf[pass];
				while(row >= height && pass < 4) if(++pass < 4) row = firstOf[pass];
				done = pass == 4;
			}
		}
	}
	// What is left of the pieces
	while(!ended) {
		if((*env)->CallIntMethod(env, decoder, read, block, 0, 1) || (*env)->ExceptionOccurred(env)) return;
		if(!(left = in[0])) ended = 1;
		else if((*env)->CallIntMethod(env, decoder, read, block, 0, left) || (*env)->ExceptionOccurred(env)) return;
	}
	frame->stack[frame->stackPointer - 1] = 1;
}

#define REPRESENTATION "sun/awt/image/ImageRepresentation"
#define GIF "sun/awt/image/GifImageDecoder"

static struct JNINativeMethod methods[] = {
	{ REPRESENTATION, "initIDs", "()V", J17_Nothing, SPECIAL },
	{ REPRESENTATION, "setICMpixels", "(IIII[I[BIILsun/awt/image/IntegerComponentRaster;)Z", PalettePixels, SPECIAL },
	{ REPRESENTATION, "setDiffICM", "(IIII[IIILjava/awt/image/IndexColorModel;[BIILsun/awt/image/ByteComponentRaster;I)Z", OtherPalette, SPECIAL },
	{ GIF, "initIDs", "()V", J17_Nothing, SPECIAL },
	{ GIF, "parseImage", "(IIIIZI[B[BLjava/awt/image/IndexColorModel;)Z", GifPixels, SPECIAL },
	// (Java does the work without it)
	{ "sun/awt/image/ImagingLib", "init", "()Z", J17_Zero, SPECIAL },
	{ "sun/awt/DebugSettings", "setCTracingOn", "(Z)V", J17_Nothing, SPECIAL },
	{ "sun/awt/DebugSettings", "setCTracingOn", "(ZLjava/lang/String;)V", J17_Nothing, SPECIAL },
	{ "sun/awt/DebugSettings", "setCTracingOn", "(ZLjava/lang/String;I)V", J17_Nothing, SPECIAL },
	{ "java/awt/SplashScreen", "_getInstance", "()J", J17_ZeroLong, SPECIAL },
};

struct JNINativeLibrary java17Picture = { "java17Picture", 1, COUNT(methods), methods };
