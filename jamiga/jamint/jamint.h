/*
 * File:    java-util/javautil.h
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
 * Defines the methods that the vm must provide by default
 */

#ifndef JAMIGA_JAVA_UTIL_H
#define JAMIGA_JAVA_UTIL_H

#include "jni.h"
#include "natives.h"
#include "class.h"

extern struct JNINativeLibrary vmLibrary;

/* A Java String as a C string in the Amiga's character set (ISO 8859-1,
 * other characters: JamintChar()). AllocVec memory, NULL when there is none. */
char *JamintLatin1(JNIEnv *env, jstring str);

/* The character of ISO 8859-1 for one of a Java String */
unsigned char JamintChar(jchar c);
#define JAMINT_CHAR(c) ((c) < 0x100 ? (unsigned char)(c) : JamintChar(c))

/* The other way round, null: out of memory */
jstring JamintNewLatin1(JNIEnv *env, const char *s);

#endif /* JAMIGA_JAVA_UTIL_H */


