/*
 * File:    src/java_lang_VMClassLoader.h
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
 * Structres and definitions for the native implementation of
 * methods in class java.lang.VMClassLoader
 */

#ifndef JAMIGA_JAVA_LANG_VMCLASSLOADER_H
#define JAMIGA_JAVA_LANG_VMCLASSLOADER_H

#include "config.h"
#include "natives.h"

void JAmiga_java_lang_VMClassLoader_defineClass(JNIEnv *env, struct MethodFrame *frame);
void JAmiga_java_lang_VMClassLoader_resolveClass(JNIEnv *env, struct MethodFrame *frame);
void JAmiga_java_lang_VMClassLoader_getPrimitiveClass(JNIEnv *env, struct MethodFrame *frame);

#endif /* JAMIGA_JAVA_LANG_VMCLASSLOADER_H */






