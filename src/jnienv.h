/*
 * File:    srclib/jnienv.h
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
 * This file defines the methods that are required by the JNIEnv
 * structure
 */

#ifndef JAMIGA_JNIENV_H
#define JAMIGA_JNIENV_H

#include "config.h"
#include "jni.h"
#include "locking.h"
#include "gc.h"

// references to the primitive placeholders
extern jclass primitiveVoid;
extern jclass primitiveBoolean;
extern jclass primitiveByte;
extern jclass primitiveChar;
extern jclass primitiveShort;
extern jclass primitiveInt;
extern jclass primitiveLong;
extern jclass primitiveFloat;
extern jclass primitiveDouble;

// Structure(s) that store information on the vm
struct LibraryContainer;

struct VMInfo {
	int classPathCount;
	char **classPaths;
	char *userClassPath;	// as given by the user, for java.class.path
	// Index of each classpath entry that is a ZIP/JAR file (see zipfile.h),
	// read on first use; zipState: 0 = not read yet, 1 = ok, -1 = failed
	struct ZipIndex **zips;
	signed char *zipState;

	struct LibraryContainer *libs;
};

// Structure(s) that handle thread-related stuff
struct MethodFrame;

#define VMTHREAD_FRAME_CACHE 8

// Bytes of a thread's frame area. Deeper calls take their frames from the heap.
#ifdef JA_NATIVE_PPC
#define VMTHREAD_FRAME_AREA 131072
// Room behind frameLimit: short methods in native code use it without asking
// (JIT_LEAF_ROOM in ppc/jitemit.h)
#define VMTHREAD_FRAME_ROOM 512
#else
#define VMTHREAD_FRAME_AREA 16384
#define VMTHREAD_FRAME_ROOM 0
#endif
#define VMTHREAD_MAX_FRAMES 4000

// This much of the C stack stays free when Java code calls C or a nested
// interpreter
#ifdef JA_NATIVE_PPC
#define VMTHREAD_STACK_RESERVE 65536	// (PowerPC code needs more of it)
#else
#define VMTHREAD_STACK_RESERVE 16384
#endif

// With less than this left, RunMethod() throws a StackOverflowError. The rest
// is for making the exception and for C functions that call no Java code.
#ifdef JA_NATIVE_PPC
#define VMTHREAD_STACK_MINIMUM 49152
#else
#define VMTHREAD_STACK_MINIMUM 10240
#endif

struct VMThread {
	HEAPHANDLE javaThread;	// A pointer to the JAVA Thread

        // Pointer to the corresponding environment
        void *env;

        // Pointer to the underlying system task
        struct Task *systemTask;
	
	// Stores an eventual exception:
	HEAPHANDLE exception;

	// Stores the first frame (a linked list)
	struct MethodFrame *currentFrame;

	// Frame area: method frames live one behind the other in one block
	// per thread (see CreateNewFrame). frameFloor is where the next frame
	// goes while there is no current frame (thread start, <clinit>).
	// The JIT's native code uses currentFrame and frameLimit (jitemit.h).
	char *frameLimit;
	char *frameFloor;
	char *frameArea;
	HEAPHANDLE frameAreaHandle;

	// RunMethod() raises a StackOverflowError below this, see SetThreadStack()
	void *internalStackBottom;

        // The JIT's code calls C functions only while the stack pointer is
        // above this, see SetThreadStack()
        char *nativeStackLimit;

        // What this thread writes into the lock word of an object to lock it
        // (monitor.h); 0: has no number, all its locks are semaphores
        unsigned long lockWord;

        // A check value, if this thread has been interrupted
        int interrupted;

        // What other threads ask of it (suspend(), stop(), see threads.h),
        // and what stop() throws
        unsigned long volatile requests;
        HEAPHANDLE stopWith;
        int finalizing;        // runs finalize() methods: requests have to wait

        struct VMThread *next;  // To allow a chained list of threads

        HEAPHANDLE currentLock;

        // Released heap frames kept for reuse (calls too deep for the
        // frame area, see CreateNewFrame)
        struct MethodFrame *frameCache[VMTHREAD_FRAME_CACHE];
        int frameCacheCount;

