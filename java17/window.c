/*
 * File:    java17/window.c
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
 * Windows of Intuition for java.awt: the native half of
 * sun.awt.amiga.Intuition. All windows send their messages to one port, which
 * the thread of the toolkit reads. Java draws into memory (draw.c); what has
 * changed there the same thread copies to the windows, a moment later, so
 * that many small drawings become one copy.
 */

#include "draw.h"
#include "threads.h"
#include <intuition/intuition.h>
#include <intuition/intuitionbase.h>
#include <intuition/pointerclass.h>
#include <graphics/gfxbase.h>
#include <libraries/asl.h>
#include <libraries/gadtools.h>
#include <devices/clipboard.h>
#include <devices/input.h>
#include <devices/inputevent.h>
#include <devices/timer.h>
#include <workbench/startup.h>
#include <workbench/workbench.h>
#include <proto/intuition.h>
#include <proto/graphics.h>
#include <proto/layers.h>
#include <proto/gadtools.h>
#include <proto/asl.h>
#include <proto/keymap.h>
#include <proto/wb.h>
#include <proto/cybergraphics.h>
#include <cybergraphx/cybergraphics.h>

extern struct IntuitionBase *IntuitionBase;
extern struct GfxBase *GfxBase;
extern struct Library *LayersBase;
extern struct Library *CyberGfxBase, *AslBase, *GadToolsBase, *WorkbenchBase;
struct Library *KeymapBase;

/* jamiga/jamint/truecolour.c */
void JamintInitTrueColour(void);
BOOL JamintHasTrueColour(void);
void JamintWritePixels(struct RastPort *rp, int x, int y, int w, int h, ULONG *pixels, ULONG rowBytes);
JNIEXPORT jint JNICALL Java_de_jamiga_intuition_Window_nativeCreatePointer(JNIEnv *env, jclass clazz, jintArray rows);
BOOL JamintReadPixels(struct RastPort *rp, int x, int y, int w, int h, ULONG *out);

/* Those of Intuition.java */
enum { EVENT_NOTHING, EVENT_CLOSE, EVENT_SHAPE, EVENT_ACTIVE, EVENT_INACTIVE, EVENT_BUTTON, EVENT_MOVE, EVENT_KEY, EVENT_WHEEL, EVENT_ICONIFY, EVENT_RESTORE, EVENT_MENU, EVENT_ICONS };
#define TITLED 1
#define RESIZABLE 2
#define LOOK_ACTIVE 4
#define ON_TOP 8

struct Win {
	struct Win *next;
	struct Window *window;
	struct Surface *surface;
	char *title;
	struct Menu *menu;
	struct NewMenu *items;	/* with the texts, which the menu goes on using */
	APTR visual;
	Object *pointer;	/* a picture of the program */
	APTR picture;		/* its pixels */
	struct AppWindow *app;	/* icons can be dropped on it */
	long x, y, width, height;	/* as Java knows them */
	int moved;		/* tell Java about them */
	int ready;		/* Java wants events */
	int active, check;	/* does Java know that it is active? */
	int look;
};

static struct Win *windows;
static struct SignalSemaphore lock;	/* of the list, and what the windows show */
static struct MsgPort *port;		/* of all windows */
static struct MsgPort *iconPort;	/* for the Workbench */
static struct AppMessage *dropped;	/* from there, for icons() */
static struct Task *reader;		/* the thread of the toolkit */
static ULONG wakeSignal, dirtySignal;
static struct MsgPort *timerPort;
static struct timerequest *timer;
static int timing, awake;
static int borderSizes[4][4];		/* by look; 0: not known yet */

static NATIVE(Begin) {
	BYTE a = AllocSignal(-1), b = AllocSignal(-1);

	InitSemaphore(&lock);
	JamintInitTrueColour();
	JamintHasTrueColour();
	port = CreateMsgPort();
	iconPort = CreateMsgPort();
	timerPort = CreateMsgPort();
	if(timerPort) timer = (struct timerequest *)CreateIORequest(timerPort, sizeof(struct timerequest));
	if(a < 0 || b < 0 || !port || !timer || OpenDevice("timer.device", UNIT_MICROHZ, (struct IORequest *)timer, 0)) {
		RaiseException(env, "java/lang/OutOfMemoryError", "windows");
		return;
	}
	wakeSignal = 1UL << a;
	dirtySignal = 1UL << b;
	reader = FindTask(NULL);
}

static void WakeReader(void) {
	awake = 1;
	if(reader) Signal(reader, wakeSignal);
}

static NATIVE(Wake) { WakeReader(); }

/*
 * The screen
 */

static NATIVE(ScreenInfo) {
	jint *v = ELEMENTS(ARG(0));
	struct Screen *s;

	// It opens intuition.library and the others, and closes them at the end
	RegisterLibrary((JavaVM *)(*env)->reserved0, "jamint.library");
	if(!IntuitionBase || !GfxBase || !LayersBase || !GadToolsBase || !(s = LockPubScreen(NULL))) return;
	v[0] = s->Width;
	v[1] = s->Height;
	v[2] = GetBitMapAttr(s->RastPort.BitMap, BMA_DEPTH);
	v[3] = s->BarHeight + 1;
	{
		struct Preferences p;

		memset(&p, 0, sizeof(p));
		GetPrefs(&p, sizeof(p));
		v[4] = ((ULONG *)&p.DoubleClick)[0] * 1000 + ((ULONG *)&p.DoubleClick)[1] / 1000;
		if(v[4] < 100 || v[4] > 5000) v[4] = 500;
	}
	UnlockPubScreen(NULL, s);
}

/* borders(int look, int[]) */
static NATIVE(Borders) {
	int look = ARG(0) & (TITLED | RESIZABLE), *known = borderSizes[look], i;
	jint *v = ELEMENTS(ARG(1));

	if((look & TITLED) && !known[1]) {
		// Before the first window: what the screen says
		struct Screen *s = LockPubScreen(NULL);

		if(s) {
			v[0] = s->WBorLeft;
			v[1] = s->WBorTop + s->Font->ta_YSize + 1;
			v[2] = s->WBorRight;
			v[3] = look & RESIZABLE ? 18 : s->WBorBottom;
			UnlockPubScreen(NULL, s);
			return;
		}
	}
	for(i = 0; i < 4; i++) v[i] = known[i];
}

/*
 * Windows
 */

static char *Copy(JNIEnv *env, jobject bytes) {
	long n = bytes ? LENGTH(bytes) : 0;
	char *s = malloc(n + 1);

	if(s) {
		if(n) memcpy(s, ELEMENTS(bytes), n);
		s[n] = 0;
	}
	return s;
}

