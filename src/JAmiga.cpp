/*
 * File:    JAmiga.cpp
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
 * This file defines the global communications thread including the
 * global comm port. All I/O is done via this thread.
 */

#include "JAmiga.h"
#include "AmigaSpec.h"
#include "Java.h"
#include "Stack.h"
#include "StringRepository.h"
#include "FileStack.h"
#ifdef KVM
#include "native/kvm/KVMLoader.h"
#endif
#ifndef KVM
#include "native/java/lang/JavaLangLoader.h"
#include "native/java/io/JavaIOLoader.h"
#include "native/java/util/JavaUtilLoader.h"
#ifdef __AMIGA__
#include "native/org/jamiga/awt/JAmigaAWTPackageLoader.h"
#endif
#endif
#ifdef USE_NET
#include "native/java/net/JavaNetLoader.h"
#endif
#include "native/java/lang/VMThread.h"
#include <stdio.h>
#include <stdlib.h>
#include <sys/types.h>
#include <unistd.h>

#ifdef __AMIGA__
//#include <clib/alib_protos.h>
//#include <clib/exec_protos.h>
//#include <clib/dos_protos.h>
#include <proto/alib.h>
#include <proto/exec.h>
#include <proto/dos.h>
#include <dos/dostags.h>
#endif


extern int exitStatus;

MsgPort *globalPort = NULL;

/*
 * A little helper method to wrap the FindPort
 * call within Forbid and Permit!
 */

struct MsgPort *getGlobalPort() {
    return globalPort;
}

/*
 * This function will start a new Thread
 * There are MANY steps to perform.
 * First, it needs to obtain a ink to the
 * Java-Class-Representation, because it does
 * not know, which class to start. Then
 * it runs this class's "run()V" - method!
 */

