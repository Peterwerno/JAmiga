/*
 * File:    java-print/de_jamiga_print_Device.c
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
 * The native methods of de.jamiga.print.Device: a page of dots, or text, to
 * printer.device.
 *
 * Since OS 3.5 (V44) it asks for the rows of a page when it needs them, in
 * a task of its own (DRPA_SourceHook). Java draws them: the hook gives the
 * number of the row to the thread that prints, which waits in next(), and
 * waits itself until that has put a band of rows into our memory. So a page
 * needs no more memory than a band.
 *
 * Before, a page is several dumps without a form feed (strip()), of a
 * bitmap with 256 colours.
 */

#include <exec/types.h>
#include <exec/memory.h>
#include <exec/execbase.h>
#include <exec/errors.h>
#include <exec/semaphores.h>
#include <devices/printer.h>
#include <devices/prtbase.h>
#include <dos/dos.h>
#include <graphics/gfx.h>
#include <graphics/gfxbase.h>
#include <graphics/displayinfo.h>
#include <graphics/rastport.h>
#include <graphics/view.h>
#include <utility/hooks.h>
#include <utility/tagitem.h>

#include <proto/exec.h>
#include <proto/graphics.h>

#include "SDI_lib.h"
#include "de_jamiga_print_Device.h"

/* opened by the library */
extern struct ExecBase *SysBase;

/* What open() tells, see Device.java */
enum { INFO_ROWHOOK, INFO_XDPI, INFO_YDPI, INFO_WIDTH, INFO_HEIGHT, INFO_CLASS, INFO_COLORS,
	INFO_ROWS, INFO_PAPER, INFO_LINES, INFO_LEFT, INFO_TOP, INFO_WHOLE, INFO_MEMORY, INFO_SIZE };

/* Errors; those of printer.device are -100 and less, those of exec -200 */
#define ERROR_MEMORY	-1
#define ERROR_DEVICE	-2
#define ERROR_CANCEL	-3
#define ERROR_CLOSED	-4
#define DONE		-10
#define IO_ERROR(e)	((e) > 0 ? -100 - (e) : -200 + (e))

#define BREAKS		3	/* CTRL-E so often: the VM ends */

struct Printer {
	struct Printer	*next;
	APTR		owner;		/* the VM */
	struct MsgPort	*port;
	union {
		struct IOStdReq		io;
		struct IODRPReq		dump;
		struct IODRPTagsReq	tags;
		UBYTE			room[128];	/* for serial.device and others */
	} *request;
	struct PrinterData *data;	/* NULL: not open, or not printer.device */
	LONG		plain;		/* the device of a port is open */
	LONG		number;
	volatile LONG	sent;		/* the request is on its way */
	volatile LONG	cancelled;
	LONG		breaks;

	UWORD		oldFlags, oldAspect;	/* of the preferences */
	WORD		oldOffset;

	/* a page with the hook */
	struct Hook	hook;
	struct TagItem	list[4];
	struct Task	*thread;	/* of Java */
	ULONG		signal;		/* for it */
	struct Task	*volatile waiting;	/* printer.device, in the hook */
	volatile LONG	wanted;		/* this row */
	ULONG		*band;
	LONG		room;		/* longwords in it */
	LONG		width;
	volatile LONG	first, count;	/* rows in it */

	/* strips */
	struct Library	*gfx;
	struct ColorMap	*colors;
	struct BitMap	*bitmap;
	struct RastPort	port2;
	LONG		stripWidth, stripRows;
};

static struct SignalSemaphore lock;	/* for the list */
static struct Printer *printers;
static LONG numbers;

void PrintInit(void) {
	InitSemaphore(&lock);
	printers = NULL;
	numbers = 0;
}

static void Clear(void *data, LONG size) {
	UBYTE *p = data;

	while(size-- > 0) *p++ = 0;
}

/* What tells the programs apart that use this library at the same time */
static APTR Owner(JavaVM *vm) {
	return (*vm)->reserved2;
}

