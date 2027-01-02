/* Written by Peter Werno <pwerno@gmx.de>, part of JAmiga (LGPL).
 * Part of system.c: windows, as far as java17/window.c needs them. With
 * OS4RUN_INPUT=<file> there is a screen in memory, and the file says what the
 * user does, one step in a line:
 *   wait 500             milliseconds
 *   move 100 50          the mouse
 *   down 1, up 1         a button (1 left, 2 middle, 3 right)
 *   click 100 50         all of that, dclick twice
 *   wheel 1              down, or -1 up
 *   key 0x44             a key by its raw code, key 0x31 8 with a qualifier
 *   type Hello           letters, digits and blanks
 *   menu 1 2             an item of a menu, from 0
 *   shot /tmp/x.ppm      a picture of the screen
 *   break                Ctrl-C in the shell
 *   drop 100 50 /tmp/x   an icon for this file is dropped there
 *   read /tmp/more       waits for this file and goes on with it (move it there
 *                        when it is complete)
 *   quit                 ends the program
 */

#define WIDTH 1024
#define HEIGHT 768
#define TITLE 20

struct Pane {
	struct Window w;	/* first */
	struct Layer layer;
	struct RastPort rp;
	struct Pane *behind;
	ULONG *pixels;
	int borders;
	LONG minWidth, minHeight, maxWidth, maxHeight;
	struct MsgPort *icons;	/* AddAppWindow() */
	ULONG iconId, iconData;
	char title[80];
};

static struct IntuitionBase intuitionBase;
static struct GfxBase graphicsBase;
static struct Library layersBase, gadtoolsBase, keymapBase, cyberBase, workbenchBase, inputBase;
static struct IntuitionIFace iIntuition;
static struct GraphicsIFace iGraphics;
static struct LayersIFace iLayers;
static struct GadToolsIFace iGadTools;
static struct KeymapIFace iKeymap;
static struct CyberGfxIFace iCyber;
static struct WorkbenchIFace iWorkbench;

static struct Screen screen;
static struct BitMap screenMap;
static struct TextAttr screenFont = { (STRPTR)"topaz.font", 13, 0, 0 };
static struct Pane *front;
static struct MsgPort replies;
static ULONG qualifier;
static const char *inputFile;

static struct Pane *TopAt(int x, int y) {
	struct Pane *v;

	for(v = front; v; v = v->behind)
		if(x >= v->w.LeftEdge && y >= v->w.TopEdge && x < v->w.LeftEdge + v->w.Width && y < v->w.TopEdge + v->w.Height) break;
	return v;
}

static void Tell(struct Window *w, ULONG class, UWORD code, APTR address) {
	if(debug && class == IDCMP_MENUPICK) Message("os4run: menu %lx for %lx, wants %lx\n", (long)code, (long)w, w ? w->IDCMPFlags : 0);
	struct IntuiMessage *m;
	struct Message *old;

	if(!w || !(w->IDCMPFlags & class) || !w->UserPort) return;
	Enter();
	while((old = (struct Message *)List_RemHead(&replies.mp_MsgList))) Release(old);
	m = Allocate(sizeof(struct IntuiMessage) + 16, 16, 1);
	m->ExecMessage.mn_ReplyPort = &replies;
	m->Class = class;
	m->Code = code;
	m->Qualifier = qualifier;
	m->MouseX = screen.MouseX - w->LeftEdge;
	m->MouseY = screen.MouseY - w->TopEdge;
	m->IAddress = m + 1;
	if(address) memcpy(m + 1, address, 8);
	m->IDCMPWindow = w;
	DoPut(w->UserPort, &m->ExecMessage, NT_MESSAGE);
	Leave();
}

static void MakeActive(struct Window *w) {
	struct Window *old = intuitionBase.ActiveWindow;

	if(old == w) return;
	intuitionBase.ActiveWindow = w;
	Tell(old, IDCMP_INACTIVEWINDOW, 0, NULL);
	Tell(w, IDCMP_ACTIVEWINDOW, 0, NULL);
}

