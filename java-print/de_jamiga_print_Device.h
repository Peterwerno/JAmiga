/*
 * File:    java-print/de_jamiga_print_Device.h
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
 * The native methods of de.jamiga.print.Device
 */

#ifndef JAMIGA_DE_JAMIGA_PRINT_DEVICE_H
#define JAMIGA_DE_JAMIGA_PRINT_DEVICE_H

#include "jni.h"

JNIEXPORT void JNICALL Java_de_jamiga_print_Device_unload(JavaVM *vm, void *reserved);
JNIEXPORT jint JNICALL Java_de_jamiga_print_Device_open(JNIEnv *env, jclass clazz, jint, jintArray);
JNIEXPORT jint JNICALL Java_de_jamiga_print_Device_port(JNIEnv *env, jclass clazz, jbyteArray, jint, jint);
JNIEXPORT jbyteArray JNICALL Java_de_jamiga_print_Device_name(JNIEnv *env, jclass clazz, jint);
JNIEXPORT jint JNICALL Java_de_jamiga_print_Device_write(JNIEnv *env, jclass clazz, jint, jbyteArray, jint, jboolean);
JNIEXPORT jint JNICALL Java_de_jamiga_print_Device_begin(JNIEnv *env, jclass clazz, jint, jint, jint, jint, jint, jint, jboolean);
JNIEXPORT jint JNICALL Java_de_jamiga_print_Device_next(JNIEnv *env, jclass clazz, jint, jintArray, jint, jint, jint);
JNIEXPORT jint JNICALL Java_de_jamiga_print_Device_strip(JNIEnv *env, jclass clazz, jint, jintArray, jint, jint, jint, jboolean, jboolean);
JNIEXPORT void JNICALL Java_de_jamiga_print_Device_abort(JNIEnv *env, jclass clazz, jint);
JNIEXPORT void JNICALL Java_de_jamiga_print_Device_close(JNIEnv *env, jclass clazz, jint);

/* The library was loaded */
void PrintInit(void);

#endif /* JAMIGA_DE_JAMIGA_PRINT_DEVICE_H */
