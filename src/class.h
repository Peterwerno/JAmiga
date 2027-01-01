/*
 * File:    src/class.h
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
 * This file defines the methods and structures that are related to
 * classes.
 */

#ifndef JAMIGA_CLASS_H
#define JAMIGA_CLASS_H

#include <string.h>
#include "config.h"
#include "jnienv.h"
#include "gc.h"

// Defines for the various constant pool types

#define CONSTPOOL_TYPE_UTF8					1
#define CONSTPOOL_TYPE_INTEGER				3
#define CONSTPOOL_TYPE_FLOAT					4
#define CONSTPOOL_TYPE_LONG					5
#define CONSTPOOL_TYPE_DOUBLE					6
#define CONSTPOOL_TYPE_CLASS					7
#define CONSTPOOL_TYPE_STRING					8
#define CONSTPOOL_TYPE_FIELDREF				9
#define CONSTPOOL_TYPE_METHODREF				10
#define CONSTPOOL_TYPE_INTERFACEMETHODREF	11
#define CONSTPOOL_TYPE_NAMEANDTYPE			12
#define CONSTPOOL_TYPE_METHODHANDLE		15	/* from here on: not used yet, without content */
#define CONSTPOOL_TYPE_METHODTYPE			16
#define CONSTPOOL_TYPE_DYNAMIC				17
#define CONSTPOOL_TYPE_INVOKEDYNAMIC		18
#define CONSTPOOL_TYPE_MODULE				19
#define CONSTPOOL_TYPE_PACKAGE				20

// Defines for FIELD access flags

#define CLASS_FLAG_PUBLIC		0x0001
#define CLASS_FLAG_FINAL		0x0010
#define CLASS_FLAG_SUPER		0x0020
#define CLASS_FLAG_INTERFACE	0x0200
#define CLASS_FLAG_ABSTRACT	0x0400
#define CLASS_FLAGS_JAVA		0xF631	/* those of the class file (0x4000: an enum) */
#define CLASS_FLAG_ARRAY		0x0800	/* only in JAmiga, like the next one */
#define CLASS_FLAG_PRIMITIVE	0x0100

#define FIELD_FLAG_PUBLIC		0x0001
#define FIELD_FLAG_PRIVATE		0x0002
#define FIELD_FLAG_PROTECTED	0x0004
#define FIELD_FLAG_STATIC		0x0008
#define FIELD_FLAG_FINAL		0x0010
#define FIELD_FLAG_VOLATILE	0x0040
#define FIELD_FLAG_TRANSIENT	0x0080

#define METHOD_FLAG_PUBLIC			0x0001
#define METHOD_FLAG_PRIVATE		0x0002
#define METHOD_FLAG_PROTECTED		0x0004
#define METHOD_FLAG_STATIC			0x0008
#define METHOD_FLAG_FINAL			0x0010
#define METHOD_FLAG_SYNCHRONIZED 0x0020
#define METHOD_FLAG_NATIVE			0x0100
#define METHOD_FLAG_ABSTRACT		0x0400
#define METHOD_FLAG_STRICT			0x0800
#define METHOD_FLAG_LINES			0x2000	/* line numbers behind the byte code, see lines.c */
#define METHOD_FLAG_NATIVEJAMIGA	0x4000
#define METHOD_FLAGS_JAVA			0x0FFF	/* those of the class file */

// What a C function that follows JNI leaves in D0. The smaller types leave
// the upper bits undefined, a slot of the Java stack has 32
#define NATIVE_RESULT_PLAIN		0	/* nothing, 32 or 64 bits */
#define NATIVE_RESULT_BOOLEAN		1
#define NATIVE_RESULT_BYTE		2
#define NATIVE_RESULT_CHAR		3
#define NATIVE_RESULT_SHORT		4

#define CLASS_STATUS_NUMBERED			0x0001
#define CLASS_STATUS_INITIALIZED 	0x0002
#define CLASS_STATUS_FINALIZED		0x0004
#define CLASS_STATUS_ININITIALIZER      0x0008
#define CLASS_STATUS_APPCLASS		0x0010	/* loaded from the application class path (not classes.zip) */
#define CLASS_STATUS_FAILED		0x0020	/* its static initializer threw an exception: not usable */
#define CLASS_STATUS_DEFAULTS		0x0040	/* it or a class or interface above it is an interface with a default method */

// Structures for the constant pool

struct ConstPoolClassContent {	// Structure for constPool "CLASS" entries
	unsigned short nameIndex;
        struct ClassInfo *clInfo;
        // new: the class (jclass) once it is completely loaded
        void * volatile classHandle;
        // JIT, checkcast and instanceof: the last class that passed/failed
        void * volatile castPass;
        void * volatile castFail;
};

