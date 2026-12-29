/*
 * File:    java-ssl/de_jamiga_ssl_Tls.h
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
 * The native methods of de.jamiga.ssl.Tls
 */

#ifndef JAMIGA_DE_JAMIGA_SSL_TLS_H
#define JAMIGA_DE_JAMIGA_SSL_TLS_H

#include "jni.h"

JNIEXPORT jint JNICALL Java_de_jamiga_ssl_Tls_create(JNIEnv *env, jclass clazz, jstring);
JNIEXPORT void JNICALL Java_de_jamiga_ssl_Tls_prepare(JNIEnv *env, jclass clazz, jint);
JNIEXPORT void JNICALL Java_de_jamiga_ssl_Tls_start(JNIEnv *env, jclass clazz, jint, jint, jbyteArray, jbyteArray);
JNIEXPORT jint JNICALL Java_de_jamiga_ssl_Tls_state(JNIEnv *env, jclass clazz, jint);
JNIEXPORT jint JNICALL Java_de_jamiga_ssl_Tls_error(JNIEnv *env, jclass clazz, jint);
JNIEXPORT jint JNICALL Java_de_jamiga_ssl_Tls_received(JNIEnv *env, jclass clazz, jint, jbyteArray, jint, jint);
JNIEXPORT jint JNICALL Java_de_jamiga_ssl_Tls_toSend(JNIEnv *env, jclass clazz, jint, jbyteArray);
JNIEXPORT jint JNICALL Java_de_jamiga_ssl_Tls_read(JNIEnv *env, jclass clazz, jint, jbyteArray, jint, jint);
JNIEXPORT jint JNICALL Java_de_jamiga_ssl_Tls_write(JNIEnv *env, jclass clazz, jint, jbyteArray, jint, jint);
JNIEXPORT void JNICALL Java_de_jamiga_ssl_Tls_flush(JNIEnv *env, jclass clazz, jint);
JNIEXPORT void JNICALL Java_de_jamiga_ssl_Tls_close(JNIEnv *env, jclass clazz, jint);
JNIEXPORT void JNICALL Java_de_jamiga_ssl_Tls_free(JNIEnv *env, jclass clazz, jint);
JNIEXPORT jint JNICALL Java_de_jamiga_ssl_Tls_issuer(JNIEnv *env, jclass clazz, jint);
JNIEXPORT jboolean JNICALL Java_de_jamiga_ssl_Tls_known(JNIEnv *env, jclass clazz, jint);
JNIEXPORT jint JNICALL Java_de_jamiga_ssl_Tls_verify(JNIEnv *env, jclass clazz, jint, jint, jint, jbyteArray, jint, jboolean);
JNIEXPORT jint JNICALL Java_de_jamiga_ssl_Tls_trust(JNIEnv *env, jclass clazz, jint);
JNIEXPORT jboolean JNICALL Java_de_jamiga_ssl_Tls_resumed(JNIEnv *env, jclass clazz, jint);
JNIEXPORT jboolean JNICALL Java_de_jamiga_ssl_Tls_add(JNIEnv *env, jclass clazz, jint, jbyteArray);
JNIEXPORT void JNICALL Java_de_jamiga_ssl_Tls_allCurves(JNIEnv *env, jclass clazz, jint);
JNIEXPORT jboolean JNICALL Java_de_jamiga_ssl_Tls_matches(JNIEnv *env, jclass clazz, jint, jstring);
JNIEXPORT jbyteArray JNICALL Java_de_jamiga_ssl_Tls_certificate(JNIEnv *env, jclass clazz, jint, jint);
JNIEXPORT jbyteArray JNICALL Java_de_jamiga_ssl_Tls_session(JNIEnv *env, jclass clazz, jint);
JNIEXPORT jbyteArray JNICALL Java_de_jamiga_ssl_Tls_ticket(JNIEnv *env, jclass clazz, jint);
JNIEXPORT jbyteArray JNICALL Java_de_jamiga_ssl_Tls_makeRoot(JNIEnv *env, jclass clazz, jbyteArray);
JNIEXPORT void JNICALL Java_de_jamiga_ssl_Tls_unload(JavaVM *vm, void *reserved);

#endif /* JAMIGA_DE_JAMIGA_SSL_TLS_H */