#define EVENTS (IDCMP_CLOSEWINDOW | IDCMP_NEWSIZE | IDCMP_CHANGEWINDOW | IDCMP_ACTIVEWINDOW | IDCMP_INACTIVEWINDOW | \
	IDCMP_MOUSEBUTTONS | IDCMP_MOUSEMOVE | IDCMP_RAWKEY | IDCMP_MENUPICK)
#ifdef __amigaos4__
#define MORE_EVENTS IDCMP_EXTENDEDMOUSE
#else
#define MORE_EVENTS 0
#endif

/* open(byte[] title, int x, int y, int width, int height, int look) */
static NATIVE(OpenIt) {
	struct Win *w = calloc(1, sizeof(struct Win));
	int look = ARG(5), i;
	struct TagItem tags[24], *t = tags;
	struct Screen *s = LockPubScreen(NULL);
	long width = ARG(3), height = ARG(4), x = ARG(1), y = ARG(2);

	if(!w || !s || !port) {
		if(s) UnlockPubScreen(NULL, s);
		free(w);
		RESULTLONG(0);
		return;
	}
	w->title = Copy(env, OBJ(0));
	w->look = look;
	if(width < 1) width = 1;
	if(height < 1) height = 1;
#define TAG(tag, value) (t->ti_Tag = (tag), t++->ti_Data = (ULONG)(value))
	TAG(WA_PubScreen, s);
	TAG(WA_Left, x < 0 ? 0 : x);
	TAG(WA_Top, y < 0 ? 0 : y);
	TAG(WA_Width, width < s->Width ? width : s->Width);
	TAG(WA_Height, height < s->Height ? height : s->Height);
	TAG(WA_AutoAdjust, TRUE);
	TAG(WA_ReportMouse, TRUE);
	TAG(WA_RMBTrap, TRUE);
	TAG(WA_SmartRefresh, TRUE);
	TAG(WA_NoCareRefresh, TRUE);
	TAG(WA_NewLookMenus, TRUE);
	TAG(WA_Activate, (look & LOOK_ACTIVE) != 0);
	if(look & TITLED) {
		TAG(WA_Title, w->title);
		TAG(WA_DragBar, TRUE);
		TAG(WA_DepthGadget, TRUE);
		TAG(WA_CloseGadget, TRUE);
		if(look & RESIZABLE) {
			TAG(WA_SizeGadget, TRUE);
			TAG(WA_SizeBBottom, TRUE);
			TAG(WA_MaxWidth, ~0);
			TAG(WA_MaxHeight, ~0);
		}
	} else TAG(WA_Borderless, TRUE);
	if(look & ON_TOP) {
#ifdef __amigaos4__
		TAG(WA_StayTop, TRUE);
#elif defined(__MORPHOS__)
		TAG(WA_FrontWindow, TRUE);
#endif
	}
	t->ti_Tag = TAG_DONE;
	w->window = OpenWindowTagList(NULL, tags);
	UnlockPubScreen(NULL, s);
	if(!w->window) {
		free(w->title);
		free(w);
		RESULTLONG(0);
		return;
	}
	i = look & (TITLED | RESIZABLE);
	borderSizes[i][0] = w->window->BorderLeft;
	borderSizes[i][1] = w->window->BorderTop;
	borderSizes[i][2] = w->window->BorderRight;
	borderSizes[i][3] = w->window->BorderBottom;
	w->x = x;
	w->y = y;
	w->width = ARG(3);
	w->height = ARG(4);
	ObtainSemaphore(&lock);
	w->next = windows;
	windows = w;
	w->window->UserPort = port;
	ReleaseSemaphore(&lock);
	ModifyIDCMP(w->window, EVENTS | MORE_EVENTS);
	RESULTLONG((unsigned long)w);
}

/* Any of them may be closed already: is it still there? Obtains the lock */
static struct Win *Find(unsigned long window) {
	struct Win *w;

	ObtainSemaphore(&lock);
	for(w = windows; w; w = w->next) if((unsigned long)w == window) return w;
	ReleaseSemaphore(&lock);
	return NULL;
}
#define WINDOW Find(ARG(1))
#define DONE ReleaseSemaphore(&lock)

static void FreePointer(struct Win *w) {
	if(w->pointer) DisposeObject(w->pointer);
	free(w->picture);
	w->pointer = NULL;
	w->picture = NULL;
}

static void DropMenu(struct Win *w) {
	if(!w->menu) return;
	ClearMenuStrip(w->window);
	FreeMenus(w->menu);
	free(w->items);
	w->menu = NULL;
	w->items = NULL;
}

static void ReplyIcons(void) {
	if(dropped) ReplyMsg((struct Message *)dropped);
	dropped = NULL;
}

/* (also those that wait already) */
static void RefuseIcons(struct Win *w) {
	struct Node *node, *next;

	if(!w->app) return;
	RemoveAppWindow(w->app);
	w->app = NULL;
	if(dropped && (struct Win *)dropped->am_UserData == w) ReplyIcons();
	Forbid();
	for(node = iconPort->mp_MsgList.lh_Head; (next = node->ln_Succ); node = next) {
		if((struct Win *)((struct AppMessage *)node)->am_UserData != w) continue;
		Remove(node);
		ReplyMsg((struct Message *)node);
	}
	Permit();
}

static void CloseWin(struct Win *w) {
	struct Win **p;
	struct Node *node, *next;

	RefuseIcons(w);
	for(p = &windows; *p != w; p = &(*p)->next);
	*p = w->next;
	if(w->surface) w->surface->watched = 0;
	DropMenu(w);
	if(w->visual) FreeVisualInfo(w->visual);
	Forbid();
	for(node = port->mp_MsgList.lh_Head; (next = node->ln_Succ); node = next) {
		if(((struct IntuiMessage *)node)->IDCMPWindow != w->window) continue;
		Remove(node);
		ReplyMsg((struct Message *)node);
	}
	w->window->UserPort = NULL;
	ModifyIDCMP(w->window, 0);
	Permit();
	CloseWindow(w->window);
	FreePointer(w);
	free(w->title);
	free(w);
}

static NATIVE(CloseIt) {
	struct Win *w = WINDOW;

	if(!w) return;
	CloseWin(w);
	DONE;
}

/* ready(long window): what has happened since it was opened comes as events now */
static NATIVE(Ready) {
	struct Win *w = WINDOW;

	if(!w) return;
	w->ready = w->moved = w->check = 1;
	DONE;
	WakeReader();
}

static NATIVE(SetTitle) {
	struct Win *w = WINDOW;
	char *old, *title;

	if(!w) return;
	if((w->look & TITLED) && (title = Copy(env, OBJ(2)))) {
		old = w->title;
		w->title = title;
		SetWindowTitles(w->window, title, (CONST_STRPTR)~0);
		free(old);
	}
	DONE;
}

