/*
 * File:    java-util/java_util_VMTimeZone.h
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
 * This file contains definitions and structures for the native
 * methods of the class java.util.VMTimeZone
 */

#ifndef JAMIGA_JAVA_UTIL_VMTIMEZONE_H
#define JAMIGA_JAVA_UTIL_VMTIMEZONE_H

#include "jni.h"

JNIEXPORT jstring JNICALL Java_java_util_VMTimeZone_getSystemTimeZoneId(JNIEnv *env, jclass clazz);

#endif /* JAMIGA_JAVA_UTIL_VMTIMEZONE_H */