/* 0: not enough memory */
static int Resize(struct Pane *v, LONG x, LONG y, LONG width, LONG height) {
	ULONG *pixels, *old = v->pixels;
	int i;

	if(width != v->w.Width || height != v->w.Height || !old) {
		pixels = Allocate(width * height * 4, 16, 1);
		if(!pixels) return 0;
		for(i = 0; i < width * height; i++) pixels[i] = 0xaaaaaa;
		if(old) for(i = 0; i < height && i < v->w.Height; i++) memcpy(pixels + i * width, old + i * v->w.Width, 4 * (width < v->w.Width ? width : v->w.Width));
		v->pixels = pixels;
		Release(old);
	}
	v->w.LeftEdge = x;
	v->w.TopEdge = y;
	v->w.Width = width;
	v->w.Height = height;
	return 1;
}

static struct Window *I_OpenWindowTagList(struct IntuitionIFace *Self, const struct NewWindow *nw, const struct TagItem *tags) {
	struct Pane *v = Allocate(sizeof(struct Pane), 16, 1);
	LONG x = 0, y = 0, width = 100, height = 100, active = 0, titled = 0, sized = 0;

	if(!v) return NULL;
	for(; tags->ti_Tag; tags++) switch(tags->ti_Tag) {
	case WA_Left: x = tags->ti_Data; break;
	case WA_Top: y = tags->ti_Data; break;
	case WA_Width: width = tags->ti_Data; break;
	case WA_Height: height = tags->ti_Data; break;
	case WA_Activate: active = tags->ti_Data; break;
	case WA_Title: titled = 1; strncpy(v->title, (char *)tags->ti_Data, 79); break;
	case WA_SizeGadget: sized = tags->ti_Data; break;
	case WA_RMBTrap: v->w.Flags |= WFLG_RMBTRAP; break;
	}
	if(x + width > WIDTH) x = WIDTH - width;
	if(y + height > HEIGHT) y = HEIGHT - height;
	if(!Resize(v, x, y, width, height)) {
		Release(v);
		return NULL;
	}
	v->minWidth = v->minHeight = 1;
	v->maxWidth = v->maxHeight = 32000;
	if(titled) {
		v->borders = 1;
		v->w.BorderLeft = v->w.BorderRight = v->w.BorderBottom = 4;
		v->w.BorderTop = TITLE;
		if(sized) v->w.BorderBottom = 16;
	}
	v->w.WScreen = &screen;
	v->w.RPort = &v->rp;
	v->rp.Layer = &v->layer;
	v->rp.BitMap = &screenMap;
	v->layer.Window = &v->w;
	v->layer.rp = &v->rp;
	Enter();
	v->behind = front;
	front = v;
	Leave();
	if(active) MakeActive(&v->w);
	return &v->w;
}

static void Unlink(struct Pane *v) {
	struct Pane **p;

	for(p = &front; *p && *p != v; p = &(*p)->behind) ;
	if(*p) *p = v->behind;
}

static void I_CloseWindow(struct IntuitionIFace *Self, struct Window *w) {
	struct Pane *v = (struct Pane *)w;

	Enter();
	Unlink(v);
	if(intuitionBase.ActiveWindow == w) intuitionBase.ActiveWindow = NULL;
	Release(v->pixels);
	Release(v);
	Leave();
}

static struct Screen *I_LockPubScreen(struct IntuitionIFace *Self, CONST_STRPTR name) { return &screen; }
static void I_UnlockPubScreen(struct IntuitionIFace *Self, CONST_STRPTR name, struct Screen *s) { }
static LONG I_ModifyIDCMP(struct IntuitionIFace *Self, struct Window *w, ULONG flags) { w->IDCMPFlags = flags; return 1; }

static void I_SetWindowTitles(struct IntuitionIFace *Self, struct Window *w, CONST_STRPTR title, CONST_STRPTR other) {
	strncpy(((struct Pane *)w)->title, (char *)title, 79);
}

static void I_ChangeWindowBox(struct IntuitionIFace *Self, struct Window *w, WORD x, WORD y, WORD width, WORD height) {
	int sized = width != w->Width || height != w->Height, moved = x != w->LeftEdge || y != w->TopEdge;

	if(!sized && !moved) return;
	Enter();
	Resize((struct Pane *)w, x, y, width, height);
	Leave();
	if(sized) Tell(w, IDCMP_NEWSIZE, 0, NULL);
	Tell(w, IDCMP_CHANGEWINDOW, 0, NULL);
}

static LONG I_WindowLimits(struct IntuitionIFace *Self, struct Window *w, LONG minWidth, LONG minHeight, ULONG maxWidth, ULONG maxHeight) {
	struct Pane *v = (struct Pane *)w;

	v->minWidth = minWidth;
	v->minHeight = minHeight;
	v->maxWidth = maxWidth > 32000 ? 32000 : maxWidth;
	v->maxHeight = maxHeight > 32000 ? 32000 : maxHeight;
	return 1;
}

