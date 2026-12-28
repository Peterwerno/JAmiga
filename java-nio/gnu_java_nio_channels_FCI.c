/*
 * File:    java-nio/gnu_java_nio_channels_FCI.c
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
 * This file implements the native methods of the class
 * gnu.java.nio.channels.FileChannelImpl
 */

#include <proto/exec.h>
#include <proto/dos.h>

#include "gnu_java_nio_channels_FCI.h"
#include "amigapath.h"
#include "natives.h"
#include "jni.h"

#define FILECHANNELIMPL_READ    1
#define FILECHANNELIMPL_WRITE   2
#define FILECHANNELIMPL_APPEND  4
#define FILECHANNELIMPL_DIRECT  0x100   /* not in Java: write without a buffer */

#define FILECHANNELIMPL_FILEOPEN_FLAG_READ      1
#define FILECHANNELIMPL_FILEOPEN_FLAG_WRITE     2
#define FILECHANNELIMPL_FILEOPEN_FLAG_APPEND    4
#define FILECHANNELIMPL_FILEOPEN_FLAG_EXCL      8
#define FILECHANNELIMPL_FILEOPEN_FLAG_SYNC      16
#define FILECHANNELIMPL_FILEOPEN_FLAG_DSYNC     32

#define IO_EXCEPTION    "java/io/IOException"

extern struct DOSBase *DOSBase;
extern struct ExecBase *SysBase;


static jfieldID native_fd_fieldID;
static jfieldID mode_fieldID;

/**
 * Returns the fd "id" from an FileChannelImpl object
 *
 * @param env (JNIEnv *) the environment
 * @param obj (jobject) the object
 * @return the fd (int)
 */
static jint get_native_fd(JNIEnv *env, jobject obj) {
    return (*env)->GetIntField(env, obj, native_fd_fieldID);
}

/*
 * Writing goes through the buffer of dos.library (FWrite), but Seek(),
 * Read() and SetFileSize() do not know it. For a file that is open for
 * writing it must be empty before them (RandomAccessFile "rw").
 */
static void FlushWritten(JNIEnv *env, jobject obj, BPTR file) {
    if((*env)->GetIntField(env, obj, mode_fieldID) & (FILECHANNELIMPL_WRITE | FILECHANNELIMPL_APPEND)) Flush(file);
}

/**
 * Text for the console must appear at once, not only with the next line
 * end: a prompt ("> ") before the program reads the answer. The same is true
 * if another program reads it (Runtime.exec(), PIPE:), see init().
 */
static void ShowWritten(JNIEnv *env, jobject obj, BPTR file) {
    if(((*env)->GetIntField(env, obj, mode_fieldID) & FILECHANNELIMPL_DIRECT) || IsInteractive(file)) Flush(file);
}

/**
 * This method throws an exception
 *
 * @param env (JNIEnv *) the environment
 * @param exc (char *) the exception class
 * @param msg (char *) a message
 */
void ThrowException(JNIEnv *env, char *exc, char *msg) {
    jclass clazz;
    jmethodID constructor;
    jstring msgStr;
    jobject thr;

    clazz = (*env)->FindClass(env, exc);
    if(!clazz) return;

    if(msg) {
        constructor = (*env)->GetMethodID(env, clazz, "<init>", "(Ljava/lang/String;)V");
        if(!constructor) return;

        msgStr = (*env)->NewStringUTF(env, msg);

        thr = (*env)->NewObject(env, clazz, constructor, msgStr);
    }
    else {
        constructor = (*env)->GetMethodID(env, clazz, "<init>", "()V");
        if(!constructor) return;

        thr = (*env)->NewObject(env, clazz, constructor);
    }

    if(thr) (*env)->Throw(env, thr);
}

/**
 * This method initializes the FileChannelImpl class on the native
 * side
 *
 * Class:   gnu.java.nio.channels.FileChannelImpl
 * Method:  init
 * Type:    ()V
 * STATICMETHOD
 *
 * @param env (JNIEnv *) the environment
 * @param frame (struct MethodFrame *)
 */
