/*
 * File:    native/org/jamiga/awt/JAmigaAWTPackageLoader.cpp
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
 * This is the package loader for AWT Classes
 */

#include "native/org/jamiga/awt/JAmigaAWTPackageLoader.h"
#include "native/org/jamiga/awt/AWTButton.h"
#include "native/org/jamiga/awt/AWTWindow.h"
#include "native/org/jamiga/awt/WindowGraphics.h"
#include "StringRepository.h"
#include "Exceptions.h"
#include "AmigaSpec.h"
#include "Stack.h"
#include "JAmiga.h"
#ifdef __AMIGA__
#include <dos/dostags.h>
#include <graphics/gfxbase.h>

//Library *IntuitionBase = NULL;
struct GfxBase *GfxBase = NULL;
struct Library *ButtonBase = NULL;
#endif

// Create a new instance of JAmigaAWTPackageLoader

JAmigaAWTPackageLoader::JAmigaAWTPackageLoader() {
#ifdef __AMIGA__
	 IntuitionBase = (struct IntuitionBase *)OpenLibrary("intuition.library", 37);
    if(!IntuitionBase) {
        errorCode = ERR_OUT_OF_MEMORY;
		  return;
    }

    GfxBase = (struct GfxBase *)OpenLibrary("graphics.library", 0);
    if(!GfxBase) {
		  CloseLibrary((Library *)IntuitionBase);
        IntuitionBase = NULL;
        errorCode = ERR_OUT_OF_MEMORY;
        return;
    }
	ButtonBase = OpenLibrary("gadgets/button.gadget",44);
#endif

	 addRef(refButton           = globalStringRepository->addString("org/jamiga/awt/JAmigaButtonPeer"));
//    addRef(refCanvas           = globalStringRepository->addString("org/jamiga/awt/JAmigaCanvasPeer"));
//    addRef(refCheckboxMenuItem = globalStringRepository->addString("org/jamiga/awt/JAmigaCheckboxMenuItemPeer"));
//    addRef(refCheckbox         = globalStringRepository->addString("org/jamiga/awt/JAmigaCheckboxPeer"));
//    addRef(refChoice           = globalStringRepository->addString("org/jamiga/awt/JAmigaChoicePeer"));
//    addRef(refComponent        = globalStringRepository->addString("org/jamiga/awt/JAmigaComponentPeer"));
//    addRef(refContainer        = globalStringRepository->addString("org/jamiga/awt/JAmigaContainerPeer"));
//    addRef(refDialog           = globalStringRepository->addString("org/jamiga/awt/JAmigaDialogPeer"));
//    addRef(refFileDialog       = globalStringRepository->addString("org/jamiga/awt/JAmigaFileDialogPeer"));
//    addRef(refFrame            = globalStringRepository->addString("org/jamiga/awt/JAmigaFramePeer"));
//    addRef(refImage            = globalStringRepository->addString("org/jamiga/awt/JAmigaImagePeer"));
//    addRef(refLabel            = globalStringRepository->addString("org/jamiga/awt/JAmigaLabelPeer"));
//    addRef(refList             = globalStringRepository->addString("org/jamiga/awt/JAmigaListPeer"));
//    addRef(refMenuBar          = globalStringRepository->addString("org/jamiga/awt/JAmigaMenuBarPeer"));
//    addRef(refMenuComponent    = globalStringRepository->addString("org/jamiga/awt/JAmigaMenuComponentPeer"));
//    addRef(refMenuItem         = globalStringRepository->addString("org/jamiga/awt/JAmigaMenuItemPeer"));
//    addRef(refMenu             = globalStringRepository->addString("org/jamiga/awt/JAmigaMenuPeer"));
//    addRef(refPanel            = globalStringRepository->addString("org/jamiga/awt/JAmigaPanelPeer"));
//    addRef(refPopupMenu        = globalStringRepository->addString("org/jamiga/awt/JAmigaPopupMenuPeer"));
//    addRef(refScrollbar        = globalStringRepository->addString("org/jamiga/awt/JAmigaScrollbarPeer"));
//    addRef(refScrollPane       = globalStringRepository->addString("org/jamiga/awt/JAmigaScrollPanePeer"));
//    addRef(refTextArea         = globalStringRepository->addString("org/jamiga/awt/JAmigaTextAreaPeer"));
//    addRef(refTextComponent    = globalStringRepository->addString("org/jamiga/awt/JAmigaTextComponentPeer"));
    addRef(refWindow           = globalStringRepository->addString("org/jamiga/awt/JAmigaWindowPeer"));

    addRef(refWindowGraphics   = globalStringRepository->addString("org/jamiga/awt/JAmigaWindowGraphics"));
}

