/*
 * File:    java17/walk.c
 * Project: JAmiga
 *
 * Copyright (C) 2026 Peter Werno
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
 * Looking at the stack (java.lang.StackWalker and others), at arrays by
 * reflection (java.lang.reflect.Array), and at the program itself
 * (java.lang.ProcessHandle)
 */

#include "java17.h"
#include "java_lang_reflect_Const.h"

/* StackWalker. A walk is over when callStackWalk() returns, so the frames
   stay where they are until then */

#define WALK_CLASSES 2		/* only classes, no methods */
#define WALK_HIDDEN 0x20	/* also what is left out in stack traces */

struct Walk {
	struct MethodFrame *next;
	JNIEnv *env;
};

static int IsFrame(struct MethodFrame *f, int hidden) {
	return f->runningMethod && f->runningMethod->name && f->runningMethod->clazz && (hidden || !Java17HiddenFrame(f->runningMethod));
}

/* Puts up to count frames into to[start] and so on; returns the end */
static int PutFrames(JNIEnv *env, struct Walk *walk, long mode, int count, int start, jobjectArray to) {
	static jfieldID memberID = 0, bciID;
	int end = start;

	if(!memberID) {
		jclass info = (*env)->FindClass(env, "java/lang/StackFrameInfo");
		if(!info) return start;
		bciID = (*env)->GetFieldID(env, info, "bci", "I");
		memberID = (*env)->GetFieldID(env, info, "memberName", "Ljava/lang/Object;");
	}
	for(; walk->next && end < start + count && end < LENGTH(to); walk->next = walk->next->caller) {
		struct MethodFrame *f = walk->next;

		if(!IsFrame(f, mode & WALK_HIDDEN)) continue;
		if(mode & WALK_CLASSES) ((HEAPHANDLE *)ELEMENTS(to))[end] = f->runningMethod->clazz;
		else {
			jobject info = ((jobject *)ELEMENTS(to))[end];
			if(!info || !Java17SetMember(env, (jobject)FIELD(info, memberID), f->runningMethod)) return end;
			// (pc is behind the byte code that runs)
			FIELD(info, bciID) = f->pc > 0 ? f->pc - 1 : f->pc;
		}
		end++;
	}
	return end;
}

/* callStackWalk(long mode, int skip, int count, int start, Object[]) */
static NATIVE(CallStackWalk) {
	jclass walker = (*env)->FindClass(env, "java/lang/StackStreamFactory$AbstractStackWalker");
	jmethodID doStackWalk = walker ? (*env)->GetMethodID(env, walker, "doStackWalk", "(JIIII)Ljava/lang/Object;") : NULL;
	struct Walk walk;
	jobject result;
	int skip = ARG(3), end;

	if(!doStackWalk) return;
	walk.env = env;
	for(walk.next = frame; walk.next; walk.next = walk.next->caller) {
		struct ClassInfo *cl;
		if(!IsFrame(walk.next, 1)) continue;
		cl = CLASS(walk.next->runningMethod->clazz);
		if(strcmp((char *)cl->className, "java/lang/StackWalker") && strncmp((char *)cl->className, "java/lang/StackStreamFactory$", 29)) break;
	}
	for(; skip > 0 && walk.next; skip--) walk.next = walk.next->caller;
	end = PutFrames(env, &walk, ARG(2), ARG(4), ARG(5), (jobjectArray)ARG(6));
	if((*env)->ExceptionOccurred(env)) return;
	result = (*env)->CallObjectMethod(env, OBJ(0), doStackWalk, (jlong)(unsigned long)&walk, (jint)ARG(3), (jint)ARG(4), (jint)ARG(5), (jint)end);
	if(!(*env)->ExceptionOccurred(env)) RESULT(result);
}

/* fetchStackFrames(long mode, long anchor, int count, int start, Object[]) */
static NATIVE(FetchStackFrames) {
	struct Walk *walk = (struct Walk *)ARG(4);
	int end;

	if(!walk || walk->env != env) {
		RaiseException(env, "java/lang/InternalError", "doStackWalk: corrupted buffers");
		return;
	}
	end = PutFrames(env, walk, ARG(2), ARG(5), ARG(6), (jobjectArray)ARG(7));
	if(!(*env)->ExceptionOccurred(env)) RESULT(end);
}

/* SecurityManager.getClassContext() */
static NATIVE(GetClassContext) {
	struct MethodFrame *f;
	jobjectArray result;
	int n = 0;

	for(f = frame->caller; f; f = f->caller) if(IsFrame(f, 1)) n++;
	result = (*env)->NewObjectArray(env, n, (*env)->FindClass(env, "java/lang/Class"), NULL);
	if(!result) return;
	n = 0;
	for(f = frame->caller; f && n < LENGTH(result); f = f->caller) if(IsFrame(f, 1)) ((HEAPHANDLE *)ELEMENTS(result))[n++] = f->runningMethod->clazz;
	RESULT(result);
}

