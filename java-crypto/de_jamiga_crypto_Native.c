/*
 * File:    java-crypto/de_jamiga_crypto_Native.c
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
 * The native methods of de.jamiga.crypto.Native. Java has checked all
 * offsets and lengths. There is no state here: everything is in the arrays.
 * (Also compiled for the computer of the tests, see ci/crypto-test.sh.)
 */

#include <string.h>

#include "de_jamiga_crypto_Native.h"
#include "block.h"
#include "hash.h"
#include "power.h"
#include "random.h"

#if defined(__m68k__) || defined(__mc68000__) || defined(JA_NATIVE_PPC)
#include <exec/types.h>
#include <exec/memory.h>
#include <proto/exec.h>

extern struct ExecBase *SysBase;

#define ALLOC(size)	AllocVec(size, MEMF_PUBLIC | MEMF_CLEAR)
#define FREE(p)		FreeVec(p)
#else
#include <stdlib.h>

#define ALLOC(size)	calloc(1, size)
#define FREE(p)		free(p)
#endif

#define BYTES(array)		((unsigned char *)(*env)->GetByteArrayElements(env, array, NULL))
#define DONE(array, p)		(*env)->ReleaseByteArrayElements(env, array, (jbyte *)(p), 0)
#define WORDS(array)		((uint32_t *)(*env)->GetIntArrayElements(env, array, NULL))
#define WORDSDONE(array, p)	(*env)->ReleaseIntArrayElements(env, array, (jint *)(p), 0)

JNIEXPORT void JNICALL Java_de_jamiga_crypto_Native_hash(JNIEnv *env, jclass clazz, jint algorithm, jintArray state, jbyteArray data, jint offset, jint blocks) {
	unsigned char *bytes = BYTES(data);
	uint32_t *words = WORDS(state);

	HashBlocks(algorithm, words, bytes + offset, blocks);
	WORDSDONE(state, words);
	DONE(data, bytes);
}

JNIEXPORT void JNICALL Java_de_jamiga_crypto_Native_repeat(JNIEnv *env, jclass clazz, jint algorithm, jbyteArray data, jbyteArray suffix, jint count) {
	unsigned char *bytes = BYTES(data), *more = BYTES(suffix);

	if(count > 0) HashRepeat(algorithm, bytes, more, (*env)->GetArrayLength(env, suffix), count);
	DONE(suffix, more);
	DONE(data, bytes);
}

JNIEXPORT void JNICALL Java_de_jamiga_crypto_Native_derive(JNIEnv *env, jclass clazz, jint algorithm, jintArray inner, jintArray outer, jbyteArray u, jbyteArray t, jint count) {
	uint32_t *in = WORDS(inner), *out = WORDS(outer);
	unsigned char *a = BYTES(u), *b = BYTES(t);

	if(count > 0) HashDerive(algorithm, in, out, a, b, count);
	DONE(t, b);
	DONE(u, a);
	WORDSDONE(outer, out);
	WORDSDONE(inner, in);
}

JNIEXPORT jintArray JNICALL Java_de_jamiga_crypto_Native_key(JNIEnv *env, jclass clazz, jint algorithm, jbyteArray key, jint bits, jboolean inverse) {
	jintArray result = (*env)->NewIntArray(env, BlockWords(algorithm));
	unsigned char *bytes;
	uint32_t *words;
	int ok;

	if(!result) return NULL;
	bytes = BYTES(key);
	words = WORDS(result);
	ok = BlockKey(words, algorithm, bytes, (*env)->GetArrayLength(env, key), bits, inverse != 0);
	WORDSDONE(result, words);
	DONE(key, bytes);
	return ok ? result : NULL;
}

