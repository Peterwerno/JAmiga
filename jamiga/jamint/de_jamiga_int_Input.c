/*
 * File:    jamiga/jamint/de_jamiga_int_Input.c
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
 * This file contains the implementation of native methods of the class
 * de.jamiga.intuition.Input, for java.awt.Robot: it moves the mouse and
 * presses keys through input.device, so that all programs take it for the
 * user, and reads the pixels of the Workbench screen.
 */

#include <exec/memory.h>
#include <exec/io.h>
#include <devices/input.h>
#include <devices/inputevent.h>
#include <devices/keymap.h>
#include <intuition/intuition.h>
#include <intuition/screens.h>
#include <cybergraphx/cybergraphics.h>
#include <libraries/Picasso96.h>
#include <proto/exec.h>
#include <proto/dos.h>
#include <proto/intuition.h>
#include <proto/graphics.h>
#include <proto/keymap.h>
#include <proto/cybergraphics.h>
#include <proto/Picasso96.h>

#include "jni.h"
#include "de_jamiga_int_BitMap.h"
#include "de_jamiga_int_Input.h"

extern struct SysBase *SysBase;
extern struct DOSBase *DOSBase;
extern struct IntuitionBase *IntuitionBase;
extern struct GfxBase *GfxBase;

/* ----- input.device ----- */

/* Hands an event to input.device; the calling process waits until all
 * handlers have seen it */
static BOOL Send(struct InputEvent *event) {
    struct MsgPort *port = CreateMsgPort();
    struct IOStdReq *io;
    BOOL ok = FALSE;

    if(!port) return FALSE;
    io = (struct IOStdReq *)CreateIORequest(port, sizeof(struct IOStdReq));
    if(io) {
        if(!OpenDevice((CONST_STRPTR)"input.device", 0, (struct IORequest *)io, 0)) {
            io->io_Command = IND_WRITEEVENT;
            io->io_Flags = 0;
            io->io_Length = sizeof(struct InputEvent);
            io->io_Data = event;
            ok = DoIO((struct IORequest *)io) == 0;
            CloseDevice((struct IORequest *)io);
        }
        DeleteIORequest((struct IORequest *)io);
    }
    DeleteMsgPort(port);
    return ok;
}

static void Clear(struct InputEvent *event) {
    UBYTE *p = (UBYTE *)event;
    int i;
    for(i = 0; i < (int)sizeof(struct InputEvent); i++) p[i] = 0;
}

#define STEP	12	/* pixels at once */

static int Limit(int d) {
    return d > STEP ? STEP : d < -STEP ? -STEP : d;
}

/**
 * This method moves the mouse to a place on the Workbench screen
 *
 * Class:   de_jamiga_int_Input
 * Method:  nativeMove
 * Type:    (III)Z
 *
 * @param env (JNIEnv *) the environment
 * @param clazz (jclass) the Input class
 * @param x (jint) where
 * @param y (jint)
 * @param qualifier (jint) the keys and buttons that are down
 * @return whether it is there now
 */
JNIEXPORT jboolean JNICALL Java_de_jamiga_intuition_Input_nativeMove(JNIEnv *env, jclass clazz, jint x, jint y, jint qualifier) {
    struct Screen *scr = LockPubScreen(NULL);
    struct InputEvent event;
    struct IEPointerPixel place;
    int i, near = 0;
    BOOL there;

    if(!scr) return JNI_FALSE;
    if(x >= scr->Width) x = scr->Width - 1;
    if(y >= scr->Height) y = scr->Height - 1;
    if(x < 0) x = 0;
    if(y < 0) y = 0;

    Clear(&event);
    place.iepp_Screen = scr;
    place.iepp_Position.X = x;
    place.iepp_Position.Y = y;
    event.ie_Class = IECLASS_NEWPOINTERPOS;
    event.ie_SubClass = IESUBCLASS_PIXEL;
    event.ie_Code = IECODE_NOBUTTON;
    event.ie_Qualifier = qualifier;
    event.ie_EventAddress = &place;
    Send(&event);
    for(i = 0; i < 3 && !(there = scr->MouseX == x && scr->MouseY == y); i++) Delay(1);

    /* Where that does not work: in small steps, like the mouse itself. A
       mouse with acceleration (MorphOS) jumps over the place: smaller steps
       near it, and it may never be exact. */
    for(i = 0; !there && i < 400; i++) {
        int dx = x - scr->MouseX, dy = y - scr->MouseY;
        if(!dx && !dy) {
            there = TRUE;
            break;
        }
        if(dx >= -STEP && dx <= STEP && dy >= -STEP && dy <= STEP && near++ >= 4) {
            if(near > 20 && dx >= -2 && dx <= 2 && dy >= -2 && dy <= 2) break;
            if(dx > 1 || dx < -1) dx /= 2;
            if(dy > 1 || dy < -1) dy /= 2;
        }
        Clear(&event);
        event.ie_Class = IECLASS_RAWMOUSE;
        event.ie_Code = IECODE_NOBUTTON;
        event.ie_Qualifier = qualifier | IEQUALIFIER_RELATIVEMOUSE;
        event.ie_X = Limit(dx);
        event.ie_Y = Limit(dy);
        if(!Send(&event)) break;
        Delay(1);
    }
    UnlockPubScreen(NULL, scr);
    return there ? JNI_TRUE : JNI_FALSE;
}

