/*
 * monitor.cpp
 *
 * This file provides the monitor-function that will
 * take care of Thread-communication and thread-
 * synchronisation. The Java-class will implement
 * methods lock(objectHash) and unlock(objectHash)
 * which will "remotely" call the monitor-method **
 */

#include <clib/exec_protos.h>
#include <clib/alib_protos.h>
#include <clib/dos_protos.h>
#include <dos/dostags.h>

#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <debug.h>

#include "JAmiga.h"
#include "Java.h"
#include "Stack.h"
#include "monitor.h"
#include "Socket.h"

#include "native/java/lang/java_lang_loader.h"
#include "native/java/lang/ThreadMain.h"
#include "java_lang.h"
#include "java_net.h"
#include "java_others.h"

#include <netdb.h>
#include <netinet/in.h>
#include <unistd.h>
#include <sys/socket.h>
#include <arpa/inet.h>

#ifdef DEBUG
#define D(x) x
#else
#define D(x)
#endif

/*
 * A little helper method to wrap the FindPort
 * call within Forbid and Permit!
 */

MsgPort *globalPort = NULL;

struct MsgPort *getGlobalPort() {
	return globalPort;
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
void __saveds startThread(void) {
	struct MsgPort *mainport = NULL;
	struct MsgPort *replyport = NULL;
	struct Message *replyMsg = NULL;
	struct java_message *mainMsg = NULL;
	ULONG mysignal;

	// Ask for a class representation
	if(mainMsg = new java_message) {
		mainMsg->amigaMessage.mn_Length = sizeof(struct java_message);
		mainMsg->messageType   = MESSAGE_TYPE_WHICHTHREAD;
		mainMsg->hashRef       = 0xFF000000L;
		mainMsg->message		 = NULL;

		if(replyport = CreatePort(NULL,0)) {
D( kprintf("STEP 1: CREATING PORT SUCCESSFULL\n") );
			mysignal = 1L << replyport->mp_SigBit;
			if(mainport = getGlobalPort()) {
D( kprintf("STEP 2: GETTING GLOBAL PORT SUCCESSFULL\n") );
				mainMsg->amigaMessage.mn_Node.ln_Name = NULL;
				mainMsg->amigaMessage.mn_ReplyPort = replyport;

				// Send message to syncer
				PutMsg(mainport, (Message *)mainMsg);

D( kprintf("STEP 3: SENT MESSAGE SUCCESSFULL\n") );
				// Now wait for reply
				WaitPort(replyport);
				while(replyMsg = GetMsg(replyport));
				DeletePort(replyport);
				replyport = NULL;
D( kprintf("STEP 4: RECEIVED MESSAGE. HASHREF: %lx SUCCESSFULL\n", (int)mainMsg->hashRef) );
				// Check HashRef
				if(mainMsg->hashRef != 0xFF000000) {
D( kprintf("STEP 5: OBJID IS NOT NULL: %lx SUCCESSFULL\n", (int)mainMsg->hashRef) );
					ObjectInfo *objInf = globalObjectStack->getObjectInfo(mainMsg->hashRef);
					if(objInf) {
D( kprintf("STEP 6: OBJECT INFO FOUND!\n") );
						Java *threadClass = objInf->getClassHandler();
						ObjectField *field = objInf->getField("<alive>");
						if(field) field->setLong(1L);

						if(threadClass) {
D( kprintf("STEP 7: CLASS HANDLER FOUND\n") );
							Frame *myFrame = globalFrameStack->getNewFrame(100,100,NULL, mainMsg->hashRef);
							if(myFrame) {
D( kprintf("STEP 8: FRAME CREATED!\n");
   kprintf("Classname: %s\n", threadClass->getClassName()) );
								myFrame->push(mainMsg->hashRef);
//								if(mainMsg->hashRef == -33554432L)
								threadClass->runMethod("run()V", myFrame);
								globalFrameStack->removeFrame(myFrame);
D( kprintf("STEP 9: FINISHED!!!\n") );
							}
						}

						if(field) field->setLong(0L);
					}

					replyport=NULL;
					while(!replyport) replyport = CreatePort(NULL,0);
					// COME BACK !!!! Make exit more gracefully, e.g. after a number of tries/time just exit!
					mainMsg->amigaMessage.mn_Node.ln_Name = NULL;
					mainMsg->amigaMessage.mn_ReplyPort = replyport;
					mainMsg->amigaMessage.mn_Length = sizeof(struct java_message);
					mainMsg->messageType = MESSAGE_TYPE_THREADCOMPLETE;
					mainMsg->message	  = NULL;

					PutMsg(mainport, (Message *)mainMsg);
					WaitPort(replyport);	// Wait for OK!
D( kprintf("STEP 10: GOT REPLY!!!\n") );
				}
			}
			if(replyport) DeletePort(replyport);
		}

		delete mainMsg;
	}
#ifdef JDEBUG
//	if(debug) {
		D( kprintf("End of Thread\n") );
//	}
#endif
	return;
}

void loadInitialClasses() {
	globalClassStack->addHandler(new JavaLangLoader());

/*	globalClassStack->addHandler(new JavaIOLoader());
	globalClassStack->addHandler(new JavaNetLoader());
	globalClassStack->addHandler(new JavaOthersLoader());*/

	globalClassStack->loadClassNoObject("java/lang/Object");
	globalClassStack->loadClassNoObject("java/lang/VMSystem");
//	globalClassStack->loadClassNoObject("java/lang/Class");
//	globalClassStack->loadClassNoObject("java/lang/ClassLoader");
	globalClassStack->loadClassNoObject("java/lang/Thread");
	globalClassStack->loadClassNoObject("java/lang/ThreadMain");
	globalClassStack->loadClass("java/lang/String");
//	globalClassStack->loadClass("java/lang/System");
//	globalClassStack->loadClass("java/lang/reflect/Array");
}

void setupMainClass(int argc, char* argv[]) {
	unsigned long hash;
	JThreadMain *thClass = (JThreadMain *)globalClassStack->getClass("java/lang/ThreadMain");

	if ((argc > 0) && thClass) {
		hash = globalObjectStack->getNewInstance(thClass);
		for(int i = 0; argv[0][i]; i++) if (argv[0][i] == '.') argv[0][i] = '/';
		thClass->setMainClass(argv[0], argc, argv);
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

	// Set default CLASSPATH
	globalClassStack->setClassPath("classpath/,");
	char *cp = getenv("CLASSPATH");
	if(cp) globalClassStack->setClassPath(cp);

	// Read the commandline-arguments:
	int argpos = 1;
	while((argpos < argc) && (argv[argpos][0] == '-')) {
		// CLASSPATH
		if(!strcmp(argv[argpos], "-cp")) {
			if(argpos+1 < argc) globalClassStack->setClassPath(argv[++argpos]);
		}
		// DEBUG
		else if(!strcmp(argv[argpos], "-Xdebug")) {
			// COME BACK !!!!
		}
		// VERSION
		else if(!strcmp(argv[argpos], "-version")) {
			Printf("JAmiga Java Virtual Machine Version 0.0.0.0.0.5 pre-alpha\n");
			Printf("For Sun's Java 1.4.1\n");
			return;
		}
		// HELP
		else if(!strcmp(argv[argpos], "-?") || !strcmp(argv[argpos], "-help")) {
			Printf("Usage: JAmiga [-options] class [args...]\n");
			Printf("             (to execute a class)\n");
			Printf("   or  JAmiga [-options] jarfile [args...]\n");
			Printf("             (to execute a jar file)\n\n");
			Printf("where options include:\n");
			Printf("    -cp CLASSPATH <directories and zip/jar files separated by ;>\n");
			Printf("    -D<name>=<value>\n");
			Printf("                  set a system property\n");
			Printf("    -version      print version information\n");
			Printf("    -? -help      print this help message\n");
			Printf("    -p CLASSNAME  print information about class (like 'javap')\n");
			Printf("    -p2 CLASSNAME print information, but include disassembly\n");
			Printf("    -o            print Debug-Output\n");
			Printf("    -o2           print Debug-Output (Level 2)\n");
			return;
		}
		// PRINT only
		else if(!strcmp(argv[argpos], "-p")) {
			if(argpos+1 < argc) {
				globalClassStack->loadClass(argv[argpos+1]);
				Java *printClass = globalClassStack->getClass(argv[argpos+1]);
				Printf("Have come here !!!\n");
				printClass->printFields();
				printClass->printMethods(0);
			}
			return;
		}
		else if(!strcmp(argv[argpos], "-p2")) {
			if(argpos+1 < argc) {
				globalClassStack->loadClass(argv[argpos+1]);
				Java *printClass = globalClassStack->getClass(argv[argpos+1]);
				printClass->printClassInfo(1);
			}
			return;
		}
		// DEBUG option
		else if(!strcmp(argv[argpos], "-o")) {
			debug = 1;
		}
		else if(!strcmp(argv[argpos], "-o2")) {
			debug = 2;
		}
		// PROPERT(Y/IES)
		else if((argv[argpos][0] == '-') && (argv[argpos][1] == 'D')) {
			// COME BACK
		}
		argpos++;
	}

	loadInitialClasses();
//	return;

/*	Frame *myFrame = globalFrameStack->getNewFrame(10,10,NULL, 0xFF000000L);
	char *clName = "HelloWorld";
	myFrame->push(0xFF000000L);
	globalClassStack->loadClass(clName);
	globalClassStack->getClass(clName)->runMethod("main([Ljava/lang/String;)V", myFrame);
//	globalClassStack->getClass(clName)->printClassInfo();
//	globalFrameStack->removeFrame(myFrame);

	printf("Total number of prints: %i\n", (int)count);

	return;*/

	// start sockets
#ifndef NOSOCKETS
	initSockets();
#endif

	if(port = CreatePort(NULL, 0)) {
		globalPort = port;
		portsig = 1L << port->mp_SigBit;

//		Create Initial Class (Main Class)
		setupMainClass(argc-argpos, &argv[argpos]);

		if(globalThreadStack->getTotalThreads()) {
			D( kprintf("Now starting new process\n") );
			CreateNewProcTags(NP_Entry, startThread,NP_StackSize, 262144,NP_Name, "java_thread_1", TAG_END);
			D( kprintf("DONE !!!\n") );
		}
		while(globalThreadStack->getTotalThreads()) {
			signals = Wait(portsig | SIGBREAKF_CTRL_C);
			if(signals & SIGBREAKF_CTRL_C) {
				// Do kill all threads here ! (COME BACK !!!!)
			}
			if(signals & portsig) {
				// A Message has arrived!
				while(msg = GetMsg(port)) {
					struct java_message *currentMessage = (struct java_message*)msg;
D( kprintf("Request arrived, type %ld, threads: %ld\n", (int)currentMessage->messageType, (int)globalThreadStack->getTotalThreads()) );
					switch(currentMessage->messageType) {
						case MESSAGE_TYPE_WHICHTHREAD:
							if(globalThreadStack->newStackSize() > 0)
								hash = globalThreadStack->popNew();
							else
								hash = 0xFF000000L;
							currentMessage->hashRef = hash;
							if(hash != 0xFF000000L) globalThreadStack->addThread(hash);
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
						case MESSAGE_TYPE_CHECKHANDLE:
							{
								int myHandle = currentMessage->hashRef;
								int *result = new int;
								*result = globalFileStack->isValidHandle(myHandle);
								currentMessage->message = (char *)result;
							}
							ReplyMsg(msg);
							break;
						case MESSAGE_TYPE_FILESIZE:
							{
								unsigned long *result = new unsigned long;
								*result = globalFileStack->fileSize(currentMessage->hashRef);
								currentMessage->message = (char *)result;
							}
							ReplyMsg(msg);
							break;
						case MESSAGE_TYPE_FILESKIP:
							{
								unsigned long *result = new unsigned long;
								*result = globalFileStack->skip(currentMessage->hashRef, currentMessage->sizeRef);
								currentMessage->message = (char *)result;
							}
							ReplyMsg(msg);
							break;
						case MESSAGE_TYPE_FILESETPOS:
							{
								unsigned long *result = new unsigned long;
								*result = globalFileStack->setPos(currentMessage->hashRef, currentMessage->sizeRef);
								currentMessage->message = (char *)result;
							}
							ReplyMsg(msg);
							break;
						case MESSAGE_TYPE_FILEGETPOS:
							{
								unsigned long *result = new unsigned long;
								*result = globalFileStack->getPos(currentMessage->hashRef);
								currentMessage->message = (char *)result;
							}
							ReplyMsg(msg);
							break;
						case MESSAGE_TYPE_OPENFILEREAD:
							{
								int *myHandle = new int;
								*myHandle = globalFileStack->openFileRead(currentMessage->message);
								currentMessage->message = (char *)myHandle;
							}
							ReplyMsg(msg);
							break;
						case MESSAGE_TYPE_OPENFILEWRITE:
							{
								int *myHandle = new int;
								*myHandle = globalFileStack->openFileWrite(currentMessage->message);
								currentMessage->message = (char *)myHandle;
							}
							ReplyMsg(msg);
							break;
						case MESSAGE_TYPE_OPENFILEAPPEND:
							{
								int *myHandle = new int;
								*myHandle = globalFileStack->openFileAppend(currentMessage->message);
								currentMessage->message = (char *)myHandle;
							}
							ReplyMsg(msg);
							break;
						case MESSAGE_TYPE_OPENFILERW:
							{
								int *myHandle = new int;
								*myHandle = globalFileStack->openFileRW(currentMessage->message);
								currentMessage->message = (char *)myHandle;
							}
							ReplyMsg(msg);
							break;
						case MESSAGE_TYPE_CLOSEFILE:
							globalFileStack->closeFile(currentMessage->hashRef);
							ReplyMsg(msg);
							break;
						case MESSAGE_TYPE_FILEREAD:
							{
								unsigned long *result = new unsigned long;
								*result = globalFileStack->read(currentMessage->hashRef, currentMessage->message, currentMessage->sizeRef);
								currentMessage->message = (char *)result;
							}
							ReplyMsg(msg);
							break;
						case MESSAGE_TYPE_FILEWRITE:
							{
								int *result = new int;
								*result = globalFileStack->write(currentMessage->hashRef, currentMessage->message, currentMessage->sizeRef);
								currentMessage->message = (char *)result;
							}
							ReplyMsg(msg);
							break;
						case MESSAGE_TYPE_FILESETLEN:
							{
								unsigned long *result = new unsigned long;
								*result = globalFileStack->setLength(currentMessage->hashRef, currentMessage->sizeRef);
								currentMessage->message = (char *)result;
							}
							ReplyMsg(msg);
							break;
						case MESSAGE_TYPE_WRITESTDOUT:
//							Forbid();
							D( kprintf("Writing to StdOut: %s\n", currentMessage->message) );
							PutStr(currentMessage->message);
//							Printf("%s", currentMessage->message);
//							Permit();
							ReplyMsg(msg);
							break;
						case MESSAGE_TYPE_NEWTHREAD:
							{
								hash = currentMessage->hashRef;
								ObjectInfo *objInf = globalObjectStack->getObjectInfo(hash);
								if(objInf) {
									ObjectField *field = objInf->getField("name");
									JString *myCSClass = (JString *)globalClassStack->getClass("java/lang/String");
									if(field && myCSClass) {
										globalThreadStack->pushNew(hash);
//										Forbid();
//										printf("Now starting new thread: ");
//										myCSClass->print(field->getLong());
//										printf("\n");
//										Permit();
										CreateNewProcTags(NP_Entry, startThread, NP_StackSize, 262144, TAG_END); // NP_Name, field->getGeneric(), TAG_END);
									}
								}
								ReplyMsg(msg);
							}
							break;
						case MESSAGE_TYPE_BSDHOSTBYNAME:
						case MESSAGE_TYPE_BSDOPENSOCKET:
						case MESSAGE_TYPE_BSDCLOSESOCKET:
						case MESSAGE_TYPE_BSDSOCKETCONNECT:
						case MESSAGE_TYPE_BSDSOCKETWRITE:
						case MESSAGE_TYPE_BSDSOCKETREAD:
						case MESSAGE_TYPE_BSDSOCKETAVAIL:
						case MESSAGE_TYPE_BSDSOCKETLISTEN:
						case MESSAGE_TYPE_BSDSOCKETACCEPT:
						case MESSAGE_TYPE_BSDSOCKETBIND:
							signalSockets((struct Message *)currentMessage);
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

#ifdef JDEBUG
	if(debug) {
		Forbid();
		printf("Total Number of prints: %i\n", (int)count);
		Permit();
	}
#endif

	// Stop Sockets
#ifndef NOSOCKETS
	stopSockets();
#endif

	Delay(20);
}