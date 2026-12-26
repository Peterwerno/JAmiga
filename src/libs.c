/*
 * File:    src/libs.c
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
 * This file implements the library handling for the JAmiga virtual machine
 */

#include "config.h"
#include "jni.h"
#include "libs.h"
#include "gc.h"
#include "locking.h"
#include "jnienv.h"

#include <stdlib.h>
#include <string.h>
#include <proto/exec.h>
#include <proto/nativelib.h>

struct Library *NativeLibBase;

/**
 * Initialize the library handling for a given virtual machine.
 *
 * @param vm (JavaVM *) the virtual machine for which to initialize libaries
 * @return a success/failure flag
 */
int InitializeLibraries(JavaVM *vm) {
	struct JNIInvokeInterface *invInt = (struct JNIInvokeInterface *)*vm;
	struct VMInfo *vmInf = (struct VMInfo *)invInt->reserved2;
	struct LibraryContainer *libs;
	HEAPHANDLE h = RequestHeapMem(invInt, sizeof(struct LibraryContainer), MEM_STATUS_LOCKED | MEM_STATUS_ALWAYSREACHED);

	if(!vmInf) return JNI_ERR;
	if(!h) return JNI_ERR;
	libs = (struct LibraryContainer *)GetHeapAddress(invInt, h);
	if(!libs) return JNI_ERR;

	vmInf->libs = libs;

	libs->openLibraries = 0;
	libs->arraySize = INITIAL_JAMIGA_LIBRARY_ARRAY_SIZE;

	h = RequestHeapMem(invInt, sizeof(struct LibraryInfo) * INITIAL_JAMIGA_LIBRARY_ARRAY_SIZE, MEM_STATUS_LOCKED | MEM_STATUS_ALWAYSREACHED);
	if(!h) return JNI_ERR;

	libs->libraries = (struct LibraryInfo *)GetHeapAddress(invInt, h);
	if(!libs->libraries) return JNI_ERR;

	InitializeLock(vm, &(libs->lock));

	return JNI_OK;
}

/**
 * This method adds another library to the library container, where the
 * library is already open and the information is handed over via the
 * parameters.
 *
 * @param vm (JavaVM *) the virtual machine
 * @param name (char *) the library name
 * @param nativeInfo (struct JNINativeLibrary *) the definition as retrieved
 *																 from the library
 * @param osLib (struct Library *) the actual underlying library
 * @return a success/failure flag
 */
int RegisterLibraryInfo(JavaVM *vm, char *name, struct JNINativeLibrary *nativeInfo, struct Library *osLib) {
	struct JNIInvokeInterface *invInt = (struct JNIInvokeInterface *)*vm;
	struct VMInfo *vmInf = (struct VMInfo *)invInt->reserved2;
	struct LibraryContainer *libs = vmInf->libs;
	HEAPHANDLE h;
	struct LibraryInfo *newArray;
	struct LibraryInfo *help;
	int i;

	if(!libs) return JNI_ERR;
	JAmigaLock(&(libs->lock));
	if(libs->openLibraries >= libs->arraySize) {
		h = RequestHeapMem(invInt, sizeof(struct LibraryInfo) * (libs->arraySize + INITIAL_JAMIGA_LIBRARY_ARRAY_SIZE), MEM_STATUS_LOCKED | MEM_STATUS_ALWAYSREACHED);
		if(!h) {
			JAmigaUnlock(&(libs->lock));
			return JNI_ERR;
		}
		newArray = (struct LibraryInfo *)GetHeapAddress(invInt, h);
		for(i=0; i<libs->openLibraries; i++) {
			newArray[i].name = libs->libraries[i].name;
			newArray[i].nativeInfo = libs->libraries[i].nativeInfo;
			newArray[i].osLib = libs->libraries[i].osLib;
		}
		help = libs->libraries;
		libs->libraries = newArray;

		// COME BACK !!!! Release Heap Mem from old pointer !!! (help)
	}

	libs->libraries[libs->openLibraries].name = name;
	libs->libraries[libs->openLibraries].nativeInfo = nativeInfo;
	libs->libraries[libs->openLibraries++].osLib = osLib;

	JAmigaUnlock(&(libs->lock));
	return JNI_OK;
}

/**
 * This method adds another library to the library container
 *
 * @param vm (JavaVM *) the virtual machine
 * @param name (char *) the name of the library
 * @return a szccess/failure flag
 */
