/*
 * File:    src/java_lang_VMClassLoader.h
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
void JAmiga_de_jamiga_io_Resources_read(JNIEnv *env, struct MethodFrame *frame);

void JAmiga_java_lang_VMClassLoader_assertionOptions(JNIEnv *env, struct MethodFrame *frame);

/* The options for assertions, see main.c. NULL: none */
extern char *jamigaAssertions;

#endif /* JAMIGA_JAVA_LANG_VMCLASSLOADER_H */






