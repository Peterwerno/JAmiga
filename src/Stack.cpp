/*
 * File:    Stack.cpp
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
 * Implementation of all kinds of stacks that the VM requires
 */

#include <string.h>

#include "Stack.h"
#include "Exceptions.h"
#include "AmigaSpec.h"
#include "Java.h"
#include "StringRepository.h"
#include "JAmiga.h"

/******************** FRAMESTACK ********************/

// Create a new instance of FrameStack

FrameStack::FrameStack() : Base() {
    stack = NULL;
    stackSize = 0;
}

// Remove FrameStack from memory

FrameStack::~FrameStack() {
    if(stack) {
        for(int i=0; i<stackSize; i++) {
            if(stack[i]) delete stack[i];
        }
        delete[] stack;
    }
}

// getNewFrame: create a new stack frame

Frame *FrameStack::getNewFrame(int localSize, int iStackSize, Frame *parent, unsigned long threadHash, Java *iClassRef, int iMethodNum, unsigned long *threadSignal) {
    LockObject(this);
    if(threadHash == 0L) printf("ThreadHash in frame: %x\n", (int)threadHash);
    Frame *retVal = new Frame(localSize, iStackSize, parent, threadHash, iClassRef, iMethodNum, threadSignal);

    if(retVal) {
        Frame **helper = new Frame*[stackSize+1];
        if(!helper) {
            errorCode = ERR_OUT_OF_MEMORY;
            delete retVal;
            UnLockObject(this);
            return NULL;
        }

        for(int i=0; i<stackSize; i++) helper[i] = stack[i];
        helper[stackSize] = retVal;

        Frame **buffer = stack;
        stack = helper;
        if(buffer) delete[] buffer;
        stackSize++;
    }
    else {
        errorCode = ERR_OUT_OF_MEMORY;
    }
    UnLockObject(this);
    return retVal;
}

// removeFrame: removes a stack from from the list

void FrameStack::removeFrame(Frame *oldFrame) {
    LockObject(this);

    for(int i=0; i<stackSize; i++) {
        if(stack[i] == oldFrame) {
            removeFrame(i);
            break;
        }
    }
    if(oldFrame) delete oldFrame;

    UnLockObject(this);
}

// removeFrame: removes the nTH frame from the list

void FrameStack::removeFrame(int position) {
    int i;
    LockObject(this);

    Frame **helper = new Frame *[stackSize-1];
    if(!helper) {
        errorCode = ERR_OUT_OF_MEMORY;
        UnLockObject(this);
        return;
    }

    for(i=0; i<position; i++) helper[i] = stack[i];
    for(i=position+1; i<stackSize; i++) helper[i-1] = stack[i];

    Frame **buffer = stack;
    stackSize--;
    stack = helper;
    if(buffer) delete[] buffer;

    UnLockObject(this);
}

// hasReference: returns true, if a given reference appears on any of the frames
// required for garbage collection

int FrameStack::hasReference(unsigned long hash) {
    for(int i=0; i<stackSize; i++)
        if(stack[i]->find(hash)) return 1;
    return 0;
}


/******************** CLASSSTACK ********************/

// Create a new instance of ClassStack

ClassStack::ClassStack() : Base() {
    classes = NULL;
    classNames = NULL;
    loaders = NULL;
    loaderCount = 0;
    classesCount = 0;
    classPath = "";
    cpBackup = NULL;
    cpCount = NULL;
    classPathList = NULL;
}

// Remove ClassStack from Memory

ClassStack::~ClassStack() {
    int i;
    // Remove Loaders:
    if(loaders) {
        for(i=0; i<loaderCount; i++) {
            if(loaders[i]) delete loaders[i];
        }
        delete[] loaders;
    }

    // Remove Classes and Class-Name-List
    if(classes || classNames) {
        for(i=0; i<classesCount; i++) {
            if(classes) { if(classes[i]) delete classes[i]; }
				if(classNames) { if(classNames[i]) { delete[] classNames[i];} }
        }

        if(classes) delete[] classes;
        if(classNames) delete[] classNames;
    }

    // Remove the stripped classpath-stuff
    if(cpBackup) delete[] cpBackup;
    if(classPathList) delete[] classPathList;
}

