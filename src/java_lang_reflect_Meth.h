/*
 * File:    src/java_lang_reflect_Meth.h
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
 * structures and definitions for native method implementation of
 * class java.lang.reflect.Method
 */

#ifndef JAMIGA_JAVA_LANG_REFLECT_METHOD_H
#define JAMIGA_JAVA_LANG_REFLECT_METHOD_H

#include "config.h"
#include "natives.h"
#include "class.h"

void JAmiga_java_lang_reflect_Method_getModifiers(JNIEnv *env, struct MethodFrame *frame);
void JAmiga_java_lang_reflect_Method_getReturnType(JNIEnv *env, struct MethodFrame *frame);
void JAmiga_java_lang_reflect_Method_getParameterTypes(JNIEnv *env, struct MethodFrame *frame);
void JAmiga_java_lang_reflect_Method_getExceptionTypes(JNIEnv *env, struct MethodFrame *frame);
void JAmiga_java_lang_reflect_Method_invokeNative(JNIEnv *env, struct MethodFrame *frame);
jobjectArray GetExceptionTypes(JNIEnv *env, struct ClassInfo *clInfo, struct MethodInfo *method);

#endif /* JAMIGA_JAVA_LANG_REFLECT_METHOD_H */






