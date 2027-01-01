/*
 * File:    java17/zip.c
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
 * java.util.zip: packing and unpacking with zlib (java17/zlib, by Jean-loup
 * Gailly and Mark Adler). OpenJDK takes the same library, so the results are
 * the same to the byte.
 */

#include "java17.h"
#include "zlib/zlib.h"

/* A z_stream in the long at local n */
#define STREAM(n) ((z_stream *)ARG((n) + 1))

static voidpf Take(voidpf opaque, uInt items, uInt size) { return malloc(items * size); }
static void Give(voidpf opaque, voidpf address) { free(address); }

static z_stream *NewStream(void) {
	z_stream *z = calloc(1, sizeof(z_stream));

	if(z) {
		z->zalloc = Take;
		z->zfree = Give;
	}
	return z;
}

static void Made(JNIEnv *env, struct MethodFrame *frame, z_stream *z, int code) {
	if(z && code == Z_OK) {
		RESULTLONG((unsigned long)z);
		return;
	}
	if(!z || code == Z_MEM_ERROR) RaiseException(env, "java/lang/OutOfMemoryError", NULL);
	else if(code == Z_STREAM_ERROR) RaiseException(env, "java/lang/IllegalArgumentException", NULL);
	else RaiseException(env, "java/lang/InternalError", z->msg);
	free(z);
}

/* What an Inflater has while it works: its state and a window of 32 KB. Many
   streams of ZIP files are never closed and stay until the GC finds them, so
   one that has reached its end gives all that back at once */
#define INFLATE_BYTES (40L * 1024L)

/* z->opaque of an Inflater */
#define PLAIN 1		/* no header and no checksum: nowrap */
#define ENDED 2

static void SetKind(z_stream *z, int kind) { z->opaque = (voidpf)(long)kind; }
static int Kind(z_stream *z) { return (int)(long)z->opaque; }

/* inflateInit2() for a new stream or one that InflaterReset() has emptied */
static int Begin(JNIEnv *env, z_stream *z) {
	if(z->state || (Kind(z) & ENDED)) return Z_OK;
	Java17CountBytes(env, INFLATE_BYTES);
	return inflateInit2(z, (Kind(z) & PLAIN) ? -MAX_WBITS : MAX_WBITS);
}

/* init(boolean nowrap) */
static NATIVE(InflaterNew) {
	z_stream *z = NewStream();

	if(z) SetKind(z, ARG(0) ? PLAIN : 0);
	Made(env, frame, z, z ? Begin(env, z) : Z_MEM_ERROR);
}

/* init(int level, int strategy, boolean nowrap) */
static NATIVE(DeflaterNew) {
	z_stream *z = NewStream();

	Made(env, frame, z, z ? deflateInit2(z, (int)ARG(0), Z_DEFLATED, ARG(2) ? -MAX_WBITS : MAX_WBITS, 8, (int)ARG(1)) : Z_MEM_ERROR);
}

static void DictionarySet(JNIEnv *env, int code) {
	if(code == Z_STREAM_ERROR || code == Z_DATA_ERROR) RaiseException(env, "java/lang/IllegalArgumentException", NULL);
	else if(code != Z_OK) RaiseException(env, "java/lang/InternalError", NULL);
}

/* setDictionary(long, byte[], int, int), setDictionaryBuffer(long, long, int) */
static NATIVE(InflaterDictionary) { Begin(env, STREAM(0)); DictionarySet(env, inflateSetDictionary(STREAM(0), (Bytef *)ELEMENTS(ARG(2)) + ARG(3), ARG(4))); }
static NATIVE(DeflaterDictionary) { DictionarySet(env, deflateSetDictionary(STREAM(0), (Bytef *)ELEMENTS(ARG(2)) + ARG(3), ARG(4))); }
static NATIVE(InflaterDictionaryAt) { Begin(env, STREAM(0)); DictionarySet(env, inflateSetDictionary(STREAM(0), (Bytef *)ARG(3), ARG(4))); }
static NATIVE(DeflaterDictionaryAt) { DictionarySet(env, deflateSetDictionary(STREAM(0), (Bytef *)ARG(3), ARG(4))); }

/*
 * The arguments of the methods that do the work are at the same places: input
 * in 3 to 5, output in 6 to 8, each an array, the start and the length, or an
 * address (64 bits) and the length.
 */
#define IN_ARRAY 1
#define OUT_ARRAY 2