        // Heap frames in use; more than VMTHREAD_MAX_FRAMES of them are a
        // StackOverflowError (endless recursion used to fill all memory)
        int heapFrames;

        // Calls the JIT code made through nested interpreters (jit68k.c)
        int jitDepth;

        // jmp_buf in startThread(): System.exit() in a thread other than
        // main ends the thread there and lets main end the VM
        void *exitJump;
#ifdef JAMIGA_JDK17

        // LockSupport.park() and unpark(), see java17/thread.c
        int volatile parkPermit;
        int volatile parked;

        // The timer of its waits stays open (not that of main)
        struct MsgPort *timerPort;
        struct IORequest *timer;
        int timerUsed;
#endif
};

// Allocates the frame area of a new thread (runtime.c)
void InitFrameArea(JavaVM *vm, struct VMThread *thrd);
void SetThreadStack(struct VMThread *thrd);

// Where the stack of a task begins and ends. A task of MorphOS has two: one
// for 68k code, which is in struct Task, and one for PowerPC code (ppc/native.c)
#if defined(__MORPHOS__)
char *JaStackLower(struct Task *task);
char *JaStackUpper(struct Task *task);
#else
#define JaStackLower(task) ((char *)(task)->tc_SPLower)
#define JaStackUpper(task) ((char *)(task)->tc_SPUpper)
#endif

/*
 * System.exit() from another thread than main (e.g. windowClosing in the
 * AWT event thread): main ends the VM, see JaExitRequested()
 */
extern struct Task *jamigaMainTask;
extern JNIEnv *jamigaMainEnv;
extern volatile int jamigaExitRequested;
extern volatile int jamigaExitCode;
void JaExitVM(JNIEnv *env, int code);
void JaCheckExitRequest(void);
void JaEndThread(JNIEnv *env);
extern volatile int jamigaEnding;	/* the VM has begun to end its threads */
struct MethodFrame;
int JaEndsHere(JNIEnv *env, struct MethodFrame *frame);
extern volatile int jamigaStopping;	/* 1: every thread but main must end */

// structures required by the JNI Environment

// The fields of an object follow its class: the position of a field (struct
// FieldInfo, also its jfieldID) is its offset in the object, 4 or more. The
// lock is in the handle (monitor.h), and so is the size.
struct ObjectInfo {
	HEAPHANDLE clazz;	    // the underlying class of this object
};

#define ARRAY_TYPE_REF		0x0001
#define ARRAY_TYPE_NATIVE	0x1000
#define ARRAY_TYPE_BOOLEAN 0x1002
#define ARRAY_TYPE_BYTE		0x1004
#define ARRAY_TYPE_CHAR		0x1006
#define ARRAY_TYPE_SHORT	0x1008
#define ARRAY_TYPE_INT		0x100A
#define ARRAY_TYPE_LONG		0x100C
#define ARRAY_TYPE_FLOAT	0x100E
#define ARRAY_TYPE_DOUBLE	0x1010

struct ArrayObjectInfo {
	struct ObjectInfo object;
	int arrayLength;
	// the elements follow here, the JIT relies on it
};

// What all arrays of a class have in common is in struct ClassInfo:
// ARRAY_TYPE_..., and the class of the elements (NULL if not known)
#define ARRAY_FLAGS(arr)	((*(struct ClassInfo **)(arr)->object.clazz)->arrayFlags)
#define ARRAY_ELEMENTS(arr)	((*(struct ClassInfo **)(arr)->object.clazz)->elementClass)

// Type codes of the newarray byte code
#define T_BOOLEAN	4
#define T_CHAR		5
#define T_FLOAT		6
#define T_DOUBLE	7
#define T_BYTE		8
#define T_SHORT		9
#define T_INT		10
#define T_LONG		11

struct PrimitiveArray {
	const char *name;
	HEAPHANDLE clazz;	// NULL until the first array
	int flags;		// ARRAY_TYPE_...
	int shift;		// log2 of the size of an element
};
extern struct PrimitiveArray primitiveArrays[];

HEAPHANDLE NewArrayObject(JavaVM *vm, HEAPHANDLE clazz, jsize length, int shift, int fast);

