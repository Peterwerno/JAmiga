/*
 * monitor.cpp
 *
 * This file provides the monitor-function that will
 * take care of Thread-communication and thread-
 * synchronisation. The Java-class will implement
 * methods lock(objectHash) and unlock(objectHash)
 * which will "remotely" call the monitor-method
 */

#include <clib/exec_protos.h>
#include <clib/alib_protos.h>
#include <clib/dos_protos.h>
#include <dos/dostags.h>

#include <stdlib.h>
#include <string.h>
#include <stdio.h>

#include "JAmiga.h"
#include "Java.h"
#include "Stack.h"
#include "monitor.h"

#include "java_lang.h"

/*
 * A little helper method to wrap the FindPort
 * call within Forbid and Permit!
 */

struct MsgPort *getGlobalPort() {
	struct MsgPort *retVal = NULL;
	Forbid();
	retVal = FindPort("java_sync_port");
	Permit();
	return retVal;
}

/*
 * This function will start a new Thread.
 * There are MANY steps to perform.
 * First, it needs to obtain a link to the
 * Java-Class-Representation, because it does
 * not know, which class to start. Then
 * it runs this class's "run()" - method!
 */

//__saveds
void startThread(void) {
	struct MsgPort *mainport;
	struct MsgPort *replyport;
	struct Message *replyMsg;
	struct java_message *mainMsg;
	ULONG mysignal;

	// Ask for a class representation
	if(mainMsg = new java_message) {
		mainMsg->amigaMessage.mn_Length = sizeof(struct java_message);
		mainMsg->messageType   = MESSAGE_TYPE_WHICHTHREAD;
		mainMsg->hashRef       = 0xFF000000L;
		mainMsg->message		 = NULL;

		if(replyport = CreatePort(NULL,0)) {
			mysignal = 1L << replyport->mp_SigBit;
			if(mainport = getGlobalPort()) {
				mainMsg->amigaMessage.mn_Node.ln_Name = NULL;
				mainMsg->amigaMessage.mn_ReplyPort = replyport;

				// Send message to syncer
				PutMsg(mainport, (Message *)mainMsg);

				// Now wait for reply
				WaitPort(replyport);
				while(replyMsg = GetMsg(replyport));
				DeletePort(replyport);
				// Check HashRef
				if(mainMsg->hashRef != 0xFF000000) {
					ObjectInfo *objInf = globalObjectStack->getObjectInfo(mainMsg->hashRef);
					if(objInf) {
						Java *threadClass = objInf->getClassHandler();

						if(threadClass) {
							Frame *myFrame = globalFrameStack->getNewFrame(10,10,NULL, mainMsg->hashRef);
							if(myFrame) {
								myFrame->push(mainMsg->hashRef);
								threadClass->runMethod("run()V", myFrame);
								globalFrameStack->removeFrame(myFrame);
							}
						}
					}

					replyport=NULL;
					while(!replyport) replyport = CreatePort(NULL,0);

					mainMsg->amigaMessage.mn_Node.ln_Name = NULL;
					mainMsg->amigaMessage.mn_ReplyPort = replyport;
					mainMsg->amigaMessage.mn_Length = sizeof(struct java_message);
					mainMsg->messageType = MESSAGE_TYPE_THREADCOMPLETE;
					mainMsg->message	  = NULL;

					PutMsg(mainport, (Message *)mainMsg);
					WaitPort(replyport);	// Wait for OK!
				}
			}
			if(replyport) DeletePort(replyport);
		}

		delete mainMsg;
	}
#ifdef JDEBUG
	Forbid();
	printf("End of Thread\n");
	Delay(50);
	Permit();
#endif
}

void loadInitialClasses() {
	globalClassStack->addHandler(new JavaLangLoader());

	globalClassStack->loadClassNoObject("java/lang/Object");
	globalClassStack->loadClassNoObject("java/lang/Class");
	globalClassStack->loadClassNoObject("java/lang/ClassLoader");
	globalClassStack->loadClassNoObject("java/lang/Thread");
	globalClassStack->loadClassNoObject("java/lang/ThreadMain");
	globalClassStack->loadClass("java/lang/String");
	globalClassStack->loadClass("java/lang/System");
	globalClassStack->loadClass("java/lang/reflect/Array");
}

