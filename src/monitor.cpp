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

#include "JAmiga.h"
#include "Java.h"
#include "Stack.h"
#include "monitor.h"

#include "java_lang.h"
#include "java_io.h"
#include "java_net.h"
#include "java_others.h"

#include <netdb.h>
#include <netinet/in.h>
#include <unistd.h>
#include <sys/socket.h>
#include <arpa/inet.h>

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
 * This function will open the bsdsocket.library
 * for the new task. It requires the Task-Hash-
 * Ref as parameter and stores the SocketBase
 * Pointer in a variable <socketbase> of this
 * Object.
 */

void openThreadSocketBase(int threadHashRef) {
	ObjectInfo *objInf = globalObjectStack->getObjectInfo(threadHashRef);
	if(!objInf) return;
	Library *sockbase = OpenLibrary("bsdsocket.library", 0);
	if(!sockbase) return;
	objInf->addField("<socketbase>", "G");
	ObjectField *field = objInf->getField("<socketbase>");
	if(field) field->setGeneric((char *)sockbase);
}

/*
 * This function frees the socketbase of a Thread
 */

void closeThreadSocketBase(int threadHashRef) {
	ObjectInfo *objInf = globalObjectStack->getObjectInfo(threadHashRef);
	if(!objInf) return;
	Library *sockbase = NULL;
	ObjectField *field = objInf->getField("<socketbase>");
	if(field) sockbase = (Library *)field->getGeneric();
	if(sockbase) CloseLibrary(sockbase);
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
						ObjectField *field = objInf->getField("<running>");
						if(field) field->setLong(1L);

						if(threadClass) {
							Frame *myFrame = globalFrameStack->getNewFrame(10,10,NULL, mainMsg->hashRef);
							if(myFrame) {
								openThreadSocketBase(mainMsg->hashRef);
								myFrame->push(mainMsg->hashRef);
								threadClass->runMethod("run()V", myFrame);
								globalFrameStack->removeFrame(myFrame);
								closeThreadSocketBase(mainMsg->hashRef);
							}
						}

						if(field) field->setLong(0L);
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
	if(debug) {
		Forbid();
		printf("End of Thread\n");
		Delay(50);
		Permit();
	}
#endif
}

void loadInitialClasses() {
	globalClassStack->addHandler(new JavaLangLoader());
	globalClassStack->addHandler(new JavaIOLoader());
	globalClassStack->addHandler(new JavaNetLoader());
	globalClassStack->addHandler(new JavaOthersLoader());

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

	if((argc > 0) && thClass) {
		hash = globalObjectStack->getNewInstance(thClass);
		if(argc > 0) thClass->setMainClass(argv[0], argc, argv);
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

	// Check, if parameters indicate "javap" -behaviour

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
			Printf("JAmiga Java Virtual Machine Version 0.0.1 pre-alpha\n");
			Printf("For Sun's Java 1.3.1\n");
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

/*	Frame *myFrame = globalFrameStack->getNewFrame(10,10,NULL, 0xFF000000L);
	char *clName = "FileTest";
	myFrame->push(0xFF000000L);
	globalClassStack->loadClass(clName);
	globalClassStack->getClass(clName)->runMethod("main([Ljava/lang/String;)V", myFrame);
//	globalClassStack->getClass(clName)->printClassInfo();
//	globalFrameStack->removeFrame(myFrame);

	printf("Total number of prints: %i\n", (int)count);

	return;*/

	if(port = CreatePort("java_sync_port", 0)) {
		portsig = 1L << port->mp_SigBit;

//		Create Initial Class (Main Class)
		setupMainClass(argc-argpos, &argv[argpos]);

		if(globalThreadStack->getTotalThreads()) {
			printf("New Process...\n");
			CreateNewProcTags(NP_Entry, startThread,NP_StackSize, 262144,NP_Name, "java_thread_1", TAG_END);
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
						case MESSAGE_TYPE_OPENFILEREAD:
							{
								int myHandle = globalFileStack->openFileRead(currentMessage->message);
								currentMessage->hashRef = myHandle;
							}
							ReplyMsg(msg);
							break;
						case MESSAGE_TYPE_OPENFILEWRITE:
							{
								int myHandle = globalFileStack->openFileWrite(currentMessage->message);
								currentMessage->hashRef = myHandle;
							}
							ReplyMsg(msg);
							break;
						case MESSAGE_TYPE_OPENFILERW:
							{
								int myHandle = globalFileStack->openFileRW(currentMessage->message);
								currentMessage->hashRef = myHandle;
							}
							ReplyMsg(msg);
							break;
						case MESSAGE_TYPE_CLOSEFILE:
							globalFileStack->closeFile(currentMessage->hashRef);
							ReplyMsg(msg);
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
						case MESSAGE_TYPE_BSDHOSTBYNAME:
							{
								struct hostent *host = gethostbyname(currentMessage->message);
								currentMessage->message = (char *)host;
								ReplyMsg(msg);
							}
							break;
						case MESSAGE_TYPE_BSDOPENSOCKET:
							{
								int sd = -1;
								switch(currentMessage->hashRef) {
									case MESSAGE_SOCKET_TYPE_TCP:
										sd = socket(PF_INET, SOCK_STREAM, 0);
										break;
									case MESSAGE_SOCKET_TYPE_UDP:
										sd = socket(PF_INET, SOCK_DGRAM, 0);
										break;
								}
								unsigned long *result = NULL;
								if(sd != -1) {
									long tmp = 1;
									result = new unsigned long;
									*result = sd;
								}

								currentMessage->message = (char *)result;
								ReplyMsg(msg);
							}
							break;
						case MESSAGE_TYPE_BSDCLOSESOCKET:
//							CloseSocket(currentMessage->hashRef);
							ReplyMsg(msg);
							break;
						case MESSAGE_TYPE_BSDSOCKETCONNECT:
							{
								int result = connect(currentMessage->hashRef, (struct sockaddr *)currentMessage->message, sizeof(struct sockaddr_in));
								if(result != 0) currentMessage->message = NULL;
								ReplyMsg(msg);
							}
							break;
						case MESSAGE_TYPE_BSDSOCKETWRITE:
							{
								int result = send(currentMessage->hashRef, currentMessage->message, 1, 0);
								if(result < 0) currentMessage->message = NULL;
								ReplyMsg(msg);
							}
							break;
						case MESSAGE_TYPE_BSDSOCKETREAD:
							{
								unsigned long result = recv(currentMessage->hashRef, currentMessage->message, 1, 0);
								currentMessage->message = (char *)result;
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

#ifdef JDEBUG
	if(debug) {
		Forbid();
		printf("Total Number of prints: %i\n", (int)count);
		Permit();
	}
#endif

	Delay(20);
}