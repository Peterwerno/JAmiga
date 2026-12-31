/*
 * File:    gui/jamint/jamint.c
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
 * de.jamiga.intuition
 */

#include "config.h"
#include "natives.h"
#include "jni.h"
#include "jamint.h"

#include <exec/types.h>
#include <exec/libraries.h>
#include <exec/resident.h>
#include <dos/dos.h>

#include <proto/exec.h>
#include <proto/dos.h>
#include <proto/intuition.h>
#include <proto/graphics.h>

#if (JA_TARGETOS==JA_AMIGAOS4)
#include <exec/emulation.h>
#endif

#include <stdarg.h>
#include <stdio.h>
#include <ctype.h>

#include "SDI_lib.h"
#include "SDI_stdarg.h"

#include "de_jamiga_int_Window.h"
#include "de_jamiga_int_Screen.h"
#include "de_jamiga_int_RastPort.h"
#include "de_jamiga_int_ViewPort.h"
#include "de_jamiga_int_Gadget.h"
#include "de_jamiga_int_Menu.h"
#include "de_jamiga_int_Font.h"
#include "de_jamiga_int_FileReq.h"
#include "de_jamiga_int_BitMap.h"
#include "de_jamiga_int_Clip.h"
#include "de_jamiga_int_Input.h"

#define VERSION		1
#define REVISION		0
#define DATE			"20.02.2005"
#define VERS			"jamintl.library 0.12"
#define VSTRING		"jamint.library 1.0 (20.02.2005)\r\n"
#define VERSTAG		"\0$VER: jamint.library 1.0 (20.02.2005)"

#ifndef JA_LINK_STATIC
// (in a program with everything inside, src/libs.c does all this)

static const char UserLibName[] = "jamint.library";
static const char UserLibID[]   = "\0$VER: jamint.library 1.0 (20.02.05)";

#if (JA_TARGETOS == JA_MORPHOS) || defined(__NOLIBBASE__)
struct DOSBase *DOSBase = NULL;
struct ExecBase *SysBase = NULL;
struct IntuitionBase *IntuitionBase = NULL;
struct GfxBase *GfxBase = NULL;
struct Library *LayersBase = NULL;
struct GadToolsBase *GadToolsBase = NULL;
struct DiskfontBase *DiskfontBase = NULL;
extern struct Library *WorkbenchBase;	/* de_jamiga_int_Window.c */
#endif

/*
 * Below the public library functions will be defined
 */

// Prototypes:
LIBPROTO(GetLibraryContent, struct JNINativeLibrary *);

// Create the libvector.
#define libvector LFUNC_FAS(GetLibraryContent)

// this is for AOS 4.0 to generate special library interface *
void JamintCloseAllFonts(void);

#if (JA_TARGETOS == JA_AMIGAOS4)

LIBPROTO(GetLibraryContent, struct JNINativeLibrary *) {
	return GetLibraryContent();
}

#endif /* JA_TARGETOS == JA_AMIGAOS4 */

#endif /* JA_LINK_STATIC */

/*
 * For characters that ISO 8859-1 does not have: the one that looks most like
 * them, '?' if there is none. The same table as in classpath/de/jamiga/io/Latin.java
 */
unsigned char JamintChar(jchar c) {
	static const char letters[] =
		"AaAaAaCcCcCcCcDdDdEeEeEeEeEeGgGgGgGgHhHhIiIiIiIiIiIiJjKkkLlLlLlL"
		"lLlNnNnNnnNnOoOoOoOoRrRrRrSsSsSsSsTtTtTtUuUuUuUuUuUuWwYyYZzZzZzs";
	static const struct {
		unsigned short c;
		unsigned char like;
	} others[] = {
		{ 0x218, 0x53 }, { 0x219, 0x73 }, { 0x21a, 0x54 }, { 0x21b, 0x74 }, { 0x2010, 0x2d }, { 0x2011, 0x2d }, { 0x2012, 0x2d }, { 0x2013, 0x2d }, { 0x2014, 0x2d }, { 0x2015, 0x2d }, { 0x2018, 0x27 }, { 0x2019, 0x27 }, { 0x201a, 0x2c }, { 0x201c, 0x22 }, { 0x201d, 0x22 }, { 0x201e, 0x22 }, { 0x2022, 0xb7 }, { 0x2026, 0x2e }, { 0x202f, 0x20 }, { 0x2039, 0x3c }, { 0x203a, 0x3e }, { 0x20ac, 0xa4 }, { 0x2212, 0x2d }, { 0x2248, 0x7e }, { 0x2260, 0x23 }
	};
	int i;
	if(c < 0x100) return (unsigned char)c;
	if(c < 0x180) return letters[c - 0x100];
	for(i = 0; i < (int)(sizeof(others) / sizeof(others[0])); i++) {
		if(others[i].c == c) return others[i].like;
	}
	return '?';
}

