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
#include "interpreter.h"

/**
 * Obtains the method object as it is defined in the class rep.
 *
 * @param env (JNIEnv *) the environment
 * @param methodObj (jobject) the method object ("this")
 * @param frame (struct MethodFrame *)
 * @return the method
 */
struct MethodInfo *FindMethodInfo(JNIEnv *env, jobject methodObj, struct MethodFrame *frame) {
#ifdef JAMIGA_JDK17
    static struct ReflectMember members = { "java/lang/reflect/Method", "clazz" };
#else
    static struct ReflectMember members = { "java/lang/reflect/Method", "declaringClass" };
#endif
    int slot;
    struct ClassInfo *clInfo = FindReflected(env, methodObj, &members, &slot, frame);

    if(!clInfo) return NULL;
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
        frame->stack[frame->stackPointer++] = method->flags & METHOD_FLAGS_JAVA;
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
                case '[':
                    retVal = JaRequireType(env, ((struct ClassInfo *)GetHeapAddress(NULL, method->clazz))->loader, type);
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
    int i=0;
    char *type;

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
                case '[':
                    clazz = JaRequireType(env, ((struct ClassInfo *)GetHeapAddress(NULL, method->clazz))->loader, type);
                    if(!clazz) return;
                    while(*type == '[') type++;
                    if(*type == 'L') while(*type && (*type != ';')) type++;
                    break;
            }
            (*env)->SetObjectArrayElement(env, arr, i++, clazz);
            type++;
        }

        frame->stack[frame->stackPointer++] = (unsigned long)arr;
    }
}

/*
 * The classes in the throws clause of a method or constructor, NULL (with an
 * exception) if one of them cannot be found.
 */
jobjectArray GetExceptionTypes(JNIEnv *env, struct ClassInfo *clInfo, struct MethodInfo *method) {
    jclass clazz = (*env)->FindClass(env, "java/lang/Class");
    struct ThrowsInfo *info = clInfo->throwsInfo;
    jobjectArray arr;
    int i;

    while(info && (info->name != method->name || info->type != method->type)) info = info->next;
    arr = (*env)->NewObjectArray(env, info ? info->count : 0, clazz, NULL);
    if(!arr || !info) return arr;
    for(i=0; i<info->count; i++) {
        unsigned long refused = osMemRefused;
        int idx = info->classes[i];
        const char *name;

        if(idx <= 0 || idx >= clInfo->constPoolCount || clInfo->constPool[idx].type != CONSTPOOL_TYPE_CLASS) continue;
        idx = ((struct ConstPoolClassContent *)clInfo->constPool[idx].content)->nameIndex;
        if(idx <= 0 || idx >= clInfo->constPoolCount || clInfo->constPool[idx].type != CONSTPOOL_TYPE_UTF8) continue;
        name = (const char *)clInfo->constPool[idx].content;
        clazz = JaFindClass(env, clInfo->loader, name);
        if(!clazz) {
            JaRaiseNoClass(env, name, refused);
            return NULL;
        }
        (*env)->SetObjectArrayElement(env, arr, i, clazz);
    }
    return arr;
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
    struct MethodInfo *method = FindMethodInfo(env, (jobject)frame->locals[0], frame);
    struct ClassInfo *clInfo;

    if(method) {
        clInfo = (struct ClassInfo *)GetHeapAddress(NULL, method->clazz);
        frame->stack[frame->stackPointer++] = (unsigned long)GetExceptionTypes(env, clInfo, method);
    }
}

/**
 * Invokes the represented method
 *
 * Class:   java.lang.reflect.Method
 * Method:  invokeNative
 * Type:    (Ljava/lang/Object;[Ljava/lang/Object;Ljava/lang/Class;I)Ljava/lang/Object;
 *
 * @param env (JNIEnv *) the environment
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

/*
 * As in the JDK, errors of the call itself (receiver, arguments) are thrown
 * as they are, exceptions of the method in an InvocationTargetException.
 */