JNIEXPORT void JNICALL Java_gnu_java_nio_channels_FileChannelImpl_init(JNIEnv *env, jclass clazz) {
    jclass clazz_fc;
    jfieldID field;
    jmethodID constructor;
    jobject obj;

    // Obtaining stream
    BPTR outStream = 0;
    BPTR inStream = 0;
    int outMode = FILECHANNELIMPL_WRITE;

    clazz_fc = (*env)->FindClass(env, "de/jamiga/io/IOInfo");
    field = (*env)->GetStaticFieldID(env, clazz_fc, "STDOUT", "I");
    if(field) outStream = (BPTR)(*env)->GetStaticIntField(env, clazz_fc, field);
    field = (*env)->GetStaticFieldID(env, clazz_fc, "STDIN", "I");
    if(field) inStream  = (BPTR)(*env)->GetStaticIntField(env, clazz_fc, field);


    clazz_fc = (*env)->FindClass(env, "gnu/java/nio/channels/FileChannelImpl");
    if(!clazz_fc) {
JA_DEBUGTRACE("java.nio.channels.FileChannelImpl.exception.1\n");
        ThrowException(env, IO_EXCEPTION, "Internal Error");
        return;
    }

    field = (*env)->GetFieldID(env, clazz_fc, "fd", "I");
    if(!field) {
JA_DEBUGTRACE("java.nio.channels.FileChannelImpl.exception.2\n");
        ThrowException(env, IO_EXCEPTION, "Internal Error");
        return;
    }

    native_fd_fieldID = field;
    mode_fieldID = (*env)->GetFieldID(env, clazz_fc, "mode", "I");
    if(!mode_fieldID) return;

    constructor = (*env)->GetMethodID(env, clazz_fc, "<init>", "(II)V");
    if(!constructor) return;

#define INIT_FIELD(FIELDNAME, FDVALUE, MODE)                    \
    field = (*env)->GetStaticFieldID(env, clazz_fc, FIELDNAME,  \
            "Lgnu/java/nio/channels/FileChannelImpl;");         \
    if(!field) return;                                          \
    obj = (*env)->NewObject(env, clazz_fc, constructor, FDVALUE, MODE);    \
    if(!obj) return;                                            \
    (*env)->SetStaticObjectField(env, clazz_fc, field, obj);       \
    if((*env)->ExceptionOccurred(env)) return;

    INIT_FIELD("in", inStream, FILECHANNELIMPL_READ);
    // Only a file has a position
    if(outStream && Seek(outStream, 0, OFFSET_CURRENT) < 0) outMode |= FILECHANNELIMPL_DIRECT;
    INIT_FIELD("out", outStream, outMode);
    INIT_FIELD("err", outStream, outMode);

#undef INIT_FIELD
}

/**
 * This method writes something to a (file) stream
 *
 * Class:   gnu_java_nio_channels_FCI
 * Method:  write
 * Type:    (I)V
 *
 * @param env (JNIEnv *) the environment
 * @param obj (jobject) the "this" object
 * @param value (jint) the value to write
 */
JNIEXPORT void JNICALL Java_gnu_java_nio_channels_FileChannelImpl_write__I(JNIEnv *env, jobject obj, jint value) {
    jclass clazz_fc;
    jfieldID field;

    // Obtaining stream
    BPTR myStream = 0;

    clazz_fc = (*env)->GetObjectClass(env, obj);
    field = (*env)->GetFieldID(env, clazz_fc, "fd", "I");
    myStream = (BPTR)((*env)->GetIntField(env, obj, field));

    if(!myStream || ((int)myStream == -1)) {
JA_DEBUGTRACE("java.nio.channels.FileChannelImpl.exception.3\n");
        ThrowException(env, "java/io/IOException", "stream not open");
        return;
    }

    // (this was FPrintf(), which lost every 0 and '%')
    FPutC(myStream, value & 0xFF);
    ShowWritten(env, obj, myStream);
}

/**
 * This method writes an array of bytes to a (file) stream
 *
 * Class:   gnu_java_nio_channels_FCI
 * Method:  write
 * Type:    ([BII)V
 *
 * @param env (JNIEnv *) the environment
 * @param obj (jobject) the "this" object
 * @param buffer (jbyteArray) the byte array
 * @param offset (jint) where in the array to start
 * @param length (jint) how many bytes to write
 */
