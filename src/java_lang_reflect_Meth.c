/*
 * File:    src/java_lang_reflect_Meth.c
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
 * Native implementation for the java.lang.reflect.Method class
 */

#include "config.h"
#include "class.h"
#include "natives.h"
#include "java_lang_reflect_Meth.h"
#include "gc.h"
#include "java_lang_reflect_Const.h"
#include "jnienv.h"

/**
 * Obtains the method object as it is defined in the class rep.
 *
 * @param env (JNIEnv *) the environment
 * @param methodObj (jobject) the method object ("this")
 * @param frame (struct MethodFrame *)
 * @return the method
 */
struct MethodInfo *FindMethodInfo(JNIEnv *env, jobject methodObj, struct MethodFrame *frame) {
    jclass ownClass;
    jfieldID fieldID;
    jclass repClass;
    int slot;
    struct ClassInfo *clInfo;
    
    ownClass = (*env)->FindClass(env, "java/lang/reflect/Method");
    if(!ownClass) {
JA_DEBUGTRACE("java.lang.reflect.Method.exception.1\n");
	ThrowException(env, frame, "java/lang/ClassNotFoundException", NULL);
	return NULL;
    }
    fieldID = (*env)->GetFieldID(env, ownClass, "declaringClass", "Ljava/lang/Class;");
    if(!fieldID) {
JA_DEBUGTRACE("java.lang.reflect.Method.exception.2\n");
	ThrowException(env, frame, "java/lang/NoSuchFieldError", NULL);
	return NULL;
    }
    repClass = (jclass)(*env)->GetObjectField(env, methodObj, fieldID);
    if(!repClass) {
JA_DEBUGTRACE("java.lang.reflect.Method.exception.3\n");
	ThrowException(env, frame, "java/lang/NullPointerException", NULL);
	return NULL;
    }
    fieldID = (*env)->GetFieldID(env, ownClass, "slot", "I");
    if(!fieldID) {
JA_DEBUGTRACE("java.lang.reflect.Method.exception.4\n");
	ThrowException(env, frame, "java/lang/NoSuchFieldError", NULL);
	return NULL;
    }
    slot = (int)(*env)->GetIntField(env, methodObj, fieldID);
    clInfo = *((struct ClassInfo **)repClass);

    return &clInfo->methods[slot];
}

/**
 * returns the modifiers of a method
 *
 * Class:   java.lang.reflect.Method
 * Method:  getModifiers
 * Type:    ()I
 *
 * @param env (JNIEnv *) the environment
 * @param frame (struct MethodFrame *)
 */
void JAmiga_java_lang_reflect_Method_getModifiers(JNIEnv *env, struct MethodFrame *frame) {
    struct MethodInfo *method = FindMethodInfo(env, (jobject)frame->locals[0], frame);

    if(method) {
        frame->stack[frame->stackPointer++] = method->flags;
    }
}

/**
 * returns a class that represents the return type of a method
 *
 * Class:   java.lang.reflect.Method
 * Method:  getReturnType
 * Type:    ()Ljava/lang/CLass;
 *
 * @param env (JNIEnv *) the environment
 * @param frame (struct MethodFrame *)
 */