void JAmiga_java_lang_reflect_Method_invokeNative(JNIEnv *env, struct MethodFrame *frame) {
    struct MethodInfo *method = FindMethodInfo(env, (jobject)frame->locals[0], frame);
    jobject obj = (jobject)frame->locals[1];
    jobjectArray arr = (jobjectArray)frame->locals[2];
    jmethodID methodID = (jmethodID)method;
    jvalue few[8], *params, value;
    int size, paramCount;
    char *type;
    jobject retVal = NULL;

    if(!method) return;

    if(!(method->flags & METHOD_FLAG_STATIC)) {
        if(!obj) {
            RaiseException(env, "java/lang/NullPointerException", NULL);
            return;
        }
        if(!(*env)->IsInstanceOf(env, obj, method->clazz)) {
            RaiseException(env, "java/lang/IllegalArgumentException", "object is not an instance of declaring class");
            return;
        }
    }
    else if(!((*(struct ClassInfo **)method->clazz)->status & CLASS_STATUS_INITIALIZED) &&
            !InitializeClass(env, method->clazz)) return;

    // args may be null for a method without parameters
    size = arr ? (*env)->GetArrayLength(env, arr) : 0;
    if(size != CountParameters(method->type)) {
        RaiseException(env, "java/lang/IllegalArgumentException", "wrong number of arguments");
        return;
    }
    params = size < 8 ? few : OSAllocMemory(sizeof(jvalue) * (size+1));
    if(!params) {
        RaiseException(env, "java/lang/OutOfMemoryError", NULL);
        return;
    }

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
                if(params != few) OSFreeMemory(params);
                if(!(*env)->ExceptionOccurred(env))
                    RaiseException(env, "java/lang/IllegalArgumentException", "argument type mismatch");
                return;
            }
        }

        paramCount++;
        type++;
    }

    // Get return type;
    if(*type == ')') type++;

    // call method
    if(method->flags & METHOD_FLAG_STATIC) {
        jclass clazz = method->clazz;

        switch(*type) {
            case 'L':
            case '[': retVal = (*env)->CallStaticObjectMethodA(env, clazz, methodID, params); break;
            case 'V': (*env)->CallStaticVoidMethodA(env, clazz, methodID, params); break;
            case 'Z': value.z = (*env)->CallStaticBooleanMethodA(env, clazz, methodID, params); break;
            case 'B': value.b = (*env)->CallStaticByteMethodA(env, clazz, methodID, params); break;
            case 'C': value.c = (*env)->CallStaticCharMethodA(env, clazz, methodID, params); break;
            case 'S': value.s = (*env)->CallStaticShortMethodA(env, clazz, methodID, params); break;
            case 'I': value.i = (*env)->CallStaticIntMethodA(env, clazz, methodID, params); break;
            case 'J': value.j = (*env)->CallStaticLongMethodA(env, clazz, methodID, params); break;
            case 'F': value.f = (*env)->CallStaticFloatMethodA(env, clazz, methodID, params); break;
            case 'D': value.d = (*env)->CallStaticDoubleMethodA(env, clazz, methodID, params); break;
        }
    }
    else {
        switch(*type) {
            case 'L':
            case '[': retVal = (*env)->CallObjectMethodA(env, obj, methodID, params); break;
            case 'V': (*env)->CallVoidMethodA(env, obj, methodID, params); break;
            case 'Z': value.z = (*env)->CallBooleanMethodA(env, obj, methodID, params); break;
            case 'B': value.b = (*env)->CallByteMethodA(env, obj, methodID, params); break;
            case 'C': value.c = (*env)->CallCharMethodA(env, obj, methodID, params); break;
            case 'S': value.s = (*env)->CallShortMethodA(env, obj, methodID, params); break;
            case 'I': value.i = (*env)->CallIntMethodA(env, obj, methodID, params); break;
            case 'J': value.j = (*env)->CallLongMethodA(env, obj, methodID, params); break;
            case 'F': value.f = (*env)->CallFloatMethodA(env, obj, methodID, params); break;
            case 'D': value.d = (*env)->CallDoubleMethodA(env, obj, methodID, params); break;
        }
    }

    if(params != few) OSFreeMemory(params);
    if(WrapTargetException(env, frame)) return;

    // (null for void methods)
    if(*type != 'L' && *type != '[' && *type != 'V') retVal = BoxPrimitive(env, *type, &value);
    frame->stack[frame->stackPointer++] = (unsigned long)retVal;
}