JNIEXPORT void JNICALL Java_gnu_java_nio_channels_FileChannelImpl_write___3BII(JNIEnv *env, jobject obj, jbyteArray buffer, jint offset, jint length) {
    jint arrLen = (*env)->GetArrayLength(env, buffer);
    jbyte *content;
    jclass clazz_fc;
    jfieldID field;

    // Obtaining stream
    BPTR myStream = 0;

    clazz_fc = (*env)->GetObjectClass(env, obj);
    field = (*env)->GetFieldID(env, clazz_fc, "fd", "I");
    myStream = (BPTR)((*env)->GetIntField(env, obj, field));

    if(!myStream || ((int)myStream == -1)) {
JA_DEBUGTRACE("java.nio.channels.FileChannelImpl.exception.4\n");
        ThrowException(env, "java/io/IOException", "stream not open");
        return;
    }

    if((offset < 0) || (length < 0) || (offset+length > arrLen)) {
JA_DEBUGTRACE("java.nio.channels.FileChannelImpl.exception.5\n");
        ThrowException(env, "java/lang/ArrayIndexOutOfBoundsException", NULL);
        return;
    }

    if(length == 0) return;     // FWrite() divides by it
    content = (*env)->GetByteArrayElements(env, buffer, NULL);

    FWrite(myStream, &content[offset], length, 1);
    ShowWritten(env, obj, myStream);

    (*env)->ReleaseByteArrayElements(env, buffer, content, 0);
}

/*
 * Opens an existing file for reading and writing, or creates a new one.
 * MODE_READWRITE should do both, but not every file system does (that of AROS
 * only opens).
 */
static BPTR OpenOrCreate(char *fileName) {
    BPTR file = Open(fileName, MODE_READWRITE);
    if(!file && IoErr() == ERROR_OBJECT_NOT_FOUND) file = Open(fileName, MODE_NEWFILE);
    return file;
}

/**
 * This method opens a file and returns the file object pointer
 *
 * Class:   gnu_java_nio_channels_FCI
 * Method:  open
 * Type:    (Ljava/lang/String;I)I
 *
 * @param env (JNIEnv *) the environment
 * @param obj (jobject) the "this" object
 * @param name (jstring) the name of the file
 * @param mode (jint) the mode of the file
 * @return the file object pointer (jint)
 */
JNIEXPORT jint JNICALL Java_gnu_java_nio_channels_FileChannelImpl_open(JNIEnv *env, jobject obj, jstring name, jint mode) {
    char *fileName = (char *)((*env)->GetStringUTFChars(env, name, NULL));

    BPTR file = 0;

    if(!fileName) return 0;
    AmigaPath(fileName);

    // mode is a set of flags: FileOutputStream(name, true) gives
    // WRITE|APPEND, RandomAccessFile "rw" READ|WRITE
    if(mode & FILECHANNELIMPL_FILEOPEN_FLAG_APPEND) {
        file = OpenOrCreate(fileName);
        if(file) Seek(file, 0, OFFSET_END);
    }
    else if((mode & FILECHANNELIMPL_FILEOPEN_FLAG_WRITE) && (mode & FILECHANNELIMPL_FILEOPEN_FLAG_READ))
        file = OpenOrCreate(fileName);
    else if(mode & FILECHANNELIMPL_FILEOPEN_FLAG_WRITE)
        file = Open(fileName, MODE_NEWFILE);
    else
        file = Open(fileName, MODE_OLDFILE);

    if(!file) {
JA_DEBUGTRACE("java.nio.channels.FileChannelImpl.exception.6\n");
        ThrowException(env, "java/io/FileNotFoundException", fileName);
    }

    (*env)->ReleaseStringUTFChars(env, name, fileName);

    return (jint)file;
}

/*
 * Read() on a console waits until the user has typed a line, and the thread
 * cannot be ended until then. So this waits for the line, and gives the VM
 * the chance to end the thread (after a CTRL-C) meanwhile.
 */
static int ReadInput(JNIEnv *env, BPTR file, void *buffer, int length) {
    void (*poll)(JNIEnv *) = (void (*)(JNIEnv *))(*env)->reserved2;

    if(poll && IsInteractive(file))
        while(!WaitForChar(file, 200000)) poll(env);
    return Read(file, buffer, length);
}

