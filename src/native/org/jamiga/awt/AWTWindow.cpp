/*
 * File:    native/org/jamiga/awt/AWTFrame.cpp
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
 * Implementation of a window frame
 */

#include "native/org/jamiga/awt/AWTWindow.h"
#include "StringRepository.h"
#include "Stack.h"
#include "AmigaSpec.h"
#include "native/org/jamiga/awt/JAmigaAWTPackageLoader.h"

#ifdef __AMIGA__

// Create a new instance of JAWTFrame

JAWTWindow::JAWTWindow() : Java() {
	load("org/jamiga/awt/JAmigaWindowPeer.class");

	ref_initL         = globalStringRepository->addString("<init>(Ljava/awt/Window;)V");
	ref_setVisibleZ   = globalStringRepository->addString("setVisible(Z)V");
	ref_toFront       = globalStringRepository->addString("toFront()V");
	ref_toBack        = globalStringRepository->addString("toBack()V");
	ref_dispose       = globalStringRepository->addString("dispose()V");
	ref_setBoundsIIII = globalStringRepository->addString("setBounds(IIII)V");

	refNewWindow    = globalStringRepository->addString("<newwindow>");
	refWindow       = globalStringRepository->addString("<window>");
	refX            = globalStringRepository->addString("x");
	refY            = globalStringRepository->addString("y");
	refWidth        = globalStringRepository->addString("width");
	refHeight       = globalStringRepository->addString("height");
	refTitle        = globalStringRepository->addString("title");
	refLength       = globalStringRepository->addString("<length>");
	refContent      = globalStringRepository->addString("<content>");
	refSize         = globalStringRepository->addString("<size>");
	refncomponents  = globalStringRepository->addString("ncomponents");
	refComponent    = globalStringRepository->addString("component");
	refTarget       = globalStringRepository->addString("target");
	refPeer         = globalStringRepository->addString("peer");

	refRepaintJIIII = globalStringRepository->addString("repaint(JIIII)V");
	refCreateAndAddI= globalStringRepository->addString("createAndAdd(I)V");
}

// Remove JAWTFrame from memory

JAWTWindow::~JAWTWindow() {
	// Do nothing (yet)!
}

// runMethod: Filter native methods:

unsigned long JAWTWindow::runMethod(int methodNum, Frame *callerFrame) {
	if(!(status & JAVA_STATUS_INITIALIZED)) initialize();

	if(methodNum == ref_initL) return j_initL(methodNum, callerFrame);
	if(methodNum == ref_setVisibleZ) return j_setVisibleZ(callerFrame);
	if(methodNum == ref_toFront) return j_toFront(callerFrame);
	if(methodNum == ref_toBack) return j_toBack(callerFrame);
	if(methodNum == ref_dispose) return j_dispose(methodNum, callerFrame);
	if(methodNum == ref_setBoundsIIII) return j_setBoundsIIII(methodNum, callerFrame);
	return Java::runMethod(methodNum, callerFrame);
}

// j_initL: initialize values etc.

extern unsigned long eventQueueRef;
extern Java *eventQueueClass;
void loadSystemEventQueue();

unsigned long JAWTWindow::j_initL(int methodNum, Frame *callerFrame) {
	unsigned long target = callerFrame->pop();
	unsigned long me = callerFrame->pop();

	Forbid();
	printf("in Window::init\n");
	Permit();
	callerFrame->push(me);
	callerFrame->push(target);
	unsigned long exc = Java::runMethod(methodNum, callerFrame);
	if(exc != 0L) return exc;

	ObjectInfo *objInf = globalObjectStack->getObjectInfo(me);
	ObjectInfo *tarInf = globalObjectStack->getObjectInfo(target);
	if(!objInf || !tarInf) return newException("java/lang/NullPointerException", callerFrame);
	ObjectField *nwField = objInf->addField(refNewWindow, "G");
	ObjectField *wnField = objInf->addField(refWindow, "G");
	if(!nwField || !wnField) return newException("java/lang/NullPointerException", callerFrame);
	if(!eventQueueClass) loadSystemEventQueue();

	NewWindow *myNewWin = new NewWindow;

	// Set x,y,width,size;
	ObjectField *tarField = tarInf->getField(refX);
	myNewWin->LeftEdge = (tarField?tarField->getLong():0);
	tarField = tarInf->getField(refY);
	myNewWin->TopEdge  = (tarField?tarField->getLong():0);
	tarField = tarInf->getField(refWidth);
	myNewWin->Width    = (tarField?(tarField->getLong() > 0?tarField->getLong():100):100);
	tarField = tarInf->getField(refHeight);
	myNewWin->Height   = (tarField?(tarField->getLong() > 0?tarField->getLong():100):100);
	myNewWin->Flags    = WFLG_SIZEGADGET | WFLG_DRAGBAR | WFLG_DEPTHGADGET | WFLG_HASZOOM | WFLG_CLOSEGADGET | WFLG_ACTIVATE | WFLG_GIMMEZEROZERO | WFLG_REPORTMOUSE;
	myNewWin->FirstGadget = NULL;
	myNewWin->CheckMark   = NULL;
	myNewWin->MinWidth = 75;
	myNewWin->MinHeight = 15;
	myNewWin->MaxWidth = ~0; // screenWidth;
	myNewWin->MaxHeight = ~0; //  screenHeight;
	tarField = tarInf->getField(refTitle);
	if(tarField) {
		ObjectInfo *objInf = globalObjectStack->getObjectInfo(tarField->getLong());
		unsigned long length = 0L;
		unsigned short *content = NULL;
		ObjectField *strField = objInf->getField(refLength);
		if(strField) length = strField->getLong();
		strField = objInf->getField(refContent);
		if(strField) content = (unsigned short *)strField->getGeneric();
		int refID = globalStringRepository->addJavaString(length, content);
		myNewWin->Title = (UBYTE *)globalStringRepository->getEntry(refID)->getCString();
	}
	else
		myNewWin->Title       = (UBYTE *)"";
	myNewWin->Type = WBENCHSCREEN;
	nwField->setGeneric((char *)myNewWin);
	return 0L;
}