/* VM.latestUserDefinedLoader0(): the class loader of the program that called
   (ObjectInputStream finds its classes with it) */
static NATIVE(LatestLoader) {
	struct MethodFrame *f;

	for(f = frame->caller; f; f = f->caller) {
		HEAPHANDLE loader = IsFrame(f, 0) ? CLASS(f->runningMethod->clazz)->loader : NULL;
		if(!loader) continue;
		if(!strcmp((char *)CLASS((*env)->GetObjectClass(env, (jobject)loader))->className, "jdk/internal/loader/ClassLoaders$PlatformClassLoader")) continue;
		RESULT(loader);
		return;
	}
	RESULT(NULL);
}

/* java.lang.reflect.Array */

static const char noArray[] = "Argument is not an array", mismatch[] = "argument type mismatch";

/* The type of the elements of args[0], if the element args[1] exists */
static char ElementType(JNIEnv *env, struct MethodFrame *frame) {
	const char *name;

	if(!ARG(0)) {
		RaiseException(env, "java/lang/NullPointerException", NULL);
		return 0;
	}
	name = (const char *)CLASS((*env)->GetObjectClass(env, OBJ(0)))->className;
	if(name[0] != '[') {
		RaiseException(env, "java/lang/IllegalArgumentException", (char *)noArray);
		return 0;
	}
	if(ARG(1) >= (unsigned long)LENGTH(ARG(0))) {
		RaiseException(env, "java/lang/ArrayIndexOutOfBoundsException", NULL);
		return 0;
	}
	return name[1] == '[' ? 'L' : name[1];
}

static void GetElement(struct MethodFrame *frame, char type, jvalue *value) {
	void *elements = ELEMENTS(ARG(0));
	int i = ARG(1);

	switch(type) {
		case 'Z': value->z = ((jboolean *)elements)[i]; break;
		case 'B': value->b = ((jbyte *)elements)[i]; break;
		case 'C': value->c = ((jchar *)elements)[i]; break;
		case 'S': value->s = ((jshort *)elements)[i]; break;
		case 'J': case 'D': value->j = ((jlong *)elements)[i]; break;
		default: value->i = ((jint *)elements)[i];
	}
}

static void SetElement(struct MethodFrame *frame, char type, jvalue *value) {
	void *elements = ELEMENTS(ARG(0));
	int i = ARG(1);

	switch(type) {
		case 'Z': ((jboolean *)elements)[i] = value->z; break;
		case 'B': ((jbyte *)elements)[i] = value->b; break;
		case 'C': ((jchar *)elements)[i] = value->c; break;
		case 'S': ((jshort *)elements)[i] = value->s; break;
		case 'J': case 'D': ((jlong *)elements)[i] = value->j; break;
		default: ((jint *)elements)[i] = value->i;
	}
}

static NATIVE(ArrayGet) {
	char type = ElementType(env, frame);
	jvalue value;

	if(!type) return;
	GetElement(frame, type, &value);
	if(type != 'L') value.l = BoxPrimitive(env, type, &value);
	if(!(*env)->ExceptionOccurred(env)) RESULT(value.l);
}

/* getInt() and so on; the method says which */
static NATIVE(ArrayGetPrimitive) {
	char type = ElementType(env, frame), wanted = strchr(frame->runningMethod->type, ')')[1];
	jvalue value;

	if(!type) return;
	GetElement(frame, type, &value);
	if(type == 'L' || !WidenPrimitive(&value, type, wanted)) {
		RaiseException(env, "java/lang/IllegalArgumentException", type == 'L' ? (char *)"Argument is not an array of primitive type" : (char *)mismatch);
		return;
	}
	switch(wanted) {
		case 'Z': RESULT(value.z); break;
		case 'B': RESULT((long)value.b); break;
		case 'C': RESULT(value.c); break;
		case 'S': RESULT((long)value.s); break;
		case 'J': case 'D': RESULTLONG(value.j); break;
		default: RESULT(value.i);
	}
}

static NATIVE(ArraySet) {
	char type = ElementType(env, frame), isObject = type == 'L';
	jvalue value;
	char *name;
	jclass element;

	if(!type) return;
	if(type == 'L') {
		struct ClassInfo *cl = CLASS((*env)->GetObjectClass(env, OBJ(0)));
		name = strdup((char *)cl->className + 1);
		if(!name) return;
		if(name[0] == 'L') name[strlen(name) - 1] = 0;
		element = JaFindClass(env, cl->loader, name[0] == 'L' ? name + 1 : name);
		free(name);
		if(!element) return;
		value.l = OBJ(2);
		if(value.l && !(*env)->IsInstanceOf(env, value.l, element)) type = 0;
	}
	else {
		if(UnboxPrimitive(env, OBJ(2), &value, type) != JNI_OK) type = 0;
		if((*env)->ExceptionOccurred(env)) return;
	}
	if(type) SetElement(frame, type, &value);
	else RaiseException(env, "java/lang/IllegalArgumentException", !ARG(2) ? NULL : isObject ? (char *)"array element type mismatch" : (char *)mismatch);
}