/**
 * This method reads a single byte from a stream
 *
 * Class:   gnu_java_nio_channels_FCI
 * Method:  read
 * Type:    ()I
 *
 * @param env (JNIEnv *) the environment
 * @param obj (jobject) the "this" object
 * @return the byte that was read (jint)
 */
JNIEXPORT jint JNICALL Java_gnu_java_nio_channels_FileChannelImpl_read(JNIEnv *env, jobject obj) {
    jclass clazz_fc = (*env)->GetObjectClass(env, obj);
    jfieldID field = (*env)->GetFieldID(env, clazz_fc, "fd", "I");
    BPTR file = (BPTR)((*env)->GetIntField(env, obj, field));
    int read=-1;
    unsigned char result;

    if(!file) {
JA_DEBUGTRACE("java.nio.channels.FileChannelImpl.exception.7\n");
        ThrowException(env, "java/io/IOException", "stream not open");
        return -1;
    }

    FlushWritten(env, obj, file);
    read = ReadInput(env, file, &result, 1);
    if(read <= 0) {
        return -1;
    }

    return (jint)result;
}

/**
 * This method reads a number of bytes into an array
 *
 * Class:   gnu_java_nio_channels_FCI
 * Method:  read
 * Type:    ([BII)J
 *
 * @param env (JNIEnv *) the environment
 * @param obj (jobject) the "this" object
 * @param arr (jbyteArray) the array that should be filled
 * @param offset (jint) where to start filling
 * @param length (jint) the number of bytes to read into the array
 * @return the number of actual bytes read (jlong)
 */
JNIEXPORT jint JNICALL Java_gnu_java_nio_channels_FileChannelImpl_read2(JNIEnv *env, jobject obj, jbyteArray arr, jint offset, jint length) {
    jclass clazz_fc = (*env)->GetObjectClass(env, obj);
    jfieldID field = (*env)->GetFieldID(env, clazz_fc, "fd", "I");
    BPTR file = (BPTR)((*env)->GetIntField(env, obj, field));
    jbyte *buffer;
    jint retVal = 0;
    int arrayLen = (*env)->GetArrayLength(env, arr);

    if(!field) {
JA_DEBUGTRACE("java.nio.channels.FileChannelImpl.exception.8\n");
        ThrowException(env, "java/io/IOException", "stream not open");
        return -1;
    }

    if(offset < 0 || length < 0 || (offset + length) > arrayLen) {
JA_DEBUGTRACE("java.nio.channels.FileChannelImpl.exception.9\n");
        ThrowException(env, "java/lang/ArrayIndexOutOfBoundsException", NULL);
        return -1;
    }
    if(length == 0) return 0;

    buffer = AllocVec(length, MEMF_PUBLIC);
    if(!buffer) {
        ThrowException(env, "java/lang/OutOfMemoryError", NULL);
        return -1;
    }
    FlushWritten(env, obj, file);
    retVal = ReadInput(env, file, buffer, length);

    // Read() gives 0 at the end of the file, Java wants -1
    if(retVal > 0)
        (*env)->SetByteArrayRegion(env, arr, offset, retVal, buffer);
    FreeVec(buffer);

    if(retVal < 0) {
        ThrowException(env, "java/io/IOException", "read error");
        return -1;
    }
    return retVal > 0 ? retVal : -1;
}

/**
 * This method returns the number of bytes that are available on
 * a stream
 *
 * Class:   gnu_java_nio_channels_FCI
 * Method:  available
 * Type:    ()I
 *
 * @param env (JNIEnv *) the environment
 * @param obj (jobject) the stream object (this)
 * @return the number of bytes that are immediately available (int)
 */
JNIEXPORT jint JNICALL Java_gnu_java_nio_channels_FileChannelImpl_available(JNIEnv *env, jobject obj) {
    int current;
    int length;
    BPTR file = (BPTR)get_native_fd(env, obj);

    if(!file) {
JA_DEBUGTRACE("java.nio.channels.FileChannelImpl.exception.10\n");
        ThrowException(env, "java/io/IOException", "stream not open");
        return 0;
    }

    FlushWritten(env, obj, file);
    // Move to EOF and find out current position by that. Consoles and
    // pipes cannot seek: nothing is known to be available then (0, as in
    // Java), which is no error.
    current = Seek(file, 0, OFFSET_END);
    if(current < 0) return 0;

    // Now move back and find out file length
    length = Seek(file, current, OFFSET_BEGINNING);
    if(length < 0) return 0;

    // now return available bytes
    return length - current;
}

