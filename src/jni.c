/*
 * File:    src/jni.c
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
 * This file implements the JNI methods as required by jni.h
 */

#include <proto/exec.h>
#include <proto/dos.h>

#include <stdlib.h>
#include "jit.h"
#include "jni.h"
#ifdef JAMIGA_JDK17
#include "../java17/java17.h"
#endif
#include "jnienv.h"
#include "vmprof.h"
#include "gc.h"
#include "monitor.h"
#include "interpreter.h"
#include "libs.h"

#include "natives.h"
#include "java_lang_reflect_Array.h"
#include "java_lang_reflect_Const.h"
#include "java_lang_reflect_Field.h"
#include "java_lang_reflect_Meth.h"
#include "java_lang_Object.h"
#include "java_lang_VMClass.h"
#include "java_lang_VMClassLoader.h"
#include "java_lang_VMObject.h"
#include "java_lang_VMProcess.h"
#include "java_lang_VMRuntime.h"
#include "java_lang_VMSecurityMgr.h"
#include "java_lang_VMSystem.h"
#include "java_lang_VMThread.h"
#include "ctrlc.h"
#include "threads.h"

/**
 * These variables store the virtual machines array
 */
JavaVM **createdVMs = NULL;
int vmCount = 0;
int arraySize = 0;


jint Java_TestNative_nativeMethod(JNIEnv *env, jclass clazz, jint i) {
    printf("Inside native method, parameter: %i\n", i);
    return 4321;
}                              

/**
 * These variables store native method information for native methods that
 * are directly linked into the vm
 */