// Initialization functions
void InitializeNativeInterface(JavaVM *vm, struct JNINativeInterface *env);
void InitializeVMArgs(JavaVM *vm, struct JDK1_1InitArgs *vmArgs);
void CloseClassPathZips(JavaVM *vm);
#ifdef JAMIGA_JDK17
extern const char *java17BootPath;	// -Xbootclasspath:, or NULL
#endif
int InitializePrimitives(JavaVM *vm, JNIEnv *env);

jclass GeneratePrimitiveClass(JNIEnv *env, char *name, jclass clazz, jclass superClass);

// Version Information
jint J_GetVersion(JNIEnv *env);

// Class Operations
jclass J_DefineClass(JNIEnv *env, const char *name, jobject loader, const jbyte *buf, jsize bufLen);
jclass J_FindClass(JNIEnv *env, const char *name);
jbyteArray JaReadResource(JNIEnv *env, const char *name);
jclass JaFindClass(JNIEnv *env, HEAPHANDLE loader, const char *name);
jclass JaFindType(JNIEnv *env, HEAPHANDLE loader, const char *descriptor);
jclass JaRequireType(JNIEnv *env, HEAPHANDLE loader, const char *descriptor);
void JaRaiseNoClass(JNIEnv *env, const char *name, unsigned long refused);
jclass J_GetSuperclass(JNIEnv *env, jclass clazz);
jboolean J_IsAssignableFrom(JNIEnv *env, jclass clazz1, jclass clazz2);

// Exception Operations
jint J_Throw(JNIEnv *env, jthrowable obj);
jint J_ThrowNew(JNIEnv *env, jclass clazz, const char *message);
jthrowable J_ExceptionOccurred(JNIEnv *env);
void J_ExceptionDescribe(JNIEnv *env);
void J_ExceptionClear(JNIEnv *env);
void J_FatalError(JNIEnv *env, const char *msg);

// Global and Local References
jobject J_NewGlobalRef(JNIEnv *env, jobject obj);
void J_DeleteGlobalRef(JNIEnv *env, jobject globalRef);
void J_DeleteLocalRef(JNIEnv *env, jobject localRef);

// Object Operations
jobject J_AllocObject(JNIEnv *env, jclass clazz);
jobject J_NewObject(JNIEnv *env, jclass clazz, jmethodID, ...);
jobject J_NewObjectA(JNIEnv *env, jclass clazz, jmethodID, jvalue *args);
jobject J_NewObjectV(JNIEnv *env, jclass clazz, jmethodID, va_list args);

jclass J_GetObjectClass(JNIEnv *env, jobject obj);
jboolean J_IsInstanceOf(JNIEnv *env, jobject obj, jclass clazz);
jboolean J_IsSameObject(JNIEnv *env, jobject ref1, jobject ref2);

// Accessing Fields of Objects
jfieldID J_GetFieldID(JNIEnv *env, jclass clazz, const char *name, const char *sig);
jobject J_GetObjectField(JNIEnv *env, jobject obj, jfieldID fieldID);
jboolean J_GetBooleanField(JNIEnv *env, jobject obj, jfieldID fieldID);
jbyte J_GetByteField(JNIEnv *env, jobject obj, jfieldID fieldID);
jchar J_GetCharField(JNIEnv *env, jobject obj, jfieldID fieldID);
jshort J_GetShortField(JNIEnv *env, jobject obj, jfieldID fieldID);
jint J_GetIntField(JNIEnv *env, jobject obj, jfieldID fieldID);
jlong J_GetLongField(JNIEnv *env, jobject obj, jfieldID fieldID);
jfloat J_GetFloatField(JNIEnv *env, jobject obj, jfieldID fieldID);
jdouble J_GetDoubleField(JNIEnv *env, jobject obj, jfieldID fieldID);
void J_SetObjectField(JNIEnv *env, jobject obj, jfieldID fieldID, jobject value);
void J_SetBooleanField(JNIEnv *env, jobject obj, jfieldID fieldID, jboolean value);
void J_SetByteField(JNIEnv *env, jobject obj, jfieldID fieldID, jbyte value);
void J_SetCharField(JNIEnv *env, jobject obj, jfieldID fieldID, jchar value);
void J_SetShortField(JNIEnv *env, jobject obj, jfieldID fieldID, jshort value);
void J_SetIntField(JNIEnv *env, jobject obj, jfieldID fieldID, jint value);
void J_SetLongField(JNIEnv *env, jobject obj, jfieldID fieldID, jlong value);
void J_SetFloatField(JNIEnv *env, jobject obj, jfieldID fieldID, jfloat value);
void J_SetDoubleField(JNIEnv *env, jobject obj, jfieldID fieldID, jdouble value);

