/*
 * File:    java-nio/gnu_java_nio_channels_FCI.h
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
 * This file contains structures and definitions for the native methods
 * of the class gnu.java.nio.channels.FileChannelImpl
 */

#ifndef JAMIGA_GNU_JAVA_NIO_CHANNELS_FILECHANNELIMPL_H
#define JAMIGA_GNU_JAVA_NIO_CHANNELS_FILECHANNELIMPL_H

#include "natives.h"
#include "jni.h"

// Helping methods
void ThrowException(JNIEnv *env, char *exc, char *msg);

// JNI Methods
JNIEXPORT void JNICALL Java_gnu_java_nio_channels_FileChannelImpl_init(JNIEnv *env, jclass clazz);
JNIEXPORT void JNICALL Java_gnu_java_nio_channels_FileChannelImpl_write__I(JNIEnv *env, jobject obj, jint value);
JNIEXPORT void JNICALL Java_gnu_java_nio_channels_FileChannelImpl_write___3BII(JNIEnv *env, jobject obj, jbyteArray buffer, jint offset, jint length);
JNIEXPORT jint JNICALL Java_gnu_java_nio_channels_FileChannelImpl_open(JNIEnv *env, jobject obj, jstring name, jint mode);
JNIEXPORT jint JNICALL Java_gnu_java_nio_channels_FileChannelImpl_read(JNIEnv *env, jobject obj);
JNIEXPORT jint JNICALL Java_gnu_java_nio_channels_FileChannelImpl_read2(JNIEnv *env, jobject obj, jbyteArray buffer, jint offset, jint length);
JNIEXPORT jint JNICALL Java_gnu_java_nio_channels_FileChannelImpl_available(JNIEnv *env, jobject obj);
JNIEXPORT jlong JNICALL Java_gnu_java_nio_channels_FileChannelImpl_implPosition(JNIEnv *env, jobject obj);
JNIEXPORT void JNICALL Java_gnu_java_nio_channels_FileChannelImpl_seek(JNIEnv *env, jobject obj, jlong newPosition);
JNIEXPORT void JNICALL Java_gnu_java_nio_channels_FileChannelImpl_implTruncate(JNIEnv *env, jobject obj, jlong size);
JNIEXPORT void JNICALL Java_gnu_java_nio_channels_FileChannelImpl_unlock(JNIEnv *env, jobject obj, jlong pos, jlong len);
JNIEXPORT jlong JNICALL Java_gnu_java_nio_channels_FileChannelImpl_size(JNIEnv *env, jobject obj);
JNIEXPORT void JNICALL Java_gnu_java_nio_channels_FileChannelImpl_implCloseChannel(JNIEnv *env, jobject obj);
JNIEXPORT jobject JNICALL Java_gnu_java_nio_channels_FileChannelImpl_mapImpl(JNIEnv *env, jobject obj, jchar mode, jlong position, jint size);
JNIEXPORT jboolean JNICALL Java_gnu_java_nio_channels_FileChannelImpl_lock(JNIEnv *env, jobject obj, jlong position, jlong size, jboolean shared, jboolean wait);

#endif /* JAMIGA_GNU_JAVA_NIO_CHANNELS_FILECHANNELIMPL_H */


