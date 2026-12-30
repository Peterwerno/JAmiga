/*
 * File:    java-lang/java_lang_reflect_Constructor.c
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
 * This file contains the implementation of native methods
 * of the class java.lang.reflect.Constructor
 */

#include "config.h"
#include "java_lang_reflect_Const.h"
#include "natives.h"
#include "class.h"
#include "interpreter.h"
#include "jconv.h"

extern struct ExecBase *SysBase;

/**
 * This method throws an exception
 */
void ThrowException(JNIEnv *env, struct MethodFrame *frame, char *exceptionClass, char *message) {
    jclass clazz = (*env)->FindClass(env, exceptionClass);
    jmethodID method;
    jstring msg;
    jthrowable exc = NULL;

    if(!clazz) return;

    if(message) {
        msg = (*env)->NewStringUTF(env, message);
        method = (*env)->GetMethodID(env, clazz, "<init>", "(Ljava/lang/String;)V");
        if(method)
            exc = (*env)->NewObject(env, clazz, method, msg);
    }
    else {
        method = (*env)->GetMethodID(env, clazz, "<init>", "()V");
        exc = (*env)->NewObject(env, clazz, method);
    }

    if(exc) (*env)->Throw(env, exc);
}

/**
 * Finds the class and the slot that a Constructor, Method or Field object
 * stands for. Its own class is looked up only the first time.
 *
 * @param env (JNIEnv *) the environment
 * @param obj (jobject) the Constructor, Method or Field
 * @param member (struct ReflectMember *) what its class looks like
 * @param slot (int *) for the slot
 * @param frame (struct MethodFrame *)
 * @return the class, or NULL with an exception
 */
struct ClassInfo *FindReflected(JNIEnv *env, jobject obj, struct ReflectMember *member, int *slot, struct MethodFrame *frame) {
	jclass ownClass, repClass;

	if(!member->classID || !member->slotID) {
		ownClass = (*env)->FindClass(env, member->className);
		if(!ownClass) {
JA_DEBUGTRACE("java.lang.reflect.exception.1\n");
			ThrowException(env, frame, "java/lang/ClassNotFoundException", NULL);
			return NULL;
		}
		member->classID = (*env)->GetFieldID(env, ownClass, member->classField, "Ljava/lang/Class;");
		member->slotID = (*env)->GetFieldID(env, ownClass, "slot", "I");
		if(!member->classID || !member->slotID) {
JA_DEBUGTRACE("java.lang.reflect.exception.2\n");
			ThrowException(env, frame, "java/lang/NoSuchFieldError", NULL);
			return NULL;
		}
	}
	repClass = (jclass)(*env)->GetObjectField(env, obj, member->classID);
	if(!repClass) {
JA_DEBUGTRACE("java.lang.reflect.exception.3\n");
		ThrowException(env, frame, "java/lang/NullPointerException", NULL);
		return NULL;
	}
	*slot = (int)(*env)->GetIntField(env, obj, member->slotID);
	return *((struct ClassInfo **)repClass);
}

static struct ReflectMember constructors = { "java/lang/reflect/Constructor", "clazz" };

/**
 * This method returns the modifiers value for the given constructor
 *
 * Class:  java.lang.reflect.Constructor
 * Method: getModifiers
 * Type:   ()I
 *
 * @param env (JNIEnv *)
 * @param frame (struct MethodFrame *)
 */
void JAmiga_java_lang_reflect_Constructor_getModifiers(JNIEnv *env, struct MethodFrame *frame) {
	jobject constObj = (jobject)frame->locals[0];
	int slot;
	struct ClassInfo *clInfo = FindReflected(env, constObj, &constructors, &slot, frame);

	if(!clInfo) return;

	// return flags
	frame->stack[frame->stackPointer++] = (int)(clInfo->methods[slot].flags & METHOD_FLAGS_JAVA);
}

/**
 * Puts the exception of a method called by reflection into an
 * InvocationTargetException.
 *
 * @param env (JNIEnv *) the environment
 * @param frame (struct MethodFrame *) the frame of the native method
 * @return if there is an exception (now wrapped)
 */
int WrapTargetException(JNIEnv *env, struct MethodFrame *frame) {
	jthrowable target = (*env)->ExceptionOccurred(env);
	jclass clazz;
	jmethodID init;
	jvalue arg;
	jobject wrapped = NULL;

	if(!target) return 0;
	(*env)->ExceptionClear(env);

	// the garbage collector must find it: nothing else refers to it now
	frame->locals[0] = (unsigned long)target;

	clazz = (*env)->FindClass(env, "java/lang/reflect/InvocationTargetException");
	init = clazz ? (*env)->GetMethodID(env, clazz, "<init>", "(Ljava/lang/Throwable;)V") : NULL;
	arg.l = target;
	if(init) wrapped = (*env)->NewObjectA(env, clazz, init, &arg);

	// (another one now: no memory or no stack for the wrapper)
	if(!(*env)->ExceptionOccurred(env)) (*env)->Throw(env, wrapped ? wrapped : target);
	return 1;
}

