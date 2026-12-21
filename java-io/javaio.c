/*
 * File:    java-io/javaio.c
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
 * This method collects the native methods that are in the package
 * java.io and presents them as a shared library
 */

#include "config.h"
#include "natives.h"
#include "jni.h"
#include "javaio.h"

#include <exec/types.h>
#include <exec/libraries.h>
#include <exec/resident.h>
#include <dos/dos.h>

#include <proto/exec.h>
#include <proto/dos.h>

#if (JA_TARGETOS==JA_AMIGAOS4)
#include <exec/emulation.h>
#endif

#include <stdarg.h>
#include <stdio.h>
#include <ctype.h>

#include "SDI_lib.h"
#include "SDI_stdarg.h"

#include "java_io_ObjectInputStream.h"
#include "java_io_VMFile.h"
#include "java_io_VMObjectStreamCls.h"

#define VERSION		0
#define REVISION		10
#define DATE			"15.01.2005"
#define VERS			"javaio.library 0.12"
#define VSTRING		"javaio.library 0.12 (15.01.2005)\r\n"
#define VERSTAG		"\0$VER: javaio.library 0.12 (15.01.2005)"

static const char UserLibName[] = "javaio.library";
static const char UserLibID[]   = "\0$VER: javaio.library 0.12 (15.01.05)";

#if (JA_TARGETOS == JA_MORPHOS) || defined(__NOLIBBASE__)
struct DOSBase *DOSBase = NULL;
struct ExecBase *SysBase = NULL;
struct MathIeeeDoubBasBase *MathIeeeDoubBasBase = NULL;
struct MathIeeeDoubBasBase *__MathIeeeDoubBasBase = NULL;
struct MathIeeeDoubTransBase *MathIeeeDoubTransBase = NULL;
#endif

/*
 * Below the public library functions will be defined
 */

// Prototypes:
LIBPROTO(GetLibraryContent, struct JNINativeLibrary *);

// Create the libvector.
#define libvector LFUNC_FAS(GetLibraryContent)

// this is for AOS 4.0 to generate special library interface *
#if (JA_TARGETOS == JA_AMIGAOS4)

LIBPROTO(GetLibraryContent, struct JNINativeLibrary *) {
	return GetLibraryContent();
}

#endif /* JA_TARGETOS == JA_AMIGAOS4 */

// Finally, the REALimplementation of the library functions:

// GetLibraryContent: Returns the library content information
struct JNINativeLibrary *LIBFUNC GetLibraryContent() {
	return &vmLibrary;
}

/*
 * The code below is preparing the Library "standard" stuff.
 */

struct LibraryHeader {
	struct Library libBase;
	struct Library *sysBase;
	ULONG segList;
};

#if (JA_TARGETOS == JA_AMIGAOS4)

static struct LibraryHeader * LIBFUNC LibInit(struct LibraryHeader *base, BPTR librarySegment, struct ExecIFace *pIExec);
static BPTR LIBFUNC LibExpunge(struct LibraryManagerInterface *Self);
static struct LibraryHeader * LIBFUNC LibOpen(struct LibraryManagerInterface *Self, ULONG version);
static BPTR LIBFUNC LibClose(struct LibraryManagerInterface *Self);

#elif (JA_TARGETOS == JA_MORPHOS)

static struct LibraryHeader * LIBFUNC LibInit(struct LibraryHeader *base, BPTR librarySegment, struct ExecBase *sb);
static BPTR LIBFUNC LibExpunge(void);
static struct LibraryHeader * LIBFUNC LibOpen(void);
static BPTR LIBFUNC LibClose(void);
static LONG LIBFUNC LibNull(void);

#else

static struct LibraryHeader * LIBFUNC LibInit(REG(a0, BPTR Segment), REG(d0, struct LibraryHeader *lh), REG(a6, struct ExecBase *sb));
static BPTR LIBFUNC LibExpunge(REG(a6, struct LibraryHeader *base));
static struct LibraryHeader * LIBFUNC LibOpen(REG(a6, struct LibraryHeader *base));
static BPTR LIBFUNC LibClose(REG(a6, struct LibraryHeader *base));
static LONG LIBFUNC LibNull(void);

#endif

/*
 * Dummy entry point and LibNull() functions all in on
 */

