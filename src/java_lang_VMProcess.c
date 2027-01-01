/*
 * File:    src/java_lang_VMProcess.c
 * Project: JAmiga
 *
 * Copyright (C) 2003-2026 Peter Werno
 *
 * This library is free software; you can redistribute it and/or
 * modify it under the terms of the GNU Lesser General Public
 * License as published by the Free Software Foundation; either
 * version 2.1 of the License, or (at your option) any later version.
 *
 * This library is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 * Lesser General Public License for more details.
 *
 * You should have received a copy of the GNU Lesser General Public
 * License along with this library; if not, see
 * <https://www.gnu.org/licenses/>.
 *
 * Peter Werno <pwerno@gmx.de>
 *
 */

/*
 * Implements native methods of the class
 * java.lang.VMProcess (classpath/java/lang/VMProcess.java)
 *
 * AmigaDOS has no pipes that are there on every system (PIPE: has to be
 * mounted), so the command gets two file handles whose handler is a thread of
 * the VM: Read(), Write() and Close() of the command arrive as packets at the
 * port of the struct Child, and nativeServe() answers them.
 */

#include <string.h>
#include <exec/types.h>
#include <exec/memory.h>
#include <exec/ports.h>
#include <dos/dos.h>
#include <dos/dosextens.h>
#include <dos/dostags.h>
#include <dos/var.h>
#include <proto/exec.h>
#include <proto/dos.h>

#include "config.h"
#include "java_lang_VMProcess.h"
#include "natives.h"
#include "interpreter.h"

extern volatile int jamigaStopping;	/* java_lang_VMRuntime.c */
extern struct Task *jamigaMainTask;

/* fh_Arg1 of the two file handles */
#define HANDLE_IN	1
#define HANDLE_OUT	2

/* A java program should run without "Stack" in the Shell */
#define COMMAND_STACK	65536

/* Data for the command's input, or (length 0) its end */
struct Chunk {
	struct Chunk *next;
	LONG length, used;
	UBYTE data[1];
};

struct Child {
	struct MsgPort port;
	BPTR in, out;			/* the handles, 0 after Close() */
	int open;				/* how many are not closed */
	struct Chunk *first, *last;	/* input, changed under Forbid() */
	struct DosPacket *reading;	/* waits for input */
	struct DosPacket *writing;	/* its data is not yet all taken */
	LONG written;
	int hold;				/* Java has enough unread output */
	int noOutput;			/* nobody reads any more */
	int broken;				/* it was asked to end */
};

/*
 * Asks the command to end, like Ctrl-C in the Shell. Its process is the one
 * that has our handles.
 */
static void BreakChild(struct Child *child) {
	struct Process *proc;
	LONG i;

	Forbid();
	for(i = MaxCli(); i > 0; i--) {
		proc = FindCliProc(i);
		if(proc && (struct Task *)proc != FindTask(NULL) &&
		   ((child->out && proc->pr_COS == child->out) || (child->in && proc->pr_CIS == child->in)))
			Signal((struct Task *)proc, SIGBREAKF_CTRL_C);
	}
	Permit();
}

/* The input that is there for a waiting Read(); 1 if it was answered */
static int AnswerRead(struct Child *child) {
	struct DosPacket *packet = child->reading;
	struct Chunk *chunk;
	LONG n;

	if(!packet) return 0;
	Forbid();
	chunk = child->first;
	Permit();
	if(!chunk) return 0;
	n = chunk->length - chunk->used;
	if(n > packet->dp_Arg3) n = packet->dp_Arg3;
	if(n > 0) CopyMem(chunk->data + chunk->used, (APTR)packet->dp_Arg2, n);
	chunk->used += n;
	// (the end stays the end)
	if(chunk->length && chunk->used == chunk->length) {
		Forbid();
		child->first = chunk->next;
		if(!child->first) child->last = NULL;
		Permit();
		FreeVec(chunk);
	}
	child->reading = NULL;
	ReplyPkt(packet, n, 0);
	return 1;
}

/**
 * Class:   java.lang.VMProcess
 * Method:  nativeOpen
 * Type:    ()I
 * STATICMETHOD
 * @return the struct Child for the other methods, 0 without memory
 */