static struct Printer *Find(JNIEnv *env, jint number) {
	struct Printer *p;

	ObtainSemaphoreShared(&lock);
	for(p = printers; p && (p->number != number || p->owner != Owner((JavaVM *)(*env)->reserved0)); p = p->next);
	ReleaseSemaphore(&lock);
	return p;
}

/* --- open and close --- */

/* The hook goes on. Under Forbid(), and once: the task of printer.device uses
   this signal for other things, too */
static void Awake(struct Printer *p) {
	struct Task *task = p->waiting;

	p->waiting = NULL;
	if(task) Signal(task, SIGF_SINGLE);
}

/* The request is no longer needed. Without waiting for Java */
static void Finish(struct Printer *p) {
	if(!p->sent) return;
	p->cancelled = 1;
	Forbid();
	Awake(p);
	Permit();
	if(!CheckIO((struct IORequest *)p->request)) AbortIO((struct IORequest *)p->request);
	WaitIO((struct IORequest *)p->request);
	p->sent = 0;
}

static void FreeStrip(struct Printer *p) {
	struct GfxBase *GfxBase = (struct GfxBase *)p->gfx;

	if(p->bitmap) {
		WaitBlit();
		FreeBitMap(p->bitmap);
	}
	p->bitmap = NULL;
}

static void Free(struct Printer *p) {
	struct GfxBase *GfxBase = (struct GfxBase *)p->gfx;

	if(p->data) {
		Finish(p);
		p->data->pd_Preferences.PrintFlags = p->oldFlags;
		p->data->pd_Preferences.PrintAspect = p->oldAspect;
		p->data->pd_Preferences.PrintXOffset = p->oldOffset;
	}
	if(p->plain) Finish(p);
	if(p->data || p->plain) CloseDevice((struct IORequest *)p->request);
	FreeStrip(p);
	if(p->colors) FreeColorMap(p->colors);
	if(p->gfx) CloseLibrary(p->gfx);
	FreeVec(p->band);
	if(p->request) DeleteIORequest((struct IORequest *)p->request);
	if(p->port) DeleteMsgPort(p->port);
	FreeVec(p);
}

/* Sends the request and waits for it. Threads are not removed while they
   wait here; when the VM ends they get CTRL-E again and again */
static LONG Send(struct Printer *p) {
	ULONG got, mask = 1L << p->port->mp_SigBit;
	LONG breaks = 0;

	if(p->cancelled) return ERROR_CANCEL;
	p->request->io.io_Flags = 0;
	p->request->io.io_Error = 0;
	Forbid();
	SendIO((struct IORequest *)p->request);
	p->sent = 1;
	Permit();
	while(!CheckIO((struct IORequest *)p->request)) {
		got = Wait(mask | SIGBREAKF_CTRL_E);
		if((got & SIGBREAKF_CTRL_E) && ++breaks == BREAKS) {
			p->cancelled = 1;
			AbortIO((struct IORequest *)p->request);
		}
	}
	// (abort() must not find a request that is done)
	Forbid();
	p->sent = 0;
	Permit();
	WaitIO((struct IORequest *)p->request);
	if(breaks) Signal(FindTask(NULL), SIGBREAKF_CTRL_E);
	if(p->cancelled) return ERROR_CANCEL;
	return p->request->io.io_Error ? IO_ERROR(p->request->io.io_Error) : 0;
}

/* Tags of the driver. Without utility.library */
static LONG DriverTag(struct TagItem *tag, ULONG wanted, LONG otherwise) {
	while(tag) {
		if(tag->ti_Tag == wanted) return tag->ti_Data;
		if(tag->ti_Tag == TAG_DONE) break;
		if(tag->ti_Tag == TAG_MORE) tag = (struct TagItem *)tag->ti_Data;
		else tag += tag->ti_Tag == TAG_SKIP ? tag->ti_Data + 1 : 1;
	}
	return otherwise;
}

/* The colours: 6 * 6 * 6, then 40 greys */
#define STEPS		6
#define CUBE		(STEPS * STEPS * STEPS)
#define GREYS		(256 - CUBE)