int RegisterLibrary(JavaVM *vm, char *name) {
	char *osName = NULL;
	struct JNINativeLibrary *nativeInfo;
	struct Library *myLib;
        HEAPHANDLE h = RequestHeapMem(*vm, strlen(name) + 15, MEM_STATUS_ALWAYSREACHED | MEM_STATUS_LOCKED);

        if(!h) return JNI_ERR;
	osName = GetHeapAddress(*vm, h);
        if(!osName) return JNI_ERR;

	strcpy(osName, name);

	if(!strstr(name, ".library")) strcat(osName, ".library");

	// Runtime.loadLibrary() appends "/" to every path entry; after a
	// device or assign name ("LIBS:/x") that would mean the parent dir.
	{
		char *p;
		while((p = strstr(osName, ":/"))) memmove(p + 1, p + 2, strlen(p + 2) + 1);
		// the same for a path that already ends with "/" (JAMIGALIBPATH)
		while((p = strstr(osName, "//"))) memmove(p + 1, p + 2, strlen(p + 2) + 1);
	}

	// Every class with natives calls System.loadLibrary() in its static
	// initializer: open each library only once (OpenLibrary() with a path
	// goes through the file system every time)
	{
		struct JNIInvokeInterface *invInt = (struct JNIInvokeInterface *)*vm;
		struct LibraryContainer *libs = ((struct VMInfo *)invInt->reserved2)->libs;
		int i, found = 0;
		if(libs) {
			JAmigaLock(&(libs->lock));
			for(i = 0; i < libs->openLibraries && !found; i++)
				if(libs->libraries[i].name && !strcmp(libs->libraries[i].name, osName)) found = 1;
			JAmigaUnlock(&(libs->lock));
			if(found) {
				ReleaseHeapMem(invInt, h);
				return JNI_OK;
			}
		}
	}

	// Open library
	myLib = OpenLibrary(osName, 0);
	if(!myLib) {
            printf("Cannot open Library %s\n", osName);
            return JNI_ERR;
        }

	// Obtain pointer array to native methods
	Forbid();
	NativeLibBase = myLib;
	nativeInfo = (struct JNINativeLibrary *)GetLibraryContent();
	Permit();

	if(!nativeInfo) {
		CloseLibrary(myLib);
		return JNI_ERR;
	}

	// osName stays allocated (name is the caller's, freed after the call)
	return RegisterLibraryInfo(vm, osName, nativeInfo, myLib);
}

/**
 * Returns a pointer to a native method implementation that matches a
 * given classname/methodname/methodtype descriptor
 *
 * @param vm (JavaVM *) the vm concerned
 * @param className (char *) the name of the class
 * @param methodName (char *) the name of the method
 * @param type (char *) the type description of the method
 * @param flags (int *) an optional return variable for method flags
 * @return a pointer to the method or NULL if not found!
 */
void *FindNativeMethod(JavaVM *vm, char *className, char *methodName, char *type, int *flags) {
	struct JNIInvokeInterface *invInt = (struct JNIInvokeInterface *)*vm;
	struct VMInfo *vmInf = (struct VMInfo *)invInt->reserved2;
	struct LibraryContainer *libs = vmInf->libs;
	int i,j;

	for(i=0; i<libs->openLibraries; i++) {
		for(j=0; j<libs->libraries[i].nativeInfo->numberOfMethods; j++) {
			// method name first: class names share long prefixes
			if(!strcmp(methodName, libs->libraries[i].nativeInfo->methods[j].methodName) &&
				!strcmp(className, libs->libraries[i].nativeInfo->methods[j].className) &&
				!strcmp(type, libs->libraries[i].nativeInfo->methods[j].methodDescriptor)) {
				if(flags) *flags = libs->libraries[i].nativeInfo->methods[j].flags;
//                                printf("Native method %s %s found\n", methodName, type);
				return libs->libraries[i].nativeInfo->methods[j].fnPtr;
			}
		}
	}

        printf("Native method %s%s (%s) not found\n", methodName, type, className);
	return NULL;
}

/**
 * Closes all open libraries when closing the virtual machine (i.e. any
 * library - once opened - will stay open until the vm dies). A library can
 * have a method JNI_OnUnload without a class, which is called before
 *
 * @param vm (JavaVM *) the virtual machine
 * @return a success/failure flag
 */
int DestroyLibraries(JavaVM *vm) {
	struct JNIInvokeInterface *invInt = (struct JNIInvokeInterface *)*vm;
	struct VMInfo *vmInf = (struct VMInfo *)invInt->reserved2;
	struct LibraryContainer *libs = vmInf->libs;
	int i, j;

	for(i=0; i<libs->openLibraries; i++) {
		struct JNINativeLibrary *info = libs->libraries[i].nativeInfo;

		if(!libs->libraries[i].osLib) continue;
		for(j = 0; j < info->numberOfMethods; j++)
			if(!strcmp(info->methods[j].methodName, "JNI_OnUnload"))
				((void (*)(JavaVM *, void *))info->methods[j].fnPtr)(vm, NULL);
		CloseLibrary(libs->libraries[i].osLib);
	}

	return JNI_OK;
}




