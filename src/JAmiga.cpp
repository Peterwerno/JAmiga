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

#include<math.h>

ThreadStack *globalThreadStack;
ClassStack  *globalClassStack;
ObjectStack *globalObjectStack;
FrameStack  *globalFrameStack;
FileStack   *globalFileStack;

struct IntuitionBase *IntuitionBase;
struct Library *GfxBase;
struct Library *SocketBase;

int openAllLibraries() {
	IntuitionBase =  NULL;
	GfxBase = NULL;
	SocketBase = NULL;

	if(IntuitionBase = (struct IntuitionBase *)OpenLibrary("intuition.library", 33L)) {
		if(GfxBase = OpenLibrary("graphics.library", 33L)) {
			if(SocketBase = OpenLibrary("bsdsocket.library", 0L)) {
				return 1;
			}
			else {
				CloseLibrary(GfxBase);
				CloseLibrary((Library *)IntuitionBase);
				IntuitionBase = NULL;
				GfxBase = NULL;
				return 0;
			}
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
	if(SocketBase) CloseLibrary(SocketBase);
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
							loadInitialClasses();

							monitor(argc, argv);

							delete globalFileStack;
						}
						else
							printf("Cannot allocate sufficient memory for Virtual Machine!\n");
						delete globalFrameStack;
					}
					else
						printf("Cannot allocate sufficient memory for Virtual Machine!\n");
#ifdef JDEBUG
	if(debug > 1) {
		Forbid();
		printf("Main line 1\n");
		Permit();
		Delay(50);
	}
#endif
					delete globalObjectStack;
				}
				else
					printf("Cannot allocate sufficient memory for Virtual Machine!\n");
#ifdef JDEBUG
	if(debug > 1) {
		Forbid();
		printf("Main line 2\n");
		Permit();
		Delay(50);
	}
#endif
				delete globalClassStack;
			}
			else
				printf("Cannot allocate sufficient memory for Virtual Machine!\n");
#ifdef JDEBUG
	if(debug > 1) {
		Forbid();
		printf("Main line 3\n");
		Permit();
		Delay(50);
	}
#endif
			delete globalThreadStack;
		}
		else
			printf("Cannot allocate sufficient memory for Virtual Machine!\n");

#ifdef JDEBUG
	if(debug > 1) {
		Forbid();
		printf("Main line 4\n");
		Permit();
		Delay(50);
	}
#endif
		closeAllLibraries();
	}
	else {
		printf("Cannot open Libraries\n");
	}

#ifdef JDEBUG
	if(debug > 1) {
		Forbid();
		printf("Main line 5\n");
		Permit();
		Delay(50);
	}
#endif
	return 0;
}