static void I_WindowToFront(struct IntuitionIFace *Self, struct Window *w) {
	Enter();
	Unlink((struct Pane *)w);
	((struct Pane *)w)->behind = front;
	front = (struct Pane *)w;
	Leave();
}

static void I_WindowToBack(struct IntuitionIFace *Self, struct Window *w) {
	struct Pane **p;

	Enter();
	Unlink((struct Pane *)w);
	for(p = &front; *p; p = &(*p)->behind) ;
	*p = (struct Pane *)w;
	((struct Pane *)w)->behind = NULL;
	Leave();
}

static LONG I_ActivateWindow(struct IntuitionIFace *Self, struct Window *w) { MakeActive(w); return 1; }
static void I_SetWindowPointerA(struct IntuitionIFace *Self, struct Window *w, const struct TagItem *tags) { if(debug) Message("os4run: pointer %ld\n", tags->ti_Data); }
static void I_SetPointer(struct IntuitionIFace *Self, struct Window *w, UWORD *data, WORD height, WORD width, WORD x, WORD y) { if(debug) Message("os4run: pointer with %ld rows\n", (long)height); }
static struct Preferences *I_GetPrefs(struct IntuitionIFace *Self, struct Preferences *p, LONG size) { return p; }
static void I_DisplayBeep(struct IntuitionIFace *Self, struct Screen *s) { Message("os4run: beep\n"); }
static BOOL I_SetMenuStrip(struct IntuitionIFace *Self, struct Window *w, struct Menu *menu) { if(debug) Message("os4run: menus\n"); w->MenuStrip = menu; return 1; }
static void I_ClearMenuStrip(struct IntuitionIFace *Self, struct Window *w) { w->MenuStrip = NULL; }
static Object *I_NewObjectA(struct IntuitionIFace *Self, struct IClass *c, CONST_STRPTR name, const struct TagItem *tags) { return Allocate(16, 16, 1); }
static void I_DisposeObject(struct IntuitionIFace *Self, Object *o) { Release(o); }

static struct MenuItem *I_ItemAddress(struct IntuitionIFace *Self, const struct Menu *menu, UWORD number) {
	struct MenuItem *item;
	int i;

	for(i = MENUNUM(number); i && menu; i--) menu = menu->NextMenu;
	if(!menu || number == MENUNULL) return NULL;
	for(item = menu->FirstItem, i = ITEMNUM(number); i && item; i--) item = item->NextItem;
	if(item && SUBNUM(number) != NOSUB) for(item = item->SubItem, i = SUBNUM(number); i && item; i--) item = item->NextItem;
	return item;
}

static ULONG G_GetBitMapAttr(struct GraphicsIFace *Self, const struct BitMap *map, ULONG what) { return 32; }

static void L_LockLayerInfo(struct LayersIFace *Self, struct Layer_Info *info) { }
static void L_UnlockLayerInfo(struct LayersIFace *Self, struct Layer_Info *info) { }

static struct Layer *L_WhichLayer(struct LayersIFace *Self, struct Layer_Info *info, WORD x, WORD y) {
	struct Pane *v = TopAt(x, y);
	return v ? &v->layer : NULL;
}

static APTR GT_GetVisualInfoA(struct GadToolsIFace *Self, struct Screen *s, const struct TagItem *tags) { return &screen; }
static void GT_FreeVisualInfo(struct GadToolsIFace *Self, APTR info) { }
static BOOL GT_LayoutMenusA(struct GadToolsIFace *Self, struct Menu *menu, APTR info, const struct TagItem *tags) { return 1; }
static void GT_FreeMenus(struct GadToolsIFace *Self, struct Menu *menu) { }

static struct Menu *GT_CreateMenusA(struct GadToolsIFace *Self, const struct NewMenu *n, const struct TagItem *tags) {
	struct Menu *first = NULL, *menu = NULL, *new;
	struct MenuItem *item = NULL, *sub = NULL, *i;

	if(debug) Message("os4run: CreateMenus\n");