// j_setVisibleZ: shows or hides the window

unsigned long JAWTWindow::j_setVisibleZ(Frame *callerFrame) {
	Forbid();
	printf("in Window::setVisible()\n");
	Permit();
	Delay(10);
	unsigned long visible = callerFrame->pop();
	unsigned long me = callerFrame->pop();
	ObjectInfo *objInf = globalObjectStack->getObjectInfo(me);
	if(!objInf) return newException("java/lang/NullPointerException", callerFrame);
	ObjectField *nwField = objInf->getField(refNewWindow);
	ObjectField *wnField = objInf->getField(refWindow);
	if(!nwField || !wnField) return newException("java/lang/NullPointerException", callerFrame);

	NewWindow *newWin = (NewWindow *) nwField->getGeneric();
	Window *win = (Window *)wnField->getGeneric();

	if(visible) {
		if(!win) {
			win = OpenWindow(newWin);

			for(;;) {
				ObjectField *targetField = objInf->getField(refTarget);
				Forbid(); printf("Check 1\n"); Permit();
				if(!targetField) break;
				ObjectInfo *targetInf = globalObjectStack->getObjectInfo(targetField->getLong());
				Forbid(); printf("Check 2\n"); Permit();
				if(!targetInf) break;

				unsigned long ncomponents;
				unsigned long refComp;

				targetField = targetInf->getField(refncomponents);
				Forbid(); printf("Check 3\n"); Permit();
				if(!targetField) break;
				ncomponents = targetField->getLong();
				targetField = targetInf->getField(refComponent);
				Forbid(); printf("Check 4\n"); Permit();
				if(!targetField) break;
				refComp = targetField->getLong();
				ObjectInfo *compInf = globalObjectStack->getObjectInfo(refComp);
				Forbid(); printf("Check 5\n"); Permit();
				if(!compInf) break;

				targetField = compInf->getField(refSize);
				Forbid(); printf("Check 6\n"); Permit();
				if(!targetField) break;
				unsigned long arrSize = targetField->getLong();
				targetField = compInf->getField(refContent);
				Forbid(); printf("Check 7\n"); Permit();
				if(!targetField) break;
				unsigned long *arrContent = (unsigned long *)targetField->getGeneric();

				Forbid(); printf("Check 8\n"); Permit();
				if(ncomponents > arrSize) break;
				for(int cnt=0; cnt<ncomponents; cnt++) {
					unsigned long targetObjRef = arrContent[cnt];
					ObjectInfo *targetObjInf = globalObjectStack->getObjectInfo(targetObjRef);
					if(!targetObjInf) continue;
					ObjectField *peerField = targetObjInf->getField(refPeer);
					if(!peerField) continue;
					unsigned long peerObjRef = peerField->getLong();
					ObjectInfo *peerObjInf = globalObjectStack->getObjectInfo(peerObjRef);
					if(!peerObjInf) continue;
					Java *classHandler = peerObjInf->getClassHandler();
					if(!classHandler) continue;

					callerFrame->push(peerObjRef);
					callerFrame->push((unsigned long)win);
					unsigned long retVal = classHandler->runMethod(refCreateAndAddI, callerFrame);
					Forbid();
					printf("Result when calling method:%s %x\n", classHandler->getClassName(), (int)retVal);
					Permit();
				}

				break;
			}

			win->UserData = (BYTE *)me;
			win->UserPort = awtPort;
			ModifyIDCMP(win, IDCMP_CLOSEWINDOW | IDCMP_ACTIVEWINDOW | IDCMP_INACTIVEWINDOW | IDCMP_NEWSIZE | IDCMP_REFRESHWINDOW | IDCMP_MOUSEBUTTONS | IDCMP_MOUSEMOVE);
			wnField->setGeneric((char *)win);

			// Set off "OPENED" Message
			if(!eventQueueClass) loadSystemEventQueue();
			Java *weCl = globalClassStack->loadClass("java/awt/event/WindowEvent");
			ObjectField *field = objInf->getField(refTarget);
			if(weCl && field) {
				unsigned long eventRef = weCl->instantiate();
				callerFrame->push(eventRef);
				callerFrame->push(field->getLong());
				callerFrame->push(200L);	// Msg WINDOW_OPENED
				unsigned long exc = weCl->runMethod("<init>(Ljava/awt/Window;I)V", callerFrame);
				if(exc != 0L) return exc;

				callerFrame->push(eventQueueRef);
				callerFrame->push(eventRef);
				eventQueueClass->runMethod("postEvent(Ljava/awt/AWTEvent;)V", callerFrame);
			}

			callerFrame->push(me);
			for(int i=0; i<6; i++) callerFrame->push(0L);
			return runMethod(refRepaintJIIII, callerFrame);
		}
	}
	else {
		if(win) {
			win->UserPort = NULL;
			ModifyIDCMP(win, NULL);
			CloseWindow(win);
			wnField->setGeneric(NULL);
		}
	}
	return 0L;
}

