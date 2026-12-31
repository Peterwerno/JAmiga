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

#ifndef JA_LINK_STATIC
#include <proto/nativelib.h>

struct Library *NativeLibBase;
#else
/*
 * The native versions for AmigaOS 4 and MorphOS have all native methods in
 * the program. (Libraries of the same name in LIBS: may be those of the 68k
 * version, or may already be in memory.) What the libraries do when they are
 * opened first and closed last is done here.
 */
#include <proto/intuition.h>
#include <proto/graphics.h>

extern struct JNINativeLibrary vmLibrary_javalang, vmLibrary_javaio, vmLibrary_javanio, vmLibrary_javanet,
	vmLibrary_javassl, vmLibrary_javacrypto, vmLibrary_javaprint, vmLibrary_javasound, vmLibrary_javautil,
	vmLibrary_jamint, vmLibrary_jammsg;

void NetInit(void);
void NetStop(void);
void TlsInit(int fast);
void BigInit(int fast);
void RandomInit(void);
void RandomExit(void);
void PrintInit(void);
void SoundInit(void);
void SoundStop(void);
void MidiInit(void);
void RecorderInit(void);
void JamintInitBitMaps(void);
void JamintFreeBitMaps(void);
void JamintFreeClip(void);
void JamintCloseAllFonts(void);
void JamintFreePointers(void);

extern struct IntuitionBase *IntuitionBase;
extern struct GfxBase *GfxBase;
extern struct Library *LayersBase, *GadToolsBase, *DiskfontBase, *WorkbenchBase;

static int randomUsers = 0;

static void InitCrypto(void) {
	BigInit(0);
	if(!randomUsers++) RandomInit();
}

static void InitSsl(void) {
	TlsInit(0);
	if(!randomUsers++) RandomInit();
}

static void ExitRandom(void) {
	if(!--randomUsers) RandomExit();
}

static void InitSound(void) {
	SoundInit();
	MidiInit();
	RecorderInit();
}

static void InitJamint(void) {
	IntuitionBase = (void *)OpenLibrary("intuition.library", 39);
	GfxBase = (void *)OpenLibrary("graphics.library", 39);
	LayersBase = OpenLibrary("layers.library", 39);
	GadToolsBase = OpenLibrary("gadtools.library", 39);
	DiskfontBase = OpenLibrary("diskfont.library", 39);
	JamintInitBitMaps();
}

static void ExitJamint(void) {
	JamintFreeBitMaps();
	JamintFreeClip();
	JamintCloseAllFonts();
	JamintFreePointers();
	if(WorkbenchBase) CloseLibrary(WorkbenchBase);
	if(DiskfontBase) CloseLibrary(DiskfontBase);
	if(GadToolsBase) CloseLibrary(GadToolsBase);
	if(LayersBase) CloseLibrary(LayersBase);
	if(GfxBase) CloseLibrary((struct Library *)GfxBase);
	if(IntuitionBase) CloseLibrary((struct Library *)IntuitionBase);
}

static const struct LinkedLibrary {
	const char *name;
	struct JNINativeLibrary *content;
	void (*init)(void);
	void (*exit)(void);
} linkedLibraries[] = {
	{ "javalang.library", &vmLibrary_javalang, NULL, NULL },
	{ "javaio.library", &vmLibrary_javaio, NULL, NULL },
	{ "javanio.library", &vmLibrary_javanio, NULL, NULL },
	{ "javautil.library", &vmLibrary_javautil, NULL, NULL },
	{ "javanet.library", &vmLibrary_javanet, NetInit, NetStop },
	{ "javassl.library", &vmLibrary_javassl, InitSsl, ExitRandom },
	{ "javacrypto.library", &vmLibrary_javacrypto, InitCrypto, ExitRandom },
	{ "javaprint.library", &vmLibrary_javaprint, PrintInit, NULL },
	{ "javasound.library", &vmLibrary_javasound, InitSound, SoundStop },
	{ "jamint.library", &vmLibrary_jamint, InitJamint, ExitJamint },
	{ "jammsg.library", &vmLibrary_jammsg, NULL, NULL },
	{ NULL, NULL, NULL, NULL }
};

/* The part of the program that is the library of this name; path may be a
   full name (System.load()) */
static const struct LinkedLibrary *FindLinked(const char *path) {
	const struct LinkedLibrary *l;
	const char *p, *name = path;

	for(p = path; *p; p++) if(*p == '/' || *p == ':') name = p + 1;
	for(l = linkedLibraries; l->name; l++) if(!strcmp(l->name, name)) return l;
	return NULL;
}
#endif /* JA_LINK_STATIC */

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

#ifdef JA_LINK_STATIC
/* Several threads may want the same library at once: only one starts it */
static int RegisterLinked(JavaVM *vm, const struct LinkedLibrary *linked) {
	struct LibraryContainer *libs = ((struct VMInfo *)((struct JNIInvokeInterface *)*vm)->reserved2)->libs;
	int i, rc = JNI_OK;

	JAmigaLock(&(libs->lock));
	for(i = 0; i < libs->openLibraries && libs->libraries[i].nativeInfo != linked->content; i++);
	if(i == libs->openLibraries) {
		if(linked->init) linked->init();
		rc = RegisterLibraryInfo(vm, (char *)linked->name, linked->content, NULL);
	}
	JAmigaUnlock(&(libs->lock));
	return rc;
}
#endif

/**
 * This method adds another library to the library container
 *
 * @param vm (JavaVM *) the virtual machine
 * @param name (char *) the name of the library
 * @return a szccess/failure flag
 */
int RegisterLibrary(JavaVM *vm, char *name) {
	char *osName = NULL;
#ifndef JA_LINK_STATIC
	struct JNINativeLibrary *nativeInfo;
	struct Library *myLib;
#endif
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

#ifdef JA_LINK_STATIC
	const struct LinkedLibrary *linked = FindLinked(osName);
	ReleaseHeapMem(*vm, h);
	if(!linked) printf("There is no %s in this version\n", name);
#else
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
#endif

#ifdef JA_LINK_STATIC
	return linked ? RegisterLinked(vm, linked) : JNI_ERR;
#else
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
#endif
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

#ifdef JA_LINK_STATIC
		const struct LinkedLibrary *linked = FindLinked(libs->libraries[i].name);

		if(!linked) continue;
#else
		if(!libs->libraries[i].osLib) continue;
#endif
		for(j = 0; j < info->numberOfMethods; j++)
			if(!strcmp(info->methods[j].methodName, "JNI_OnUnload"))
				((void (*)(JavaVM *, void *))info->methods[j].fnPtr)(vm, NULL);
#ifdef JA_LINK_STATIC
		if(linked->exit) linked->exit();
#else
		CloseLibrary(libs->libraries[i].osLib);
#endif
	}

	return JNI_OK;
}