/*
 * A Java String as a C string in the Amiga's character set (ISO 8859-1).
 * GetStringUTFChars() turned umlauts into two wrong characters each.
 */
char *JamintLatin1(JNIEnv *env, jstring str) {
	int i, length = str ? (*env)->GetStringLength(env, str) : 0;
	const jchar *chars = str ? (*env)->GetStringChars(env, str, NULL) : NULL;
	char *result;

	if(!chars) length = 0;
	result = AllocVec(length + 1, MEMF_PUBLIC);
	if(result) {
		for(i=0; i<length; i++) result[i] = (char)JamintChar(chars[i]);
		result[length] = 0;
	}
	if(chars) (*env)->ReleaseStringChars(env, str, chars);
	return result;
}

#ifndef JA_LINK_STATIC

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
        IntuitionBase = (struct IntuitionBase *)OpenLibrary("intuition.library", 0);
        GfxBase = (struct GfxBase *)OpenLibrary("graphics.library", 0);
        LayersBase = OpenLibrary("layers.library", 0);
        GadToolsBase = (struct GadToolsBase *)OpenLibrary("gadtools.library", 0);
        DiskfontBase = (struct DiskfontBase *)OpenLibrary("diskfont.library", 0);
	JamintInitBitMaps();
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

        if(IntuitionBase) CloseLibrary((struct Library *)IntuitionBase);
        if(GfxBase) CloseLibrary((struct Library *)GfxBase);
        if(LayersBase) CloseLibrary(LayersBase);
        if(GadToolsBase) CloseLibrary((struct Library *)GadToolsBase);
        if(DiskfontBase) CloseLibrary((struct Library *)DiskfontBase);
        if(WorkbenchBase) CloseLibrary(WorkbenchBase);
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
		JamintFreeBitMaps();
		JamintFreeClip();
		JamintCloseAllFonts();
		JamintFreePointers();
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

#endif /* JA_LINK_STATIC */