// Calling Instance Methods
jmethodID J_GetMethodID(JNIEnv *env, jclass clazz, const char *name, const char *sig);

void J_CallVoidMethod(JNIEnv *env, jobject obj, jmethodID methodID, ...);
void J_CallVoidMethodA(JNIEnv *env, jobject obj, jmethodID methodID, jvalue *args);
void J_CallVoidMethodV(JNIEnv *env, jobject obj, jmethodID methodID, va_list args);

jobject J_CallObjectMethod(JNIEnv *env, jobject obj, jmethodID methodID, ...);
jobject J_CallObjectMethodA(JNIEnv *env, jobject obj, jmethodID methodID, jvalue *args);
jobject J_CallObjectMethodV(JNIEnv *env, jobject obj, jmethodID methodID, va_list args);

jboolean	J_CallBooleanMethod(JNIEnv *env, jobject obj, jmethodID methodID, ...);
jboolean	J_CallBooleanMethodA(JNIEnv *env, jobject obj, jmethodID methodID, jvalue *args);
jboolean	J_CallBooleanMethodV(JNIEnv *env, jobject obj, jmethodID methodID, va_list args);

jbyte J_CallByteMethod(JNIEnv *env, jobject obj, jmethodID methodID, ...);
jbyte J_CallByteMethodA(JNIEnv *env, jobject obj, jmethodID methodID, jvalue *args);
jbyte J_CallByteMethodV(JNIEnv *env, jobject obj, jmethodID methodID, va_list args);

jchar	J_CallCharMethod(JNIEnv *env, jobject obj, jmethodID methodID, ...);
jchar J_CallCharMethodA(JNIEnv *env, jobject obj, jmethodID methodID, jvalue *args);
jchar J_CallCharMethodV(JNIEnv *env, jobject obj, jmethodID methodID, va_list args);

jshort J_CallShortMethod(JNIEnv *env, jobject obj, jmethodID methodID, ...);
jshort J_CallShortMethodA(JNIEnv *env, jobject obj, jmethodID methodID, jvalue *args);
jshort J_CallShortMethodV(JNIEnv *env, jobject obj, jmethodID methodID, va_list args);

jint J_CallIntMethod(JNIEnv *env, jobject obj, jmethodID methodID, ...);
jint J_CallIntMethodA(JNIEnv *env, jobject obj, jmethodID methodID, jvalue *args);
jint J_CallIntMethodV(JNIEnv *env, jobject obj, jmethodID methodID, va_list args);

jlong	J_CallLongMethod(JNIEnv *env, jobject obj, jmethodID methodID, ...);
jlong J_CallLongMethodA(JNIEnv *env, jobject obj, jmethodID methodID, jvalue *args);
jlong J_CallLongMethodV(JNIEnv *env, jobject obj, jmethodID methodID, va_list args);

jfloat J_CallFloatMethod(JNIEnv *env, jobject obj, jmethodID methodID, ...);
jfloat J_CallFloatMethodA(JNIEnv *env, jobject obj, jmethodID methodID, jvalue *args);
jfloat J_CallFloatMethodV(JNIEnv *env, jobject obj, jmethodID methodID, va_list args);

jdouble J_CallDoubleMethod(JNIEnv *env, jobject obj, jmethodID methodID, ...);
jdouble J_CallDoubleMethodA(JNIEnv *env, jobject obj, jmethodID methodID, jvalue *args);
jdouble J_CallDoubleMethodV(JNIEnv *env, jobject obj, jmethodID methodID, va_list args);