static struct JNINativeMethod vmNativeMethodList[] = {
        {
                "TestNative",
                "nativeMethod",
                "(I)I",
                &Java_TestNative_nativeMethod,
                0,
        },
#ifndef JAMIGA_JDK17	/* (those of java17/ instead) */
/* Native methods of java.lang.reflect.Array */
	{
		"java/lang/reflect/Array",
		"createObjectArray",
		"(Ljava/lang/Class;I)Ljava/lang/Object;",
		&JAmiga_java_lang_reflect_Array_createObjectArray,
		NATIVE_METHOD_JAMIGASPECIAL
	},
/* Native methods of java.lang.reflect.Constructor */
	{
		"java/lang/reflect/Constructor",
		"getModifiers",
		"()I",
		&JAmiga_java_lang_reflect_Constructor_getModifiers,
		NATIVE_METHOD_JAMIGASPECIAL
	},
	{
		"java/lang/reflect/Constructor",
		"constructNative",
		"([Ljava/lang/Object;Ljava/lang/Class;I)Ljava/lang/Object;",
		&JAmiga_java_lang_reflect_Constructor_constructNative,
		NATIVE_METHOD_JAMIGASPECIAL
	},
/* Native methods of java.lang.reflect.Field */
	{
		"java/lang/reflect/Field",
		"getModifiers",
		"()I",
		&JAmiga_java_lang_reflect_Field_getModifiers,
		NATIVE_METHOD_JAMIGASPECIAL
	},
	{
		"java/lang/reflect/Field",
		"getType",
		"()Ljava/lang/Class;",
		&JAmiga_java_lang_reflect_Field_getType,
		NATIVE_METHOD_JAMIGASPECIAL
	},
	{
		"java/lang/reflect/Field",
		"get",
		"(Ljava/lang/Object;)Ljava/lang/Object;",
		&JAmiga_java_lang_reflect_Field_get,
		NATIVE_METHOD_JAMIGASPECIAL
	},
	{
		"java/lang/reflect/Field",
		"getBoolean",
		"(Ljava/lang/Object;)Z",
		&JAmiga_java_lang_reflect_Field_getBoolean,
		NATIVE_METHOD_JAMIGASPECIAL
	},
	{
		"java/lang/reflect/Field",
		"getByte",
		"(Ljava/lang/Object;)B",
		&JAmiga_java_lang_reflect_Field_getByte,
		NATIVE_METHOD_JAMIGASPECIAL
	},
	{
		"java/lang/reflect/Field",
		"getChar",
		"(Ljava/lang/Object;)C",
		&JAmiga_java_lang_reflect_Field_getChar,
		NATIVE_METHOD_JAMIGASPECIAL
	},
	{
		"java/lang/reflect/Field",
		"getShort",
		"(Ljava/lang/Object;)S",
		&JAmiga_java_lang_reflect_Field_getShort,
		NATIVE_METHOD_JAMIGASPECIAL
	},
	{
		"java/lang/reflect/Field",
		"getInt",
		"(Ljava/lang/Object;)I",
		&JAmiga_java_lang_reflect_Field_getInt,
		NATIVE_METHOD_JAMIGASPECIAL
	},
	{
		"java/lang/reflect/Field",
		"getLong",
		"(Ljava/lang/Object;)J",
		&JAmiga_java_lang_reflect_Field_getLong,
		NATIVE_METHOD_JAMIGASPECIAL
	},
	{
		"java/lang/reflect/Field",
		"getFloat",
		"(Ljava/lang/Object;)F",
		&JAmiga_java_lang_reflect_Field_getFloat,
		NATIVE_METHOD_JAMIGASPECIAL
	},
	{
		"java/lang/reflect/Field",
		"getDouble",
		"(Ljava/lang/Object;)D",
		&JAmiga_java_lang_reflect_Field_getDouble,
		NATIVE_METHOD_JAMIGASPECIAL
	},
	{
		"java/lang/reflect/Field",
		"set",
		"(Ljava/lang/Object;Ljava/lang/Object;)V",
		&JAmiga_java_lang_reflect_Field_set,
		NATIVE_METHOD_JAMIGASPECIAL
	},
	{
		"java/lang/reflect/Field",
		"setBoolean",
		"(Ljava/lang/Object;Z)V",
		&JAmiga_java_lang_reflect_Field_setBoolean,
		NATIVE_METHOD_JAMIGASPECIAL
	},
	{
		"java/lang/reflect/Field",
		"setByte",
		"(Ljava/lang/Object;B)V",
		&JAmiga_java_lang_reflect_Field_setByte,
		NATIVE_METHOD_JAMIGASPECIAL
	},
	{
		"java/lang/reflect/Field",
		"setChar",
		"(Ljava/lang/Object;C)V",
		&JAmiga_java_lang_reflect_Field_setChar,
		NATIVE_METHOD_JAMIGASPECIAL
	},
	{
		"java/lang/reflect/Field",
		"setShort",
		"(Ljava/lang/Object;S)V",
		&JAmiga_java_lang_reflect_Field_setShort,
		NATIVE_METHOD_JAMIGASPECIAL
	},
	{
		"java/lang/reflect/Field",
		"setInt",
		"(Ljava/lang/Object;I)V",
		&JAmiga_java_lang_reflect_Field_setInt,
		NATIVE_METHOD_JAMIGASPECIAL
	},
	{
		"java/lang/reflect/Field",
		"setLong",
		"(Ljava/lang/Object;J)V",
		&JAmiga_java_lang_reflect_Field_setLong,
		NATIVE_METHOD_JAMIGASPECIAL
	},
	{
		"java/lang/reflect/Field",
		"setFloat",
		"(Ljava/lang/Object;F)V",
		&JAmiga_java_lang_reflect_Field_setFloat,
		NATIVE_METHOD_JAMIGASPECIAL
	},
	{
		"java/lang/reflect/Field",
		"setDouble",
		"(Ljava/lang/Object;D)V",
		&JAmiga_java_lang_reflect_Field_setDouble,
		NATIVE_METHOD_JAMIGASPECIAL
	},
/* Native methods of java.lang.reflect.Method */
        {
		"java/lang/reflect/Method",
		"getModifiers",
		"()I",
		&JAmiga_java_lang_reflect_Method_getModifiers,
		NATIVE_METHOD_JAMIGASPECIAL
	},
	{
		"java/lang/reflect/Method",
		"getReturnType",
		"()Ljava/lang/Class;",
		&JAmiga_java_lang_reflect_Method_getReturnType,
		NATIVE_METHOD_JAMIGASPECIAL
	},
	{
		"java/lang/reflect/Method",
		"getParameterTypes",
		"()[Ljava/lang/Class;",
		&JAmiga_java_lang_reflect_Method_getParameterTypes,
		NATIVE_METHOD_JAMIGASPECIAL
	},
	{
		"java/lang/reflect/Method",
		"getExceptionTypes",
		"()[Ljava/lang/Class;",
		&JAmiga_java_lang_reflect_Method_getExceptionTypes,
		NATIVE_METHOD_JAMIGASPECIAL
	},
	{
		"java/lang/reflect/Method",
		"invokeNative",
		"(Ljava/lang/Object;[Ljava/lang/Object;Ljava/lang/Class;I)Ljava/lang/Object;",
		&JAmiga_java_lang_reflect_Method_invokeNative,
		NATIVE_METHOD_JAMIGASPECIAL
	},
/* Native methods of java.lang.reflect.Proxy */
/*	  {
		"java/lang/reflect/Proxy",
		"getProxyClass0",
		"(Ljava/lang/ClassLoader;[Ljava/lang/Class)Ljava/lang/Class;",
		&JAmiga_java_lang_reflect_Proxy_getProxyClass0,
		NATIVE_METHOD_JAMIGASPECIAL
	},
	{
		"java/lang/reflect/Proxy",
		"getProxyData0",
		"(Ljava/lang/ClassLoader;[Ljava/lang/Class;)Ljava/lang/reflect/Proxy$ProxyData;",
		&JAmiga_java_lang_reflect_Proxy_getProxyData0,
		NATIVE_METHOD_JAMIGASPECIAL
	},
	{
		"java/lang/reflect/Proxy",
		"getProxyClass0",
		"(Ljava/lang/ClassLoader;Ljava/lang/reflect/Proxy$ProxyData;)Ljava/lang/Class;",
		&JAmiga_java_lang_reflect_Proxy_getProxyClass0,
		NATIVE_METHOD_JAMIGASPECIAL
	},*/
/* Native methods of java.lang.Object */
        {
                "java/lang/Object",
                "getClass",
                "()Ljava/lang/Class;",
                &Java_java_lang_Object_getClass,
                NATIVE_METHOD_JAMIGASPECIAL
//                0
        },
/* Native methods of java.lang.VMClass */
        {
		"java/lang/VMClass",
		"isInstance",
		"(Ljava/lang/Class;Ljava/lang/Object;)Z",
		&JAmiga_java_lang_VMClass_isInstance,
		NATIVE_METHOD_JAMIGASPECIAL
	},
	{
		"java/lang/VMClass",
		"isAssignableFrom",
		"(Ljava/lang/Class;Ljava/lang/Class;)Z",
		&JAmiga_java_lang_VMClass_isAssignableFrom,
		NATIVE_METHOD_JAMIGASPECIAL
	},
	{
		"java/lang/VMClass",
		"isInterface",
		"(Ljava/lang/Class;)Z",
		&JAmiga_java_lang_VMClass_isInterface,
		NATIVE_METHOD_JAMIGASPECIAL
	},
	{
		"java/lang/VMClass",
		"isPrimitive",
		"(Ljava/lang/Class;)Z",
		&JAmiga_java_lang_VMClass_isPrimitive,
		NATIVE_METHOD_JAMIGASPECIAL
	},
	{
		"java/lang/VMClass",
		"getName",
		"(Ljava/lang/Class;)Ljava/lang/String;",
		&JAmiga_java_lang_VMClass_getName,
		NATIVE_METHOD_JAMIGASPECIAL
	},
	{
		"java/lang/VMClass",
		"getSuperclass",
		"(Ljava/lang/Class;)Ljava/lang/Class;",
		&JAmiga_java_lang_VMClass_getSuperclass,
		NATIVE_METHOD_JAMIGASPECIAL
	},
	{
		"java/lang/VMClass",
		"getInterfaces",
		"(Ljava/lang/Class;)[Ljava/lang/Class;",
		&JAmiga_java_lang_VMClass_getInterfaces,
		NATIVE_METHOD_JAMIGASPECIAL
	},
	{
		"java/lang/VMClass",
		"getComponentType",
		"(Ljava/lang/Class;)Ljava/lang/Class;",
		&JAmiga_java_lang_VMClass_getComponentType,
		NATIVE_METHOD_JAMIGASPECIAL
	},
	{
		"java/lang/VMClass",
		"getModifiers",
		"(Ljava/lang/Class;)I",
		&JAmiga_java_lang_VMClass_getModifiers,
		NATIVE_METHOD_JAMIGASPECIAL
	},
	{
		"java/lang/VMClass",
		"getDeclaringClass",
		"(Ljava/lang/Class;)Ljava/lang/Class;",
		&JAmiga_java_lang_VMClass_getDeclaringClass,
		NATIVE_METHOD_JAMIGASPECIAL
	},
	{
		"java/lang/VMClass",
		"getDeclaredClasses",
		"(Ljava/lang/Class;Z)[Ljava/lang/Class;",
		&JAmiga_java_lang_VMClass_getDeclaredClasses,
		NATIVE_METHOD_JAMIGASPECIAL
	},
	{
		"java/lang/VMClass",
		"getDeclaredFields",
		"(Ljava/lang/Class;Z)[Ljava/lang/reflect/Field;",
		&JAmiga_java_lang_VMClass_getDeclaredFields,
		NATIVE_METHOD_JAMIGASPECIAL
	},
	{
		"java/lang/VMClass",
		"getDeclaredMethods",
		"(Ljava/lang/Class;Z)[Ljava/lang/reflect/Method;",
		&JAmiga_java_lang_VMClass_getDeclaredMethods,
		NATIVE_METHOD_JAMIGASPECIAL
	},
	{
		"java/lang/VMClass",
		"getDeclaredConstructors",
		"(Ljava/lang/Class;Z)[Ljava/lang/reflect/Constructor;",
		&JAmiga_java_lang_VMClass_getDeclaredConstructors,
		NATIVE_METHOD_JAMIGASPECIAL
	},
	{
		"java/lang/VMClass",
		"getClassLoader",
		"(Ljava/lang/Class;)Ljava/lang/ClassLoader;",
		&JAmiga_java_lang_VMClass_getClassLoader,
		NATIVE_METHOD_JAMIGASPECIAL
	},
	{
		"java/lang/VMClass",
		"forName",
		"(Ljava/lang/String;)Ljava/lang/Class;",
		&JAmiga_java_lang_VMClass_forName,
		NATIVE_METHOD_JAMIGASPECIAL
	},
	{
		"java/lang/VMClass",
		"isArray",
		"(Ljava/lang/Class;)Z",
		&JAmiga_java_lang_VMClass_isArray,
		NATIVE_METHOD_JAMIGASPECIAL
	},
	{
		"java/lang/VMCLass",
		"initialize",
		"(Ljava/lang/Class;)V",
		&JAmiga_java_lang_VMClass_initialize,
		NATIVE_METHOD_JAMIGASPECIAL
	},
	{
		"java/lang/VMClass",
		"loadArrayClass",
		"(Ljava/lang/String;Ljava/lang/ClassLoader;)Ljava/lang/Class;",
		&JAmiga_java_lang_VMClass_loadArrayClass,
		NATIVE_METHOD_JAMIGASPECIAL
	},
	{
		"java/lang/VMClass",
		"initialize",
		"(Ljava/lang/Class;)V",
		&JAmiga_java_lang_VMClass_initialize,
		NATIVE_METHOD_JAMIGASPECIAL
	},
	{
		"java/lang/VMClass",
		"throwException",
		"(Ljava/lang/Throwable;)V",
		&JAmiga_java_lang_VMClass_throwException,
		NATIVE_METHOD_JAMIGASPECIAL
	},
/* Native methods of java.lang.VMClassLoader */
        {
		"java/lang/VMClassLoader",
		"defineClass",
		"(Ljava/lang/ClassLoader;Ljava/lang/String;[BII)Ljava/lang/Class;",
		&JAmiga_java_lang_VMClassLoader_defineClass,
		NATIVE_METHOD_JAMIGASPECIAL
	},
	{
		"java/lang/VMClassLoader",
		"resolveClass",
		"(Ljava/lang/Class;)V",
		&JAmiga_java_lang_VMClassLoader_resolveClass,
		NATIVE_METHOD_JAMIGASPECIAL
	},
	{
		"java/lang/VMClassLoader",
		"getPrimitiveClass",
		"(Ljava/lang/String;)Ljava/lang/Class;",
		&JAmiga_java_lang_VMClassLoader_getPrimitiveClass,
		NATIVE_METHOD_JAMIGASPECIAL
	},
	{
		"java/lang/VMClassLoader",
		"assertionOptions",
		"()Ljava/lang/String;",
		&JAmiga_java_lang_VMClassLoader_assertionOptions,
		NATIVE_METHOD_JAMIGASPECIAL
	},
	{
		"de/jamiga/io/Resources",
		"read",
		"(Ljava/lang/String;)[B",
		&JAmiga_de_jamiga_io_Resources_read,
		NATIVE_METHOD_JAMIGASPECIAL
	},
/* Native methods of java.lang.VMObject */
        {
		"java/lang/VMObject",
		"clone",
		"(Ljava/lang/Cloneable;)Ljava/lang/Object;",
		&JAmiga_java_lang_VMObject_clone,
		NATIVE_METHOD_JAMIGASPECIAL
	},
	{
		"java/lang/VMObject",
		"notify",
		"(Ljava/lang/Object;)V",
		&JAmiga_java_lang_VMObject_notify,
		NATIVE_METHOD_JAMIGASPECIAL
	},
	{
		"java/lang/VMObject",
		"notifyAll",
		"(Ljava/lang/Object;)V",
		&JAmiga_java_lang_VMObject_notifyAll,
		NATIVE_METHOD_JAMIGASPECIAL
	},
	{
		"java/lang/VMObject",
		"wait",
		"(Ljava/lang/Object;JI)V",
		&JAmiga_java_lang_VMObject_wait,
		NATIVE_METHOD_JAMIGASPECIAL
	},
/* Native methods of java.lang.VMProcess */
	{
		"java/lang/VMProcess",
		"nativeOpen",
		"()I",
		&JAmiga_java_lang_VMProcess_nativeOpen,
		NATIVE_METHOD_JAMIGASPECIAL
	},
	{
		"java/lang/VMProcess",
		"nativeServe",
		"(I[B)I",
		&JAmiga_java_lang_VMProcess_nativeServe,
		NATIVE_METHOD_JAMIGASPECIAL
	},
	{
		"java/lang/VMProcess",
		"nativeFeed",
		"(I[BII)Z",
		&JAmiga_java_lang_VMProcess_nativeFeed,
		NATIVE_METHOD_JAMIGASPECIAL
	},
	{
		"java/lang/VMProcess",
		"nativeFree",
		"(I)V",
		&JAmiga_java_lang_VMProcess_nativeFree,
		NATIVE_METHOD_JAMIGASPECIAL
	},
	{
		"java/lang/VMProcess",
		"nativeHold",
		"(IZ)V",
		&JAmiga_java_lang_VMProcess_nativeHold,
		NATIVE_METHOD_JAMIGASPECIAL
	},
	{
		"java/lang/VMProcess",
		"nativeBreak",
		"(I)V",
		&JAmiga_java_lang_VMProcess_nativeBreak,
		NATIVE_METHOD_JAMIGASPECIAL
	},
	{
		"java/lang/VMProcess",
		"nativeRun",
		"(ILjava/lang/String;Ljava/lang/String;[Ljava/lang/String;)I",
		&JAmiga_java_lang_VMProcess_nativeRun,
		NATIVE_METHOD_JAMIGASPECIAL
	},
	{
		"java/lang/VMProcess",
		"nativeFind",
		"(Ljava/lang/String;Ljava/lang/String;)Ljava/lang/String;",
		&JAmiga_java_lang_VMProcess_nativeFind,
		NATIVE_METHOD_JAMIGASPECIAL
	},
/* Native methods of java.lang.VMRuntime */
        {
		"java/lang/VMRuntime",
		"availableProcessors",
		"()I",
		&JAmiga_java_lang_VMRuntime_availableProcessors,
		NATIVE_METHOD_JAMIGASPECIAL,
	},
	{
		"java/lang/VMRuntime",
		"freeMemory",
		"()J",
		&JAmiga_java_lang_VMRuntime_freeMemory,
		NATIVE_METHOD_JAMIGASPECIAL
	},
	{
		"java/lang/VMRuntime",
		"totalMemory",
		"()J",
		&JAmiga_java_lang_VMRuntime_totalMemory,
		NATIVE_METHOD_JAMIGASPECIAL
	},
	{
		"java/lang/VMRuntime",
		"maxMemory",
		"()J",
		&JAmiga_java_lang_VMRuntime_maxMemory,
		NATIVE_METHOD_JAMIGASPECIAL
	},
	{
		"java/lang/VMRuntime",
		"gc",
		"()V",
		&JAmiga_java_lang_VMRuntime_gc,
		NATIVE_METHOD_JAMIGASPECIAL
	},
	{
		"java/lang/ref/Reference",
		"watch",
		"(Ljava/lang/ref/Reference;)V",
		&JAmiga_java_lang_ref_Reference_watch,
		NATIVE_METHOD_JAMIGASPECIAL
	},
	{
		"java/lang/VMRuntime",
		"runFinalization",
		"()V",
		&JAmiga_java_lang_VMRuntime_runFinalization,
		NATIVE_METHOD_JAMIGASPECIAL
	},
	{
		"java/lang/VMRuntime",
		"runFinalizationForExit",
		"()V",
		&JAmiga_java_lang_VMRuntime_runFinalizationForExit,
		NATIVE_METHOD_JAMIGASPECIAL
	},
	{
		"java/lang/VMRuntime",
		"traceInstructions",
		"(Z)V",
		&JAmiga_java_lang_VMRuntime_traceInstructions,
		NATIVE_METHOD_JAMIGASPECIAL
	},
	{
		"java/lang/VMRuntime",
		"traceMethodCalls",
		"(Z)V",
		&JAmiga_java_lang_VMRuntime_traceMethodCalls,
		NATIVE_METHOD_JAMIGASPECIAL
	},
	{
		"java/lang/VMRuntime",
		"runFinalizersOnExit",
		"(Z)V",
		&JAmiga_java_lang_VMRuntime_runFinalizersOnExit,
		NATIVE_METHOD_JAMIGASPECIAL
	},
	{
		"java/lang/VMRuntime",
		"exit",
		"(I)V",
		&JAmiga_java_lang_VMRuntime_exit,
		NATIVE_METHOD_JAMIGASPECIAL
	},
	{
		"java/lang/VMRuntime",
		"nativeLoad",
		"(Ljava/lang/String;)I",
		&JAmiga_java_lang_VMRuntime_nativeLoad,
		NATIVE_METHOD_JAMIGASPECIAL
	},
	{
		"java/lang/VMRuntime",
		"nativeGetLibname",
		"(Ljava/lang/String;Ljava/lang/String;)Ljava/lang/String;",
		&JAmiga_java_lang_VMRuntime_nativeGetLibname,
		NATIVE_METHOD_JAMIGASPECIAL
	},
	{
		"java/lang/VMRuntime",
		"insertSystemProperties",
		"(Ljava/util/Properties;)V",
		&JAmiga_java_lang_VMRuntime_insertSystemProperties,
		NATIVE_METHOD_JAMIGASPECIAL
	},
/* Native methods of java.lang.VMSecurityManager */
        {
		"java/lang/VMSecurityManager",
		"getClassContext",
		"()[Ljava/lang/Class;",
		&JAmiga_java_lang_VMSecurityManager_getClassContext,
		NATIVE_METHOD_JAMIGASPECIAL
	},
	{
		"java/lang/VMSecurityManager",
		"currentClassLoader",
		"()Ljava/lang/ClassLoader;",
		&JAmiga_java_lang_VMSecurityManager_currentClassLoader,
		NATIVE_METHOD_JAMIGASPECIAL
	},
/* Native methods of java.lang.VMString */
	{
		"java/lang/VMString",
		"intern",
		"(Ljava/lang/String;)Ljava/lang/String;",
		&JAmiga_java_lang_VMString_intern,
		NATIVE_METHOD_JAMIGASPECIAL
	},
	{
		"java/lang/VMThrowable",
		"frames",
		"()[I",
		&JAmiga_java_lang_VMThrowable_frames,
		NATIVE_METHOD_JAMIGASPECIAL
	},
	{
		"java/lang/VMThrowable",
		"describe",
		"([I)Ljava/lang/String;",
		&JAmiga_java_lang_VMThrowable_describe,
		NATIVE_METHOD_JAMIGASPECIAL
	},
/* Native methods of java.lang.VMSystem */
        {
		"java/lang/VMSystem",
		"arraycopy",
		"(Ljava/lang/Object;ILjava/lang/Object;II)V",
		&JAmiga_java_lang_VMSystem_arraycopy,
		NATIVE_METHOD_JAMIGASPECIAL
	},
	{
		"java/lang/VMSystem",
		"identityHashCode",
		"(Ljava/lang/Object;)I",
		&JAmiga_java_lang_VMSystem_identityHashCode,
		NATIVE_METHOD_JAMIGASPECIAL
	},
	{
		"java/lang/VMSystem",
		"isWordsBigEndian",
		"()Z",
		&JAmiga_java_lang_VMSystem_isWordsBigEndian,
		NATIVE_METHOD_JAMIGASPECIAL
	},
	{
		"java/lang/VMSystem",
		"setIn",
		"(Ljava/io/InputStream;)V",
		&JAmiga_java_lang_VMSystem_setIn,
		NATIVE_METHOD_JAMIGASPECIAL
	},
	{
		"java/lang/VMSystem",
		"setOut",
		"(Ljava/io/PrintStream;)V",
		&JAmiga_java_lang_VMSystem_setOut,
		NATIVE_METHOD_JAMIGASPECIAL
	},
	{
		"java/lang/VMSystem",
		"setErr",
		"(Ljava/io/PrintStream;)V",
		&JAmiga_java_lang_VMSystem_setErr,
		NATIVE_METHOD_JAMIGASPECIAL
	},
	{
		"java/lang/VMSystem",
		"currentTimeMillis",
		"()J",
		&JAmiga_java_lang_VMSystem_currentTimeMillis,
		NATIVE_METHOD_JAMIGASPECIAL
	},
	{
		"java/lang/VMSystem",
		"getenv",
		"(Ljava/lang/String;)Ljava/lang/String;",
		&JAmiga_java_lang_VMSystem_getenv,
		NATIVE_METHOD_JAMIGASPECIAL
	},
/* Native methods of java.lang.VMThread */
        {
		"java/lang/VMThread",
		"start",
		"(J)V",
		&JAmiga_java_lang_VMThread_start,
		NATIVE_METHOD_JAMIGASPECIAL
	},
	{
		"java/lang/VMThread",
		"interrupt",
		"()V",
		&JAmiga_java_lang_VMThread_interrupt,
		NATIVE_METHOD_JAMIGASPECIAL
	},
	{
		"java/lang/VMThread",
		"isInterrupted",
		"()Z",
		&JAmiga_java_lang_VMThread_isInterrupted,
		NATIVE_METHOD_JAMIGASPECIAL
	},
	{
		"java/lang/VMThread",
		"suspend",
		"()V",
		&JAmiga_java_lang_VMThread_suspend,
		NATIVE_METHOD_JAMIGASPECIAL
	},
	{
		"java/lang/VMThread",
		"resume",
		"()V",
		&JAmiga_java_lang_VMThread_resume,
		NATIVE_METHOD_JAMIGASPECIAL
	},
	{
		"java/lang/VMThread",
		"nativeSetPriority",
		"(I)V",
		&JAmiga_java_lang_VMThread_nativeSetPriority,
		NATIVE_METHOD_JAMIGASPECIAL
	},
	{
		"java/lang/VMThread",
		"nativeStop",
		"(Ljava/lang/Throwable;)V",
		&JAmiga_java_lang_VMThread_nativeStop,
		NATIVE_METHOD_JAMIGASPECIAL
	},
	{
		"java/lang/VMThread",
		"currentThread",
		"()Ljava/lang/Thread;",
		&JAmiga_java_lang_VMThread_currentThread,
		NATIVE_METHOD_JAMIGASPECIAL
	},
	{
		"java/lang/VMThread",
		"holdsLock",
		"(Ljava/lang/Object;)Z",
		&JAmiga_java_lang_VMThread_holdsLock,
		NATIVE_METHOD_JAMIGASPECIAL
	},
	{
		"java/lang/VMThread",
		"yield",
		"()V",
		&JAmiga_java_lang_VMThread_yield,
		NATIVE_METHOD_JAMIGASPECIAL
	},
	{
		"java/lang/VMThread",
		"sleep",
		"(JI)V",
		&JAmiga_java_lang_VMThread_sleep,
		NATIVE_METHOD_JAMIGASPECIAL
	},
	{
		"java/lang/VMThread",
		"interrupted",
		"()Z",
		&JAmiga_java_lang_VMThread_interrupted,
		NATIVE_METHOD_JAMIGASPECIAL
	}
#endif
};