// Remove JAmigaAWTPackageLoader from memory

JAmigaAWTPackageLoader::~JAmigaAWTPackageLoader() {
#ifdef __AMIGA__
	 if(IntuitionBase) CloseLibrary((Library *)IntuitionBase);
    if(GfxBase) CloseLibrary((Library *)GfxBase);
#endif
}

// loadClass: Loads a class :)

Java *JAmigaAWTPackageLoader::loadClass(int classRef) {
    if(classRef == refButton) return new JAWTButton();
    if(classRef == refWindow) return new JAWTWindow();
    if(classRef == refWindowGraphics) return new JWindowGraphics();
    return NULL;
}

/******************************************************************
 * The code below is the implementation of the native AWT Thread.
 * It's main purpose is the transformation of native Events into
 * JAVA Events
 */

MsgPort *awtPort = NULL;
int awtRunning = 0;

// Start the native AWT Thread

void startNativeAWTThread() {
	 CreateNewProcTags(NP_Entry, (unsigned long int)awtNativeThread, NP_StackSize, 262144, NP_Name, (unsigned long int)"java_awt_thread", TAG_END);
}

// Stop the native AWT Thread

int stopNativeAWTThread() {
    awtRunning = 0;
    Message *msg = new Message;
    if(!msg) return -1;
    msg->mn_ReplyPort = CreateMsgPort();
    if(!msg->mn_ReplyPort) {
        delete msg;
        return -1;
    }
    PutMsg(awtPort, msg);
    WaitPort(msg->mn_ReplyPort);
    DeleteMsgPort(msg->mn_ReplyPort);
    delete msg;
    return 0;
}

unsigned long eventQueueRef = JAVA_NULL;
Java *eventQueueClass = NULL;

// Load the system event queue (Java)

void loadSystemEventQueue() {
    Java *tkCl = globalClassStack->loadClass("java/awt/Toolkit");
    unsigned long threadSignal = THREAD_SIGNAL_NONE;
    if(!tkCl) return;
    Frame *tkFrame = globalFrameStack->getNewFrame(100, 100, NULL, JAVA_NULL, tkCl, 0, &threadSignal);
    if(!tkFrame) return;
    unsigned long exc = tkCl->runMethod("getDefaultToolkit()Ljava/awt/Toolkit;", tkFrame);
    if(exc != 0L) return;
    unsigned long toolkitRef = tkFrame->pop();
    globalFrameStack->removeFrame(tkFrame);

    ObjectInfo *objInf = globalObjectStack->getObjectInfo(toolkitRef);
    if(!objInf) return;
    Java *clHdl = objInf->getClassHandler();
    if(!clHdl) return;
    unsigned long classRef = clHdl->getClassObject();
    objInf = globalObjectStack->getObjectInfo(classRef);
    if(!objInf) return;
    ObjectField *field = objInf->getField(globalStringRepository->addString("systemQueue"));
    Forbid();
    printf("Field <systemQueue>: %x\n", (int)field);
    Permit();
    if(!field) return;
    eventQueueRef = field->getLong();
    Forbid();
    printf("event Queue Ref Hash: %x\n", (int)eventQueueRef);
    Permit();
    objInf = globalObjectStack->getObjectInfo(eventQueueRef);
    if(!objInf) return;
    eventQueueClass = objInf->getClassHandler();
	 Forbid();
	 printf("Okay, queue found!!!\n");
	 Permit();
	 Delay(10);
}

// Send a "WindowEvent"

void sendWindowEvent(unsigned long targetRef, int eventNum) {
    if(!eventQueueClass) loadSystemEventQueue();
    Java *weCl = globalClassStack->loadClass("java/awt/event/WindowEvent");
    if(!weCl) return;

    if(eventQueueClass) {
        unsigned long eventRef = weCl->instantiate();
        unsigned long sigPtr = THREAD_SIGNAL_NONE;
        Frame *eventFrame = globalFrameStack->getNewFrame(100, 100, NULL, JAVA_NULL, weCl, 0, &sigPtr);
        if(eventFrame) {
            eventFrame->push(eventRef);
            eventFrame->push(targetRef);
            eventFrame->push(eventNum);
            weCl->runMethod("<init>(Ljava/awt/Window;I)V", eventFrame);

            eventFrame->push(eventQueueRef);
            eventFrame->push(eventRef);
            eventQueueClass->runMethod("postEvent(Ljava/awt/AWTEvent;)V", eventFrame);

            globalFrameStack->removeFrame(eventFrame);
        }
    }
}

