/*
 * File:    java-nio/javanio.c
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
 * This method collects the native methods that are in the package
 * java.io and presents them as a shared library
 */

#include "config.h"
#include "natives.h"
#include "javanio.h"
#include "jni.h"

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


#include "gnu_java_nio_channels_FCI.h"
#include "gnu_java_nio_ServSock.h"
#include "gnu_java_nio_VMPipe.h"
#include "gnu_java_nio_VMSelector.h"
/*#include "java_nio_channels_Channels.h"
#include "java_nio_DirectByteBufferImpl.h"
#include "java_nio_MappedByteBufferImpl.h"
*/

#define VERSION		1
#define REVISION		12
#define DATE			"20.01.2005"
#define VERS			"javanio.library 0.12"
#define VSTRING		"javanio.library 0.12 (20.01.2005)\r\n"
#define VERSTAG		"\0$VER: javanio.library 0.12 (20.01.2005)"

static const char UserLibName[] = "javanio.library";
static const char UserLibID[]   = "\0$VER: javanio.library 0.12 (20.01.05)";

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

        if(DOSBase) CloseLibrary((struct Library *)DOSBase);
	if(MathIeeeDoubTransBase) CloseLibrary((struct Library *)MathIeeeDoubTransBase);
	if(MathIeeeDoubBasBase) CloseLibrary((struct Library *)MathIeeeDoubBasBase);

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
/* Native methods of gnu.java.nio.channels.FileChannelImpl */
        {
		"gnu/java/nio/channels/FileChannelImpl",
		"init",
		"()V",
		&Java_gnu_java_nio_channels_FileChannelImpl_init,
		0
	},
        {
		"gnu/java/nio/channels/FileChannelImpl",
		"open",
		"(Ljava/lang/String;I)I",
		&Java_gnu_java_nio_channels_FileChannelImpl_open,
		0
	},
        {
		"gnu/java/nio/channels/FileChannelImpl",
		"available",
		"()I",
		&Java_gnu_java_nio_channels_FileChannelImpl_available,
		0
	},
	{
		"gnu/java/nio/channels/FileChannelImpl",
		"implPosition",
		"()J",
		&Java_gnu_java_nio_channels_FileChannelImpl_implPosition,
		0
	},
	{
		"gnu/java/nio/channels/FileChannelImpl",
		"seek",
		"(J)V",
		&Java_gnu_java_nio_channels_FileChannelImpl_seek,
		0
	},
	{
		"gnu/java/nio/channels/FileChannelImpl",
		"implTruncate",
		"(J)V",
		&Java_gnu_java_nio_channels_FileChannelImpl_implTruncate,
		0
	},
	{
		"gnu/java/nio/channels/FileChannelImpl",
		"unlock",
		"(JJ)V",
		&Java_gnu_java_nio_channels_FileChannelImpl_unlock,
		0
	},
	{
		"gnu/java/nio/channels/FileChannelImpl",
		"size",
		"()J",
		&Java_gnu_java_nio_channels_FileChannelImpl_size,
		0
	},
	{
		"gnu/java/nio/channels/FileChannelImpl",
		"implCloseChannel",
		"()V",
		&Java_gnu_java_nio_channels_FileChannelImpl_implCloseChannel,
		0
	},
	{
		"gnu/java/nio/channels/FileChannelImpl",
		"read",
		"()I",
		&Java_gnu_java_nio_channels_FileChannelImpl_read,
		0
	},
	{
		"gnu/java/nio/channels/FileChannelImpl",
		"read",
		"([BII)I",
		&Java_gnu_java_nio_channels_FileChannelImpl_read2,
		0
	},
	{
		"gnu/java/nio/channels/FileChannelImpl",
		"write",
		"([BII)V",
		&Java_gnu_java_nio_channels_FileChannelImpl_write___3BII,
	        0
	},
	{
		"gnu/java/nio/channels/FileChannelImpl",
		"write",
		"(I)V",
		&Java_gnu_java_nio_channels_FileChannelImpl_write__I,
	        0
	},
        {
		"gnu/java/nio/channels/FileChannelImpl",
		"mapImpl",
		"(CJI)Ljava/nio/MappedByteBuffer;",
		&Java_gnu_java_nio_channels_FileChannelImpl_mapImpl,
		0
	},
	{
		"gnu/java/nio/channels/FileChannelImpl",
		"lock",
		"(JJZZ)Z",
		&Java_gnu_java_nio_channels_FileChannelImpl_lock,
		0
	},

/* Native methods of gnu.java.nio.NIOServerSocket */
        {
		"gnu/java/nio/NIOServerSocket",
		"getPlainSocketImpl",
		"()Lgnu/java/net/PlainSocketImpl;",
		&Java_gnu_java_nio_NIOServerSocket_getPlainSocketImpl,
		0
	},

