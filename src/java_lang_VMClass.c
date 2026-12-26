/*
 * File:    java-lang/java_lang_Class.c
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
 * implementation of native methods of the java.lang.VMClass class
 */

#include <string.h>
#include "config.h"
#include "natives.h"
#include "jnienv.h"
#include "class.h"
#include "gc.h"

/**
 * Checks, if a certain object is an instance of a certain class
 *
 * Class:   java.lang.VMClass
 * Method:  isInstance
 * Type:    (Ljava/lang/Class;Ljava/lang/Object;)Z
 * STATIC METHOD
 *
 * @param env (JNIEnv *) the environment
 * @param frame (struct MethodFrame *)
 */
void JAmiga_java_lang_VMClass_isInstance(JNIEnv *env, struct MethodFrame *frame) {
    jclass klass = (jclass)frame->locals[0];
    jobject obj = (jobject)frame->locals[1];

    frame->stack[frame->stackPointer++] = (*env)->IsInstanceOf(env, obj, klass);
}

/**
 * Checks, if instances of one class can be cast into another class
 *
 * Class:   java.lang.VMClass
 * Method:  isAssignableFrom
 * Type:    (Ljava/lang/Class;Ljava/lang/Class;)Z
 * STATICMETHOD
 *
 * @param env (JNIEnv *) the environment
 * @param frame (struct MethodFrame *)
 */
void JAmiga_java_lang_VMClass_isAssignableFrom(JNIEnv *env, struct MethodFrame *frame) {
    jclass klass = (jclass)frame->locals[0];
    jclass c = (jclass)frame->locals[1];

    frame->stack[frame->stackPointer++] = (*env)->IsAssignableFrom(env, c, klass);
}

/**
 * Checks, if class is an interface class
 *
 * Class:   java.lang.VMClass
 * Method:  isInterface
 * Type:    (Ljava/lang/Class;)Z
 * STATICMETHOD
 *
 * @param env (JNIEnv *) the environment
 * @param frame (struct MethodFrame *)
 */
void JAmiga_java_lang_VMClass_isInterface(JNIEnv *env, struct MethodFrame *frame) {
    JavaVM *vm = (JavaVM *)(*env)->reserved0;
    jclass cls = (jclass)frame->locals[0];
    struct ClassInfo *clInfo = (struct ClassInfo *)GetHeapAddress(*vm, (HEAPHANDLE)cls);

    frame->stack[frame->stackPointer++] = ((clInfo->accessFlags & CLASS_FLAG_INTERFACE)?JNI_TRUE:JNI_FALSE);
}

/**
 * Checks, if class is a primitive class
 *
 * Class:   java.lang.VMClass
 * Method:  isPrimitive
 * Type:    (Ljava/lang/Class;)Z
 * STATICMETHOD
 *
 * @param env (JNIEnv *) the environment
 * @param frame (struct MethodFrame *)
 */
void JAmiga_java_lang_VMClass_isPrimitive(JNIEnv *env, struct MethodFrame *frame) {
    JavaVM *vm = (JavaVM *)(*env)->reserved0;
    jclass cls = (jclass)frame->locals[0];
    struct ClassInfo *clInfo = (struct ClassInfo *)GetHeapAddress(*vm, (HEAPHANDLE)cls);

    frame->stack[frame->stackPointer++] = ((clInfo->accessFlags & CLASS_FLAG_PRIMITIVE)?JNI_TRUE:JNI_FALSE);
}

/**
 * Returns the name of a class
 *
 * Class:   java.lang.VMClass
 * Method:  getName
 * Type:    (Ljava/lang/Class;)Ljava/lang/String;
 *
 * @param env (JNIEnv *) the environment
 * @param frame (struct MethodFrame *)
 */
