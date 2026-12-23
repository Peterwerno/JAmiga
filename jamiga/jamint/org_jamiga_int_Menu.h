/*
 * File:    gui/jamint/org_jamiga_int_Menu.h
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
 * methods of the class org_jamiga_int_Menu
 */

#ifndef ORG_JAMIGA_INTUITION_MENU_H
#define ORG_JAMIGA_INTUITION_MENU_H

#include "jni.h"

JNIEXPORT jint JNICALL Java_org_jamiga_intuition_Menu_nativeShowMenu(JNIEnv *env, jobject obj, jint windowPtr, jint vi);
JNIEXPORT void JNICALL Java_org_jamiga_intuition_Menu_nativeRemoveMenu(JNIEnv *env, jobject obj, jint menuPtr, jint windowPtr);
JNIEXPORT void JNICALL Java_org_jamiga_intuition_Menu_nativeSetItem(JNIEnv *env, jclass clazz, jint menuPtr, jint windowPtr, jint number, jboolean enabled, jboolean checked);
JNIEXPORT jint JNICALL Java_org_jamiga_intuition_Menu_nativeNextSelect(JNIEnv *env, jclass clazz, jint menuPtr, jint number);


#endif /* ORG_JAMIGA_INTUITION_MENU_H */


