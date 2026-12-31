/*
 * File:    src/lines.h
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
 * File names and line numbers for stack traces, see lines.c
 */

#ifndef JAMIGA_LINES_H
#define JAMIGA_LINES_H

#include "jni.h"
#include "class.h"

/*
 * Turns the LineNumberTable attributes of a method into JAmiga's short form.
 *
 * @param attrs (const unsigned char *) the attributes of the "Code" attribute in the
 *        class file, from their number on
 * @param clInfo (const struct ClassInfo *) the class, with its constant pool
 * @param nameIdx (int *) constant pool index of "LineNumberTable", 0 = not
 *        known yet
 * @param out (unsigned char *) where to write it, NULL: only count
 * @return the size in bytes, 0 if there are no line numbers
 */
int EncodeLines(const unsigned char *attrs, const struct ClassInfo *clInfo, int *nameIdx, unsigned char *out);

/* The frames of the current thread: two ints each, method and pc. NULL
   without memory */
jintArray StackFrames(JNIEnv *env);

/* These frames as text, one line for each:
   "class method line file" (line: -1 unknown, -2 native method; the file name
   can be empty) */
jstring DescribeFrames(JNIEnv *env, jintArray frames);

#ifdef JAMIGA_JDK17
char *MethodLine(JNIEnv *env, struct MethodInfo *method, int pc, int *line);
#endif

#endif /* JAMIGA_LINES_H */