void JAmiga_java_lang_VMClass_getName(JNIEnv *env, struct MethodFrame *frame) {
    JavaVM *vm = (JavaVM *)(*env)->reserved0;
    jclass cls = (jclass)frame->locals[0];
    struct ClassInfo *clInfo = (struct ClassInfo *)GetHeapAddress(*vm, (HEAPHANDLE)cls);
    // "java/util/Map$Entry" -> "java.util.Map$Entry" in C: before, two
    // calls of String.replace() in Java made every getName() cost several
    // thousand byte codes (reflection calls it for every Field.hashCode()).
    // Inner classes keep their '$', as in Java.
    char buf[128], *name = buf;
    const char *src = (const char *)clInfo->className;
    int len = strlen(src), i;
    jstring str;

    if(len >= (int)sizeof(buf)) name = OSAllocMemory(len + 1);
    if(!name) {
        frame->stack[frame->stackPointer++] = 0;
        return;
    }
    for(i = 0; i <= len; i++) name[i] = (src[i] == '/') ? '.' : src[i];
    str = (*env)->NewStringUTF(env, name);
    if(name != buf) OSFreeMemory(name);

    frame->stack[frame->stackPointer++] = (unsigned long)str;
}

/**
 * Returns the superclass of a given class
 *
 * Class:   java.lang.VMClass
 * Method:  getSuperclass
 * Type:    (Ljava/lang/Class;)Ljava/lang/Class;
 *
 * @param env (JNIEnv *) the environment
 * @param frame (struct MethodFrame *)
 */
void JAmiga_java_lang_VMClass_getSuperclass(JNIEnv *env, struct MethodFrame *frame) {
    JavaVM *vm = (JavaVM *)(*env)->reserved0;
    jclass cls = (jclass)frame->locals[0];
    struct ClassInfo *clInfo = (struct ClassInfo *)GetHeapAddress(*vm, (HEAPHANDLE)cls);

    // An interface has none (in its class file it is Object)
    frame->stack[frame->stackPointer++] = (clInfo->accessFlags & CLASS_FLAG_INTERFACE) ? 0 : (unsigned long)clInfo->superClass;
}

/**
 * returns an array of classes containing all interfaces that
 * a given class implements
 *
 * Class:   java.lang.VMClass
 * Method:  getInterfaces
 * Type:    (Ljava/lang/Class;)[Ljava/lang/Class;
 * STATICMETHOD
 *
 * @param env (JNIEnv *) the environment
 * @param frame (struct MethodFrame *)
 */
void JAmiga_java_lang_VMClass_getInterfaces(JNIEnv *env, struct MethodFrame *frame) {
    JavaVM *vm = (JavaVM *)(*env)->reserved0;
    jclass cls = (jclass)frame->locals[0];
    struct ClassInfo *clInfo = (struct ClassInfo *)GetHeapAddress(*vm, (HEAPHANDLE)cls);
    jclass clCls = (*env)->FindClass(env, "java/lang/Class");
    jobjectArray arr = (*env)->NewObjectArray(env, clInfo->interfaceCount, clCls, NULL);
    int i;

    for(i=0; i<clInfo->interfaceCount; i++) {
        (*env)->SetObjectArrayElement(env, arr, i, clInfo->interfaces[i]);
    }

    frame->stack[frame->stackPointer++] = (unsigned long)arr;
}

/**
 * Returns the component type of arrays
 *
 * Class:   java.lang.VMClass
 * Method:  getComponentType
 * Type:    (Ljava/lang/Class;)Ljava/lang/Class;
 * STATICMETHOD
 *
 * @param env (JNIEnv *) the environment
 * @param frame (struct MethodFrame *)
 */
void JAmiga_java_lang_VMClass_getComponentType(JNIEnv *env, struct MethodFrame *frame) {
    JavaVM *vm = (JavaVM *)(*env)->reserved0;
    jclass cls = (jclass)frame->locals[0];
    struct ClassInfo *clInfo = (struct ClassInfo *)GetHeapAddress(*vm, (HEAPHANDLE)cls);
    char *subtype;
    int i, len;
    jclass retVal = NULL;

    if (clInfo->accessFlags & CLASS_FLAG_ARRAY) {
        switch (clInfo->className[1]) {
            case '[':
                retVal = (*env)->FindClass(env, &clInfo->className[1]);
                break;

            case 'L':
                // "[Ljava/lang/Object;" -> "java/lang/Object"
                subtype = &clInfo->className[2];
                len = 0;
                while (*subtype && (*subtype != ';')) {
                    len++;
                    subtype++;
                }
                subtype = OSAllocMemory(len+2);
                if(subtype) {
                    for (i=0; i<len; i++) subtype[i] = clInfo->className[i+2];
                    subtype[len] = 0;
                    retVal = (*env)->FindClass(env, subtype);
                    OSFreeMemory(subtype);
                }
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
        }

        frame->stack[frame->stackPointer++] = (unsigned long)retVal;
    }
    else
        frame->stack[frame->stackPointer++] = (unsigned long)NULL;
}

