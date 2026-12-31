/*
 * File:    java17/strings.c
 * Project: JAmiga
 *
 * Copyright (C) 2026 Peter Werno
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
 * The JNI functions for java.lang.String of OpenJDK 17: its field value is an
 * array of bytes. With coder 0 each is a character (ISO-8859-1), with coder 1
 * two of them are one (as jchar, since our processors are big endian).
 */

#include "java17.h"

static jfieldID valueID = 0, coderID;

static int FindFields(JNIEnv *env) {
	jclass clazz = (*env)->FindClass(env, "java/lang/String");

	coderID = (*env)->GetFieldID(env, clazz, "coder", "B");
	valueID = (*env)->GetFieldID(env, clazz, "value", "[B");
	return valueID && coderID;
}

/* A String of length characters without its content */
static jstring MakeString(JNIEnv *env, int length, int wide) {
	jobject result;
	jbyteArray bytes;

	if(!valueID && !FindFields(env)) return NULL;
	bytes = (*env)->NewByteArray(env, length << wide);
	if(!bytes) return NULL;
	result = (*env)->AllocObject(env, (*env)->FindClass(env, "java/lang/String"));
	if(!result) return NULL;
	FIELD(result, valueID) = (unsigned long)bytes;
	FIELD(result, coderID) = wide;
	return (jstring)result;
}

jstring J_NewString(JNIEnv *env, const jchar *chars, jsize length) {
	jstring result;
	unsigned char *to;
	int i, wide = 0;

	for(i = 0; i < length && !wide; i++) wide = chars[i] > 0xFF;
	result = MakeString(env, length, wide);
	if(!result) return NULL;
	to = ELEMENTS(FIELD(result, valueID));
	if(wide) memcpy(to, chars, 2 * length);
	else for(i = 0; i < length; i++) to[i] = (unsigned char)chars[i];
	return result;
}

/* The next character of a text in UTF-8 */
static jchar NextChar(const unsigned char **text) {
	const unsigned char *p = *text;

	if((p[0] & 0xF0) == 0xE0) {
		*text += 3;
		return ((p[0] & 0x0F) << 12) | ((p[1] & 0x3F) << 6) | (p[2] & 0x3F);
	}
	if((p[0] & 0xE0) == 0xC0) {
		*text += 2;
		return ((p[0] & 0x1F) << 6) | (p[1] & 0x3F);
	}
	*text += 1;
	return p[0];
}

jstring J_NewStringUTF(JNIEnv *env, const char *text) {
	const unsigned char *p;
	jstring result;
	void *to;
	int length = 0, wide = 0, i;

	if(!text) return NULL;
	for(p = (const unsigned char *)text; *p; length++) if(NextChar(&p) > 0xFF) wide = 1;
	result = MakeString(env, length, wide);
	if(!result) return NULL;
	to = ELEMENTS(FIELD(result, valueID));
	p = (const unsigned char *)text;
	for(i = 0; i < length; i++) {
		if(wide) ((jchar *)to)[i] = NextChar(&p);
		else ((unsigned char *)to)[i] = (unsigned char)NextChar(&p);
	}
	return result;
}

jsize J_GetStringLength(JNIEnv *env, jstring string) {
	if(!string) {
		RaiseException(env, "java/lang/NullPointerException", NULL);
		return 0;
	}
	if(!valueID && !FindFields(env)) return 0;
	return LENGTH(FIELD(string, valueID)) >> (FIELD(string, coderID) & 1);
}

/* Characters with two bytes are where they are, others are a copy */
const jchar *J_GetStringChars(JNIEnv *env, jstring string, jboolean *isCopy) {
	int length = (*env)->GetStringLength(env, string), i;
	const unsigned char *from;
	jchar *copy;

	if(!string || !valueID) return NULL;
	from = ELEMENTS(FIELD(string, valueID));
	if(isCopy) *isCopy = !FIELD(string, coderID);
	if(FIELD(string, coderID)) return (const jchar *)from;
	copy = OSAllocMemory(2 * length + 2);
	if(!copy) {
		RaiseException(env, "java/lang/OutOfMemoryError", NULL);
		return NULL;
	}
	for(i = 0; i < length; i++) copy[i] = from[i];
	copy[length] = 0;
	return copy;
}

void J_ReleaseStringChars(JNIEnv *env, jstring string, const jchar *chars) {
	if(string && chars && !FIELD(string, coderID)) OSFreeMemory((void *)chars);
}