void J_CallNonvirtualVoidMethod(JNIEnv *env, jobject obj, jclass clazz, jmethodID methodID, ...);
void J_CallNonvirtualVoidMethodA(JNIEnv *env, jobject obj, jclass clazz, jmethodID methodID, jvalue *args);
void J_CallNonvirtualVoidMethodV(JNIEnv *env, jobject obj, jclass clazz, jmethodID methodID, va_list args);

jobject J_CallNonvirtualObjectMethod(JNIEnv *env, jobject obj, jclass clazz, jmethodID methodID, ...);
jobject J_CallNonvirtualObjectMethodA(JNIEnv *env, jobject obj, jclass clazz, jmethodID methodID, jvalue *args);
jobject J_CallNonvirtualObjectMethodV(JNIEnv *env, jobject obj, jclass clazz, jmethodID methodID, va_list args);

jboolean	J_CallNonvirtualBooleanMethod(JNIEnv *env, jobject obj, jclass clazz, jmethodID methodID, ...);
jboolean	J_CallNonvirtualBooleanMethodA(JNIEnv *env, jobject obj, jclass clazz, jmethodID methodID, jvalue *args);
jboolean	J_CallNonvirtualBooleanMethodV(JNIEnv *env, jobject obj, jclass clazz, jmethodID methodID, va_list args);

jbyte J_CallNonvirtualByteMethod(JNIEnv *env, jobject obj, jclass clazz, jmethodID methodID, ...);
jbyte J_CallNonvirtualByteMethodA(JNIEnv *env, jobject obj, jclass clazz, jmethodID methodID, jvalue *args);
jbyte J_CallNonvirtualByteMethodV(JNIEnv *env, jobject obj, jclass clazz, jmethodID methodID, va_list args);

jchar	J_CallNonvirtualCharMethod(JNIEnv *env, jobject obj, jclass clazz, jmethodID methodID, ...);
jchar J_CallNonvirtualCharMethodA(JNIEnv *env, jobject obj, jclass clazz, jmethodID methodID, jvalue *args);
jchar J_CallNonvirtualCharMethodV(JNIEnv *env, jobject obj, jclass clazz, jmethodID methodID, va_list args);

jshort J_CallNonvirtualShortMethod(JNIEnv *env, jobject obj, jclass clazz, jmethodID methodID, ...);
jshort J_CallNonvirtualShortMethodA(JNIEnv *env, jobject obj, jclass clazz, jmethodID methodID, jvalue *args);
jshort J_CallNonvirtualShortMethodV(JNIEnv *env, jobject obj, jclass clazz, jmethodID methodID, va_list args);

jint J_CallNonvirtualIntMethod(JNIEnv *env, jobject obj, jclass clazz, jmethodID methodID, ...);
jint J_CallNonvirtualIntMethodA(JNIEnv *env, jobject obj, jclass clazz, jmethodID methodID, jvalue *args);
jint J_CallNonvirtualIntMethodV(JNIEnv *env, jobject obj, jclass clazz, jmethodID methodID, va_list args);

jlong	J_CallNonvirtualLongMethod(JNIEnv *env, jobject obj, jclass clazz, jmethodID methodID, ...);
jlong J_CallNonvirtualLongMethodA(JNIEnv *env, jobject obj, jclass clazz, jmethodID methodID, jvalue *args);
jlong J_CallNonvirtualLongMethodV(JNIEnv *env, jobject obj, jclass clazz, jmethodID methodID, va_list args);

jfloat J_CallNonvirtualFloatMethod(JNIEnv *env, jobject obj, jclass clazz, jmethodID methodID, ...);
jfloat J_CallNonvirtualFloatMethodA(JNIEnv *env, jobject obj, jclass clazz, jmethodID methodID, jvalue *args);
jfloat J_CallNonvirtualFloatMethodV(JNIEnv *env, jobject obj, jclass clazz, jmethodID methodID, va_list args);