/**
 * This method returns a class's modifiers
 *
 * Class:   java.lang.VMClass
 * Method:  getModifiers
 * Type:    (Ljava/lang/Class;)I
 * STATICMETHOD
 *
 * @param env (JNIEnv *) the environment
 * @param frame (struct MethodFrame *)
 */
void JAmiga_java_lang_VMClass_getModifiers(JNIEnv *env, struct MethodFrame *frame) {
    JavaVM *vm = (JavaVM *)(*env)->reserved0;
    jclass cls = (jclass)frame->locals[0];
    struct ClassInfo *clInfo = (struct ClassInfo *)GetHeapAddress(*vm, (HEAPHANDLE)cls);

    frame->stack[frame->stackPointer++] = (unsigned long)(clInfo->accessFlags & (~(CLASS_FLAG_ARRAY | CLASS_FLAG_PRIMITIVE)));
}

/**
 * This method returns a declaring class of an inner class
 *
 * Class:   java.lang.VMClass
 * Method:  getDeclaringClass
 * Type:    (Ljava/lang/Class;)Ljava/lang/Class;
 * STATICMETHOD
 *
 * @param env (JNIEnv *) the environment
 * @param frame (struct MethodFrame *)
 */
void JAmiga_java_lang_VMClass_getDeclaringClass(JNIEnv *env, struct MethodFrame *frame) {
    frame->stack[frame->stackPointer++] = 0;
    // COME BACK !!!!
}

/**
 * Returns a list of all inner classes
 *
 * Class:   java.lang.VMClass
 * Method:  getDeclaredClasses
 * Type:    (Ljava/lang/Class;)[Ljava/lang/Class;
 * STATICMETHOD
 *
 * @param env (JNIEnv *) the environment
 * @param frame (struct MethodFrame *)
 */
void JAmiga_java_lang_VMClass_getDeclaredClasses(JNIEnv *env, struct MethodFrame *frame) {
    jclass clCls = (*env)->FindClass(env, "java/lang/Class");
    jobjectArray arr = (*env)->NewObjectArray(env, 0, clCls, NULL);
    // COME BACK !!!! (fill array)

    frame->stack[frame->stackPointer++] = (unsigned long)arr;
}

/**
 * Returns a list of all fields that are defined by this particular class
 *
 * Class:   java.lang.VMCLass
 * Method:  getDeclaredFields
 * Type:    (Ljava/lang/Class;Z)[Ljava/lang/reflect/Field;
 * STATICMETHOD
 *
 * @param env (JNIEnv *) the environment
 * @param frame (struct MethodFrame *)
 */