static const UBYTE order[4][4] = {
	{ 0, 8, 2, 10 }, { 12, 4, 14, 6 }, { 3, 11, 1, 9 }, { 15, 7, 13, 5 }
};

/* The step of a value below 256, by the place on the paper */
static LONG Step(LONG value, LONG steps, LONG threshold) {
	LONG v = value * (steps - 1);
	LONG low = (v * 257 + 256) >> 16;	/* / 255 */

	return (v - low * 255) * 16 > threshold * 255 + 127 ? low + 1 : low;
}

static LONG Pen(ULONG rgb, LONG x, LONG y) {
	LONG r = (rgb >> 16) & 255, g = (rgb >> 8) & 255, b = rgb & 255, t;

	if(rgb == 0xFFFFFF) return CUBE - 1;
	if(!rgb) return 0;
	t = order[y & 3][x & 3];
	if(r == g && g == b) return CUBE + Step(r, GREYS, t);
	return (Step(r, STEPS, t) * STEPS + Step(g, STEPS, t)) * STEPS + Step(b, STEPS, t);
}

static void SetPen(struct GfxBase *GfxBase, struct ColorMap *map, LONG pen, ULONG r, ULONG g, ULONG b) {
	SetRGB32CM(map, pen, r * 0x01010101, g * 0x01010101, b * 0x01010101);
}

static LONG OpenStrip(struct Printer *p, LONG width, LONG rows) {
	struct GfxBase *GfxBase;
	LONG i;

	if(!p->gfx) p->gfx = OpenLibrary((STRPTR)"graphics.library", 39);
	GfxBase = (struct GfxBase *)p->gfx;
	if(!GfxBase) return ERROR_DEVICE;
	if(!p->colors) {
		p->colors = GetColorMap(256);
		if(!p->colors) return ERROR_MEMORY;
		for(i = 0; i < CUBE; i++)
			SetPen(GfxBase, p->colors, i, i / (STEPS * STEPS) * 51, i / STEPS % STEPS * 51, i % STEPS * 51);
		for(i = 0; i < GREYS; i++)
			SetPen(GfxBase, p->colors, CUBE + i, i * 255 / (GREYS - 1), i * 255 / (GREYS - 1), i * 255 / (GREYS - 1));
	}
	if(p->bitmap && p->stripWidth == width && p->stripRows >= rows) return 0;
	FreeStrip(p);
	p->bitmap = AllocBitMap(width, rows, 8, BMF_CLEAR, NULL);
	if(!p->bitmap) return ERROR_MEMORY;
	InitRastPort(&p->port2);
	p->port2.BitMap = p->bitmap;
	p->stripWidth = width;
	p->stripRows = rows;
	return 0;
}

/* Into the list; returns the number */
static LONG Append(JNIEnv *env, struct Printer *p) {
	p->owner = Owner((JavaVM *)(*env)->reserved0);
	ObtainSemaphore(&lock);
	p->number = ++numbers;
	p->next = printers;
	printers = p;
	ReleaseSemaphore(&lock);
	return p->number;
}

/* The port of a printer without printer.device, which would write commands of
   the driver around what we send */
JNIEXPORT jint JNICALL Java_de_jamiga_print_Device_port(JNIEnv *env, jclass clazz, jbyteArray device, jint unit, jint flags) {
	struct Printer *p = AllocVec(sizeof(struct Printer), MEMF_PUBLIC | MEMF_CLEAR);
	UBYTE name[64];
	LONG length = (*env)->GetArrayLength(env, device), error;

	if(!p) return ERROR_MEMORY;
	p->port = CreateMsgPort();
	if(p->port) p->request = CreateIORequest(p->port, sizeof(*p->request));
	if(!p->request) {
		Free(p);
		return ERROR_MEMORY;
	}
	if(length > 63) length = 63;
	(*env)->GetByteArrayRegion(env, device, 0, length, (jbyte *)name);
	name[length] = 0;
	error = OpenDevice(name, unit, (struct IORequest *)p->request, flags);
	if(error) {
		Free(p);
		// (above 0: parallel.device and serial.device are in use)
		return error == IOERR_OPENFAIL ? ERROR_DEVICE : IO_ERROR(error > 0 ? IOERR_UNITBUSY : error);
	}
	p->plain = 1;
	return Append(env, p);
}