static NATIVE(SetShape) {
	struct Win *w = WINDOW;
	struct Screen *s;
	long x = ARG(2), y = ARG(3), width = ARG(4), height = ARG(5);

	if(!w) return;
	s = w->window->WScreen;
	if(width < 1) width = 1;
	if(height < 1) height = 1;
	if(width > s->Width) width = s->Width;
	if(height > s->Height) height = s->Height;
	if(x + width > s->Width) x = s->Width - width;
	if(y + height > s->Height) y = s->Height - height;
	if(x < 0) x = 0;
	if(y < 0) y = 0;
	// Java knows it when Intuition has done it
	w->x = ARG(2);
	w->y = ARG(3);
	w->width = ARG(4);
	w->height = ARG(5);
	ChangeWindowBox(w->window, x, y, width, height);
	if(x == w->window->LeftEdge && y == w->window->TopEdge && width == w->window->Width && height == w->window->Height) w->moved = 1;
	w->x = -32000;
	DONE;
	WakeReader();
}

static NATIVE(SetLimits) {
	struct Win *w = WINDOW;
	long minWidth = ARG(2), minHeight = ARG(3), maxWidth = ARG(4), maxHeight = ARG(5);

	if(!w) return;
#define UPTO(v, most) ((v) < 1 ? 1 : (v) > (most) ? (most) : (v))
	WindowLimits(w->window, UPTO(minWidth, 32000), UPTO(minHeight, 32000), maxWidth > 32000 ? ~0 : UPTO(maxWidth, 32000), maxHeight > 32000 ? ~0 : UPTO(maxHeight, 32000));
	DONE;
}

static NATIVE(ToFront) {
	struct Win *w = WINDOW;
	if(!w) return;
	WindowToFront(w->window);
	DONE;
}

static NATIVE(ToBack) {
	struct Win *w = WINDOW;
	if(!w) return;
	WindowToBack(w->window);
	DONE;
}

static NATIVE(Activate) {
	struct Win *w = WINDOW;
	if(!w) return;
	ActivateWindow(w->window);
	DONE;
}

/* at(int x, int y): the one of ours that is in front there */
static NATIVE(At) {
	struct Win *w;
	struct Layer *layer;
	struct Window *found = NULL;

	ObtainSemaphore(&lock);
	if(windows) {
		struct Layer_Info *info = &windows->window->WScreen->LayerInfo;

		LockLayerInfo(info);
		layer = WhichLayer(info, ARG(0), ARG(1));
		if(layer) found = (struct Window *)layer->Window;
		UnlockLayerInfo(info);
	}
	for(w = windows; w; w = w->next) if(w->window == found) break;
	ReleaseSemaphore(&lock);
	RESULTLONG((unsigned long)w);
}

/*
 * Menus
 */

/* setMenus(long window, byte[][] texts, int[] values) */
static NATIVE(SetMenus) {
	struct Win *w = WINDOW;
	struct NewMenu *items = NULL;
	char *keys, *texts;
	jobject *text;
	const jint *v;
	long count, i, size;
	struct TagItem none[] = { { TAG_DONE, 0 } }, look[] = { { GTMN_NewLookMenus, TRUE }, { TAG_DONE, 0 } };

	if(!w) return;
	DropMenu(w);
	count = OBJ(2) && OBJ(3) ? LENGTH(ARG(2)) : 0;
	if(count) {
		text = ELEMENTS(ARG(2));
		v = ELEMENTS(ARG(3));
		size = 0;
		for(i = 0; i < count; i++) size += 1 + (text[i] ? LENGTH(text[i]) : 0);
		items = calloc(1, (count + 1) * sizeof(struct NewMenu) + 2 * count + size);
	}
	if(items) {
		keys = (char *)(items + count + 1);
		texts = keys + 2 * count;
		for(i = 0; i < count; i++, v += 3) {
			struct NewMenu *m = &items[i];

			m->nm_Type = v[0] == 0 ? NM_TITLE : v[0] == 1 ? NM_ITEM : NM_SUB;
			if(text[i]) {
				m->nm_Label = texts;
				memcpy(texts, ELEMENTS(text[i]), LENGTH(text[i]));
				texts += LENGTH(text[i]) + 1;
			} else m->nm_Label = NM_BARLABEL;
			if(v[1] && v[1] < 256) {
				keys[2 * i] = v[1];
				m->nm_CommKey = &keys[2 * i];
			}
			if(v[2] & 1) m->nm_Flags |= v[0] ? NM_ITEMDISABLED : NM_MENUDISABLED;
			if(v[2] & 2) m->nm_Flags |= CHECKIT;
			if(v[2] & 4) m->nm_Flags |= CHECKED;
			m->nm_UserData = (APTR)(i + 1);
		}
		items[count].nm_Type = NM_END;
		if(!w->visual) w->visual = GetVisualInfoA(w->window->WScreen, none);
		if(w->visual) w->menu = CreateMenusA(items, none);
		if(w->menu) {
			if(LayoutMenusA(w->menu, w->visual, look)) SetMenuStrip(w->window, w->menu);
			else {
				FreeMenus(w->menu);
				w->menu = NULL;
			}
		}
		if(w->menu) w->items = items;
		else free(items);
	}
	// The right button is for the menus only if there are some
	Forbid();
	if(w->menu) w->window->Flags &= ~WFLG_RMBTRAP;
	else w->window->Flags |= WFLG_RMBTRAP;
	Permit();
	DONE;
}

/* rightButton(long window, boolean ours) */
static NATIVE(RightButton) {
	struct Win *w = WINDOW;

	if(!w) return;
	Forbid();
	if(ARG(2)) w->window->Flags |= WFLG_RMBTRAP;
	else if(w->menu) w->window->Flags &= ~WFLG_RMBTRAP;
	Permit();
	DONE;
}

/*
 * The pointer
 */

static void UsePointer(struct Win *w, ULONG tag, ULONG value) {
	struct TagItem tags[] = { { tag, value }, { TAG_DONE, 0 } };

	SetWindowPointerA(w->window, tags);
	FreePointer(w);
}

/* For the numbers of java.awt.Cursor: 0 the usual one, 1 cross, 2 text, 3
   wait, 4 to 11 the sides (SW, SE, NW, NE, N, S, W, E), 12 hand, 13 move */