	for(; n->nm_Type != NM_END; n++) {
		if(n->nm_Type == NM_TITLE) {
			new = Allocate(sizeof(struct Menu) + 4, 16, 1);
			new->MenuName = (STRPTR)n->nm_Label;
			if(menu) menu->NextMenu = new;
			else first = new;
			menu = new;
			item = NULL;
			continue;
		}
		i = Allocate(sizeof(struct MenuItem) + 4, 16, 1);
		i->Flags = n->nm_Flags;
		i->NextSelect = MENUNULL;
		*(APTR *)(i + 1) = n->nm_UserData;
		if(n->nm_Type == NM_ITEM) {
			if(item) item->NextItem = i;
			else menu->FirstItem = i;
			item = i;
			sub = NULL;
		} else {
			if(sub) sub->NextItem = i;
			else item->SubItem = i;
			sub = i;
		}
	}
	return first;
}

static const char keyMap[] = "`1234567890-=\\\0000" "qwertyuiop[]\0" "123" "asdfghjkl;'\0\000" "456" "<zxcvbnm,./\0.789" " \b\t\r\r\033\177";
static const char shiftMap[] = "~!@#$%^&*()_+|\0000" "QWERTYUIOP{}\0" "123" "ASDFGHJKL:\"\0\000" "456" ">ZXCVBNM<>?\0.789" " \b\t\r\r\033\177";

static WORD K_MapRawKey(struct KeymapIFace *Self, const struct InputEvent *event, STRPTR to, WORD size, const struct KeyMap *map) {
	char c;

	if(event->ie_Code >= sizeof(keyMap) - 1) return 0;
	c = (event->ie_Qualifier & 3 ? shiftMap : keyMap)[event->ie_Code];
	if(event->ie_Qualifier & 8) c &= 31;
	if(!c) return 0;
	*to = c;
	return 1;
}

static struct AppWindow *W_AddAppWindowA(struct WorkbenchIFace *Self, ULONG id, ULONG data, struct Window *w, struct MsgPort *port, struct TagItem *tags) {
	struct Pane *v = (struct Pane *)w;

	v->iconId = id;
	v->iconData = data;
	v->icons = port;
	return (struct AppWindow *)v;
}

static BOOL W_RemoveAppWindow(struct WorkbenchIFace *Self, struct AppWindow *app) {
	((struct Pane *)app)->icons = NULL;
	return 1;
}

/* The colour at a place of the screen */
static ULONG Look(int x, int y) {
	struct Pane *v = TopAt(x, y);
	int wx, wy;

	if(!v) return y < 16 ? 0xdddddd : 0x8899aa;
	wx = x - v->w.LeftEdge;
	wy = y - v->w.TopEdge;
	if(v->borders && (wy < TITLE || wx < v->w.BorderLeft || wx >= v->w.Width - v->w.BorderRight || wy >= v->w.Height - v->w.BorderBottom)) {
		if(wy > 2 && wy < TITLE - 3 && wx > 3 && wx < 20) return 0xffffff;
		if(v->w.BorderBottom > 4 && wx > v->w.Width - 16 && wy > v->w.Height - 14) return 0xffffff;
		return intuitionBase.ActiveWindow == &v->w ? 0x4466cc : 0xbbbbbb;
	}
	return v->pixels[wy * v->w.Width + wx] & 0xffffff;
}

static ULONG C_WritePixelArray(struct CyberGfxIFace *Self, APTR from, UWORD sx, UWORD sy, UWORD mod, struct RastPort *rp, UWORD x, UWORD y, UWORD width, UWORD height, UBYTE format) {
	struct Pane *v = rp->Layer ? (struct Pane *)rp->Layer->Window : NULL;
	int i;

	if(!v) return 0;
	Enter();
	for(i = 0; i < height; i++) {
		if(y + i >= v->w.Height || x >= v->w.Width) break;
		memcpy(v->pixels + (y + i) * v->w.Width + x, (char *)from + (sy + i) * mod + 4 * sx, 4 * (x + width > v->w.Width ? v->w.Width - x : width));
	}
	Leave();
	return width * height;
}

static ULONG C_ReadPixelArray(struct CyberGfxIFace *Self, APTR to, UWORD dx, UWORD dy, UWORD mod, struct RastPort *rp, UWORD x, UWORD y, UWORD width, UWORD height, UBYTE format) {
	int i, k;

	for(i = 0; i < height; i++) for(k = 0; k < width; k++) ((ULONG *)((char *)to + (dy + i) * mod))[dx + k] = Look(x + k, y + i);
	return width * height;
}

/* --- clipboard.device --- */

