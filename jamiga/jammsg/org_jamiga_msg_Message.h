/*
 * File:    gui/jamint/org_jamiga_msg_Message.h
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

#ifndef ORG_JAMIGA_MSG_MESSAGE_H
#define ORG_JAMIGA_MSG_MESSAGE_H

#include "jni.h"

JNIEXPORT jint JNICALL Java_org_jamiga_msg_Message_nativeCreateMessage(JNIEnv *env, jclass clazz, jbyteArray content, jobject replyPort);
JNIEXPORT void JNICALL Java_org_jamiga_msg_Message_nativeReply(JNIEnv *env, jclass clazz, jint messagePtr);
JNIEXPORT void JNICALL Java_org_jamiga_msg_Message_nativeDeallicateMessage(JNIEnv *env, jclass clazz, jint messagePtr);

#endif /* ORG_JAMIGA_INTUITION_SCREEN_H */


