/*
 * File:    ppc/native.c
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
 * What the native versions for AmigaOS 4 and MorphOS have instead of the
 * separate libraries of the 68k version: the bases of the system's
 * libraries, and a few functions (native.h)
 */

#include <exec/libraries.h>
#include <exec/memory.h>
#include <utility/hooks.h>
#include <graphics/gfxbase.h>
#include <intuition/intuitionbase.h>

#ifdef __amigaos4__
#undef ReadTaskContext
#endif

#undef malloc
#undef calloc
#undef realloc
#undef free
#undef strdup

struct IntuitionBase *IntuitionBase = NULL;
struct GfxBase *GfxBase = NULL;
struct Library *LayersBase = NULL;
struct Library *GadToolsBase = NULL;
struct Library *DiskfontBase = NULL;

/* --- memory --- */

/* The size is in front of the block, for realloc() */
#define BLOCK_HEAD	16

void *JaMalloc(size_t size) {
	char *block = size < 0x7fffff00 ? AllocVec(size + BLOCK_HEAD, MEMF_ANY) : NULL;

	if(!block) return NULL;
	*(size_t *)block = size;
	return block + BLOCK_HEAD;
}

void *JaCalloc(size_t count, size_t size) {
	void *memory = size && count > 0x7fffff00 / size ? NULL : JaMalloc(count * size);

	return memory ? memset(memory, 0, count * size) : NULL;
}

void JaFree(void *memory) {
	if(memory) FreeVec((char *)memory - BLOCK_HEAD);
}

void *JaRealloc(void *old, size_t size) {
	void *memory;
	size_t before;

	if(!old) return JaMalloc(size);
	memory = JaMalloc(size);
	if(!memory) return NULL;
	before = *(size_t *)((char *)old - BLOCK_HEAD);
	memcpy(memory, old, before < size ? before : size);
	JaFree(old);
	return memory;
}

char *JaStrdup(const char *text) {
	char *copy = JaMalloc(strlen(text) + 1);

	return copy ? strcpy(copy, text) : NULL;
}

#ifdef __amigaos4__

void *JaAllocAligned(ULONG size) {
	return AllocVecTags(size, AVT_Type, MEMF_SHARED, AVT_Alignment, size, AVT_ClearWithValue, 0, TAG_END);
}

void JaFreeAligned(void *memory, ULONG size) {
	FreeVec(memory);
}

/* --- interfaces --- */

struct IntuitionIFace *IIntuition = NULL;
struct GraphicsIFace *IGraphics = NULL;
struct LayersIFace *ILayers = NULL;
struct GadToolsIFace *IGadTools = NULL;
struct DiskfontIFace *IDiskfont = NULL;
struct AslIFace *IAsl = NULL;
struct KeymapIFace *IKeymap = NULL;
struct LocaleIFace *ILocale = NULL;
struct WorkbenchIFace *IWorkbench = NULL;
struct CyberGfxIFace *ICyberGfx = NULL;
struct TimerIFace *ITimer = NULL;
static struct DebugIFace *debug = NULL;

/* The interface of a library is got once and dropped when nobody has the
   library open any more */
static struct Known {
	const char *name;
	struct Interface **interface;
	int uses;
} known[] = {
	{ "intuition.library", (struct Interface **)&IIntuition, 0 },
	{ "graphics.library", (struct Interface **)&IGraphics, 0 },
	{ "layers.library", (struct Interface **)&ILayers, 0 },
	{ "gadtools.library", (struct Interface **)&IGadTools, 0 },
	{ "diskfont.library", (struct Interface **)&IDiskfont, 0 },
	{ "asl.library", (struct Interface **)&IAsl, 0 },
	{ "keymap.library", (struct Interface **)&IKeymap, 0 },
	{ "locale.library", (struct Interface **)&ILocale, 0 },
	{ "workbench.library", (struct Interface **)&IWorkbench, 0 },
	{ "cybergraphics.library", (struct Interface **)&ICyberGfx, 0 },
	{ NULL, NULL, 0 }
};

static struct Known *FindKnown(const char *name) {
	struct Known *k;

	for(k = known; k->name; k++) if(!strcmp(k->name, name)) return k;
	return NULL;
}

/* Every program and thread has a base and an interface of its own for this
   one: the calls find the interface with the base */
static const char socketName[] = "bsdsocket.library";