#if (JA_TARGETOS == JA_AMIGAOS4)
int _start(void)
#else
int Main(void)
#endif
{
	return RETURN_FAIL;
}

#if (JA_TARGETOS != JA_AMIGAOS4)
static LONG LIBFUNC LibNull(VOID) {
	return(0);
}
#endif

/*
 * Local data structures
 */

#if (JA_TARGETOS == JA_AMIGAOS4)
STATIC ULONG LibObtain(struct LibraryManagerInterface *Self) {
	return(Self->Data.RefCount++);
}

STATIC ULONG LibRelease(struct LibraryManagerInterface *Self) {
	return(Self->Data.RefCount--);
}

STATIC CONST APTR LibManagerVectors[] = {
	(APTR)LibObtain,
	(APTR)LibRelease,
	(APTR)NULL,
	(APTR)NULL,
	(APTR)LibOpen,
	(APTR)LibClose,
	(APTR)LibExpunge,
	(APTR)NULL,
	(APTR)-1
};

STATIC CONST struct TagItem LibManagerTags[] = {
	{MIT_Name, (ULONG)"__library"},
	{MIT_VectorTable, (ULONG)LibManagerVectors},
	{MIT_Version, 1},
	{TAG_DONE, 0}
};

// Library Interfaces(s)

STATIC CONST APTR LibVectors[] = {
	(APTR)LibObtain,
	(APTR)LibRelease,
	(APTR)NULL,
	(APTR)NULL,
	(APTR)libvector,
	(APTR)-1
};

STATIC CONST struct TagItem MainTags[] = {
	{MIT_Name, (ULONG)"main"},
	{MIT_VectorTable, (ULONG)LibVectors},
	{MIT_Version, 1},
	{TAG_DONE, 0}
};

STATIC CONST ULONG LibInterfaces[] = {
	(ULONG)LibManagerTags,
	(ULONG)MainTags,
	(ULONG)0
};

// m68k Library stubs

STATIC ULONG stub_OpenPPC(ULONG *regarray) {
	struct Library *Base = (struct Library *)regarray[REG68K_A6/4];
	struct ExtendedLibrary *ExtLib = (struct ExtendedLibrary *)((ULONG)Base + Base->lib_PosSize);
	struct LibraryManagerInterface *Self = (struct LibraryManagerInterface *)ExtLib->ILibrary;

	return (ULONG)Self->Open(0);
}
struct EmuTrap stub_Open = { TRAPINST, TRAPTYPE, stub_OpenPPC };

STATIC ULONG stub_ClosePPC(ULONG *regarray) {
	struct Library *Base = (struct Library *)regarray[REG68K_A6/4];
	struct ExtendedLibrary *ExtLib = (struct ExtendedLibrary *)((ULONG)Base + Base->lib_PosSize);
	struct LibraryManagerInterface *Self = (struct LibraryManagerInterface *)ExtLib->ILibrary;

	return (ULONG)Self->Close();
}
struct EmuTrap stub_Close = { TRAPINST, TRAPTYPE, stub_ClosePPC };

STATIC ULONG stub_ExpungePPC(ULONG *regarray) {
	return 0UL;
}
struct EmuTrap stub_Expunge = { TRAPINST, TRAPTYPE, stub_ExpungePPC };

STATIC ULONG stub_ReservedPPC(ULONG *regarray) {
	return 0UL;
}
struct EmuTrap stub_Reserved = { TRAPINST, TRAPTYPE, stub_ReservedPPC };

STATIC ULONG VecTable68K[] = {
	(ULONG)&stub_Open,
	(ULONG)&stub_Close,
	(ULONG)&stub_Expunge,
	(ULONG)&stub_Reserved,
	(ULONG)-1
};

// LibCreate Tags

STATIC CONST struct TagItem LibCreateTags[] = {
	{CLT_DataSize, (ULONG)(sizeof(struct LibraryHeader)) },
	{CLT_InitFunc, (ULONG)LibInit },
	{CLT_Interfaces, (ULONG)LibInterfaces },
	{CLT_Vector68K, (ULONG)VecTable68K },
	{TAG_DONE, 0}
};

#else

