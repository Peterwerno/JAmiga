/*
 * File:    java-lang/java_lang_Double.c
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
 * Implements the native methods of java.lang.Double
 */

//#include <stdlib.h>

#include "config.h"
#include "natives.h"
#include "java_lang_Double.h"
#include "jdouble.h"

#include <proto/dos.h>
#include <proto/exec.h>

/* used by the debug Printf() calls; defined in the library's main file */
extern struct DosLibrary *DOSBase;

static jmethodID isNaNID;
static jdouble NEGATIVE_INFINITY;
static jdouble POSITIVE_INFINITY;

/**
 * This method implements the "initIDs" method of the java.lang.Double class
 *
 * Class:     java_lang_Double
 * Method:    initIDs
 * Signature: ()V
 */
void JAmiga_java_lang_Double_initIDs(JNIEnv *env, struct MethodFrame *frame) {
	jclass clazz = (*env)->FindClass(env, "java/lang/Double");
	jfieldID negInfID;
	jfieldID posInfID;
	
	if(!clazz) {
JA_DEBUGTRACE("java.lang.Double.exception.1\n");
		clazz = (*env)->FindClass(env, "java/lang/NullPointerException");
		if(!clazz) return;
		(*env)->ThrowNew(env, clazz, "cannot find java.lang.Double");
		return;
	}

	isNaNID = (*env)->GetStaticMethodID(env, clazz, "isNaN", "(D)Z");
	if (isNaNID == NULL) {
		return;
	}
	negInfID = (*env)->GetStaticFieldID(env, clazz, "NEGATIVE_INFINITY", "D");
	if (negInfID == NULL) {
		return;
	}
	posInfID = (*env)->GetStaticFieldID(env, clazz, "POSITIVE_INFINITY", "D");
	if (posInfID == NULL) {
		return;
	}
	POSITIVE_INFINITY = (*env)->GetStaticDoubleField(env, clazz, posInfID);
	NEGATIVE_INFINITY = (*env)->GetStaticDoubleField(env, clazz, negInfID);
} 

/**
 * Native wrappers for JAmiga
 */
void JAmiga_java_lang_Double_toString(JNIEnv *env, struct MethodFrame *frame) {
	union { jdouble d; unsigned int w[2]; } v;	/* big-endian: w[0] = high word */
	char buffer[40];

	v.d = ((jdouble *)&frame->locals[0])[0];
	jd_tostring(v.w[0], v.w[1], frame->locals[2] != 0, buffer);
	frame->stack[frame->stackPointer++] = (unsigned long)(*env)->NewStringUTF(env, buffer);
}

/**
 * This method parses a string and returns a double value
 */
void JAmiga_java_lang_Double_parseDouble(JNIEnv *env, struct MethodFrame *frame) {
	union { jdouble d; unsigned int w[2]; } v;
	jstring str = (jstring)frame->locals[0];
	const char *ascii;
	jclass clazz;
	int bad;

	if(!str) {
		clazz = (*env)->FindClass(env, "java/lang/NullPointerException");
		if(clazz) (*env)->ThrowNew(env, clazz, NULL);
		return;
	}
	ascii = (*env)->GetStringUTFChars(env, str, NULL);
	if(!ascii) return;
	bad = jd_parse(ascii, &v.w[0], &v.w[1]);
	if(bad) {
		/* message as in the JDK: For input string: "..." */
		char msg[80];
		int i = 0, j = 0;
		const char *pre = "For input string: \"";
		while(pre[j]) msg[i++] = pre[j++];
		for(j = 0; ascii[j] && i < 76; j++) msg[i++] = ascii[j];
		msg[i++] = '"'; msg[i] = 0;
		(*env)->ReleaseStringUTFChars(env, str, ascii);
		clazz = (*env)->FindClass(env, "java/lang/NumberFormatException");
		if(clazz) (*env)->ThrowNew(env, clazz, msg);
		return;
	}
	(*env)->ReleaseStringUTFChars(env, str, ascii);

	((jdouble *)&frame->stack[frame->stackPointer])[0] = v.d;
	frame->stackPointer += 2;
}




