/*
 * File:    java-net/de_jamiga_io_Net.h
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
 * The native methods of de.jamiga.io.Net
 */

#ifndef JAMIGA_DE_JAMIGA_IO_NET_H
#define JAMIGA_DE_JAMIGA_IO_NET_H

#include "jni.h"

JNIEXPORT jint JNICALL Java_de_jamiga_io_Net_socket(JNIEnv *env, jclass clazz, jboolean);
JNIEXPORT jint JNICALL Java_de_jamiga_io_Net_connect(JNIEnv *env, jclass clazz, jint, jint, jint, jint);
JNIEXPORT jint JNICALL Java_de_jamiga_io_Net_finishConnect(JNIEnv *env, jclass clazz, jint, jint);
JNIEXPORT jint JNICALL Java_de_jamiga_io_Net_writeSome(JNIEnv *env, jclass clazz, jint, jbyteArray, jint, jint);
JNIEXPORT jint JNICALL Java_de_jamiga_io_Net_select(JNIEnv *env, jclass clazz, jint, jintArray, jint, jint);
JNIEXPORT jint JNICALL Java_de_jamiga_io_Net_wake(JNIEnv *env, jclass clazz, jint);
JNIEXPORT jint JNICALL Java_de_jamiga_io_Net_bind(JNIEnv *env, jclass clazz, jint, jint, jint);
JNIEXPORT jint JNICALL Java_de_jamiga_io_Net_listen(JNIEnv *env, jclass clazz, jint, jint);
JNIEXPORT jint JNICALL Java_de_jamiga_io_Net_accept(JNIEnv *env, jclass clazz, jint, jint, jintArray);
JNIEXPORT jint JNICALL Java_de_jamiga_io_Net_read(JNIEnv *env, jclass clazz, jint, jbyteArray, jint, jint, jint);
JNIEXPORT jint JNICALL Java_de_jamiga_io_Net_write(JNIEnv *env, jclass clazz, jint, jbyteArray, jint, jint);
JNIEXPORT jint JNICALL Java_de_jamiga_io_Net_sendTo(JNIEnv *env, jclass clazz, jint, jbyteArray, jint, jint, jint, jint);
JNIEXPORT jint JNICALL Java_de_jamiga_io_Net_receive(JNIEnv *env, jclass clazz, jint, jbyteArray, jint, jint, jint, jboolean, jintArray);
JNIEXPORT jint JNICALL Java_de_jamiga_io_Net_available(JNIEnv *env, jclass clazz, jint);
JNIEXPORT jint JNICALL Java_de_jamiga_io_Net_close(JNIEnv *env, jclass clazz, jint);
JNIEXPORT jint JNICALL Java_de_jamiga_io_Net_shutdown(JNIEnv *env, jclass clazz, jint, jboolean);
JNIEXPORT jint JNICALL Java_de_jamiga_io_Net_getOption(JNIEnv *env, jclass clazz, jint, jint, jintArray);
JNIEXPORT jint JNICALL Java_de_jamiga_io_Net_setOption(JNIEnv *env, jclass clazz, jint, jint, jint);
JNIEXPORT jint JNICALL Java_de_jamiga_io_Net_name(JNIEnv *env, jclass clazz, jint, jboolean, jintArray);
JNIEXPORT jint JNICALL Java_de_jamiga_io_Net_group(JNIEnv *env, jclass clazz, jint, jint, jint, jboolean);
JNIEXPORT jint JNICALL Java_de_jamiga_io_Net_lookup(JNIEnv *env, jclass clazz, jstring, jintArray);
JNIEXPORT jstring JNICALL Java_de_jamiga_io_Net_lookupName(JNIEnv *env, jclass clazz, jint);
JNIEXPORT jstring JNICALL Java_de_jamiga_io_Net_hostName(JNIEnv *env, jclass clazz);
JNIEXPORT jint JNICALL Java_de_jamiga_io_Net_hostAddress(JNIEnv *env, jclass clazz);

/* before the VM closes the library */
JNIEXPORT void JNICALL Java_de_jamiga_io_Net_unload(JavaVM *vm, void *reserved);

#endif /* JAMIGA_DE_JAMIGA_IO_NET_H */