#ifdef __amigaos4__
static const UBYTE types[] = {
	POINTERTYPE_NORMAL, POINTERTYPE_CROSS, POINTERTYPE_TEXT, POINTERTYPE_BUSY,
	POINTERTYPE_SOUTHWESTRESIZE, POINTERTYPE_SOUTHEASTRESIZE, POINTERTYPE_NORTHWESTRESIZE, POINTERTYPE_NORTHEASTRESIZE,
	POINTERTYPE_NORTHRESIZE, POINTERTYPE_SOUTHRESIZE, POINTERTYPE_WESTRESIZE, POINTERTYPE_EASTRESIZE,
	POINTERTYPE_LINK, POINTERTYPE_SCROLLALL
};
#define NO_POINTER POINTERTYPE_NONE
#elif defined(__MORPHOS__)
static const UBYTE types[] = {
	POINTERTYPE_NORMAL, POINTERTYPE_AIMING, POINTERTYPE_SELECTTEXT, POINTERTYPE_BUSY,
	POINTERTYPE_DIAGONALRESIZE2, POINTERTYPE_DIAGONALRESIZE1, POINTERTYPE_DIAGONALRESIZE1, POINTERTYPE_DIAGONALRESIZE2,
	POINTERTYPE_VERTICALRESIZE, POINTERTYPE_VERTICALRESIZE, POINTERTYPE_HORIZONTALRESIZE, POINTERTYPE_HORIZONTALRESIZE,
	POINTERTYPE_SELECTLINK, POINTERTYPE_MOVE
};
#define NO_POINTER POINTERTYPE_INVISIBLE
#endif

#ifdef JA_NATIVE_PPC

static NATIVE(SetPointerType) {
	struct Win *w = WINDOW;
	long type = ARG(2);

	if(!w) return;
	if(type < 0 || type >= COUNT(types)) type = 0;
	UsePointer(w, WA_PointerType, types[type]);
	DONE;
}
#else
/* AmigaOS 3 only has the usual pointer and the one that waits */
#define WA_PointerType TAG_IGNORE
#define NO_POINTER 0
#define POINTERTYPE_AIMING 0

static NATIVE(SetPointerType) {
	struct Win *w = WINDOW;

	if(!w) return;
	UsePointer(w, WA_BusyPointer, ARG(2) == 3);
	DONE;
}
#endif

/* setPicture(long window, int[] argb, int width, int height, int hotX, int hotY) */
static NATIVE(SetPicture) {
	struct Win *w = WINDOW;
	long width = ARG(3), height = ARG(4), size = width * height * 4;

	if(!w) return;
	if(!OBJ(2)) UsePointer(w, WA_PointerType, NO_POINTER);
#ifdef __amigaos4__
	else if(width > 0 && height > 0 && LENGTH(ARG(2)) * 4 >= size) {
		ULONG *pixels = malloc(size);
		Object *pointer = NULL;

		if(pixels) {
			struct TagItem tags[] = {
				{ POINTERA_ImageData, (ULONG)pixels }, { POINTERA_Width, width }, { POINTERA_Height, height },
				{ POINTERA_XOffset, -(long)ARG(5) }, { POINTERA_YOffset, -(long)ARG(6) },
				{ POINTERA_XResolution, POINTERXRESN_SCREENRES }, { POINTERA_YResolution, POINTERYRESN_SCREENRES }, { TAG_DONE, 0 }
			};

			memcpy(pixels, ELEMENTS(ARG(2)), size);
			pointer = IIntuition->NewObjectA(NULL, "pointerclass", tags);
		}
		if(pointer) {
			UsePointer(w, WA_Pointer, (ULONG)pointer);
			w->pointer = pointer;
			w->picture = pixels;
		} else free(pixels);
	}
#else
	else {
		// (MorphOS has no pictures with colours in memory)
		(void)size;
		UsePointer(w, WA_PointerType, POINTERTYPE_AIMING);
	}
#endif
	DONE;
}

/* sprite(int[] rows): for SetPointer(), which all systems have */
static NATIVE(Sprite) { RESULT(Java_de_jamiga_intuition_Window_nativeCreatePointer(env, NULL, OBJ(0))); }

/* setSprite(long window, int sprite, int height) */
static NATIVE(SetSprite) {
	struct Win *w = WINDOW;

	if(!w) return;
	// (the hardware starts a pixel later)
	SetPointer(w->window, (UWORD *)ARG(2), ARG(3), 16, -1, 0);
	FreePointer(w);
	DONE;
}

/*
 * Icons that the user drops on a window
 */

/* takeIcons(long window, boolean takes) */
static NATIVE(TakeIcons) {
	struct Win *w;

	if(ARG(2) && !WorkbenchBase) WorkbenchBase = OpenLibrary("workbench.library", 37);
	if(!WorkbenchBase || !iconPort || !(w = WINDOW)) return;
	if(!ARG(2)) RefuseIcons(w);
	// (NULL if the window is not on the screen of the Workbench)
	else if(!w->app) w->app = AddAppWindowA(0, (ULONG)w, w->window, iconPort, NULL);
	DONE;
}

/* Another message of the Workbench */
static int NextIcons(jint *e) {
	struct AppMessage *msg;

	if(!iconPort) return 0;
	while((msg = (struct AppMessage *)GetMsg(iconPort))) {
		struct Win *w;

		ReplyIcons();
		for(w = windows; w && w != (struct Win *)msg->am_UserData; w = w->next);
		if(!w || !w->ready) {
			ReplyMsg((struct Message *)msg);
			continue;
		}
		dropped = msg;
		e[0] = EVENT_ICONS;
		e[1] = (jint)w;
		e[2] = msg->am_MouseX;
		e[3] = msg->am_MouseY;
		return 1;
	}
	return 0;
}

/* icons(): the files of that message. A disk or drawer comes as its lock only,
   and an icon for something that is no file has no lock */
static NATIVE(Icons) {
	jobject result = NULL, name;
	char *path = malloc(1024), *full;
	long i;

	ObtainSemaphore(&lock);
	if(dropped && path) result = (*env)->NewObjectArray(env, dropped->am_NumArgs, (*env)->FindClass(env, "[B"), NULL);
	if(result) for(i = 0; i < dropped->am_NumArgs; i++) {
		struct WBArg *arg = &dropped->am_ArgList[i];

		if(!arg->wa_Lock || !NameFromLock(arg->wa_Lock, path, 1024)) continue;
		if(arg->wa_Name && *arg->wa_Name && !AddPart(path, (STRPTR)arg->wa_Name, 1024)) continue;
		full = Java17JavaPath(path);
		if(full && (name = (*env)->NewByteArray(env, strlen(full)))) {
			memcpy(ELEMENTS(name), full, strlen(full));
			(*env)->SetObjectArrayElement(env, result, i, name);
		}
		free(full);
	}
	ReplyIcons();
	ReleaseSemaphore(&lock);
	free(path);
	RESULT(result);
}

/*
 * What a window shows
 */

