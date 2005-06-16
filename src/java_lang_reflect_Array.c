/*
 * File:    java-lang/java_lang_reflect_Array.c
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
 * This file implements native methods of the class
 * java.lang.reflect.Array
 */

#include "config.h"
#include "java_lang_reflect_Array.h"
#include "natives.h"

/**
 * This method creates an array of objects with the given element class
 * This is a "static" method!
 *
 * Class:     java_lang_reflect_Array
 * Method:    createObjectArray
 * Signature: (Ljava/lang/Class;I)Ljava/lang/Object;
 */
void JAmiga_java_lang_reflect_Array_createObjectArray(JNIEnv *env, struct MethodFrame *frame) {
	jclass arrayType = (jclass)frame->locals[0];
	jint arrayLength = (jint)frame->locals[1];

	frame->stack[frame->stackPointer++] = (int)(*env)->NewObjectArray(env,arrayLength,arrayType,NULL);
}