/* Returns the number of the printer, or an error */
JNIEXPORT jint JNICALL Java_de_jamiga_print_Device_open(JNIEnv *env, jclass clazz, jint unit, jintArray info) {
	struct Printer *p = AllocVec(sizeof(struct Printer), MEMF_PUBLIC | MEMF_CLEAR);
	struct PrinterExtendedData *ped;
	struct IODRPReq *dump;
	struct TagItem *tags = NULL;
	jint values[INFO_SIZE];
	LONG error, version;

	if(!p) return ERROR_MEMORY;
	p->port = CreateMsgPort();
	if(p->port) p->request = CreateIORequest(p->port, sizeof(*p->request));
	if(!p->request) {
		Free(p);
		return ERROR_MEMORY;
	}
	error = OpenDevice((STRPTR)"printer.device", unit, (struct IORequest *)p->request, 0);
	if(error) {
		Free(p);
		return error > 0 ? IO_ERROR(error) : error == IOERR_OPENFAIL ? ERROR_DEVICE : IO_ERROR(error);
	}
	p->data = (struct PrinterData *)p->request->io.io_Device;
	ped = &p->data->pd_SegmentData->ps_PED;
	version = p->data->pd_Device.dd_Device.lib_Version;

	// Size and direction are our business, not that of the preferences
	p->oldFlags = p->data->pd_Preferences.PrintFlags;
	p->oldAspect = p->data->pd_Preferences.PrintAspect;
	p->oldOffset = p->data->pd_Preferences.PrintXOffset;
	p->data->pd_Preferences.PrintFlags &= ~(CENTER_IMAGE | INTEGER_SCALING | DIMENSIONS_MASK);
	p->data->pd_Preferences.PrintAspect = ASPECT_HORIZ;
	p->data->pd_Preferences.PrintXOffset = 0;

	// How many dots an inch and a page have is known after a dump only
	if(ped->ped_PrinterClass & PPCF_GFX) {
		error = OpenStrip(p, 16, 16);
		if(error) {
			Free(p);
			return error;
		}
		dump = &p->request->dump;
		dump->io_Command = PRD_DUMPRPORT;
		dump->io_RastPort = &p->port2;
		dump->io_ColorMap = p->colors;
		dump->io_Modes = 0;
		dump->io_SrcX = dump->io_SrcY = 0;
		dump->io_SrcWidth = dump->io_SrcHeight = 8;
		dump->io_DestCols = dump->io_DestRows = 8;
		dump->io_Special = SPECIAL_NOPRINT;
		Send(p);
	}

	Clear(values, sizeof(values));
	values[INFO_ROWHOOK] = version >= 44;
	values[INFO_XDPI] = ped->ped_XDotsInch;
	values[INFO_YDPI] = ped->ped_YDotsInch;
	values[INFO_WIDTH] = ped->ped_MaxXDots;
	values[INFO_HEIGHT] = ped->ped_MaxYDots;
	values[INFO_CLASS] = ped->ped_PrinterClass & PPC_COLORGFX;
	values[INFO_COLORS] = ped->ped_ColorClass;
	values[INFO_ROWS] = ped->ped_NumRows;
	values[INFO_PAPER] = p->data->pd_Preferences.PaperSize;
	values[INFO_LINES] = p->data->pd_Preferences.PaperLength * (p->data->pd_Preferences.PrintSpacing == EIGHT_LPI ? 6 : 8);	/* 1/48 inch */
	if(p->data->pd_SegmentData->ps_Version >= 44 && (ped->ped_PrinterClass & PPCF_EXTENDED)) tags = ped->ped_TagList;
	values[INFO_LEFT] = DriverTag(tags, PRTA_LeftBorder, -1);
	values[INFO_TOP] = DriverTag(tags, PRTA_TopBorder, -1);
	// AROS keeps the whole page in memory, twice, with 3 bytes for each dot
	Forbid();
	values[INFO_WHOLE] = FindName(&SysBase->LibList, (STRPTR)"aros.library") != NULL;
	Permit();
	values[INFO_MEMORY] = AvailMem(MEMF_ANY | MEMF_LARGEST);
	(*env)->SetIntArrayRegion(env, info, 0, INFO_SIZE, values);

	return Append(env, p);
}