struct SocketIFace *JaSocketInterface(struct Library *base) {
	struct Interface *interface = GetInterface(base, "main", 1, NULL);

	// (JaOpenLibrary() keeps it)
	DropInterface(interface);
	return (struct SocketIFace *)interface;
}

struct Library *JaOpenLibrary(CONST_STRPTR name, ULONG version) {
	struct Known *k = FindKnown((const char *)name);
	struct Library *base = OpenLibrary(name, version);
	int ok;

	if(base && !strcmp((const char *)name, socketName) && !GetInterface(base, "main", 1, NULL)) {
		CloseLibrary(base);
		return NULL;
	}
	if(!base || !k) return base;
	Forbid();
	if(!*k->interface) *k->interface = GetInterface(base, "main", 1, NULL);
	ok = *k->interface != NULL;
	if(ok) k->uses++;
	Permit();
	if(ok) return base;
	CloseLibrary(base);
	return NULL;
}

void JaCloseLibrary(struct Library *base) {
	struct Known *k = base ? FindKnown(base->lib_Node.ln_Name) : NULL;

	if(k) {
		Forbid();
		if(--k->uses == 0) {
			DropInterface(*k->interface);
			*k->interface = NULL;
		}
		Permit();
	}
	else if(base && !strcmp(base->lib_Node.ln_Name, socketName))
		DropInterface((struct Interface *)JaSocketInterface(base));
	CloseLibrary(base);
}

/* timer.device is in the Kickstart and stays there, and so does this */
void JaOpenedDevice(CONST_STRPTR name, struct IORequest *io) {
	if(ITimer || strcmp((const char *)name, "timer.device")) return;
	ITimer = (struct TimerIFace *)GetInterface((struct Library *)io->io_Device, "main", 1, NULL);
}

void *JaTaskRegisters(struct Task *task, unsigned long *registers) {
	struct ExceptionContext context;

	memset(&context, 0, sizeof(context));
	if(!debug) debug = (struct DebugIFace *)GetInterface((struct Library *)SysBase, "debug", 1, NULL);
	if(!debug) return NULL;
	debug->ReadTaskContext(task, &context, RTCF_GENERAL);
	memcpy(registers, context.gpr, 32 * sizeof(unsigned long));
	return (void *)context.gpr[1];
}

void JaInitHook(struct Hook *hook, void *function) {
	hook->h_Entry = (HOOKFUNC)function;
	hook->h_SubEntry = NULL;
}

#else /* MorphOS */

#include <emul/emulinterface.h>
#include <emul/emulregs.h>
#include <exec/tasks.h>

void *JaAllocAligned(ULONG size) {
	return AllocMemAligned(size, MEMF_PUBLIC | MEMF_CLEAR, size, 0);
}

void JaFreeAligned(void *memory, ULONG size) {
	FreeMem(memory, size);
}

char *JaStackLower(struct Task *task) {
	ULONG lower = 0;

	NewGetTaskAttrsA(task, &lower, sizeof(lower), TASKINFOTYPE_SPLOWER, NULL);
	return (char *)lower;
}

char *JaStackUpper(struct Task *task) {
	ULONG upper = 0;

	NewGetTaskAttrsA(task, &upper, sizeof(upper), TASKINFOTYPE_SPUPPER, NULL);
	return (char *)upper;
}

void *JaTaskRegisters(struct Task *task, unsigned long *registers) {
	// (without the tags the system tells nothing)
	struct TagItem tags[] = { { TASKINFOTAG_REGSTART, 0 }, { TASKINFOTAG_REGCOUNT, 32 }, { TAG_DONE, 0 } };

	if(!NewGetTaskAttrsA(task, registers, 32 * sizeof(unsigned long), TASKINFOTYPE_PPC_GPR, tags)) return NULL;
	return (void *)registers[1];
}

/* The system calls hooks as 68k functions */
static ULONG CallHook(void) {
	struct Hook *hook = (struct Hook *)REG_A0;

	return ((ULONG (*)(struct Hook *, APTR, APTR))hook->h_SubEntry)(hook, (APTR)REG_A2, (APTR)REG_A1);
}

static const struct EmulLibEntry callHook = { TRAP_LIB, 0, (void (*)(void))CallHook };

void JaInitHook(struct Hook *hook, void *function) {
	hook->h_Entry = (HOOKFUNC)&callHook;
	hook->h_SubEntry = (HOOKFUNC)function;
}

#endif