/**
 * This method returns the current position in a stream
 *
 * Class:   gnu_java_nio_channels_FCI
 * Method:  implPosition
 * Type:    ()J
 *
 * @param env (JNIEnv *) the environment
 * @param obj (jobject) the "this" object
 * @return the current position
 */
JNIEXPORT jlong JNICALL Java_gnu_java_nio_channels_FileChannelImpl_implPosition(JNIEnv *env, jobject obj) {
    int current;
    BPTR file = (BPTR)get_native_fd(env, obj);

    if(!file) {
JA_DEBUGTRACE("java.nio.channels.FileChannelImpl.exception.13\n");
        ThrowException(env, "java/io/IOException", "stream not open");
        return 0;
    }

    FlushWritten(env, obj, file);
    current = Seek(file, 0, OFFSET_CURRENT);

    if(current < 0) {
JA_DEBUGTRACE("java.nio.channels.FileChannelImpl.exception.14\n");
        ThrowException(env, "java/io/IOException", NULL);
        return 0L;
    }

    return (jlong)current;
}

/**
 * This method sets the current position within a stream
 *
 * Class:   gnu_java_nio_channels_FCI
 * Method:  seek
 * Type:    (J)V
 *
 * @param env (JNIEnv *) the environment
 * @param obj (jobject) the "this" object
 * @param newPosition (jlong) the new position
 */
JNIEXPORT void JNICALL Java_gnu_java_nio_channels_FileChannelImpl_seek(JNIEnv *env, jobject obj, jlong newPosition) {
    BPTR file = (BPTR)get_native_fd(env, obj);

    if(!file) {
JA_DEBUGTRACE("java.nio.channels.FileChannelImpl.exception.15\n");
        ThrowException(env, "java/io/IOException", "stream not open");
        return;
    }

    FlushWritten(env, obj, file);
    if(Seek(file, (int)newPosition, OFFSET_BEGINNING) < 0) {
JA_DEBUGTRACE("java.nio.channels.FileChannelImpl.exception.16\n");
        ThrowException(env, "java/io/IOException", NULL);
    }
}

/**
 * This method sets the filesize
 *
 * Class:   gnu_java_nio_channels_FCI
 * Method:  implTruncate
 * Type:    (J)V
 *
 * @param env (JNIEnv *) the environment
 * @param obj (jobject) the "this" object
 * @param size (jlong) the new size of the file
 */
JNIEXPORT void JNICALL Java_gnu_java_nio_channels_FileChannelImpl_implTruncate(JNIEnv *env, jobject obj, jlong size) {
    BPTR file = (BPTR)get_native_fd(env, obj);

    if(!file) {
JA_DEBUGTRACE("java.nio.channels.FileChannelImpl.exception.17\n");
        ThrowException(env, "java/io/IOException", "stream not open");
        return;
    }

    FlushWritten(env, obj, file);
    if(SetFileSize(file, (int)size, OFFSET_BEGINNING) < 0) {
JA_DEBUGTRACE("java.nio.channels.FileChannelImpl.exception.18\n");
        ThrowException(env, "java/io/IOException", NULL);
    }
}

/**
 * The following method should unlock a file in a certain region.
 *
 * Class:   gnu_java_nio_channels_FCI
 * Method:  unlock
 * Type:    (JJ)V
 *
 * @param env (JNIEnv *) the environment
 * @param obj (jobject) the "this" object
 * @param pos (jlong) the start position
 * @param len (jlong) the length
 */
JNIEXPORT void JNICALL Java_gnu_java_nio_channels_FileChannelImpl_unlock(JNIEnv *env, jobject obj, jlong pos, jlong len) {
    // COME BACK !!!!
    return;
}