void ClassStack::addHandler(PackageLoader *newHandler) {
    LockObject(this);
    PackageLoader **newLoaders = new PackageLoader *[loaderCount+1];
    if(!newLoaders) {
        errorCode = ERR_OUT_OF_MEMORY;
        UnLockObject(this);
        return;
    }

    for(int i=0; i<loaderCount; i++) newLoaders[i] = loaders[i];
    newLoaders[loaderCount] = newHandler;
    PackageLoader **helper = loaders;
    loaders = newLoaders;
    if(helper) delete[] helper;
    loaderCount++;

    UnLockObject(this);
}

// loadClass: loads and returns a new class

Java *ClassStack::loadClass(char *className) {

    if(!hasClass(className)) {
        Java *retVal = loadClassNoObject(className);
        return retVal;
    }
    else {
        for(int i=0; i<classesCount; i++) {
            if(!strcmp(classNames[i], className)) return classes[i];
        }
    }
    return NULL;
}

// loadClassNoObject: loads a class without generating a "class object"

Java *ClassStack::loadClassNoObject(char *className) {
    Java *retVal = NULL;
	 
	 for(int i=0; i<loaderCount; i++) {
        if(loaders[i]->handleClass(className)) {
            retVal = loaders[i]->loadClass(className);
        }
    }

    if(!retVal) {
        char *fullClassName = new char[strlen(className) + 8];
        if(!fullClassName) {
            errorCode = ERR_OUT_OF_MEMORY;
            return NULL;
        }
        strcpy(fullClassName, className);
        strcat(fullClassName, ".class");
        retVal = new Java(fullClassName);
        if(retVal) {
            if(retVal->getError() != 0) {
                delete retVal;
                retVal = NULL;
                Forbid();
                printf("STACK: Cannot load %s\n", className);
                Permit();
            }
        }
        delete[] fullClassName;
    }

    if(registerClass(retVal, className)) {
        return retVal;
    }
    else {
        delete retVal;
        return NULL;
    }
}

// registerClass: adds a loaded class to the list

int ClassStack::registerClass(Java *newClass, char *className) {
    LockObject(this);
    int i=0, offset=0;

    // First check, if class-name already exists
    if(hasClass(className)) {
        UnLockObject(this);
        return 0;
    }

    // Okay, add class in the list (alphabetically sorted)
    Java **newClassList = new Java *[classesCount+1];
    char **newClassNames= new char *[classesCount+1];

    for(i=0; i<classesCount; i++) {
        if(!offset) {
            if(strcmp(classNames[i], className) > 0) {
                newClassList[i] = newClass;
                newClassNames[i] = new char[strlen(className)+1];
                strcpy(newClassNames[i], className);
                offset = 1;
            }
        }
        newClassList[i+offset] = classes[i];
        newClassNames[i+offset]= classNames[i];
    }
    if(!offset) {
        newClassList[classesCount] = newClass;
        newClassNames[classesCount] = new char[strlen(className)+1];
        strcpy(newClassNames[classesCount], className);
    }

    Java **helper1 = classes;
    char **helper2 = classNames;

    classes = newClassList;
    classNames = newClassNames;
    classesCount++;

    delete[] helper1;
    delete[] helper2;

    UnLockObject(this);
    return 1;
}

// hasClass: returns true, if a class has been loaded into the list

int ClassStack::hasClass(char *className) {
    // COME BACK !!!! replace with quicksearch

    for(int i=0; i<classesCount; i++) {
        if(!strcmp(classNames[i], className)) return 1;
    }
    return 0;
}

// setClassPath: sets a new classpath

void ClassStack::setClassPath(char *newClassPath) {
    classPath = newClassPath;
    scanClasspath();
}

// getClassPath: returns the full classpath

char *ClassStack::getClassPath() {
    return classPath;
}

// getClassPath(i): returns the ith entry in the classpathlist

char *ClassStack::getClassPath(int i) {
    if((i>=0) && (i<cpCount))
        return classPathList[i];
    else
        return NULL;
}

// getClassPathCount: returns the number of entries in the classpath

int ClassStack::getClassPathCount() {
    return cpCount;
}

// scanClassPath: splits the classpath into many strings

