/*
 * File:    java-sound/de_jamiga_sound_Recorder.h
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


#ifndef _Included_de_jamiga_sound_Recorder
#define _Included_de_jamiga_sound_Recorder

#include "jni.h"

JNIEXPORT jint JNICALL Java_de_jamiga_sound_Recorder_present(JNIEnv *env, jclass clazz);
JNIEXPORT jint JNICALL Java_de_jamiga_sound_Recorder_open(JNIEnv *env, jclass clazz, jint rate, jint frames);
JNIEXPORT void JNICALL Java_de_jamiga_sound_Recorder_close(JNIEnv *env, jclass clazz);
JNIEXPORT jint JNICALL Java_de_jamiga_sound_Recorder_start(JNIEnv *env, jclass clazz);
JNIEXPORT jint JNICALL Java_de_jamiga_sound_Recorder_stop(JNIEnv *env, jclass clazz);
JNIEXPORT jint JNICALL Java_de_jamiga_sound_Recorder_flush(JNIEnv *env, jclass clazz);
JNIEXPORT jint JNICALL Java_de_jamiga_sound_Recorder_available(JNIEnv *env, jclass clazz);
JNIEXPORT jint JNICALL Java_de_jamiga_sound_Recorder_position(JNIEnv *env, jclass clazz);
JNIEXPORT jint JNICALL Java_de_jamiga_sound_Recorder_hardwareRate(JNIEnv *env, jclass clazz);
JNIEXPORT jint JNICALL Java_de_jamiga_sound_Recorder_read(JNIEnv *env, jclass clazz, jbyteArray data, jint offset, jint frames, jint channels, jint format);

#endif
