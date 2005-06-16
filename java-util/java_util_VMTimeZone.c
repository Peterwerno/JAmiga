/*
 * File:    java-util/java_util_VMTimeZone.c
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
 * This file contains the implementation of native methods of
 * the class java.util.VMTimeZone
 */

#include "jni.h"
#include "java_util_VMTimeZone.h"

/**
 * This method returns the timezone of the system.
 *
 * Class:   java_util_VMTimeZone
 * Method:  getSystemTimeZoneId
 * Type:    ()Ljava/lang/String;
 *
 * @param env (JNIEnv *) the environment
 * @param clazz (jclass) the method class (static method)
 * @return the system timezone
 */
JNIEXPORT jstring JNICALL Java_java_util_VMTimeZone_getSystemTimeZoneId(JNIEnv *env, jclass clazz) {
    // COME BACK !!!!

    return (*env)->NewStringUTF(env, "GMT");
}