void ClassStack::scanClasspath() {
    if(classPathList) delete[] classPathList;
    if(cpBackup) delete[] cpBackup;
    cpCount = 1;
    classPathList = NULL;
    cpBackup = new char[strlen(classPath)+1];
    strcpy(cpBackup, classPath);

    // Count commas:
    char *cpIt = cpBackup;
    while(*cpIt) {
        if(*cpIt == ',') cpCount++;
        cpIt++;
    }

    classPathList = new char *[cpCount];

    // Now replace , with 0x00 and arrange pointers

    int cpPos = 1;
    classPathList[0] = cpBackup;
    cpIt = cpBackup;

    while(*cpIt) {
        if(*cpIt == ',') {
            *cpIt = 0;
            cpIt++;
            classPathList[cpPos++] = cpIt;
        }
        if(*cpIt) cpIt++;
    }

    cpCount = cpPos;
}


/******************** OBJECTSTACK ********************/

// Create a new instance of ObjectStack

ObjectStack::ObjectStack() : Base() {
    maxObjects = INITIALOBJECTSTACKSIZE;
    objects = new ObjectInfo *[maxObjects];
    for(int i=0; i<maxObjects; objects[i++] = NULL);
}

// Remove ObjectStack from memory

ObjectStack::~ObjectStack() {
    if(objects) {
        for(int i=0; i<maxObjects; i++) {
                if(objects[i]) delete objects[i];
            objects[i] = NULL;
        }
        delete[] objects;
    }
}

// garbageCollect: removes all unnecessary references

void ObjectStack::garbageCollect() {
    // COME BACK !!!!
}

// getNewInstance: creates a new object instance and returns the hash

unsigned long ObjectStack::getNewInstance(Java *classHandler) {
    LockObject(this);
    long i;
    for(i=0L; i<maxObjects; i++) {
        if(!objects[i]) {
            // Okay, free memory found, create object here
            objects[i] = new ObjectInfo(classHandler, i | JAVA_REFBASE);
            UnLockObject(this);
            return i | JAVA_REFBASE;
        }
    }

    // If execution gets here, then new memory needs to be allocated:

    int nextMaxObjects = maxObjects + INITIALOBJECTSTACKSIZE;
    ObjectInfo **helper = new ObjectInfo *[nextMaxObjects];

    if(!helper) {
        errorCode = ERR_OUT_OF_MEMORY;
        UnLockObject(this);
        return JAVA_NULL;
    }

    for(i=0L; i<maxObjects; i++) helper[i] = objects[i];
    for(i=maxObjects; i<nextMaxObjects; i++) helper[i] = NULL;

    ObjectInfo **saver = objects;
    objects = helper;
    delete[] saver;
    maxObjects = nextMaxObjects;
    UnLockObject(this);

    return getNewInstance(classHandler);
}

// getObjectInfo: returns the ObjectInfo object (by hash)

ObjectInfo *ObjectStack::getObjectInfo(unsigned long hashRef) {
    long index = hashRef & JAVA_REFMASK;

    if(((hashRef & JAVA_NULL) != JAVA_REFBASE) ||
       (index >= maxObjects)) return NULL;

    return objects[index];
}

// releaseAllLocks: This is the shutdown sequence to make sure JAMiga
// really exits!

void ObjectStack::releaseAllLocks() {
    for(int i=0; i<maxObjects; i++) {
        ObjectInfo *currObj = objects[i];
        if(currObj) {
            if(currObj->monitor) currObj->monitor->releaseAllLocks();
        }
    }
}

// runAllFinalizers: This is called upon shutdown. It runs the finalizers
// on all open objects

extern int debug;

void ObjectStack::runAllFinalizers() {
    refFinalize = globalStringRepository->addString("finalize()V");
    unsigned long *threadSignal = new unsigned long;
    if(threadSignal) *threadSignal = THREAD_SIGNAL_NONE;
    Frame *myFrame = globalFrameStack->getNewFrame(100, 100, NULL, JAVA_NULL, NULL, 0, threadSignal);
    if(myFrame) {
        for(int i=0; i<maxObjects; i++) {
            ObjectInfo *myInf = objects[i];
            if(myInf) {
                Java *handler = myInf->getClassHandler();
                if(handler) {
                    if(debug) {
                        Forbid();
                        printf("Running finalizer for %x -> %s\n", (int)(JAVA_REFBASE | i), handler->getClassName());
                        Permit();
                    }
                    myFrame->push(JAVA_REFBASE | i);
                    handler->runMethod(refFinalize, myFrame);
                }
            }
        }
        globalFrameStack->removeFrame(myFrame);
    }
}