/* As the driver calls itself */
JNIEXPORT jbyteArray JNICALL Java_de_jamiga_print_Device_name(JNIEnv *env, jclass clazz, jint number) {
	struct Printer *p = Find(env, number);
	jbyteArray result;
	STRPTR name;
	LONG length;

	name = p && p->data ? p->data->pd_SegmentData->ps_PED.ped_PrinterName : NULL;
	if(!name) name = (STRPTR)"";
	for(length = 0; name[length] && length < 80; length++);
	result = (*env)->NewByteArray(env, length);
	if(result) (*env)->SetByteArrayRegion(env, result, 0, length, (jbyte *)name);
	return result;
}

static void Remove1(struct Printer *p) {
	struct Printer **q;

	for(q = &printers; *q && *q != p; q = &(*q)->next);
	if(*q) *q = p->next;
}

JNIEXPORT void JNICALL Java_de_jamiga_print_Device_close(JNIEnv *env, jclass clazz, jint number) {
	struct Printer *p = Find(env, number);

	if(!p) return;
	ObtainSemaphore(&lock);
	Remove1(p);
	ReleaseSemaphore(&lock);
	Free(p);
}

/* A program ends; its threads are gone, perhaps in the middle of a page */
JNIEXPORT void JNICALL Java_de_jamiga_print_Device_unload(JavaVM *vm, void *reserved) {
	struct Printer *p;

	ObtainSemaphore(&lock);
	for(;;) {
		for(p = printers; p && p->owner != Owner(vm); p = p->next);
		if(!p) break;
		Remove1(p);
		// The answer comes to this task now. (The signal of the thread that
		// has opened it is not free here for sure)
		Forbid();
		p->port->mp_SigTask = FindTask(NULL);
		p->port->mp_SigBit = SIGB_SINGLE;
		p->thread = NULL;
		Permit();
		Free(p);
	}
	ReleaseSemaphore(&lock);
}

/* From any thread */
JNIEXPORT void JNICALL Java_de_jamiga_print_Device_abort(JNIEnv *env, jclass clazz, jint number) {
	struct Printer *p;

	ObtainSemaphore(&lock);
	for(p = printers; p && (p->number != number || p->owner != Owner((JavaVM *)(*env)->reserved0)); p = p->next);
	if(p) {
		p->cancelled = 1;
		Forbid();
		Awake(p);
		if(p->sent && !CheckIO((struct IORequest *)p->request)) AbortIO((struct IORequest *)p->request);
		Permit();
	}
	ReleaseSemaphore(&lock);
}

/* --- text --- */

/* raw: as it is, else printer.device translates the codes of ANSI */
JNIEXPORT jint JNICALL Java_de_jamiga_print_Device_write(JNIEnv *env, jclass clazz, jint number, jbyteArray data, jint length, jboolean raw) {
	struct Printer *p = Find(env, number);
	UBYTE *copy;
	LONG result;

	if(!p) return ERROR_CLOSED;
	if(length <= 0) return 0;
	copy = AllocVec(length, MEMF_PUBLIC);
	if(!copy) return ERROR_MEMORY;
	(*env)->GetByteArrayRegion(env, data, 0, length, (jbyte *)copy);
	p->request->io.io_Command = raw && !p->plain ? PRD_RAWWRITE : CMD_WRITE;
	p->request->io.io_Data = copy;
	p->request->io.io_Length = length;
	p->request->io.io_Offset = 0;
	result = Send(p);
	FreeVec(copy);
	return result;
}