void JAmiga_java_lang_VMProcess_nativeOpen(JNIEnv *env, struct MethodFrame *frame) {
	struct Child *child = AllocMem(sizeof(struct Child), MEMF_PUBLIC | MEMF_CLEAR);
	struct FileHandle *in, *out;

	if(child) {
		child->port.mp_Node.ln_Type = NT_MSGPORT;
		child->port.mp_Flags = PA_IGNORE;	// until nativeServe()
		child->port.mp_MsgList.lh_Head = (struct Node *)&child->port.mp_MsgList.lh_Tail;
		child->port.mp_MsgList.lh_TailPred = (struct Node *)&child->port.mp_MsgList.lh_Head;
		in = AllocDosObject(DOS_FILEHANDLE, NULL);
		out = AllocDosObject(DOS_FILEHANDLE, NULL);
		if(in && out) {
			in->fh_Type = out->fh_Type = &child->port;
			in->fh_Arg1 = HANDLE_IN;
			out->fh_Arg1 = HANDLE_OUT;
			child->in = MKBADDR(in);
			child->out = MKBADDR(out);
			child->open = 2;
		}
		else {
			if(in) FreeDosObject(DOS_FILEHANDLE, in);
			if(out) FreeDosObject(DOS_FILEHANDLE, out);
			FreeMem(child, sizeof(struct Child));
			child = NULL;
		}
	}
	frame->stack[frame->stackPointer++] = (unsigned long)child;
}

/**
 * Waits until the command has written something and takes it, and answers its
 * other packets meanwhile.
 *
 * Class:   java.lang.VMProcess
 * Method:  nativeServe
 * Type:    (I[B)I
 * STATICMETHOD
 * @return the number of bytes, or -1 when both handles are closed
 */
void JAmiga_java_lang_VMProcess_nativeServe(JNIEnv *env, struct MethodFrame *frame) {
	struct Child *child = (struct Child *)frame->locals[0];
	jbyteArray buffer = (jbyteArray)frame->locals[1];
	jsize size = (*env)->GetArrayLength(env, buffer);
	struct DosPacket *packet;
	struct Message *message;
	LONG n, result = 0;
	int ticks = 0;
	BYTE sigBit = AllocSignal(-1);

	if(sigBit < 0) {
		// (does not happen: our threads need few signals)
		sigBit = SIGB_SINGLE;
		SetSignal(0, SIGF_SINGLE);
	}
	Forbid();
	child->port.mp_SigTask = FindTask(NULL);
	child->port.mp_SigBit = sigBit;
	child->port.mp_Flags = PA_SIGNAL;
	Permit();

	while(!result) {
		// The VM ends, and its memory with it: the command has to end first
		if(jamigaStopping) {
			child->noOutput = 1;
			BreakChild(child);
			if(child->reading) {
				ReplyPkt(child->reading, 0, 0);
				child->reading = NULL;
			}
		}
		if((packet = child->writing) != NULL && (!child->hold || child->noOutput)) {
			n = packet->dp_Arg3 - child->written;
			if(child->noOutput) n = 0;
			if(n > size) n = size;
			if(n > 0) {
				(*env)->SetByteArrayRegion(env, buffer, 0, n, (jbyte *)packet->dp_Arg2 + child->written);
				child->written += n;
				result = n;
			}
			if(child->noOutput || child->written >= packet->dp_Arg3) {
				child->writing = NULL;
				ReplyPkt(packet, packet->dp_Arg3, 0);
			}
			continue;
		}
		if(AnswerRead(child)) continue;
		if(!child->open) {
			result = -1;
			break;
		}
		message = GetMsg(&child->port);
		if(!message) {
			// A program that is just starting can lose the Ctrl-C
			if(child->broken || jamigaStopping) {
				Delay(5);
				if(++ticks % 20 == 0) BreakChild(child);
			}
			else Wait((1L << sigBit) | SIGBREAKF_CTRL_E);
			continue;
		}
		packet = (struct DosPacket *)message->mn_Node.ln_Name;
		// (it had not started yet when nativeBreak() was called, or goes on)
		if(child->broken && packet->dp_Type != ACTION_END) BreakChild(child);
		switch(packet->dp_Type) {
			case ACTION_WRITE:
				child->writing = packet;
				child->written = 0;
				break;
			case ACTION_READ:
				if(jamigaStopping) ReplyPkt(packet, 0, 0);
				else child->reading = packet;
				break;
			case ACTION_END:
				child->open--;
				ReplyPkt(packet, DOSTRUE, 0);
				break;
			case ACTION_SEEK:
				// (0 would be a position)
				ReplyPkt(packet, -1, ERROR_OBJECT_WRONG_TYPE);
				break;
			default:
				ReplyPkt(packet, DOSFALSE, ERROR_ACTION_NOT_KNOWN);
		}
	}

	Forbid();
	child->port.mp_Flags = PA_IGNORE;
	child->port.mp_SigTask = NULL;
	Permit();
	if(sigBit != SIGB_SINGLE) FreeSignal(sigBit);
	frame->stack[frame->stackPointer++] = result;
}

