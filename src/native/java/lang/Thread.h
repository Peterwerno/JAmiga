/*
 * File:    native/java/lang/Thread.h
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
 * Definitions for native implementation of java.lang.Thread - class
 * A lot of things have changed in classpath 0.06 which will be reflected
 * here.
 */

#ifndef JAVA_LANG_THREAD_H
#define JAVA_LANG_THREAD_H

#include "Java.h"
#include "Frame.h"

class JThread : public Java {
protected:
    int ref_currentThread;
    int ref_yield;
    int ref_sleepJI;
    int ref_start;
    int ref_interrupted;
    int ref_isInterrupted;
    int ref_isAlive;
    int ref_countStackFrames;
    int ref_holdsLockL;
    int ref_nativeInitJ;
    int ref_nativeStopL;
    int ref_nativeInterrupt;
    int ref_nativeSuspend;
    int ref_nativeResume;
    int ref_nativeSetPriorityI;

    int refThreadSignal;
    
    virtual unsigned long j_currentThread(Frame *callerFrame);
    virtual unsigned long j_yield(Frame *callerFrame);
    virtual unsigned long j_sleepJI(Frame *callerFrame);
    virtual unsigned long j_start(Frame *callerFrame);
    virtual unsigned long j_interrupted(Frame *callerFrame);
    virtual unsigned long j_isInterrupted(Frame *callerFrame);
    virtual unsigned long j_isAlive(Frame *callerFrame);
    virtual unsigned long j_countStackFrames(Frame *callerFrame);
    virtual unsigned long j_holdsLockL(Frame *callerFrame);
    virtual unsigned long j_nativeInitJ(Frame *callerFrame);
    virtual unsigned long j_nativeStopL(Frame *callerFrame);
    virtual unsigned long j_nativeInterrupt(Frame *callerFrame);
    virtual unsigned long j_nativeSuspend(Frame *callerFrame);
    virtual unsigned long j_nativeResume(Frame *callerFrame);
    virtual unsigned long j_nativeSetPriorityI(Frame *callerFrame);
    
public:
    JThread();
    virtual ~JThread();
    
    virtual unsigned long runMethod(int methodNum, Frame *callerFrame);
    virtual void addObjectFields(ObjectInfo *objInstance);
};

#endif