static void SetBuffers(struct MethodFrame *frame, z_stream *z, int kind) {
	// (an empty input has no array)
	z->next_in = !(kind & IN_ARRAY) ? (Bytef *)ARG(4) : ARG(3) ? (Bytef *)ELEMENTS(ARG(3)) + ARG(4) : NULL;
	z->avail_in = ARG(5);
	z->next_out = kind & OUT_ARRAY ? (Bytef *)ELEMENTS(ARG(6)) + ARG(7) : (Bytef *)ARG(7);
	z->avail_out = ARG(8);
}

/* What both give back: 31 bits read, 31 bits written, two flags */
static jlong Progress(struct MethodFrame *frame, z_stream *z, int finished, int other) {
	return (jlong)(ARG(5) - z->avail_in) | (jlong)(ARG(8) - z->avail_out) << 31 | (jlong)finished << 62 | (jlong)other << 63;
}

static void DoInflate(JNIEnv *env, struct MethodFrame *frame, int kind) {
	z_stream *z = STREAM(1);
	jclass clazz;
	int code;

	SetBuffers(frame, z, kind);
	code = Begin(env, z);
	if(Kind(z) & ENDED) code = Z_STREAM_END;
	else if(code == Z_OK && (code = inflate(z, Z_SYNC_FLUSH)) == Z_STREAM_END) {
		SetKind(z, Kind(z) | ENDED);
		inflateEnd(z);
	}
	switch(code) {
	case Z_OK:
	case Z_STREAM_END:
	case Z_NEED_DICT:
		RESULTLONG(Progress(frame, z, code == Z_STREAM_END, code == Z_NEED_DICT));
		break;
	case Z_BUF_ERROR:
		RESULTLONG(0);
		break;
	case Z_DATA_ERROR:
		clazz = (*env)->GetObjectClass(env, OBJ(0));
		(*env)->SetIntField(env, OBJ(0), (*env)->GetFieldID(env, clazz, "inputConsumed", "I"), ARG(5) - z->avail_in);
		(*env)->SetIntField(env, OBJ(0), (*env)->GetFieldID(env, clazz, "outputConsumed", "I"), ARG(8) - z->avail_out);
		RaiseException(env, "java/util/zip/DataFormatException", z->msg);
		break;
	case Z_MEM_ERROR:
		RaiseException(env, "java/lang/OutOfMemoryError", NULL);
		break;
	default:
		RaiseException(env, "java/lang/InternalError", z->msg);
	}
}

/* Two more arguments: how to flush, and new settings (1 | strategy << 1 | level << 3) or 0 */
static void DoDeflate(JNIEnv *env, struct MethodFrame *frame, int kind) {
	z_stream *z = STREAM(1);
	int settings = ARG(10), code;

	SetBuffers(frame, z, kind);
	code = settings & 1 ? deflateParams(z, settings >> 3, (settings >> 1) & 3) : deflate(z, (int)ARG(9));
	if(code == Z_BUF_ERROR && !(settings & 1)) RESULTLONG(0);
	else if(code == Z_OK || code == Z_STREAM_END || code == Z_BUF_ERROR)
		// (the last bit: the settings are not in use yet)
		RESULTLONG(Progress(frame, z, code == Z_STREAM_END && !(settings & 1), code == Z_BUF_ERROR));
	else RaiseException(env, "java/lang/InternalError", z->msg);
}

static NATIVE(InflateArrays) { DoInflate(env, frame, IN_ARRAY | OUT_ARRAY); }
static NATIVE(InflateArrayTo) { DoInflate(env, frame, IN_ARRAY); }
static NATIVE(InflateToArray) { DoInflate(env, frame, OUT_ARRAY); }
static NATIVE(InflateMemory) { DoInflate(env, frame, 0); }
static NATIVE(DeflateArrays) { DoDeflate(env, frame, IN_ARRAY | OUT_ARRAY); }
static NATIVE(DeflateArrayTo) { DoDeflate(env, frame, IN_ARRAY); }
static NATIVE(DeflateToArray) { DoDeflate(env, frame, OUT_ARRAY); }
static NATIVE(DeflateMemory) { DoDeflate(env, frame, 0); }

static NATIVE(GetAdler) { RESULT(STREAM(0)->adler); }
/* ZipFile keeps an Inflater for every stream of a file that was open at the
   same time, NetBeans 1500 of them. So one that waits has no memory */