static struct Library clipboardBase;
static char *clipData;
static long clipLength, clipSpace, clipID;

static void ClipboardIO(struct IOClipReq *io) {
	long n = io->io_Length;

	io->io_Actual = 0;
	switch(io->io_Command) {
	case CMD_READ:
		if((long)io->io_Offset > clipLength) n = 0;
		else if(n > clipLength - (long)io->io_Offset) n = clipLength - io->io_Offset;
		if(io->io_Data) memcpy(io->io_Data, clipData + io->io_Offset, n);
		io->io_Actual = n;
		io->io_Offset += n;
		break;
	case CMD_WRITE:
		if(!io->io_Offset) clipLength = 0;
		if((long)(io->io_Offset + n) > clipSpace) {
			char *more = Allocate(io->io_Offset + n + 1000, 16, 1);

			memcpy(more, clipData, clipLength);
			Release(clipData);
			clipData = more;
			clipSpace = io->io_Offset + n + 1000;
		}
		memcpy(clipData + io->io_Offset, io->io_Data, n);
		io->io_Actual = n;
		clipLength = io->io_Offset += n;
		break;
	case CMD_UPDATE: clipID++; break;
	case CBD_CURRENTREADID: case CBD_CURRENTWRITEID: io->io_ClipID = clipID; break;
	default: io->io_Error = IOERR_NOCMD;
	}
}

/* --- the user --- */

static void Move(int x, int y) {
	screen.MouseX = x;
	screen.MouseY = y;
	Tell(intuitionBase.ActiveWindow, IDCMP_MOUSEMOVE, 0, NULL);
}

static struct Pane *held;	/* dragged by its title bar or its corner */
static int heldSize, heldX, heldY;

static void Button(int button, int down) {
	static const UWORD codes[] = { 0, IECODE_LBUTTON, IECODE_MBUTTON, IECODE_RBUTTON };
	static const UWORD bits[] = { 0, IEQUALIFIER_LEFTBUTTON, IEQUALIFIER_MIDBUTTON, IEQUALIFIER_RBUTTON };
	int x = screen.MouseX, y = screen.MouseY;

	if(down) qualifier |= bits[button];
	else qualifier &= ~bits[button];
	if(button == 1 && down) {
		struct Pane *v = TopAt(x, y);

		MakeActive(v ? &v->w : NULL);
		if(v && v->borders) {
			int wx = x - v->w.LeftEdge, wy = y - v->w.TopEdge;

			if(wy < TITLE && wx < 20) {
				Tell(&v->w, IDCMP_CLOSEWINDOW, 0, NULL);
				return;
			}
			heldSize = v->w.BorderBottom > 4 && wx > v->w.Width - 18 && wy > v->w.Height - 16;
			if(wy < TITLE || heldSize) {
				held = v;
				heldX = x;
				heldY = y;
				return;
			}
		}
	} else if(button == 1 && held) {
		struct Window *w = &held->w;
		LONG width = w->Width + x - heldX, height = w->Height + y - heldY;

		if(width < held->minWidth) width = held->minWidth;
		if(height < held->minHeight) height = held->minHeight;
		if(heldSize) I_ChangeWindowBox(&iIntuition, w, w->LeftEdge, w->TopEdge, width, height);
		else I_ChangeWindowBox(&iIntuition, w, w->LeftEdge + x - heldX, w->TopEdge + y - heldY, w->Width, w->Height);
		held = NULL;
		return;
	}
	Tell(intuitionBase.ActiveWindow, IDCMP_MOUSEBUTTONS, codes[button] | (down ? 0 : IECODE_UP_PREFIX), NULL);
}

/* java.awt.Robot */
static void InputIO(struct IOStdReq *io) {
	struct InputEvent *event = io->io_Data;
	int code = event->ie_Code & ~IECODE_UP_PREFIX;

	if(io->io_Command != IND_WRITEEVENT) io->io_Error = IOERR_NOCMD;
	else if(event->ie_Class == IECLASS_NEWPOINTERPOS) {
		struct IEPointerPixel *place = event->ie_EventAddress;

		Move(place->iepp_Position.X, place->iepp_Position.Y);
	} else if(event->ie_Class == IECLASS_RAWMOUSE && event->ie_Code != IECODE_NOBUTTON)
		Button(code == IECODE_LBUTTON ? 1 : code == IECODE_MBUTTON ? 2 : 3, !(event->ie_Code & IECODE_UP_PREFIX));
	else if(event->ie_Class == IECLASS_RAWKEY) {
		qualifier = (qualifier & ~0xff) | (event->ie_Qualifier & 0xff);
		Tell(intuitionBase.ActiveWindow, IDCMP_RAWKEY, event->ie_Code, NULL);
	}
}