void JAmiga_java_lang_VMClass_getDeclaredFields(JNIEnv *env, struct MethodFrame *frame) {
    JavaVM *vm = (JavaVM *)(*env)->reserved0;
    jclass cls = (jclass)frame->locals[0];
    jboolean publicOnly = (jboolean)frame->locals[1];
    struct ClassInfo *clInfo = (struct ClassInfo *)GetHeapAddress(*vm, (HEAPHANDLE)cls);
    jclass fldCls = (*env)->FindClass(env, "java/lang/reflect/Field");
    jobjectArray arr;
    jobject fldObj;
    jstring nameStr;
    jmethodID methodID = (*env)->GetMethodID(env, fldCls, "<init>", "(Ljava/lang/Class;Ljava/lang/String;I)V");
    int count=0, i;

    // Count the required number first
    for (i=0; i<clInfo->instanceVarCount; i++) {
        if((clInfo->instanceVars[i].flags & FIELD_FLAG_PUBLIC) || (publicOnly == JNI_FALSE)) count++;
    }
    for (i=0; i<clInfo->classVarCount; i++) {
        if((clInfo->classVars[i].flags & FIELD_FLAG_PUBLIC) || (publicOnly == JNI_FALSE)) count++;
    }

    // now reserve appropriately sized array
    arr = (*env)->NewObjectArray(env, count, fldCls, NULL);

    // Finally, fill array:
    count = 0;
    for (i=0; i<clInfo->instanceVarCount; i++) {
        if((clInfo->instanceVars[i].flags & FIELD_FLAG_PUBLIC) || (publicOnly == JNI_FALSE)) {
            // create new field object
            nameStr = (*env)->NewStringUTF(env, clInfo->instanceVars[i].name);
            fldObj = (*env)->NewObject(env, fldCls, methodID, cls, nameStr, i);
            (*env)->SetObjectArrayElement(env, arr, count, fldObj);
            count++;
        }
    }
    for (i=0; i<clInfo->classVarCount; i++) {
        if((clInfo->classVars[i].flags & FIELD_FLAG_PUBLIC) || (publicOnly == JNI_FALSE)) {
            // Create new field object
            nameStr = (*env)->NewStringUTF(env, clInfo->classVars[i].name);
            fldObj = (*env)->NewObject(env, fldCls, methodID, cls, nameStr, -i-1);
            (*env)->SetObjectArrayElement(env, arr, count, fldObj);
            count++;
        }
    }

    // Return the array
    frame->stack[frame->stackPointer++] = (unsigned long)arr;
}

/**
 * This method returns an array containing methods that are declared
 * by this class.
 *
 * Class:   java.lang.VMClass
 * Method:  getDeclaredMethods
 * Type:    (Ljava/lang/Class;Z)[Ljava/lang/reflect/Method;
 * STATICMETHOD
 *
 * @param env (JNIEnv *) the environment
 * @param frame (struct MethodFrame *)
 */
void JAmiga_java_lang_VMClass_getDeclaredMethods(JNIEnv *env, struct MethodFrame *frame) {
    JavaVM *vm = (JavaVM *)(*env)->reserved0;
    jclass cls = (jclass)frame->locals[0];
    jboolean publicOnly = (jboolean)frame->locals[1];
    struct ClassInfo *clInfo = (struct ClassInfo *)GetHeapAddress(*vm, (HEAPHANDLE)cls);
    jclass mthCls = (*env)->FindClass(env, "java/lang/reflect/Method");
    jobjectArray arr;
    jobject mthObj;
    jstring nameStr;
    jmethodID methodID = (*env)->GetMethodID(env, mthCls, "<init>", "(Ljava/lang/Class;Ljava/lang/String;I)V");
    int count=0, i;

    // First, count the required number
    for(i=0; i<clInfo->methodCount; i++) {
        if(((clInfo->methods[i].flags & METHOD_FLAG_PUBLIC) || (publicOnly == JNI_FALSE)) && (clInfo->methods[i].name[0] != '<')) count++;
    }

    // Now reserve the appropriately sized array
    arr = (*env)->NewObjectArray(env, count, mthCls, NULL);

    // Fill the array
    count = 0;
    for(i=0; i<clInfo->methodCount; i++) {
        if(((clInfo->methods[i].flags & METHOD_FLAG_PUBLIC) || (publicOnly == JNI_FALSE)) && (clInfo->methods[i].name[0] != '<')) {
            // Create new method object
            nameStr = (*env)->NewStringUTF(env, clInfo->methods[i].name);
            mthObj = (*env)->NewObject(env, mthCls, methodID, cls, nameStr, i);
            (*env)->SetObjectArrayElement(env, arr, count, mthObj);
            count++;
        }
    }

    // Return the array
    frame->stack[frame->stackPointer++] = (unsigned long)arr;
}

/**
 * I was finally sick of recoding the same crap over and over again
 *
 * @param env (JNIEnv *) the environment
 * @param descriptor (char *)
 * @return a class object representing the descriptor content
 */
