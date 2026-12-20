/*
 * File:    src/java_lang_VMSystem.c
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
 * This file implements the native methods of the
 * java.lang.VMSystem class
 */

#include <string.h>
#include "config.h"
#include "natives.h"
#include "java_lang_VMSystem.h"
#include "interpreter.h"
#include "gc.h"
#include <stdlib.h>
#include <proto/exec.h>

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
    jclass clsSrc, clsDest;
    struct ClassInfo *cliSrc, *cliDest;
    struct ArrayObjectInfo *aoiSrc, *aoiDest;
    unsigned char *from, *to;
    int size, i;

    if(!src || !dest) {
        RaiseException(env, "java/lang/NullPointerException", NULL);
        return;
    }
    clsSrc = (*env)->GetObjectClass(env, src);
    clsDest = (*env)->GetObjectClass(env, dest);
    cliSrc = GetHeapAddress(*vm, (HEAPHANDLE)clsSrc);
    cliDest = GetHeapAddress(*vm, (HEAPHANDLE)clsDest);
    aoiSrc = LockHeapMem(*vm, (HEAPHANDLE)src);
    aoiDest = LockHeapMem(*vm, (HEAPHANDLE)dest);

    if(!aoiSrc || !aoiDest || !cliSrc || !cliDest) {
        if(aoiSrc)  UnlockHeapMem(*vm, (HEAPHANDLE)src);
        if(aoiDest) UnlockHeapMem(*vm, (HEAPHANDLE)dest);
        RaiseException(env, "java/lang/NullPointerException", NULL);
        return;
    }

    // Both must be arrays of the same kind
    if(!(cliSrc->accessFlags & CLASS_FLAG_ARRAY) || !(cliDest->accessFlags & CLASS_FLAG_ARRAY) || (aoiSrc->flags != aoiDest->flags)) {
        UnlockHeapMem(*vm, (HEAPHANDLE)src);
        UnlockHeapMem(*vm, (HEAPHANDLE)dest);
        RaiseException(env, "java/lang/ArrayStoreException", NULL);
        return;
    }

    // Check for array bounds
    if((len < 0) || (srcStart < 0) || (destStart < 0) || (srcStart > aoiSrc->arrayLength - len) || (destStart > aoiDest->arrayLength - len)) {
        UnlockHeapMem(*vm, (HEAPHANDLE)src);
        UnlockHeapMem(*vm, (HEAPHANDLE)dest);
        RaiseException(env, "java/lang/ArrayIndexOutOfBoundsException", NULL);
        return;
    }

    switch (aoiSrc->flags) {
        case ARRAY_TYPE_BOOLEAN: case ARRAY_TYPE_BYTE: size = 1; break;
        case ARRAY_TYPE_CHAR: case ARRAY_TYPE_SHORT: size = 2; break;
        case ARRAY_TYPE_LONG: case ARRAY_TYPE_DOUBLE: size = 8; break;
        default: size = 4; break;
    }
    from = (unsigned char *)((int)aoiSrc + aoiSrc->arrayStartOffset) + srcStart * size;
    to = (unsigned char *)((int)aoiDest + aoiDest->arrayStartOffset) + destStart * size;

    if(aoiSrc->flags == ARRAY_TYPE_REF && aoiDest->elementClass && aoiSrc->elementClass != aoiDest->elementClass &&
       (!aoiSrc->elementClass || (*env)->IsAssignableFrom(env, aoiSrc->elementClass, aoiDest->elementClass) != JNI_TRUE)) {
        // e.g. Object[] -> String[]: check each element, copy up to the first bad one
        jobject *f = (jobject *)from, *t = (jobject *)to;
        for(i = 0; i < len; i++) {
            if(f[i] && (*env)->IsAssignableFrom(env, (*env)->GetObjectClass(env, f[i]), aoiDest->elementClass) != JNI_TRUE) {
                UnlockHeapMem(*vm, (HEAPHANDLE)src);
                UnlockHeapMem(*vm, (HEAPHANDLE)dest);
                RaiseException(env, "java/lang/ArrayStoreException", NULL);
                return;
            }
            t[i] = f[i];
        }
    }
    else {
        // memmove: source and destination may overlap (StringBuffer.insert)
        memmove(to, from, len * size);
    }

    UnlockHeapMem(*vm, (HEAPHANDLE)src);
    UnlockHeapMem(*vm, (HEAPHANDLE)dest);
}

