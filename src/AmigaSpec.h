/*
 * File:    AmigaSpec.h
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
 * This file includes all required amiga-libraries when on an amiga or defines
 * replacement-procedures otherwise
 *
 * this should be determined with the __AMIGA__ define
 */

#ifndef AMIGASPEC_H
#define AMIGASPEC_H

#include "Base.h"

#ifdef __AMIGA__
#include <proto/exec.h>
#include <proto/dos.h>
#include <proto/alib.h>
#include <proto/intuition.h>
//#include <clib/exec_protos.h>
//#include <clib/dos_protos.h>
//#include <clib/alib_protos.h>
//#include <clib/intuition_protos.h>
#include <intuition/intuition.h>
#endif

#ifndef __AMIGA__

#include <pthread.h>

#define NP_Entry	0
#define NP_StackSize	1
#define NP_Name		2
#define TAG_END		100

typedef unsigned long ULONG;
typedef unsigned short UWORD;
typedef signed short WORD;
typedef unsigned char UBYTE;
typedef signed char BYTE;
typedef void * APTR;

struct Process {
    int dummy;
};

struct Window {
    int dummy;
};

struct Node {
    struct Node *ln_Succ;
    struct Node *ln_Pred;
    UBYTE  ln_Type;
    BYTE   ln_Pri;
    char  *ln_Name;
};

struct List {
    struct Node *lh_Head;
    struct Node *lh_Tail;
    struct Node *lh_TailPred;
    UBYTE  lh_Type;
    UBYTE  l_pad;
};

struct MsgPort {
    struct Node mp_Node;
    UBYTE  mp_Flags;
    UBYTE  mp_SigBit;
    void  *mp_SigTask;
    struct List mp_MsgList;
    pthread_mutex_t mutex;
    pthread_cond_t cond_var;
};

struct Message {
    struct Node mn_Node;
    struct MsgPort *mn_ReplyPort;
    UWORD  mn_Length;
};

struct IntuiMessage {
    struct Message ExecMessage;
    ULONG Class;
    UWORD Code;
    UWORD Qualifier;
    APTR IAddress;
    WORD MouseX, MouseY;
    ULONG Seconds, Micros;
    struct Window *IDCMPWindow;
    struct IntuiMessage *specialLink;
};

struct Process *CreateNewProcTags(unsigned long entryID, unsigned long proc, unsigned long stackID, unsigned long stackSize, unsigned long nameID, unsigned long procName, unsigned long endID);
struct MsgPort *CreatePort(char *portName, int priority);
struct MsgPort *CreateMsgPort();
void DeletePort(struct MsgPort *msgPort);
void DeleteMsgPort(struct MsgPort *msgPort);
void PutMsg(struct MsgPort *msgPort, struct Message *msg);
void ReplyMsg(struct Message *msg);
void WaitPort(struct MsgPort *msgPort);
struct Message *GetMsg(struct MsgPort *msgPort);
void Forbid();
void Permit();
void Delay(unsigned long tm);
void *AllocMem(unsigned long size, unsigned long params);
void FreeMem(void *, unsigned long size);

#endif

void LockObject(Base *object);
void UnLockObject(Base *object);

#endif
