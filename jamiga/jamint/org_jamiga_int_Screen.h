/*
 * File:    gui/jamint/org_jamiga_int_Screen.h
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
 * methods of the class org_jamiga_int_Screen
 */

#ifndef ORG_JAMIGA_INTUITION_SCREEN_H
#define ORG_JAMIGA_INTUITION_SCREEN_H

#include "jni.h"

JNIEXPORT void JNICALL Java_org_jamiga_intuition_Screen_obtainWorkbenchScreen(JNIEnv *env, jobject obj);
JNIEXPORT jint JNICALL Java_org_jamiga_intuition_Screen_openScreen(JNIEnv *env, jobject obj);
JNIEXPORT void JNICALL Java_org_jamiga_intuition_Screen_closeScreen(JNIEnv *env, jobject obj, jint screenPtr);
JNIEXPORT jobject JNICALL Java_org_jamiga_intuition_Screen_nativeGetRastPort(JNIEnv *env, jobject obj, jint screenPtr);
JNIEXPORT jobject JNICALL Java_org_jamiga_intuition_Screen_nativeGetViewPort(JNIEnv *env, jobject obj, jint screenPtr);
JNIEXPORT void JNICALL Java_org_jamiga_intuition_Screen_nativeDisplayBeep(JNIEnv *env, jobject obj, jint screenPtr);
JNIEXPORT jint JNICALL Java_org_jamiga_intuition_Screen_nativeGetVisualInfo(JNIEnv *env, jobject obj, jint screenPtr);
JNIEXPORT void JNICALL Java_org_jamiga_intuition_Screen_nativeFreeVisualInfo(JNIEnv *env, jobject obj, jint vi);
JNIEXPORT void JNICALL Java_org_jamiga_intuition_Screen_nativeGetDrawPens(JNIEnv *env, jobject obj, jint screenPtr, jintArray pens);
JNIEXPORT void JNICALL Java_org_jamiga_intuition_Screen_nativeGetBorders(JNIEnv *env, jobject obj, jint screenPtr, jintArray sizes);

#endif /* ORG_JAMIGA_INTUITION_SCREEN_H */