/*
 * The string intern table: one String per content, for string literals
 * (ldc) and String.intern(). Keyed by the modified UTF-8 bytes. Interned
 * strings stay alive (MEM_STATUS_ALWAYSREACHED, the GC marks from them).
 */
struct InternEntry { char *utf; unsigned long hash; jstring str; };
static struct InternEntry *internTable;
static int internSize, internCount;
static struct SignalSemaphore internSem;
static int internSemReady;

static unsigned long InternHash(const char *utf) {
    unsigned long h = 5381;
    while(*utf) h = h * 33 + (unsigned char)*utf++;
    return h;
}

/* Under internSem: the entry for utf, or the empty slot for it */
static struct InternEntry *InternSlot(const char *utf, unsigned long hash) {
    int i = hash & (internSize - 1);
    while(internTable[i].utf) {
        if(internTable[i].hash == hash && !strcmp(internTable[i].utf, utf)) break;
        i = (i + 1) & (internSize - 1);
    }
    return &internTable[i];
}

static int InternGrow(void) {
    struct InternEntry *old = internTable;
    int oldSize = internSize, i;
    int newSize = internSize ? internSize * 2 : 512;
    struct InternEntry *t = calloc(newSize, sizeof(struct InternEntry));
    if(!t) return 0;
    internTable = t; internSize = newSize;
    for(i = 0; i < oldSize; i++)
        if(old[i].utf) *InternSlot(old[i].utf, old[i].hash) = old[i];
    free(old);
    return 1;
}

static void InternLock(void) {
    Forbid();
    if(!internSemReady) { InitSemaphore(&internSem); internSemReady = 1; }
    Permit();
    ObtainSemaphore(&internSem);
}

/*
 * Returns the interned String with the content utf. If there is none yet,
 * str becomes it (or, when str is NULL, a new String is made).
 */
jstring InternString(JNIEnv *env, const char *utf, jstring str) {
    JavaVM *vm = (JavaVM *)(*env)->reserved0;
    unsigned long hash = InternHash(utf);
    struct InternEntry *e;
    jstring found = NULL;

    InternLock();
    if(internTable) {
        e = InternSlot(utf, hash);
        if(e->utf) found = e->str;
    }
    ReleaseSemaphore(&internSem);
    if(found) return found;

    if(!str) str = (*env)->NewStringUTF(env, utf);
    if(!str) return NULL;

    InternLock();
    if((internCount + 1) * 4 >= internSize * 3 && !InternGrow()) {
        ReleaseSemaphore(&internSem);
        return str;
    }
    e = InternSlot(utf, hash);
    if(e->utf) found = e->str;	/* another thread was faster */
    else {
        char *copy = malloc(strlen(utf) + 1);
        if(copy) {
            strcpy(copy, utf);
            e->utf = copy; e->hash = hash; e->str = str;
            internCount++;
            if(IsValidHeap(*vm, (HEAPHANDLE)str))
                ((struct JavaHeapEntry *)str)->status |= MEM_STATUS_ALWAYSREACHED;
        }
        found = str;
    }
    ReleaseSemaphore(&internSem);
    return found;
}

/* Frees the table at VM exit (the strings go with the heap) */
void InternFreeAll(void) {
    int i;
    for(i = 0; i < internSize; i++) free(internTable[i].utf);
    free(internTable);
    internTable = NULL; internSize = internCount = 0;
}