void JAmiga_java_lang_reflect_Method_getReturnType(JNIEnv *env, struct MethodFrame *frame) {
    struct MethodInfo *method = FindMethodInfo(env, (jobject)frame->locals[0], frame);
    jclass retVal = NULL;
    char *type;
    char *help;
    char *copy;
    int i, len;

    if(method) {
        type = method->type;
        while(*type && (*type != ')')) type++;
        if(*type == ')') {
            type++;
            switch(*type) {
                case 'V':
                    retVal = primitiveVoid;
                    break;
                case 'Z':
                    retVal = primitiveBoolean;
                    break;
                case 'B':
                    retVal = primitiveByte;
                    break;
                case 'C':
                    retVal = primitiveChar;
                    break;
                case 'S':
                    retVal = primitiveShort;
                    break;
                case 'I':
                    retVal = primitiveInt;
                    break;
                case 'J':
                    retVal = primitiveLong;
                    break;
                case 'F':
                    retVal = primitiveFloat;
                    break;
                case 'D':
                    retVal = primitiveDouble;
                    break;
                case 'L':
                    type++;
                    help = type;
                    len = 0;
                    while(*help && (*help != ';')) {
                        help++;
                        len++;
                    }
                    copy = OSAllocMemory(len+1);
                    if (copy) {
                        for (i=0; i<len; i++) {
                            copy[i] = type[i];
                        }
                        copy[len] = 0;
                        retVal = (*env)->FindClass(env, copy);
                        OSFreeMemory(copy);
                    }
                    break;
                case '[':
                    len = 0;
                    help = type;
                    while(*help == '[') {
                        help++;
                        len++;
                    }
                    if(*help == 'L') {
                        while(*help && (*help != ';')) {
                            help++;
                            len++;
                        }
                    }
                    len++;

                    copy = OSAllocMemory(len+1);
                    if(copy) {
                        for(i=0; i<len; i++) {
                            copy[i] = type[i];
                        }
                        copy[len] = 0;
                        retVal = (*env)->FindClass(env, copy);
                        OSFreeMemory(copy);
                    }
                    break;
            }

        }
        frame->stack[frame->stackPointer++] = (unsigned long)retVal;
    }
}

/**
 * returns an array that represents a class for each parameter
 *
 * Class:   java.lang.reflect.Method
 * Method:  getParameterTypes
 * Type:    ()[Ljava/lang/Class;
 *
 * @param env (JNIEnv *) the environment
 * @param frame (struct MethodFrame *)
 */
void JAmiga_java_lang_reflect_Method_getParameterTypes(JNIEnv *env, struct MethodFrame *frame) {
    struct MethodInfo *method = FindMethodInfo(env, (jobject)frame->locals[0], frame);
    jclass clazz = (*env)->FindClass(env, "java/lang/Class");
    jobjectArray arr = NULL;
    int i=0, j=0, len=0;
    char *type;
    char *copy;
    char *help;

    if(method) {
        // FIRST, count the parameters
        type = method->type;
        if(*type == '(') type++;
        while(*type && (*type != ')')) {
            switch(*type) {
                case 'Z':
                case 'B':
                case 'C':
                case 'S':
                case 'I':
                case 'J':
                case 'F':
                case 'D':
                    i++;
                    break;
                case 'L':
                    while(*type && (*type != ';')) type++;
                    i++;
                    break;
                case '[':
                    while(*type == '[') type++;
                    if(*type == 'L') {
                        while(*type && (*type != ';')) type++;
                    }
                    i++;
                    break;
            }
            type++;     // was missing: the loop never ended
        }

        // Now, generate an appropriately sized array
        arr = (*env)->NewObjectArray(env, i, clazz, NULL);

        // Now fill the return array
        type = method->type;
        if(*type == '(') type++;
        i = 0;
        while(*type && (*type != ')')) {
            switch(*type) {
                case 'Z':
                    clazz = primitiveBoolean;
                    break;
                case 'B':
                    clazz = primitiveByte;
                    break;
                case 'C':
                    clazz = primitiveChar;
                    break;
                case 'S':
                    clazz = primitiveShort;
                    break;
                case 'I':
                    clazz = primitiveInt;
                    break;
                case 'J':
                    clazz = primitiveLong;
                    break;
                case 'F':
                    clazz = primitiveFloat;
                    break;
                case 'D':
                    clazz = primitiveDouble;
                    break;
                case 'L':
                    type++;
                    help = type;
                    len = 0;
                    while(*help && (*help != ';')) {
                        help++;
                        len++;
                    }
                    copy = OSAllocMemory(len+1);
                    if (copy) {
                        for (j=0; j<len; j++) {
                            copy[j] = type[j];
                        }
                        copy[len] = 0;
                        clazz = (*env)->FindClass(env, copy);
                        OSFreeMemory(copy);
                    }
                    type += len;
                    break;
                case '[':
                    len = 0;
                    help = type;
                    while(*help == '[') {
                        help++;
                        len++;
                    }
                    if(*help == 'L') {
                        while(*help && (*help != ';')) {
                            help++;
                            len++;
                        }
                    }
                    len++;

                    copy = OSAllocMemory(len+1);
                    if(copy) {
                        for(j=0; j<len; j++) {
                            copy[j] = type[j];
                        }
                        copy[len] = 0;
                        clazz = (*env)->FindClass(env, copy);
                        OSFreeMemory(copy);
                    }
                    type += (len-1);
                    break;
            }
            (*env)->SetObjectArrayElement(env, arr, i++, clazz);
            type++;
        }

        frame->stack[frame->stackPointer++] = (unsigned long)arr;
    }
}

