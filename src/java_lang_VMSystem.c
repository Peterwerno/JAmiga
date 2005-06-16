/*
 * File:    src/java_lang_VMSystem.c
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
 * This file implements the native methods of the
 * java.lang.VMSystem class
 */

#include "config.h"
#include "natives.h"
#include "java_lang_VMSystem.h"
#include "interpreter.h"
#include "gc.h"
#include <stdlib.h>

/**
 * This method copies the contents of one array to another array
 *
 * Class:   java.lang.VMSystem
 * Method:  arraycopy
 * Type:    (Ljava/lang/Object;ILjava/lang/Object;II)V
 * STATICMETHOD
 *
 * @param env (JNIEnv *) the environment
 * @param frame (struct MethodFrame *)
 */
void JAmiga_java_lang_VMSystem_arraycopy(JNIEnv *env, struct MethodFrame *frame) {
    JavaVM *vm = (JavaVM *)(*env)->reserved0;
    jobject src = (jobject)frame->locals[0];
    int srcStart = frame->locals[1];
    jobject dest = (jobject)frame->locals[2];
    int destStart = frame->locals[3];
    int len = frame->locals[4];
    jclass clsSrc = (*env)->GetObjectClass(env, src);
    jclass clsDest = (*env)->GetObjectClass(env, dest);
    struct ClassInfo *cliSrc = GetHeapAddress(*vm, (HEAPHANDLE)clsSrc);
    struct ClassInfo *cliDest = GetHeapAddress(*vm, (HEAPHANDLE)clsDest);
    struct ArrayObjectInfo *aoiSrc  = LockHeapMem(*vm, (HEAPHANDLE)src);
    struct ArrayObjectInfo *aoiDest = LockHeapMem(*vm, (HEAPHANDLE)dest);
    int i;

    // safety check for null pointers
    if(!aoiSrc || !aoiDest || !cliSrc || !cliDest) {
        if(aoiSrc)  UnlockHeapMem(*vm, (HEAPHANDLE)src);
        if(aoiDest) UnlockHeapMem(*vm, (HEAPHANDLE)dest);

Printf("java.lang.VMSystem.exception.1\n");
        RaiseException(env, "java/lang/NullPointerException", NULL);
        return;
    }

    // Check, if really arrays...
    if(!(cliSrc->accessFlags & CLASS_FLAG_ARRAY) || !(cliDest->accessFlags & CLASS_FLAG_ARRAY) || (aoiSrc->flags != aoiDest->flags)) {
        if(!(cliSrc->accessFlags & CLASS_FLAG_ARRAY)) printf("src is no array\n");
        if(!(cliDest->accessFlags & CLASS_FLAG_ARRAY)) printf("dest is no array\n");
        printf("Source type; %x, dest type: %x\n", aoiSrc->flags, aoiDest->flags);
        printf("cliSrc name: %s\n", cliSrc->className);
        if(aoiSrc)  UnlockHeapMem(*vm, (HEAPHANDLE)src);
        if(aoiDest) UnlockHeapMem(*vm, (HEAPHANDLE)dest);

Printf("java.lang.VMSystem.exception.2\n");
        RaiseException(env, "java/lang/ArrayStoreException", NULL);
        return;
    }

    // Check for array bounds
    if((len < 0) || (srcStart < 0) || (destStart < 0) || (srcStart + len > aoiSrc->arrayLength) || (destStart + len > aoiDest->arrayLength)) {
        if(aoiSrc)  UnlockHeapMem(*vm, (HEAPHANDLE)src);
        if(aoiDest) UnlockHeapMem(*vm, (HEAPHANDLE)dest);

Printf("java.lang.VMSystem.exception.3\n");
        RaiseException(env, "java/lang/IndexOutOfBoundsException", NULL);
        return;
    }

    // Copy data
    switch (aoiSrc->flags) {
        case ARRAY_TYPE_REF:
            // when ref, first check, if assignable
/*            if((*env)->IsAssignableFrom(env, aoiSrc->elementClass, aoiDest->elementClass) != JNI_TRUE) {
                if(aoiSrc)  UnlockHeapMem(*vm, (HEAPHANDLE)src);
                if(aoiDest) UnlockHeapMem(*vm, (HEAPHANDLE)dest);

                RaiseException(env, "java/lang/ArrayStoreException", NULL);
                return;
            }*/
        case ARRAY_TYPE_INT:
        case ARRAY_TYPE_FLOAT:
            for(i=0; i<len; i++) {
                ((unsigned long *)((int)aoiDest + aoiDest->arrayStartOffset))[i + destStart] = ((unsigned long *)((int)aoiSrc + aoiSrc->arrayStartOffset))[i + srcStart];
            }
            break;

        case ARRAY_TYPE_BOOLEAN:
        case ARRAY_TYPE_BYTE:
            for(i=0; i<len; i++) {
                ((unsigned char *)((int)aoiDest + aoiDest->arrayStartOffset))[i + destStart] = ((unsigned char *)((int)aoiSrc + aoiSrc->arrayStartOffset))[i + srcStart];
            }
            break;

        case ARRAY_TYPE_CHAR:
        case ARRAY_TYPE_SHORT:
            for(i=0; i<len; i++) {
                ((unsigned short *)((int)aoiDest + aoiDest->arrayStartOffset))[i + destStart] = ((unsigned short *)((int)aoiSrc + aoiSrc->arrayStartOffset))[i + srcStart];
            }
            break;

        case ARRAY_TYPE_LONG:
        case ARRAY_TYPE_DOUBLE:
            for(i=0; i<len; i++) {
                ((unsigned long long *)((int)aoiDest + aoiDest->arrayStartOffset))[i + destStart] = ((unsigned long long *)((int)aoiSrc + aoiSrc->arrayStartOffset))[i + srcStart];
            }
            break;

        default:
Printf("java.lang.VMSystem.exception.4\n");
            RaiseException(env, "java/lang/NullPointerException", NULL);
            break;
    }

    // That's it. Release locks and return
    if(aoiSrc)  UnlockHeapMem(*vm, (HEAPHANDLE)src);
    if(aoiDest) UnlockHeapMem(*vm, (HEAPHANDLE)dest);
}