/**
 * After the last nativeServe(): other threads may still use the Child until
 * the object forgets it, so this is called with the object locked
 *
 * Class:   java.lang.VMProcess
 * Method:  nativeFree
 * Type:    (I)V
 * STATICMETHOD
 */
void JAmiga_java_lang_VMProcess_nativeFree(JNIEnv *env, struct MethodFrame *frame) {
	struct Child *child = (struct Child *)frame->locals[0];
	struct Chunk *chunk;

	while((chunk = child->first) != NULL) {
		child->first = chunk->next;
		FreeVec(chunk);
	}
	FreeMem(child, sizeof(struct Child));
}

/**
 * Class:   java.lang.VMProcess
 * Method:  nativeFeed
 * Type:    (I[BII)Z
 * STATICMETHOD
 *
 * Input for the command; no bytes: its end
 */
void JAmiga_java_lang_VMProcess_nativeFeed(JNIEnv *env, struct MethodFrame *frame) {
	struct Child *child = (struct Child *)frame->locals[0];
	jint length = frame->locals[3];
	struct Chunk *chunk = AllocVec(sizeof(struct Chunk) + length, MEMF_ANY);

	if(chunk) {
		chunk->next = NULL;
		chunk->length = length;
		chunk->used = 0;
		if(length) (*env)->GetByteArrayRegion(env, (jbyteArray)frame->locals[1], frame->locals[2], length, (jbyte *)chunk->data);
		Forbid();
		if(child->last) child->last->next = chunk;
		else child->first = chunk;
		child->last = chunk;
		if(child->port.mp_SigTask) Signal(child->port.mp_SigTask, 1L << child->port.mp_SigBit);
		Permit();
	}
	frame->stack[frame->stackPointer++] = chunk != NULL;
}

/**
 * Class:   java.lang.VMProcess
 * Method:  nativeHold
 * Type:    (IZ)V
 * STATICMETHOD
 *
 * From now on the command has to wait when it writes (or no longer)
 */
void JAmiga_java_lang_VMProcess_nativeHold(JNIEnv *env, struct MethodFrame *frame) {
	struct Child *child = (struct Child *)frame->locals[0];

	Forbid();
	child->hold = frame->locals[1];
	if(child->port.mp_SigTask) Signal(child->port.mp_SigTask, 1L << child->port.mp_SigBit);
	Permit();
}

/**
 * Class:   java.lang.VMProcess
 * Method:  nativeBreak
 * Type:    (I)V
 * STATICMETHOD
 */
void JAmiga_java_lang_VMProcess_nativeBreak(JNIEnv *env, struct MethodFrame *frame) {
	struct Child *child = (struct Child *)frame->locals[0];

	child->broken = 1;
	BreakChild(child);
}

/*
 * The Shell cuts long lines (AROS after 250 characters, AmigaOS 3 after 512),
 * but NetBeans, for example, gives compilers a class path. So this process,
 * which is as one of the Shell, runs the program with them.
 */
#define LINE_MAX	240

struct Start {
	struct Message message;
	BPTR program;
	BPTR home;			/* its drawer, for PROGDIR: */
	const char *name, *args;
	LONG result;
};

static void RunLong(void) {
	struct Process *me = (struct Process *)FindTask(NULL);
	struct Start *start;

	WaitPort(&me->pr_MsgPort);
	start = (struct Start *)GetMsg(&me->pr_MsgPort);
	SetProgramName((CONST_STRPTR)start->name);
	start->home = SetProgramDir(start->home);
	start->result = RunCommand(start->program, COMMAND_STACK, (CONST_STRPTR)start->args, strlen(start->args));
	start->home = SetProgramDir(start->home);
	// The code of this process belongs to the VM, which may end now
	Forbid();
	ReplyMsg(&start->message);
}

