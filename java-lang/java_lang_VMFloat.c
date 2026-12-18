/*
 * File:    java-lang/java_lang_VMFloat.c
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
 * This file implements the native methods of the class
 * java.lang.VMDouble
 */

#include <config.h>
#include "java_lang_VMFloat.h"

/**
 * Transfers a float value into an int (bitwise)
 *
 * Class:   java_lang_VMFloat
 * Method:  floatToIntBits
 * Type:    (F)I
 * STATICMETHOD
 *
 * @param env (JNIEnv *) the environment
 * @param frame (struct MethodFrame *)
 */
void JAmiga_java_lang_VMFloat_floatToIntBits(JNIEnv * env, struct MethodFrame *frame) {
    jvalue u;
    jint e, f;
    u.f = ((float *)&frame->locals[0])[0];
    e = u.i & 0x7f800000;
    f = u.i & 0x007fffff;

    if (e == 0x7f800000 && f != 0)
      u.i = 0x7fc00000;
    
    frame->stack[frame->stackPointer++] = u.i;
}

/**
 * Transfers the raw bits of a float value into an int
 *
 * Class:   java_lang_VMFloat
 * Method:  floatToRawIntBits
 * Type:    (F)I
 * STATICMETHOD
 *
 * @param env (JNIEnv *) the environment
 * @param frame (struct MethodFrame *)
 */
void JAmiga_java_lang_VMFloat_floatToRawIntBits(JNIEnv * env, struct MethodFrame *frame) {
    frame->stack[frame->stackPointer++] = frame->locals[0];
}

/**
 * Transfers an int bitwise into a float
 *
 * Class:   java_lang_VMFloat
 * Method:  intBitsToFloat
 * Type:    (I)F
 * STATICMETHOD
 *
 * @param env (JNIEnv *) the environment
 * @param frame (struct MethodFrame *)
 */
void JAmiga_java_lang_VMFloat_intBitsToFloat(JNIEnv * env, struct MethodFrame *frame) {
    frame->stack[frame->stackPointer++] = frame->locals[0];
}