/**
 * This method returns the identity hashcode of an object.
 *
 * Class:   java.lang.VMSystem
 * Method:  identityHashCode
 * Type:    (Ljava/lang/Object;)I
 * STATICMETHOD
 *
 * @param env (JNIEnv *) the environment
 * @param frame (struct MethodFrame *)
 */
void JAmiga_java_lang_VMSystem_identityHashCode(JNIEnv *env, struct MethodFrame *frame) {
    // an easy one :
    frame->stack[frame->stackPointer++] = frame->locals[0];
}

/**
 * This method identifies, if the underlying OS is big endian or not
 *
 * Class:   java.lang.VMSystem
 * Method:  isWordsBigEndian
 * Type:    ()Z
 * STATICMETHOD
 *
 * @param env (JNIEnv *) the environment
 * @param frame (struct MethodFrame *)
 */
void JAmiga_java_lang_VMSystem_isWordsBigEndian(JNIEnv *env, struct MethodFrame *frame) {
#if JA_PROCESSOR==JA_INTEL
    frame->stack[frame->stackPointer++] = JNI_FALSE;
#else
    frame->stack[frame->stackPointer++] = JNI_TRUE;
#endif
}

/**
 * Sets a new input stream
 *
 * Class:   java.lang.VMSystem
 * Method:  setIn
 * Type:    (Ljava/io/InputStream;)V
 * STATICMETHOD
 *
 * @param env (JNIEnv *) the environment
 * @param frame (struct MethodFrame *)
 */
void JAmiga_java_lang_VMSystem_setIn(JNIEnv *env, struct MethodFrame *frame) {
    jobject stream = (jobject)frame->locals[0];
    jclass sysCl = (*env)->FindClass(env, "java/lang/System");
    jfieldID fieldID = (*env)->GetStaticFieldID(env, sysCl, "in", "Ljava/io/InputStream;");

    if(fieldID && sysCl) {
        (*env)->SetStaticObjectField(env, sysCl, fieldID, stream);
    }
}