STATIC CONST APTR LibVectors[] = {
	#if (JA_TARGETOS == JA_MORPHOS)
	(APTR)FUNCARRAY_32BIT_NATIVE,
	#endif
	(APTR)LibOpen,
	(APTR)LibClose,
	(APTR)LibExpunge,
	(APTR)LibNull,
	(APTR)libvector,
	(APTR)-1
};

STATIC CONST ULONG LibInitTab[] = {
	sizeof(struct LibraryHeader),
	(ULONG)LibVectors,
	(ULONG)NULL,
	(ULONG)LibInit
};

#endif

// ROM Tag

static const USED_VAR struct Resident ROMTag = {
	RTC_MATCHWORD,
	(struct Resident *)&ROMTag,
	(struct Resident *)&ROMTag + 1,
	#if (JA_TARGETOS == JA_AMIGAOS4)
	RTF_AUTOINIT|RTF_NATIVE,
	#elif (JA_TARGETOS == JA_MORPHOS)
	RTF_AUTOINIT|RTF_PPC,
	#else
	RTF_AUTOINIT,
	#endif
	VERSION,
	NT_LIBRARY,
	0,
	(APTR)UserLibName,
	VSTRING,
	#if (JA_TARGETOS == JA_AMIGAOS4)
	(APTR)LibCreateTags
	#else
	(APTR)LibInitTab
	#endif
};

#if (JA_TARGETOS == JA_MORPHOS)
ULONG USED_VAR __amigappc__ = 1;
ULONG USED_VAR __abox__ = 1;
#endif /* JA_TARGETOS == JA_MORPHOS */

/*
 * Standard Library Functions
 */

#if (JA_TARGETOS != JA_AMIGAOS4)
#define DeleteLibrary(LIB) \
	FreeMem((STRPTR)(LIB)-(LIB)->lib_NegSize, (ULONG)((LIB)->lib_NegSize+(LIB)->lib_PosSize))
#endif

#if (JA_TARGETOS == JA_AMIGAOS4)
static struct LibraryHeader * LibInit(struct LibraryHeader *base, BPTR librarySegment, struct ExecIFace *pIExec) {
	struct ExecBase *sb = (struct ExecVase *)pIExec->Data.LibBase;
	IExec = pIExec;
#elif (JA_TARGETOS == JA_MORPHOS)
static struct LibraryHeader * LibInit(struct LibraryHeader *base, BPTR librarySegment, struct ExecBase *sb) {
#else
static struct LibraryHeader * LIBFUNC LibInit(REG(a0, BPTR librarySegment), REG(d0, struct LibraryHeader *base), REG(a6, struct ExecBase *sb)) {
#endif

	SysBase = (APTR)sb;

	base->libBase.lib_Node.ln_Type = NT_LIBRARY;
	base->libBase.lib_Node.ln_Pri = 0;
	base->libBase.lib_Node.ln_Name = (char *)UserLibName;
	base->libBase.lib_Flags = LIBF_CHANGED | LIBF_SUMUSED;
	base->libBase.lib_Version = VERSION;
	base->libBase.lib_Revision = REVISION;
	base->libBase.lib_IdString = (char *)UserLibID;

	base->segList = librarySegment;
	base->sysBase = (APTR)SysBase;

	DOSBase = (struct DOSBase *)OpenLibrary("dos.library", 0);
	MathIeeeDoubBasBase = (struct MathIeeeDoubBasBase *)OpenLibrary("mathieeedoubbas.library", 0);
	MathIeeeDoubTransBase = (struct MathIeeeDoubTransBase *)OpenLibrary("mathieeedoubtrans.library", 0);
	__MathIeeeDoubBasBase = MathIeeeDoubBasBase;