static struct JNINativeLibrary vmLibrary = {
	"jamiga",
	1,
	sizeof(vmNativeMethodList) / sizeof(struct JNINativeMethod),
	vmNativeMethodList
};


/**
 * registers another vm with the list of created VMs
 *
 * @param vm (JavaVM *)
 */
void RegisterNewVM(JavaVM *vm) {
	int i;
	JavaVM **newArray;
	JavaVM **help;

	Forbid();
	if(vmCount >= arraySize) {
		arraySize += 32;
		newArray = OSAllocMemory(sizeof(JavaVM *) * arraySize);
		for(i=0; i<arraySize; newArray[i++] = NULL);
		for(i=0; i<vmCount; i++) {
			newArray[i] = createdVMs[i];
		}

		help = createdVMs;
		createdVMs = newArray;
		if(help) OSFreeMemory(help);
	}

	createdVMs[vmCount++] = vm;
	Permit();
}

/**
 * Removes a vm from the list of registered virtual machines.
 *
 * @param vm (JavaVM *)
 */
void UnregisterJavaVM(JavaVM *vm) {
	int i,j;

	Forbid();
	for(i=0; i<vmCount; i++) {
		if(createdVMs[i] == vm) {
			for(j=i; j<vmCount-1; j++) {
				createdVMs[i] = createdVMs[i+1];
			}
			vmCount--;
			break;
		}
	}
	Permit();
}