/**
 * Sets a new output stream
 *
 * Class:   java.lang.VMSystem
 * Method:  setOut
 * Type:    (Ljava/io/PrintStream)V
 * STATICMETHOD
 *
 * @param env (JNIEnv *) the environment
 * @param frame (struct MethodFrame *)
 */
void JAmiga_java_lang_VMSystem_setOut(JNIEnv *env, struct MethodFrame *frame) {
    jobject stream = (jobject)frame->locals[0];
    jclass sysCl = (*env)->FindClass(env, "java/lang/System");
    jfieldID fieldID = (*env)->GetStaticFieldID(env, sysCl, "out", "Ljava/io/PrintStream;");

    if(fieldID && sysCl) {
        (*env)->SetStaticObjectField(env, sysCl, fieldID, stream);
    }
}

/**
 * Sets a new error stream
 *
 * Class:   java.lang.VMSystem
 * Method:  setErr
 * Type:    (Ljava/io/PrintStream)V
 * STATICMETHOD
 *
 * @param env (JNIEnv *) the environment
 * @param frame (struct MethodFrame *)
 */
void JAmiga_java_lang_VMSystem_setErr(JNIEnv *env, struct MethodFrame *frame) {
    jobject stream = (jobject)frame->locals[0];
    jclass sysCl = (*env)->FindClass(env, "java/lang/System");
    jfieldID fieldID = (*env)->GetStaticFieldID(env, sysCl, "err", "Ljava/io/PrintStream;");

    if(fieldID && sysCl) {
        (*env)->SetStaticObjectField(env, sysCl, fieldID, stream);
    }
}

/**
 * Returns the current system time in milliseconds
 *
 * Class:   java.lang.VMSystem
 * Method:  currentTimeMillis
 * Type:    ()J
 * STATICMETHOD
 *
 * @param env (JNIEnv *) the environment
 * @param frame (struct MethodFrame *)
 */
void JAmiga_java_lang_VMSystem_currentTimeMillis(JNIEnv *env, struct MethodFrame *frame) {
#if JA_TARGETOS==JA_LINUX || JA_TARGETOS==JA_MACOSX
    jlong result;
    struct timeval tp;

    if (gettimeofday(&tp, NULL) == -1) {
Printf("java.lang.VMSystem.exception.5\n");
        RaiseException(env, "java/lang/VirtualMachineError", NULL);
    }

    result = (jlong)tp.tv_sec;
    result *= 1000;
    result += (tp.tv_usec / 1000);
#else
    struct DateStamp dt;
    unsigned long long result;

    DateStamp(&dt);

    // Days -> minutes
    result = (unsigned long long)dt.ds_Days + 2922L;
    result *= 1440L;
    // Add Minutes
    result += (unsigned long long)dt.ds_Minute;
    // Minutes -> Ticks
    result *= 3000L;
    // Add Ticks
    result += (unsigned long long)dt.ds_Tick;
    // Ticks -> Milliseconds
    result *= 20L;
#endif

    ((jlong *)&frame->stack[frame->stackPointer])[0] = result;
    frame->stackPointer += 2;
}

/**
 * Returns an environment entry
 *
 * Class:   java.lang.VMSystem
 * Method:  getenv
 * Type:    (Ljava/lang/String;)Ljava/lang/String;
 * STATICMETHOD
 *
 * @param env (JNIEnv *) the environment
 * @param frame (struct MethodFrame *)
 */
void JAmiga_java_lang_VMSystem_getenv(JNIEnv *env, struct MethodFrame *frame) {
    jstring name = (jstring)frame->locals[0];
    const char *utfName = (*env)->GetStringUTFChars(env, name, NULL);
    char *envStr = getenv(utfName);
    jstring result = NULL;

    if(env) {
        result = (*env)->NewStringUTF(env, envStr);
    }

    frame->stack[frame->stackPointer++] = (unsigned long)result;
}









