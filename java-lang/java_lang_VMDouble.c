/*
 * File:    java-lang/java_lang_VMDouble.c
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
 * This file implements the native methods of the class
 * java.lang.VMDouble
 */

#include <config.h>

#include "java_lang_Double.h"
#include "java_lang_VMDouble.h"

/**
 * Transfers a double value bitwise into a long int
 *
 * Class:   java_lang_VMDouble
 * Method:  doubleToLongBits
 * Type:    (D)J
 * STATICMETHOD
 *
 * @param env (JNIEnv *) the environment
 * @param frame (struct MethodFrame *)
, */
void JAmiga_java_lang_VMDouble_doubleToLongBits(JNIEnv * env, struct MethodFrame *frame) {
    jvalue val;
    jlong e, f;
    val.d = ((double *)&frame->locals[0])[0];
  
    e = val.j & 0x7ff0000000000000LL;
    f = val.j & 0x000fffffffffffffLL;
  
    if (e == 0x7ff0000000000000LL && f != 0L)
      val.j = 0x7ff8000000000000LL;

    // return result
    ((jlong *)&frame->stack[frame->stackPointer])[0] = val.j;
    frame->stackPointer += 2;
}

/**
 * Transfers a double to its RAW bits
 *
 * Class:   java_lang_VMDouble
 * Method:  doubleToRawLongBits
 * Type:    (D)J
 * STATICMETHOD
 *
 * @param env (JNIEnv *) the environment
 * @param frame (struct MethodFrame *)
 */
void JAmiga_java_lang_VMDouble_doubleToRawLongBits(JNIEnv * env, struct MethodFrame *frame) {
    ((jlong *)&frame->stack[frame->stackPointer])[0] = ((jlong *)&frame->locals[0])[0];
    frame->stackPointer += 2;
}

/**
 * Transfers a java long value bitwise into a double
 *
 * Class:   java_lang_VMDouble
 * Method:  longBitsToDouble
 * Type:    (J)D
 * STATICMETHOD
 *
 * @param env (JNIEnv *) the environment
 * @param frame (struct MethodFrame *)
 */
void JAmiga_java_lang_VMDouble_longBitsToDouble(JNIEnv * env, struct MethodFrame *frame) {
    ((jlong *)&frame->stack[frame->stackPointer])[0] = ((jlong *)&frame->locals[0])[0];
    frame->stackPointer += 2;
}

