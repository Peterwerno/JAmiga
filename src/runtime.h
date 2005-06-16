/*
 * File:    src/runtime.h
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
 * This file defines the methods and structures required to run methods
 * both interpreted as well as native ones.
 */

#ifndef JAMIGA_RUNTIME_H
#define JAMIGA_RUNTIME_H

#include "config.h"
#include "class.h"
#include "jnienv.h"

#define METHODFRAME_FLAG_RETURN 1

struct MethodFrame {
	struct MethodInfo *runningMethod;
	struct MethodFrame *prev;
	HEAPHANDLE ownHandle;
        int flags;
	int pc;
	int localSize;
	int stackSize;
	int stackPointer;
	unsigned long *locals;
	unsigned long *stack;
};

#ifndef JAMIGA_NORUNTIMEFUNCS

void RunMethod(JNIEnv *env, struct MethodInfo *method, struct MethodFrame *frame);

struct MethodInfo *FindVirtualMethod(JNIEnv *env, struct MethodInfo *nameAndType, HEAPHANDLE object);
struct MethodFrame *CreateNewFrame(JNIEnv *env, struct MethodInfo *methodInfo);
void RemoveFrame(JNIEnv *env, struct MethodFrame *frame);
void CallJNIMethod(JNIEnv *env, jclass clazz, char *sig, unsigned long *args, unsigned long *stack, void *funcPtr, int extraArgs, int *stackPointer);

#endif /* JAMIGA_NORUNTIMEFUNCS */

#endif