jdouble J_CallNonvirtualDoubleMethod(JNIEnv *env, jobject obj, jclass clazz, jmethodID methodID, ...);
jdouble J_CallNonvirtualDoubleMethodA(JNIEnv *env, jobject obj, jclass clazz, jmethodID methodID, jvalue *args);
jdouble J_CallNonvirtualDoubleMethodV(JNIEnv *env, jobject obj, jclass clazz, jmethodID methodID, va_list args);

// Accessing Static Fields
jfieldID J_GetStaticFieldID(JNIEnv *env, jclass clazz, const char *name, const char *sig);

jobject J_GetStaticObjectField(JNIEnv *env, jclass clazz, jfieldID fieldID);
jboolean J_GetStaticBooleanField(JNIEnv *env, jclass clazz, jfieldID fieldID);
jbyte J_GetStaticByteField(JNIEnv *env, jclass clazz, jfieldID fieldID);
jchar J_GetStaticCharField(JNIEnv *env, jclass clazz, jfieldID fieldID);
jshort J_GetStaticShortField(JNIEnv *env, jclass clazz, jfieldID fieldID);
jint J_GetStaticIntField(JNIEnv *env, jclass clazz, jfieldID fieldID);
jlong J_GetStaticLongField(JNIEnv *env, jclass clazz, jfieldID fieldID);
jfloat J_GetStaticFloatField(JNIEnv *env, jclass clazz, jfieldID fieldID);
jdouble J_GetStaticDoubleField(JNIEnv *env, jclass clazz, jfieldID fieldID);
void J_SetStaticObjectField(JNIEnv *env, jclass clazz, jfieldID, jobject value);
void J_SetStaticBooleanField(JNIEnv *env, jclass clazz, jfieldID, jboolean value);
void J_SetStaticByteField(JNIEnv *env, jclass clazz, jfieldID, jbyte value);
void J_SetStaticCharField(JNIEnv *env, jclass clazz, jfieldID, jchar value);
void J_SetStaticShortField(JNIEnv *env, jclass clazz, jfieldID, jshort value);
void J_SetStaticIntField(JNIEnv *env, jclass clazz, jfieldID, jint value);
void J_SetStaticLongField(JNIEnv *env, jclass clazz, jfieldID, jlong value);
void J_SetStaticFloatField(JNIEnv *env, jclass clazz, jfieldID, jfloat value);
void J_SetStaticDoubleField(JNIEnv *env, jclass clazz, jfieldID, jdouble value);

// Calling Static Methods
jmethodID J_GetStaticMethodID(JNIEnv *env, jclass clazz, const char *name, const char *sig);

void J_CallStaticVoidMethod(JNIEnv *env, jclass clazz, jmethodID methodID, ...);
void J_CallStaticVoidMethodA(JNIEnv *env, jclass clazz, jmethodID methodID, jvalue *args);
void J_CallStaticVoidMethodV(JNIEnv *env, jclass clazz, jmethodID methodID, va_list args);

jobject J_CallStaticObjectMethod(JNIEnv *env, jclass clazz, jmethodID methodID, ...);
jobject J_CallStaticObjectMethodA(JNIEnv *env, jclass clazz, jmethodID methodID, jvalue *args);
jobject J_CallStaticObjectMethodV(JNIEnv *env, jclass clazz, jmethodID methodID, va_list args);

jboolean	J_CallStaticBooleanMethod(JNIEnv *env, jclass clazz, jmethodID methodID, ...);
jboolean	J_CallStaticBooleanMethodA(JNIEnv *env, jclass clazz, jmethodID methodID, jvalue *args);
jboolean	J_CallStaticBooleanMethodV(JNIEnv *env, jclass clazz, jmethodID methodID, va_list args);

jbyte	J_CallStaticByteMethod(JNIEnv *env, jclass clazz, jmethodID methodID, ...);
jbyte J_CallStaticByteMethodA(JNIEnv *env, jclass clazz, jmethodID methodID, jvalue *args);
jbyte J_CallStaticByteMethodV(JNIEnv *env, jclass clazz, jmethodID methodID, va_list args);

jchar	J_CallStaticCharMethod(JNIEnv *env, jclass clazz, jmethodID methodID, ...);
jchar J_CallStaticCharMethodA(JNIEnv *env, jclass clazz, jmethodID methodID, jvalue *args);
jchar J_CallStaticCharMethodV(JNIEnv *env, jclass clazz, jmethodID methodID, va_list args);

