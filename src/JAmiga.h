/*
 * File:    JAmiga.h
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
 * Generic defines for JAmiga
 */

#ifndef JAMIGA_H
#define JAMIGA_H

#include "AmigaSpec.h"

#ifdef __AMIGA__
#include <exec/ports.h>
#include <exec/types.h>
#endif

extern MsgPort *globalPort;

#define MESSAGE_TYPE_WHICHTHREAD	1
#define MESSAGE_TYPE_THREADCOMPLETE	2
#define MESSAGE_TYPE_NOTIFY		3
#define MESSAGE_TYPE_MONITORENTER	4
#define MESSAGE_TYPE_MONITOREXIT	5
#define MESSAGE_TYPE_WRITESTDOUT	6
#define MESSAGE_TYPE_NEWTHREAD		7
#define MESSAGE_TYPE_EXIT				8

#define MESSAGE_TYPE_OPENFILEREAD	50
#define MESSAGE_TYPE_OPENFILEWRITE	51
#define MESSAGE_TYPE_OPENFILEAPPEND	52
#define MESSAGE_TYPE_OPENFILERW		53
#define MESSAGE_TYPE_CLOSEFILE		54
#define MESSAGE_TYPE_CHECKHANDLE	55
#define MESSAGE_TYPE_FILESIZE		56
#define MESSAGE_TYPE_FILESKIP		57
#define MESSAGE_TYPE_FILEREAD		58
#define MESSAGE_TYPE_FILEWRITE		59
#define MESSAGE_TYPE_FILESETPOS		60
#define MESSAGE_TYPE_FILEGETPOS		61
#define MESSAGE_TYPE_FILESETLEN		62

#define MESSAGE_TYPE_BSDLOCALHOSTNAME	100
#define MESSAGE_TYPE_BSDHOSTBYNAME	101
#define MESSAGE_TYPE_BSDHOSTBYADDR	102
#define MESSAGE_TYPE_BSDOPENSOCKET	103
#define MESSAGE_TYPE_BSDCLOSESOCKET	104
#define MESSAGE_TYPE_BSDSOCKETCONNECT	105
#define MESSAGE_TYPE_BSDSOCKETREAD	106
#define MESSAGE_TYPE_BSDSOCKETWRITE	107
#define MESSAGE_TYPE_BSDSOCKETAVAIL	108
#define MESSAGE_TYPE_BSDSOCKETLISTEN	109
#define MESSAGE_TYPE_BSDSOCKETACCEPT	110
#define MESSAGE_TYPE_BSDSOCKETBIND	111
#define MESSAGE_TYPE_BSDSOCKETSENDTO	112
#define MESSAGE_TYPE_BSDSOCKETRECEIVE	113
#define MESSAGE_TYPE_BSDSOCKETJOIN	114
#define MESSAGE_TYPE_BSDSOCKETLEAVE	115
#ifdef USE_NET_V4
#define MESSAGE_TYPE_BSDOBTAININTERFACELIST	116
#define MESSAGE_TYPE_BSDRELEASEINTERFACELIST	117
#endif

#define MESSAGE_SOCKET_TYPE_TCP		1
#define MESSAGE_SOCKET_TYPE_UDP		2

#define THREAD_SIGNAL_EXIT				0x00000001L
#define THREAD_SIGNAL_NONE				0x00000000L

/* the java_message - structure will be used
 * in the messaging-mechanism. It contains
 * all the necessary information for all cases */

struct java_message {
    struct Message amigaMessage;
    int messageType;	// See MESSAGE_TYPE_XXX above
    ULONG hashRef;	// The hashRef into the Object Frame
    ULONG sizeRef;	// An additional SIZE parameter
    char *message;	// A pointer to a string (or any data)
};

void runJAmiga(int argc, char *argv[], int startArgs);

#endif