static NATIVE(ArraySetPrimitive) {
	char type = ElementType(env, frame), given = strchr(frame->runningMethod->type, ')')[-1];
	jvalue value;

	if(!type) return;
	switch(given) {
		case 'Z': value.z = ARG(2); break;
		case 'B': value.b = ARG(2); break;
		case 'C': value.c = ARG(2); break;
		case 'S': value.s = ARG(2); break;
		case 'J': case 'D': value.j = ARGLONG(2); break;
		default: value.i = ARG(2);
	}
	if(type == 'L') RaiseException(env, "java/lang/IllegalArgumentException", "Argument is not an array of primitive type");
	else if(!WidenPrimitive(&value, given, type)) RaiseException(env, "java/lang/IllegalArgumentException", (char *)mismatch);
	else SetElement(frame, type, &value);
}

/* ProcessHandle: there is only this program, its number is its task */

static NATIVE(CurrentPid) { RESULTLONG((unsigned long)FindTask(NULL) >> 2); }
static NATIVE(MinusOne) { RESULT(-1); }
static NATIVE(MinusOneLong) { RESULTLONG(-1); }

#define ARRAY(name, type, function) { "java/lang/reflect/Array", name, type, function, SPECIAL }
#define PROCESS(name, type, function) { "java/lang/ProcessHandleImpl", name, type, function, SPECIAL }

static struct JNINativeMethod methods[] = {
	{ "java/lang/StackStreamFactory", "checkStackWalkModes", "()Z", J17_One, SPECIAL },
	{ "java/lang/StackStreamFactory$AbstractStackWalker", "callStackWalk", "(JIII[Ljava/lang/Object;)Ljava/lang/Object;", CallStackWalk, SPECIAL },
	{ "java/lang/StackStreamFactory$AbstractStackWalker", "fetchStackFrames", "(JJII[Ljava/lang/Object;)I", FetchStackFrames, SPECIAL },
	{ "java/lang/SecurityManager", "getClassContext", "()[Ljava/lang/Class;", GetClassContext, SPECIAL },
	{ "jdk/internal/misc/VM", "latestUserDefinedLoader0", "()Ljava/lang/ClassLoader;", LatestLoader, SPECIAL },
	ARRAY("get", "(Ljava/lang/Object;I)Ljava/lang/Object;", ArrayGet),
	ARRAY("getBoolean", "(Ljava/lang/Object;I)Z", ArrayGetPrimitive),
	ARRAY("getByte", "(Ljava/lang/Object;I)B", ArrayGetPrimitive),
	ARRAY("getChar", "(Ljava/lang/Object;I)C", ArrayGetPrimitive),
	ARRAY("getShort", "(Ljava/lang/Object;I)S", ArrayGetPrimitive),
	ARRAY("getInt", "(Ljava/lang/Object;I)I", ArrayGetPrimitive),
	ARRAY("getLong", "(Ljava/lang/Object;I)J", ArrayGetPrimitive),
	ARRAY("getFloat", "(Ljava/lang/Object;I)F", ArrayGetPrimitive),
	ARRAY("getDouble", "(Ljava/lang/Object;I)D", ArrayGetPrimitive),
	ARRAY("set", "(Ljava/lang/Object;ILjava/lang/Object;)V", ArraySet),
	ARRAY("setBoolean", "(Ljava/lang/Object;IZ)V", ArraySetPrimitive),
	ARRAY("setByte", "(Ljava/lang/Object;IB)V", ArraySetPrimitive),
	ARRAY("setChar", "(Ljava/lang/Object;IC)V", ArraySetPrimitive),
	ARRAY("setShort", "(Ljava/lang/Object;IS)V", ArraySetPrimitive),
	ARRAY("setInt", "(Ljava/lang/Object;II)V", ArraySetPrimitive),
	ARRAY("setLong", "(Ljava/lang/Object;IJ)V", ArraySetPrimitive),
	ARRAY("setFloat", "(Ljava/lang/Object;IF)V", ArraySetPrimitive),
	ARRAY("setDouble", "(Ljava/lang/Object;ID)V", ArraySetPrimitive),
	PROCESS("initNative", "()V", J17_Nothing),
	PROCESS("getCurrentPid0", "()J", CurrentPid),
	PROCESS("isAlive0", "(J)J", J17_ZeroLong),
	PROCESS("parent0", "(JJ)J", MinusOneLong),
	PROCESS("getProcessPids0", "(J[J[J[J)I", J17_Zero),
	PROCESS("destroy0", "(JJZ)Z", J17_Zero),
	PROCESS("waitForProcessExit0", "(JZ)I", MinusOne),
	{ "java/lang/ProcessHandleImpl$Info", "initIDs", "()V", J17_Nothing, SPECIAL },
	{ "java/lang/ProcessHandleImpl$Info", "info0", "(J)V", J17_Nothing, SPECIAL },
};

struct JNINativeLibrary java17Walk = { "java17Walk", 1, COUNT(methods), methods };
