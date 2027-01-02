/*
 * File:    java-io/java_io_VMFile.c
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
 * This file implements the native methods of the class java.io.VMFile.
 *
 * The library is linked without startup code, so it must not call
 * libgcc's 32 bit multiply/divide helpers (they go through utility.library
 * with no base set up): the time conversions below use 16 bit multiplies
 * and shift/subtract division only.
 */

#include "config.h"
#include "java_io_VMFile.h"
#include "amigapath.h"
#include "jni.h"

#include <exec/types.h>
#include <dos/dos.h>
#include <dos/dosextens.h>
#include <proto/dos.h>
#include <proto/exec.h>

#include <string.h>

extern struct DosLibrary *DOSBase;    /* opened in javaio.c */

/* Amiga dates count from 1978-01-01, Java from 1970-01-01 (2922 days) */
#define AMIGA_EPOCH_DAYS 2922UL

typedef struct { unsigned long hi, lo; } U64;

/* r = a * b + c, with a and b 32 bit (no 32x32 multiply instruction on a
   68000, and no libgcc helpers in a library) */
static U64 MulAdd(unsigned long a, unsigned long b, U64 c) {
    unsigned short a0 = (unsigned short)a, a1 = (unsigned short)(a >> 16);
    unsigned short b0 = (unsigned short)b, b1 = (unsigned short)(b >> 16);
    unsigned long p00 = (unsigned long)a0 * b0;
    unsigned long p01 = (unsigned long)a0 * b1;
    unsigned long p10 = (unsigned long)a1 * b0;
    unsigned long p11 = (unsigned long)a1 * b1;
    unsigned long mid = p01 + p10;
    unsigned long carryMid = (mid < p01) ? 0x10000UL : 0;
    U64 r;

    r.lo = p00 + (mid << 16);
    r.hi = p11 + (mid >> 16) + carryMid + (r.lo < p00 ? 1 : 0);
    r.lo += c.lo;
    if(r.lo < c.lo) r.hi++;
    r.hi += c.hi;
    return r;
}

/* q = n / d, returns the remainder (binary long division) */
static unsigned long DivMod(U64 n, unsigned long d, U64 *q) {
    unsigned long rem = 0;
    int i;

    q->hi = q->lo = 0;
    for(i = 0; i < 64; i++) {
        unsigned long top = rem & 0x80000000UL;
        rem = (rem << 1) | (n.hi >> 31);
        n.hi = (n.hi << 1) | (n.lo >> 31);
        n.lo <<= 1;
        q->hi = (q->hi << 1) | (q->lo >> 31);
        q->lo <<= 1;
        if(top || rem >= d) {
            rem -= d;
            q->lo |= 1;
        }
    }
    return rem;
}

/* The path of a File object for AmigaDOS, for ReleaseStringUTFChars() */
static const char *GetPath(JNIEnv *env, jstring path) {
    // (always a copy)
    char *name = (char *)(*env)->GetStringUTFChars(env, path, NULL);

    return name ? AmigaPath(name) : NULL;
}

/* Examines a file. Returns 0 if it does not exist. */
static int ExamineName(JNIEnv *env, jstring path, struct FileInfoBlock *fib) {
    const char *filename;
    BPTR lock;
    int ok = 0;

    if(!path) return 0;
    filename = GetPath(env, path);
    if(!filename) return 0;
    lock = Lock((STRPTR)filename, SHARED_LOCK);
    (*env)->ReleaseStringUTFChars(env, path, filename);
    if(!lock) return 0;
    ok = Examine(lock, fib) ? 1 : 0;
    UnLock(lock);
    return ok;
}

/* FileInfoBlocks must be longword aligned */
#define DECLARE_FIB(name) \
    long name##Space[(sizeof(struct FileInfoBlock) + 3) / 4]; \
    struct FileInfoBlock *name = (struct FileInfoBlock *)name##Space

/**
 * Creates an empty file; false if it exists already
 *
 * Class:   java_io_VMFile
 * Method:  create
 * Type:    (Ljava/lang/String;)Z
 */
JNIEXPORT jboolean JNICALL Java_java_io_VMFile_create(JNIEnv *env, jclass clazz, jstring name) {
    const char *filename;
    BPTR lock, file;

    if(!name) return JNI_FALSE;
    filename = GetPath(env, name);
    if(!filename) return JNI_FALSE;
    lock = Lock((STRPTR)filename, SHARED_LOCK);
    if(lock) {
        UnLock(lock);
        (*env)->ReleaseStringUTFChars(env, name, filename);
        return JNI_FALSE;
    }
    file = Open((STRPTR)filename, MODE_NEWFILE);
    (*env)->ReleaseStringUTFChars(env, name, filename);
    if(!file) {
        ThrowException(env, "java/io/IOException", "Cannot create file");
        return JNI_FALSE;
    }
    Close(file);
    return JNI_TRUE;
}