/**
 * This method returns the JNI Version
 *
 * @return the JNI Version
 */
int JNI_GetVersion() {
	return JNI_VERSION_1_4;
}

/**
 * This method fills a JDK1_1InitArgs structure with the default
 * initialization arguments
 *
 * @param vm_args (struct JDK1_1InitArgs *) a pointer to some init args
 * @return a number indicating the success or failure of the operation
 */
int JNI_GetDefaultJavaVMInitArgs(struct JDK1_1InitArgs *vm_args) {
	if(!vm_args) return JNI_ERR;
	if(vm_args->version < JNI_VERSION_1_1) return JNI_ERR;

	vm_args->version = JNI_VERSION_1_4;
	vm_args->properties = NULL;
	vm_args->checkSource = 0;
	vm_args->nativeStackSize = 4096;
	vm_args->javaStackSize = 16384;
	vm_args->minHeapSize = 2 * 1024 * 1024;
	vm_args->maxHeapSize = 64 * 1024 * 1024;
	vm_args->verifyMode = 0;
	vm_args->classpath = getenv("CLASSPATH");
	vm_args->vfprintf = NULL;
	vm_args->exit = NULL;
	vm_args->abort = NULL;
	vm_args->enableClassGC = 1;
	vm_args->enableVerboseGC = 0;
	vm_args->disableAsyncGC = 0;
	vm_args->verbose = 0;
	vm_args->debugging = 0;
	vm_args->debugPort = 0;
        vm_args->stdIn = NULL;
        vm_args->stdOut = NULL;
        vm_args->stdErr = NULL;

	// classes.zip: classes in one stored ZIP (no 30 character name limit
	// on FFS), classpath/: single class files (handy for development),
	// ".": the current directory. InitializeVMArgs() puts
	// PROGDIR:classes.zip in front.
	if(!vm_args->classpath || !vm_args->classpath[0]) vm_args->classpath = "classpath/,.";

        vm_args->stdIn = (void *)Input();
        vm_args->stdOut = (void *)Output();
        vm_args->stdErr = (void *)Output();

	return JNI_OK;
}

