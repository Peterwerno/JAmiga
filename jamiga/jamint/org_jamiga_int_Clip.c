/*
 * File:    jamiga/jamint/org_jamiga_int_Clip.c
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
 * org.jamiga.intuition.Clip: text in the Amiga's clipboard (unit 0 of
 * clipboard.device, an IFF FTXT file with CHRS chunks in ISO 8859-1).
 */

#include <exec/memory.h>
#include <exec/io.h>
#include <devices/clipboard.h>
#include <proto/exec.h>

#include "jni.h"
#include "jamint.h"
#include "org_jamiga_int_Clip.h"

extern struct SysBase *SysBase;

#define ID_FORM	0x464F524D
#define ID_FTXT	0x46545854
#define ID_CHRS	0x43485253

/* Longer texts are cut off */
#define MAX_TEXT 500000

struct ClipIO {
    struct MsgPort *port;
    struct IOClipReq *io;
};

static void CloseClip(struct ClipIO *c) {
    if(c->io) {
        if(c->io->io_Device) CloseDevice((struct IORequest *)c->io);
        DeleteIORequest((struct IORequest *)c->io);
    }
    if(c->port) DeleteMsgPort(c->port);
}

/* Opened with the first use and until the VM ends: a device that nobody uses
 * may be removed from memory and starts to count the clips anew then */
static struct ClipIO keep;

static BOOL OpenClip(struct ClipIO *c) {
    if(c != &keep && !keep.io && !OpenClip(&keep)) return FALSE;
    c->io = NULL;
    c->port = CreateMsgPort();
    if(c->port) c->io = (struct IOClipReq *)CreateIORequest(c->port, sizeof(struct IOClipReq));
    if(c->io) {
        if(!OpenDevice((CONST_STRPTR)"clipboard.device", PRIMARY_CLIP, (struct IORequest *)c->io, 0)) return TRUE;
        c->io->io_Device = NULL;
    }
    CloseClip(c);
    c->io = NULL;
    return FALSE;
}

/* Reads at io_Offset, which moves on; returns the number of bytes */
/* Called when the library is closed */
void JamintFreeClip(void) {
    if(keep.io) CloseClip(&keep);
    keep.io = NULL;
}

static ULONG ReadClip(struct ClipIO *c, APTR data, ULONG length) {
    c->io->io_Command = CMD_READ;
    c->io->io_Data = data;
    c->io->io_Length = length;
    if(DoIO((struct IORequest *)c->io)) return 0;
    return c->io->io_Actual;
}

/**
 * This method puts a text into the clipboard
 *
 * Class:   org_jamiga_int_Clip
 * Method:  nativeWrite
 * Type:    (Ljava/lang/String;)I
 *
 * @param env (JNIEnv *) the environment
 * @param clazz (jclass) the Clip class
 * @param text (jstring) the text; characters the Amiga does not have
 *                       become '?'
 * @return the number of the clip, see nativeCurrent(); 0: it did not work
 */
JNIEXPORT jint JNICALL Java_org_jamiga_intuition_Clip_nativeWrite(JNIEnv *env, jclass clazz, jstring text) {
    struct ClipIO c;
    jint result = 0, length = (*env)->GetStringLength(env, text), size, i;
    const jchar *chars;
    ULONG *file;

    if(length > MAX_TEXT) length = MAX_TEXT;
    size = 20 + ((length + 1) & ~1);
    file = AllocVec(size, MEMF_PUBLIC | MEMF_CLEAR);
    if(!file) return 0;
    chars = (*env)->GetStringChars(env, text, NULL);
    if(chars) {
        UBYTE *d = (UBYTE *)(file + 5);
        file[0] = ID_FORM;
        file[1] = size - 8;
        file[2] = ID_FTXT;
        file[3] = ID_CHRS;
        file[4] = length;
        for(i = 0; i < length; i++) d[i] = chars[i] < 256 ? chars[i] : '?';
        (*env)->ReleaseStringChars(env, text, chars);
        if(OpenClip(&c)) {
            c.io->io_Command = CMD_WRITE;
            c.io->io_ClipID = 0;
            c.io->io_Offset = 0;
            c.io->io_Data = (APTR)file;
            c.io->io_Length = size;
            if(!DoIO((struct IORequest *)c.io)) {
                result = c.io->io_ClipID;
                c.io->io_Command = CMD_UPDATE;
                if(DoIO((struct IORequest *)c.io)) result = 0;
            }
            CloseClip(&c);
        }
    }
    FreeVec(file);
    return result;
}

/**
 * This method returns the number of the clip that was written last. It
 * tells whether another program has put something into the clipboard.
 *
 * Class:   org_jamiga_int_Clip
 * Method:  nativeCurrent
 * Type:    ()I
 *
 * @return the number, 0 when there is no clipboard
 */
JNIEXPORT jint JNICALL Java_org_jamiga_intuition_Clip_nativeCurrent(JNIEnv *env, jclass clazz) {
    struct ClipIO c;
    jint result = 0;

    if(!OpenClip(&c)) return 0;
    c.io->io_Command = CBD_CURRENTWRITEID;
    if(!DoIO((struct IORequest *)c.io)) result = c.io->io_ClipID;
    CloseClip(&c);
    return result;
}

/**
 * This method reads the text from the clipboard
 *
 * Class:   org_jamiga_int_Clip
 * Method:  nativeRead
 * Type:    ()Ljava/lang/String;
 *
 * @return the text (jstring), null when the clipboard is empty or has
 *         something else
 */
JNIEXPORT jstring JNICALL Java_org_jamiga_intuition_Clip_nativeRead(JNIEnv *env, jclass clazz) {
    struct ClipIO c;
    ULONG head[3], length = 0, used = 0, left = 0;
    jchar *text = NULL;
    jstring result = NULL;
    BOOL found = FALSE;

    if(!OpenClip(&c)) return NULL;
    c.io->io_ClipID = 0;
    c.io->io_Offset = 0;
    if(ReadClip(&c, head, 12) == 12 && head[0] == ID_FORM && head[2] == ID_FTXT) {
        // The size of the file is known: no more characters than that
        length = head[1] < MAX_TEXT ? head[1] : MAX_TEXT;
        left = head[1] >= 4 ? head[1] - 4 : 0;
        text = AllocVec((length + 1) << 1, MEMF_PUBLIC);
        while(text && left >= 8 && ReadClip(&c, head + 1, 8) == 8) {
            ULONG size = head[2], next = c.io->io_Offset + ((size + 1) & ~1);
            left -= 8;
            if(size > left) size = left;
            if(head[1] == ID_CHRS) {
                UBYTE *bytes = (UBYTE *)(text + used);
                LONG i;
                if(size > length - used) size = length - used;
                size = ReadClip(&c, bytes, size);
                for(i = (LONG)size - 1; i >= 0; i--) text[used + i] = bytes[i];
                used += size;
                found = TRUE;
            }
            if(((head[2] + 1) & ~1) > left || (LONG)head[2] < 0) break;
            left -= (head[2] + 1) & ~1;
            c.io->io_Offset = next;
        }
        if(found) result = (*env)->NewString(env, text, used);
        if(text) FreeVec(text);
    }
    // Reading past the end tells the device that we are done
    c.io->io_Offset = 0x7FFFFFF0;
    ReadClip(&c, head, 1);
    CloseClip(&c);
    return result;
}
