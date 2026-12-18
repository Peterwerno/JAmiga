/*
 * File:    java-nio/gnu_java_nio_VMPipe.c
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
 * gnu.java.nio.VMPipe
 */

#include "gnu_java_nio_VMPipe.h"
#include "gnu_java_nio_channels_FCI.h"
#include "jni.h"

/* used by the debug Printf() calls; defined in the library's main file */
extern struct DOSBase *DOSBase;

/**
 * This method should initialize the pipe
 *
 * Class:   gnu_java_nio_VMPipe
 * Method:  init
 * Type:    (Lgnu/java/nio/PipeImpl;Ljava/nio/channels/spi/SelectorProvider;)V
 *
 * @param env (JNIEnv *) the environment
 * @param cls (jclass) the class
 * @param self (jobject)
 * @param provider (jobject)
 */
JNIEXPORT void JNICALL Java_gnu_java_nio_VMPipe_init(JNIEnv *env, jclass cls, jobject self, jobject provider) {
Printf("java.nio.VMPipe.exception.1\n");
    ThrowException(env, "java/io/IOException", "gnu.java.nio.VMPipe.init not implemented!");
}





