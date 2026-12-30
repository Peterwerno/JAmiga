/*
 * File:    jamiga/jamint/de_jamiga_int_Input.h
 * Project: JAmiga
 *
 * Peter Werno <pwerno@gmx.de>, LGPL 2.1 or later
 */

#ifndef DE_JAMIGA_INTUITION_INPUT_H
#define DE_JAMIGA_INTUITION_INPUT_H

#include "jni.h"

JNIEXPORT jboolean JNICALL Java_de_jamiga_intuition_Input_nativeMove(JNIEnv *env, jclass clazz, jint x, jint y, jint qualifier);
JNIEXPORT jboolean JNICALL Java_de_jamiga_intuition_Input_nativeSend(JNIEnv *env, jclass clazz, jboolean key, jint code, jint qualifier);
JNIEXPORT jint JNICALL Java_de_jamiga_intuition_Input_nativeFindKey(JNIEnv *env, jclass clazz, jint c);
JNIEXPORT jboolean JNICALL Java_de_jamiga_intuition_Input_nativePending(JNIEnv *env, jclass clazz, jint window);
JNIEXPORT jboolean JNICALL Java_de_jamiga_intuition_Input_nativeReadScreen(JNIEnv *env, jclass clazz, jint x, jint y, jint w, jint h, jintArray pixels);

#endif /* DE_JAMIGA_INTUITION_INPUT_H */
