/*
 * File:    java-nio/gnu_java_nio_ServSock.c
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
 * Peter Werno
 * Alpenroderstr. 26
 * 65936 Frankfurt
 * Germany
 *
 * info -at- jamiga -dot- org
 */

/*
 * This file implements the native methods of the class
 * gnu.java.nio.NIOServerSocket
 */

#include "gnu_java_nio_ServSock.h"
#include "gnu_java_nio_channels_FCI.h"
#include "jni.h"

/* used by the debug Printf() calls; defined in the library's main file */
extern struct DOSBase *DOSBase;

/**
 * This method should return a plain socket implementation
 *
 * Class:   gnu_java_nio_NIOServerSocket
 * Method:  getPlainSocketImpl
 * Type:    ()Lgnu/java/net/PlainSocketImpl;
 *
 * @param env (JNIEnv *) the environment
 * @param obj (jobject) the "this" object
 * @return the socket implementation
 */
JNIEXPORT jobject JNICALL Java_gnu_java_nio_NIOServerSocket_getPlainSocketImpl(JNIEnv *env, jobject obj) {
Printf("java.nio.ServerSocket.exception.1\n");
    ThrowException(env, "java/io/IOException", "gnu.java.nio.NIOServerSocket.getPlainSocketImpl not implemented!");
    return NULL;
}



