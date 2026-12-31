/*
 * File:    java17/unsafe.c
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
 * jdk.internal.misc.Unsafe: memory at an offset in an object, or anywhere.
 *
 * The offset of a field is its place in the object, as for the JIT. Each
 * field has 32 or 64 bits there, and the interpreter always reads all of
 * them, so the offset of a smaller one is that of its last byte or word. The
 * rest gets the sign when it is written. Static fields are in the class
 * (struct FieldInfo), where the smaller ones begin at the front.
 */

#include "java17.h"
#include "fastsem.h"

/* The base is null for memory outside of the heap */
static __inline__ char *Place(struct MethodFrame *frame, int n) {
	char *base = ARG(n) ? *(char **)ARG(n) : NULL;
	return base + (long)ARG(n + 2);
}

/* Is it a field that has 32 bits, though its type has less? */
static __inline__ int IsSlot(struct MethodFrame *frame, int n) {
	struct JavaHeapEntry *e = (struct JavaHeapEntry *)ARG(n);
	return e && !(e->status & (MEM_STATUS_ARRAY | MEM_STATUS_CLASS));
}

#define SLOT(place) (*(volatile long *)((unsigned long)(place) & ~3UL))

/* The arguments: Unsafe, the object, the offset (two longs), the value */
static NATIVE(GetByte) { RESULT((long)*(volatile signed char *)Place(frame, 1)); }
static NATIVE(GetBoolean) { RESULT(*(volatile unsigned char *)Place(frame, 1) != 0); }
static NATIVE(GetShort) { RESULT((long)*(volatile short *)Place(frame, 1)); }
static NATIVE(GetChar) { RESULT(*(volatile unsigned short *)Place(frame, 1)); }
static NATIVE(GetInt) { RESULT(*(volatile unsigned long *)Place(frame, 1)); }

static NATIVE(GetLong) {
	volatile unsigned long *p = (volatile unsigned long *)Place(frame, 1);
	unsigned long high, low;

	// (volatile longs must be read in one go)
	FastForbid();
	high = p[0];
	low = p[1];
	FastPermit();
	RESULT(high);
	RESULT(low);
}

static NATIVE(PutByte) {
	char *p = Place(frame, 1);
	if(IsSlot(frame, 1)) SLOT(p) = (signed char)ARG(4);
	else *(volatile signed char *)p = (signed char)ARG(4);
}

static NATIVE(PutBoolean) {
	char *p = Place(frame, 1);
	if(IsSlot(frame, 1)) SLOT(p) = (ARG(4) & 0xFF) != 0;
	else *(volatile signed char *)p = (ARG(4) & 0xFF) != 0;
}

static NATIVE(PutShort) {
	char *p = Place(frame, 1);
	if(IsSlot(frame, 1)) SLOT(p) = (short)ARG(4);
	else *(volatile short *)p = (short)ARG(4);
}

static NATIVE(PutChar) {
	char *p = Place(frame, 1);
	if(IsSlot(frame, 1)) SLOT(p) = (unsigned short)ARG(4);
	else *(volatile unsigned short *)p = (unsigned short)ARG(4);
}

static NATIVE(PutInt) { *(volatile unsigned long *)Place(frame, 1) = ARG(4); }

static NATIVE(PutLong) {
	volatile unsigned long *p = (volatile unsigned long *)Place(frame, 1);

	FastForbid();
	p[0] = ARG(4);
	p[1] = ARG(5);
	FastPermit();
}

/*
 * Compare and swap: these machines have one processor for us, so it is
 * enough that no other task runs meanwhile. Returns what was there.
 */
static unsigned long Swap(struct MethodFrame *frame) {
	volatile unsigned long *p = (volatile unsigned long *)Place(frame, 1);
	unsigned long old;

	FastForbid();
	old = *p;
	if(old == ARG(4)) *p = ARG(5);
	FastPermit();
	return old;
}

