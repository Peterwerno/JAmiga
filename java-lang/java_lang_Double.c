/*
 * File:    java-lang/java_lang_Double.c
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
 * Implements the native methods of java.lang.Double
 */

//#include <stdlib.h>

#include "config.h"
#include "natives.h"
#include "java_lang_Double.h"

#include <proto/dos.h>
#include <proto/exec.h>

/* used by the debug Printf() calls; defined in the library's main file */
extern struct DOSBase *DOSBase;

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
Printf("java.lang.Double.exception.1\n");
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
	jclass clazz = (*env)->FindClass(env, "java/lang/Double");
	jdouble dbl;
	jboolean isFloat;
	jstring retVal;
	char buffer[128];
	int count=0;
	int i, neg=0;

	dbl = ((jdouble *)&frame->locals[0])[0];
	isFloat = (jboolean)frame->locals[2];
	buffer[0] = 0;

	isNaNID = (*env)->GetStaticMethodID(env, clazz, "isNaN", "(D)Z");

	if ((*env)->CallStaticBooleanMethod(env, clazz, isNaNID, dbl))
		retVal = (*env)->NewStringUTF(env, "NaN");
	else if (dbl == POSITIVE_INFINITY)
		retVal = (*env)->NewStringUTF(env, "Infinity");
	else if (dbl == NEGATIVE_INFINITY)
		retVal = (*env)->NewStringUTF(env, "-Infinity");
	else {
		if(dbl < 0) {
			dbl = -dbl;
			neg=1;
			buffer[0]='-';
		}
		while(dbl > 10) {
			dbl /= 10.0;
			count++;
		}

		for(i=0; i<count; i++) {
			buffer[i+neg] = ((int)dbl) + '0';
			dbl -= (double)((int)dbl);
		}

		if(dbl > 0.0) {
			buffer[(i++)+neg] = '.';
			while((dbl > 0.00001) && (i<50)) {
				dbl *= 10.0;
				buffer[(i++) + neg] = ((int)dbl) + '0';
				dbl -= (double)((int)dbl);
			}
		}
		buffer[i+neg] = 0;

		retVal = (*env)->NewStringUTF(env, buffer);
	}
	
	frame->stack[frame->stackPointer++] = (unsigned long)retVal;
}

/**
 * This method parses a string and returns a double value
 */
void JAmiga_java_lang_Double_parseDouble(JNIEnv *env, struct MethodFrame *frame) {
	jclass clazz = (*env)->FindClass(env, "java/lang/Double");
	jdouble retVal;
	jstring str;
	const char *ascii;

	str = (jstring)frame->locals[0];
	if(!str || !clazz) {
Printf("java.lang.Double.exception.2\n");
		clazz = (*env)->FindClass(env, "java/lang/NullPointerException");
		if(!clazz) return;
		(*env)->ThrowNew(env, clazz, "Null Pointer in parsing double");
		return;
	}

	ascii = (*env)->GetStringUTFChars(env, str, NULL);
	retVal = 0.0;
//	  retVal = atof(ascii);
	(*env)->ReleaseStringUTFChars(env, str, ascii);

	((jdouble *)&frame->stack[frame->stackPointer])[0] = retVal;
	frame->stackPointer += 2;
}




