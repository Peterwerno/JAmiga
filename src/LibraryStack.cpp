/*
 * File:    LibraryStack.cpp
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
 * This file implements the Library stack. This stack is an amiga-specific
 * thingy. It makes sure that it only opens libraries once, releases them
 * on shutdown and manages the library's mehods.
 */


/*
 * LIBRARYSTACKENTRY:
 */

#ifdef __AMIGA__

#include "LibraryStack.h"
#include "Exceptions.h"
#include "AmigaSpec.h"
#include <string.h>

// Create a new instance of LibraryStackEntry

LibraryStackEntry::LibraryStackEntry(Library *iLibPtr, char *iLibName, int iLibVersion) : Base() {
	libPtr = NULL;
	libName = NULL;
	libVersion = 0;

	libPtr = iLibPtr;
	libName = new char[strlen(iLibName) + 1];
	if(!libName) {
		errorCode = ERR_OUT_OF_MEMORY;
		return;
	}
	strcpy(libName, iLibName);
	libVersion = iLibVersion;
}

// Remove LibraryStackEntry from Memory

LibraryStackEntry::~LibraryStackEntry() {
	if(libName) delete[] libName;
	if(libPtr) CloseLibrary(libPtr);
}

// getLibrary: returns the library-pointer

Library *LibraryStackEntry::getLibrary() {
	return libPtr;
}

// getLibName: returns this Library's name

char *LibraryStackEntry::getLibName() {
	return libName;
}

// getLibVersion: returns this Library's version

int LibraryStackEntry::getLibVersion() {
	return libVersion;
}


/*
 * LIBRARYSTACK
 */

// Create a new instance of LibraryStack

LibraryStack::LibraryStack() {
	stackSize = LIBRARYSTACK_SIZE;
	stack = new LibraryStackEntry *[stackSize];
	if(!stack) {
		stackSize = 0;
		errorCode = ERR_OUT_OF_MEMORY;
		return;
	}

	for(int i=0; i<stackSize; stack[i++] = NULL);
}

// Remove LibraryStack from Memory

LibraryStack::~LibraryStack() {
	if(stack) {
		for(int i=0; i<stackSize; i++) {
			if(stack[i]) delete stack[i];
		}
		delete[] stack;
	}
}

// addEntry: adds an entry to the "stack" array

int LibraryStack::addEntry(LibraryStackEntry *newEntry) {
	int i;

	LockObject(this);
	for(i=0; i<stackSize; i++) {
		if(!stack[i]) {
			stack[i] = newEntry;
			UnLockObject(this);
			return i;
		}
	}

	// If flow gets here, enlarge array:

	LibraryStackEntry **newArray = new LibraryStackEntry *[stackSize*2];
	if(!newArray) {
		delete newEntry;
		UnLockObject(this);
		return CANNOT_OPEN_LIBRARY;
	}

	for(i=0; i<stackSize; i++) newArray[i] = stack[i];
	for(i=stackSize; i<(2*stackSize); i++) newArray[i] = NULL;

	LibraryStackEntry **helper = stack;
	stack = newArray;
	delete[] helper;
	stackSize *= 2;

	UnLockObject(this);
	return addEntry(newEntry);
}

// openLibrary: opens a new library

int LibraryStack::openLibrary(char *libName, int libVersion) {
	// First check, if library is already open
	for(int i=0; i<stackSize; i++) {
		if(stack[i]) {
			if(!strcmp(libName, stack[i]->getLibName()) && (stack[i]->getLibVersion() >= libVersion)) {
				return i;
			}
		}
	}

	// When flow gets here, need to open new Library

	Library *lib = OpenLibrary(libName, libVersion);
	if(!lib) return CANNOT_OPEN_LIBRARY;
	LibraryStackEntry *myEntry = new LibraryStackEntry(lib, libName, libVersion);
	if(!myEntry) {
		CloseLibrary(lib);
		return CANNOT_OPEN_LIBRARY;
	}
	else if(myEntry->getError() != 0) {
		delete myEntry;
		return CANNOT_OPEN_LIBRARY;
	}

	// Add entry to array:
	return addEntry(myEntry);
}

#endif