jshort J_CallStaticShortMethod(JNIEnv *env, jclass clazz, jmethodID methodID, ...);
jshort J_CallStaticShortMethodA(JNIEnv *env, jclass clazz, jmethodID methodID, jvalue *args);
jshort J_CallStaticShortMethodV(JNIEnv *env, jclass clazz, jmethodID methodID, va_list args);

jint J_CallStaticIntMethod(JNIEnv *env, jclass clazz, jmethodID methodID, ...);
jint J_CallStaticIntMethodA(JNIEnv *env, jclass clazz, jmethodID methodID, jvalue *args);
jint J_CallStaticIntMethodV(JNIEnv *env, jclass clazz, jmethodID methodID, va_list args);

jlong	J_CallStaticLongMethod(JNIEnv *env, jclass clazz, jmethodID methodID, ...);
jlong J_CallStaticLongMethodA(JNIEnv *env, jclass clazz, jmethodID methodID, jvalue *args);
jlong J_CallStaticLongMethodV(JNIEnv *env, jclass clazz, jmethodID methodID, va_list args);

jfloat J_CallStaticFloatMethod(JNIEnv *env, jclass clazz, jmethodID methodID, ...);
jfloat J_CallStaticFloatMethodA(JNIEnv *env, jclass clazz, jmethodID methodID, jvalue *args);
jfloat J_CallStaticFloatMethodV(JNIEnv *env, jclass clazz, jmethodID methodID, va_list args);

jdouble J_CallStaticDoubleMethod(JNIEnv *env, jclass clazz, jmethodID methodID, ...);
jdouble J_CallStaticDoubleMethodA(JNIEnv *env, jclass clazz, jmethodID methodID, jvalue *args);
jdouble J_CallStaticDoubleMethodV(JNIEnv *env, jclass clazz, jmethodID methodID, va_list args);

// String Operations
jstring J_NewString(JNIEnv *env, const jchar *unicodeChars, jsize len);
jsize J_GetStringLength(JNIEnv *env, jstring string);
const jchar *J_GetStringChars(JNIEnv *env, jstring string, jboolean *isCopy);
void J_ReleaseStringChars(JNIEnv *env, jstring string, const jchar *chars);

jstring J_NewStringUTF(JNIEnv *env, const char *bytes);
jsize J_GetStringUTFLength(JNIEnv *env, jstring string);
const char *J_GetStringUTFChars(JNIEnv *env, jstring string, jboolean *isCopy);
void J_ReleaseStringUTFChars(JNIEnv *env, jstring string, const char *utf);

// Array Operations
jsize J_GetArrayLength(JNIEnv *env, jarray array);

jobjectArray J_NewObjectArray(JNIEnv *env, jsize length, jclass elementClass, jobject initialElement);
jobject J_GetObjectArrayElement(JNIEnv *env, jobjectArray array, jsize index);
void J_SetObjectArrayElement(JNIEnv *env, jobjectArray array, jsize index, jobject value);

jbooleanArray J_NewBooleanArray(JNIEnv *env, jsize length);
jbyteArray J_NewByteArray(JNIEnv *env, jsize length);
jcharArray J_NewCharArray(JNIEnv *env, jsize length);
jshortArray J_NewShortArray(JNIEnv *env, jsize length);
jintArray J_NewIntArray(JNIEnv *env, jsize length);
jlongArray J_NewLongArray(JNIEnv *env, jsize length);
jfloatArray J_NewFloatArray(JNIEnv *env, jsize length);
jdoubleArray J_NewDoubleArray(JNIEnv *env, jsize length);

void *J_GetPrimitiveArrayElements(JNIEnv *env, jarray array, jboolean *isCopy);
void J_ReleasePrimitiveArrayElements(JNIEnv *env, jarray array, void *elems, jint mode);