static jlong SwapLong(struct MethodFrame *frame) {
	volatile unsigned long *p = (volatile unsigned long *)Place(frame, 1);
	unsigned long high, low;

	FastForbid();
	high = p[0];
	low = p[1];
	if(high == ARG(4) && low == ARG(5)) {
		p[0] = ARG(6);
		p[1] = ARG(7);
	}
	FastPermit();
	return ((jlong)high << 32) | low;
}

static NATIVE(CompareAndSet) { RESULT(Swap(frame) == ARG(4)); }
static NATIVE(CompareAndExchange) { RESULT(Swap(frame)); }
static NATIVE(CompareAndSetLong) { RESULT(SwapLong(frame) == ARGLONG(4)); }
static NATIVE(CompareAndExchangeLong) { RESULTLONG(SwapLong(frame)); }

/* allocateMemory0(long), reallocateMemory0(long, long), freeMemory0(long) */
static void *MoreMemory(JNIEnv *env, void *old, unsigned long size) {
	void *memory;
	int i;

	Java17CountBytes(env, size);
	// Without enough memory: gives the cleaners up to half a second to free some
	for(i = 0; !(memory = realloc(old, size)) && i < 5; i++) {
		RunGC(env);
		RunGC(env);
		Delay(5);
	}
	return memory;
}

static NATIVE(AllocateMemory) { RESULTLONG(ARG(1) ? 0 : (unsigned long)MoreMemory(env, NULL, ARG(2))); }
static NATIVE(ReallocateMemory) { RESULTLONG(ARG(3) ? 0 : (unsigned long)MoreMemory(env, (void *)ARG(2), ARG(4))); }
static NATIVE(FreeMemory) { free((void *)ARG(2)); }

/* setMemory0(Object, long offset, long bytes, byte value) */
static NATIVE(SetMemory) { memset(Place(frame, 1), (int)ARG(6), ARG(5)); }

/* copyMemory0(Object, long, Object, long, long bytes) */
static NATIVE(CopyMemory) { memmove(Place(frame, 4), Place(frame, 1), ARG(8)); }

/* copySwapMemory0(Object, long, Object, long, long bytes, long size) */
static NATIVE(CopySwapMemory) {
	unsigned char *from = (unsigned char *)Place(frame, 1), *to = (unsigned char *)Place(frame, 4), help[8];
	long bytes = ARG(8), size = ARG(10), i, j;

	// (they may overlap: from the end if the target is behind)
	for(i = to > from ? bytes - size : 0; i >= 0 && i < bytes; i += to > from ? -size : size) {
		for(j = 0; j < size; j++) help[j] = from[i + j];
		for(j = 0; j < size; j++) to[i + j] = help[size - 1 - j];
	}
}

static jlong StaticOffset(struct ClassInfo *cl, struct FieldInfo *field) {
	return (long)((char *)&field->value - (char *)cl);
}

static jlong InstanceOffset(struct FieldInfo *field) {
	switch(field->type[0]) {
		case 'Z': case 'B': return field->position + 3;
		case 'C': case 'S': return field->position + 2;
	}
	return field->position;
}

jlong Java17FieldOffset(struct ClassInfo *cl, struct FieldInfo *field) {
	return field->flags & FIELD_FLAG_STATIC ? StaticOffset(cl, field) : InstanceOffset(field);
}

/* The class and the field that a java.lang.reflect.Field stands for */
static struct FieldInfo *ReflectedField(JNIEnv *env, jobject obj, struct ClassInfo **owner) {
	static jfieldID classID = 0, slotID;
	long slot;

	if(!obj) {
		RaiseException(env, "java/lang/NullPointerException", NULL);
		return NULL;
	}
	if(!classID) {
		jclass clazz = (*env)->FindClass(env, "java/lang/reflect/Field");
		slotID = (*env)->GetFieldID(env, clazz, "slot", "I");
		classID = (*env)->GetFieldID(env, clazz, "clazz", "Ljava/lang/Class;");
	}
	*owner = CLASS(FIELD(obj, classID));
	slot = FIELD(obj, slotID);
	return slot >= 0 ? &(*owner)->instanceVars[slot] : &(*owner)->classVars[-slot - 1];
}

