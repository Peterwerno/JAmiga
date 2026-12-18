/*
 * File:    src/libs.h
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
 * This file contains definitions and structures that are used by the
 * library handler.
 */

#ifndef JAMIGA_LIBS_H
#define JAMIGA_LIBS_H

#include <proto/exec.h>
#include "config.h"
#include "natives.h"
#include "jni.h"
#include "locking.h"

#define INITIAL_JAMIGA_LIBRARY_ARRAY_SIZE 16

struct LibraryInfo {
	char *name;
	struct JNINativeLibrary *nativeInfo;
	struct Library *osLib;
};

struct LibraryContainer {
	JAMIGALOCK lock;
	int openLibraries;
	int arraySize;
	struct LibraryInfo *libraries;
};

// method definition

int InitializeLibraries(JavaVM *vm);
int RegisterLibraryInfo(JavaVM *vm, char *name, struct JNINativeLibrary *nativeInfo, struct Library *osLib);
int RegisterLibrary(JavaVM *vm, char *libName);
void *FindNativeMethod(JavaVM *vm, char *className, char *methodName, char *type, int *flags);
int DestroyLibraries(JavaVM *vm);

#endif /* JAMIGA_LIBS_H */