jclass FindClassFromDescriptor(JNIEnv *env, char *descriptor) {
    int i, len=0;
    char *copy = NULL;
    jclass retVal = NULL;

    if (descriptor[0] == '[') {
        copy = descriptor;
        while(*copy == '[') {
            copy++;
            len++;
        }
        if (*copy == 'L') {
            while(*copy && (*copy != ';')) {
                len++;
                copy++;
            }

        }
        len++;

        copy = OSAllocMemory(len+1);
        if(copy) {
            for(i=0; i<len; i++) {
                copy[i] = descriptor[i];
            }
            copy[len] = 0;
        }
    }
    else if(*descriptor == 'L') {
        copy = descriptor;
        copy++;
        while(*copy && (*copy != ';')) {
            copy++;
            len++;
        }

        copy = OSAllocMemory(len+1);
        if(copy) {
            for(i=0; i<len; i++) copy[i] = descriptor[i+1];
            copy[len] = 0;
        }
    }

    if(copy) {
        retVal = (*env)->FindClass(env, copy);
        if(!retVal && (*copy == '[')) {
            retVal = (*env)->FindClass(env, copy);
        }
        else {
            OSFreeMemory(copy);
            // Attention, this is a MEMORY LEAK !!!!! COME BACK !!!!
        }
    }

    return retVal;
}

/**
 * Returns a list containing all constructors that are declared by this
 * class
 *
 * Class:   java.lang.VMClass
 * Method:  getDeclaredConstructors
 * Type:    (Ljava/lang/Class;Z)[Ljava/lang/reflect/Constructor;
 * STATICMETHOD
 *
 * @param env (JNIEnv *) the environment
 * @param frame (struct MethodFrame *)
 */
void JAmiga_java_lang_VMClass_getDeclaredConstructors(JNIEnv *env, struct MethodFrame *frame) {
JavaVM *vm = (JavaVM *)(*env)->reserved0;
jclass cls = (jclass)frame->locals[0];
jboolean publicOnly = (jboolean)frame->locals[1];
struct ClassInfo *clInfo = (struct ClassInfo *)GetHeapAddress(*vm, (HEAPHANDLE)cls);
    jclass conCls = (*env)->FindClass(env, "java/lang/reflect/Constructor");
    jclass clCls = (*env)->FindClass(env, "java/lang/Class");
    jobjectArray arr;
    jobjectArray paramArr;
    jobject conObj;
    jobject paramObj;
    jmethodID methodID = (*env)->GetMethodID(env, conCls, "<init>", "(Ljava/lang/Class;I)V");
    jfieldID fieldID = (*env)->GetFieldID(env, conCls, "parameterTypes", "[Ljava/lang/Class;");
    int count=0, i, params;
    char *param;

    // First, count the required number
    for(i=0; i<clInfo->methodCount; i++) {
        if(((clInfo->methods[i].flags & METHOD_FLAG_PUBLIC) || (publicOnly == JNI_FALSE)) && (!strcmp(clInfo->methods[i].name, "<init>"))) count++;
    }

    // Now reserve the appropriately sized array
    arr = (*env)->NewObjectArray(env, count, conCls, NULL);

    // Fill the array
    count = 0;
    for(i=0; i<clInfo->methodCount; i++) {
        if(((clInfo->methods[i].flags & METHOD_FLAG_PUBLIC) || (publicOnly == JNI_FALSE)) && (!strcmp(clInfo->methods[i].name, "<init>"))) {
            // Create new method object
            conObj = (*env)->NewObject(env, conCls, methodID, cls, i);
            // Set the parameterTypes variable:
            params = 0;
            param = clInfo->methods[i].type;
            if(*param == '(') param++;
            while(*param && (*param != ')')) {
                switch(*param) {
                    case 'Z':
                    case 'B':
                    case 'C':
                    case 'S':
                    case 'I':
                    case 'J':
                    case 'F':
                    case 'D':
                        params++;
                        break;
                    case 'L':
                        while(*param && (*param != ';')) param++;
                        params++;
                        break;
                    case '[':
                        while(*param == '[') param++;
                        if(*param == 'L') {
                            while(*param && (*param != ';')) param++;
                        }
                        params++;
                        break;
                }
                param++;
            }

            paramArr = (*env)->NewObjectArray(env, params, clCls, NULL);
            params = 0;
            param = clInfo->methods[i].type;
            if(*param == '(') param++;
            while(*param && (*param != ')')) {
                paramObj = NULL;
                switch(*param) {
                    case 'Z':
                        paramObj = primitiveBoolean;
                        break;
                    case 'B':
                        paramObj = primitiveByte;
                        break;
                    case 'C':
                        paramObj = primitiveChar;
                        break;
                    case 'S':
                        paramObj = primitiveShort;
                        break;
                    case 'I':
                        paramObj = primitiveInt;
                        break;
                    case 'J':
                        paramObj = primitiveLong;
                        break;
                    case 'F':
                        paramObj = primitiveFloat;
                        break;
                    case 'D':
                        paramObj = primitiveDouble;
                        break;
                    case 'L':
                    case '[':
                        paramObj = FindClassFromDescriptor(env, param);
                        while(*param == '[') param++;
                        if(*param == 'L') {
                            while(*param && (*param != ';')) param++;
                        }
                        break;
                }
                if(paramObj) {
                    (*env)->SetObjectArrayElement(env, paramArr, params++, paramObj);
                }

                param++;
            }
            (*env)->SetObjectField(env, conObj, fieldID, paramArr);
            (*env)->SetObjectArrayElement(env, arr, count, conObj);
            count++;
        }
    }

    // Return the array
    frame->stack[frame->stackPointer++] = (unsigned long)arr;
}