/**
 * returns an array that contains all declared exceptions that
 * this method may throw.
 *
 * Class:   java.lang.reflect.Method
 * Method:  getExceptionTypes
 * Type:    ()[Ljava/lang/Class;
 *
 * @param env (JNIEnv *) the environment
 * @param frame (struct MethodFrame *)
 */
void JAmiga_java_lang_reflect_Method_getExceptionTypes(JNIEnv *env, struct MethodFrame *frame) {
    jclass clazz = (*env)->FindClass(env, "java/lang/Class");
    jobjectArray arr = (*env)->NewObjectArray(env, 0, clazz, NULL);

    // COME BACK !!!! (for the time being, assume no exceptions)
    frame->stack[frame->stackPointer++] = (unsigned long)arr;
}

/**
 * Invokes the represented method
 *
 * Class:   java.lang.reflect.Method
 * Method:  invokeNative
 * Type:    (Ljava/lang/Object;[Ljava/lang/Object;Ljava/lang/Class;I)Ljava/lang/Object;
 *
^ * @param env (JNIEnv *) the environment
 * @param frame (struct MethodFrame *)
 */
/* Number of parameters in a method descriptor such as "(I[JLjava/lang/String;)V" */
static int CountParameters(const char *type) {
    int n = 0;

    if(*type == '(') type++;
    while(*type && *type != ')') {
        while(*type == '[') type++;
        if(*type == 'L') {
            while(*type && *type != ';') type++;
        }
        if(*type) type++;
        n++;
    }
    return n;
}