/*jboolean *J_GetBooleanArrayElements(JNIEnv *env, jbooleanArray array, jboolean *isCopy);
jbyte *J_GetByteArrayElements(JNIEnv *env, jbyteArray array, jboolean *isCopy);
jchar *J_GetCharArrayElements(JNIEnv *env, jcharArray array, jboolean *isCopy);
jshort *J_GetShortArrayElements(JNIEnv *env, jshortArray array, jboolean *isCopy);
jint *J_GetIntArrayElements(JNIEnv *env, jintArray array, jboolean *isCopy);
jlong *J_GetLongArrayElements(JNIEnv *env, jlongArray array, jboolean *isCopy);
jfloat *J_GetFloatArrayElements(JNIEnv *env, jfloatArray array, jboolean *isCopy);
jdouble *J_GetDoubleArrayElements(JNIEnv *env, jdoubleArray array, jboolean *isCopy);

void J_ReleaseBooleanArrayElements(JNIEnv *env, jbooleanArray array, jboolean *elems, jint mode);
void J_ReleaseByteArrayElements(JNIEnv *env, jbyteArray array, jbyte *elems, jint mode);
void J_ReleaseCharArrayElements(JNIEnv *env, jcharArray array, jchar *elems, jint mode);
void J_ReleaseShortArrayElements(JNIEnv *env, jshortArray array, jshort *elems, jint mode);
void J_ReleaseIntArrayElements(JNIEnv *env, jintArray array, jint *elems, jint mode);
void J_ReleaseLongArrayElements(JNIEnv *env, jlongArray array, jlong *elems, jint mode);
void J_ReleaseFloatArrayElements(JNIEnv *env, jfloatArray array, jfloat *elems, jint mode);
void J_ReleaseDoubleArrayElements(JNIEnv *env, jdoubleArray array, jdouble *elems, jint mode);
*/
void J_GetBooleanArrayRegion(JNIEnv *env, jbooleanArray array, jsize start, jsize len, jboolean *buf);
void J_GetByteArrayRegion(JNIEnv *env, jbyteArray array, jsize start, jsize len, jbyte *buf);
void J_GetCharArrayRegion(JNIEnv *env, jcharArray array, jsize start, jsize len, jchar *buf);
void J_GetShortArrayRegion(JNIEnv *env, jshortArray array, jsize start, jsize len, jshort *buf);
void J_GetIntArrayRegion(JNIEnv *env, jintArray array, jsize start, jsize len, jint *buf);
void J_GetLongArrayRegion(JNIEnv *env, jlongArray array, jsize start, jsize len, jlong *buf);
void J_GetFloatArrayRegion(JNIEnv *env, jfloatArray array, jsize start, jsize len, jfloat *buf);
void J_GetDoubleArrayRegion(JNIEnv *env, jdoubleArray array, jsize start, jsize len, jdouble *buf);

void J_SetBooleanArrayRegion(JNIEnv *env, jbooleanArray array, jsize start, jsize len, jboolean *buf);
void J_SetByteArrayRegion(JNIEnv *env, jbyteArray array, jsize start, jsize len, jbyte *buf);
void J_SetCharArrayRegion(JNIEnv *env, jcharArray array, jsize start, jsize len, jchar *buf);
void J_SetShortArrayRegion(JNIEnv *env, jshortArray array, jsize start, jsize len, jshort *buf);
void J_SetIntArrayRegion(JNIEnv *env, jintArray array, jsize start, jsize len, jint *buf);
void J_SetLongArrayRegion(JNIEnv *env, jlongArray array, jsize start, jsize len, jlong *buf);
void J_SetFloatArrayRegion(JNIEnv *env, jfloatArray array, jsize start, jsize len, jfloat *buf);
void J_SetDoubleArrayRegion(JNIEnv *env, jdoubleArray array, jsize start, jsize len, jdouble *buf);

// Registering Native Methods
jint J_RegisterNatives(JNIEnv *env, jclass clazz, const JNINativeMethod *methods, jint nMethods);
jint J_UnregisterNatives(JNIEnv *env, jclass clazz);

// Monitor Operations
jint J_MonitorEnter(JNIEnv *env, jobject obj);
jint J_MonitorExit(JNIEnv *env, jobject obj);

// Java VM Interface
jint J_GetJavaVM(JNIEnv *env, JavaVM **vm);

#endif




