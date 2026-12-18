/*
 * File:    gui/jamint/org_jamiga_int_Gadget.h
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
 * Peter Werno
 * Alpenroderstr. 26
 * 65936 Frankfurt
 * Germany
 *
 * info -at- jamiga -dot- org
 */

/*
 * This file contains definitions and structures for the native
 * methods of the class org_jamiga_int_Gadget
 */

#ifndef ORG_JAMIGA_INTUITION_GADGET_H
#define ORG_JAMIGA_INTUITION_GADGET_H

#include "jni.h"

JNIEXPORT jint JNICALL Java_org_jamiga_intuition_Gadget_nativeCreateGadget(JNIEnv *env, jobject obj, jint prevGadPtr, jint screenPtr);
JNIEXPORT void JNICALL Java_org_jamiga_intuition_Gadget_nativeDeleteGadget(JNIEnv *env, jobject obj, jint gadgetPtr);
JNIEXPORT void JNICALL Java_org_jamiga_intuition_Gadget_nativeDisable(JNIEnv *env, jobject obj, jint gadgetPtr, jint windowPtr);
JNIEXPORT void JNICALL Java_org_jamiga_intuition_Gadget_nativeEnable(JNIEnv *env, jobject obj, jint gadgetPtr, jint windowPtr);

#endif /* ORG_JAMIGA_INTUITION_GADGET_H */