/* Called by Touch() when a surface that was clean gets dirty */
void SurfaceIsDirty(void) {
	if(reader) Signal(reader, dirtySignal);
}

static void Unwatch(struct Surface *s) {
	struct Win *w;

	for(w = windows; w; w = w->next) if(w->surface == s) w->surface = NULL;
	s->watched = 0;
}

/* The memory of a surface is given back */
void SurfaceIsGone(struct Surface *s) {
	if(!s->watched) return;
	ObtainSemaphore(&lock);
	Unwatch(s);
	ReleaseSemaphore(&lock);
}

/* show(long window, SurfaceData) */
static NATIVE(Show) {
	struct Surface *s = OBJ(2) ? SurfaceOf(env, OBJ(2)) : NULL;
	struct Win *w;

	if((*env)->ExceptionOccurred(env) || !(w = WINDOW)) return;
	if(w->surface) Unwatch(w->surface);
	w->surface = s;
	if(s) {
		s->watched = 1;
		s->again = 0;
		// It may have been drawn before the window was open
		if(s->drawn) Touch(s, 0, 0, s->width, s->height);
	}
	DONE;
}

/* touch(SurfaceData, int x, int y, int width, int height): Java draws there,
   and is not finished when this returns, so it is copied several times */
static NATIVE(TouchIt) {
	struct Surface *s = SurfaceOf(env, OBJ(0));
	long x = ARG(1), y = ARG(2), x2 = x + ARG(3), y2 = y + ARG(4);

	if(!s) return;
	Forbid();
	if(!s->again) {
		s->later.x1 = x;
		s->later.y1 = y;
		s->later.x2 = x2;
		s->later.y2 = y2;
	} else {
		if(x < s->later.x1) s->later.x1 = x;
		if(y < s->later.y1) s->later.y1 = y;
		if(x2 > s->later.x2) s->later.x2 = x2;
		if(y2 > s->later.y2) s->later.y2 = y2;
	}
	s->again = 3;
	Permit();
	Touch(s, x, y, x2, y2);
}

/* Copies what has changed; returns if there is more to do later */
static int CopyChanges(void) {
	struct Win *w;
	int more = 0;

	ObtainSemaphore(&lock);
	for(w = windows; w; w = w->next) {
		struct Surface *s = w->surface;
		struct Window *window = w->window;
		struct Box box;
		unsigned char *pixels;
		long right, bottom;

		if(!s) continue;
		Forbid();
		box = s->dirty;
		s->dirty.x1 = s->dirty.x2 = 0;
		if(s->again) {
			if(box.x1 >= box.x2) box = s->later;
			else {
				if(s->later.x1 < box.x1) box.x1 = s->later.x1;
				if(s->later.y1 < box.y1) box.y1 = s->later.y1;
				if(s->later.x2 > box.x2) box.x2 = s->later.x2;
				if(s->later.y2 > box.y2) box.y2 = s->later.y2;
			}
			if(--s->again) more = 1;
		}
		Permit();
		// Only inside the borders
		right = window->Width - window->BorderRight;
		bottom = window->Height - window->BorderBottom;
		if(right > s->width) right = s->width;
		if(bottom > s->height) bottom = s->height;
		if(box.x1 < window->BorderLeft) box.x1 = window->BorderLeft;
		if(box.y1 < window->BorderTop) box.y1 = window->BorderTop;
		if(box.x2 > right) box.x2 = right;
		if(box.y2 > bottom) box.y2 = bottom;
		if(box.x1 >= box.x2 || box.y1 >= box.y2) continue;
		pixels = (s->array ? (unsigned char *)ELEMENTS(s->array) + (long)s->base : s->base) + box.y1 * s->scanStride + box.x1 * 4;
		JamintWritePixels(window->RPort, box.x1, box.y1, box.x2 - box.x1, box.y2 - box.y1, (ULONG *)pixels, s->scanStride);
	}
	ReleaseSemaphore(&lock);
	return more;
}

static NATIVE(Flush17) { CopyChanges(); }

static NATIVE(Mouse) {
	jint *place = ELEMENTS(ARG(0));
	struct Screen *s = LockPubScreen(NULL);

	if(!s) return;
	place[0] = s->MouseX;
	place[1] = s->MouseY;
	UnlockPubScreen(NULL, s);
}

/*
 * Events
 */

static void StartTimer(ULONG micro) {
	if(timing) return;
	timer->tr_node.io_Command = TR_ADDREQUEST;
	timer->tr_time.tv_secs = 0;
	timer->tr_time.tv_micro = micro;
	SetSignal(0, 1UL << timerPort->mp_SigBit);
	SendIO((struct IORequest *)timer);
	timing = 1;
}

static struct Win *WinOf(struct Window *window) {
	struct Win *w;

	for(w = windows; w; w = w->next) if(w->window == window) break;
	return w;
}

/* The character of a key with its qualifiers, and without them */
static void Characters(struct IntuiMessage *msg, jint *keys) {
	struct InputEvent event;
	UBYTE text[8];
	int i;

	keys[0] = keys[1] = -1;
	if(!KeymapBase) KeymapBase = OpenLibrary("keymap.library", 36);
	if(!KeymapBase) return;
	memset(&event, 0, sizeof(event));
	event.ie_Class = IECLASS_RAWKEY;
	event.ie_Code = msg->Code;
	event.ie_Qualifier = msg->Qualifier;
	// The keys before it, for accents. Only valid until the reply.
	event.ie_EventAddress = msg->IAddress ? *(APTR *)msg->IAddress : NULL;
	for(i = 0; i < 2; i++) {
		if(MapRawKey(&event, (STRPTR)text, sizeof(text), NULL) == 1) keys[i] = text[0];
		event.ie_Qualifier &= IEQUALIFIER_NUMERICPAD;
		event.ie_EventAddress = NULL;
	}
}

/* Items of a menu that were chosen together wait here */
static struct Win *menuWindow;
static struct Menu *menuStrip;
static UWORD menuNumber = MENUNULL;

static int NextItem(jint *e) {
	struct MenuItem *item;
	struct Win *w;

	if(menuNumber == MENUNULL) return 0;
	for(w = windows; w && w != menuWindow; w = w->next);
	item = w && w->menu == menuStrip ? ItemAddress(w->menu, menuNumber) : NULL;
	if(!item) {
		menuNumber = MENUNULL;
		return 0;
	}
	e[0] = EVENT_MENU;
	e[1] = (jint)w;
	e[2] = (jint)GTMENUITEM_USERDATA(item) - 1;
	menuNumber = item->NextSelect;
	return 1;
}

