/*
 * File:    Frame.h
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
 * Definition of the Frame class
 */

#ifndef FRAME_H
#define FRAME_H

#include "Base.h"

class Java;

class Frame : public Base {
protected:
    int maxLocals;
    int maxStack;
    
    unsigned long *locals;
    unsigned long *stack;
    unsigned long threadHash;
    Java *classRef;
    int methodNum;
    int stackPtr;
    Frame *parent;
    
    virtual void resizeLocals(int newSize);
    
public:
    unsigned long *threadSignal;
    
    Frame(int iMaxLocals, int iMaxStack, Frame *parentFrame, unsigned long newThreadHash, Java *iClassRef, int iMethodNum, unsigned long *iThreadSignal);
    virtual ~Frame();
    
    virtual unsigned long get(int position);
    virtual void set(int position, unsigned long value);
    virtual void push(unsigned long value);
    virtual unsigned long pop();
    virtual unsigned long peek(int offset);
    virtual int find(unsigned long value);
    
    virtual unsigned long *getLocals();
    virtual int getLocalSize();
    
    virtual unsigned long getThreadHash();
    virtual void setThreadHash(unsigned long newThreadHash);
    
    virtual Frame *getParent();
    virtual Java *getClassRef();
    virtual int getMethodNum();
    virtual void setMethodNum(int iMethodNum);
    
    virtual void printStack();
};

#endif


