/*
 * File:    java17/fast.c
 * Project: JAmiga
 *
 * Copyright (C) 2027 Peter Werno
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
 * Methods that the class library has in Java, but that take a lot of time
 * there. When such a class is loaded its methods become native ones. (The JDK
 * does the same with its "intrinsics" in the JIT compiler.) The result has to
 * be the same as that of the Java code, which has checked the arguments.
 */

#include "java17.h"
#include <exec/execbase.h>
#include "java-crypto/hash.h"
#include "java-ssl/bignum.h"

static unsigned long FieldAt(JNIEnv *env, const char *clazz, const char *name, const char *type) {
	return (unsigned long)(*env)->GetFieldID(env, (*env)->FindClass(env, clazz), name, type);
}

/* --- The names in lib/modules, for the file system jrt:/ --- */

/* static String stringFromByteBuffer(ByteBuffer, int place): the text there, it ends with a 0 */
static NATIVE(ImageString) {
	static unsigned long address, heap, offset, limit;
	unsigned long place = ARG(1);
	const char *text, *end;

	if(!OBJ(0)) {
		RaiseException(env, "java/lang/NullPointerException", NULL);
		return;
	}
	if(!limit) {
		address = FieldAt(env, "java/nio/Buffer", "address", "J");
		heap = FieldAt(env, "java/nio/ByteBuffer", "hb", "[B");
		offset = FieldAt(env, "java/nio/ByteBuffer", "offset", "I");
		limit = FieldAt(env, "java/nio/Buffer", "limit", "I");
	}
	if(FIELD(OBJ(0), heap)) text = (char *)ELEMENTS(FIELD(OBJ(0), heap)) + FIELD(OBJ(0), offset);
	else text = (char *)FIELD(OBJ(0), address + 4);
	end = place < FIELD(OBJ(0), limit) ? memchr(text + place, 0, FIELD(OBJ(0), limit) - place) : NULL;
	if(!end) {
		RaiseException(env, "java/lang/InternalError", "No terminating zero byte for modified UTF-8 byte sequence");
		return;
	}
	RESULT((*env)->NewStringUTF(env, text + place));
}

/* --- Checksums: void implCompress0(byte[] data, int place), one block --- */

static void Compress(JNIEnv *env, struct MethodFrame *frame, int algorithm, const char *clazz, const char *type, unsigned long *field) {
	if(!*field) *field = FieldAt(env, clazz, "state", type);
	HashBlocks(algorithm, ELEMENTS(FIELD(OBJ(0), *field)), (unsigned char *)ELEMENTS(OBJ(1)) + ARG(2), 1);
}

#define HASH(name, clazz, algorithm, type) static NATIVE(name) { \
	static unsigned long state; \
	Compress(env, frame, algorithm, clazz, type, &state); \
}
HASH(CompressMd5, "sun/security/provider/MD5", HASH_MD5, "[I")
HASH(CompressSha1, "sun/security/provider/SHA", HASH_SHA1, "[I")
HASH(CompressSha256, "sun/security/provider/SHA2", HASH_SHA256, "[I")
HASH(CompressSha512, "sun/security/provider/SHA5", HASH_SHA512, "[J")

/* --- java.math.BigInteger: the first int is the highest one --- */

/* static int implMulAdd(int[] out, int[] in, int offset, int len, int k):
   out += in * k, offset ints before the end of out */
static NATIVE(MulAdd) {
	long length = ARG(3);
	u32 *out = (u32 *)ELEMENTS(OBJ(0)) + LENGTH(OBJ(0)) - ARG(2) - length;

	RESULT(length > 0 ? BigAddMul(out, ELEMENTS(OBJ(1)), length, ARG(4)) : 0);
}

static void Multiply(JNIEnv *env, struct MethodFrame *frame, jobject x, long xLength, jobject y, long yLength, jobject z) {
	const u32 *a;
	u32 *to;
	long i;

	if(!z || LENGTH(z) < xLength + yLength) z = (*env)->NewIntArray(env, xLength + yLength);
	if(!z) return;
	a = ELEMENTS(x);
	to = ELEMENTS(z);
	memset(to, 0, (xLength + yLength) * sizeof(u32));
	if(yLength > 0) for(i = xLength - 1; i >= 0; i--) to[i] = BigAddMul(to + i + 1, ELEMENTS(y), yLength, a[i]);
	RESULT(z);
}

/* static int[] implMultiplyToLen(int[] x, int xlen, int[] y, int ylen, int[] z) */
static NATIVE(MultiplyToLen) { Multiply(env, frame, OBJ(0), ARG(1), OBJ(2), ARG(3), OBJ(4)); }

/* static int[] implSquareToLen(int[] x, int len, int[] z, int zlen) */
static NATIVE(SquareToLen) { Multiply(env, frame, OBJ(0), ARG(1), OBJ(0), ARG(1), OBJ(2)); }

static struct JNINativeMethod methods[] = {
	{ "jdk/internal/jimage/ImageStringsReader", "stringFromByteBuffer", "(Ljava/nio/ByteBuffer;I)Ljava/lang/String;", ImageString, SPECIAL },
	{ "sun/security/provider/MD5", "implCompress0", "([BI)V", CompressMd5, SPECIAL },
	{ "sun/security/provider/SHA", "implCompress0", "([BI)V", CompressSha1, SPECIAL },
	{ "sun/security/provider/SHA2", "implCompress0", "([BI)V", CompressSha256, SPECIAL },
	{ "sun/security/provider/SHA5", "implCompress0", "([BI)V", CompressSha512, SPECIAL },
	{ "java/math/BigInteger", "implMulAdd", "([I[IIII)I", MulAdd, SPECIAL },
	{ "java/math/BigInteger", "implMultiplyToLen", "([II[II[I)[I", MultiplyToLen, SPECIAL },
	{ "java/math/BigInteger", "implSquareToLen", "([II[II)[I", SquareToLen, SPECIAL },
};

struct JNINativeLibrary java17Fast = { "java17Fast", 1, COUNT(methods), methods };

/* 32 x 32 = 64 bits: the 68020 to 68040 can, the 68060 (AttnFlags bit 7) would have to emulate it */
void Java17FastInit(void) {
#ifdef __mc68000__
	BigInit((SysBase->AttnFlags & AFF_68020) && !(SysBase->AttnFlags & (1 << 7)));
#endif
}

/* A class has been read: its methods of this table become native. The classes
   are those of the boot loader; lib/jrt-fs.jar has the first one once more, for
   programs that open jrt:/ with a java.home */
void Java17FastMethods(struct ClassInfo *cl) {
	struct MethodInfo *m;
	int i, j;

	if(!cl->className) return;
	for(i = 0; i < (cl->loader ? 1 : COUNT(methods)); i++) {
		if(strcmp(cl->className, methods[i].className)) continue;
		for(j = 0; j < cl->methodCount; j++) {
			m = &cl->methods[j];
			if(strcmp(m->name, methods[i].methodName) || strcmp(m->type, methods[i].methodDescriptor)) continue;
			m->flags = (m->flags & ~METHOD_FLAG_LINES) | METHOD_FLAG_NATIVE;
			m->maxStack = m->maxLocals = m->codeLength = m->exceptionTableLength = 0;
			m->code = NULL;
		}
	}
}