/*
 * Runs a line that is too long for the Shell; 0 if it is not the name of a
 * program (but of a script).
 */
static int LongCommand(struct Child *child, const char *line, LONG *result) {
	struct Start start;
	struct Process *proc = NULL;
	char name[512], *n = name, *end;
	const char *p = line;
	char stop = *p == '"' ? *p++ : ' ';
	BPTR lock;

	strcpy(name, "C:");
	for(n = name + 2; *p && *p != stop && n < name + sizeof(name) - 1; ) {
		if(stop == '"' && *p == '*' && p[1]) p++;
		*n++ = *p++;
	}
	*n = 0;
	if(*p) p++;
	while(*p == ' ') p++;

	memset(&start, 0, sizeof(start));
	start.name = name + 2;
	lock = Lock((CONST_STRPTR)start.name, ACCESS_READ);
	if(!lock) {
		start.name = name;
		lock = Lock((CONST_STRPTR)name, ACCESS_READ);
	}
	if(lock) {
		start.home = ParentDir(lock);
		UnLock(lock);
	}
	start.program = LoadSeg((CONST_STRPTR)start.name);
	// The arguments end with a new line
	start.args = end = AllocVec(strlen(p) + 2, MEMF_PUBLIC);
	start.message.mn_ReplyPort = CreateMsgPort();
	if(end && start.program && start.message.mn_ReplyPort) {
		strcpy(end, p);
		strcat(end, "\n");
		proc = CreateNewProcTags(JA_NP_NATIVE NP_Entry, (ULONG)RunLong,
			NP_Name, (ULONG)start.name,
			NP_Cli, TRUE,
			NP_CommandName, (ULONG)start.name,
			NP_Input, (ULONG)child->in,
			NP_CloseInput, FALSE,
			NP_Output, (ULONG)child->out,
			NP_CloseOutput, FALSE,
			JA_NP_STACK(8192),
			TAG_END);
	}
	if(proc) {
		PutMsg(&proc->pr_MsgPort, &start.message);
		WaitPort(start.message.mn_ReplyPort);
		GetMsg(start.message.mn_ReplyPort);
		*result = start.result;
	}
	if(start.message.mn_ReplyPort) DeleteMsgPort(start.message.mn_ReplyPort);
	if(end) FreeVec(end);
	if(start.program) UnLoadSeg(start.program);
	if(start.home) UnLock(start.home);
	return proc != NULL;
}

/**
 * Runs the command and comes back when it has ended.
 *
 * Class:   java.lang.VMProcess
 * Method:  nativeRun
 * Type:    (ILjava/lang/String;Ljava/lang/String;[Ljava/lang/String;)I
 * STATICMETHOD
 */
void JAmiga_java_lang_VMProcess_nativeRun(JNIEnv *env, struct MethodFrame *frame) {
	struct Child *child = (struct Child *)frame->locals[0];
	jstring command = (jstring)frame->locals[1];
	jstring dir = (jstring)frame->locals[2];
	jobjectArray vars = (jobjectArray)frame->locals[3];
	const char *line = (*env)->GetStringUTFChars(env, command, NULL);
	const char *path;
	BPTR lock = 0, oldDir = 0, handle;
	LONG result = -1;
	int i;

	if(dir && (path = (*env)->GetStringUTFChars(env, dir, NULL)) != NULL) {
		lock = Lock((CONST_STRPTR)path, ACCESS_READ);
		(*env)->ReleaseStringUTFChars(env, dir, path);
	}
	// The command gets a copy of the local variables of this process
	for(i = 0; vars && i < (*env)->GetArrayLength(env, vars); i++) {
		jstring var = (jstring)(*env)->GetObjectArrayElement(env, vars, i);
		const char *text = var ? (*env)->GetStringUTFChars(env, var, NULL) : NULL;
		char *copy = text ? AllocVec(strlen(text) + 1, MEMF_ANY) : NULL, *value;
		if(copy) strcpy(copy, text);
		if(copy && (value = strchr(copy, '=')) != NULL) {
			*value++ = 0;
			SetVar((CONST_STRPTR)copy, (CONST_STRPTR)value, -1, GVF_LOCAL_ONLY);
		}
		FreeVec(copy);
		if(text) (*env)->ReleaseStringUTFChars(env, var, text);
	}

	if(lock) oldDir = CurrentDir(lock);
	if(line && (strlen(line) <= LINE_MAX || !LongCommand(child, line, &result))) result = SystemTags((CONST_STRPTR)line,
		SYS_Input, (ULONG)child->in,
		SYS_Output, (ULONG)child->out,
		SYS_UserShell, TRUE,
		NP_StackSize, COMMAND_STACK,
		TAG_END);
	if(lock) {
		CurrentDir(oldDir);
		UnLock(lock);
	}
	// After the second Close() the Child may be gone
	Forbid();
	handle = child->in;
	child->in = 0;
	Permit();
	Close(handle);
	Forbid();
	handle = child->out;
	child->out = 0;
	Permit();
	Close(handle);
	if(line) (*env)->ReleaseStringUTFChars(env, command, line);
	frame->stack[frame->stackPointer++] = result;
}

