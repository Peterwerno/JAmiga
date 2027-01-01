/*
 * File:    src/runtime.h
 * Project: JAmiga
 *
 * Copyright (C) 2003-2004 Peter Werno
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
	struct MethodFrame *caller;	/* like prev, but RunMethod() does not clear it (stack traces) */
	char *end;	/* first free byte of the thread's frame area behind this frame (see CreateNewFrame) */
};

// Also needed by natives (thread end), so outside the guard below
void FreeFrameCache(JNIEnv *env);

#ifndef JAMIGA_NORUNTIMEFUNCS

void RunMethod(JNIEnv *env, struct MethodInfo *method, struct MethodFrame *frame);

struct MethodInfo *FindVirtualMethod(JNIEnv *env, struct MethodInfo *nameAndType, HEAPHANDLE object);
struct MethodInfo *PackageMethod(JavaVM *vm, struct ClassInfo *clazz, struct MethodInfo *method, struct MethodInfo *found);
struct MethodFrame *CreateNewFrame(JNIEnv *env, struct MethodInfo *methodInfo);
void RemoveFrame(JNIEnv *env, struct MethodFrame *frame);
void CallJNIMethod(JNIEnv *env, jclass clazz, char *sig, unsigned long *args, unsigned long *stack, void *funcPtr, int extraArgs, int *stackPointer);

#endif /* JAMIGA_NORUNTIMEFUNCS */

#endif