/**
 * This method returns the size of the file
 *
 * Class:   gnu_java_nio_channels_FCI
 * Method:  size
 * Type:    ()J
 *
 * @param env (JNIEnv *) the environment
 * @param obj (jobject) the "this" object
 * @return the length/size of the file (jlong)
 */
JNIEXPORT jlong JNICALL Java_gnu_java_nio_channels_FileChannelImpl_size(JNIEnv *env, jobject obj) {
    BPTR file = (BPTR)get_native_fd(env, obj);
    int current;
    int length;

    if(!file) {
JA_DEBUGTRACE("java.nio.channels.FileChannelImpl.exception.19\n");
        ThrowException(env, "java/io/IOException", "stream not open");
        return (jlong)0;
    }

    FlushWritten(env, obj, file);
    current = Seek(file, 0, OFFSET_END);
    if(current < 0) {
JA_DEBUGTRACE("java.nio.channels.FileChannelImpl.exception.20\n");
        ThrowException(env, "java/io/IOException", NULL);
        return (jlong)0;
    }

    length = Seek(file, current, OFFSET_BEGINNING);
    if(length < 0) {
JA_DEBUGTRACE("java.nio.channels.FileChannelImpl.exception.21\n");
        ThrowException(env, "java/io/IOException", NULL);
        return (jlong)0;
    }

    return (jlong)length;
}

/**
 * This method closes the stream
 *
 * Class:   gnu_java_nio_channels_FCI
 * Method:  implCloseChannel
 * Type:    ()V
 *
 * @param env (JNIEnv *) the environment
 * @param obj (jobject) the "this" object
 */
JNIEXPORT void JNICALL Java_gnu_java_nio_channels_FileChannelImpl_implCloseChannel(JNIEnv *env, jobject obj) {
    BPTR file = (BPTR)get_native_fd(env, obj);
    jclass cls = (*env)->FindClass(env, "de/jamiga/io/IOInfo");
    jfieldID field = (*env)->GetStaticFieldID(env, cls, "STDIN", "I");
    BPTR stdio = (BPTR)((*env)->GetStaticIntField(env, cls, field));

    // Make sure not to close stdin/out
    if(stdio == file) return;
    field = (*env)->GetStaticFieldID(env, cls, "STDOUT", "I");
    stdio = (BPTR)((*env)->GetStaticIntField(env, cls, field));
    if(stdio == file) return;

    // -1: never opened (e.g. the open failed); closing twice is harmless
    if(!file || (jint)file == -1) return;

    Close(file);
    (*env)->SetIntField(env, obj, native_fd_fieldID, -1);
}

/**
 * This method returns a mapped byte buffer.... COME BACK !!!!
 * I have *NO IDEA* what this is for !!!!
 *
 * Class:   gnu_java_nio_channels_FCI
 * Method:  mapImpl
 * Type:    (CJI)Ljava/nio/MappedByteBuffer;
 *
 * @param env (JNIEnv *) the environment
 * @param obj (jobject) the "this" object
 * @param mode (jchar)
 * @param position (jlong)
 * @param size (jint)
 * @return the mapped byte buffer (jobject)
 */
JNIEXPORT jobject JNICALL Java_gnu_java_nio_channels_FileChannelImpl_mapImpl(JNIEnv *env, jobject obj, jchar mode, jlong position, jint size) {
    // COME BACK !!!!
JA_DEBUGTRACE("java.nio.channels.FileChannelImpl.exception.23\n");
    ThrowException(env, "java/io/IOException", "not implemented!");
    return NULL;
}

/**
 * This method should lock a certain position within a file
 *
 * Class:   gnu_java_nio_channels_FCI
 * Method:  lock
 * Type:    (JJZZ)Z
 *
 * @param env (JNIEnv *) the environment
 * @param obj (jobject) the "this" object
 * @param position (jlong)
 * @param size (jlong)
 * @param shared (jboolean)
 * @param Wait (jboolean)
 * @return a success/failure flag (jboolean)
 */
JNIEXPORT jboolean JNICALL Java_gnu_java_nio_channels_FileChannelImpl_lock(JNIEnv *env, jobject obj, jlong position, jlong size, jboolean shared, jboolean wait) {
    // COME BACK !!!!
    return JNI_TRUE;
}


