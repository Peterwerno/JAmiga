/*
 * File:    java-io/java_io_VMFile.c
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
 * This file implements the native methods of the class
 * java.io.ObjectInputStream
 */

#include "java_io_VMFile.h"
#include "jni.h"

#if (JA_TARGETOS == JA_LINUX) || (JA_TARGETOS == JA_MACOSX)
#include <stdio.h>
#else
#include <proto/dos.h>
#include <proto/exec.h>
#endif

/**
 * Method to create an empty file
 *
 * Class:   java_io_VMFile
 * Method:  create
 * Type:    (Ljava/lang/String;)Z
 *
 * @param env (JNIEnv *) the environment
 * @param clazz (jclass) the method's class (static method)
 * @param path (jstring) the file to create
 * @return success (JNI_TRUE) or failure (JNI_FALSE)
 */
JNIEXPORT jboolean JNICALL Java_java_io_VMFile_create(JNIEnv *env, jclass clazz __attribute__ ((__unused__)), jstring name) {
#ifdef JA_WITHOUT_FILESYSTEM
#if (JA_TARGETOS == JA_LINUX) || (JA_TARGETOS == JA_MACOSX)
    // COME BACK !!!!
#else
    char *filename = (char *)((*env)->GetStringUTFChars(env, path, NULL));
    BPTR file;

    if(!filename) return JNI_FALSE;

    file = Open(filename, MODE_NEWFILE);
    (*env)->ReleaseStringUTFChaes(env, path, filename);
    if(!file) {
Printf("java.io.VMFile.exception.1\n");
        ThrowException(env, "java/io/IOException", "Cannot create file");
        return JNI_FALSE;
    }

    // close file again
    Close(file);
    return JNI_TRUE;
#endif
#else  /* JA_WITHOUT_FILESYSTEM */
    return JNI_FALSE;
#endif /* JA_WITHOUT_FILESYSTEM */
}

/**
 * This method checks, if the file can be read
 *
 * Class:   java_io_VMFile
 * Method:  canRead
 * Type:    (Ljava/lang/String;)Z
 *
 * @param env (JNIEnv *) the environment
 * @param clazz (jclass) the class of the method (static method)
 * @param path (jstring) the file name
 * @return if the file can be read (jboolean)
 */
JNIEXPORT jboolean JNICALL Java_java_io_VMFile_canRead(JNIEnv *env, jclass clazz, jstring path) {
#ifndef JA_WITHOUT_FILESYSTEM
#if (JA_TARGETOS == JA_LINUX) || (JA_TARGETOS == JA_MACOSX)
    return JNI_TRUE;    // COME BACK !!!!
#else  /* LINUX / MACOSX */
    char *filename = (char *)((*env)->GetStringUTFChars(env, path, NULL));
    BPTR lock;
    FileInfoBlock *fib;
    jboolean retVal = JNI_FALSE;

    if(!filename) return JNI_FALSE;
    lock = Lock(filename, SHARED_LOCK);
    (*env)->ReleaseStringUTFChars(env, path, filename);
    if(!lock) return JNI_FALSE;
    fib = (FileInfoBlock *)AllocDosObject(DOS_FIB, TAG_DONE);
    if(!fib) {
        UnLock(lock);
        return JNI_FALSE;
    }
    Forbid();
    Examine(lock, fib);
    if(!IoErr())
        retVal = (fib->fib_Protection & FIBF_READ)?JNI_FALSE:JNI_TRUE;
    Permit();
    FreeDosObject(DOS_FIB, fib);
    UnLock(lock);

    return retVal;
#endif /* LINUX / MACOSX */
#else  /* JA_WITHOUT_FILESYSTEM */
    return JNI_FALSE;
#endif /* JA_WITHOUT_FILESYSTEM */
}

/**
 * This method checks, if the file can be written
 *
 * Class:   java_io_VMFile
 * Method:  canWrite
 * Type:    (Ljava/lang/String;)Z
 *
 * @param env (JNIEnv *) the environment
 * @param clazz (jclass) the class of the method (static method)
 * @param path (jstring) the file name
 * @return if the file can be written (jboolean)
 */