/**
 * Class:   java_io_VMFile
 * Method:  canRead
 * Type:    (Ljava/lang/String;)Z
 */
JNIEXPORT jboolean JNICALL Java_java_io_VMFile_canRead(JNIEnv *env, jclass clazz, jstring path) {
    DECLARE_FIB(fib);
    if(!ExamineName(env, path, fib)) return JNI_FALSE;
    /* the RWED bits are set when the action is NOT allowed */
    return (fib->fib_Protection & FIBF_READ) ? JNI_FALSE : JNI_TRUE;
}

/**
 * Class:   java_io_VMFile
 * Method:  canWrite
 * Type:    (Ljava/lang/String;)Z
 */
JNIEXPORT jboolean JNICALL Java_java_io_VMFile_canWrite(JNIEnv *env, jclass clazz, jstring path) {
    DECLARE_FIB(fib);
    if(!ExamineName(env, path, fib)) return JNI_FALSE;
    return (fib->fib_Protection & FIBF_WRITE) ? JNI_FALSE : JNI_TRUE;
}

/**
 * Makes a file read only (clears the W and D protection bits' permission)
 *
 * Class:   java_io_VMFile
 * Method:  setReadOnly
 * Type:    (Ljava/lang/String;)Z
 */
JNIEXPORT jboolean JNICALL Java_java_io_VMFile_setReadOnly(JNIEnv *env, jclass clazz, jstring path) {
    DECLARE_FIB(fib);
    const char *filename;
    jboolean retVal;

    if(!ExamineName(env, path, fib)) return JNI_FALSE;
    filename = GetPath(env, path);
    if(!filename) return JNI_FALSE;
    retVal = SetProtection((STRPTR)filename, fib->fib_Protection | FIBF_WRITE | FIBF_DELETE) ? JNI_TRUE : JNI_FALSE;
    (*env)->ReleaseStringUTFChars(env, path, filename);
    return retVal;
}

/**
 * Class:   java_io_VMFile
 * Method:  exists
 * Type:    (Ljava/lang/String;)Z
 */
JNIEXPORT jboolean JNICALL Java_java_io_VMFile_exists(JNIEnv *env, jclass clazz, jstring path) {
    const char *filename;
    BPTR lock;
    int used;

    if(!path) return JNI_FALSE;
    filename = GetPath(env, path);
    if(!filename) return JNI_FALSE;
    lock = Lock((STRPTR)filename, SHARED_LOCK);
    // A file that somebody writes cannot be locked, but it is there
    used = !lock && IoErr() == ERROR_OBJECT_IN_USE;
    (*env)->ReleaseStringUTFChars(env, path, filename);
    if(!lock) return used ? JNI_TRUE : JNI_FALSE;
    UnLock(lock);
    return JNI_TRUE;
}

/**
 * Class:   java_io_VMFile
 * Method:  isFile
 * Type:    (Ljava/lang/String;)Z
 */
JNIEXPORT jboolean JNICALL Java_java_io_VMFile_isFile(JNIEnv *env, jclass clazz, jstring path) {
    DECLARE_FIB(fib);
    if(!ExamineName(env, path, fib)) return JNI_FALSE;
    /* fib_DirEntryType: > 0 directory, < 0 file */
    return fib->fib_DirEntryType < 0 ? JNI_TRUE : JNI_FALSE;
}

/**
 * Class:   java_io_VMFile
 * Method:  isDirectory
 * Type:    (Ljava/lang/String;)Z
 */
JNIEXPORT jboolean JNICALL Java_java_io_VMFile_isDirectory(JNIEnv *env, jclass clazz, jstring path) {
    DECLARE_FIB(fib);
    if(!ExamineName(env, path, fib)) return JNI_FALSE;
    return fib->fib_DirEntryType > 0 ? JNI_TRUE : JNI_FALSE;
}

/**
 * Class:   java_io_VMFile
 * Method:  length
 * Type:    (Ljava/lang/String;)J
 */
JNIEXPORT jlong JNICALL Java_java_io_VMFile_length(JNIEnv *env, jclass clazz, jstring path) {
    DECLARE_FIB(fib);
    if(!ExamineName(env, path, fib)) return 0;
    if(fib->fib_DirEntryType > 0) return 0;
    return (jlong)(unsigned long)fib->fib_Size;
}

