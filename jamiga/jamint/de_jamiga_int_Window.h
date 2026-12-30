/*
 * File:    gui/jamint/de_jamiga_int_Window.h
 * Project: JAmiga
 *
 * Copyright (C) 2003-2004 Peter Werno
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
 * This file contains definitions and structures for the native
 * methods of the class de_jamiga_int_Window
 */

#ifndef DE_JAMIGA_INTUITION_WINDOW_H
#define DE_JAMIGA_INTUITION_WINDOW_H

#include "jni.h"

JNIEXPORT jint JNICALL Java_de_jamiga_intuition_Window_openWindow(JNIEnv *env, jobject obj);
JNIEXPORT void JNICALL Java_de_jamiga_intuition_Window_closeWindow(JNIEnv *env, jobject obj, jint windowPtr);
JNIEXPORT jobject JNICALL Java_de_jamiga_intuition_Window_getMessagePort(JNIEnv *env, jobject obj, jint windowPtr);
JNIEXPORT void JNICALL Java_de_jamiga_intuition_Window_nativeSetMessagePort(JNIEnv *env, jobject obj, jint windowPtr, jobject port);
JNIEXPORT jobject JNICALL Java_de_jamiga_intuition_Window_nativeGetRastPort(JNIEnv *env, jobject obj, jint windowPtr);
JNIEXPORT jobject JNICALL Java_de_jamiga_intuition_Window_nativeGetViewPort(JNIEnv *env, jobject obj, jint windowPtr);
JNIEXPORT void JNICALL Java_de_jamiga_intuition_Window_nativeSetEvents(JNIEnv *env, jobject obj, jint windowPtr, jint events);
JNIEXPORT void JNICALL Java_de_jamiga_intuition_Window_nativeUpdateCoordinates(JNIEnv *env, jobject obj, jint windowPtr);
JNIEXPORT void JNICALL Java_de_jamiga_intuition_Window_nativeBeginRefresh(JNIEnv *env, jobject obj, jint windowPtr);
JNIEXPORT void JNICALL Java_de_jamiga_intuition_Window_nativeEndRefresh(JNIEnv *env, jobject obj, jint windowPtr);
JNIEXPORT void JNICALL Java_de_jamiga_intuition_Window_nativeToFront(JNIEnv *env, jobject obj, jint windowPtr);
JNIEXPORT void JNICALL Java_de_jamiga_intuition_Window_nativeToBack(JNIEnv *env, jobject obj, jint windowPtr);
JNIEXPORT void JNICALL Java_de_jamiga_intuition_Window_nativeSetWindowSize(JNIEnv *env, jobject obj, jint windowPtr, jint x, jint y, jint width, jint height);
JNIEXPORT void JNICALL Java_de_jamiga_intuition_Window_nativeAddGadget(JNIEnv *env, jobject obj, jint windowPtr, jint gadgetPtr);
JNIEXPORT void JNICALL Java_de_jamiga_intuition_Window_nativeRemoveGadget(JNIEnv *env, jobject obj, jint windowPtr, jint gadgetPtr);
JNIEXPORT void JNICALL Java_de_jamiga_intuition_Window_nativeSetWindowLimits(JNIEnv *env, jobject obj, jint windowPtr, jint minWidth, jint minHeight, jint maxWidth, jint maxHeight);
JNIEXPORT jint JNICALL Java_de_jamiga_intuition_Window_nativeSetTitle(JNIEnv *env, jobject obj, jint windowPtr, jint titlePtr, jstring title);
JNIEXPORT void JNICALL Java_de_jamiga_intuition_Window_nativeActivate(JNIEnv *env, jobject obj, jint windowPtr);
JNIEXPORT void JNICALL Java_de_jamiga_intuition_Window_nativeSharePort(JNIEnv *env, jobject obj, jint windowPtr, jint otherPtr, jint events);
JNIEXPORT void JNICALL Java_de_jamiga_intuition_Window_nativeUnsharePort(JNIEnv *env, jobject obj, jint windowPtr);
JNIEXPORT void JNICALL Java_de_jamiga_intuition_Window_nativeTrapRightButton(JNIEnv *env, jobject obj, jint windowPtr, jboolean trap);
JNIEXPORT jint JNICALL Java_de_jamiga_intuition_Window_nativeCreatePointer(JNIEnv *env, jclass clazz, jintArray rows);
JNIEXPORT void JNICALL Java_de_jamiga_intuition_Window_nativeSetPointer(JNIEnv *env, jobject obj, jint windowPtr, jint pointer, jint height, jint x, jint y);
JNIEXPORT jint JNICALL Java_de_jamiga_intuition_Window_nativeWindowAt(JNIEnv *env, jobject obj, jint windowPtr, jint x, jint y);
JNIEXPORT jint JNICALL Java_de_jamiga_intuition_Window_nativeAcceptIcons(JNIEnv *env, jobject obj, jint windowPtr);
JNIEXPORT void JNICALL Java_de_jamiga_intuition_Window_nativeRefuseIcons(JNIEnv *env, jobject obj, jint ptr);
JNIEXPORT jobjectArray JNICALL Java_de_jamiga_intuition_Window_nativeGetIcons(JNIEnv *env, jobject obj, jint ptr, jintArray place);

/* Called when the library is closed last */
void JamintFreePointers(void);

#endif /* DE_JAMIGA_INTUITION_WINDOW_H */