static struct JNINativeMethod vmNativeMethodList[] = {
/* Native methods of de.jamiga.intuition.Window */
    {
	"de/jamiga/intuition/Window",
	"openWindow",
	"()I",
	&Java_de_jamiga_intuition_Window_openWindow,
        0
    },
    {
        "de/jamiga/intuition/Window",
        "closeWindow",
        "(I)V",
        &Java_de_jamiga_intuition_Window_closeWindow,
        0
    },
    {
        "de/jamiga/intuition/Window",
        "getMessagePort",
        "(I)Lde/jamiga/msg/MessagePort;",
        &Java_de_jamiga_intuition_Window_getMessagePort,
        0
    },
    {
        "de/jamiga/intuition/Window",
        "nativeSetMessagePort",
        "(ILde/jamiga/msg/MessagePort;)V",
        &Java_de_jamiga_intuition_Window_nativeSetMessagePort,
        0
    },
    {
        "de/jamiga/intuition/Window",
        "nativeGetRastPort",
        "(I)Lde/jamiga/intuition/RastPort;",
        &Java_de_jamiga_intuition_Window_nativeGetRastPort,
        0
    },
    {
        "de/jamiga/intuition/Window",
        "nativeGetViewPort",
        "(I)Lde/jamiga/intuition/ViewPort;",
        &Java_de_jamiga_intuition_Window_nativeGetViewPort,
        0
    },
    {
        "de/jamiga/intuition/Window",
        "nativeSetEvents",
        "(II)V",
        &Java_de_jamiga_intuition_Window_nativeSetEvents,
        0
    },
    {
        "de/jamiga/intuition/Window",
        "nativeUpdateCoordinates",
        "(I)V",
        &Java_de_jamiga_intuition_Window_nativeUpdateCoordinates,
        0
    },
    {
        "de/jamiga/intuition/Window",
        "nativeBeginRefresh",
        "(I)V",
        &Java_de_jamiga_intuition_Window_nativeBeginRefresh,
        0
    },
    {
        "de/jamiga/intuition/Window",
        "nativeEndRefresh",
        "(I)V",
        &Java_de_jamiga_intuition_Window_nativeEndRefresh,
        0
    },
    {
        "de/jamiga/intuition/Window",
        "nativeToFront",
        "(I)V",
        &Java_de_jamiga_intuition_Window_nativeToFront,
        0
    },
    {
        "de/jamiga/intuition/Window",
        "nativeToBack",
        "(I)V",
        &Java_de_jamiga_intuition_Window_nativeToBack,
        0
    },
    {
        "de/jamiga/intuition/Window",
        "nativeSetWindowSize",
        "(IIIII)V",
        &Java_de_jamiga_intuition_Window_nativeSetWindowSize,
        0
    },
    {
        "de/jamiga/intuition/Window",
        "nativeAddGadget",
        "(II)V",
        &Java_de_jamiga_intuition_Window_nativeAddGadget,
        0
    },
    {
        "de/jamiga/intuition/Window",
        "nativeRemoveGadget",
        "(II)V",
        &Java_de_jamiga_intuition_Window_nativeRemoveGadget,
        0
    },
    {
        "de/jamiga/intuition/Window",
        "nativeSetWindowLimits",
        "(IIIII)V",
        &Java_de_jamiga_intuition_Window_nativeSetWindowLimits,
        0
    },
    {
        "de/jamiga/intuition/Window",
        "nativeSetTitle",
        "(IILjava/lang/String;)I",
        &Java_de_jamiga_intuition_Window_nativeSetTitle,
        0
    },

/* Native methods of de.jamiga.intuition.Screen */
    {
        "de/jamiga/intuition/Screen",
        "obtainWorkbenchScreen",
        "()V",
        &Java_de_jamiga_intuition_Screen_obtainWorkbenchScreen,
        0
    },
    {
        "de/jamiga/intuition/Screen",
        "openScreen",
        "()I",
        &Java_de_jamiga_intuition_Screen_openScreen,
        0
    },
    {
        "de/jamiga/intuition/Screen",
        "closeScreen",
        "(I)V",
        &Java_de_jamiga_intuition_Screen_closeScreen,
        0
    },
    {
        "de/jamiga/intuition/Screen",
        "nativeGetRastPort",
        "(I)Lde/jamiga/intuition/RastPort;",
        &Java_de_jamiga_intuition_Screen_nativeGetRastPort,
        0
    },
    {
        "de/jamiga/intuition/Screen",
        "nativeGetViewPort",
        "(I)Lde/jamiga/intuition/ViewPort;",
        &Java_de_jamiga_intuition_Screen_nativeGetViewPort,
        0
    },
    {
        "de/jamiga/intuition/Screen",
        "nativeDisplayBeep",
        "(I)V",
        &Java_de_jamiga_intuition_Screen_nativeDisplayBeep,
        0
    },
    {
        "de/jamiga/intuition/Screen",
        "nativeGetVisualInfo",
        "(I)I",
        &Java_de_jamiga_intuition_Screen_nativeGetVisualInfo,
        0
    },
    {
        "de/jamiga/intuition/Screen",
        "nativeFreeVisualInfo",
        "(I)V",
        &Java_de_jamiga_intuition_Screen_nativeFreeVisualInfo,
        0
    },

/* Native methods of de.jamiga.intuition.RastPort */
    {
        "de/jamiga/intuition/RastPort",
        "nativeSetColor",
        "(II)V",
        &Java_de_jamiga_intuition_RastPort_nativeSetColor,
        0
    },
    {
        "de/jamiga/intuition/RastPort",
        "nativeMove",
        "(III)V",
        &Java_de_jamiga_intuition_RastPort_nativeMove,
        0
    },
    {
        "de/jamiga/intuition/RastPort",
        "nativeDraw",
        "(III)V",
        &Java_de_jamiga_intuition_RastPort_nativeDraw,
        0
    },
    {
        "de/jamiga/intuition/RastPort",
        "nativePolyDraw",
        "(I[II)V",
        &Java_de_jamiga_intuition_RastPort_nativePolyDraw,
        0
    },
    {
        "de/jamiga/intuition/RastPort",
        "nativeEraseRect",
        "(IIIII)V",
        &Java_de_jamiga_intuition_RastPort_nativeEraseRect,
        0
    },
    {
        "de/jamiga/intuition/RastPort",
        "nativeFlood",
        "(III)V",
        &Java_de_jamiga_intuition_RastPort_nativeFlood,
        0
    },
    {
        "de/jamiga/intuition/RastPort",
        "nativeRectFill",
        "(IIIII)V",
        &Java_de_jamiga_intuition_RastPort_nativeRectFill,
        0
    },
    {
        "de/jamiga/intuition/RastPort",
        "nativeDrawEllipse",
        "(IIIII)V",
        &Java_de_jamiga_intuition_RastPort_nativeDrawEllipse,
        0
    },
    {
        "de/jamiga/intuition/RastPort",
        "nativeDrawString",
        "(ILjava/lang/String;II)V",
        &Java_de_jamiga_intuition_RastPort_nativeDrawString,
        0
    },
    {
        "de/jamiga/intuition/RastPort",
        "nativeSetXor",
        "(II)V",
        &Java_de_jamiga_intuition_RastPort_nativeSetXor,
        0
    },
    {
        "de/jamiga/intuition/RastPort",
        "nativeDrawStyled",
        "(IIILjava/lang/String;II)V",
        &Java_de_jamiga_intuition_RastPort_nativeDrawStyled,
        0
    },
    {
        "de/jamiga/intuition/Font",
        "nativeGetStyle",
        "(I)I",
        &Java_de_jamiga_intuition_Font_nativeGetStyle,
        0
    },
    {
        "de/jamiga/intuition/RastPort",
        "nativeSetFont",
        "(II)V",
        &Java_de_jamiga_intuition_RastPort_nativeSetFont,
        0
    },
    {
        "de/jamiga/intuition/RastPort",
        "nativeReleaseAreaBuffer",
        "(I)V",
        &Java_de_jamiga_intuition_RastPort_nativeReleaseAreaBuffer,
        0
    },
    {
        "de/jamiga/intuition/RastPort",
        "nativeAreaInit",
        "(II)I",
        &Java_de_jamiga_intuition_RastPort_nativeAreaInit,
        0
    },
    {
        "de/jamiga/intuition/RastPort",
        "nativeAreaMove",
        "(III)V",
        &Java_de_jamiga_intuition_RastPort_nativeAreaMove,
        0
    },
    {
        "de/jamiga/intuition/RastPort",
        "nativeAreaDraw",
        "(III)V",
        &Java_de_jamiga_intuition_RastPort_nativeAreaDraw,
        0
    },
    {
        "de/jamiga/intuition/RastPort",
        "nativeAreaEllipse",
        "(IIIII)V",
        &Java_de_jamiga_intuition_RastPort_nativeAreaEllipse,
        0
    },
    {
        "de/jamiga/intuition/RastPort",
        "nativeAreaEnd",
        "(I)V",
        &Java_de_jamiga_intuition_RastPort_nativeAreaEnd,
        0
    },

/* Native methods of de.jamiga.intuition.ViewPort */
    {
        "de/jamiga/intuition/ViewPort",
        "nativeGetPen",
        "(IIII)Lde/jamiga/intuition/Pen;",
        &Java_de_jamiga_intuition_ViewPort_nativeGetPen,
        0
    },

/* Native methods of de.jamiga.intuition.Gadget */
    {
        "de/jamiga/intuition/Gadget",
        "nativeCreateGadget",
        "(II)I",
        &Java_de_jamiga_intuition_Gadget_nativeCreateGadget,
        0
    },
    {
        "de/jamiga/intuition/Gadget",
        "nativeDeleteGadget",
        "(I)V",
        &Java_de_jamiga_intuition_Gadget_nativeDeleteGadget,
        0
    },
    {
        "de/jamiga/intuition/Gadget",
        "nativeDisable",
        "(II)V",
        &Java_de_jamiga_intuition_Gadget_nativeDisable,
        0
    },
    {
        "de/jamiga/intuition/Gadget",
        "nativeEnable",
        "(II)V",
        &Java_de_jamiga_intuition_Gadget_nativeEnable,
        0
    },

/* Native methods of de.jamiga.intuition.Menu */
    {
        "de/jamiga/intuition/Menu",
        "nativeShowMenu",
        "(II)I",
        &Java_de_jamiga_intuition_Menu_nativeShowMenu,
        0
    },
    {
        "de/jamiga/intuition/Menu",
        "nativeRemoveMenu",
        "(II)V",
        &Java_de_jamiga_intuition_Menu_nativeRemoveMenu,
        0
    },

/* Native methods of de.jamiga.intuition.Font */
    {
        "de/jamiga/intuition/Font",
        "nativeGetAvailableFonts",
        "(I)[Lde/jamiga/intuition/Font;",
        &Java_de_jamiga_intuition_Font_nativeGetAvailableFonts,
        0
    },
    {
        "de/jamiga/intuition/Font",
        "nativeOpenFont",
        "(Ljava/lang/String;III)I",
        &Java_de_jamiga_intuition_Font_nativeOpenFont,
        0
    },
    {
        "de/jamiga/intuition/Font",
        "nativeOpenDiskFont",
        "(Ljava/lang/String;III)I",
        &Java_de_jamiga_intuition_Font_nativeOpenDiskFont,
        0
    },
    {
        "de/jamiga/intuition/Font",
        "nativeCloseFont",
        "(I)V",
        &Java_de_jamiga_intuition_Font_nativeCloseFont,
        0
    },

/* AWT controls, menus: clipping, ghosting, font sizes, pens */
    {
        "de/jamiga/intuition/Window",
        "nativeActivate",
        "(I)V",
        &Java_de_jamiga_intuition_Window_nativeActivate,
        0
    },
    {
        "de/jamiga/intuition/Menu",
        "nativeSetItem",
        "(IIIZZ)V",
        &Java_de_jamiga_intuition_Menu_nativeSetItem,
        0
    },
    {
        "de/jamiga/intuition/Menu",
        "nativeNextSelect",
        "(II)I",
        &Java_de_jamiga_intuition_Menu_nativeNextSelect,
        0
    },
    {
        "de/jamiga/intuition/RastPort",
        "nativeSetClip",
        "(IIIII)V",
        &Java_de_jamiga_intuition_RastPort_nativeSetClip,
        0
    },
    {
        "de/jamiga/intuition/RastPort",
        "nativeScroll",
        "(IIIIIII)V",
        &Java_de_jamiga_intuition_RastPort_nativeScroll,
        0
    },
    {
        "de/jamiga/intuition/RastPort",
        "nativePaint",
        "(I[II[Ljava/lang/String;)V",
        &Java_de_jamiga_intuition_RastPort_nativePaint,
        0
    },
    {
        "de/jamiga/intuition/Font",
        "nativeMetrics",
        "(I[I)V",
        &Java_de_jamiga_intuition_Font_nativeMetrics,
        0
    },
    {
        "de/jamiga/intuition/Screen",
        "nativeGetDrawPens",
        "(I[I)V",
        &Java_de_jamiga_intuition_Screen_nativeGetDrawPens,
        0
    },
    {
        "de/jamiga/intuition/Screen",
        "nativeGetBorders",
        "(I[I)V",
        &Java_de_jamiga_intuition_Screen_nativeGetBorders,
        0
    },

/* File requester, popup menus */
    {
        "de/jamiga/intuition/FileRequester",
        "nativeCreate",
        "(Ljava/lang/String;Ljava/lang/String;Ljava/lang/String;ZZII)I",
        &Java_de_jamiga_intuition_FileRequester_nativeCreate,
        0
    },
    {
        "de/jamiga/intuition/FileRequester",
        "nativeRequest",
        "(I)Z",
        &Java_de_jamiga_intuition_FileRequester_nativeRequest,
        0
    },
    {
        "de/jamiga/intuition/FileRequester",
        "nativeResult",
        "(IZ)Ljava/lang/String;",
        &Java_de_jamiga_intuition_FileRequester_nativeResult,
        0
    },
    {
        "de/jamiga/intuition/FileRequester",
        "nativeAbort",
        "(I)V",
        &Java_de_jamiga_intuition_FileRequester_nativeAbort,
        0
    },
    {
        "de/jamiga/intuition/FileRequester",
        "nativeFree",
        "(I)V",
        &Java_de_jamiga_intuition_FileRequester_nativeFree,
        0
    },
    {
        "de/jamiga/intuition/Window",
        "nativeSharePort",
        "(III)V",
        &Java_de_jamiga_intuition_Window_nativeSharePort,
        0
    },
    {
        "de/jamiga/intuition/Window",
        "nativeUnsharePort",
        "(I)V",
        &Java_de_jamiga_intuition_Window_nativeUnsharePort,
        0
    },
    {
        "de/jamiga/intuition/Window",
        "nativeCreatePointer",
        "([I)I",
        &Java_de_jamiga_intuition_Window_nativeCreatePointer,
        0
    },
    {
        "de/jamiga/intuition/Window",
        "nativeSetPointer",
        "(IIIII)V",
        &Java_de_jamiga_intuition_Window_nativeSetPointer,
        0
    },
    {
        "de/jamiga/intuition/Window",
        "nativeWindowAt",
        "(III)I",
        &Java_de_jamiga_intuition_Window_nativeWindowAt,
        0
    },
    {
        "de/jamiga/intuition/Window",
        "nativeAcceptIcons",
        "(I)I",
        &Java_de_jamiga_intuition_Window_nativeAcceptIcons,
        0
    },
    {
        "de/jamiga/intuition/Window",
        "nativeRefuseIcons",
        "(I)V",
        &Java_de_jamiga_intuition_Window_nativeRefuseIcons,
        0
    },
    {
        "de/jamiga/intuition/Window",
        "nativeGetIcons",
        "(I[I)[Ljava/lang/String;",
        &Java_de_jamiga_intuition_Window_nativeGetIcons,
        0
    },
    {
        "de/jamiga/intuition/Window",
        "nativeTrapRightButton",
        "(IZ)V",
        &Java_de_jamiga_intuition_Window_nativeTrapRightButton,
        0
    },
    {
        "de/jamiga/intuition/RastPort",
        "nativeCopy",
        "(IIIIIII)V",
        &Java_de_jamiga_intuition_RastPort_nativeCopy,
        0
    },
/* Native methods of de.jamiga.intuition.BitMap and Clip */
    {
        "de/jamiga/intuition/BitMap",
        "nativeCreate",
        "(II)I",
        &Java_de_jamiga_intuition_BitMap_nativeCreate,
        0
    },
    {
        "de/jamiga/intuition/BitMap",
        "nativeCreateOffscreen",
        "(IIZ)I",
        &Java_de_jamiga_intuition_BitMap_nativeCreateOffscreen,
        0
    },
    {
        "de/jamiga/intuition/BitMap",
        "nativeFree",
        "(I)V",
        &Java_de_jamiga_intuition_BitMap_nativeFree,
        0
    },
    {
        "de/jamiga/intuition/BitMap",
        "nativeRastPort",
        "(IZ)I",
        &Java_de_jamiga_intuition_BitMap_nativeRastPort,
        0
    },
    {
        "de/jamiga/intuition/BitMap",
        "nativeSize",
        "([BI[I)Z",
        &Java_de_jamiga_intuition_BitMap_nativeSize,
        0
    },
    {
        "de/jamiga/intuition/BitMap",
        "nativeDecode",
        "(I[BIZ[I)I",
        &Java_de_jamiga_intuition_BitMap_nativeDecode,
        0
    },
    {
        "de/jamiga/intuition/BitMap",
        "nativeDecodePixels",
        "([BI[III)Z",
        &Java_de_jamiga_intuition_BitMap_nativeDecodePixels,
        0
    },
    {
        "de/jamiga/intuition/BitMap",
        "nativeDecodeBytes",
        "([BI[B[I)I",
        &Java_de_jamiga_intuition_BitMap_nativeDecodeBytes,
        0
    },
    {
        "de/jamiga/intuition/BitMap",
        "nativeAvailable",
        "()I",
        &Java_de_jamiga_intuition_BitMap_nativeAvailable,
        0
    },
    {
        "de/jamiga/intuition/BitMap",
        "nativeFrames",
        "([BI[I)I",
        &Java_de_jamiga_intuition_BitMap_nativeFrames,
        0
    },
    {
        "de/jamiga/intuition/BitMap",
        "nativeNextFrame",
        "([BI[I[I[III)I",
        &Java_de_jamiga_intuition_BitMap_nativeNextFrame,
        0
    },
    {
        "de/jamiga/intuition/BitMap",
        "nativeCopy",
        "(II)Z",
        &Java_de_jamiga_intuition_BitMap_nativeCopy,
        0
    },
    {
        "de/jamiga/intuition/BitMap",
        "nativeStart",
        "(IIIZ)Z",
        &Java_de_jamiga_intuition_BitMap_nativeStart,
        0
    },
    {
        "de/jamiga/intuition/BitMap",
        "nativeFinish",
        "(I)V",
        &Java_de_jamiga_intuition_BitMap_nativeFinish,
        0
    },
    {
        "de/jamiga/intuition/BitMap",
        "nativePixels",
        "(IIIII[I[B[III)V",
        &Java_de_jamiga_intuition_BitMap_nativePixels,
        0
    },
    {
        "de/jamiga/intuition/BitMap",
        "nativeDraw",
        "(IIIIIIIII)V",
        &Java_de_jamiga_intuition_BitMap_nativeDraw,
        0
    },
    {
        "de/jamiga/intuition/BitMap",
        "nativeDrawScaled",
        "(II[II)V",
        &Java_de_jamiga_intuition_BitMap_nativeDrawScaled,
        0
    },
    {
        "de/jamiga/intuition/BitMap",
        "nativeGetPixels",
        "(I[I)Z",
        &Java_de_jamiga_intuition_BitMap_nativeGetPixels,
        0
    },
    {
        "de/jamiga/intuition/BitMap",
        "nativeTrueColour",
        "()Z",
        &Java_de_jamiga_intuition_BitMap_nativeTrueColour,
        0
    },
    {
        "de/jamiga/intuition/BitMap",
        "nativeScreenColours",
        "([I)I",
        &Java_de_jamiga_intuition_BitMap_nativeScreenColours,
        0
    },
    {
        "de/jamiga/intuition/Clip",
        "nativeWrite",
        "(Ljava/lang/String;)I",
        &Java_de_jamiga_intuition_Clip_nativeWrite,
        0
    },
    {
        "de/jamiga/intuition/Clip",
        "nativeCurrent",
        "()I",
        &Java_de_jamiga_intuition_Clip_nativeCurrent,
        0
    },
    {
        "de/jamiga/intuition/Clip",
        "nativeRead",
        "()Ljava/lang/String;",
        &Java_de_jamiga_intuition_Clip_nativeRead,
        0
    },
    {
        "de/jamiga/intuition/Input",
        "nativeMove",
        "(III)Z",
        &Java_de_jamiga_intuition_Input_nativeMove,
        0
    },
    {
        "de/jamiga/intuition/Input",
        "nativeSend",
        "(ZII)Z",
        &Java_de_jamiga_intuition_Input_nativeSend,
        0
    },
    {
        "de/jamiga/intuition/Input",
        "nativeFindKey",
        "(I)I",
        &Java_de_jamiga_intuition_Input_nativeFindKey,
        0
    },
    {
        "de/jamiga/intuition/Input",
        "nativePending",
        "(I)Z",
        &Java_de_jamiga_intuition_Input_nativePending,
        0
    },
    {
        "de/jamiga/intuition/Input",
        "nativeReadScreen",
        "(IIII[I)Z",
        &Java_de_jamiga_intuition_Input_nativeReadScreen,
        0
    },
};

struct JNINativeLibrary vmLibrary = {
	"jamint",
	1,
	sizeof(vmNativeMethodList) / sizeof(struct JNINativeMethod),
	vmNativeMethodList
};