/**
 * This method returns the classloader for a given class.
 *
 * Class:   java.lang.VMClass
 * Method:  getClassLoader
 * Type:    (Ljava/lang/Class;)Ljava/lang/ClassLoader;
 * STATICMETHOD
 *
 * @param env (JNIEnv *) the environment
 * @param frame (struct MethodFrame *)
 */
void JAmiga_java_lang_VMClass_getClassLoader(JNIEnv *env, struct MethodFrame *frame) {
    JavaVM *vm = (JavaVM *)(*env)->reserved0;
    jclass cls = (jclass)frame->locals[0];
    struct ClassInfo *clInfo = (struct ClassInfo *)GetHeapAddress(*vm, (HEAPHANDLE)cls);
    jobject loader = clInfo ? (jobject)clInfo->loader : NULL;

    // Application classes (see MarkAppClass in jnienv.c) answer with the
    // system class loader, as on other VMs
    if(!loader && clInfo && (clInfo->status & CLASS_STATUS_APPCLASS)) {
        jclass clCls = (*env)->FindClass(env, "java/lang/ClassLoader");
        jmethodID mid = clCls ? (*env)->GetStaticMethodID(env, clCls, "getSystemClassLoader", "()Ljava/lang/ClassLoader;") : NULL;
        if(mid) {
            // Not kept in clInfo->loader: classes are looked up by name
            // and loader, and these stay boot loader classes to the VM
            loader = (*env)->CallStaticObjectMethod(env, clCls, mid);
            if((*env)->ExceptionOccurred(env)) loader = NULL;
        }
    }
    frame->stack[frame->stackPointer++] = (unsigned long)loader;
}

/**
 * Loads a class by a given name
 *
 * Class:   java.lang.VMClass
 * Method:  forName
 * Type:    (Ljava/lang/String;)Ljava/lang/Class;
 * STATICMETHOD
 *
 * @param env (JNIEnv *) the environment
 * @param frame (struct MethodFrame *)
 */