/* The Workbench: an icon is dropped on the window at a place */
static void Drop(int x, int y, const char *file) {
	struct Pane *v = TopAt(x, y);
	struct AppMessage *m;
	struct WBArg *arg;
	char path[1024], *slash;

	if(!v || !v->icons) {
		Message("os4run: no icons there\n");
		return;
	}
	strncpy(path, file, sizeof(path) - 1);
	path[sizeof(path) - 1] = 0;
	slash = strrchr(path, '/');
	if(!slash) return;
	*slash = 0;
	m = Allocate(sizeof(*m) + sizeof(*arg) + sizeof(path), 16, 1);
	arg = (struct WBArg *)(m + 1);
	arg->wa_Lock = NewLock(*path ? path : "/");
	arg->wa_Name = (STRPTR)(arg + 1);
	strcpy((char *)arg->wa_Name, slash + 1);
	m->am_Message.mn_ReplyPort = &replies;
	m->am_Type = AMTYPE_APPWINDOW;
	m->am_ID = v->iconId;
	m->am_UserData = v->iconData;
	m->am_NumArgs = 1;
	m->am_ArgList = arg;
	m->am_MouseX = x - v->w.LeftEdge;
	m->am_MouseY = y - v->w.TopEdge;
	DoPut(v->icons, &m->am_Message, NT_MESSAGE);
}

static void Shot(const char *path) {
	int fd = HostOpen(path, 1), x, y;
	char head[32];
	unsigned char row[WIDTH * 3];

	if(fd < 0) return;
	HostWrite(fd, head, HostFormat(head, sizeof(head), "P6\n1024 768\n255\n", NULL));
	for(y = 0; y < HEIGHT; y++) {
		for(x = 0; x < WIDTH; x++) {
			ULONG c = Look(x, y);

			if(x == screen.MouseX && y == screen.MouseY) c = 0xff0000;
			row[3 * x] = c >> 16;
			row[3 * x + 1] = c >> 8;
			row[3 * x + 2] = c;
		}
		HostWrite(fd, row, sizeof(row));
	}
	HostClose(fd);
}

static int Number(char **s) {
	int n = 0, minus = 0, base = 10;

	while(**s == ' ') (*s)++;
	if(**s == '-') {
		minus = 1;
		(*s)++;
	}
	if((*s)[0] == '0' && (*s)[1] == 'x') {
		base = 16;
		*s += 2;
	}
	for(;; (*s)++) {
		int c = **s, d = c >= '0' && c <= '9' ? c - '0' : c >= 'a' && c <= 'f' ? c - 'a' + 10 : 99;

		if(d >= base) break;
		n = n * base + d;
	}
	return minus ? -n : n;
}

static void Key(int code, int with) {
	ULONG before = qualifier;

	qualifier |= with;
	Tell(intuitionBase.ActiveWindow, IDCMP_RAWKEY, code, NULL);
	Sleep(15000);
	Tell(intuitionBase.ActiveWindow, IDCMP_RAWKEY, code | IECODE_UP_PREFIX, NULL);
	qualifier = before;
	Sleep(15000);
}