void setupMainClass(int argc, char* argv[]) {
	unsigned long hash;
	JThreadMain *thClass = (JThreadMain *)globalClassStack->getClass("java/lang/ThreadMain");

	if((argc > 1) && thClass) {
		hash = globalObjectStack->getNewInstance(thClass);
		if(argc > 1) thClass->setMainClass(argv[1], argc, argv);
		globalThreadStack->pushNew(hash);
	}
}

int count;

void monitor(int argc, char* argv[]) {
	struct MsgPort *port;
	struct Message *msg;
	ULONG portsig;
	ULONG signals;
	unsigned long hash;

	count = 0;

/*	Frame *myFrame = globalFrameStack->getNewFrame(10,10,NULL);
	char *clName = "HelloWorld";
	myFrame->push(0xFF000000L);
	globalClassStack->loadClass(clName);
	globalClassStack->getClass(clName)->runMethod("main([Ljava/lang/String;)V", myFrame, 0xFF000000);
	globalFrameStack->removeFrame(myFrame);

	printf("Total number of prints: %i\n", (int)count);

	return;*/

	if(port = CreatePort("java_sync_port", 0)) {
		portsig = 1L << port->mp_SigBit;

//		Create Initial Class (Main Class)
		setupMainClass(argc, argv);

		if(globalThreadStack->getTotalThreads()) {
			printf("New Process...\n");
			CreateNewProcTags(NP_Entry, startThread,NP_Name, "java_thread_1", TAG_END);
		}
		while(globalThreadStack->getTotalThreads()) {
			signals = Wait (portsig | SIGBREAKF_CTRL_C);
			if(signals & SIGBREAKF_CTRL_C) {
				// Do kill all threads here ! (COME BACK !!!!)
			}
			if(signals & portsig) {
				// A Message has arrived!
				while(msg = GetMsg(port)) {
					struct java_message *currentMessage = (struct java_message*)msg;
/*					Forbid();
					printf("Request arrived, type %i, threads: %i\n", (int)currentMessage->messageType, (int)globalThreadStack->getTotalThreads());
					Permit();*/
					switch(currentMessage->messageType) {
						case MESSAGE_TYPE_WHICHTHREAD:
							if(globalThreadStack->newStackSize() > 0)
								hash = globalThreadStack->popNew();
							else
								hash = 0xFF000000L;
							currentMessage->hashRef = hash;
							globalThreadStack->addThread(hash);
							ReplyMsg(msg);
							break;
						case MESSAGE_TYPE_THREADCOMPLETE:
							if(currentMessage->hashRef != 0xFF000000L)
								globalThreadStack->removeThread(currentMessage->hashRef);
							ReplyMsg(msg);
							break;
						case MESSAGE_TYPE_MONITORENTER:
							break;
						case MESSAGE_TYPE_MONITOREXIT:
							break;
						case MESSAGE_TYPE_WRITESTDOUT:
//							Forbid();
							Printf("%s", currentMessage->message);
//							Permit();
							ReplyMsg(msg);
							break;
						case MESSAGE_TYPE_NEWTHREAD:
							{
								hash = currentMessage->hashRef;
								ObjectInfo *objInf = globalObjectStack->getObjectInfo(hash);
								if(objInf) {
									ObjectField *field = objInf->getField("<name>");
									if(field) {
										globalThreadStack->pushNew(hash);
										CreateNewProcTags(NP_Entry, startThread,NP_Name, field->getGeneric(), TAG_END);
									}
								}
								ReplyMsg(msg);
							}
							break;
					}
				}
			}
		}
		DeletePort(port);
	}
	else {
		Forbid();
		printf("Cannot obtain message port!");
		Permit();
	}

	Forbid();
	printf("Total Number of prints: %i\n", (int)count);
	Permit();

	Delay(20);
}