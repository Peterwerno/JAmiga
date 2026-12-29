/*
 * File:    java-crypto/de_jamiga_crypto_Native.h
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
 * The native methods of de.jamiga.crypto.Native
 */

#ifndef JAMIGA_DE_JAMIGA_CRYPTO_NATIVE_H
#define JAMIGA_DE_JAMIGA_CRYPTO_NATIVE_H

#include "jni.h"

JNIEXPORT void JNICALL Java_de_jamiga_crypto_Native_hash(JNIEnv *env, jclass clazz, jint, jintArray, jbyteArray, jint, jint);
JNIEXPORT void JNICALL Java_de_jamiga_crypto_Native_repeat(JNIEnv *env, jclass clazz, jint, jbyteArray, jbyteArray, jint);
JNIEXPORT void JNICALL Java_de_jamiga_crypto_Native_derive(JNIEnv *env, jclass clazz, jint, jintArray, jintArray, jbyteArray, jbyteArray, jint);
JNIEXPORT jintArray JNICALL Java_de_jamiga_crypto_Native_key(JNIEnv *env, jclass clazz, jint, jbyteArray, jint, jboolean);
JNIEXPORT void JNICALL Java_de_jamiga_crypto_Native_run(JNIEnv *env, jclass clazz, jintArray, jint, jboolean, jbyteArray, jint, jbyteArray, jint, jbyteArray, jint, jint);
JNIEXPORT jbyteArray JNICALL Java_de_jamiga_crypto_Native_power(JNIEnv *env, jclass clazz, jbyteArray, jbyteArray, jbyteArray);
JNIEXPORT jbyteArray JNICALL Java_de_jamiga_crypto_Native_prime(JNIEnv *env, jclass clazz, jbyteArray);
JNIEXPORT void JNICALL Java_de_jamiga_crypto_Native_seed(JNIEnv *env, jclass clazz, jbyteArray);

#endif /* JAMIGA_DE_JAMIGA_CRYPTO_NATIVE_H */
