/*
 * File:    java-io/java_io_VMObjectInputStr.h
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
 * This file contains structures and definitions for native methods
 * in the class java.io.VMObjectInputStream
 */

#ifndef JAMIGA_JAVA_IO_VMOBJECTINPUTSTREAM_H
#define JAMIGA_JAVA_IO_VMOBJECTINPUTSTREAM_H

#include "jni.h"

JNIEXPORT jobject JNICALL Java_java_io_VMObjectInputStream_allocateObject(JNIEnv *env, jclass self, jclass clazz, jclass constrClass);

#endif /* JAMIGA_JAVA_IO_VMOBJECTINPUTSTREAM_H */