/**
 * Modification time in milliseconds since 1970 (the Amiga keeps local
 * time, so this is local time as well)
 *
 * Class:   java_io_VMFile
 * Method:  lastModified
 * Type:    (Ljava/lang/String;)J
 */
JNIEXPORT jlong JNICALL Java_java_io_VMFile_lastModified(JNIEnv *env, jclass clazz, jstring path) {
    DECLARE_FIB(fib);
    U64 t = { 0, 0 };
    unsigned long minutes;

    if(!ExamineName(env, path, fib)) return 0;
    /* minutes = (days + 2922) * 1440 + minute; ms = minutes * 60000 + ticks * 20 */
    t = MulAdd((unsigned long)fib->fib_Date.ds_Days + AMIGA_EPOCH_DAYS, 1440, t);
    minutes = t.lo + (unsigned long)fib->fib_Date.ds_Minute;
    t.hi = 0; t.lo = (unsigned long)fib->fib_Date.ds_Tick * 20;
    t = MulAdd(minutes, 60000UL, t);
    return (jlong)(((unsigned long long)t.hi << 32) | t.lo);
}

/**
 * Class:   java_io_VMFile
 * Method:  setLastModified
 * Type:    (Ljava/lang/String;J)Z
 */
JNIEXPORT jboolean JNICALL Java_java_io_VMFile_setLastModified(JNIEnv *env, jclass clazz, jstring path, jlong newtime) {
    struct DateStamp ds;
    U64 n, minutes, days;
    unsigned long ms;
    const char *filename;
    jboolean retVal;

    if(!path || newtime < 0) return JNI_FALSE;
    n.hi = (unsigned long)((unsigned long long)newtime >> 32);
    n.lo = (unsigned long)newtime;
    ms = DivMod(n, 60000UL, &minutes);
    ds.ds_Minute = DivMod(minutes, 1440, &days);
    if(days.hi || days.lo < AMIGA_EPOCH_DAYS) return JNI_FALSE;
    ds.ds_Days = days.lo - AMIGA_EPOCH_DAYS;
    n.hi = 0; n.lo = ms;
    DivMod(n, 20, &minutes);    /* 50 ticks per second */
    ds.ds_Tick = minutes.lo;

    filename = GetPath(env, path);
    if(!filename) return JNI_FALSE;
    retVal = SetFileDate((STRPTR)filename, &ds) ? JNI_TRUE : JNI_FALSE;
    (*env)->ReleaseStringUTFChars(env, path, filename);
    return retVal;
}

/**
 * Class:   java_io_VMFile
 * Method:  delete
 * Type:    (Ljava/lang/String;)Z
 */
JNIEXPORT jboolean JNICALL Java_java_io_VMFile_delete(JNIEnv *env, jclass clazz, jstring path) {
    const char *filename;
    jboolean retVal;

    if(!path) return JNI_FALSE;
    filename = GetPath(env, path);
    if(!filename) return JNI_FALSE;
    retVal = DeleteFile((STRPTR)filename) ? JNI_TRUE : JNI_FALSE;
    (*env)->ReleaseStringUTFChars(env, path, filename);
    return retVal;
}

/**
 * Class:   java_io_VMFile
 * Method:  mkdir
 * Type:    (Ljava/lang/String;)Z
 */
JNIEXPORT jboolean JNICALL Java_java_io_VMFile_mkdir(JNIEnv *env, jclass clazz, jstring path) {
    const char *filename;
    BPTR lock;

    if(!path) return JNI_FALSE;
    filename = GetPath(env, path);
    if(!filename) return JNI_FALSE;
    lock = CreateDir((STRPTR)filename);
    (*env)->ReleaseStringUTFChars(env, path, filename);
    if(!lock) return JNI_FALSE;
    UnLock(lock);
    return JNI_TRUE;
}

/**
 * Class:   java_io_VMFile
 * Method:  renameTo
 * Type:    (Ljava/lang/String;Ljava/lang/String;)Z
 */
JNIEXPORT jboolean JNICALL Java_java_io_VMFile_renameTo(JNIEnv *env, jclass clazz, jstring target, jstring dest) {
    const char *fromStr, *toStr;
    jboolean retVal = JNI_FALSE;

    if(!target || !dest) return JNI_FALSE;
    fromStr = GetPath(env, target);
    toStr = GetPath(env, dest);
    if(fromStr && toStr)
        retVal = Rename((STRPTR)fromStr, (STRPTR)toStr) ? JNI_TRUE : JNI_FALSE;
    if(fromStr) (*env)->ReleaseStringUTFChars(env, target, fromStr);
    if(toStr) (*env)->ReleaseStringUTFChars(env, dest, toStr);
    return retVal;
}

