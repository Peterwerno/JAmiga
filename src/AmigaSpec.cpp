/*
 * File:    AmigaSpec.cpp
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
 * Define Amiga-Specific identifiers, e.g. Forbid/Permit, etc.
 */

#include <stdio.h>
#include <stdlib.h>

#include "AmigaSpec.h"

#ifdef __AMIGA__
#include <proto/exec.h>
#include <proto/dos.h>
#include <proto/alib.h>
#include <proto/intuition.h>
//#include <clib/exec_protos.h>
//#include <clib/dos_protos.h>
//#include <clib/alib_protos.h>
//#include <clib/intuition_protos.h>
#include <exec/alerts.h>
//#include <clib/dos_protos.h>
//#include <debug.h>
#endif

#ifndef __AMIGA__

#include <sys/types.h>
#include <sys/mman.h>
#include <unistd.h>
#include <pthread.h>

void LockObject(Base *object) {
    if(object) object->lock();
}

void UnLockObject(Base *object) {
    if(object) object->unlock();
}

void *runProc(void *param) {
    void (*myProc)() = (void (*)())param;
    myProc();
    return NULL;
}

struct Process *CreateNewProcTags(unsigned long entryID, unsigned long proc, unsigned long stackID, unsigned long stackSize, unsigned long nameID, unsigned long procName, unsigned long endID) {
    Process *retVal = NULL;

    pthread_t tid;
    int result = pthread_create(&tid, NULL, runProc, (void *)proc);
    retVal =  new struct Process;
    if(retVal) retVal->dummy = result;
    return retVal;
}

struct MsgPort *CreatePort(char *portName, int priority) {
    MsgPort *retVal = new MsgPort;
    if(retVal) {
        retVal->mp_MsgList.lh_Head = NULL;
        pthread_mutex_init(&retVal->mutex, NULL);
        pthread_cond_init(&retVal->cond_var, NULL);
    }
    return retVal;
}

struct MsgPort *CreateMsgPort() {
    return CreatePort(NULL, 0);
}

void DeletePort(struct MsgPort *msgPort) {
    if(msgPort) {
        pthread_cond_destroy(&msgPort->cond_var);
        pthread_mutex_destroy(&msgPort->mutex);
        delete msgPort;
    }
}

void DeleteMsgPort(struct MsgPort *msgPort) {
    DeletePort(msgPort);
}

Base msgPortBase = Base();

void PutMsg(struct MsgPort *msgPort, struct Message *msg) {
    pthread_mutex_lock(&msgPort->mutex);
//    Forbid(&msgPortBase);

    Node *myNode = new Node;
    if(!myNode) return;

    myNode->ln_Succ = NULL;
    myNode->ln_Pred = (Node *)msg;
    if(msgPort->mp_MsgList.lh_Head) {
        struct Node *searchNode = msgPort->mp_MsgList.lh_Head;
        while(searchNode->ln_Succ) searchNode = searchNode->ln_Succ;
        searchNode->ln_Succ = myNode;
    }
    else {
        msgPort->mp_MsgList.lh_Head = myNode;
    }

    pthread_cond_signal(&msgPort->cond_var);
    pthread_mutex_unlock(&msgPort->mutex);
//    Permit(&msgPortBase);
}

void WaitPort(struct MsgPort *msgPort) {
    pthread_mutex_lock(&msgPort->mutex);
    while(!msgPort->mp_MsgList.lh_Head) pthread_cond_wait(&msgPort->cond_var,&msgPort->mutex);
    pthread_mutex_unlock(&msgPort->mutex);
}

struct Message *GetMsg(struct MsgPort *msgPort) {
    if(!msgPort) return NULL;
    LockObject(&msgPortBase);
    Message *retVal = NULL;
    Node *myNode = msgPort->mp_MsgList.lh_Head;
    if(myNode) {
        msgPort->mp_MsgList.lh_Head = myNode->ln_Succ;
        retVal = (Message *)myNode->ln_Pred;
        delete myNode;
    }
    UnLockObject(&msgPortBase);
    return retVal;
}

void ReplyMsg(struct Message *msg) {
    if(msg->mn_ReplyPort)
        PutMsg(msg->mn_ReplyPort, msg);
}

Base globalLock = Base();

void Forbid() {
    LockObject(&globalLock);
}

void Permit() {
    UnLockObject(&globalLock);
}

void Delay(unsigned long tm) {
    sleep(tm/20L);
}

void *AllocMem(unsigned long size, unsigned long params) {
//    return (void *)new char [size];
return NULL;
}

void FreeMem(void *ptr, unsigned long size) {
//    char *ptrc = (char *)ptr;
//    delete[] ptrc;
}

#else

void LockObject(Base *object) {
//    Forbid();
}

void UnLockObject(Base *object) {
//    Permit();
}

#endif


