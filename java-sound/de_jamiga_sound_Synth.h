/*
 * File:    java-sound/de_jamiga_sound_Synth.h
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
 * The native methods of de.jamiga.sound.Synth
 */

#ifndef JAMIGA_DE_JAMIGA_SOUND_SYNTH_H
#define JAMIGA_DE_JAMIGA_SOUND_SYNTH_H

#include "jni.h"

JNIEXPORT jint JNICALL Java_de_jamiga_sound_Synth_create(JNIEnv *env, jclass clazz, jint, jint);
JNIEXPORT void JNICALL Java_de_jamiga_sound_Synth_free(JNIEnv *env, jclass clazz, jint);
JNIEXPORT jint JNICALL Java_de_jamiga_sound_Synth_rate(JNIEnv *env, jclass clazz, jint);
JNIEXPORT jint JNICALL Java_de_jamiga_sound_Synth_voices(JNIEnv *env, jclass clazz, jint);
JNIEXPORT jint JNICALL Java_de_jamiga_sound_Synth_line(JNIEnv *env, jclass clazz, jint, jint);
JNIEXPORT void JNICALL Java_de_jamiga_sound_Synth_message(JNIEnv *env, jclass clazz, jint, jint);
JNIEXPORT jint JNICALL Java_de_jamiga_sound_Synth_render(JNIEnv *env, jclass clazz, jint, jint, jintArray, jint, jint);
JNIEXPORT jint JNICALL Java_de_jamiga_sound_Synth_active(JNIEnv *env, jclass clazz, jint);
JNIEXPORT jint JNICALL Java_de_jamiga_sound_Synth_prepare(JNIEnv *env, jclass clazz, jint, jint, jint, jint);
JNIEXPORT jint JNICALL Java_de_jamiga_sound_Synth_get(JNIEnv *env, jclass clazz, jint, jint, jint);
JNIEXPORT jint JNICALL Java_de_jamiga_sound_Synth_status(JNIEnv *env, jclass clazz, jint, jintArray);
JNIEXPORT void JNICALL Java_de_jamiga_sound_Synth_urgent(JNIEnv *env, jclass clazz, jboolean);

#endif /* JAMIGA_DE_JAMIGA_SOUND_SYNTH_H */