struct ConstPoolRefContent {		// Structure for constPool Reference entries
	// (of a field: only up to "reference", see CONSTPOOL_FIELDREF_SIZE)
	unsigned short classIndex;
	unsigned short nameAndTypeIndex;
        void *reference;                // A pointer to the resolved method, or field
        // invokevirtual: the method found for the first receiver class
        // (written once: method first, then class)
        void * volatile cacheClass;
        void * volatile cacheMethod;
        // invokespecial: the method it calls (the same for every call)
        void * volatile specialMethod;
};

#ifdef JAMIGA_JDK17
/* A method handle or type. (Dynamic constants and calls have the structure
   for references, with the number of the bootstrap method as classIndex) */
struct ConstPoolHandleContent {
	unsigned short kind, index;
	void * volatile object;
};
#endif

#define CONSTPOOL_FIELDREF_SIZE offsetof(struct ConstPoolRefContent, cacheClass)

struct ConstPoolStringContent {
	unsigned short stringIndex;
	void *string;	/* the interned String (jstring), once ldc made it */
};

struct ConstPoolIntegerContent {
	unsigned long intValue;
};

struct ConstPoolFloatContent {
	float floatValue;
};

struct ConstPoolLongContent {
	unsigned long long longValue;
};

struct ConstPoolDoubleContent {
	double doubleValue;
};

struct ConstPoolNameAndTypeContent {
	unsigned short nameIndex;
	unsigned short descriptorIndex;
        int entityID;
};

struct ConstPoolEntry {
	unsigned char type;
	void *content;
};

// The JAmiga internal representation of a loaded class

struct ObjectInfo;

// Room for the fields of java.lang.Class (4 in GNU Classpath), whose objects
// the classes are. They are where every object has its fields.
#ifdef JAMIGA_JDK17
#define CLASS_JAVA_FIELDS 15	/* (OpenJDK 17) */
#else
#define CLASS_JAVA_FIELDS 6
#endif

struct ClassInfo {
	struct ObjectInfo object;
	unsigned long javaFields[CLASS_JAVA_FIELDS];
	HEAPHANDLE loader;
	int constPoolCount;
	struct ConstPoolEntry *constPool;
        struct Task *initializerTask;

	unsigned short accessFlags;
	unsigned short status;
	unsigned char *className;
	HEAPHANDLE superClass;

	int interfaceCount;
	HEAPHANDLE *interfaces;

	int instanceVarCount;
	struct FieldInfo *instanceVars;
	int instanceVarEnd;

	int classVarCount;
	struct FieldInfo *classVars;

	int methodCount;
	struct MethodInfo *methods;

	// Does the class override Object.finalize()? 0 = not known yet,
	// 1 = no, 2 = yes (the GC asks for every dead object)
	unsigned char finalizerState;
#ifdef JAMIGA_JDK17
	unsigned char referenceKind;	// see ReferenceKind() in gc.c, 0 = not known yet
#endif
	unsigned short sourceFile;	// constant pool index of the file name, 0: unknown

	struct MethodProfile *profile;	// one per method, NULL: nothing counted yet

	// The class of arrays of this class, once there is one
	HEAPHANDLE volatile arrayClass;

	// Array classes: ARRAY_TYPE_... and the class of the elements. That is
	// NULL if not known, or if there are two classes of this name (from
	// different class loaders, elementsMixed): then any object may be stored
	unsigned short arrayFlags;
	unsigned short elementsMixed;
	HEAPHANDLE volatile elementClass;
	// For aastore: may any object be stored (Object[], or elementClass is
	// not known), and the classes of the last objects that passed the check
	long volatile storeAny;
	HEAPHANDLE volatile storePass, storeMore[3];

	struct ThrowsInfo *throwsInfo;	// one for each method with a throws clause
	struct InnerInfo *innerInfo;	// the InnerClasses attribute, NULL: none
#ifdef JAMIGA_JDK17
	unsigned char *bootstrapMethods;	// the attribute as it is in the file
	struct Attribute *attributes;		// others that only reflection needs (java17/reflect.c)
	HEAPHANDLE protectionDomain;
	// The words of an object that are references, one bit for each: those
	// from 32 on are in refMore. refKnown: 0 = not known, all may be
	unsigned long refWords, *refMore;
	int refKnown;
#endif
};

// The InnerClasses attribute: the classes inside of this one, this class
// itself if it is inside of another one, and others that it uses. The indices
// are those of the constant pool (0: a local or anonymous class)
struct InnerInfo {
	unsigned short count;
	struct InnerEntry {
		unsigned short inner, outer, name, flags;
	} entries[1];
};

// Structure(s) that store information about fields

struct FieldInfo {
	char *name;
	char *type;
        int entityID;
	unsigned short flags;
	int position;
	jvalue value;		// only used by static
	unsigned short initValue;
#ifdef JAMIGA_JDK17
	unsigned short order;	// in the class file (the fields get sorted)
#endif
};

// Structure(s) that store information about methods