/**
 * This method returns a list of all previously created Java Virtual Machines
 *
 * @param vmBuf (JavaVM **) a buffer to place the pointers in
 * @param bufLen (jsize) the size of the buffer (i.e. max number of VM Pointers
 *								 to store in 'vmBuf'
 * @param nVMs (jsize *) the total number of VMs that actually exist
 * @return a flag indicating success or failure (int)
 */
int JNI_GetCreatedJavaVMs(JavaVM **vmBuf, jsize bufLen, jsize *nVMs) {
	int countMax = bufLen;
	int i;
	if(vmCount < countMax) countMax = vmCount;

	for(i=0; i<countMax; i++) vmBuf[i] = (JavaVM *)createdVMs[i];

	*nVMs = vmCount;
	return JNI_OK;
}

/**
 * This method creates a new Java VM.
 *
 * @param p_vm (JavaVM **) a return buffer for the Virtual Machine Pointer
 * @param p_env (JNIEnv **) A return buffer for the JNI Environment
 * @param vm_args (void *) a pointer to a VM Args structure
 * @return a flag indicating success or failure (int)
 */
int JNI_CreateJavaVM(JavaVM **p_vm, JNIEnv **p_env, void *vm_args) {
	struct JDK1_1InitArgs *myArgs = (struct JDK1_1InitArgs *)vm_args;
	struct JNIInvokeInterface *vm = NULL;
	struct JNINativeInterface **env = NULL;
	struct VMThread *thrd = NULL;
	HEAPHANDLE h;
        jclass vmThrCls, thrCls, thrGrpCls;
        jclass vmIOCls;
        jclass gcThrCl;
        jobject gcThr;
        jmethodID methodID;
        jfieldID fieldID;
        jobject vmThrObj, thrObj, thrGrpObj;
        jstring thrName;

	// Initialize VM Structure
	if(myArgs->version < JNI_VERSION_1_1) return JNI_ERR;
	vm = OSAllocMemory(sizeof(struct JNIInvokeInterface));
	if(!vm) return JNI_ERR;

	vm->reserved0 = NULL;
	vm->reserved1 = vm;
	vm->reserved2 = NULL;
	vm->DestroyJavaVM = &JNI_DestroyJavaVM;
	vm->AttachCurrentThread = &JNI_AttachCurrentThread;
	vm->DetachCurrentThread = &JNI_DetachCurrentThread;

#ifdef JAMIGA_JIT
	JitInit();
#endif
	VmProfInit();

	if(InitializeHeap(vm, myArgs->minHeapSize, myArgs->maxHeapSize) < 0) {
		Printf("JAmiga: not enough memory for the heap handle table\n");
		OSFreeMemory(vm);
		return JNI_ERR;
	}

	InitializeVMArgs(((JavaVM *)&vm->reserved1), myArgs);

	// Initialize JNIEnv structure
	h = RequestHeapMem(vm, sizeof(struct JNINativeInterface), MEM_STATUS_LOCKED | MEM_STATUS_ALWAYSREACHED | MEM_STATUS_DONOTLOCK);
	if(!h) {
		DestructHeap(vm);
		OSFreeAllMemory();
		return JNI_ERR;
	}
	env = (struct JNINativeInterface **)h;

	// Initialize libraries and register the vm-linked-in natives
	InitializeLibraries(((JavaVM *)&vm->reserved1));
	RegisterLibraryInfo(((JavaVM *)&vm->reserved1), "reflect", &vmLibrary, NULL);

	InitializeNativeInterface(((JavaVM *)&vm->reserved1), *env);
#ifdef JAMIGA_JDK17
	RegisterLibraryInfo(((JavaVM *)&vm->reserved1), "17class", &java17Class, NULL);
	RegisterLibraryInfo(((JavaVM *)&vm->reserved1), "17invoke", &java17Invoke, NULL);
	RegisterLibraryInfo(((JavaVM *)&vm->reserved1), "17unsafe", &java17Unsafe, NULL);
	RegisterLibraryInfo(((JavaVM *)&vm->reserved1), "17system", &java17System, NULL);
	RegisterLibraryInfo(((JavaVM *)&vm->reserved1), "17thread", &java17Thread, NULL);
	RegisterLibraryInfo(((JavaVM *)&vm->reserved1), "17files", &java17Files, NULL);
	RegisterLibraryInfo(((JavaVM *)&vm->reserved1), "17reflect", &java17Reflect, NULL);
	RegisterLibraryInfo(((JavaVM *)&vm->reserved1), "17nio", &java17Nio, NULL);
	RegisterLibraryInfo(((JavaVM *)&vm->reserved1), "17net", &java17Net, NULL);
	RegisterLibraryInfo(((JavaVM *)&vm->reserved1), "17zip", &java17Zip, NULL);
	RegisterLibraryInfo(((JavaVM *)&vm->reserved1), "17fast", &java17Fast, NULL);
	RegisterLibraryInfo(((JavaVM *)&vm->reserved1), "17walk", &java17Walk, NULL);
	RegisterLibraryInfo(((JavaVM *)&vm->reserved1), "17draw", &java17Draw, NULL);
	RegisterLibraryInfo(((JavaVM *)&vm->reserved1), "17shape", &java17Shape, NULL);
	RegisterLibraryInfo(((JavaVM *)&vm->reserved1), "17blit", &java17Blit, NULL);
	RegisterLibraryInfo(((JavaVM *)&vm->reserved1), "17font", &java17Font, NULL);
	RegisterLibraryInfo(((JavaVM *)&vm->reserved1), "17window", &java17Window, NULL);
	RegisterLibraryInfo(((JavaVM *)&vm->reserved1), "17picture", &java17Picture, NULL);
	RegisterLibraryInfo(((JavaVM *)&vm->reserved1), "17jpeg", &java17Jpeg, NULL);
	RegisterLibraryInfo(((JavaVM *)&vm->reserved1), "17cmm", &java17Cmm, NULL);
	RegisterLibraryInfo(((JavaVM *)&vm->reserved1), "17manage", &java17Manage, NULL);
#else

        // Now, store the standard in & out:
        vmIOCls = (*env)->FindClass(env, "de/jamiga/io/IOInfo");
        if(!vmIOCls) {
            // Without its own classes the VM would crash further down
            Printf("JAmiga: classes.zip not found, or it belongs to another version\n");
            DestroyLibraries((JavaVM *)&vm->reserved1);
            CloseClassPathZips((JavaVM *)&vm->reserved1);
            DestructHeap(vm);
            ClassMemFreeAll();
            InternFreeAll();
            OSFreeAllMemory();
            return JNI_ERR;
        }
        else {
            fieldID = (*env)->GetStaticFieldID(env, vmIOCls, "STDIN", "I");
            if(fieldID) (*env)->SetStaticIntField(env, vmIOCls, fieldID, (int)myArgs->stdIn);
            fieldID = (*env)->GetStaticFieldID(env, vmIOCls, "STDOUT", "I");
            if(fieldID) (*env)->SetStaticIntField(env, vmIOCls, fieldID, (int)myArgs->stdOut);
        }

#endif
	// Inside the ENV structure, initialize thread:
	h = RequestHeapMem(vm, sizeof(struct VMThread), MEM_STATUS_LOCKED | MEM_STATUS_ALWAYSREACHED | MEM_STATUS_DONOTLOCK | MEM_STATUS_THREAD);
	if(!h) {
		DestructHeap(vm);
		OSFreeAllMemory();
		return JNI_ERR;
	}

	thrd = GetHeapAddress(vm, h);
	JaInitThread(thrd);
	thrd->javaThread = NULL; // COME BACK !!!! Assign the thread ID here!
        thrd->env = env;
        thrd->systemTask = FindTask(NULL);
	thrd->exception = NULL;
	thrd->currentFrame = NULL;
	SetThreadStack(thrd);
	thrd->jitDepth = 0;
        thrd->interrupted = JNI_FALSE;
        thrd->next = NULL;
        thrd->currentLock = NULL;
        thrd->frameCacheCount = 0;
    thrd->exitJump = NULL;
	InitFrameArea((JavaVM *)&vm->reserved1, thrd);
	AddLockOwner(thrd);

	(*env)->reserved1 = (void *)thrd;

#ifdef JAMIGA_JDK17
	*p_vm = (JavaVM *)&vm->reserved1;
	*p_env = (JNIEnv *)env;
	SetGCEnvironment(*p_vm, *p_env);
	if(!Java17Boot(*p_vm, *p_env, thrd)) return JNI_ERR;
	MakeSpareNoMemory(*p_env);
	return JNI_OK;
#endif
        // Initialize primitives
        InitializePrimitives((JavaVM *)&vm->reserved1, env);

        // Create VMThread object first
        vmThrCls = (*env)->FindClass(env, "java/lang/VMThread");
        methodID = (*env)->GetMethodID(env, vmThrCls, "<init>", "(Ljava/lang/Thread;)V");
        vmThrObj = (*env)->NewObject(env, vmThrCls, methodID, NULL);

        // Set Thread name
        thrName = (*env)->NewStringUTF(env, "main");

        // Now create Thread Object
        thrCls = (*env)->FindClass(env, "java/lang/Thread");
        methodID = (*env)->GetMethodID(env, thrCls, "<init>", "(Ljava/lang/VMThread;Ljava/lang/String;IZ)V");
        thrObj = (*env)->NewObject(env, thrCls, methodID, vmThrObj, thrName, 0, JNI_FALSE);

        // Now setting the "Thread" field in VMThread
        fieldID = (*env)->GetFieldID(env, vmThrCls, "thread", "Ljava/lang/Thread;");
        (*env)->SetObjectField(env, vmThrObj, fieldID, thrObj);
        // (stop() asks for that)
        fieldID = (*env)->GetFieldID(env, vmThrCls, "running", "Z");
        (*env)->SetBooleanField(env, vmThrObj, fieldID, JNI_TRUE);

        // Assign to Thread Group
        thrGrpCls = (*env)->FindClass(env, "java/lang/ThreadGroup");
        methodID = (*env)->GetMethodID(env, thrGrpCls, "<init>", "()V");
        thrGrpObj = (*env)->NewObject(env, thrGrpCls, methodID);

        // Adding thread to group
        methodID = (*env)->GetMethodID(env, thrGrpCls, "addThread", "(Ljava/lang/Thread;)V");
        (*env)->CallVoidMethod(env, thrGrpObj, methodID, thrObj);

        // Setting the group info on thread object
        fieldID = (*env)->GetFieldID(env, thrCls, "group", "Ljava/lang/ThreadGroup;");
        (*env)->SetObjectField(env, thrObj, fieldID, thrGrpObj);

        // Done
        thrd->javaThread = thrObj;

        // Create a new InheritableThreadLocal object
        thrCls = (*env)->FindClass(env, "java/lang/InheritableThreadLocal");
        methodID = (*env)->GetMethodID(env, thrCls, "<init>", "()V");
        thrObj = (*env)->NewObject(env, thrCls, methodID);

	*p_vm = (JavaVM *)&vm->reserved1;
	*p_env = (JNIEnv *)env;

        SetGCEnvironment(*p_vm, *p_env);
        MakeSpareNoMemory(*p_env);

        // Start Garbage Collection Thread
/*        gcThrCl = (*env)->FindClass(env, "de/jamiga/gc/GCThread");
        methodID = (*env)->GetMethodID(env, gcThrCl, "<init>", "()V");
        gcThr = (*env)->NewObject(env, gcThrCl, methodID);

        thrCls = (*env)->FindClass(env, "java/lang/Thread");
        methodID = (*env)->GetMethodID(env, thrCls, "start", "()V");
        (*env)->CallVoidMethod(env, gcThr, methodID);*/

	return JNI_OK;
}