/******************** THREADSTACK ********************/

// Create a new instance of ThreadStack

ThreadStack::ThreadStack() : Base() {
    threadCount = 0;
    threadHashs = NULL;
    newThreadStack = 20;
    newThreadStackPtr = 0;
    newThreads = new unsigned long[NEWTHREADSTACKSIZE];
    if(!newThreads) errorCode = ERR_OUT_OF_MEMORY;
}

// Remove thread stack from memory

ThreadStack::~ThreadStack() {
    if(threadHashs) delete[] threadHashs;
    if(newThreads)  delete[] newThreads;
}

// getThreadCount: returns the number of RUNNING threads

int ThreadStack::getThreadCount() {
    return threadCount;
}

// getTotalThreads: returns the number of RUNNING and WAITING threads

int ThreadStack::getTotalThreads() {
    return threadCount + newThreadStackPtr;
}

// addThread: puts a new Thread in the RUNNING THREADS list

void ThreadStack::addThread(unsigned long hash) {
    LockObject(this);
    unsigned long *help = new unsigned long[threadCount + 1];
    if(!help) {
        errorCode = ERR_OUT_OF_MEMORY;
        UnLockObject(this);
        return;
    }

    for(int i=0; i<threadCount; i++) help[i] = threadHashs[i];
    help[threadCount] = hash;
    unsigned long *helper = threadHashs;
    threadHashs = help;
    delete[] helper;
    threadCount++;
    UnLockObject(this);
}

// getThread: returns the "threadNum"th entry in the RUNNING THREADS list

unsigned long ThreadStack::getThread(int threadNum) {
    unsigned long retVal = JAVA_NULL;
    LockObject(this);
    if((threadNum >= 0) && (threadNum < threadCount)) retVal = threadHashs[threadNum];
    UnLockObject(this);
    return retVal;
}

// removeThread: removes a thread from the RUNNING THREADS list

void ThreadStack::removeThread(unsigned long hash) {
    LockObject(this);
    for(int i=0; i<threadCount; i++) {
        if(threadHashs[i] == hash) {
            removeThreadNum(i);
            break;
        }
    }
    UnLockObject(this);
}

// removeThreadNum: removes the "threadNum"th entry from the RUNNING THREADS list

void ThreadStack::removeThreadNum(int threadNum) {
    LockObject(this);
    if((threadNum >= 0) && (threadNum < threadCount)) {
        unsigned long *help = new unsigned long[threadCount - 1];
        int i;

        for(i=0; i<threadNum; i++) {
            help[i] = threadHashs[i];
        }

        for(i=threadNum+1; i<threadCount; i++) {
            help[i-1] = threadHashs[i];
        }

        unsigned long *helper = threadHashs;
        threadHashs = help;
        delete[] helper;
        threadCount--;
    }

    UnLockObject(this);
}

// pushNew: adds a new thread to the NEW THREADS list

void ThreadStack::pushNew(unsigned long hash) {
    LockObject(this);
    if(newThreadStackPtr >= NEWTHREADSTACKSIZE) {
        errorCode = ERR_THREADSTACK_OVERFLOW;
        UnLockObject(this);
        return;
    }

    newThreads[newThreadStackPtr++] = hash;
    UnLockObject(this);
}

// popNew: returns a thread-hash that is waiting to be put in the RUNNING MODE

unsigned long ThreadStack::popNew() {
    unsigned long retVal = JAVA_NULL;
    LockObject(this);
    if(newThreadStackPtr > 0) retVal = newThreads[--newThreadStackPtr];
    UnLockObject(this);
    return retVal;
}

// newStackSize: returns the number of Threads that are waiting to be put in RUNNING MODE

int ThreadStack::newStackSize() {
    return newThreadStackPtr;
}