void JAmiga_java_lang_reflect_Method_invokeNative(JNIEnv *env, struct MethodFrame *frame) {
    struct MethodInfo *method = FindMethodInfo(env, (jobject)frame->locals[0], frame);
    jobject obj = (jobject)frame->locals[1];
    jobjectArray arr = (jobjectArray)frame->locals[2];
    jmethodID methodID;
    jvalue *params;
    int size, paramCount;
    char *type;
    jobject retVal = NULL;
    jclass retClazz = NULL;

    if(method) {
        // args may be null for a method without parameters
        size = arr ? (*env)->GetArrayLength(env, arr) : 0;
        if(size != CountParameters(method->type)) {
            jclass iae = (*env)->FindClass(env, "java/lang/IllegalArgumentException");
            if(iae) (*env)->ThrowNew(env, iae, "wrong number of arguments");
            return;
        }
        params = OSAllocMemory(sizeof(jvalue) * (size+1));
        if(params) {
            // Copy parameters over:
            type = method->type;
            if(*type == '(') type++;
            paramCount = 0;
            while(*type && (*type != ')')) {
		if(*type == 'L') {
		    while(*type && (*type != ';')) type++;
		    params[paramCount].l = (*env)->GetObjectArrayElement(env, arr, paramCount);
		}
		else if(*type == '[') {
		    while(*type == '[') type++;
		    if(*type == 'L') {
			while(*type && (*type != ';')) type++;
		    }
		    params[paramCount].l = (*env)->GetObjectArrayElement(env, arr, paramCount);
		}
		else {
		    if(TransferPrimitive(env, paramCount, arr, params, *type) != JNI_OK) {
                        OSFreeMemory(params);
                        return;
                    }
		}

		paramCount++;
                type++;
            }

            // Get return type;
            type = method->type;
            while(*type && (*type != ')')) type++;
            if(*type == ')') type++;

            // call method
            if(method->flags & METHOD_FLAG_STATIC) {
                methodID = (*env)->GetStaticMethodID(env, method->clazz, method->name, method->type);

                switch(*type) {
                    case 'L':
                    case '[':
                        retVal = (*env)->CallStaticObjectMethodA(env, method->clazz, methodID, params);
                        break;
                    case 'V':
                        (*env)->CallStaticVoidMethodA(env, method->clazz, methodID, params);
                        retVal = NULL;   /* invoke() gives null for void methods */
                        break;
                    case 'Z':
                        params[0].z = (*env)->CallStaticBooleanMethodA(env, method->clazz, methodID, params);
                        retClazz = (*env)->FindClass(env, "java/lang/Boolean");
                        methodID = (*env)->GetMethodID(env, retClazz, "<init>", "(Z)V");
                        retVal = (*env)->NewObject(env, retClazz, methodID, params[0].z);
                        break;
                    case 'B':
                        params[0].b = (*env)->CallStaticByteMethodA(env, method->clazz, methodID, params);
                        retClazz = (*env)->FindClass(env, "java/lang/Byte");
                        methodID = (*env)->GetMethodID(env, retClazz, "<init>", "(B)V");
                        retVal = (*env)->NewObject(env, retClazz, methodID, params[0].b);
                        break;
                    case 'C':
                        params[0].c = (*env)->CallStaticCharMethodA(env, method->clazz, methodID, params);
                        retClazz = (*env)->FindClass(env, "java/lang/Character");
                        methodID = (*env)->GetMethodID(env, retClazz, "<init>", "(C)V");
                        retVal = (*env)->NewObject(env, retClazz, methodID, params[0].c);
                        break;
                    case 'S':
                        params[0].s = (*env)->CallStaticShortMethodA(env, method->clazz, methodID, params);
                        retClazz = (*env)->FindClass(env, "java/lang/Short");
                        methodID = (*env)->GetMethodID(env, retClazz, "<init>", "(S)V");
                        retVal = (*env)->NewObject(env, retClazz, methodID, params[0].s);
                        break;
                    case 'I':
                        params[0].i = (*env)->CallStaticIntMethodA(env, method->clazz, methodID, params);
                        retClazz = (*env)->FindClass(env, "java/lang/Integer");
                        methodID = (*env)->GetMethodID(env, retClazz, "<init>", "(I)V");
                        retVal = (*env)->NewObject(env, retClazz, methodID, params[0].i);
                        break;
                    case 'J':
                        params[0].j = (*env)->CallStaticLongMethodA(env, method->clazz, methodID, params);
                        retClazz = (*env)->FindClass(env, "java/lang/Long");
                        methodID = (*env)->GetMethodID(env, retClazz, "<init>", "(J)V");
                        retVal = (*env)->NewObject(env, retClazz, methodID, params[0].j);
                        break;
                    case 'F':
                        params[0].f = (*env)->CallStaticFloatMethodA(env, method->clazz, methodID, params);
                        retClazz = (*env)->FindClass(env, "java/lang/Float");
                        methodID = (*env)->GetMethodID(env, retClazz, "<init>", "(F)V");
                        retVal = (*env)->NewObject(env, retClazz, methodID, params[0].f);
                        break;
                    case 'D':
                        params[0].d = (*env)->CallStaticDoubleMethodA(env, method->clazz, methodID, params);
                        retClazz = (*env)->FindClass(env, "java/lang/Double");
                        methodID = (*env)->GetMethodID(env, retClazz, "<init>", "(D)V");
                        retVal = (*env)->NewObject(env, retClazz, methodID, params[0].d);
                        break;
                }
            }
            else {
                methodID = (*env)->GetMethodID(env, method->clazz, method->name, method->type);

                switch(*type) {
                    case 'L':
                    case '[':
                        retVal = (*env)->CallObjectMethodA(env, obj, methodID, params);
                        break;
                    case 'V':
                        (*env)->CallVoidMethodA(env, obj, methodID, params);
                        retVal = NULL;   /* invoke() gives null for void methods */
                        break;
                    case 'Z':
                        params[0].z = (*env)->CallBooleanMethodA(env, obj, methodID, params);
                        retClazz = (*env)->FindClass(env, "java/lang/Boolean");
                        methodID = (*env)->GetMethodID(env, retClazz, "<init>", "(Z)V");
                        retVal = (*env)->NewObject(env, retClazz, methodID, params[0].z);
                        break;
                    case 'B':
                        params[0].b = (*env)->CallByteMethodA(env, obj, methodID, params);
                        retClazz = (*env)->FindClass(env, "java/lang/Byte");
                        methodID = (*env)->GetMethodID(env, retClazz, "<init>", "(B)V");
                        retVal = (*env)->NewObject(env, retClazz, methodID, params[0].b);
                        break;
                    case 'C':
                        params[0].c = (*env)->CallCharMethodA(env, obj, methodID, params);
                        retClazz = (*env)->FindClass(env, "java/lang/Character");
                        methodID = (*env)->GetMethodID(env, retClazz, "<init>", "(C)V");
                        retVal = (*env)->NewObject(env, retClazz, methodID, params[0].c);
                        break;
                    case 'S':
                        params[0].s = (*env)->CallShortMethodA(env, obj, methodID, params);
                        retClazz = (*env)->FindClass(env, "java/lang/Short");
                        methodID = (*env)->GetMethodID(env, retClazz, "<init>", "(S)V");
                        retVal = (*env)->NewObject(env, retClazz, methodID, params[0].s);
                        break;
                    case 'I':
                        params[0].i = (*env)->CallIntMethodA(env, obj, methodID, params);
                        retClazz = (*env)->FindClass(env, "java/lang/Integer");
                        methodID = (*env)->GetMethodID(env, retClazz, "<init>", "(I)V");
                        retVal = (*env)->NewObject(env, retClazz, methodID, params[0].i);
                        break;
                    case 'J':
                        params[0].j = (*env)->CallLongMethodA(env, obj, methodID, params);
                        retClazz = (*env)->FindClass(env, "java/lang/Long");
                        methodID = (*env)->GetMethodID(env, retClazz, "<init>", "(J)V");
                        retVal = (*env)->NewObject(env, retClazz, methodID, params[0].j);
                        break;
                    case 'F':
                        params[0].f = (*env)->CallFloatMethodA(env, obj, methodID, params);
                        retClazz = (*env)->FindClass(env, "java/lang/Float");
                        methodID = (*env)->GetMethodID(env, retClazz, "<init>", "(F)V");
                        retVal = (*env)->NewObject(env, retClazz, methodID, params[0].f);
                        break;
                    case 'D':
                        params[0].d = (*env)->CallDoubleMethodA(env, obj, methodID, params);
                        retClazz = (*env)->FindClass(env, "java/lang/Double");
                        methodID = (*env)->GetMethodID(env, retClazz, "<init>", "(D)V");
                        retVal = (*env)->NewObject(env, retClazz, methodID, params[0].d);
                        break;
                }
            }

            OSFreeMemory(params);
        }

        frame->stack[frame->stackPointer++] = (unsigned long)retVal;
    }
}