static NATIVE(InflaterReset) {
	z_stream *z = STREAM(0);

	if(z->state) inflateEnd(z);
	SetKind(z, Kind(z) & ~ENDED);
	if(!(Kind(z) & PLAIN)) z->adler = 1;
}
static NATIVE(DeflaterReset) { if(deflateReset(STREAM(0)) != Z_OK) RaiseException(env, "java/lang/InternalError", NULL); }
static NATIVE(InflaterEnd) { inflateEnd(STREAM(0)); free(STREAM(0)); }
static NATIVE(DeflaterEnd) { deflateEnd(STREAM(0)); free(STREAM(0)); }

/* update(int, int), with a byte[], start and length, or an address, start and length */
static NATIVE(CrcByte) { Bytef b = ARG(1); RESULT(crc32(ARG(0), &b, 1)); }
static NATIVE(CrcBytes) { RESULT(crc32(ARG(0), (Bytef *)ELEMENTS(ARG(1)) + ARG(2), ARG(3))); }
static NATIVE(CrcMemory) { RESULT(crc32(ARG(0), (Bytef *)ARG(2) + ARG(3), ARG(4))); }
static NATIVE(AdlerByte) { Bytef b = ARG(1); RESULT(adler32(ARG(0), &b, 1)); }
static NATIVE(AdlerBytes) { RESULT(adler32(ARG(0), (Bytef *)ELEMENTS(ARG(1)) + ARG(2), ARG(3))); }
static NATIVE(AdlerMemory) { RESULT(adler32(ARG(0), (Bytef *)ARG(2) + ARG(3), ARG(4))); }

#define INFLATER(name, type, function) { "java/util/zip/Inflater", name, type, function, SPECIAL }
#define DEFLATER(name, type, function) { "java/util/zip/Deflater", name, type, function, SPECIAL }

static struct JNINativeMethod methods[] = {
	INFLATER("initIDs", "()V", J17_Nothing),
	INFLATER("init", "(Z)J", InflaterNew),
	INFLATER("setDictionary", "(J[BII)V", InflaterDictionary),
	INFLATER("setDictionaryBuffer", "(JJI)V", InflaterDictionaryAt),
	INFLATER("inflateBytesBytes", "(J[BII[BII)J", InflateArrays),
	INFLATER("inflateBytesBuffer", "(J[BIIJI)J", InflateArrayTo),
	INFLATER("inflateBufferBytes", "(JJI[BII)J", InflateToArray),
	INFLATER("inflateBufferBuffer", "(JJIJI)J", InflateMemory),
	INFLATER("getAdler", "(J)I", GetAdler),
	INFLATER("reset", "(J)V", InflaterReset),
	INFLATER("end", "(J)V", InflaterEnd),
	DEFLATER("init", "(IIZ)J", DeflaterNew),
	DEFLATER("setDictionary", "(J[BII)V", DeflaterDictionary),
	DEFLATER("setDictionaryBuffer", "(JJI)V", DeflaterDictionaryAt),
	DEFLATER("deflateBytesBytes", "(J[BII[BIIII)J", DeflateArrays),
	DEFLATER("deflateBytesBuffer", "(J[BIIJIII)J", DeflateArrayTo),
	DEFLATER("deflateBufferBytes", "(JJI[BIIII)J", DeflateToArray),
	DEFLATER("deflateBufferBuffer", "(JJIJIII)J", DeflateMemory),
	DEFLATER("getAdler", "(J)I", GetAdler),
	DEFLATER("reset", "(J)V", DeflaterReset),
	DEFLATER("end", "(J)V", DeflaterEnd),
	{ "java/util/zip/CRC32", "update", "(II)I", CrcByte, SPECIAL },
	{ "java/util/zip/CRC32", "updateBytes0", "(I[BII)I", CrcBytes, SPECIAL },
	{ "java/util/zip/CRC32", "updateByteBuffer0", "(IJII)I", CrcMemory, SPECIAL },
	{ "java/util/zip/Adler32", "update", "(II)I", AdlerByte, SPECIAL },
	{ "java/util/zip/Adler32", "updateBytes", "(I[BII)I", AdlerBytes, SPECIAL },
	{ "java/util/zip/Adler32", "updateByteBuffer", "(IJII)I", AdlerMemory, SPECIAL },
};

struct JNINativeLibrary java17Zip = { "java17Zip", 1, COUNT(methods), methods };
