/*
 * Frame.cpp
 *
 * Implements the Stack and local variable frame
 * for Java Methods.
 *
 * Author: Peter Werno
 * (C) 17-Nov-2002
 */

#include <stdio.h>
#include <stdlib.h>
#include <clib/exec_protos.h>

#include "Frame.h"
#include "Exceptions.h"

#ifdef JDEBUG
	extern int debug;
#endif

// Create a new Frame

Frame::Frame(int iMaxLocals, int iMaxStack, Frame *parentFrame, unsigned long newThreadHash) {
	maxLocals = iMaxLocals;
	maxStack  = iMaxStack;
	parent    = parentFrame;
	stackPtr  = 0;
	threadHash= newThreadHash;

	locals    = new unsigned long[maxLocals];
	if(!locals) throw new OutOfMemoryException();
	stack     = new unsigned long[maxStack];
	if(!stack) {
		delete[] locals;
		throw new OutOfMemoryException();
	}
}

// Dispose off frame

Frame::~Frame() {
	maxLocals = maxStack = stackPtr = 0;
	if(locals) delete[] locals;
	if(stack)  delete[] stack;

	locals = stack = NULL;
}

void Frame::resizeLocals(int newSize) {
	if(newSize <= maxLocals) return;
	Forbid();
	unsigned long *newLocals = new unsigned long[newSize];
	if(newLocals) {
		int i;
		for(i=0; i<maxLocals; i++) newLocals[i] = locals[i];
		for(i=maxLocals; i<newSize; newLocals[i++]=0L);
		unsigned long *helper = locals;
		locals = newLocals;
		delete[] helper;
		maxLocals = newSize;
	}
	Permit();
}

// Return a value from the local variable array

unsigned long Frame::get(int position) {
	if(position >= maxLocals) resizeLocals(position+1);
	if((position >= 0) && (position < maxLocals)) {
		return locals[position];
	}
	else throw new IndexOutOfBoundsException();
}

// Put a value into the local variable array

void Frame::set(int position, unsigned long value) {
	if(position >= maxLocals) resizeLocals(position+1);
	if((position >= 0) && (position < maxLocals)) {
		locals[position] = value;
	}
	else throw new IndexOutOfBoundsException();
}

// Push a value on the stack

void Frame::push(unsigned long value) {
	if(stackPtr < maxStack) {
		stack[stackPtr++] = value;
	}
	else throw new StackOverflowException();
}

// Pop a value from the stack

unsigned long Frame::pop() {
	if(stackPtr > 0) {
		return stack[--stackPtr];
	}
#ifdef JDEBUG
	else if(debug) {
		Forbid();
		printf("Nothing to pull from stack !!!!\n");
		Permit();
		return 0L;
	}
#else
	else throw new StackOverflowException();
#endif
}

// Return a value which is "offset" steps
// off the top of the stack

unsigned long Frame::peek(int offset) {
	if(stackPtr - offset > 0) {
		return stack[stackPtr - offset - 1];
	}
	else throw new StackOverflowException();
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

// Find a value in the local variable array
// or the stack. Returns 1 if value was found or
// 0 if not

int Frame::find(unsigned long value) {
	int i;
	for(i=0; i<maxLocals; i++)
		if(locals[i] == value) return 1;

	for(i=0; i<stackPtr; i++)
		if(stack[i] == value) return 1;

	return 0;
}

// Get the callerFrame of this Frame!

Frame * Frame::getParent() {
	return parent;
}


void Frame::printStack() {
	Forbid();
	printf("The stack has %i elements, the locals have %i elements\n\n", (int)stackPtr, (int)maxLocals);
	for(int i=0; i<stackPtr; i++) {
		printf("Stack Position %i shows: %i\n", (int)i, (int)stack[i]);
	}
	Permit();
}