/* Is there something for Java in the message? */
static int Translate(struct IntuiMessage *msg, jint *e) {
	struct Win *w = WinOf(msg->IDCMPWindow);
	int code = msg->Code;

	if(!w || !w->ready) return 0;
	e[1] = (jint)w;
	switch(msg->Class) {
	case IDCMP_CLOSEWINDOW:
		e[0] = EVENT_CLOSE;
		return 1;
	case IDCMP_NEWSIZE:
	case IDCMP_CHANGEWINDOW:
		w->moved = 1;
		return 0;
	case IDCMP_ACTIVEWINDOW:
		if(w->active) return 0;
		w->active = 1;
		e[0] = EVENT_ACTIVE;
		return 1;
	case IDCMP_INACTIVEWINDOW:
		if(!w->active) return 0;
		w->active = 0;
		e[0] = EVENT_INACTIVE;
		// The one that gets the keys now, if it is ours
		e[2] = (jint)WinOf(IntuitionBase->ActiveWindow);
		return 1;
	case IDCMP_MOUSEBUTTONS:
		e[0] = EVENT_BUTTON;
		e[3] = !(code & IECODE_UP_PREFIX);
		code &= ~IECODE_UP_PREFIX;
		e[2] = code == IECODE_LBUTTON ? 1 : code == IECODE_MBUTTON ? 2 : code == IECODE_RBUTTON ? 3 : 0;
		e[4] = msg->MouseX;
		e[5] = msg->MouseY;
		e[6] = msg->Qualifier;
		return e[2] != 0;
	case IDCMP_MOUSEMOVE:
		e[0] = EVENT_MOVE;
		e[2] = msg->MouseX;
		e[3] = msg->MouseY;
		e[4] = msg->Qualifier;
		return 1;
#ifdef __amigaos4__
	case IDCMP_EXTENDEDMOUSE:
		if(code != IMSGCODE_INTUIWHEELDATA) return 0;
		e[0] = EVENT_WHEEL;
		e[2] = msg->MouseX;
		e[3] = msg->MouseY;
		e[4] = ((struct IntuiWheelData *)msg->IAddress)->WheelY;
		e[5] = msg->Qualifier;
		return e[4] != 0;
#endif
	case IDCMP_RAWKEY:
		if((code & 0x7E) == 0x7A) {
			e[0] = EVENT_WHEEL;
			e[2] = msg->MouseX;
			e[3] = msg->MouseY;
			e[4] = (code & 0x7F) == 0x7A ? -1 : 1;
			e[5] = msg->Qualifier;
			return !(code & IECODE_UP_PREFIX);
		}
		e[0] = EVENT_KEY;
		e[3] = !(code & IECODE_UP_PREFIX);
		e[2] = code & ~IECODE_UP_PREFIX;
		e[6] = msg->Qualifier;
		e[4] = e[5] = -1;
		if(e[3]) Characters(msg, &e[4]);
		return 1;
	case IDCMP_MENUPICK:
		menuWindow = w;
		menuStrip = w->menu;
		menuNumber = code;
		return NextItem(e);
	}
	return 0;
}

/* A window that has another place or size than Java knows */
static int Moved(jint *e) {
	struct Win *w;

	for(w = windows; w; w = w->next) {
		struct Window *window = w->window;

		if(!w->ready) continue;
		if(w->check) {
			// It may have become active before there was a port
			w->check = 0;
			if(!w->active && IntuitionBase->ActiveWindow == window) {
				w->active = 1;
				e[0] = EVENT_ACTIVE;
				e[1] = (jint)w;
				return 1;
			}
		}
		if(!w->moved) continue;
		w->moved = 0;
		if(w->x == window->LeftEdge && w->y == window->TopEdge && w->width == window->Width && w->height == window->Height) continue;
		e[0] = EVENT_SHAPE;
		e[1] = (jint)w;
		e[2] = w->x = window->LeftEdge;
		e[3] = w->y = window->TopEdge;
		e[4] = w->width = window->Width;
		e[5] = w->height = window->Height;
		return 1;
	}
	return 0;
}

static NATIVE(End);

/* next(int[] event) */
static NATIVE(Next) {
	jint *e = ELEMENTS(ARG(0));
	struct IntuiMessage *msg, *after;
	int found;
	ULONG got;

	for(;;) {
		memset(e, 0, 8 * sizeof(jint));
		ObtainSemaphore(&lock);
		found = NextItem(e) || Moved(e) || NextIcons(e);
		while(!found && (msg = (struct IntuiMessage *)GetMsg(port))) {
			if(msg->Class == IDCMP_MOUSEMOVE) {
				// Only the last of several that follow each other. (Only
				// this thread takes messages, so the first one stays there.)
				for(;;) {
					after = (struct IntuiMessage *)port->mp_MsgList.lh_Head;
					if(!after->ExecMessage.mn_Node.ln_Succ || after->Class != IDCMP_MOUSEMOVE || after->Qualifier != msg->Qualifier
						|| after->IDCMPWindow != msg->IDCMPWindow) break;
					after = (struct IntuiMessage *)GetMsg(port);
					ReplyMsg((struct Message *)msg);
					msg = after;
				}
			}
			found = Translate(msg, e);
			ReplyMsg((struct Message *)msg);
			if(!found) {
				memset(e, 0, 8 * sizeof(jint));
				found = Moved(e);
			}
		}
		ReleaseSemaphore(&lock);
		if(found) return;
		if(awake) {
			awake = 0;
			return;
		}
		// (CTRL-E: the VM ends)
		JaWaitBegins(env);
		got = Wait(1UL << port->mp_SigBit | (iconPort ? 1UL << iconPort->mp_SigBit : 0) | 1UL << timerPort->mp_SigBit | wakeSignal | dirtySignal | SIGBREAKF_CTRL_E);
		if(JaWaitEnds(env)) return;
		if(jamigaStopping) {
			End(env, frame);
			JaEndThread(env);
		}
		if(timing && CheckIO((struct IORequest *)timer)) {
			WaitIO((struct IORequest *)timer);
			timing = 0;
			if(CopyChanges()) StartTimer(40000);
		}
		if(got & dirtySignal) StartTimer(10000);
	}
}

static NATIVE(End) {
	reader = NULL;
	ObtainSemaphore(&lock);
	while(windows) CloseWin(windows);
	ReleaseSemaphore(&lock);
	if(KeymapBase) CloseLibrary(KeymapBase);
	KeymapBase = NULL;
	if(timing) {
		AbortIO((struct IORequest *)timer);
		WaitIO((struct IORequest *)timer);
		timing = 0;
	}
}

static NATIVE(Beep) { DisplayBeep(NULL); }

/*
 * Files
 */

