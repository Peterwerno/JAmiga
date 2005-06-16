/*
 * File:    gui/jamint/org_jamiga_int_Screen.h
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

#endif /* ORG_JAMIGA_INTUITION_SCREEN_H */