/**
 * The names of the entries of a directory, or null if it is none
 *
 * Class:   java_io_VMFile
 * Method:  list
 * Type:    (Ljava/lang/String;)[Ljava/lang/String;
 */
JNIEXPORT jobjectArray JNICALL Java_java_io_VMFile_list(JNIEnv *env, jclass clazz, jstring path) {
    DECLARE_FIB(fib);
    const char *dirPath;
    BPTR dirLock;
    int count = 0, i = 0;
    jobjectArray retVal;
    jclass strCl;

    if(!path) return NULL;
    dirPath = GetPath(env, path);
    if(!dirPath) return NULL;
    dirLock = Lock((STRPTR)(*dirPath ? dirPath : ""), SHARED_LOCK);
    (*env)->ReleaseStringUTFChars(env, path, dirPath);
    if(!dirLock) return NULL;

    if(!Examine(dirLock, fib) || fib->fib_DirEntryType <= 0) {
        UnLock(dirLock);
        return NULL;
    }
    while(ExNext(dirLock, fib)) count++;

    strCl = (*env)->FindClass(env, "java/lang/String");
    retVal = (*env)->NewObjectArray(env, count, strCl, NULL);
    if(retVal && Examine(dirLock, fib)) {
        while(i < count && ExNext(dirLock, fib)) {
            jstring fname = (*env)->NewStringUTF(env, (const char *)fib->fib_FileName);
            (*env)->SetObjectArrayElement(env, retVal, i++, fname);
        }
    }
    UnLock(dirLock);
    /* Somebody deleted files in the meantime: no null in the result */
    if(retVal && i < count) {
        jobjectArray all = retVal;
        retVal = (*env)->NewObjectArray(env, i, strCl, NULL);
        while(retVal && --i >= 0)
            (*env)->SetObjectArrayElement(env, retVal, i, (*env)->GetObjectArrayElement(env, all, i));
    }
    return retVal;
}

/**
 * The mounted volumes ("Workbench:", "Work:", ...)
 *
 * Class:   java_io_VMFile
 * Method:  listRoots
 * Type:    ()[Ljava/io/File;
 */
JNIEXPORT jobjectArray JNICALL Java_java_io_VMFile_listRoots(JNIEnv *env, jclass clazz) {
    char names[32][34];
    struct DosList *dl;
    jclass fileCl;
    jmethodID id;
    jobjectArray retVal;
    int i, count = 0;

    /* copy the names first: no VM calls while the DOS list is locked */
    dl = LockDosList(LDF_VOLUMES | LDF_READ);
    while((dl = NextDosEntry(dl, LDF_VOLUMES)) && count < 32) {
        unsigned char *bname = (unsigned char *)BADDR(dl->dol_Name);
        if(bname && bname[0] && bname[0] < 32) {
            for(i = 0; i < bname[0]; i++) names[count][i] = bname[i + 1];
            names[count][i] = ':';
            names[count][i + 1] = 0;
            count++;
        }
    }
    UnLockDosList(LDF_VOLUMES | LDF_READ);

    fileCl = (*env)->FindClass(env, "java/io/File");
    if(!fileCl) return NULL;
    id = (*env)->GetMethodID(env, fileCl, "<init>", "(Ljava/lang/String;)V");
    retVal = (*env)->NewObjectArray(env, count, fileCl, NULL);
    if(!retVal || !id) return retVal;
    for(i = 0; i < count; i++) {
        jstring name = (*env)->NewStringUTF(env, names[i]);
        jobject fileObj = (*env)->NewObject(env, fileCl, id, name);
        (*env)->SetObjectArrayElement(env, retVal, i, fileObj);
    }
    return retVal;
}

/**
 * This method throws an exception
 *
 * @param env (JNIEnv *) the environment
 * @param exc (char *) the class name of the exception
 * @param msg (char *) an optional message
 */
void ThrowException(JNIEnv *env, char *exc, char *msg) {
    jclass cl = (*env)->FindClass(env, exc);
    jmethodID id;
    jthrowable ex;

    if(!cl) return;
    if(msg) {
        jstring message = (*env)->NewStringUTF(env, msg);
        id = (*env)->GetMethodID(env, cl, "<init>", "(Ljava/lang/String;)V");
        ex = (*env)->NewObject(env, cl, id, message);
    }
    else {
        id = (*env)->GetMethodID(env, cl, "<init>", "()V");
        ex = (*env)->NewObject(env, cl, id);
    }
    if(ex) (*env)->Throw(env, ex);
}