/* requestFile(long window, byte[] title, byte[] drawer, byte[] file, boolean saves) */
static NATIVE(AskForFile) {
	char *title = Copy(env, OBJ(2)), *drawer = Copy(env, OBJ(3)), *file = Copy(env, OBJ(4)), path[1024];
	char *full;
	struct FileRequester *r = NULL;
	jobject result = NULL;
	struct TagItem none[] = { { TAG_DONE, 0 } };

	if(!AslBase) AslBase = OpenLibrary("asl.library", 38);
	if(AslBase && title && drawer && file) {
		struct TagItem tags[] = {
			{ ASLFR_TitleText, (ULONG)title }, { ASLFR_InitialDrawer, (ULONG)Java17Path(drawer) }, { ASLFR_InitialFile, (ULONG)file },
			{ ASLFR_DoSaveMode, ARG(5) != 0 }, { ASLFR_RejectIcons, TRUE }, { TAG_DONE, 0 }
		};

		r = AllocAslRequest(ASL_FileRequest, tags);
		if(r && AslRequest(r, none)) {
			strncpy(path, (char *)r->fr_Drawer, sizeof(path) - 1);
			path[sizeof(path) - 1] = 0;
			full = AddPart(path, r->fr_File, sizeof(path)) ? Java17JavaPath(path) : NULL;
			if(full && (result = (*env)->NewByteArray(env, strlen(full)))) memcpy(ELEMENTS(result), full, strlen(full));
			free(full);
		}
		if(r) FreeAslRequest(r);
	}
	free(title);
	free(drawer);
	free(file);
	RESULT(result);
}

/*
 * The clipboard: text, an IFF file FTXT with CHRS
 */

#define ID(a, b, c, d) ((ULONG)(a) << 24 | (ULONG)(b) << 16 | (ULONG)(c) << 8 | (ULONG)(d))
#define MOST_TEXT 0x400000

static struct IOClipReq *clip;	/* open from the first use: a device that is removed counts anew */

static struct IOClipReq *OpenClip(void) {
	struct MsgPort *reply = CreateMsgPort();
	struct IOClipReq *io = reply ? (struct IOClipReq *)CreateIORequest(reply, sizeof(struct IOClipReq)) : NULL;

	if(io && !OpenDevice("clipboard.device", PRIMARY_CLIP, (struct IORequest *)io, 0)) return io;
	if(io) DeleteIORequest((struct IORequest *)io);
	if(reply) DeleteMsgPort(reply);
	return NULL;
}

/* (each thread has to do it with a port of its own) */
static void CloseClip(struct IOClipReq *io) {
	struct MsgPort *reply = io->io_Message.mn_ReplyPort;

	CloseDevice((struct IORequest *)io);
	DeleteIORequest((struct IORequest *)io);
	DeleteMsgPort(reply);
}

static struct IOClipReq *StartClip17(void) {
	if(!clip) clip = OpenClip();
	return clip ? OpenClip() : NULL;
}

static ULONG ReadClip(struct IOClipReq *io, void *data, ULONG length) {
	io->io_Command = CMD_READ;
	io->io_Data = data;
	io->io_Length = length;
	return DoIO((struct IORequest *)io) ? 0 : io->io_Actual;
}

static NATIVE(ClipText) {
	struct IOClipReq *io = StartClip17();
	ULONG head[3], size, left, next;
	char *text = NULL, *more;
	long used = 0;
	jobject result = NULL;

	if(io) {
		io->io_ClipID = 0;
		io->io_Offset = 0;
		if(ReadClip(io, head, 12) == 12 && head[0] == ID('F','O','R','M') && head[2] == ID('F','T','X','T') && head[1] >= 4) {
			left = head[1] - 4;
			while(left >= 8 && ReadClip(io, head, 8) == 8) {
				left -= 8;
				size = head[1] > left ? left : head[1];
				next = io->io_Offset + ((size + 1) & ~1);
				if(head[0] == ID('C','H','R','S') && used + size < MOST_TEXT && (more = realloc(text, used + size + 1))) {
					text = more;
					used += ReadClip(io, text + used, size);
				}
				left = left > ((size + 1) & ~1) ? left - ((size + 1) & ~1) : 0;
				io->io_Offset = next;
			}
		}
		// Reading past the end tells the device that we are done
		io->io_Offset = 0x7FFFFFF0;
		ReadClip(io, head, 1);
		CloseClip(io);
	}
	if(text && (result = (*env)->NewByteArray(env, used))) memcpy(ELEMENTS(result), text, used);
	free(text);
	RESULT(result);
}

static NATIVE(SetClipText) {
	struct IOClipReq *io;
	long length = LENGTH(ARG(0)), size = 20 + ((length + 1) & ~1);
	ULONG *file = calloc(1, size);

	if(!file) return;
	file[0] = ID('F','O','R','M');
	file[1] = size - 8;
	file[2] = ID('F','T','X','T');
	file[3] = ID('C','H','R','S');
	file[4] = length;
	memcpy(&file[5], ELEMENTS(ARG(0)), length);
	if((io = StartClip17())) {
		io->io_Command = CMD_WRITE;
		io->io_ClipID = 0;
		io->io_Offset = 0;
		io->io_Data = (APTR)file;
		io->io_Length = size;
		if(!DoIO((struct IORequest *)io)) {
			io->io_Command = CMD_UPDATE;
			DoIO((struct IORequest *)io);
		}
		CloseClip(io);
	}
	free(file);
}

static NATIVE(ClipNumber) {
	struct IOClipReq *io = StartClip17();
	long result = 0;

	if(io) {
		io->io_Command = CBD_CURRENTWRITEID;
		if(!DoIO((struct IORequest *)io)) result = io->io_ClipID;
		CloseClip(io);
	}
	RESULT(result);
}

/*
 * java.awt.Robot
 */

static UWORD heldQualifier;

static void Send(struct InputEvent *event) {
	struct MsgPort *reply = CreateMsgPort();
	struct IOStdReq *io = reply ? (struct IOStdReq *)CreateIORequest(reply, sizeof(struct IOStdReq)) : NULL;

	if(io && !OpenDevice("input.device", 0, (struct IORequest *)io, 0)) {
		io->io_Command = IND_WRITEEVENT;
		io->io_Length = sizeof(struct InputEvent);
		io->io_Data = event;
		DoIO((struct IORequest *)io);
		CloseDevice((struct IORequest *)io);
	}
	if(io) DeleteIORequest((struct IORequest *)io);
	if(reply) DeleteMsgPort(reply);
}

