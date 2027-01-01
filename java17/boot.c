/*
 * File:    java17/boot.c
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
 * The start of the class library of OpenJDK 17, and the end of the VM
 */

#include "java17.h"
#include "monitor.h"
#include "lines.h"
#include <stdio.h>

char *java17Properties[JAVA17_PROPERTIES];
int java17PropertyCount = 0;
const char *java17BootPath = NULL;

/* Something is wrong before System.out works: says what, and where */
static int Failed(JNIEnv *env, const char *when) {
	jthrowable exc = (*env)->ExceptionOccurred(env);
	jclass throwable;
	jstring message, where;
	jobject cause, frames;
	const char *text;

	if(!exc) return 0;
	(*env)->ExceptionClear(env);
	Printf("JAmiga: %s failed\n", when);
	throwable = (*env)->FindClass(env, "java/lang/Throwable");
	while(exc && throwable) {
		message = (jstring)FIELD(exc, (*env)->GetFieldID(env, throwable, "detailMessage", "Ljava/lang/String;"));
		text = message ? (*env)->GetStringUTFChars(env, message, NULL) : NULL;
		Printf("%s: %s\n", CLASS((*env)->GetObjectClass(env, exc))->className, text ? text : "");
		frames = (jobject)FIELD(exc, (*env)->GetFieldID(env, throwable, "backtrace", "Ljava/lang/Object;"));
		where = frames ? DescribeFrames(env, (jintArray)frames) : NULL;
		text = where ? (*env)->GetStringUTFChars(env, where, NULL) : NULL;
		if(text) Printf("%s", text);
		(*env)->ExceptionClear(env);
		cause = (jobject)FIELD(exc, (*env)->GetFieldID(env, throwable, "cause", "Ljava/lang/Throwable;"));
		exc = cause == exc ? NULL : cause;
		if(exc) Printf("Caused by: ");
	}
	return 1;
}

/*
 * --add-opens x and the like, for main.c: java.lang.Module gets them as
 * properties with a number. Returns how many arguments it was, 0: another option
 */
int Java17ModuleOption(const char *option, const char *next) {
	static const struct { const char *option, *property; } all[] = {
		{ "--add-opens", "addopens" }, { "--add-exports", "addexports" }, { "--add-reads", "addreads" }, { "--add-modules", "addmods" }
	};
	static int numbers[COUNT(all)];
	const char *value;
	char *text;
	int i, length;

	for(i = 0; i < COUNT(all); i++) {
		length = strlen(all[i].option);
		if(strncmp(option, all[i].option, length) || (option[length] && option[length] != '=')) continue;
		value = option[length] ? option + length + 1 : next;
		text = value ? malloc(strlen(value) + 40) : NULL;
		if(text && java17PropertyCount < JAVA17_PROPERTIES) {
			sprintf(text, "jdk.module.%s.%d=%s", all[i].property, numbers[i]++, value);
			java17Properties[java17PropertyCount++] = text;
		}
		return option[length] || !next ? 1 : 2;
	}
	return 0;
}

/* Finds and initializes a class */
static jclass Start(JNIEnv *env, const char *name) {
	jclass clazz = (*env)->FindClass(env, name);

	if(!clazz) {
		if(!Failed(env, name)) Printf("JAmiga: there is no class %s\n", name);
		return NULL;
	}
	if(!(CLASS(clazz)->status & CLASS_STATUS_INITIALIZED)) InitializeClass(env, (HEAPHANDLE)clazz);
	return Failed(env, name) ? NULL : clazz;
}

/* What Unsafe wants to know about the machine; the VM has to fill it in */
static int SetUnsafeConstants(JNIEnv *env) {
	jclass clazz = Start(env, "jdk/internal/misc/UnsafeConstants");

	if(!clazz) return 0;
	(*env)->SetStaticIntField(env, clazz, (*env)->GetStaticFieldID(env, clazz, "ADDRESS_SIZE0", "I"), 4);
	(*env)->SetStaticIntField(env, clazz, (*env)->GetStaticFieldID(env, clazz, "PAGE_SIZE", "I"), 4096);
	(*env)->SetStaticBooleanField(env, clazz, (*env)->GetStaticFieldID(env, clazz, "BIG_ENDIAN", "Z"), JNI_TRUE);
	(*env)->SetStaticBooleanField(env, clazz, (*env)->GetStaticFieldID(env, clazz, "UNALIGNED_ACCESS", "Z"), JNI_FALSE);
	(*env)->SetStaticIntField(env, clazz, (*env)->GetStaticFieldID(env, clazz, "DATA_CACHE_LINE_FLUSH_SIZE", "I"), 0);
	return 1;
}