/**
 * This method presses or releases a key or a mouse button
 *
 * Class:   de_jamiga_int_Input
 * Method:  nativeSend
 * Type:    (ZII)Z
 *
 * @param env (JNIEnv *) the environment
 * @param clazz (jclass) the Input class
 * @param key (jboolean) a key, not a button of the mouse
 * @param code (jint) which one, with IECODE_UP_PREFIX to release it
 * @param qualifier (jint) the keys and buttons that are down
 * @return whether input.device took it
 */
JNIEXPORT jboolean JNICALL Java_de_jamiga_intuition_Input_nativeSend(JNIEnv *env, jclass clazz, jboolean key, jint code, jint qualifier) {
    struct InputEvent event;
    BOOL ok;

    Clear(&event);
    event.ie_Class = key ? IECLASS_RAWKEY : IECLASS_RAWMOUSE;
    event.ie_Code = code;
    event.ie_Qualifier = key ? qualifier : qualifier | IEQUALIFIER_RELATIVEMOUSE;
    ok = Send(&event);
    /* AmigaOS 4 keeps the press of the right button back until the next event
       or tick, and mixes up the order when the release follows at once. A
       motion by nothing, a little later, makes it hand out the press. (Other
       systems tell the window about such a motion.) */
    if(ok && !key && code == IECODE_RBUTTON && FindResident((CONST_STRPTR)"petunia.library")) {
        Delay(1);
        event.ie_Code = IECODE_NOBUTTON;
        Send(&event);
    }
    return ok ? JNI_TRUE : JNI_FALSE;
}

/**
 * This method finds the key with a character on the keyboard of the user
 *
 * Class:   de_jamiga_int_Input
 * Method:  nativeFindKey
 * Type:    (I)I
 *
 * @param env (JNIEnv *) the environment
 * @param clazz (jclass) the Input class
 * @param c (jint) the character (ISO 8859-1)
 * @return its raw code, and in the upper 16 bits the qualifiers it needs;
 *         -1 when no key has it
 */
JNIEXPORT jint JNICALL Java_de_jamiga_intuition_Input_nativeFindKey(JNIEnv *env, jclass clazz, jint c) {
    struct Library *KeymapBase = OpenLibrary((CONST_STRPTR)"keymap.library", 36);
    UBYTE text = c, keys[8];
    LONG n;

    if(!KeymapBase) return -1;
    n = MapANSI((STRPTR)&text, 1, (STRPTR)keys, sizeof(keys) >> 1, NULL);
    CloseLibrary(KeymapBase);
    /* (two: with a dead key before it) */
    return n == 1 ? (jint)keys[1] << 16 | keys[0] : -1;
}

/**
 * This method tells if a window has messages that its listener has not taken
 *
 * Class:   de_jamiga_int_Input
 * Method:  nativePending
 * Type:    (I)Z
 *
 * @param env (JNIEnv *) the environment
 * @param clazz (jclass) the Input class
 * @param window (jint) the window, which must stay open meanwhile
 */
JNIEXPORT jboolean JNICALL Java_de_jamiga_intuition_Input_nativePending(JNIEnv *env, jclass clazz, jint window) {
    struct MsgPort *port = window ? ((struct Window *)window)->UserPort : NULL;
    return port && port->mp_MsgList.lh_Head->ln_Succ ? JNI_TRUE : JNI_FALSE;
}

