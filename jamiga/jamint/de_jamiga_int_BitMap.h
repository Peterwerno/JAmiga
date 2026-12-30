/*
 * File:    jamiga/jamint/de_jamiga_int_BitMap.h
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
 * This file contains definitions for the native methods of the class
 * de.jamiga.intuition.BitMap
 */

#ifndef DE_JAMIGA_INTUITION_BITMAP_H
#define DE_JAMIGA_INTUITION_BITMAP_H

#include <graphics/view.h>
#include <intuition/screens.h>
#include "jni.h"

/* The library is loaded; the last program has closed it */
void JamintInitBitMaps(void);
void JamintFreeBitMaps(void);

/* Draws a part of a picture: box: x1, y1, x2, y2 in the picture (the second
 * corner exclusive), x, y, width, height in the RastPort; only what is
 * inside of the corners clip (inclusive) */
void JamintDrawPicture(APTR picture, struct RastPort *rp, const LONG *box, const LONG *clip);

/* The colours of a screen (0xFFRRGGBB) by pen, up to 256; returns its depth */
int JamintScreenColours(struct Screen *scr, jint *colours);

/* Screens with more than 256 colours (truecolour.c) */
void JamintInitTrueColour(void);
void JamintFreeTrueColour(void);

/* Whether there is a library that can read and write such pixels */
BOOL JamintHasTrueColour(void);

/* Reads or writes w * h times 0xAARRGGBB. What was read has any alpha, and
 * what is written must have 255. All must lie inside of the RastPort. */
BOOL JamintReadPixels(struct RastPort *rp, int x, int y, int w, int h, ULONG *out);
void JamintWritePixels(struct RastPort *rp, int x, int y, int w, int h, ULONG *pixels, ULONG rowBytes);

/* The same for a bitmap without a layer */
BOOL JamintReadTrueColour(struct BitMap *bitMap, int x, int y, int w, int h, jint *out);

/* The pen for a colour (0-255 each) on the screen of a ViewPort */
int JamintFindPen(struct ViewPort *vp, int r, int g, int b);

JNIEXPORT jint JNICALL Java_de_jamiga_intuition_BitMap_nativeCreate(JNIEnv *env, jclass clazz, jint width, jint height);
JNIEXPORT jint JNICALL Java_de_jamiga_intuition_BitMap_nativeCreateOffscreen(JNIEnv *env, jclass clazz, jint width, jint height, jboolean masked);
JNIEXPORT void JNICALL Java_de_jamiga_intuition_BitMap_nativeFree(JNIEnv *env, jclass clazz, jint ptr);
JNIEXPORT jint JNICALL Java_de_jamiga_intuition_BitMap_nativeRastPort(JNIEnv *env, jclass clazz, jint ptr, jboolean mask);
JNIEXPORT jboolean JNICALL Java_de_jamiga_intuition_BitMap_nativeSize(JNIEnv *env, jclass clazz, jbyteArray data, jint length, jintArray size);
JNIEXPORT jint JNICALL Java_de_jamiga_intuition_BitMap_nativeDecode(JNIEnv *env, jclass clazz, jint ptr, jbyteArray data, jint length, jboolean smooth, jintArray pixels);
JNIEXPORT jboolean JNICALL Java_de_jamiga_intuition_BitMap_nativeDecodePixels(JNIEnv *env, jclass clazz, jbyteArray data, jint length, jintArray pixels, jint width, jint height);
JNIEXPORT jint JNICALL Java_de_jamiga_intuition_BitMap_nativeDecodeBytes(JNIEnv *env, jclass clazz, jbyteArray data, jint length, jbyteArray out, jintArray box);
JNIEXPORT jint JNICALL Java_de_jamiga_intuition_BitMap_nativeAvailable(JNIEnv *env, jclass clazz);
JNIEXPORT jint JNICALL Java_de_jamiga_intuition_BitMap_nativeFrames(JNIEnv *env, jclass clazz, jbyteArray data, jint length, jintArray info);
JNIEXPORT jint JNICALL Java_de_jamiga_intuition_BitMap_nativeNextFrame(JNIEnv *env, jclass clazz, jbyteArray data, jint length, jintArray state, jintArray canvas, jintArray saved, jint width, jint height);
JNIEXPORT jboolean JNICALL Java_de_jamiga_intuition_BitMap_nativeCopy(JNIEnv *env, jclass clazz, jint ptr, jint from);
JNIEXPORT jboolean JNICALL Java_de_jamiga_intuition_BitMap_nativeStart(JNIEnv *env, jclass clazz, jint ptr, jint width, jint height, jboolean smooth);
JNIEXPORT void JNICALL Java_de_jamiga_intuition_BitMap_nativeFinish(JNIEnv *env, jclass clazz, jint ptr);
JNIEXPORT void JNICALL Java_de_jamiga_intuition_BitMap_nativePixels(JNIEnv *env, jclass clazz, jint ptr, jint x, jint y, jint w, jint h, jintArray colours, jbyteArray indices, jintArray palette, jint offset, jint scan);
JNIEXPORT void JNICALL Java_de_jamiga_intuition_BitMap_nativeDraw(JNIEnv *env, jclass clazz, jint ptr, jint rastPort, jint sx, jint sy, jint dx, jint dy, jint w, jint h, jint mode);
JNIEXPORT void JNICALL Java_de_jamiga_intuition_BitMap_nativeDrawScaled(JNIEnv *env, jclass clazz, jint ptr, jint rastPort, jintArray box, jint mode);
JNIEXPORT jboolean JNICALL Java_de_jamiga_intuition_BitMap_nativeGetPixels(JNIEnv *env, jclass clazz, jint ptr, jintArray pixels);
JNIEXPORT jboolean JNICALL Java_de_jamiga_intuition_BitMap_nativeTrueColour(JNIEnv *env, jclass clazz);
JNIEXPORT jint JNICALL Java_de_jamiga_intuition_BitMap_nativeScreenColours(JNIEnv *env, jclass clazz, jintArray colours);

#endif /* DE_JAMIGA_INTUITION_BITMAP_H */