	return(base);
}

#if (JA_TARGETOS == JA_AMIGAOS4)
static BPTR LibExpunge(struct LibraryManagerInterface *Self) {
	struct LibraryHeader *base = (struct LibraryHeader *)Self->Data.LibBase;
#elif (JA_TARGETOS == JA_MORPHOS)
static BPTR LibExpunge(void) {
	struct LibraryHeader *base = (struct LibraryHeader *)REG_A6;
#else
static BPTR LIBFUNC LibExpunge(REG(a6, struct LibraryHeader *base)) {
#endif

	BPTR rc;

	if(base->libBase.lib_OpenCnt > 0) {
		base->libBase.lib_Flags |= LIBF_DELEXP;
		return 0;
	}

	SysBase = (APTR)base->sysBase;
	rc = base->segList;

	Remove((struct Node *)base);

	if(MathIeeeDoubTransBase) CloseLibrary((struct Library *)MathIeeeDoubTransBase);
	if(MathIeeeDoubBasBase) CloseLibrary((struct Library *)MathIeeeDoubBasBase);
	if(DOSBase) CloseLibrary((struct Library *)DOSBase);

	DeleteLibrary(&base->libBase);

	return(rc);
}

#if (JA_TARGETOS == JA_AMIGAOS4)
static struct LibraryHeader *LibOpen(struct LibraryManagerInterface *Self, ULONG version) {
	struct LibraryHeader *base = (struct LibraryHeader *)Self->Data.LibBase;
#elif (JA_TARGETOS == JA_MORPHOS)
static struct LibraryHeader *LibOpen(void) {
	struct LibraryHeader *base = (struct LibraryHeader *)REG_A6;
#else
static struct LibraryHeader *LIBFUNC LibOpen(REG(a6, struct LibraryHeader *base)) {
#endif

	base->libBase.lib_Flags &= ~LIBF_DELEXP;
	base->libBase.lib_OpenCnt++;

	return base;
}

#if (JA_TARGETOS == JA_AMIGAOS4)
static BPTR LibClose(struct LibraryManagerInterface *Self) {
	struct LibraryHeader *base = (struct LibraryHeader *)Self->Data.LibBase;
#elif (JA_TARGETOS == JA_MORPHOS)
static BPTR LibClose(void) {
	struct LibraryHeader *base = (struct LibraryHeader *)REG_A6;
#else
static BPTR LIBFUNC LibClose(REG(a6, struct LibraryHeader *base)) {
#endif

	if(base->libBase.lib_OpenCnt > 0 && --base->libBase.lib_OpenCnt == 0) {
		if(base->libBase.lib_Flags & LIBF_DELEXP) {
			#if (JA_TARGETOS == JA_AMIGAOS4)
			return LibExpunge(Self);
			#elif (JA_TARGETOS == JA_MORPHOS)
			return LibExpunge();
			#else
			return LibExpunge(base);
			#endif
		}
	}

	return 0;
}

static struct JNINativeMethod vmNativeMethodList[] = {
/* Native methods of java.io.ObjectInputStream */
	{
		"java/io/ObjectInputStream",
		"currentClassLoader",
		"(Ljava/lang/SecurityManager;)Ljava/lang/ClassLoader;",
		&Java_java_io_ObjectInputStream_currentClassLoader,
                0
	},
	{
		"java/io/ObjectInputStream",
		"allocateObject",
		"(Ljava/lang/Class;)Ljava/lang/Object;",
		&Java_java_io_ObjectInputStream_allocateObject,
		0
	},
	{
		"java/io/ObjectInputStream",
		"callConstructor",
		"(Ljava/lang/Class;Ljava/lang/Object;)V",
		&Java_java_io_ObjectInputStream_callConstructor,
		0
	},

/* Native methods of java.io.VMFile */
	{
		"java/io/VMFile",
		"create",
		"(Ljava/lang/String;)Z",
		&Java_java_io_VMFile_create,
		0
	},
	{
		"java/io/VMFile",
		"canRead",
		"(Ljava/lang/String;)Z",
		&Java_java_io_VMFile_canRead,
		0
	},
	{
		"java/io/VMFile",
		"canWrite",
		"(Ljava/lang/String;)Z",
		&Java_java_io_VMFile_canWrite,
		0
	},
	{
		"java/io/VMFile",
		"setReadOnly",
		"(Ljava/lang/String;)Z",
		&Java_java_io_VMFile_setReadOnly,
		0
	},
	{
		"java/io/VMFile",
		"exists",
		"(Ljava/lang/String;)Z",
		&Java_java_io_VMFile_exists,
		0
	},
	{
		"java/io/VMFile",
		"isFile",
		"(Ljava/lang/String;)Z",
		&Java_java_io_VMFile_isFile,
		0
	},
	{
		"java/io/VMFile",
		"isDirectory",
		"(Ljava/lang/String;)Z",
		&Java_java_io_VMFile_isDirectory,
		0
	},
	{
		"java/io/VMFile",
		"length",
		"(Ljava/lang/String;)J",
		&Java_java_io_VMFile_length,
		0
	},
	{
		"java/io/VMFile",
		"lastModified",
		"(Ljava/lang/String;)J",
		&Java_java_io_VMFile_lastModified,
		0
	},
	{
		"java/io/VMFile",
		"setLastModified",
		"(Ljava/lang/String;J)Z",
		&Java_java_io_VMFile_setLastModified,
		0
	},
	{
		"java/io/VMFile",
		"delete",
		"(Ljava/lang/String;)Z",
		&Java_java_io_VMFile_delete,
		0
	},
	{
		"java/io/VMFile",
		"mkdir",
		"(Ljava/lang/String;)Z",
		&Java_java_io_VMFile_mkdir,
		0
	},
	{
		"java/io/VMFile",
		"renameTo",
		"(Ljava/lang/String;Ljava/lang/String;)Z",
		&Java_java_io_VMFile_renameTo,
		0
	},
	{
		"java/io/VMFile",
		"list",
		"(Ljava/lang/String;)[Ljava/lang/String;",
		&Java_java_io_VMFile_list,
		0
	},
	{
		"java/io/VMFile",
		"listRoots",
		"()[Ljava/io/File;",
		&Java_java_io_VMFile_listRoots,
		0
	},

/* Native methods of java.io.VMObjectStreamClass */
        {
		"java/io/VMObjectStreamClass",
		"hasClassInitializer",
		"(Ljava/lang/Class;)Z",
		&Java_java_io_VMObjectStreamClass_hasClassInitializer,
		0
	},
	{
		"java/io/VMObjectStreamClass",
		"setBooleanNative",
		"(Ljava/lang/reflect/Field;Ljava/lang/Object;Z)V",
		&Java_java_io_VMObjectStreamClass_setBooleanNative,
		0
	},
	{
		"java/io/VMObjectStreamClass",
		"setCharNative",
		"(Ljava/lang/reflect/Field;Ljava/lang/Object;C)V",
		&Java_java_io_VMObjectStreamClass_setCharNative,
		0
	},
	{
		"java/io/VMObjectStreamClass",
		"setByteNative",
		"(Ljava/lang/reflect/Field;Ljava/lang/Object;B)V",
		&Java_java_io_VMObjectStreamClass_setByteNative,
		0
	},
	{
		"java/io/VMObjectStreamClass",
		"setShortNative",
		"(Ljava/lang/reflect/Field;Ljava/lang/Object;S)V",
		&Java_java_io_VMObjectStreamClass_setShortNative,
		0
	},
	{
		"java/io/VMObjectStreamClass",
		"setIntNative",
		"(Ljava/lang/reflect/Field;Ljava/lang/Object;I)V",
		&Java_java_io_VMObjectStreamClass_setIntNative,
		0
	},
	{
		"java/io/VMObjectStreamClass",
		"setLongNative",
		"(Ljava/lang/reflect/Field;Ljava/lang/Object;J)V",
		&Java_java_io_VMObjectStreamClass_setLongNative,
		0
	},
	{
		"java/io/VMObjectStreamClass",
		"setFloatNative",
		"(Ljava/lang/reflect/Field;Ljava/lang/Object;F)V",
		&Java_java_io_VMObjectStreamClass_setFloatNative,
		0
	},
	{
		"java/io/VMObjectStreamClass",
		"setDoubleNative",
		"(Ljava/lang/reflect/Field;Ljava/lang/Object;D)V",
		&Java_java_io_VMObjectStreamClass_setDoubleNative,
		0
	},
	{
		"java/io/VMObjectStreamClass",
		"setObjectNative",
		"(Ljava/lang/reflect/Field;Ljava/lang/Object;Ljava/lang/Object;)V",
		&Java_java_io_VMObjectStreamClass_setObjectNative,
		0
	},
};

struct JNINativeLibrary vmLibrary = {
	"javaio",
	1,
	sizeof(vmNativeMethodList) / sizeof(struct JNINativeMethod),
	vmNativeMethodList
};


