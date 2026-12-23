/*
 * File:    gui/jamint/org_jamiga_int_RastPort.h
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
 * methods of the class org_jamiga_int_RastPort
 */

#ifndef ORG_JAMIGA_INTUITION_RASTPORT_H
#define ORG_JAMIGA_INTUITION_RASTPORT_H

#include "jni.h"

// Colors
JNIEXPORT void JNICALL Java_org_jamiga_intuition_RastPort_nativeSetColor(JNIEnv *env, jclass clazz, jint rastPortPtr, jint penNumber);

// General drawing
JNIEXPORT void JNICALL Java_org_jamiga_intuition_RastPort_nativeMove(JNIEnv *env, jclass clazz, jint rastPortPtr, jint x, jint y);
JNIEXPORT void JNICALL Java_org_jamiga_intuition_RastPort_nativeDraw(JNIEnv *env, jclass clazz, jint rastPortPtr, jint x, jint y);
JNIEXPORT void JNICALL Java_org_jamiga_intuition_RastPort_nativePolyDraw(JNIEnv *env, jclass clazz, jint rastPortPtr, jintArray xy, jint nPoints);
JNIEXPORT void JNICALL Java_org_jamiga_intuition_RastPort_nativeEraseRect(JNIEnv *env, jclass clazz, jint rastPortPtr, jint xmin, jint ymin, jint xmax, jint ymax);
JNIEXPORT void JNICALL Java_org_jamiga_intuition_RastPort_nativeFlood(JNIEnv *env, jclass clazz, jint rastPortPtr, jint mode, jint x, jint y);
JNIEXPORT void JNICALL Java_org_jamiga_intuition_RastPort_nativeRectFill(JNIEnv *env, jclass clazz, jint rastPortPtr, jint xmin, jint ymin, jint xmax, jint ymax);
JNIEXPORT void JNICALL Java_org_jamiga_intuition_RastPort_nativeDrawEllipse(JNIEnv *env, jclass clazz, jint rastPortPtr, jint cx, jint cy, jint radx, jint rady);

// Text output
JNIEXPORT void JNICALL Java_org_jamiga_intuition_RastPort_nativeDrawString(JNIEnv *env, jclass clazz, jint rastPortPtr, jstring text, jint x, jint y);
JNIEXPORT void JNICALL Java_org_jamiga_intuition_RastPort_nativeDrawStyled(JNIEnv *env, jclass clazz, jint rastPortPtr, jint textFontPtr, jint style, jstring text, jint x, jint y);
JNIEXPORT void JNICALL Java_org_jamiga_intuition_RastPort_nativeSetXor(JNIEnv *env, jclass clazz, jint rastPortPtr, jint planes);
JNIEXPORT void JNICALL Java_org_jamiga_intuition_RastPort_nativeSetFont(JNIEnv *env, jclass clazz, jint rastPortPtr, jint textFontPtr);
JNIEXPORT void JNICALL Java_org_jamiga_intuition_RastPort_nativeSetClip(JNIEnv *env, jclass clazz, jint rastPortPtr, jint xmin, jint ymin, jint xmax, jint ymax);
JNIEXPORT void JNICALL Java_org_jamiga_intuition_RastPort_nativeScroll(JNIEnv *env, jclass clazz, jint rastPortPtr, jint dx, jint dy, jint xmin, jint ymin, jint xmax, jint ymax);
JNIEXPORT void JNICALL Java_org_jamiga_intuition_RastPort_nativeCopy(JNIEnv *env, jclass clazz, jint rastPortPtr, jint x, jint y, jint w, jint h, jint toX, jint toY);
// in drawlist.c
JNIEXPORT void JNICALL Java_org_jamiga_intuition_RastPort_nativePaint(JNIEnv *env, jclass clazz, jint rastPortPtr, jintArray list, jint n, jobjectArray texts);

// Area functions
JNIEXPORT void JNICALL Java_org_jamiga_intuition_RastPort_nativeReleaseAreaBuffer(JNIEnv *env, jclass clazz, jint areaBuffer);
JNIEXPORT jint JNICALL Java_org_jamiga_intuition_RastPort_nativeAreaInit(JNIEnv *env, jclass clazz, int rastPortPtr, int size);
JNIEXPORT void JNICALL Java_org_jamiga_intuition_RastPort_nativeAreaMove(JNIEnv *env, jclass clazz, jint rastPortPtr, jint x, jint y);
JNIEXPORT void JNICALL Java_org_jamiga_intuition_RastPort_nativeAreaDraw(JNIEnv *env, jclass clazz, jint rastPortPtr, jint x, jint y);
JNIEXPORT void JNICALL Java_org_jamiga_intuition_RastPort_nativeAreaEllipse(JNIEnv *env, jclass clazz, jint rastPortPtr, jint x, jint y, jint radX, jint radY);
JNIEXPORT void JNICALL Java_org_jamiga_intuition_RastPort_nativeAreaEnd(JNIEnv *env, jclass clazz, jint rastPortPtr);

#endif /* ORG_JAMIGA_INTUITION_RASTPORT_H */


