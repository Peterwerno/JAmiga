/*
 * File:    LibraryStack.h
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
 * This file defines the LibraryStack class and a necessary LibraryStackEntry class
 * These classes will be used to track resources of Amiga Libraries.
 */
#ifdef __AMIGA__
#ifndef LIBRARYSTACK_H
#define LIBRARYSTACK_H

#include "Base.h"
#include "AmigaSpec.h"

#define CANNOT_OPEN_LIBRARY	-1

#define LIBRARYSTACK_SIZE	16

class LibraryStackEntry : public Base {
protected:
	Library *libPtr;
	char *libName;
	int libVersion;
	
public:
	LibraryStackEntry(Library *iLibPtr, char *iLibName, int iLibVersion);
	virtual ~LibraryStackEntry();
	
	virtual Library *getLibrary();
	virtual char *getLibName();
	virtual int getLibVersion();
};

class LibraryStack : public Base {
protected:
	int stackSize;
	LibraryStackEntry **stack;
	
	virtual int addEntry(LibraryStackEntry *newEntry);

public:
	LibraryStack();
	virtual ~LibraryStack();
	
	int openLibrary(char *libName, int libVersion);
};

extern LibraryStack *globalLibraryStack;

#endif

#endif