// j_toFront: Put a window to the front

unsigned long JAWTWindow::j_toFront(Frame *callerFrame) {
	unsigned long me = callerFrame->pop();
	ObjectInfo *objInf = globalObjectStack->getObjectInfo(me);
	if(!objInf) return newException("java/lang/NullPointerException", callerFrame);
	ObjectField *wnField = objInf->getField(refWindow);
	if(!wnField) return newException("java/lang/NullPointerException", callerFrame);

	Window *win = (Window *)wnField->getGeneric();

	if(win) {
		WindowToFront(win);
	}
    return 0L;
}

// j_toBack: Put a window to the back

unsigned long JAWTWindow::j_toBack(Frame *callerFrame) {
	unsigned long me = callerFrame->pop();
	ObjectInfo *objInf = globalObjectStack->getObjectInfo(me);
	if(!objInf) return newException("java/lang/NullPointerException", callerFrame);
	ObjectField *wnField = objInf->getField(refWindow);
	if(!wnField) return newException("java/lang/NullPointerException", callerFrame);

	Window *win = (Window *)wnField->getGeneric();

	if(win) {
		WindowToBack(win);
	}
    return 0L;
}

// j_dispose: Close Window and destroy anything related to it!

unsigned long JAWTWindow::j_dispose(int methodNum, Frame *callerFrame) {
	unsigned long me = callerFrame->pop();
	ObjectInfo *objInf = globalObjectStack->getObjectInfo(me);
	if(!objInf) return newException("java/lang/NullPointerException", callerFrame);
	ObjectField *nwField = objInf->getField(refNewWindow);
	ObjectField *wnField = objInf->getField(refWindow);
	if(!nwField || !wnField) return newException("java/lang/NullPointerException", callerFrame);

	NewWindow *newWin = (NewWindow *) nwField->getGeneric();
	Window *win = (Window *)wnField->getGeneric();

	if(win) {
		win->UserPort = NULL;
		ModifyIDCMP(win, NULL);
		CloseWindow(win);
	}
	wnField->setGeneric(NULL);
	if(newWin) delete newWin;
	nwField->setGeneric(NULL);

	callerFrame->push(me);
	return Java::runMethod(methodNum, callerFrame);
}

// j_setBoundsIIII: Change the frame dimensions

unsigned long JAWTWindow::j_setBoundsIIII(int methodNum, Frame *callerFrame) {
	unsigned long height = callerFrame->pop();
	unsigned long width = callerFrame->pop();
	unsigned long y = callerFrame->pop();
	unsigned long x = callerFrame->pop();
	unsigned long me = callerFrame->pop();

	ObjectInfo *objInf = globalObjectStack->getObjectInfo(me);
	if(!objInf) return newException("java/lang/NullPointerException", callerFrame);
	ObjectField *nwField = objInf->getField(refNewWindow);
	ObjectField *wnField = objInf->getField(refWindow);
	if(!nwField || !wnField) return newException("java/lang/NullPointerException", callerFrame);

	NewWindow *newWin = (NewWindow *)nwField->getGeneric();
	Window *win = (Window *)wnField->getGeneric();

	if(newWin) {
		newWin->LeftEdge = x;
		newWin->TopEdge = y;
		newWin->Width = width;
		newWin->Height = height;
	}

	if(win) {
		ChangeWindowBox(win, x, y, width, height);
	}

	// Set of a "size changed event"

	callerFrame->push(me);
	callerFrame->push(x);
	callerFrame->push(y);
	callerFrame->push(width);
	callerFrame->push(height);
	return Java::runMethod(methodNum, callerFrame);
}

#endif