/* Native methods of gnu.java.nio.VMPipe */
        {
		"gnu/java/nio/VMPipe",
		"init",
		"(Lgnu/java/nio/PipeImpl;Ljava/nio/channels/spi/SelectorProvider;)V",
		&Java_gnu_java_nio_VMPipe_init,
		0
	},

/* Native methods of gnu.java.nio.VMSelector */
        {
		"gnu/java/nio/VMSelector",
		"select",
		"([I[I[IJ)I",
		&Java_gnu_java_nio_VMSelector_select,
		0
	},

/* Native methods of java.nio.Channels */
/*	  {
		"java/nio/channels/Channels",
		"newInputStream",
		"(Lgnu/java/nio/channels/FileChannelImpl;)Ljava/io/FileInputStream;",
		&JAmiga_java_nio_channels_Channels_newInputStream,
		NATIVE_METHOD_JAMIGASPECIAL
	},
	{
		"java/nio/channels/Channels",
		"newOutputStream",
		"(Lgnu/java/nio/channels/FileChannelImpl;)Ljava/io/FileOutputStream;",
		&JAmiga_java_nio_channels_Channels_newOutputStream,
		NATIVE_METHOD_JAMIGASPECIAL
	},
*/
/* Native methods of java.nio.DirectByteBufferImpl */
/*	  {
		"java/nio/DirectByteBufferImpl",
		"allocateImpl",
		"(I)Lgnu/classpath/RawData;",
		&JAmiga_java_nio_DirectByteBufferImpl_allocateImpl,
		NATIVE_METHOD_JAMIGASPECIAL
	},
	{
		"java/nio/DirectByteBufferImpl",
		"freeImpl",
		"(Lgnu/classpath/RawDate;)V",
		&JAmiga_java_nio_DirectByteBufferImpl_freeImpl,
		NATIVE_METHOD_JAMIGASPECIAL
	},
	{
		"java/nio/DirectByteBufferImpl",
		"getImpl",
		"(Lgnu/classpath/RawData;I)B",
		&JAmiga_java_nio_DirectByteBufferImpl_getImpl,
		NATIVE_METHOD_JAMIGASPECIAL
	},
	{
		"java/nio/DirectByteBufferImpl",
		"putImpl",
		"(Lgnu/classpath/RawData;IB)V",
		&JAmiga_java_nio_DirectByteBufferImpl_putImpl,
		NATIVE_METHOD_JAMIGASPECIAL
	},
	{
		"java/nio/DirectByteBufferImpl",
		"getImpl",
		"(Lgnu/classpath/RawData;I[BII)V",
		&JAmiga_java_nio_DirectByteBufferImpl_getImpl2,
		NATIVE_METHOD_JAMIGASPECIAL
	},
	{
		"java/nio/DirectByteBufferImpl",
		"shiftDown",
		"(Lgnu/classpath/RawData;III)V",
		&JAmiga_java_nio_DirectByteBufferImpl_shiftDown,
		NATIVE_METHOD_JAMIGASPECIAL
	},
	{
		"java/nio/DirectByteBufferImpl",
		"adjustAddress",
		"(Lgnu/classpath/RawData;I)Lgnu/classpath/RawData;",
		&JAmiga_java_nio_DirectByteBufferImpl_adjustAddress,
		NATIVE_METHOD_JAMIGASPECIAL
	},
*/
/* Native methods of java.nio.MappedByteBufferImpl */
/*	  {
		"java/nio/MappedByteBufferImpl",
		"unmapImpl",
		"()V",
		&JAmiga_java_nio_MappedByteBufferImpl_unmapImpl,
		NATIVE_METHOD_JAMIGASPECIAL
	},
	{
		"java/nio/MappedByteBufferImpl",
		"isLoadedImpl",
		"()Z",
		&JAmiga_java_nio_MappedByteBufferImpl_isLoadedImpl,
		NATIVE_METHOD_JAMIGASPECIAL
	},
	{
		"java/nio/MappedByteBufferImpl",
		"loadImpl",
		"()V",
		&JAmiga_java_nio_MappedByteBufferImpl_loadImpl,
		NATIVE_METHOD_JAMIGASPECIAL
	},
	{
		"java/nio/MappedByteBufferImpl",
		"forceImpl",
		"()V",
		&JAmiga_java_nio_MappedByteBufferImpl_forceImpl,
		NATIVE_METHOD_JAMIGASPECIAL
	},
*/
};

static struct JNINativeLibrary vmLibrary = {
	"javanio",
	1,
	sizeof(vmNativeMethodList) / sizeof(struct JNINativeMethod),
	vmNativeMethodList
};


