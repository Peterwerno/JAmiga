/*
 * File:    gui/jamint/org_jamiga_int_File.h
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
 * methods of the class org_jamiga_int_File
 */

#ifndef ORG_JAMIGA_INTUITION_FILE_H
#define ORG_JAMIGA_INTUITION_FILE_H

#include "jni.h"

JNIEXPORT jobjectArray JNICALL Java_org_jamiga_intuition_Font_nativeGetAvailableFonts(JNIEnv *env, jclass clazz, jint flags);
JNIEXPORT jint JNICALL Java_org_jamiga_intuition_Font_nativeOpenFont(JNIEnv *env, jclass clazz, jstring name, jint height, jint style, jint flags);
JNIEXPORT jint JNICALL Java_org_jamiga_intuition_Font_nativeOpenDiskFont(JNIEnv *env, jclass clazz, jstring name, jint height, jint style, jint flags);
JNIEXPORT void JNICALL Java_org_jamiga_intuition_Font_nativeCloseFont(JNIEnv *env, jclass clazz, jint textFontPtr);
JNIEXPORT void JNICALL Java_org_jamiga_intuition_Font_nativeMetrics(JNIEnv *env, jclass clazz, jint textFontPtr, jintArray sizes);
JNIEXPORT jint JNICALL Java_org_jamiga_intuition_Font_nativeGetStyle(JNIEnv *env, jclass clazz, jint textFontPtr);

#endif /* ORG_JAMIGA_INTUITION_FILE_H */



