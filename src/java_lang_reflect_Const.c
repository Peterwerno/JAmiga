/*
 * File:    java-lang/java_lang_reflect_Constructor.c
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
 * This file contains the implementation of native methods
 * of the class java.lang.reflect.Constructor
 */

#include "config.h"
#include "java_lang_reflect_Const.h"
#include "natives.h"
#include "class.h"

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
	jclass ownClass;
	jfieldID fieldID;
	jclass repClass;
	int slot;
	struct ClassInfo *clInfo;

	ownClass = (*env)->FindClass(env, "java/lang/reflect/Constructor");
	if(!ownClass) {
Printf("java.lang.reflect.Constructor.exception.1\n");
		ThrowException(env, frame, "java/lang/ClassNotFoundException", NULL);
		return;
	}
	fieldID = (*env)->GetFieldID(env, ownClass, "clazz", "Ljava/lang/Class;");
	if(!fieldID) {
Printf("java.lang.reflect.Constructor.exception.2\n");
		ThrowException(env, frame, "java/lang/NoSuchFieldError", NULL);
		return;
	}
	repClass = (jclass)(*env)->GetObjectField(env, constObj, fieldID);
	if(!repClass) {
Printf("java.lang.reflect.Constructor.exception.3\n");
		ThrowException(env, frame, "java/lang/NullPointerException", NULL);
		return;
	}
	fieldID = (*env)->GetFieldID(env, ownClass, "slot", "I");
	if(!fieldID) {
Printf("java.lang.reflect.Constructor.exception.4\n");
		ThrowException(env, frame, "java/lang/NoSuchFieldError", NULL);
		return;
	}
	slot = (int)(*env)->GetIntField(env, constObj, fieldID);

	clInfo = *((struct ClassInfo **)repClass);

	// return flags
	frame->stack[frame->stackPointer++] = (int)clInfo->methods[slot].flags;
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
	jclass clazz;
	jmethodID methodID;
	jobject obj;

	obj = (*env)->GetObjectArrayElement(env, source, index);
	if(!obj) return JNI_ERR;

	switch(type) {
		case 'Z':
			clazz = (*env)->FindClass(env, "java/lang/Boolean");
			methodID = (*env)->GetMethodID(env, clazz, "booleanValue", "()Z");
			if((*env)->IsInstanceOf(env, obj, clazz) != JNI_TRUE) return JNI_ERR;
			dest[index].z = (*env)->CallBooleanMethod(env, obj, methodID);
			break;
		case 'B':
			clazz = (*env)->FindClass(env, "java/lang/Byte");
			methodID = (*env)->GetMethodID(env, clazz, "byteValue", "()B");
			if((*env)->IsInstanceOf(env, obj, clazz) != JNI_TRUE) return JNI_ERR;
			dest[index].b = (*env)->CallByteMethod(env, obj, methodID);
			break;
		case 'C':
			clazz = (*env)->FindClass(env, "java/lang/Character");
			methodID = (*env)->GetMethodID(env, clazz, "charValue", "()C");
			if((*env)->IsInstanceOf(env, obj, clazz) != JNI_TRUE) return JNI_ERR;
			dest[index].c = (*env)->CallCharMethod(env, obj, methodID);
			break;
		case 'S':
			clazz = (*env)->FindClass(env, "java/lang/Short");
			methodID = (*env)->GetMethodID(env, clazz, "shortValue", "()S");
			if((*env)->IsInstanceOf(env, obj, clazz) != JNI_TRUE) return JNI_ERR;
			dest[index].s = (*env)->CallShortMethod(env, obj, methodID);
			break;
		case 'I':
			clazz = (*env)->FindClass(env, "java/lang/Integer");
			methodID = (*env)->GetMethodID(env, clazz, "intValue", "()I");
			if((*env)->IsInstanceOf(env, obj, clazz) != JNI_TRUE) return JNI_ERR;
			dest[index].i = (*env)->CallIntMethod(env, obj, methodID);
			break;
		case 'J':
			clazz = (*env)->FindClass(env, "java/lang/Long");
			methodID = (*env)->GetMethodID(env, clazz, "longValue", "()J");
			if((*env)->IsInstanceOf(env, obj, clazz) != JNI_TRUE) return JNI_ERR;
			dest[index].j = (*env)->CallLongMethod(env, obj, methodID);
			break;
		case 'F':
			clazz = (*env)->FindClass(env, "java/lang/Float");
			methodID = (*env)->GetMethodID(env, clazz, "floatValue", "()F");
			if((*env)->IsInstanceOf(env, obj, clazz) != JNI_TRUE) return JNI_ERR;
			dest[index].f = (*env)->CallFloatMethod(env, obj, methodID);
			break;
		case 'D':
			clazz = (*env)->FindClass(env, "java/lang/Double");
			methodID = (*env)->GetMethodID(env, clazz, "doubleValue", "()D");
			if((*env)->IsInstanceOf(env, obj, clazz) != JNI_TRUE) return JNI_ERR;
			dest[index].d = (*env)->CallDoubleMethod(env, obj, methodID);
			break;
	}

	return JNI_OK;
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
	jclass ownClass;
	jint slot = (jint)frame->locals[3];
	jfieldID fieldID;
	jclass repClass;
	jobject retVal;
	struct ClassInfo *clInfo;
	char *methodType;
	int paramCount;
	jvalue *params;
	jmethodID constMethodID;

	// Create a new object
	retVal = (*env)->AllocObject(env, clazz);

	// Obtain method typedef:
	ownClass = (*env)->FindClass(env, "java/lang/reflect/Constructor");
	if(!ownClass) {
Printf("java.lang.reflect.Constructor.exception.5\n");
		ThrowException(env, frame, "java/lang/ClassNotFoundException", NULL);
		return;
	}
	fieldID = (*env)->GetFieldID(env, ownClass, "clazz", "Ljava/lang/Class;");
	if(!fieldID) {
Printf("java.lang.reflect.Constructor.exception.6\n");
		ThrowException(env, frame, "java/lang/NoSuchFieldError", NULL);
		return;
	}
	repClass = (jclass)(*env)->GetObjectField(env, ownObj, fieldID);
	if(!repClass) {
Printf("java.lang.reflect.Constructor.exception.7\n");
		ThrowException(env, frame, "java/lang/NullPointerException", NULL);
		return;
	}

	clInfo = *((struct ClassInfo **)repClass);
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
	params = (jvalue *)AllocVec(sizeof(jvalue) * paramCount, MEMF_PUBLIC);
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
			if(TransferPrimitive(env, paramCount, arr, params, *methodType) != JNI_OK) return;
		}

		paramCount++;
		methodType++;
	}

	// Finally, get Constructor details and call it!
	constMethodID = (*env)->GetMethodID(env, repClass, "<init>", clInfo->methods[slot].type);

	(*env)->CallVoidMethodA(env, retVal, constMethodID, params);

	// Push constructed object on stack
	frame->stack[frame->stackPointer++] = (int)retVal;

	// Remove stuff from memory again
#if (JA_TARGETOS == JA_MACOSX) || (JA_TARGETOS == JA_LINUX)
	free(params);
#else
	FreeVec(params);
#endif
}