JNIEXPORT void JNICALL Java_de_jamiga_crypto_Native_run(JNIEnv *env, jclass clazz, jintArray cipher, jint mode, jboolean decrypt, jbyteArray iv, jint segment, jbyteArray in, jint inOffset, jbyteArray out, jint outOffset, jint length) {
	uint32_t *words = WORDS(cipher);
	unsigned char *vector = iv ? BYTES(iv) : NULL;
	// (another VM may give copies)
	int same = (*env)->IsSameObject(env, in, out);
	unsigned char *to = BYTES(out), *from = same ? to : BYTES(in);

	if(words[0] == BLOCK_RC4) StreamRun(words, from + inOffset, to + outOffset, length);
	else BlockRun(words, mode, decrypt != 0, vector, segment, from + inOffset, to + outOffset, length);
	if(!same) DONE(in, from);
	DONE(out, to);
	if(iv) DONE(iv, vector);
	WORDSDONE(cipher, words);
}

/* The bytes of a number, the highest first, as n words */
static void ToWords(u32 *words, long n, const unsigned char *bytes, long length) {
	long i, shift = 0;

	memset(words, 0, n * sizeof(u32));
	for(i = length - 1; i >= 0 && shift < 32 * n; i--, shift += 8)
		words[n - 1 - (shift >> 5)] |= (u32)bytes[i] << (shift & 31);
}

static jbyteArray FromWords(JNIEnv *env, const u32 *words, long n) {
	jbyteArray result = (*env)->NewByteArray(env, 4 * n);
	unsigned char *bytes;
	long i;

	if(!result) return NULL;
	bytes = BYTES(result);
	for(i = 0; i < 4 * n; i++) bytes[i] = words[i >> 2] >> (24 - 8 * (i & 3));
	DONE(result, bytes);
	return result;
}

JNIEXPORT jbyteArray JNICALL Java_de_jamiga_crypto_Native_power(JNIEnv *env, jclass clazz, jbyteArray base, jbyteArray exponent, jbyteArray modulus) {
	long length = (*env)->GetArrayLength(env, modulus), n = (length + 3) >> 2;
	long exponentLength = (*env)->GetArrayLength(env, exponent), en = (exponentLength + 3) >> 2;
	u32 *memory = ALLOC((3 * n + en + POWER_WORK(n)) * sizeof(u32));
	u32 *m = memory, *b = m + n, *r = b + n, *e = r + n, *work = e + en;
	unsigned char *bytes;
	jbyteArray result;

	if(!memory) return NULL;
	bytes = BYTES(modulus);
	ToWords(m, n, bytes, length);
	DONE(modulus, bytes);
	bytes = BYTES(base);
	ToWords(b, n, bytes, (*env)->GetArrayLength(env, base));
	DONE(base, bytes);
	bytes = BYTES(exponent);
	ToWords(e, en, bytes, exponentLength);
	DONE(exponent, bytes);
	Power(r, b, e, en, m, n, work);
	result = FromWords(env, r, n);
	memset(memory, 0, (3 * n + en + POWER_WORK(n)) * sizeof(u32));
	FREE(memory);
	return result;
}

JNIEXPORT jbyteArray JNICALL Java_de_jamiga_crypto_Native_prime(JNIEnv *env, jclass clazz, jbyteArray start) {
	long length = (*env)->GetArrayLength(env, start), n = (length + 3) >> 2;
	u32 *memory = ALLOC((n + PRIME_WORK(n)) * sizeof(u32));
	jbyteArray result = NULL;
	unsigned char *bytes;

	if(!memory) return NULL;
	bytes = BYTES(start);
	ToWords(memory, n, bytes, length);
	DONE(start, bytes);
	if(NextPrime(memory, n, memory + n)) result = FromWords(env, memory, n);
	memset(memory, 0, (n + PRIME_WORK(n)) * sizeof(u32));
	FREE(memory);
	return result;
}

JNIEXPORT void JNICALL Java_de_jamiga_crypto_Native_seed(JNIEnv *env, jclass clazz, jbyteArray seed) {
	unsigned char random[32];

	RandomSeed(random);
	(*env)->SetByteArrayRegion(env, seed, 0, sizeof(random), (jbyte *)random);
	memset(random, 0, sizeof(random));
}