/* --- a page, row by row --- */

static void Fill(ULONG *to, LONG count, const ULONG *from, LONG known) {
	for(; count > 0 && known > 0; count--, known--) *to++ = *from++;
	while(count-- > 0) *to++ = 0xFFFFFF;
}

/* Called by printer.device */
static SAVEDS ASM ULONG Rows(REG(a0, struct Hook *hook), REG(a2, APTR object), REG(a1, struct DRPSourceMsg *message)) {
	struct Printer *p = (struct Printer *)hook->h_Data;
	ULONG *to = message->buf;
	LONG y, end = message->y + message->height;
	LONG x = message->x > 0 ? message->x : 0;

	for(y = message->y; y < end; y++, to += message->width) {
		if(y < p->first || y >= p->first + p->count) {
			Forbid();
			// (when it is not in a task of its own, nobody could draw)
			if(!p->cancelled && p->thread && p->thread != FindTask(NULL)) {
				SetSignal(0L, SIGF_SINGLE);
				p->wanted = y;
				p->waiting = FindTask(NULL);
				Signal(p->thread, p->signal);
				// (this lets the other tasks run)
				while(p->waiting) Wait(SIGF_SINGLE);
			}
			Permit();
		}
		if(!p->cancelled && y >= p->first && y < p->first + p->count)
			Fill(to, message->width, p->band + (y - p->first) * p->width + x, p->width - x);
		else Fill(to, message->width, NULL, 0);
	}
	return 0;
}

/* Starts a page; next() has to be called until it returns less than 0. room:
   dots in a band */
JNIEXPORT jint JNICALL Java_de_jamiga_print_Device_begin(JNIEnv *env, jclass clazz, jint number, jint width, jint height, jint columns, jint rows, jint room, jboolean last) {
	struct Printer *p = Find(env, number);
	struct IODRPTagsReq *dump;

	if(!p) return ERROR_CLOSED;
	if(p->cancelled) return ERROR_CANCEL;
	if(room > p->room) {
		FreeVec(p->band);
		p->room = 0;
		p->band = AllocVec(room * 4, MEMF_PUBLIC);
		if(!p->band) return ERROR_MEMORY;
		p->room = room;
	}
#ifdef JA_NATIVE_PPC
	JaInitHook(&p->hook, Rows);
#else
	p->hook.h_Entry = (HOOKFUNC)Rows;
#endif
	p->hook.h_Data = p;
	p->list[0].ti_Tag = DRPA_SourceHook;
	p->list[0].ti_Data = (ULONG)&p->hook;
	p->list[1].ti_Tag = DRPA_AspectX;
	p->list[1].ti_Data = 1;
	p->list[2].ti_Tag = DRPA_AspectY;
	p->list[2].ti_Data = 1;
	p->list[3].ti_Tag = TAG_DONE;
	p->thread = FindTask(NULL);
	p->signal = 1L << p->port->mp_SigBit;
	p->waiting = NULL;
	p->wanted = -1;
	p->width = width;
	p->first = p->count = 0;
	p->breaks = 0;

	dump = &p->request->tags;
	dump->io_Command = PRD_DUMPRPORTTAGS;
	dump->io_Flags = 0;
	dump->io_Error = 0;
	// (AROS looks into it, but does not draw there)
	dump->io_RastPort = &p->port2;
	dump->io_ColorMap = NULL;
	dump->io_Modes = INVALID_ID;
	dump->io_SrcX = dump->io_SrcY = 0;
	dump->io_SrcWidth = width;
	dump->io_SrcHeight = height;
	dump->io_DestCols = columns;
	dump->io_DestRows = rows;
	dump->io_Special = last ? 0 : SPECIAL_NOFORMFEED;
	dump->io_TagList = p->list;
	Forbid();
	SendIO((struct IORequest *)dump);
	p->sent = 1;
	Permit();
	return 0;
}