JNIEXPORT jboolean JNICALL Java_java_io_VMFile_canWrite(JNIEnv *env, jclass clazz, jstring path) {
#ifndef JA_WITHOUT_FILESYSTEM
#if (JA_TARGETOS == JA_LINUX) || (JA_TARGETOS == JA_MACOSX)
    return JNI_TRUE;    // COME BACK !!!!
#else  /* LINUX / MACOSX */
    char *filename = (char *)((*env)->GetStringUTFChars(env, path, NULL));
    BPTR lock;
    FileInfoBlock *fib;
    jboolean retVal = JNI_FALSE;

    if(!filename) return JNI_FALSE;
    lock = Lock(filename, SHARED_LOCK);
    (*env)->ReleaseStringUTFChars(env, path, filename);
    if(!lock) return JNI_FALSE;
    fib = (FileInfoBlock *)AllocDosObject(DOS_FIB, TAG_DONE);
    if(!fib) {
        UnLock(lock);
        return JNI_FALSE;
    }
    Forbid();
    Examine(lock, fib);
    if(!IoErr())
        retVal = (fib->fib_Protection & FIBF_WRITE)?JNI_FALSE:JNI_TRUE;
    Permit();
    FreeDosObject(DOS_FIB, fib);
    UnLock(lock);

    return retVal;
#endif /* LINUX / MACOSX */
#else  /* JA_WITHOUT_FILESYSTEM */
    return JNI_FALSE;
#endif /* JA_WITHOUT_FILESYSTEM */
}

/**
 * This method makes a file read only
 *
 * Class:   java_io_VMFile
 * Method:  setReadOnly
 * Type:    (Ljava/lang/String;)Z
 *
 * @param env (JNIEnv *) the environment
 * @param clazz (jclass) the class of the method (static method)
 * @param path (jstring) the file name
 * @return a success flag (jboolean)
 */
JNIEXPORT jboolean JNICALL Java_java_io_VMFile_setReadOnly(JNIEnv *env, jclass clazz, jstring path) {
#ifndef JA_WITHOUT_FILESYSTEM
    return JNI_TRUE;    // COME BACK !!!!
#else  /* JA_WITHOUT_FILESYSTEM */
    return JNI_FALSE;
#endif /* JA_WITHOUT_FILESYSTEM */
}

/**
 * This method checks if a file exists
 *
 * Class:   java_io_VMFile
 * Method:  exists
 * Type:    (Ljava/lang/String;)Z
 *
 * @param env (JNIEnv *) the environment
 * @param clazz (jclass) the class of the method (static method)
 * @parame path (jstring) the file name
 * @return if the file exists (jboolean)
 */
JNIEXPORT jboolean JNICALL Java_java_io_VMFile_exists(JNIEnv *env, jclass clazz, jstring path) {
#ifndef JA_WITHOUT_FILESYSTEM
#if (JA_TARGETOS == JA_LINUX) || (JA_TARGETOS == JA_MACOSX)
    // COME BACK !!!!
    return JNI_FALSE;
#else   /* LINUX / MACOSX */
    char *filename = (char *)((*env)->GetStringUTFChars(env, path, NULL));
    BPTR lock;
    jboolean retVal;

    if(!filename) return JNI_FALSE;

    lock = Lock(filename, SHARED_LOCK);
    (*env)->ReleaseStringUTFChars(env, path, filename);
    retVal = (lock)?JNI_TRUE:JNI_FALSE;
    if(lock) UnLock(lock);

    return retVal;
#endif /* LINUX / MACOSX */
#else  /* JA_WITHOUT_FILESYSTEM */
    return JNI_FALSE;
#endif /* JA_WITHOUT_FILESYSTEM */
}

/**
 * This method checks, if a file is a "plain" file (i.e. not a
 * directory
 *
 * Class:   java_io_VMFile
 * Method:  isFile
 * Type:    (Ljava/lang/String;)Z
 *
 * @param env (JNIEnv *) the environment
 * @param clazz (jclass) the class of the method (static method)
 * @param path (jstring) the file name
 * @return if the file is a "plain" file (jboolean)
 */
