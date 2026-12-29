/*
 * File:    src/java_lang_VMClassLoader.c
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
 * Implementation of native methods in the class
 * java.lang.VMClassLoader
 */

#include <string.h>
#include "config.h"
#include "java_lang_VMClassLoader.h"
#include "natives.h"
#include "jnienv.h"
#include "interpreter.h"

/**
 * Defines a new class from a byte array
 *
 * Class:   java.lang.VMClassLoader
 * Method:  defineClass
 * Type:    (Ljava/lang/ClassLoader;Ljava/lang/String;[BII)Ljava/lang/Class;
 * STATICMETHOD
 *
 * @param env (JNIEnv *) the environment
 * @param frame (struct MethodFrame *)
 */
void JAmiga_java_lang_VMClassLoader_defineClass(JNIEnv *env, struct MethodFrame *frame) {
    jobject loader = (jobject)frame->locals[0];
    jstring name = (jstring)frame->locals[1];
    jbyteArray arr = (jbyteArray)frame->locals[2];
    jint offset = frame->locals[3];
    jint len = frame->locals[4];
    jbyte *content = (*env)->GetByteArrayElements(env, arr, NULL);
    // (the name may be null; the one in the class file counts)
    char *className = name ? (char *)(*env)->GetStringUTFChars(env, name, NULL) : NULL;
    unsigned long refused = osMemRefused;
    int i;
    jclass retVal = NULL;

    //replace all dots with /es
    for(i=0; className && className[i]; i++) if(className[i] == '.') className[i] = '/';

    // define class
    if(content) retVal = loadClass(env, className ? className : "", loader, &content[offset], len);
    (*env)->ReleaseByteArrayElements(env, arr, content, 0);
    if(!retVal && !(*env)->ExceptionOccurred(env)) {
        if(osMemRefused != refused) RaiseException(env, "java/lang/OutOfMemoryError", NULL);
        else JaRaiseNoClass(env, className ? className : "?", refused);
    }
    if(className) (*env)->ReleaseStringUTFChars(env, name, className);

    frame->stack[frame->stackPointer++] = (unsigned long)retVal;
}

/**
 * Helper to resolve a class
 * (unnecessary, as the VM will handle this
 *
 * Class:   java.lang.VMClassLoader
 * Method:  resolveClass
 * Type:    (Ljava/lang/Class;)V
 * STATICMETHOD
 *
 * @param env (JNIEnv *) the environment
 * @param frame (struct MethodFrame *)
 */
void JAmiga_java_lang_VMClassLoader_resolveClass(JNIEnv *env, struct MethodFrame *frame) {
    // do nothing, intentionally
    return;
}

/**
 * Returns a primitive class
 *
 * Class:   java.lang.VMClassLoader
 * Method:  getPrimitiveClass
 * Type:    (Ljava/lang/String;)Ljava/lang/Class;
 * STATICMETHOD
 *
 * @param env (JNIEnv *) the environment
 * @param frame (struct MethodFrame *)
 */
void JAmiga_java_lang_VMClassLoader_getPrimitiveClass(JNIEnv *env, struct MethodFrame *frame) {
    jstring name = (jstring)frame->locals[0];
    const char *content = (*env)->GetStringUTFChars(env, name, NULL);
    jclass retVal = NULL;
    int keepChar = 0;

    if(!strcmp(content, "boolean")) retVal = primitiveBoolean;
    else if(!strcmp(content, "byte")) retVal = primitiveByte;
    else if(!strcmp(content, "char")) retVal = primitiveChar;
    else if(!strcmp(content, "double")) retVal = primitiveDouble;
    else if(!strcmp(content, "float")) retVal = primitiveFloat;
    else if(!strcmp(content, "int")) retVal = primitiveInt;
    else if(!strcmp(content, "long")) retVal = primitiveLong;
    else if(!strcmp(content, "void")) retVal = primitiveVoid;
    else {
        retVal = (*env)->FindClass(env, content);
    }

    if(!keepChar) {
        (*env)->ReleaseStringUTFChars(env, name, content);
    }

    // return class
    frame->stack[frame->stackPointer++] = (unsigned long)retVal;
}




char *jamigaAssertions = NULL;

/**
 * The options -ea, -da, -esa and -dsa of the command line (see AddAssertion()
 * in main.c), null if there are none
 *
 * Class:   java.lang.VMClassLoader
 * Method:  assertionOptions
 * Type:    ()Ljava/lang/String;
 * STATICMETHOD
 *
 * @param env (JNIEnv *) the environment
 * @param frame (struct MethodFrame *)
 */
void JAmiga_java_lang_VMClassLoader_assertionOptions(JNIEnv *env, struct MethodFrame *frame) {
    jstring retVal = jamigaAssertions ? (*env)->NewStringUTF(env, jamigaAssertions) : NULL;
    frame->stack[frame->stackPointer++] = (unsigned long)retVal;
}

/**
 * Reads a resource from the class path (the boot class path is the whole
 * class path in JAmiga). Used for ClassLoader.getResource() URLs, see
 * gnu.java.net.protocol.jres.Handler.
 *
 * Class:   de.jamiga.io.Resources
 * Method:  read
 * Type:    (Ljava/lang/String;)[B
 * STATICMETHOD
 *
 * @param env (JNIEnv *) the environment
 * @param frame (struct MethodFrame *)
 */
void JAmiga_de_jamiga_io_Resources_read(JNIEnv *env, struct MethodFrame *frame) {
    jstring name = (jstring)frame->locals[0];
    const char *content;
    jbyteArray retVal = NULL;

    if(name) {
        content = (*env)->GetStringUTFChars(env, name, NULL);
        if(content) {
            retVal = JaReadResource(env, content);
            (*env)->ReleaseStringUTFChars(env, name, content);
        }
    }
    frame->stack[frame->stackPointer++] = (unsigned long)retVal;
}