/* The classes that hold primitive values */
static const struct Box {
	char type;
	const char *className, *init, *getter, *getterType;
} boxes[] = {
	{ 'I', "java/lang/Integer", "(I)V", "intValue", "()I" },
	{ 'Z', "java/lang/Boolean", "(Z)V", "booleanValue", "()Z" },
	{ 'J', "java/lang/Long", "(J)V", "longValue", "()J" },
	{ 'D', "java/lang/Double", "(D)V", "doubleValue", "()D" },
	{ 'F', "java/lang/Float", "(F)V", "floatValue", "()F" },
	{ 'C', "java/lang/Character", "(C)V", "charValue", "()C" },
	{ 'B', "java/lang/Byte", "(B)V", "byteValue", "()B" },
	{ 'S', "java/lang/Short", "(S)V", "shortValue", "()S" }
};
#define BOXES (sizeof(boxes) / sizeof(boxes[0]))

/**
 * This method creates the object for a primitive value
 *
 * @param env (JNIEnv *) the environment
 * @param type (char) the type of the value
 * @param value (jvalue *) the value
 * @return the Integer, Boolean, ... or NULL
 */
jobject BoxPrimitive(JNIEnv *env, char type, jvalue *value) {
	int i;

	for(i = 0; i < BOXES; i++) {
		if(boxes[i].type == type) {
			jclass clazz = (*env)->FindClass(env, boxes[i].className);
			jmethodID init = clazz ? (*env)->GetMethodID(env, clazz, "<init>", boxes[i].init) : NULL;

			return init ? (*env)->NewObjectA(env, clazz, init, value) : NULL;
		}
	}
	return NULL;
}

/**
 * This method converts a primitive value to a larger type (JLS 5.1.2)
 *
 * @param value (jvalue *) the value, will be changed
 * @param from (char) its type
 * @param to (char) the type wanted
 * @return 1, or 0 if there is no such conversion
 */
int WidenPrimitive(jvalue *value, char from, char to) {
	jint i;

	if(from == to) return from != 'L' && from != '[';
	switch(from) {
		case 'B':
			i = value->b;
			if(to == 'S') {
				value->s = i;
				return 1;
			}
			break;
		case 'S':
			i = value->s;
			break;
		case 'C':
			i = value->c;
			break;
		case 'I':
			i = value->i;
			break;
		case 'J':
			if(to == 'F') value->f = JaL2F(value->j);
			else if(to == 'D') value->d = JaL2D(value->j);
			else return 0;
			return 1;
		case 'F':
			if(to != 'D') return 0;
			value->d = (double)value->f;
			return 1;
		default:
			return 0;
	}
	switch(to) {
		case 'I': value->i = i; return 1;
		case 'J': value->j = i; return 1;
		case 'F': value->f = (float)i; return 1;
		case 'D': value->d = (double)i; return 1;
	}
	return 0;
}

/**
 * This method takes the primitive value out of an object
 *
 * @param env (JNIEnv *) the environment
 * @param obj (jobject) an Integer, Boolean, ...
 * @param dest (jvalue *) receives the value
 * @param type (char) the type wanted
 * @return JNI_OK, or JNI_ERR if the object does not hold such a value
 */
int UnboxPrimitive(JNIEnv *env, jobject obj, jvalue *dest, char type) {
	jclass clazz;
	jmethodID getter;
	int i;

	if(!obj) return JNI_ERR;
	clazz = (*env)->GetObjectClass(env, obj);
	for(i = 0; i < BOXES; i++) {
		if((*env)->FindClass(env, boxes[i].className) == clazz) break;
		if((*env)->ExceptionOccurred(env)) return JNI_ERR;
	}
	if(i == BOXES) return JNI_ERR;

	getter = (*env)->GetMethodID(env, clazz, boxes[i].getter, boxes[i].getterType);
	if(!getter) return JNI_ERR;
	switch(boxes[i].type) {
		case 'Z': dest->z = (*env)->CallBooleanMethod(env, obj, getter); break;
		case 'B': dest->b = (*env)->CallByteMethod(env, obj, getter); break;
		case 'C': dest->c = (*env)->CallCharMethod(env, obj, getter); break;
		case 'S': dest->s = (*env)->CallShortMethod(env, obj, getter); break;
		case 'I': dest->i = (*env)->CallIntMethod(env, obj, getter); break;
		case 'J': dest->j = (*env)->CallLongMethod(env, obj, getter); break;
		case 'F': dest->f = (*env)->CallFloatMethod(env, obj, getter); break;
		case 'D': dest->d = (*env)->CallDoubleMethod(env, obj, getter); break;
	}
	return WidenPrimitive(dest, boxes[i].type, type) ? JNI_OK : JNI_ERR;
}

