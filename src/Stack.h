/*
 * File:    Stack.h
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
 * Defining all kinds of stacks that will be needed in the VM
 */

#ifndef STACK_H
#define STACK_H

#include "Java.h"
#include "Frame.h"
#include "Base.h"
#include "PackageLoader.h"

class FrameStack : public Base {
protected:
    Frame **stack;
    int stackSize;
    
    void removeFrame(int position);

public:
    FrameStack();
    virtual ~FrameStack();
    
    Frame *getNewFrame(int localSize, int iStackSize, Frame *parent, unsigned long threadHash, Java *iClassRef, int iMethodNum, unsigned long *threadSignal);
    void removeFrame(Frame *oldFrame);
    int hasReference(unsigned long hash);
};

class ClassStack : public Base {
protected:
    PackageLoader **loaders;
    int loaderCount;
    Java **classes;
    char **classNames;
    int classesCount;
    char *classPath;
    char *cpBackup;
    char **classPathList;
    int cpCount;
    
    virtual void scanClasspath();
    
public:
    ClassStack();
    virtual ~ClassStack();
    
    virtual void addHandler(PackageLoader *newHandler);
    virtual Java *loadClass(char *className);
    virtual Java *loadClassNoObject(char *className);
    virtual int registerClass(Java *newClass, char *className);
    virtual int hasClass(char *className);
    virtual void setClassPath(char *newClassPath);
    virtual char *getClassPath();
    virtual int getClassPathCount();
    virtual char *getClassPath(int num);
};

#define INITIALOBJECTSTACKSIZE	1024;

class ObjectStack : public Base {
protected:
    ObjectInfo **objects;
    int maxObjects;
    int refFinalize;
    
public:
    ObjectStack();
    virtual ~ObjectStack();
    
    virtual unsigned long getNewInstance(Java *classHandler);
    virtual ObjectInfo *getObjectInfo(unsigned long hashRef);
    
    virtual void garbageCollect();
    
    virtual void releaseAllLocks();
    
    virtual void runAllFinalizers();
};

#define NEWTHREADSTACKSIZE	20

class ThreadStack : public Base {
protected:
    int threadCount;
    unsigned long *threadHashs;
    int newThreadStack;
    int newThreadStackPtr;
    unsigned long *newThreads;
    
public:
    ThreadStack();
    virtual ~ThreadStack();
    
    virtual int getThreadCount();
    virtual int getTotalThreads();
    virtual void addThread(unsigned long hash);
    virtual unsigned long getThread(int threadNum);
    virtual void removeThread(unsigned long hash);
    virtual void removeThreadNum(int threadNum);
    
    virtual void pushNew(unsigned long hash);
    virtual unsigned long popNew();
    virtual int newStackSize();
};

extern ClassStack *globalClassStack;
extern FrameStack *globalFrameStack;
extern ThreadStack *globalThreadStack;
extern ObjectStack *globalObjectStack;

#endif