static NATIVE(ObjectFieldOffset0) {
	struct ClassInfo *cl;
	struct FieldInfo *field = ReflectedField(env, OBJ(1), &cl);
	if(field) RESULTLONG(InstanceOffset(field));
}

static NATIVE(StaticFieldOffset0) {
	struct ClassInfo *cl;
	struct FieldInfo *field = ReflectedField(env, OBJ(1), &cl);
	if(field) RESULTLONG(StaticOffset(cl, field));
}

static NATIVE(StaticFieldBase0) {
	struct ClassInfo *cl;
	struct FieldInfo *field = ReflectedField(env, OBJ(1), &cl);
	jfieldID id;

	if(!field) return;
	id = (*env)->GetFieldID(env, (*env)->GetObjectClass(env, OBJ(1)), "clazz", "Ljava/lang/Class;");
	RESULT(FIELD(OBJ(1), id));
}

/* objectFieldOffset1(Class, String name) */
static NATIVE(ObjectFieldOffset1) {
	struct ClassInfo *cl = CLASS(ARG(1));
	const char *name = (*env)->GetStringUTFChars(env, OBJ(2), NULL);
	int i;

	for(i = 0; name && i < cl->instanceVarCount; i++) {
		if(!strcmp(cl->instanceVars[i].name, name)) {
			RESULTLONG(InstanceOffset(&cl->instanceVars[i]));
			break;
		}
	}
	if(!name || i == cl->instanceVarCount) RaiseException(env, "java/lang/InternalError", name);
	if(name) (*env)->ReleaseStringUTFChars(env, OBJ(2), name);
}

static NATIVE(ArrayBaseOffset) { RESULT(sizeof(struct ArrayObjectInfo)); }

static NATIVE(ArrayIndexScale) {
	switch(CLASS(ARG(1))->arrayFlags) {
		case ARRAY_TYPE_BOOLEAN: case ARRAY_TYPE_BYTE: RESULT(1); break;
		case ARRAY_TYPE_CHAR: case ARRAY_TYPE_SHORT: RESULT(2); break;
		case ARRAY_TYPE_LONG: case ARRAY_TYPE_DOUBLE: RESULT(8); break;
		default: RESULT(4); break;
	}
}

static NATIVE(EnsureClassInitialized) {
	if(!(CLASS(ARG(1))->status & CLASS_STATUS_INITIALIZED)) InitializeClass(env, (HEAPHANDLE)ARG(1));
}

static NATIVE(ShouldBeInitialized) {
	RESULT(!(CLASS(ARG(1))->status & CLASS_STATUS_INITIALIZED));
}

static NATIVE(AllocateInstance) {
	RESULT((*env)->AllocObject(env, (jclass)ARG(1)));
}

static NATIVE(ThrowException) { (*env)->Throw(env, (jthrowable)ARG(1)); }

/* defineClass0(String, byte[], int, int, ClassLoader, ProtectionDomain) */
static NATIVE(DefineClass) {
	char *name = NULL;
	const char *text;
	jclass clazz;

	if(ARG(1) && (text = (*env)->GetStringUTFChars(env, OBJ(1), NULL))) {
		name = Java17ClassName(text, 0);
		(*env)->ReleaseStringUTFChars(env, OBJ(1), text);
	}
	clazz = J_DefineClass(env, name ? name : "", OBJ(5), (jbyte *)ELEMENTS(ARG(2)) + ARG(3), ARG(4));
	if(!clazz && !(*env)->ExceptionOccurred(env)) RaiseException(env, "java/lang/ClassFormatError", name);
	free(name);
	Java17SetDomain(clazz, OBJ(6));
	RESULT(clazz);
}

static NATIVE(LoadAverage) { RESULT(-1); }

#define UNSAFE(name, type, function) { "jdk/internal/misc/Unsafe", name, type, function, SPECIAL }
#define ACCESS(name, letter, get, put) \
	UNSAFE("get" name, "(Ljava/lang/Object;J)" letter, get), \
	UNSAFE("put" name, "(Ljava/lang/Object;J" letter ")V", put), \
	UNSAFE("get" name "Volatile", "(Ljava/lang/Object;J)" letter, get), \
	UNSAFE("put" name "Volatile", "(Ljava/lang/Object;J" letter ")V", put)

