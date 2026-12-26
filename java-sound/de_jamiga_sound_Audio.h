/*
 * File:    java-sound/de_jamiga_sound_Audio.h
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
 * The native methods of de.jamiga.sound.Audio
 */

#ifndef JAMIGA_DE_JAMIGA_SOUND_AUDIO_H
#define JAMIGA_DE_JAMIGA_SOUND_AUDIO_H

#include <exec/types.h>
#include "jni.h"

struct SoundRequest;

/* For de_jamiga_sound_Synth.c, too: a request of a thread, and what tells one VM from another */
LONG Call(JNIEnv *env, struct SoundRequest *request, LONG command, LONG number);
APTR Owner(JavaVM *vm);

JNIEXPORT void JNICALL Java_de_jamiga_sound_Audio_unload(JavaVM *, void *);
JNIEXPORT jint JNICALL Java_de_jamiga_sound_Audio_open(JNIEnv *env, jclass clazz, jint, jint, jint, jint, jint);
JNIEXPORT jint JNICALL Java_de_jamiga_sound_Audio_append(JNIEnv *env, jclass clazz, jint, jbyteArray, jint, jint);
JNIEXPORT jint JNICALL Java_de_jamiga_sound_Audio_ready(JNIEnv *env, jclass clazz, jint);
JNIEXPORT jint JNICALL Java_de_jamiga_sound_Audio_start(JNIEnv *env, jclass clazz, jint);
JNIEXPORT jint JNICALL Java_de_jamiga_sound_Audio_stop(JNIEnv *env, jclass clazz, jint);
JNIEXPORT jint JNICALL Java_de_jamiga_sound_Audio_flush(JNIEnv *env, jclass clazz, jint);
JNIEXPORT jint JNICALL Java_de_jamiga_sound_Audio_drain(JNIEnv *env, jclass clazz, jint);
JNIEXPORT jint JNICALL Java_de_jamiga_sound_Audio_write(JNIEnv *env, jclass clazz, jint, jbyteArray, jint, jint);
JNIEXPORT jint JNICALL Java_de_jamiga_sound_Audio_space(JNIEnv *env, jclass clazz, jint);
JNIEXPORT jint JNICALL Java_de_jamiga_sound_Audio_position(JNIEnv *env, jclass clazz, jint);
JNIEXPORT jint JNICALL Java_de_jamiga_sound_Audio_setPosition(JNIEnv *env, jclass clazz, jint, jint);
JNIEXPORT jint JNICALL Java_de_jamiga_sound_Audio_loop(JNIEnv *env, jclass clazz, jint, jint, jint, jint);
JNIEXPORT jint JNICALL Java_de_jamiga_sound_Audio_volume(JNIEnv *env, jclass clazz, jint, jint, jint);
JNIEXPORT jint JNICALL Java_de_jamiga_sound_Audio_state(JNIEnv *env, jclass clazz, jint);
JNIEXPORT jint JNICALL Java_de_jamiga_sound_Audio_watch(JNIEnv *env, jclass clazz, jint);
JNIEXPORT jint JNICALL Java_de_jamiga_sound_Audio_nextEnd(JNIEnv *env, jclass clazz);
JNIEXPORT jint JNICALL Java_de_jamiga_sound_Audio_halt(JNIEnv *env, jclass clazz, jint);
JNIEXPORT jint JNICALL Java_de_jamiga_sound_Audio_free(JNIEnv *env, jclass clazz, jint);
JNIEXPORT jint JNICALL Java_de_jamiga_sound_Audio_detach(JNIEnv *env, jclass clazz, jint);

#endif /* JAMIGA_DE_JAMIGA_SOUND_AUDIO_H */