#ifdef __AMIGA__
void __saveds startThread(void) {
#else
void startThread(void) {
#endif
    struct MsgPort *mainport = NULL;
    struct MsgPort *replyport = NULL;
    struct Message *replyMsg = NULL;
    struct java_message *mainMsg = NULL;

    // Ask for a class representation
//		if((mainMsg = (struct java_message *)AllocVec(sizeof(struct java_message), MEMF_PUBLIC | MEMF_CLEAR) /*new java_message*/)) {
	 if((mainMsg = new struct java_message)) {
        mainMsg->amigaMessage.mn_Length = sizeof(struct java_message);
        mainMsg->messageType = MESSAGE_TYPE_WHICHTHREAD;
        mainMsg->hashRef     = JAVA_NULL;
        mainMsg->message     = NULL;

        if((replyport = CreatePort(NULL,0))) {
            if((mainport = getGlobalPort())) {
                mainMsg->amigaMessage.mn_Node.ln_Name = NULL;
                mainMsg->amigaMessage.mn_ReplyPort    = replyport;

                // Send Message to Syncer:
                PutMsg(mainport, (Message *)mainMsg);

                // Now wait for reply
                WaitPort(replyport);
                while((replyMsg = GetMsg(replyport)));
                DeletePort(replyport);
                replyport = NULL;

					 if(mainMsg->hashRef != JAVA_NULL) {
                    ObjectInfo *objInf = globalObjectStack->getObjectInfo(mainMsg->hashRef);
                    if(objInf) {
                        if(objInf->getError() == 0) {
                            Java *threadClass = objInf->getClassHandler();
                            ObjectField *field = objInf->addField(globalStringRepository->getString("<alive>"), "Z");
                            if(field) field->setLong(1);
                            field = objInf->getField(globalStringRepository->addString("<threadSignal>"));
                            unsigned long *threadSignal = NULL;
                            if(field) threadSignal = (unsigned long *)field->getGeneric();
                            if(threadClass) {
                                int nameRef=globalStringRepository->addString("run()V");
                                Frame *myFrame = globalFrameStack->getNewFrame(100, 100, NULL, mainMsg->hashRef, threadClass, nameRef, threadSignal);
                                if(myFrame) {
                                    if(myFrame->getError() == 0) {
													 myFrame->push(mainMsg->hashRef);
													 threadClass->runMethod(nameRef, myFrame);
												}
                                    globalFrameStack->removeFrame(myFrame);
                                }
                            }

                            if(field) field->setLong(0L);
                        }
                    }
                    else {
                        printf("Error, no ObjectInfo available!\n");
						  }
                    replyport = NULL;

                    while(!replyport) replyport = CreatePort(NULL,0);
                    // COME BACK !!!! Make exit more gracefully, e.g. after a number of tries/time just exit

                    mainMsg->amigaMessage.mn_Node.ln_Name = NULL;
                    mainMsg->amigaMessage.mn_ReplyPort = replyport;
                    mainMsg->amigaMessage.mn_Length = sizeof(struct java_message);
                    mainMsg->messageType = MESSAGE_TYPE_THREADCOMPLETE;
                    mainMsg->message     = NULL;

                    PutMsg(mainport, (Message *)mainMsg);
                    WaitPort(replyport);
					 }
            }
            if(replyport) DeletePort(replyport);
        }
//			 FreeVec((void *)mainMsg);
		  delete mainMsg;
    }
	 return;
}

/*
 * This thread will be started when all other JAVA-Threads have
 * finished. It runs the finalizer-methods on all objects and then
 * returns
 */


#ifdef __AMIGA__
void __saveds runFinalizers(void) {
#else
void runFinalizers(void) {
#endif
    struct MsgPort *mainport = NULL;
    struct MsgPort *replyport = NULL;
    struct java_message *mainMsg = NULL;

    // Ask for a class representation
	 if((mainMsg = new java_message)) {
        mainMsg->amigaMessage.mn_Length = sizeof(struct java_message);

        if((replyport = CreatePort(NULL,0))) {
            if((mainport = getGlobalPort())) {
                globalObjectStack->runAllFinalizers();
                mainMsg->amigaMessage.mn_Node.ln_Name = NULL;
                mainMsg->amigaMessage.mn_ReplyPort = replyport;
                mainMsg->amigaMessage.mn_Length = sizeof(struct java_message);
                mainMsg->messageType = MESSAGE_TYPE_THREADCOMPLETE;
                mainMsg->message     = NULL;
                mainMsg->hashRef     = JAVA_REFBASE | JAVA_REFMASK;

                PutMsg(mainport, (Message *)mainMsg);
                WaitPort(replyport);
            }
            if(replyport) DeletePort(replyport);
        }
		  delete mainMsg;
    }
    return;
}

/*
 * This method registers all PackageLoaders with the globalClassStack
 */

int addPackageLoaders() {
#ifdef KVM
	PackageLoader *myLoader = new KVMLoader();
	if(!myLoader) return 0;
	globalClassStack->addHandler(myLoader);
#endif
#ifndef KVM
    // Add java.lang - loader
    PackageLoader *myLoader = new JavaLangLoader();
    if(!myLoader) return 0;
    globalClassStack->addHandler(myLoader);
	 myLoader = new JavaIOLoader();
    if(!myLoader) return 0;
    globalClassStack->addHandler(myLoader);
    myLoader = new JavaUtilLoader();
    if(!myLoader) return 0;
    globalClassStack->addHandler(myLoader);
#ifdef __AMIGA__
	 myLoader = new JAmigaAWTPackageLoader();
    if(!myLoader) return 0;
	 globalClassStack->addHandler(myLoader);
#endif
#ifdef USE_NET
    myLoader = new JavaNetLoader();
    if(!myLoader) return 0;
    globalClassStack->addHandler(myLoader);
#endif
#endif

    return 1;
}

/*
 * This method shuts down the VM either on Ctrl-C Or on System.exit(x)
 */

void runExitProc(java_message *currentMessage) {
    LockObject(globalThreadStack);
    int refThreadSignal = globalStringRepository->addString("<threadSignal>");
    for(int i=0; i<globalThreadStack->getThreadCount(); i++) {
        unsigned long threadHash = globalThreadStack->getThread(i);
        ObjectInfo *objInf = globalObjectStack->getObjectInfo(threadHash);
        if(objInf) {
            ObjectField *field = objInf->getField(refThreadSignal);
            if(field) {
                unsigned long *ts = (unsigned long *)field->getGeneric();
                if(ts) *ts = THREAD_SIGNAL_EXIT;
            }
        }
    }
    if(currentMessage) exitStatus = currentMessage->hashRef;
    globalObjectStack->releaseAllLocks();
    UnLockObject(globalThreadStack);
}


/*
 * This method will actually RUN the commandline-parameter class
 * it will also be the key anchor point to which all messages are
 * routed.
 */

void runJAmiga(int argc, char *argv[], int startArg) {
    // Initialize first
    int finalizerRun = 0;
	 if(!addPackageLoaders()) {
        printf("Error, cannot load Package Loaders\n");
        return;
	 }

    // open global port
    globalPort = CreatePort(NULL, 0);
    if(!globalPort) {
        printf("Error, cannot start JVM - port cannot be opened\n");
        return;
    }

    // Initialize startup sequence
	 if(!globalClassStack) {
		  printf("Error, global Class Stack not available!\n");
		  DeletePort(globalPort);
		  globalPort = NULL;
		  return;
    }
	 JVMThread *myThread = (JVMThread *)globalClassStack->loadClass("org/jamiga/startup/StartupThread");
	 if(!myThread) {
        printf("Error, cannot load startup sequence\n");
        DeletePort(globalPort);
        globalPort = NULL;
        return;
	 }

    // Yes, this is correct, even though ALL OTHER objects should NOT
    // be created this way ...
	 unsigned long hash = globalObjectStack->getNewInstance(myThread);
	 for(int i=0; i<argv[startArg][i]; i++) if(argv[startArg][i] == '.') argv[startArg][i] = '/';
	 myThread->setMainClass(argv[startArg], argc-startArg, &argv[startArg], hash);
	 globalThreadStack->pushNew(hash);
	 CreateNewProcTags(NP_Entry, (long unsigned int)startThread, NP_StackSize, 262144, NP_Name, (long unsigned int)"java_thread_1", TAG_END);
    // Go into loop:
#ifdef USE_NET
#ifdef __AMIGA__
    initNetThread();
#endif
#endif
#ifdef __AMIGA__
	 startNativeAWTThread();

    ULONG sigs = 0, glbportsig = 1L << globalPort->mp_SigBit;
#endif

    while(globalThreadStack->getTotalThreads()) {
#ifdef __AMIGA__
        sigs = Wait(glbportsig | SIGBREAKF_CTRL_C);
        if(sigs & SIGBREAKF_CTRL_C) {
            runExitProc(NULL);
        }
        if(sigs & glbportsig) {
#else
        WaitPort(globalPort);
#endif
        Message *msg = NULL;
        while((msg = GetMsg(globalPort))) {
            struct java_message *currentMessage = (struct java_message *)msg;

            switch(currentMessage->messageType) {
                case MESSAGE_TYPE_WHICHTHREAD:
                    if(globalThreadStack->newStackSize() > 0)
                        currentMessage->hashRef = globalThreadStack->popNew();
                    else
                        currentMessage->hashRef = JAVA_NULL;
						  if(currentMessage->hashRef != JAVA_NULL)
                        globalThreadStack->addThread(currentMessage->hashRef);
                    ReplyMsg(msg);
                    break;

                case MESSAGE_TYPE_THREADCOMPLETE:
						  if(currentMessage->hashRef != JAVA_NULL)
                        globalThreadStack->removeThread(currentMessage->hashRef);
                    ReplyMsg(msg);
                    break;

                case MESSAGE_TYPE_NEWTHREAD:
                    if(currentMessage->hashRef != JAVA_NULL) {
                        globalThreadStack->pushNew(currentMessage->hashRef);
                        CreateNewProcTags(NP_Entry, (long unsigned int)startThread, NP_StackSize, 262144, NP_Name, (long unsigned int)NULL, TAG_END);
                    }
                    ReplyMsg(msg);
                    break;

                case MESSAGE_TYPE_WRITESTDOUT:
#ifdef __AMIGA__
                    Forbid();
#endif
                    printf("%s", currentMessage->message);
#ifdef __AMIGA__
                    Permit();
#endif
                    ReplyMsg(msg);
                    break;

                case MESSAGE_TYPE_EXIT:
						  Forbid();
						  printf("Running Exit Procedure !!!!!\n");
						  Permit();
						  Delay(100);
                    runExitProc(currentMessage);
                    ReplyMsg(msg);
                    break;

                case MESSAGE_TYPE_OPENFILEREAD:
                    {
                        unsigned long *handle = new unsigned long;
                        if(handle) {
                            *handle = globalFileStack->openFile(currentMessage->message, FILE_OPEN_READ);
                            if(*handle > 0)
                                currentMessage->message = (char *)handle;
                            else {
                                currentMessage->message = NULL;
                                delete handle;
                            }
                        }
                        else
                            currentMessage->message = NULL;
                    }
                    ReplyMsg(msg);
                    break;

                case MESSAGE_TYPE_OPENFILEWRITE:
                    {
                        unsigned long *handle = new unsigned long;
                        if(handle) {
                            *handle = globalFileStack->openFile(currentMessage->message, FILE_OPEN_WRITE);
                            if(*handle > 0)
                                currentMessage->message = (char *)handle;
                            else {
                                currentMessage->message = NULL;
                                delete handle;
                            }
                        }
                        else
                            currentMessage->message = NULL;
                    }
                    ReplyMsg(msg);
                    break;

                case MESSAGE_TYPE_OPENFILERW:
                    {
                        unsigned long *handle = new unsigned long;
                        if(handle) {
                            *handle = globalFileStack->openFile(currentMessage->message, FILE_OPEN_RANDOM);
                            if(*handle > 0)
                                currentMessage->message = (char *)handle;
                            else {
                                currentMessage->message = NULL;
                                delete handle;
                            }
                        }
                        else
                            currentMessage->message = NULL;
                    }
                    ReplyMsg(msg);
                    break;

                case MESSAGE_TYPE_OPENFILEAPPEND:
                    {
                        unsigned long *handle = new unsigned long;
                        if(handle) {
                            *handle = globalFileStack->openFile(currentMessage->message, FILE_OPEN_APPEND);
                            if(*handle > 0)
                                currentMessage->message = (char *)handle;
                            else {
                                currentMessage->message = NULL;
                                delete handle;
                            }
                        }
                        else
                            currentMessage->message = NULL;
                    }
                    ReplyMsg(msg);
                    break;

                case MESSAGE_TYPE_CLOSEFILE:
                    {
                        unsigned long *handle = new unsigned long;
                        if(handle) {
                            globalFileStack->closeFile(currentMessage->hashRef);
                            currentMessage->message = (char *)handle;
                        }
                        else
                            currentMessage->message = NULL;
                    }
                    ReplyMsg(msg);
                    break;

                case MESSAGE_TYPE_FILEREAD:
                    {
                        unsigned long *val = new unsigned long;
                        if(val) {
                            *val = globalFileStack->readBytes(currentMessage->hashRef, currentMessage->message, currentMessage->sizeRef);
                            if(*val == 0) *val = (unsigned long)-1;
                        }
                        currentMessage->message = (char *)val;
                    }
                    ReplyMsg(msg);
                    break;

                case MESSAGE_TYPE_FILEWRITE:
                    {
                        unsigned long *val = new unsigned long;
                        if(val) {
                            *val = globalFileStack->writeBytes(currentMessage->hashRef, currentMessage->message, currentMessage->sizeRef);
                            if(*val == 0) *val = (unsigned long)-1;
                        }
                        currentMessage->message = (char *)val;
                    }
                    ReplyMsg(msg);
                    break;

                case MESSAGE_TYPE_CHECKHANDLE:
                    {
                        unsigned long *val = new unsigned long;
                        if(val)
                            *val = globalFileStack->validHandle(currentMessage->hashRef);
                        currentMessage->message = (char *)val;
                    }
                    ReplyMsg(msg);
                    break;

                case MESSAGE_TYPE_FILESIZE:
                    {
                        unsigned long *val = new unsigned long;
                        if(val)
                            *val = globalFileStack->getFileSize(currentMessage->hashRef);
                        currentMessage->message = (char *)val;
                    }
                    ReplyMsg(msg);
                    break;

                case MESSAGE_TYPE_FILEGETPOS:
                    {
                        unsigned long *val = new unsigned long;
                        if(val) *val = globalFileStack->getFilePos(currentMessage->hashRef);
                        currentMessage->message = (char *)val;
                    }
                    ReplyMsg(msg);
                    break;

                case MESSAGE_TYPE_FILESETPOS:
                    {
                        unsigned long *val = new unsigned long;
                        if(val) *val = globalFileStack->setFilePos(currentMessage->hashRef, currentMessage->sizeRef);
                        currentMessage->message = (char *)val;
                    }
                    ReplyMsg(msg);
                    break;
#ifdef USE_NET
#ifdef __AMIGA__
                case MESSAGE_TYPE_BSDLOCALHOSTNAME:
                case MESSAGE_TYPE_BSDHOSTBYNAME:
                case MESSAGE_TYPE_BSDHOSTBYADDR:
                case MESSAGE_TYPE_BSDOPENSOCKET:
                case MESSAGE_TYPE_BSDCLOSESOCKET:
                case MESSAGE_TYPE_BSDSOCKETCONNECT:
                case MESSAGE_TYPE_BSDSOCKETWRITE:
                case MESSAGE_TYPE_BSDSOCKETREAD:
                case MESSAGE_TYPE_BSDSOCKETAVAIL:
                case MESSAGE_TYPE_BSDSOCKETLISTEN:
                case MESSAGE_TYPE_BSDSOCKETACCEPT:
                case MESSAGE_TYPE_BSDSOCKETBIND:
                case MESSAGE_TYPE_BSDSOCKETSENDTO:
                case MESSAGE_TYPE_BSDSOCKETRECEIVE:
                case MESSAGE_TYPE_BSDSOCKETJOIN:
                case MESSAGE_TYPE_BSDSOCKETLEAVE:
#ifdef USE_NET_V4
                case MESSAGE_TYPE_BSDOBTAININTERFACELIST:
                case MESSAGE_TYPE_BSDRELEASEINTERFACELIST:
#endif
                    signalSockets((struct Message *)currentMessage);
                    break;
#endif
#endif

                default:
                    currentMessage->message = NULL;
                    ReplyMsg(msg);
                    break;
            }
        }
#ifdef __AMIGA__
        }
#endif
        if(!globalThreadStack->getTotalThreads() && !finalizerRun) {
            // No more threads, do "finalizer"
            finalizerRun++;
				globalThreadStack->addThread(JAVA_REFBASE | JAVA_REFMASK);
				CreateNewProcTags(NP_Entry, (unsigned long)runFinalizers, NP_StackSize, 262144, NP_Name, (unsigned long)"finalizer_thread", TAG_END);
        }

    }
#ifdef __AMIGA__
	 stopNativeAWTThread();
#ifdef USE_NET
    closeNetThread();
#endif
#endif

    if(globalPort) DeletePort(globalPort);
}