/* ----- the pixels of the screen ----- */

/* Screens with more than 256 colours: a library for graphics cards does it */
BOOL JamintReadTrueColour(struct BitMap *bitMap, int x, int y, int w, int h, jint *out) {
    struct RastPort port, *rp = &port;
    struct Library *CyberGfxBase = OpenLibrary((CONST_STRPTR)"cybergraphics.library", 40);
    struct Library *P96Base;

    InitRastPort(rp);
    rp->BitMap = bitMap;
    if(CyberGfxBase) {
        LONG n = ReadPixelArray(out, 0, 0, w << 2, rp, x, y, w, h, RECTFMT_ARGB);
        CloseLibrary(CyberGfxBase);
        if(n > 0) return TRUE;
    }
    P96Base = OpenLibrary((CONST_STRPTR)"Picasso96API.library", 2);
    if(P96Base) {
        struct RenderInfo info;
        info.Memory = out;
        info.BytesPerRow = w << 2;
        info.pad = 0;
        info.RGBFormat = RGBFB_A8R8G8B8;
        p96ReadPixelArray(&info, 0, 0, rp, x, y, w, h);
        CloseLibrary(P96Base);
        return TRUE;
    }
    return FALSE;
}

/* Up to 256 colours: the pens, row by row */
static BOOL ReadPens(struct Screen *scr, struct RastPort *rp, int depth, int x, int y, int w, int h, jint *out) {
    struct RastPort row;
    UBYTE *line = AllocVec(((w + 15) & ~15) + 16, MEMF_ANY);
    jint *colours = AllocVec(256 << 2, MEMF_ANY | MEMF_CLEAR);
    int i;
    BOOL ok = FALSE;

    InitRastPort(&row);
    row.BitMap = AllocBitMap((w + 15) & ~15, 1, depth, 0, NULL);
    if(line && colours && row.BitMap) {
        JamintScreenColours(scr, colours);
        for(; h > 0; h--, y++) {
            ReadPixelLine8(rp, x, y, w, line, &row);
            for(i = 0; i < w; i++) *out++ = colours[line[i]];
        }
        ok = TRUE;
    }
    if(row.BitMap) {
        WaitBlit();
        FreeBitMap(row.BitMap);
    }
    if(colours) FreeVec(colours);
    if(line) FreeVec(line);
    return ok;
}

/**
 * This method reads a part of the Workbench screen
 *
 * Class:   de_jamiga_int_Input
 * Method:  nativeReadScreen
 * Type:    (IIII[I)Z
 *
 * @param env (JNIEnv *) the environment
 * @param clazz (jclass) the Input class
 * @param x (jint) the rectangle, which must lie on the screen
 * @param y (jint)
 * @param w (jint)
 * @param h (jint)
 * @param pixels (jintArray) receives w * h times 0xFFRRGGBB
 * @return whether the screen could be read
 */
JNIEXPORT jboolean JNICALL Java_de_jamiga_intuition_Input_nativeReadScreen(JNIEnv *env, jclass clazz, jint x, jint y, jint w, jint h, jintArray pixels) {
    struct Screen *scr = LockPubScreen(NULL);
    struct RastPort rp;
    BOOL ok = FALSE;
    jint *out;
    int depth, i, n = (*env)->GetArrayLength(env, pixels);

    if(!scr) return JNI_FALSE;
    if(x >= 0 && y >= 0 && w > 0 && h > 0 && x + w <= scr->Width && y + h <= scr->Height &&
       (out = (*env)->GetIntArrayElements(env, pixels, NULL))) {
        /* All windows, whatever they show: without a layer */
        InitRastPort(&rp);
        rp.BitMap = scr->RastPort.BitMap;
        depth = GetBitMapAttr(rp.BitMap, BMA_DEPTH);
        if(depth <= 8) ok = ReadPens(scr, &rp, depth, x, y, w, h, out);
        else {
            ok = JamintReadTrueColour(rp.BitMap, x, y, w, h, out);
            for(i = 0; i < n; i++) out[i] |= 0xFF000000;
        }
        (*env)->ReleaseIntArrayElements(env, pixels, out, 0);
    }
    UnlockPubScreen(NULL, scr);
    return ok ? JNI_TRUE : JNI_FALSE;
}