static NATIVE(MoveMouse) {
	struct Screen *s = LockPubScreen(NULL);
	struct InputEvent event;
	struct IEPointerPixel place;
	long x = ARG(0), y = ARG(1), i;

	if(!s) return;
	if(x >= s->Width) x = s->Width - 1;
	if(y >= s->Height) y = s->Height - 1;
	if(x < 0) x = 0;
	if(y < 0) y = 0;
	memset(&event, 0, sizeof(event));
	place.iepp_Screen = s;
	place.iepp_Position.X = x;
	place.iepp_Position.Y = y;
	event.ie_Class = IECLASS_NEWPOINTERPOS;
	event.ie_SubClass = IESUBCLASS_PIXEL;
	event.ie_Code = IECODE_NOBUTTON;
	event.ie_Qualifier = heldQualifier;
	event.ie_EventAddress = &place;
	Send(&event);
	for(i = 0; i < 3 && (s->MouseX != x || s->MouseY != y); i++) Delay(1);
	// Where that does not work: in small steps, like the mouse itself
	for(i = 0; i < 400 && (s->MouseX != x || s->MouseY != y); i++) {
		long dx = x - s->MouseX, dy = y - s->MouseY, step = i < 200 ? 12 : 1;

		memset(&event, 0, sizeof(event));
		event.ie_Class = IECLASS_RAWMOUSE;
		event.ie_Code = IECODE_NOBUTTON;
		event.ie_Qualifier = heldQualifier | IEQUALIFIER_RELATIVEMOUSE;
		event.ie_X = dx > step ? step : dx < -step ? -step : dx;
		event.ie_Y = dy > step ? step : dy < -step ? -step : dy;
		Send(&event);
		Delay(1);
	}
	UnlockPubScreen(NULL, s);
}

/* press(int code, boolean down, boolean button) */
static NATIVE(Press) {
	static const UWORD buttons[] = { 0, IECODE_LBUTTON, IECODE_MBUTTON, IECODE_RBUTTON };
	static const UWORD bits[] = { 0, IEQUALIFIER_LEFTBUTTON, IEQUALIFIER_MIDBUTTON, IEQUALIFIER_RBUTTON };
	struct InputEvent event;
	int code = ARG(0), down = ARG(1);
	UWORD bit = ARG(2) ? bits[code & 3] : code >= 0x60 && code <= 0x67 ? 1 << (code - 0x60) : 0;

	memset(&event, 0, sizeof(event));
	if(down) heldQualifier |= bit;
	else heldQualifier &= ~bit;
	event.ie_Class = ARG(2) ? IECLASS_RAWMOUSE : IECLASS_RAWKEY;
	event.ie_Code = (ARG(2) ? buttons[code & 3] : code) | (down ? 0 : IECODE_UP_PREFIX);
	event.ie_Qualifier = heldQualifier | (ARG(2) ? IEQUALIFIER_RELATIVEMOUSE : 0);
	Send(&event);
}

/* readScreen(int x, int y, int width, int height, int[] argb) */
static NATIVE(ReadScreen) {
	struct Screen *s = LockPubScreen(NULL);
	long x = ARG(0), y = ARG(1), width = ARG(2), height = ARG(3), row, i;
	ULONG *out = ELEMENTS(ARG(4));

	if(!s) return;
	for(row = 0; row < height; row++, out += width) {
		long x1 = x < 0 ? 0 : x, x2 = x + width > s->Width ? s->Width : x + width;

		for(i = 0; i < width; i++) out[i] = 0xff000000UL;
		if(y + row < 0 || y + row >= s->Height || x1 >= x2) continue;
		JamintReadPixels(&s->RastPort, x1, y + row, x2 - x1, 1, out + (x1 - x));
		for(i = 0; i < width; i++) out[i] |= 0xff000000UL;
	}
	UnlockPubScreen(NULL, s);
}

#define METHOD(name, type, function) { "sun/awt/amiga/Intuition", name, type, function, SPECIAL }

static struct JNINativeMethod methods[] = {
	METHOD("screenInfo", "([I)V", ScreenInfo),
	METHOD("borders", "(I[I)V", Borders),
	METHOD("open", "([BIIIII)J", OpenIt),
	METHOD("close", "(J)V", CloseIt),
	METHOD("ready", "(J)V", Ready),
	METHOD("setTitle", "(J[B)V", SetTitle),
	METHOD("setShape", "(JIIII)V", SetShape),
	METHOD("setLimits", "(JIIII)V", SetLimits),
	METHOD("toFront", "(J)V", ToFront),
	METHOD("toBack", "(J)V", ToBack),
	METHOD("activate", "(J)V", Activate),
	METHOD("at", "(II)J", At),
	METHOD("setMenus", "(J[[B[I)V", SetMenus),
	METHOD("rightButton", "(JZ)V", RightButton),
	METHOD("setPointer", "(JI)V", SetPointerType),
	METHOD("setPicture", "(J[IIIII)V", SetPicture),
	METHOD("sprite", "([I)I", Sprite),
	METHOD("setSprite", "(JII)V", SetSprite),
	METHOD("takeIcons", "(JZ)V", TakeIcons),
	METHOD("icons", "()[[B", Icons),
	METHOD("show", "(JLsun/java2d/SurfaceData;)V", Show),
	METHOD("touch", "(Lsun/java2d/SurfaceData;IIII)V", TouchIt),
	METHOD("flush", "()V", Flush17),
	METHOD("mouse", "([I)V", Mouse),
	METHOD("next", "([I)V", Next),
	METHOD("begin", "()V", Begin),
	METHOD("end", "()V", End),
	METHOD("wake", "()V", Wake),
	METHOD("beep", "()V", Beep),
	METHOD("requestFile", "(J[B[B[BZ)[B", AskForFile),
	METHOD("clipText", "()[B", ClipText),
	METHOD("setClipText", "([B)V", SetClipText),
	METHOD("clipNumber", "()I", ClipNumber),
	METHOD("moveMouse", "(II)V", MoveMouse),
	METHOD("press", "(IZZ)V", Press),
	METHOD("readScreen", "(IIII[I)V", ReadScreen),
	{ "java/awt/AWTEvent", "nativeSetSource", "(Ljava/awt/peer/ComponentPeer;)V", J17_Nothing, SPECIAL },
	// No sound yet: Java finds no devices
	{ "com/sun/media/sound/Platform", "nIsBigEndian", "()Z", J17_One, SPECIAL },
	{ "com/sun/media/sound/DirectAudioDeviceProvider", "nGetNumDevices", "()I", J17_Zero, SPECIAL },
	{ "com/sun/media/sound/PortMixerProvider", "nGetNumDevices", "()I", J17_Zero, SPECIAL },
	{ "com/sun/media/sound/MidiOutDeviceProvider", "nGetNumDevices", "()I", J17_Zero, SPECIAL },
	{ "com/sun/media/sound/MidiInDeviceProvider", "nGetNumDevices", "()I", J17_Zero, SPECIAL },
};

struct JNINativeLibrary java17Window = { "java17Window", 1, COUNT(methods), methods };