JNIEXPORT jboolean JNICALL Java_java_io_VMFile_isFile(JNIEnv *env, jclass clazz, jstring path) {
#ifndef JA_WITHOUT_FILESYSTEM
#if (JA_TARGETOS == JA_LINUX) || (JA_TARGETOS == JA_MACOSX)
    return JNI_FALSE;   // COME BACK !!!!
#else  /* LINUX/MACOSX */
    char *filename = (char *)((*env)->GetStringUTFChars(env, path, NULL));
    BPTR lock;
    FileInfoBlock *fib;
    jboolean retVal = JNI_FALSE;

    if(!filename) return JNI_FALSE;
    lock = Lock(filename, SHARED_LOCK);
    (*env)->ReleaseStringUTFChars(env, path, filename);
    if(!lock) return JNI_FALSE;

    fib = (FileInfoBlock *)AllocDosObject(DOS_FIB, TAG_DONE);
    if(!fib) {
        UnLock(lock);
        return JNI_FALSE;
    }
    Forbid();
    Examine(lock, fib);
    if(!IoErr())
        retVal = (fib->fib_DirEntryType < 0)?JNI_TRUE:JNI_FALSE;

    Permit();
    FreeDosObject(DOS_FIB, fib);
    UnLock(lock);

    return retVal;
#endif /* LINUX/MACOSX */
#else  /* JA_WITHOUT_FILESYSTEM */
    return JNI_FALSE;
#endif /* JA_WITHOUT_FILESYSTEM */
}

/**
 * This method checks, if a given path name is a Directory
 *
 * Class:   java_io_VMFile
 * Method:  isDirectory
 * Type:    (Ljava/lang/String;)Z
 *
 * @param env (JNIEnv *) the environment
 * @param clazz (jclass) the method class (static method)
 * @param path (jstring) the file name
 * @return if the path is a directory (jboolean)
 */
JNIEXPORT jboolean JNICALL Java_java_io_VMFile_isDirectory(JNIEnv *env, jclass clazz, jstring path) {
#ifndef JA_WITHOUT_FILESYSTEM
#if (JA_TARGETOS == JA_LINUX) || (JA_TARGETOS == JA_MACOSX)
    return JNI_FALSE;   // COME BACK !!!!
#else  /* LINUX/MACOSX */
    char *filename = (char *)((*env)->GetStringUTFChars(env, path, NULL));
    BPTR lock;
    FileInfoBlock *fib;
    jboolean retVal = JNI_FALSE;

    if(!filename) return JNI_FALSE;
    lock = Lock(filename, SHARED_LOCK);
    (*env)->ReleaseStringUTFChars(env, path, filename);
    if(!lock) return JNI_FALSE;

    fib = (FileInfoBlock *)AllocDosObject(DOS_FIB, TAG_DONE);
    if(!fib) {
        UnLock(lock);
        return JNI_FALSE;
    }
    Forbid();
    Examine(lock, fib);
    if(!IoErr())
        retVal = (fib->fib_DirEntryType >= 0)?JNI_TRUE:JNI_FALSE;

    Permit();
    FreeDosObject(DOS_FIB, fib);
    UnLock(lock);

    return retVal;
#endif /* LINUX/MACOSX */
#else  /* JA_WITHOUT_FILESYSTEM */
    return JNI_FALSE;
#endif /* JA_WITHOUT_FILESYSTEM */
}

/**
 * This method returns the length of a file
 *
 * Class:   java_io_VMFile
 * Method:  length
 * Type:    (Ljava/lang/String;)J
 *
 * @param env (JNIEnv *) the environment
 * @param clazz (jclass) the method class (static method)
 * @param path (jstring) the file name
 * @return the file length
 */
JNIEXPORT jlong JNICALL Java_java_io_VMFile_length(JNIEnv *env, jclass clazz, jstring path) {
#ifndef JA_WITHOUT_FILESYSTEM
#if (JA_TARGETOS == JA_LINUX) || (JA_TARGETOS == JA_MACOSX)
    return (jlong)0L;   // COME BACK !!!!
#else  /* LINUX / MACOSX */
    char *filename = (char *)((*env)->GetStringUTFChars(env, path, NULL));
    BPTR lock;
    FileInfoBlock *fib;
    jlong retVal = 0L;

    if(!filename) return retVal;
    lock = Lock(filename, SHARED_LOCK);
    (*env)->ReleaseStringUTFChars(env, path, filename);
    if(!lock) return retVal;

    fib = (FileInfoBlock *)AllocDosObject(DOS_FIB, TAG_DONE);
    if(!fib) {
        UnLock(lock);
        return retVal;
    }
    Forbid();
    Examine(lock, fib);
    if(!IoErr())
        retVal = (jlong)(fib->fib_Size);

    Permit();
    FreeDosObject(DOS_FIB, fib);
    UnLock(lock);

    return retVal;

#endif /* LINUX / MACOSX */
#else  /* JA_WITHOUT_FILESYSTEM */
    return (jlong)0L;
#endif /* JA_WITHOUT_FILESYSTEM */
}

