/*
 * File:    jamiga/jammsg/org_jamiga_msg_MessagePort.h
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
 * methods of the class org_jamiga_msg_MessagePort
 */

#ifndef ORG_JAMIGA_MSG_MESSAGEPORT_H
#define ORG_JAMIGA_MSG_MESSAGEPORT_H

#include "jni.h"

void ThrowException(JNIEnv *env, char *exc, char *msg);

JNIEXPORT jobject JNICALL Java_org_jamiga_msg_MessagePort_findPort(JNIEnv *env, jclass clazz, jstring name);
JNIEXPORT jint JNICALL Java_org_jamiga_msg_MessagePort_openPort(JNIEnv *env, jclass clazz, jstring name);
JNIEXPORT void JNICALL Java_org_jamiga_msg_MessagePort_nativeWaitPort(JNIEnv *env, jclass clazz, jint portPtr);
JNIEXPORT void JNICALL Java_org_jamiga_msg_MessagePort_nativePutMsg(JNIEnv *env, jclass clazz, jint portPtr, jobject message);
JNIEXPORT jobject JNICALL Java_org_jamiga_msg_MessagePort_nativeGetMsg(JNIEnv *env, jclass clazz, jint portPtr, jint expectedLength);
JNIEXPORT void JNICALL Java_org_jamiga_msg_MessagePort_nativeWaitIntuiMsg(JNIEnv *env, jclass clazz, jint portPtr, jintArray data);
JNIEXPORT void JNICALL Java_org_jamiga_msg_MessagePort_nativeClose(JNIEnv *env, jclass clazz, jint portPtr);

#endif /* ORG_JAMIGA_MSG_MESSAGEPORT_H */