/**
 * This method destroys a previously created Java VM
 *
 * @param vm (JavaVM *) a pointer to the VM
 * @return a flag indicating the success
 */
int JNI_DestroyJavaVM(JavaVM *vm) {
	struct JNIInvokeInterface *invVM = (struct JNIInvokeInterface *)*vm;

        // Make sure to stop all other tasks
        JaStopWatcher();
        StopAllTasks(invVM);
        JaCloseLoops(vm);
        VmProfReport();
        VmProfReportMethods(*vm);
        VmProfReportSamples(*vm);

        // Call Finalizers
        CallFinalizersForExitVM(vm);
#ifdef JAMIGA_JDK17
        Java17CloseFiles();
#endif

	DestroyLibraries(vm);
	CloseClassPathZips(vm);
        DestructHeap(*vm);
        ClassMemFreeAll();
        InternFreeAll();
	//OSFreeMemory(invVM->reserved0);
	OSFreeMemory(invVM);
	OSFreeAllMemory();
	JaReportBreak();

	return JNI_OK;
}

/**
 * This method attaches the currently running thread to the VM
 *
 * @param vm (JavaVM *) the vm in question
 * @param p_env (JNIEnv **) buffer for the JNI Environment
 * @param thr_args (void *) some thread arguments
 * @return a flag indicating the success
 */
int JNI_AttachCurrentThread(JavaVM *vm, JNIEnv **p_env, void *thr_args) {
	return JNI_ERR;	// COME BACK !!!!
}

/**
 * This method detaches a previously attached thread from a VM.
 * As a consequence, the VM will not wait for this thread to finish.
 *
 * @param vm (JavaVM *) the vm in question
 */
int JNI_DetachCurrentThread(JavaVM *vm) {
	return JNI_ERR;	// COME BACK !!!!
}





