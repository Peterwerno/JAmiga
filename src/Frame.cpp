/*
 * File:    Frame.cpp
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
 * Implements the Stack and local variable Frame for Java Methods
 */

#include "Frame.h"
#include "Exceptions.h"
#include "AmigaSpec.h"
#include <stdio.h>
#include <stdlib.h>

// Create a new Frame

Frame::Frame(int iMaxLocals, int iMaxStack, Frame *parentFrame, unsigned long newThreadHash, Java *iClassRef, int iMethodNum, unsigned long *iThreadSignal) {
    maxLocals = iMaxLocals;
    maxStack  = iMaxStack;
    parent    = parentFrame;
    stackPtr  = 0;
    threadHash= newThreadHash;
    locals = stack = NULL;
    errorCode = 0;
    classRef  = iClassRef;
    methodNum = iMethodNum;
    threadSignal = iThreadSignal;

    locals    = new unsigned long[maxLocals];
    if(!locals) errorCode = ERR_OUT_OF_MEMORY;
    stack     = new unsigned long[maxStack];
    if(!stack) {
        delete[] locals;
        errorCode = ERR_OUT_OF_MEMORY;
    }
}

// Dispose off frame

Frame::~Frame() {
    maxLocals = maxStack = stackPtr = 0;
    if(locals) delete[] locals;
    if(stack) delete[] stack;

    locals = stack = NULL;
}

// Resize local-variable segment

void Frame::resizeLocals(int newSize) {
    if(newSize <= maxLocals) return;
    LockObject(this);
    unsigned long *newLocals = new unsigned long[newSize];
    if(newLocals) {
        int i;
        for(i=0; i<maxLocals; i++) newLocals[i] = locals[i];
        for(i=maxLocals; i<newSize; newLocals[i++] = 0L);
        unsigned long *helper = locals;
        locals = newLocals;
        delete[] helper;
        maxLocals = newSize;
        UnLockObject(this);
    }
    else {
        UnLockObject(this);
        errorCode = ERR_OUT_OF_MEMORY;
    }
}

// Return a value from the local variable array

unsigned long Frame::get(int position) {
    if(position >= maxLocals) resizeLocals(position+1);
    if((position >= 0) && (position < maxLocals))
        return locals[position];
    else {
        errorCode = ERR_ARRAY_INDEX_OUT_OF_BOUNDS;
        return 0L;
    }
}

// Put a value into the local variable array

void Frame::set(int position, unsigned long value) {
    if(position >= maxLocals) resizeLocals(position+1);
    if((position >= 0) && (position < maxLocals))
        locals[position] = value;
    else
        errorCode = ERR_ARRAY_INDEX_OUT_OF_BOUNDS;
}

// Push a value on the stack

void Frame::push(unsigned long value) {
    if(stackPtr < maxStack)
        stack[stackPtr++] = value;
    else
        errorCode = ERR_STACK_OVERFLOW_ERROR;
}

// Pop a value from the stack

unsigned long Frame::pop() {
    if(stackPtr > 0)
        return stack[--stackPtr];
    errorCode = ERR_STACK_UNDERFLOW_ERROR;
    return 0L;
}

// Return a value which is "offset" steps off the top of the stack

unsigned long Frame::peek(int offset) {
    if(stackPtr - offset > 0)
        return stack[stackPtr - offset - 1];
    errorCode = ERR_STACK_UNDERFLOW_ERROR;
    return 0L;
}

// Return the locals as an array of unsigned longs

unsigned long *Frame::getLocals() {
    return locals;
}

// Return the size of the local-variable-array

int Frame::getLocalSize() {
    return maxLocals;
}

// Return the threadHash value for this Frame

unsigned long Frame::getThreadHash() {
    return threadHash;
}

// Set the threadHash value for this Frame

void Frame::setThreadHash(unsigned long newThreadHash) {
    threadHash = newThreadHash;
}

// Find a value in the local variable array or on the stack
// returns 1 if value was found or 0 if not
// this is needed for the Garbage Collection

int Frame::find(unsigned long value) {
    int i;
    for(i=0; i<maxLocals; i++)
        if(locals[i] == value) return 1;
    for(i=0; i<stackPtr; i++)
        if(stack[i] == value) return 1;

    return 0;
}

// Get the callerFrame of this Frame

Frame *Frame::getParent() {
    return parent;
}

// Get the class Ref

Java *Frame::getClassRef() {
    return classRef;
}

// Get the method Number

int Frame::getMethodNum() {
    return methodNum;
}

// Set the method Number

void Frame::setMethodNum(int iMethodNum) {
    methodNum = iMethodNum;
}

// Print the Frame Stacktrace...

void Frame::printStack() {
    LockObject(this);
    printf("The stack has %i elements, the locals have %i elements\n", (int)stackPtr, (int)maxLocals);
    for(int i=0; i<stackPtr; i++)
        printf("Stack Position %i shows %i\n", (int)i, (int)stack[i]);
    UnLockObject(this);
}