/**
 * This method takes a primitive value from an object array
 * and stores it in the destination jvalue array
 *
 * @param env (JNIEnv *) the environment
 * @param index (int) the position in the array
 * @param source (jobjectArray) the object Array
 * @param dest (jvalue *) the destination
 * @param type (char)
 * @return the error / success code
 */
int TransferPrimitive(JNIEnv *env, int index, jobjectArray source, jvalue *dest, char type) {
	return UnboxPrimitive(env, (*env)->GetObjectArrayElement(env, source, index), &dest[index], type);
}

static void FreeParameters(jvalue *params) {
#if (JA_TARGETOS == JA_MACOSX) || (JA_TARGETOS == JA_LINUX)
	free(params);
#else
	FreeVec(params);
#endif
}

/**
 * This method creates a new object and calls the selected constructor
 *
 * Class:	java.lang.reflect.Constructor
 * Method:	constructNative
 * Type:		([Ljava/lang/Object;Ljava/lang/Class;I)Ljava/lang/Object;
 *
 * @param env (JNIEnv *) the environment
 * @param frame (struct MethodFrame *) the frame
 */
void JAmiga_java_lang_reflect_Constructor_constructNative(JNIEnv *env, struct MethodFrame *frame) {
	jobject ownObj = (jobject)frame->locals[0];
	jobjectArray arr = (jobjectArray) frame->locals[1];
	jclass clazz = (jclass)frame->locals[2];
	int slot;
	jobject retVal;
	struct ClassInfo *clInfo;
	char *methodType;
	int paramCount;
	jvalue *params;
	jmethodID constMethodID;

	// Create a new object
	retVal = (*env)->AllocObject(env, clazz);
	if(!retVal) {
		// (a pending exception: from the initializer of the class)
		if(!(*env)->ExceptionOccurred(env)) RaiseException(env, "java/lang/OutOfMemoryError", NULL);
		return;
	}

	// Obtain method typedef:
	clInfo = FindReflected(env, ownObj, &constructors, &slot, frame);
	if(!clInfo) return;
	methodType = clInfo->methods[slot].type;

	// Now count the parameters and create an appropriately sized array
	paramCount = 0;
        methodType++;
	while(*methodType && (*methodType != ')')) {
		if(*methodType == 'L') {
			while(*methodType && (*methodType != ';')) methodType++;
		}
		else if(*methodType == '[') {
			while(*methodType == '[') methodType++;
			if(*methodType == 'L') {
				while(*methodType && (*methodType != ';')) methodType++;
			}
		}
		paramCount++;
		methodType++;
	}

#if (JA_TARGETOS == JA_MACOSX) || (JA_TARGETOS == JA_LINUX)
	params = malloc(sizeof(jvalue) * paramCount);
#else
	params = (jvalue *)AllocVec(sizeof(jvalue) * (paramCount + 1), MEMF_PUBLIC);
#endif

	// Next step: fill param values with appropriate values:
	methodType = clInfo->methods[slot].type;
        methodType++;
	paramCount = 0;
	while(*methodType && (*methodType != ')')) {
		if(*methodType == 'L') {
			while(*methodType && (*methodType != ';')) methodType++;
			params[paramCount].l = (*env)->GetObjectArrayElement(env, arr, paramCount);
		}
		else if(*methodType == '[') {
			while(*methodType == '[') methodType++;
			if(*methodType == 'L') {
				while(*methodType && (*methodType != ';')) methodType++;
			}
			params[paramCount].l = (*env)->GetObjectArrayElement(env, arr, paramCount);
		}
		else {
			if(TransferPrimitive(env, paramCount, arr, params, *methodType) != JNI_OK) {
				FreeParameters(params);
				if(!(*env)->ExceptionOccurred(env))
					RaiseException(env, "java/lang/IllegalArgumentException", "argument type mismatch");
				return;
			}
		}

		paramCount++;
		methodType++;
	}

	// Finally, call it!
	constMethodID = (jmethodID)&clInfo->methods[slot];

	(*env)->CallVoidMethodA(env, retVal, constMethodID, params);

	FreeParameters(params);
	if(WrapTargetException(env, frame)) return;

	// Push constructed object on stack
	frame->stack[frame->stackPointer++] = (int)retVal;
}

