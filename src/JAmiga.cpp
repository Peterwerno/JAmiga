/*
 * JAmiga.cpp
 *
 * This is the main file for the JAmiga Project. It contains
 * all global variable-definitions and the main-class. **
 *
 * Version: 1.0
 * Author:  Peter Werno
 * (C) P.Werno 04-Nov-2002
 */

#include <stdio.h>
#include <clib/dos_protos.h>

#include <clib/exec_protos.h>
#include <clib/alib_protos.h>
#include <dos/dostags.h>

#include "JAmiga.h"
#include "monitor.h"
#include "Stack.h"
#include "Java.h"
#include "JavaStream.h"
#include <intuition/intuitionbase.h>

#include <math.h>

char *VERSION = "$VER: JAmiga V0.0.0.0.0.6 (25.07.2003) (C)2003 jamiga.org\n";

ThreadStack *globalThreadStack;
ClassStack  *globalClassStack;
ObjectStack *globalObjectStack;
FrameStack  *globalFrameStack;
FileStack   *globalFileStack;

struct IntuitionBase *IntuitionBase;
struct Library *GfxBase;

int openAllLibraries() {
	IntuitionBase =  NULL;
	GfxBase = NULL;

	if(IntuitionBase = (struct IntuitionBase *)OpenLibrary("intuition.library", 33L)) {
		if(GfxBase = OpenLibrary("graphics.library", 33L)) {
			return 1;
		}
		else {
			CloseLibrary((Library *)IntuitionBase);
			IntuitionBase = NULL;
			return 0;
		}
	}
	return 0;
}

void closeAllLibraries() {
	if(GfxBase) CloseLibrary(GfxBase);
	if(IntuitionBase) CloseLibrary((Library *)IntuitionBase);
}

int main(int argc, char *argv[]) {
	if(openAllLibraries()) {
		globalThreadStack = new ThreadStack();
		if(globalThreadStack) {
			globalClassStack = new ClassStack();
			if(globalClassStack) {
				globalObjectStack = new ObjectStack();
				if(globalObjectStack) {
					globalFrameStack = new FrameStack();
					if(globalFrameStack) {
						globalFileStack = new FileStack();
						if(globalFileStack) {
							monitor(argc, argv);

							delete globalFileStack;
						}
						else
							printf("Cannot allocate sufficient memory for Virtual Machine!\n");
						delete globalFrameStack;
					}
					else
						printf("Cannot allocate sufficient memory for Virtual Machine!\n");
					delete globalObjectStack;
				}
				else
					printf("Cannot allocate sufficient memory for Virtual Machine!\n");
				delete globalClassStack;
			}
			else
				printf("Cannot allocate sufficient memory for Virtual Machine!\n");
			delete globalThreadStack;
		}
		else
			printf("Cannot allocate sufficient memory for Virtual Machine!\n");

		closeAllLibraries();
	}
	else {
		printf("Cannot open Libraries\n");
	}

	return 0;
}
