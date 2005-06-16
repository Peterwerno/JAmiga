/*
 * File:    gui/jamint/org_jamiga_int_Window.h
 * Project: JAmiga
 *
 * Copyright (C) 2003-2004 Peter Werno
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program; if not, write to the Free Software
 * Foundation, Inc., 59 Temple Place, Suite 330, Boston, MA  02111-1307  USA
 *
 * Peter Werno
 * Alpenroderstr. 26
 * 65936 Frankfurt
 * Germany
 *
 * info -at- jamiga -dot- org
 */

/*
 * This file contains definitions and structures for the native
 * methods of the class org_jamiga_int_Window
 */

#ifndef ORG_JAMIGA_INTUITION_WINDOW_H
#define ORG_JAMIGA_INTUITION_WINDOW_H

#include "jni.h"

JNIEXPORT jint JNICALL Java_org_jamiga_intuition_Window_openWindow(JNIEnv *env, jobject obj);
JNIEXPORT void JNICALL Java_org_jamiga_intuition_Window_closeWindow(JNIEnv *env, jobject obj, jint windowPtr);
JNIEXPORT jobject JNICALL Java_org_jamiga_intuition_Window_getMessagePort(JNIEnv *env, jobject obj, jint windowPtr);
JNIEXPORT void JNICALL Java_org_jamiga_intuition_Window_nativeSetMessagePort(JNIEnv *env, jobject obj, jint windowPtr, jobject port);
JNIEXPORT jobject JNICALL Java_org_jamiga_intuition_Window_nativeGetRastPort(JNIEnv *env, jobject obj, jint windowPtr);
JNIEXPORT jobject JNICALL Java_org_jamiga_intuition_Window_nativeGetViewPort(JNIEnv *env, jobject obj, jint windowPtr);
JNIEXPORT void JNICALL Java_org_jamiga_intuition_Window_nativeSetEvents(JNIEnv *env, jobject obj, jint windowPtr, jint events);
JNIEXPORT void JNICALL Java_org_jamiga_intuition_Window_nativeUpdateCoordinates(JNIEnv *env, jobject obj, jint windowPtr);
JNIEXPORT void JNICALL Java_org_jamiga_intuition_Window_nativeBeginRefresh(JNIEnv *env, jobject obj, jint windowPtr);
JNIEXPORT void JNICALL Java_org_jamiga_intuition_Window_nativeEndRefresh(JNIEnv *env, jobject obj, jint windowPtr);
JNIEXPORT void JNICALL Java_org_jamiga_intuition_Window_nativeToFront(JNIEnv *env, jobject obj, jint windowPtr);
JNIEXPORT void JNICALL Java_org_jamiga_intuition_Window_nativeToBack(JNIEnv *env, jobject obj, jint windowPtr);
JNIEXPORT void JNICALL Java_org_jamiga_intuition_Window_nativeSetWindowSize(JNIEnv *env, jobject obj, jint windowPtr, jint x, jint y, jint width, jint height);
JNIEXPORT void JNICALL Java_org_jamiga_intuition_Window_nativeAddGadget(JNIEnv *env, jobject obj, jint windowPtr, jint gadgetPtr);
JNIEXPORT void JNICALL Java_org_jamiga_intuition_Window_nativeRemoveGadget(JNIEnv *env, jobject obj, jint windowPtr, jint gadgetPtr);
JNIEXPORT void JNICALL Java_org_jamiga_intuition_Window_nativeSetWindowLimits(JNIEnv *env, jobject obj, jint windowPtr, jint minWidth, jint minHeight, jint maxWidth, jint maxHeight);
JNIEXPORT jint JNICALL Java_org_jamiga_intuition_Window_nativeSetTitle(JNIEnv *env, jobject obj, jint windowPtr, jint titlePtr, jstring title);

#endif /* ORG_JAMIGA_INTUITION_WINDOW_H */


