/*
 * File:    src/java_lang_VMObject.h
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
 * Structures and definitions for the native methods of class
 * java.lang.VMObject
 */

#ifndef JAMIGA_JAVA_LANG_VMOBJECT_H
#define JAMIGA_JAVA_LANG_VMOBJECT_H

#include "config.h"
#include "natives.h"
#include "jnienv.h"

void JAmiga_java_lang_VMObject_clone(JNIEnv *env, struct MethodFrame *frame);
void JAmiga_java_lang_VMObject_notify(JNIEnv *env, struct MethodFrame *frame);
void JAmiga_java_lang_VMObject_notifyAll(JNIEnv *env, struct MethodFrame *frame);
void JAmiga_java_lang_VMObject_wait(JNIEnv *env, struct MethodFrame *frame);

#endif /* JAMIGA_JAVA_LANG_VMOBJECT_H */