/* Is there a file (not a drawer) with this name in the current directory? */
static int IsFile(const char *name) {
	struct FileInfoBlock *info;
	BPTR lock = Lock((CONST_STRPTR)name, ACCESS_READ);
	int result = 0;

	if(!lock) return 0;
	info = AllocDosObject(DOS_FIB, NULL);
	if(info) {
		result = Examine(lock, info) && info->fib_DirEntryType < 0;
		FreeDosObject(DOS_FIB, info);
	}
	UnLock(lock);
	return result;
}

/**
 * Looks for a command as the Shell does. The processes of our threads do not
 * have the Shell's path, so a command from there gets its full name.
 *
 * Class:   java.lang.VMProcess
 * Method:  nativeFind
 * Type:    (Ljava/lang/String;Ljava/lang/String;)Ljava/lang/String;
 * STATICMETHOD
 * @return its name for the Shell, or null
 */
void JAmiga_java_lang_VMProcess_nativeFind(JNIEnv *env, struct MethodFrame *frame) {
	jstring name = (jstring)frame->locals[0];
	jstring dir = (jstring)frame->locals[1];
	const char *text = (*env)->GetStringUTFChars(env, name, NULL);
	const char *path;
	struct CommandLineInterface *cli;
	struct Node { BPTR next, lock; } *node;
	jstring result = NULL;
	char full[512];
	BPTR lock = 0, oldDir = 0;

	if(dir && (path = (*env)->GetStringUTFChars(env, dir, NULL)) != NULL) {
		lock = Lock((CONST_STRPTR)path, ACCESS_READ);
		(*env)->ReleaseStringUTFChars(env, dir, path);
	}
	if(text && *text && (!dir || lock)) {
		if(lock) oldDir = CurrentDir(lock);
		if(IsFile(text)) {
			BPTR file;

			result = name;
			// (the drawer of this program, the command has another one)
			if(!strncmp(text, "PROGDIR:", 8) && (file = Lock((CONST_STRPTR)text, ACCESS_READ)) != 0) {
				if(NameFromLock(file, (STRPTR)full, sizeof(full))) result = (*env)->NewStringUTF(env, full);
				UnLock(file);
			}
		}
		else if(!strpbrk(text, ":/")) {
			struct Segment *segment;

			Forbid();
			segment = FindSegment((CONST_STRPTR)text, NULL, FALSE);
			if(!segment) segment = FindSegment((CONST_STRPTR)text, NULL, TRUE);
			Permit();
			strcpy(full, "C:");
			strncat(full, text, sizeof(full) - 3);
			if(segment || IsFile(full)) result = name;
		}
		if(!result && !strpbrk(text, ":/")) {
			cli = (struct CommandLineInterface *)BADDR(((struct Process *)jamigaMainTask)->pr_CLI);
			for(node = cli ? BADDR(cli->cli_CommandDir) : NULL; node && !result; node = BADDR(node->next)) {
				if(node->lock && NameFromLock(node->lock, (STRPTR)full, sizeof(full)) &&
				   AddPart((STRPTR)full, (CONST_STRPTR)text, sizeof(full)) && IsFile(full))
					result = (*env)->NewStringUTF(env, full);
			}
		}
		if(lock) CurrentDir(oldDir);
	}
	if(lock) UnLock(lock);
	if(text) (*env)->ReleaseStringUTFChars(env, name, text);
	frame->stack[frame->stackPointer++] = (unsigned long)result;
}