/**
 * java.lang.VMString.intern(String): the table above
 *
 * Class:   java.lang.VMString
 * Method:  intern
 * Type:    (Ljava/lang/String;)Ljava/lang/String;
 * STATICMETHOD
 */
void JAmiga_java_lang_VMString_intern(JNIEnv *env, struct MethodFrame *frame) {
    jstring str = (jstring)frame->locals[0];
    jstring result = NULL;
    const char *utf;

    if(!str) {
        RaiseException(env, "java/lang/NullPointerException", NULL);
        return;
    }
    utf = (*env)->GetStringUTFChars(env, str, NULL);
    if(utf) {
        result = InternString(env, utf, str);
        (*env)->ReleaseStringUTFChars(env, str, utf);
    }
    frame->stack[frame->stackPointer++] = (unsigned long)(result ? result : str);
}

/**
 * java.lang.VMThrowable.nativeTrace(): the Java frames of the current
 * thread as text, one "class method pc" line per frame, innermost first.
 * The frames that create the Throwable itself (fillInStackTrace and the
 * constructors of Throwable classes) are left out, as in the JDK.
 *
 * Class:   java.lang.VMThrowable
 * Method:  nativeTrace
 * Type:    ()Ljava/lang/String;
 * STATICMETHOD
 */
void JAmiga_java_lang_VMThrowable_nativeTrace(JNIEnv *env, struct MethodFrame *frame) {
    JavaVM *vm = (JavaVM *)(*env)->reserved0;
    struct VMThread *thrd = (struct VMThread *)(*env)->reserved1;
    struct MethodFrame *f;
    jclass throwable = (*env)->FindClass(env, "java/lang/Throwable");
    char *buf, *p;
    int size = 2048, top = 1, depth = 0;
    jstring result = NULL;

    buf = malloc(size);
    if(buf) {
        p = buf;
        for(f = thrd ? thrd->currentFrame : NULL; f && depth < 64; f = f->caller) {
            struct MethodInfo *m = f->runningMethod;
            struct ClassInfo *cl;
            int need;
            if(!m || !m->name) continue;
            cl = (struct ClassInfo *)GetHeapAddress(*vm, m->clazz);
            if(!cl || !cl->className) continue;
            if(top) {
                if(!strcmp(cl->className, "java/lang/VMThrowable") || !strcmp(m->name, "fillInStackTrace")) continue;
                if(!strcmp(m->name, "<init>") && throwable &&
                   (*env)->IsAssignableFrom(env, m->clazz, throwable) == JNI_TRUE) continue;
                top = 0;
            }
            need = strlen(cl->className) + strlen(m->name) + 16;
            if((p - buf) + need >= size) break;
            strcpy(p, cl->className); p += strlen(p);
            *p++ = ' ';
            strcpy(p, m->name); p += strlen(p);
            *p++ = ' ';
            {
                char num[12]; int n = 0, v = f->pc < 0 ? 0 : f->pc;
                do { num[n++] = '0' + v % 10; v /= 10; } while(v);
                while(n) *p++ = num[--n];
            }
            *p++ = '\n';
            depth++;
        }
        *p = 0;
        result = (*env)->NewStringUTF(env, buf);
        free(buf);
    }
    frame->stack[frame->stackPointer++] = (unsigned long)result;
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
JA_DEBUGTRACE("java.lang.VMSystem.exception.5\n");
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
    const char *utfName;
    char *envStr;
    jstring result = NULL;

    if(!name) {
        RaiseException(env, "java/lang/NullPointerException", NULL);
        return;
    }
    utfName = (*env)->GetStringUTFChars(env, name, NULL);
    if(utfName) {
        // AmigaDOS variables (local or ENV:), NULL if not set
        envStr = getenv(utfName);
        if(envStr) result = (*env)->NewStringUTF(env, envStr);
        (*env)->ReleaseStringUTFChars(env, name, utfName);
    }
    frame->stack[frame->stackPointer++] = (unsigned long)result;
}