/**
 * This method returns the last modification date of a file
 *
 * Class:   java_io_VMFile
 * Method:  lastModified
 * Type:    (Ljava/lang/String;)J
 *
 * @param env (JNIEnv *) the environment
 * @param clazz (jclass) the method class (static method)
 * @param path (jstring) the file name
 * @return the file modification date (jlong)
 */
JNIEXPORT jlong JNICALL Java_java_io_VMFile_lastModified(JNIEnv *env, jclass clazz, jstring path) {
#ifndef JA_WITHOUT_FILESYSTEM
#if (JA_TARGETOS == JA_LINUX) || (JA_TARGETOS == JA_MACOSX)
    return (jlong)0L;   // COME BACK !!!!
#else  /* LINUX / MACOSX */
    char *filename = (char *)((*env)->GetStringUTFChars(env, path, NULL));
    BPTR lock;
    FileInfoBlock *fib;
    jlong retVal = (jlong)0L;

    if(!filename) return retVal;
    lock = Lock(filename, SHARED_LOCK);
    (*env)->ReleaseStringUTFChars(env, path, filename);
    if(!lock) return retVal;

    fib = (FileInfoBlock *)AllocDosObject(DOS_FIB, TAG_DONE);
    if(!fib) {
        UnLock(lock);
        return retVal;
    }
    Forbid();
    Examine(lock, fib);
    if(!IoErr())
        retVal = (jlong)0L;//(fib->fib_DirEntryType >= 0)?JNI_TRUE:JNI_FALSE;
        // COME BACK !!!!
    Permit();
    FreeDosObject(DOS_FIB, fib);
    UnLock(lock);

    return retVal;
#endif /* LINUX / MACOSX */
#else  /* JA_WITHOUT_FILESYSTEM */
    return (jlong)0L;
#endif /* JA_WITHOUT_FILESYSTEM */
}

/**
 * This method sets the file modification date
 *
 * Class:   java_io_VMFile
 * Method:  setLastModified
 * Type:    (Ljava/lang/String;J)Z
 *
 * @param env (JNIEnv *) the environment
 * @param clazz (jclass) the method class (static method)
 * @param path (jstring) the file name
 * @param newtime (jlong) the new date/time
 * @return a success flag
 */
JNIEXPORT jboolean JNICALL Java_java_io_VMFile_setLastModified(JNIEnv *env, jclass clazz, jstring path, jlong newtime) {
    return JNI_FALSE;   // COME BACK !!!!
}

/**
 * This method delets a file
 *
 * Class:   java_io_VMFile
 * Method:  delete
 * Type:    (Ljava/lang/String;)Z
 *
 * @param env (JNIEnv *) the environment
 * @param clazz (jclass) the method class (static method)
 * @param path (jstring) the file name
 * @return a success/failure flag (jboolean)
 */
JNIEXPORT jboolean JNICALL Java_java_io_VMFile_delete(JNIEnv *env, jclass clazz, jstring path) {
#ifndef JA_WITHOUT_FILESYSTEM
#if (JA_TARGETOS == JA_LINUX) || (JA_TARGETOS == JA_MACOSX)
    return JNI_FALSE;   // COME BACK !!!!
#else  /* LINUX / MACOSX */
    char *filename = (char *)((*env)->GetStringUTFChars(env, path, NULL));
    jboolean retVal;

    if(!filename) return JNI_FALSE;
    if(DeleteFile(filename) == DOSFALSE)
        retVal = JNI_FALSE;
    else
        retVal = JNI_TRUE;
    (*env)->ReleaseStringUTFChars(env, path, filename);
    return retVal;
#endif /* LINUX / MACOSX */
#else  /* JA_WITHOUT_FILESYSTEM */
    return JNI_FALSE;
#endif /* JA_WITHOUT_FILESYSTEM */
}

/**
 * This method creates a new folder
 *
 * Class:   java_io_VMFile
 * Method:  mkdir
 * Type:    (Ljava/lang/String;)Z
 *
 * @param env (JNIEnv *) the environment
 * @param clazz (jclass) the method class (static method)
 * @param path (jstring) the file name
 * @return a success/failure flag (jboolean)
 */