static struct JNINativeMethod methods[] = {
	UNSAFE("registerNatives", "()V", J17_Nothing),
	ACCESS("Reference", "Ljava/lang/Object;", GetInt, PutInt),
	ACCESS("Int", "I", GetInt, PutInt),
	ACCESS("Boolean", "Z", GetBoolean, PutBoolean),
	ACCESS("Byte", "B", GetByte, PutByte),
	ACCESS("Short", "S", GetShort, PutShort),
	ACCESS("Char", "C", GetChar, PutChar),
	ACCESS("Long", "J", GetLong, PutLong),
	ACCESS("Float", "F", GetInt, PutInt),
	ACCESS("Double", "D", GetLong, PutLong),
	UNSAFE("compareAndSetReference", "(Ljava/lang/Object;JLjava/lang/Object;Ljava/lang/Object;)Z", CompareAndSet),
	UNSAFE("compareAndExchangeReference", "(Ljava/lang/Object;JLjava/lang/Object;Ljava/lang/Object;)Ljava/lang/Object;", CompareAndExchange),
	UNSAFE("compareAndSetInt", "(Ljava/lang/Object;JII)Z", CompareAndSet),
	UNSAFE("compareAndExchangeInt", "(Ljava/lang/Object;JII)I", CompareAndExchange),
	UNSAFE("compareAndSetLong", "(Ljava/lang/Object;JJJ)Z", CompareAndSetLong),
	UNSAFE("compareAndExchangeLong", "(Ljava/lang/Object;JJJ)J", CompareAndExchangeLong),
	UNSAFE("allocateMemory0", "(J)J", AllocateMemory),
	UNSAFE("reallocateMemory0", "(JJ)J", ReallocateMemory),
	UNSAFE("freeMemory0", "(J)V", FreeMemory),
	UNSAFE("setMemory0", "(Ljava/lang/Object;JJB)V", SetMemory),
	UNSAFE("copyMemory0", "(Ljava/lang/Object;JLjava/lang/Object;JJ)V", CopyMemory),
	UNSAFE("copySwapMemory0", "(Ljava/lang/Object;JLjava/lang/Object;JJJ)V", CopySwapMemory),
	UNSAFE("objectFieldOffset0", "(Ljava/lang/reflect/Field;)J", ObjectFieldOffset0),
	UNSAFE("objectFieldOffset1", "(Ljava/lang/Class;Ljava/lang/String;)J", ObjectFieldOffset1),
	UNSAFE("staticFieldOffset0", "(Ljava/lang/reflect/Field;)J", StaticFieldOffset0),
	UNSAFE("staticFieldBase0", "(Ljava/lang/reflect/Field;)Ljava/lang/Object;", StaticFieldBase0),
	UNSAFE("arrayBaseOffset0", "(Ljava/lang/Class;)I", ArrayBaseOffset),
	UNSAFE("arrayIndexScale0", "(Ljava/lang/Class;)I", ArrayIndexScale),
	UNSAFE("ensureClassInitialized0", "(Ljava/lang/Class;)V", EnsureClassInitialized),
	UNSAFE("shouldBeInitialized0", "(Ljava/lang/Class;)Z", ShouldBeInitialized),
	UNSAFE("allocateInstance", "(Ljava/lang/Class;)Ljava/lang/Object;", AllocateInstance),
	UNSAFE("throwException", "(Ljava/lang/Throwable;)V", ThrowException),
	UNSAFE("defineClass0", "(Ljava/lang/String;[BIILjava/lang/ClassLoader;Ljava/security/ProtectionDomain;)Ljava/lang/Class;", DefineClass),
	UNSAFE("loadFence", "()V", J17_Nothing),
	UNSAFE("storeFence", "()V", J17_Nothing),
	UNSAFE("fullFence", "()V", J17_Nothing),
	UNSAFE("getLoadAverage0", "([DI)I", LoadAverage),
};

struct JNINativeLibrary java17Unsafe = { "java17Unsafe", 1, COUNT(methods), methods };