/* Gives the rows that were wanted, and returns which are needed next, DONE
   after the last, or an error */
JNIEXPORT jint JNICALL Java_de_jamiga_print_Device_next(JNIEnv *env, jclass clazz, jint number, jintArray rows, jint first, jint count, jint width) {
	struct Printer *p = Find(env, number);
	ULONG mask;
	LONG result;

	if(!p) return ERROR_CLOSED;
	if(!p->sent) return DONE;
	mask = p->signal | SIGBREAKF_CTRL_E;
	if(count > 0 && count * width <= p->room) {
		(*env)->GetIntArrayRegion(env, rows, 0, count * width, (jint *)p->band);
		Forbid();
		p->first = first;
		p->count = count;
		p->wanted = -1;
		Awake(p);
		Permit();
	}
	for(;;) {
		if(CheckIO((struct IORequest *)p->request)) {
			Forbid();
			p->sent = 0;
			Permit();
			WaitIO((struct IORequest *)p->request);
			result = p->cancelled ? ERROR_CANCEL : p->request->io.io_Error ? IO_ERROR(p->request->io.io_Error) : DONE;
			break;
		}
		if(p->wanted >= 0 && !p->cancelled) return p->wanted;
		if((Wait(mask) & SIGBREAKF_CTRL_E) && ++p->breaks == BREAKS) {
			p->cancelled = 1;
			Forbid();
			Awake(p);
			if(!CheckIO((struct IORequest *)p->request)) AbortIO((struct IORequest *)p->request);
			Permit();
		}
	}
	if(p->breaks) Signal(FindTask(NULL), SIGBREAKF_CTRL_E);
	return result;
}

/* --- a page in strips --- */

/* One dump with these rows. columns, rows2: its size on the paper; more: the
   page goes on after it; again: it is not the first of the page */
JNIEXPORT jint JNICALL Java_de_jamiga_print_Device_strip(JNIEnv *env, jclass clazz, jint number, jintArray data, jint width, jint rows, jint columns, jboolean more, jboolean again) {
	struct Printer *p = Find(env, number);
	struct IODRPReq *dump;
	UBYTE *planes[8];
	ULONG *line;
	LONG result, x, y, i, pen, bytes;
	ULONG bits[8];

	if(!p) return ERROR_CLOSED;
	result = OpenStrip(p, width, rows);
	if(result) return result;
	line = AllocVec(width * 4, MEMF_PUBLIC);
	if(!line) return ERROR_MEMORY;
	for(i = 0; i < 8; i++) planes[i] = p->bitmap->Planes[i];
	bytes = p->bitmap->BytesPerRow;
	for(y = 0; y < rows; y++) {
		(*env)->GetIntArrayRegion(env, data, y * width, width, (jint *)line);
		for(i = 0; i < 8; i++) bits[i] = 0;
		for(x = 0; x < width; x++) {
			pen = Pen(line[x] & 0xFFFFFF, x, y);
			for(i = 0; i < 8; i++) bits[i] = (bits[i] << 1) | ((pen >> i) & 1);
			if((x & 7) == 7 || x == width - 1)
				for(i = 0; i < 8; i++) planes[i][x >> 3] = bits[i] << (7 - (x & 7));
		}
		for(i = 0; i < 8; i++) planes[i] += bytes;
	}
	FreeVec(line);
	dump = &p->request->dump;
	dump->io_Command = PRD_DUMPRPORT;
	dump->io_RastPort = &p->port2;
	dump->io_ColorMap = p->colors;
	dump->io_Modes = 0;
	dump->io_SrcX = dump->io_SrcY = 0;
	dump->io_SrcWidth = width;
	dump->io_SrcHeight = rows;
	dump->io_DestCols = columns;
	dump->io_DestRows = rows;
	dump->io_Special = (more ? SPECIAL_NOFORMFEED : 0) | (again ? SPECIAL_TRUSTME : 0);
	return Send(p);
}