JNIEXPORT jboolean JNICALL Java_java_io_VMFile_mkdir(JNIEnv *env, jclass clazz, jstring path) {
#ifndef JA_WITHOUT_FILESYSTEM
#if (JA_TARGETOS == JA_LINUX) || (JA_TARGETOS == JA_MACOSX)
    return JNI_FALSE;   // COME BACK !!!!
#else  /* LINUX / MACOSX */
    char *filename = (char *)((*env)->GetStringUTFChars(env, path, NULL));
    BPTR lock;

    if(!filename) return JNI_FALSE;
    lock = CreateDir(filename);
    (*env)->ReleaseStringUTFChars(env, path, filename);
    if(lock) {
        UnLock(lock);
        return JNI_TRUE;
    }
    return JNI_FALSE;
#endif /* LINUX / MACOSX */
#else  /* JA_WITHOUT_FILESYSTEM */
    return JNI_FALSE;
#endif /* JA_WITHOUT_FILESYSTEM */
}

/**
 * This method renames a file
 *
 * Class:   java_io_VMFile
 * Method:  renameTo
 * Type:    (Ljava/lang/String;Ljava/lang/String;)Z
 *
 * @param env (JNIEnv *) the environment
 * @param clazz (jclass) the method class (static method)
 * @param target (jstring) the target filename
 * @param dest (jstring) the new filename
 * @return a success/failure flag (jboolean)
 */
JNIEXPORT jboolean JNICALL Java_java_io_VMFile_renameTo(JNIEnv *env, jclass clazz, jstring target, jstring dest) {
#ifndef JA_WITHOUT_FILESYSTEM
#if (JA_TARGETOS == JA_LINUX) || (JA_TARGETOS == JA_MACOSX)
    return JNI_FALSE;   // COME BACK !!!!
#else  /* LINUX / MACOSX */
    char *fromStr = (char *)((*env)->GetStringUTFChars(env, target, NULL));
    char *toStr = (char *)((*env)->GetStringUTFChars(env, dest, NULL));
    jboolean retVal = JNI_FALSE;

    if(!fromStr || !toStr) {
        if(fromStr) (*env)->ReleaseStringUTFChars(env, target, fromStr);
        if(toStr) (*env)->ReleaseStringUTFChars(env, target, toStr);
        return JNI_FALSE;
    }

    if(Rename(fromStr, toStr) == DOSFALSE)
        retVal = JNI_FALSE;
    else
        retVal = JNI_TRUE;

    (*env)->ReleaseStringUTFChars(env, target, fromStr);
    (*env)->ReleaseStringUTFChars(env, dest, toStr);
    return retVal;
#endif /* LINUX / MACOSX */
#else  /* JA_WITHOUT_FILESYSTEM */
    return JNI_FALSE;
#endif /* JA_WITHOUT_FILESYSTEM */
}

/**
 * This method returns an array of files inside a path
 *
 * Class:   java_io_VMFile
 * Method:  list
 * Type:    (Ljava/lang/String;)[Ljava/lang/String;
 *
 * @param env (JNIEnv *) the environment
 * @param clazz (jclass) the method class (static method)
 * @param path (jstring) the directory path
 * @return the list of files in the directory (jstringArray)
 */
