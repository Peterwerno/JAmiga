/*
 * MouseRun.c - moves the mouse and presses keys (for ci/DndTest.java)
 *
 *   MouseRun m 100 50 d w 10 m 300 60 u
 *
 *   m x y   moves the mouse to this place of the front screen, in steps
 *   d, u    left mouse button down, up
 *   k, K    raw key code (decimal) down, up
 *   w n     waits n / 50 seconds
 *
 * It works through input.device, so all programs take it for the real mouse.
 *
 * Peter Werno <pwerno@gmx.de>, LGPL 2.1 or later
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <exec/types.h>
#include <exec/io.h>
#include <devices/input.h>
#include <devices/inputevent.h>
#include <intuition/intuition.h>
#include <intuition/intuitionbase.h>
#include <proto/exec.h>
#include <proto/dos.h>
#include <proto/intuition.h>

#define STEP	12	/* pixels at once */

static struct IOStdReq *io;
static struct InputEvent event;
static UWORD qualifier = 0;

static void Send(int class, int code, int dx, int dy) {
	memset(&event, 0, sizeof(event));
	event.ie_Class = class;
	event.ie_Code = code;
	event.ie_Qualifier = qualifier | (class == IECLASS_RAWMOUSE ? IEQUALIFIER_RELATIVEMOUSE : 0);
	event.ie_X = dx;
	event.ie_Y = dy;
	io->io_Command = IND_WRITEEVENT;
	io->io_Flags = 0;
	io->io_Length = sizeof(event);
	io->io_Data = &event;
	DoIO((struct IORequest *)io);
}

static int Limit(int d) {
	return d > STEP ? STEP : d < -STEP ? -STEP : d;
}

static void Move(int x, int y) {
	int i, near = 0, dx, dy;
	for(i = 0; i < 400; i++) {
		struct Screen *s = IntuitionBase->FirstScreen;
		dx = x - s->MouseX;
		dy = y - s->MouseY;
		if(!dx && !dy) return;
		/* An accelerated mouse (MorphOS) jumps over the place: smaller
		   steps, and it may never be exact */
		if(dx >= -STEP && dx <= STEP && dy >= -STEP && dy <= STEP && near++ >= 4) {
			if(near > 20 && dx >= -2 && dx <= 2 && dy >= -2 && dy <= 2) return;
			if(dx > 1 || dx < -1) dx /= 2;
			if(dy > 1 || dy < -1) dy /= 2;
		}
		Send(IECLASS_RAWMOUSE, IECODE_NOBUTTON, Limit(dx), Limit(dy));
		Delay(1);
	}
	printf("MouseRun: the mouse does not get to %d, %d\n", x, y);
}

static void Key(int code, int up) {
	int q = code == 0x60 ? IEQUALIFIER_LSHIFT : code == 0x61 ? IEQUALIFIER_RSHIFT : code == 0x63 ? IEQUALIFIER_CONTROL : 0;
	if(up) qualifier &= ~q;
	else qualifier |= q;
	Send(IECLASS_RAWKEY, code | (up ? IECODE_UP_PREFIX : 0), 0, 0);
}

int main(int argc, char **argv) {
	struct MsgPort *port = CreateMsgPort();
	int i;

	io = (struct IOStdReq *)CreateIORequest(port, sizeof(struct IOStdReq));
	if(!io || OpenDevice((STRPTR)"input.device", 0, (struct IORequest *)io, 0)) return 20;
	for(i = 1; i < argc; i++) {
		int a = i + 1 < argc ? atoi(argv[i + 1]) : 0, b = i + 2 < argc ? atoi(argv[i + 2]) : 0;
		switch(argv[i][0]) {
			case 'm': Move(a, b); i += 2; break;
			case 'd': qualifier |= IEQUALIFIER_LEFTBUTTON; Send(IECLASS_RAWMOUSE, IECODE_LBUTTON, 0, 0); break;
			case 'u': qualifier &= ~IEQUALIFIER_LEFTBUTTON; Send(IECLASS_RAWMOUSE, IECODE_LBUTTON | IECODE_UP_PREFIX, 0, 0); break;
			case 'k': Key(a, 0); i++; break;
			case 'K': Key(a, 1); i++; break;
			case 'w': Delay(a); i++; break;
		}
	}
	CloseDevice((struct IORequest *)io);
	DeleteIORequest((struct IORequest *)io);
	DeleteMsgPort(port);
	return 0;
}