struct ExceptionTableInfo {
	unsigned short startPC;
	unsigned short endPC;
	unsigned short handlerPC;
	unsigned short catchType;
};

// The throws clause of a method (reflection only)
struct ThrowsInfo {
	struct ThrowsInfo *next;
	const char *name, *type;	// those of the method (the methods get sorted)
	unsigned short count;
	unsigned short classes[1];	// constant pool indices
};

// (short instead of int where the class file format has no more: there are
// thousands of methods, 7,500 in a small Swing program)
struct MethodInfo {
	char *name;
	char *type;
        int entityID;
	HEAPHANDLE clazz;
	short returnType;

	unsigned short flags;
	short parameterCount; // The number of 32 bit arguments (64 bit count as 2)

	unsigned short maxStack;
	unsigned short maxLocals;

        short extraArgs;      // Required by PPC

	unsigned short codeLength;
	unsigned short exceptionTableLength;
	unsigned char *code;

	struct ExceptionTableInfo *exceptionTable;

	void *address;					// Pointer to the code OR to a native method!

	// JIT compiler (jit.h); zero until the method gets translated
	void *jitDirect;				// entry for calls from native code (offset: see jit68k.c)
	void *jitCode;					// native code block
	unsigned short *jitEntry;		// native code offset per byte code pc
	short jitState;					// 0 not tried, 1 translated, -1 not translatable
	union {
		unsigned short jitCount;	// calls + backward branches
		unsigned short nativeArgs;	// native method: bytes of the arguments with "this"
	};
	union {
		unsigned short jitReturnPc;	// pc of a return byte code
		unsigned short nativeResult;	// native method: NATIVE_RESULT_...
	};
	unsigned char jitNeverInline;		// failed attempts to inline it (JIT_INLINE_NEVER: enough)
	unsigned char jitCalls;			// the calls in jitCount
};

// Counted with JAMIGAPROF only, see MethodProfile()
struct MethodProfile {
	unsigned long calls;		// JAMIGAPROF=methods (and natives)
	unsigned long time;		// JAMIGAPROF=natives: E-clock ticks in this native method
};

// Methods

struct MethodProfile *MethodProfile(struct MethodInfo *method);
struct ClassInfo *loadClass(JNIEnv *env, const char *name, jobject loader, const jbyte *buf, jsize buflen);
void NumberClass(JNIEnv *env, struct ClassInfo *clazz);
#ifdef JAMIGA_JDK17
void Java17ClassMade(JNIEnv *env, HEAPHANDLE clazz);	/* java17/klass.c */
void Java17InitializerFailed(JNIEnv *env, HEAPHANDLE clazz);
void Java17WhyFailed(JNIEnv *env, HEAPHANDLE clazz);
void Java17CastError(JNIEnv *env, HEAPHANDLE from, HEAPHANDLE to);
struct MethodFrame;
int Java17Attribute(struct ClassInfo *cl, const char *name, const char *type, int index, const unsigned char *data, long length, long room);
/* java17/invoke.c */
int Java17HiddenFrame(struct MethodInfo *m);
int Java17Invoke(JNIEnv *env, struct MethodInfo *method, struct MethodFrame *frame, struct ConstPoolRefContent *ref, struct MethodFrame **result);
struct MethodFrame *Java17InvokeDynamic(JNIEnv *env, struct MethodInfo *method, struct MethodFrame *frame, int index);
void Java17LoadConstant(JNIEnv *env, struct MethodInfo *method, struct MethodFrame *frame, int index);
#endif
int InitializeClass(JNIEnv *env, HEAPHANDLE clHdl);
// (jnienv.c; for classes that have been numbered)
struct MethodInfo *FindInstanceMethod(JavaVM *vm, jclass clazz, int id);
struct MethodInfo *FindDefaultMethod(JavaVM *vm, struct ClassInfo *clInfo, int id, int *conflict);
struct MethodInfo *FindClassInitializer(JavaVM *vm, struct ClassInfo *clInfo);
void CalcExtraArgs(struct MethodInfo *method);

/*
 * Copies a few bytes. memcpy() is a call of CopyMem(), which costs more than
 * the copying of a short method (4 % of the start of a Swing program).
 */
static __inline__ void CopySmall(void *to, const void *from, int size) {
    if(size > 200) memcpy(to, from, size);
    else if(((unsigned long)to | (unsigned long)from) & 1) {
	char *d = (char *)to;
	const char *s = (const char *)from;
	while(size-- > 0) *d++ = *s++;
    }
    else {
	unsigned short *d = (unsigned short *)to;
	const unsigned short *s = (const unsigned short *)from;
	for(; size >= 4; size -= 4) {
	    *(unsigned long *)d = *(const unsigned long *)s;
	    d += 2;
	    s += 2;
	}
	if(size & 2) *d++ = *s++;
	if(size & 1) *(char *)d = *(const char *)s;
    }
}

#endif