JNIEXPORT jobjectArray JNICALL Java_java_io_VMFile_list(JNIEnv *env, jclass clazz, jstring path) {
#ifndef JA_WITHOUT_FILESYSTEM
#if (JA_TARGETOS == JA_LINUX) || (JA_TARGETOS == JA_MACOSX)
    return NULL;    // COME BACK !!!!
#else
    BPTR dirLock;
    struct FileInfoBlock *fib;
    int i, count=0;
    char *dirPath;
    jobjectArray retVal = NULL;
    jstring fname;
    jclass strCl = (*env)->FindClass(env, "java/lang/String");

    fib = AllocDosObject(DOS_FIB, TAG_DONE);
    if(!fib) return NULL;

    dirPath = (char *)((*env)->GetStringUTFChars(env, path, NULL));
    if(!dirPath) {
        FreeDosObject(DOS_FIB, fib);
        return NULL;
    }

    // FIRST: Count the number of entries
    dirLock = Lock(dirPath, ACCESS_READ);
    (*env)->ReleaseStringUTFChars(env, path, dirPath);
    if(!dirLock) {
        FreeDosObject(DOS_FIB, fib);
        return NULL;
    }

    if(Examine(dirLock, fib)) {
        while(ExNext(dirLock, fib)) count++;
    }

    // Allocate String Array
    retVal = (*env)->NewObjectArray(env, count, strCl, NULL);
    if(!retVal) {
        UnLock(dirLock);
        FreeDosObject(DOS_FIB, fib);
        return NULL;
    }
    count = 0;

    if(Examine(dirLock, fib)) {
        while(ExNext(dirLock, fib)) {
            fname = (*env)->NewStringUTF(env, (const char *)fib->fib_FileName);
            (*env)->SetObjectArrayElement(env, retVal, count++, fname);
        }
    }

    UnLock(dirLock);
    FreeDosObject(DOS_FIB, fib);
    return retVal;
#endif /* LINUX / MACOSX */
#else  /* JA_WITHOUT_FILESYSTEM */
    return NULL;
#endif /* JA_WITHOUT_FILESYSTEM */
}

/**
 * This method returns an array containing all root "drives" of the
 * system
 *
 * Class:   java_io_VMFile
 * Method:  listRoots
 * Type:    ()[Ljava/io/File;
 *
 * @param env (JNIEnv *) the environment
 * @param clazz (jclass) the method class (static method)
 * @return the array of root dirs ([File /jobjectArray)
 */
JNIEXPORT jobjectArray JNICALL Java_java_io_VMFile_listRoots(JNIEnv *env, jclass clazz) {
#ifndef JA_WITHOUT_FILESYSTEM
    jobjectArray retVal = NULL;
    jclass fileCl = (*env)->FindClass(env, "java/io/File");
    jmethodID id = (*env)->GetMethodID(env, fileCl, "<init>", "(Ljava/lang/String;)V");
#if (JA_TARGETOS == JA_LINUX) || (JA_TARGETOS == JA_MACOSX)
    jstring name = (*env)->NewStringUTF(env, "/");
    jobject flObj = (*env)->NewObject(env, fileCl, id, name);

    retVal = (*env)->NewObjectArray(env, 1, fileCl, NULL);
    if(retVal) (*env)->SetObjectArrayElement(env, retVal, 0, flObj);

    return retVal;
#else  /* LINUX / MACOSX */
    jstring name;
    jobject fileObj;
    int i,count = 0;
    DosList *dl = LockDosList(LDF_VOLUMES|LDF_READ);
    char realname[256];
    char *dosName;

    // first, count:
    while((dl = NextDosEntry(dl, LDF_VOLUMES))) count++;
    UnLockDosList(LDF_VOLUMES|LDF_READ);

    retVal = (*env)->NewObjectArray(env, count, fileCl, NULL);
    if(!retVal) return NULL;
    count = 0;

    dl = LockDosList(LDF_VOLUMES|LDF_READ);
    while((dl = NextDosEntry(dl, LDF_VOLUMES))) {
        dosName = (char *)BADDR(dl->dol_Name);
        if(dosName) {
            for(i=0;i<dosName[0];i++) realname[i] = dosName[i+1];
            realname[dosName[0]] = ':';
            realname[dosName[0]+1] = 0;

            name = (*env)->NewStringUTF(env, realname);
            fileObj = (*env)->NewObject(env, fileCl, id, name);

            (*env)->SetObjectArrayElement(env, retVal, count++, fileObj);
        }
    }
    UnLockDosList(LDF_VOLUMES|LDF_READ);

    return retVal;
#endif /* LINUX / MACOSX */
#else  /* JA_WITHOUT_FILESYSTEM */
    return NULL;
#endif /* JA_WITHOUT_FILESYSTEM */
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
    jstring message;
    jmethodID id;
    jthrowable ex;

    if(!cl) return;

    if(msg) {
        message = (*env)->NewStringUTF(env, msg);
        id = (*env)->GetMethodID(env, cl, "<init>", "(Ljava/lang/String;)V");
        ex = (*env)->NewObject(env, cl, id, message);
    }
    else {
        id = (*env)->GetMethodID(env, cl, "<init>", "()V");
        ex = (*env)->NewObject(env, cl, id);
    }

    if(ex) (*env)->Throw(env, ex);
}