void JAmiga_java_lang_VMClass_forName(JNIEnv *env, struct MethodFrame *frame) {
    jstring clName = (jstring)frame->locals[0];
    const char *name = (*env)->GetStringUTFChars(env, clName, NULL);
    int len = (*env)->GetStringUTFLength(env, clName);
    char *copy = OSAllocMemory(len+1);
    int i, count=0;
    jclass retVal = NULL;

    if(copy) {
        for (i=0; i<len; i++) copy[i] = name[i];
        copy[len] = 0;

        // First, replace all '.' with '/'
        for(i=0; i<len; i++) {
            if(copy[i] == '.') {
                copy[i] = '/';
                count++;
            }
        }

        do {
            retVal = (*env)->FindClass(env, copy);

            for(i=len-1; i>=0; i--) {
                if(copy[i] == '/') {
                    copy[i] = '$';
                    break;
                }
            }
            count--;

        } while(!retVal && (count>=0));
        OSFreeMemory(copy);
    }
    (*env)->ReleaseStringUTFChars(env, clName, name);

    // return result
    frame->stack[frame->stackPointer++] = (unsigned long)retVal;
}

/**
 * Checks, if class is an array class
 *
 * Class:   java.lang.VMClass
 * Method:  isArray
 * Type:    (Ljava/lang/Class;)Z
 * STATICMETHOD
 *
 * @param env (JNIEnv *) the environment
 * @param frame (struct MethodFrame *)
 */
void JAmiga_java_lang_VMClass_isArray(JNIEnv *env, struct MethodFrame *frame) {
    JavaVM *vm = (JavaVM *)(*env)->reserved0;
    jclass cls = (jclass)frame->locals[0];
    struct ClassInfo *clInfo = (struct ClassInfo *)GetHeapAddress(*vm, (HEAPHANDLE)cls);

    frame->stack[frame->stackPointer++] = ((clInfo->accessFlags & CLASS_FLAG_ARRAY)?JNI_TRUE:JNI_FALSE);
}

/**
 * Triggers the class initialization
 *
 * Class:   java.lang.VMClass
 * Method:  initialize
 * Type:    (Ljava/lang/Class;)V
 * STATICMETHOD
 *
 * @param env (JNIEnv *) the environment
 * @param frame (struct MethodFrame *)
 */
void JAmiga_java_lang_VMClass_initialize(JNIEnv *env, struct MethodFrame *frame) {
    JavaVM *vm = (JavaVM *)(*env)->reserved0;
    jclass cls = (jclass)frame->locals[0];
    struct ClassInfo *clInfo = (struct ClassInfo *)GetHeapAddress(*vm, (HEAPHANDLE)cls);

    if(!(clInfo->status & CLASS_STATUS_INITIALIZED)) {
        InitializeClass(env, cls);
    }
}

/**
 * Loads an array class
 *
 * Class:   java.lang.VMClass
 * Method:  loadArrayClass
 * Type:    (Ljava/lang/String;Ljava/lang/ClassLoader;)Ljava/lang/Class;
 * STATICMETHOD
 *
 * @param env (JNIEnv *) the environment
 * @param frame (struct MethodFrame *)
 */
void JAmiga_java_lang_VMClass_loadArrayClass(JNIEnv *env, struct MethodFrame *frame) {
    JavaVM *vm = (JavaVM *)(*env)->reserved0;
    jstring name = (jstring)frame->locals[0];
    jobject loader = (jobject)frame->locals[1];
    struct ClassInfo *clInfo;
    jclass retVal;

    char *className = (char *)((*env)->GetStringUTFChars(env, name, NULL));
    char *help = className;

    printf(">>>Loading array class: %s\n", className);
    while(*help) {
        if(*help == '.') *help = '/';
        help++;
    }

    retVal = (*env)->FindClass(env, className);

    (*env)->ReleaseStringUTFChars(env, name, className);

    if(loader) {
        clInfo = (struct ClassInfo *)GetHeapAddress(*vm, (HEAPHANDLE)retVal);
        if(!clInfo->loader) clInfo->loader = loader;
    }

    frame->stack[frame->stackPointer++] = (unsigned long)retVal;
}

/**
 * Throws a checked exception
 *
 * Class:   java.lang.VMClass
 * Method:  throwException
 * Type:    (Ljava/lang/Throwable;)V
 * STATICMETHOD
 *
 * @param env (JNIEnv *) the environment
 * @param frame (struct MethodFrame *)
 */
void JAmiga_java_lang_VMClass_throwException(JNIEnv *env, struct MethodFrame *frame) {
    jthrowable exc = (jthrowable)frame->locals[0];

    (*env)->Throw(env, exc);
}