static int User(char *args, int length, void *base) {
	int fd = HostOpen(inputFile, 0), n, i;
	char *text = Allocate(65536, 16, 1), *line, *next, *a;

	n = fd < 0 ? 0 : HostRead(fd, text, 65535);
	if(n < 0) n = 0;
	text[n] = 0;
	for(line = text; *line; line = next) {
		for(next = line; *next && *next != '\n'; next++) ;
		if(*next) *next++ = 0;
		for(a = line; *a && *a != ' '; a++) ;
		if(*a) *a++ = 0;
		Enter();
		if(debug) Message("os4run: %s %s\n", line, a);
		Leave();
		if(!strcmp(line, "wait")) for(i = Number(&a); i > 0; i -= 100) Sleep((i < 100 ? i : 100) * 1000);
		else if(!strcmp(line, "move")) {
			int x = Number(&a), y = Number(&a), fx = screen.MouseX, fy = screen.MouseY;

			for(i = 1; i <= 5; i++) {
				Move(fx + (x - fx) * i / 5, fy + (y - fy) * i / 5);
				Sleep(10000);
			}
		}
		else if(!strcmp(line, "down")) Button(Number(&a), 1);
		else if(!strcmp(line, "up")) Button(Number(&a), 0);
		else if(!strcmp(line, "click") || !strcmp(line, "dclick")) {
			int x = Number(&a), y = Number(&a), count = *line == 'd' ? 2 : 1;

			Move(x, y);
			for(i = 0; i < count; i++) {
				Sleep(30000);
				Button(1, 1);
				Sleep(30000);
				Button(1, 0);
			}
		}
		else if(!strcmp(line, "wheel")) {
			WORD data[4] = { 1, 0, 0, 0 };

			data[3] = Number(&a);
			// (the message points to the data itself)
			Tell(intuitionBase.ActiveWindow, IDCMP_EXTENDEDMOUSE, IMSGCODE_INTUIWHEELDATA, data);
		}
		else if(!strcmp(line, "key")) {
			int code = Number(&a);
			Key(code, Number(&a));
		}
		else if(!strcmp(line, "type")) for(; *a; a++) {
			for(i = 0; i < sizeof(keyMap) - 1; i++) {
				if(keyMap[i] == *a) Key(i, 0);
				else if(shiftMap[i] == *a) Key(i, 1);
				else continue;
				break;
			}
		}
		else if(!strcmp(line, "menu")) {
			int menu = Number(&a), item = Number(&a);
			Tell(intuitionBase.ActiveWindow, IDCMP_MENUPICK, FULLMENUNUM(menu, item, NOSUB), NULL);
		}
		else if(!strcmp(line, "shot")) {
			Enter();
			Shot(a);
			Leave();
		}
		else if(!strcmp(line, "drop")) {
			int x = Number(&a), y = Number(&a);

			while(*a == ' ') a++;
			Enter();
			Drop(x, y, a);
			Leave();
		}
		else if(!strcmp(line, "read")) {
			while((fd = HostOpen(a, 0)) < 0) Sleep(100000);
			n = HostRead(fd, text, 65535);
			HostClose(fd);
			text[n < 0 ? 0 : n] = 0;
			next = text;
		}
		else if(!strcmp(line, "break")) Break();
		else if(!strcmp(line, "quit")) HostExit(0);
	}
	return 0;
}

static void OpenScreen(void) {
	struct TagItem tags[] = { { NP_Entry, (ULONG)User }, { NP_Name, (ULONG)"user" }, { NP_Priority, 5 }, { NP_StackSize, 65536 }, { TAG_DONE, 0 } };

	List_New(&replies.mp_MsgList);
	replies.mp_Flags = PA_IGNORE;
	screen.Width = WIDTH;
	screen.Height = HEIGHT;
	screen.BarHeight = 15;
	screen.WBorLeft = screen.WBorRight = screen.WBorBottom = 4;
	screen.WBorTop = 4;
	screen.Font = &screenFont;
	screen.RastPort.BitMap = &screenMap;
	NewProcess(tags);
}

static void WindowsInit(void) {
#define X(name) SET(iIntuition, I, name)
	X(OpenWindowTagList); X(CloseWindow); X(LockPubScreen); X(UnlockPubScreen); X(ModifyIDCMP); X(SetWindowTitles); X(ChangeWindowBox);
	X(WindowLimits); X(WindowToFront); X(WindowToBack); X(ActivateWindow); X(SetWindowPointerA); X(GetPrefs); X(DisplayBeep);
	X(SetMenuStrip); X(ClearMenuStrip); X(ItemAddress); X(NewObjectA); X(DisposeObject); X(SetPointer);
#undef X
	SET(iGraphics, G, GetBitMapAttr);
	SET(iLayers, L, LockLayerInfo); SET(iLayers, L, UnlockLayerInfo); SET(iLayers, L, WhichLayer);
	SET(iGadTools, GT, GetVisualInfoA); SET(iGadTools, GT, FreeVisualInfo); SET(iGadTools, GT, CreateMenusA); SET(iGadTools, GT, LayoutMenusA); SET(iGadTools, GT, FreeMenus);
	SET(iKeymap, K, MapRawKey);
	SET(iWorkbench, W, AddAppWindowA); SET(iWorkbench, W, RemoveAppWindow);
	SET(iCyber, C, WritePixelArray); SET(iCyber, C, ReadPixelArray);
}