// Send a "MouseEvent"

void sendMouseEvent(unsigned long targetRef, int eventNum, int x, int y, int button) {
	if(!eventQueueClass) loadSystemEventQueue();
	Java *meCl = globalClassStack->loadClass("java/awt/event/MouseEvent");
	if(!meCl) return;

	if(eventQueueClass) {
		unsigned long eventRef = meCl->instantiate();
		unsigned long sigPtr = THREAD_SIGNAL_NONE;
		Frame *eventFrame = globalFrameStack->getNewFrame(100, 100, NULL, JAVA_NULL, meCl, 0, &sigPtr);
		if(eventFrame) {
			unsigned long timeStampHi = 0L;
			unsigned long timeStampLo = 0L;
			eventFrame->push(eventRef);
			eventFrame->push(targetRef);
			eventFrame->push(eventNum);
			eventFrame->push(timeStampHi);
			eventFrame->push(timeStampLo);
			eventFrame->push(0L);	// Modifiers (later) COME BACK !!!!
			eventFrame->push(x);
			eventFrame->push(y);
			eventFrame->push(1);
			eventFrame->push(0L);	// Do not trigger a popup menu
			eventFrame->push(button);
			meCl->runMethod("<init>(Ljava/awt/Component;IJIIIIZI)V", eventFrame);

			eventFrame->push(eventQueueRef);
			eventFrame->push(eventRef);
			eventQueueClass->runMethod("postEvent(Ljava/awt/AWTEvent;)V", eventFrame);

			globalFrameStack->removeFrame(eventFrame);
		}
	}
}

#ifdef __AMIGA__
void __saveds awtNativeThread() {
#else
void awtNativeThread() {
#endif
    awtPort = CreateMsgPort();
    if(!awtPort) return;
    awtRunning = 1;

    int lastX=-1, lastY=-1;

    Message *currMsg;
    while(awtRunning) {
        WaitPort(awtPort);
		  while((currMsg = GetMsg(awtPort))) {
				if(currMsg->mn_Length != 0) {
                IntuiMessage *imsg = (IntuiMessage *)currMsg;
                unsigned long winRef = (unsigned long)imsg->IDCMPWindow->UserData;
                unsigned long targetRef = JAVA_NULL;
                ObjectInfo *objInf = globalObjectStack->getObjectInfo(winRef);
                if(objInf) {
                    ObjectField *field = objInf->getField(globalStringRepository->addString("target"));
                    if(field) targetRef = field->getLong();
                }

//                if(imsg->Class & IDCMP_NEWSIZE) sendWindowEvent(targetRef, 209);
//                if(imsg->Class & IDCMP_ACTIVEWINDOW) sendWindowEvent(targetRef, 205);
//                if(imsg->Class & IDCMP_INACTIVEWINDOW) sendWindowEvent(targetRef, 206);
                if(imsg->Class & IDCMP_CLOSEWINDOW) sendWindowEvent(targetRef, 201);

/*                if(imsg->Class & IDCMP_MOUSEMOVE) {
						  sendMouseEvent(targetRef, 503, imsg->MouseX, imsg->MouseY, 0);
                }
					if(imsg->Class & IDCMP_MOUSEBUTTONS) {
						int xsub = imsg->IDCMPWindow->BorderLeft;
						int ysub = imsg->IDCMPWindow->BorderTop;
						if(imsg->Code & IECODE_LBUTTON) {
							// Left button clicked or released
							if(imsg->Code & IECODE_UP_PREFIX) {
								// Okay, was released
								sendMouseEvent(targetRef, 502, imsg->MouseX - xsub, imsg->MouseY - ysub, 1);
								if((imsg->MouseX == lastX) && (imsg->MouseY == lastY)) {
									// Was not only released, but also "clicked"
									sendMouseEvent(targetRef, 500, lastX - xsub, lastY-ysub, 1);
								}
								lastX = imsg->MouseX;
								lastY = imsg->MouseY;
							}
							else {
								// Button was PRESSED!

								lastX = imsg->MouseX;
								lastY = imsg->MouseY;
								sendMouseEvent(targetRef, 501, lastX-xsub, lastY-ysub, 1);
							}
						}
					}*/
				}
            ReplyMsg(currMsg);
        }
    }

	 DeleteMsgPort(awtPort);
    return;
}
