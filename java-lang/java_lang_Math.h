/*
 * File:    java-lang/java_lang_Math.h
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
 * Method definitions for native methods in the java.lang.Math class
 */

#ifndef JAMIGA_JAVA_LANG_MATH_H
#define JAMIGA_JAVA_LANG_MATH_H

#include "config.h"
#include "natives.h"

void JAmiga_java_lang_Math_sin(JNIEnv *env, struct MethodFrame *frame);
void JAmiga_java_lang_Math_cos(JNIEnv *env, struct MethodFrame *frame);
void JAmiga_java_lang_Math_tan(JNIEnv *env, struct MethodFrame *frame);
void JAmiga_java_lang_Math_asin(JNIEnv *env, struct MethodFrame *frame);
void JAmiga_java_lang_Math_acos(JNIEnv *env, struct MethodFrame *frame);
void JAmiga_java_lang_Math_atan(JNIEnv *env, struct MethodFrame *frame);
void JAmiga_java_lang_Math_atan2(JNIEnv *env, struct MethodFrame *frame);
void JAmiga_java_lang_Math_exp(JNIEnv *env, struct MethodFrame *frame);
void JAmiga_java_lang_Math_log(JNIEnv *env, struct MethodFrame *frame);
void JAmiga_java_lang_Math_sqrt(JNIEnv *env, struct MethodFrame *frame);
void JAmiga_java_lang_Math_pow(JNIEnv *env, struct MethodFrame *frame);
void JAmiga_java_lang_Math_IEEEremainder(JNIEnv *env, struct MethodFrame *frame);
void JAmiga_java_lang_Math_ceil(JNIEnv *env, struct MethodFrame *frame);
void JAmiga_java_lang_Math_floor(JNIEnv *env, struct MethodFrame *frame);
void JAmiga_java_lang_Math_rint(JNIEnv *env, struct MethodFrame *frame); 

#endif /* JAMIGA_JAVA_LANG_MATH_H */


