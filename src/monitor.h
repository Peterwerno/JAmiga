#ifndef MONITOR_H
#define MONITOR_H

#include <clib/exec_protos.h>

#define MESSAGE_TYPE_WHICHTHREAD		1
#define MESSAGE_TYPE_THREADCOMPLETE	2
#define MESSAGE_TYPE_NOTIFY			3
#define MESSAGE_TYPE_MONITORENTER	4
#define MESSAGE_TYPE_MONITOREXIT		5
#define MESSAGE_TYPE_WRITESTDOUT		6
#define MESSAGE_TYPE_NEWTHREAD		7

#define MESSAGE_TYPE_OPENFILEREAD	8
#define MESSAGE_TYPE_OPENFILEWRITE	9
#define MESSAGE_TYPE_OPENFILEAPPEND	10
#define MESSAGE_TYPE_OPENFILERW		11
#define MESSAGE_TYPE_CLOSEFILE		12
#define MESSAGE_TYPE_CHECKHANDLE		13
#define MESSAGE_TYPE_FILESIZE			14
#define MESSAGE_TYPE_FILESKIP			15
#define MESSAGE_TYPE_FILEREAD			16
#define MESSAGE_TYPE_FILEWRITE		17
#define MESSAGE_TYPE_FILESETPOS		18
#define MESSAGE_TYPE_FILEGETPOS		19
#define MESSAGE_TYPE_FILESETLEN		20

#define MESSAGE_TYPE_BSDHOSTBYNAME		100
#define MESSAGE_TYPE_BSDOPENSOCKET		101
#define MESSAGE_TYPE_BSDCLOSESOCKET		102
#define MESSAGE_TYPE_BSDSOCKETCONNECT	103
#define MESSAGE_TYPE_BSDSOCKETREAD		104
#define MESSAGE_TYPE_BSDSOCKETWRITE		105
#define MESSAGE_TYPE_BSDSOCKETAVAIL		106
#define MESSAGE_TYPE_BSDSOCKETLISTEN	107
#define MESSAGE_TYPE_BSDSOCKETACCEPT	108
#define MESSAGE_TYPE_BSDSOCKETBIND		109

#define MESSAGE_SOCKET_TYPE_TCP			1
#define MESSAGE_SOCKET_TYPE_UDP			2

/* The java_message - structure will be used
 * in the messaging-mechanism. It contains
 * all the necessary information for all cases */

struct java_message {
	struct Message amigaMessage;
	int messageType;		// See MESSAGE_TYPE_XXX above
	ULONG hashRef;			// The hashRef into the objectStack
	ULONG sizeRef;			// An additional SIZE operator (rarely used)
	char *message;			// A pointer to a string (or null)
};

/* The monitor method should be called by the main
 * method with the same parameters. It will then
 * initiate the class given as the first parameter! */

struct MsgPort *getGlobalPort();
void loadInitialClasses();
void monitor(int argc, char *argv[]);
//__saveds
void startThread(void);



#endif