int Java17Boot(JavaVM *vm, JNIEnv *env, struct VMThread *thrd) {
	jclass system, group, thread;
	jobject systemGroup, mainGroup, mainThread;
	jmethodID init;

	// (Class first: loading Object needs it, and would find itself twice)
	if(!(*env)->FindClass(env, "java/lang/Class") || !(*env)->FindClass(env, "java/lang/Object")) {
		Printf("JAmiga: lib/modules beside java not found, or too little memory (the class library of OpenJDK 17)\n");
		return 0;
	}
	InitializePrimitives(vm, env);
	Java17FastInit();
	Java17ClassesReady(env);
	if(!Java17FindReferences(env)) return 0;
	if(!SetUnsafeConstants(env) || !Start(env, "java/lang/String")) return 0;
	system = Start(env, "java/lang/System");
	if(!system || !Start(env, "java/lang/Class")) return 0;

	// The thread that runs already gets its object afterwards
	group = Start(env, "java/lang/ThreadGroup");
	thread = group ? (*env)->FindClass(env, "java/lang/Thread") : NULL;
	if(!thread) return 0;
	systemGroup = (*env)->NewObject(env, group, (*env)->GetMethodID(env, group, "<init>", "()V"));
	if(Failed(env, "the first thread group")) return 0;
	mainGroup = (*env)->NewObject(env, group, (*env)->GetMethodID(env, group, "<init>", "(Ljava/lang/ThreadGroup;Ljava/lang/String;)V"),
		systemGroup, (*env)->NewStringUTF(env, "main"));
	if(Failed(env, "the thread group")) return 0;
	mainThread = (*env)->AllocObject(env, thread);
	if(!mainThread || Failed(env, "the main thread")) return 0;
	thrd->javaThread = (HEAPHANDLE)mainThread;
	FIELD(mainThread, (*env)->GetFieldID(env, thread, "priority", "I")) = 5;
	FIELD(mainThread, (*env)->GetFieldID(env, thread, "group", "Ljava/lang/ThreadGroup;")) = (unsigned long)mainGroup;
	FIELD(mainThread, (*env)->GetFieldID(env, thread, "eetop", "J") + 4) = (unsigned long)thrd;
	init = (*env)->GetMethodID(env, thread, "<init>", "(Ljava/lang/ThreadGroup;Ljava/lang/String;)V");
	(*env)->CallVoidMethod(env, mainThread, init, mainGroup, (*env)->NewStringUTF(env, "main"));
	if(Failed(env, "the main thread")) return 0;
	FIELD(mainThread, (*env)->GetFieldID(env, thread, "threadStatus", "I")) = JAVA17_RUNNABLE;

	if(!Start(env, "java/lang/Module") || !Start(env, "java/lang/reflect/Method")) return 0;
	(*env)->CallStaticVoidMethod(env, system, (*env)->GetStaticMethodID(env, system, "initPhase1", "()V"));
	if(Failed(env, "System.initPhase1()")) return 0;
	// (prints errors, prints stack traces of them)
	if((*env)->CallStaticIntMethod(env, system, (*env)->GetStaticMethodID(env, system, "initPhase2", "(ZZ)I"), JNI_TRUE, JNI_TRUE)) {
		Printf("JAmiga: System.initPhase2() failed\n");
		return 0;
	}
	if(Failed(env, "System.initPhase2()")) return 0;
	(*env)->CallStaticVoidMethod(env, system, (*env)->GetStaticMethodID(env, system, "initPhase3", "()V"));
	return !Failed(env, "System.initPhase3()");
}

/* The class of the program comes from the class loader for applications */
jclass Java17MainClass(JNIEnv *env, const char *name) {
	jclass loaderClass = (*env)->FindClass(env, "java/lang/ClassLoader");
	jobject loader = (*env)->CallStaticObjectMethod(env, loaderClass,
		(*env)->GetStaticMethodID(env, loaderClass, "getSystemClassLoader", "()Ljava/lang/ClassLoader;"));
	jclass clazz;

	if(Failed(env, "ClassLoader.getSystemClassLoader()")) return NULL;
	clazz = JaFindClass(env, (HEAPHANDLE)loader, name);
	return Failed(env, "loading the class") ? NULL : clazz;
}

/* A thread has done its work: for join(), isAlive() and its group */
void Java17EndThread(JNIEnv *env, jobject thread) {
	jclass clazz = (*env)->FindClass(env, "java/lang/Thread");
	jthrowable exc = (*env)->ExceptionOccurred(env);

	if(exc) {
		(*env)->ExceptionClear(env);
		(*env)->CallVoidMethod(env, thread, (*env)->GetMethodID(env, clazz, "dispatchUncaughtException", "(Ljava/lang/Throwable;)V"), exc);
		(*env)->ExceptionClear(env);
	}
	(*env)->CallVoidMethod(env, thread, (*env)->GetMethodID(env, clazz, "exit", "()V"));
	(*env)->ExceptionClear(env);
	(*env)->MonitorEnter(env, thread);
	FIELD(thread, (*env)->GetFieldID(env, clazz, "threadStatus", "I")) = JAVA17_TERMINATED;
	FIELD(thread, (*env)->GetFieldID(env, clazz, "eetop", "J") + 4) = 0;
	ObjectNotify(env, (HEAPHANDLE)thread, 1);
	(*env)->MonitorExit(env, thread);
}

/* The program is at its end: shutdown hooks */
void Java17Shutdown(JNIEnv *env) {
	jclass clazz = (*env)->FindClass(env, "java/lang/Shutdown");
	jmethodID method = clazz ? (*env)->GetStaticMethodID(env, clazz, "shutdown", "()V") : 0;

	if(method) (*env)->CallStaticVoidMethod(env, clazz, method);
	(*env)->ExceptionClear(env);
	Java17WriteMaps();
}
