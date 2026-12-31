/*
 * File:    srclib/jnienv.c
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
 * This file contains the methods that are required by the JNIEnv
 * structure.
 */

#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include "jnienv.h"
#include "vmprof.h"
#include "jni.h"
#include "class.h"
#include "gc.h"
#include "fileio.h"
#include "zipfile.h"
#include "locking.h"
#include "monitor.h"
#include "runtime.h"
#include "interpreter.h"
#include "fastsem.h"

/**
 * the following variables store links to the primitive classes which
 * are generated as empty stub classes
 */
jclass primitiveVoid = NULL;
jclass primitiveBoolean = NULL;
jclass primitiveByte = NULL;
jclass primitiveChar = NULL;
jclass primitiveShort = NULL;
jclass primitiveInt = NULL;
jclass primitiveLong = NULL;
jclass primitiveFloat = NULL;
jclass primitiveDouble = NULL;

/**
 * This function fills a JNINativeInterface structure with all the
 * function pointers
 *
 * @param vm (JavaVM *)
 * @param env (struct JNINativeInterface *)
 */
void InitializeNativeInterface(JavaVM *vm, struct JNINativeInterface *env) {
    env->reserved0 = vm;
    // for a native method that waits: ends the thread if the VM ends (JaPoll)
    env->reserved2 = jamigaMainEnv ? (*jamigaMainEnv)->reserved2 : NULL;

    // Version information
    env->GetVersion = &J_GetVersion;

    // Class operations
    env->DefineClass = &J_DefineClass;
    env->FindClass = &J_FindClass;
    env->GetSuperclass = &J_GetSuperclass;
    env->IsAssignableFrom = &J_IsAssignableFrom;

    // Exceptions:
    env->Throw = &J_Throw;
    env->ThrowNew = &J_ThrowNew;
    env->ExceptionOccurred = &J_ExceptionOccurred;
    env->ExceptionDescribe = &J_ExceptionDescribe;
    env->ExceptionClear = &J_ExceptionClear;
    env->FatalError = &J_FatalError;

    // Global & Local References
    env->NewGlobalRef = &J_NewGlobalRef;
    env->DeleteGlobalRef = &J_DeleteGlobalRef;
    env->DeleteLocalRef = &J_DeleteLocalRef;
    env->IsSameObject = &J_IsSameObject;

    // Object Operations
    env->AllocObject = &J_AllocObject;
    env->NewObject = &J_NewObject;
    env->NewObjectV = &J_NewObjectV;
    env->NewObjectA = &J_NewObjectA;

    env->GetObjectClass = &J_GetObjectClass;
    env->IsInstanceOf = &J_IsInstanceOf;

    // Object / Instance Fields
    env->GetFieldID = &J_GetFieldID;
    env->GetObjectField = &J_GetObjectField;
    env->GetBooleanField = &J_GetBooleanField;
    env->GetByteField = &J_GetByteField;
    env->GetCharField = &J_GetCharField;
    env->GetShortField = &J_GetShortField;
    env->GetIntField = &J_GetIntField;
    env->GetLongField = &J_GetLongField;
    env->GetFloatField = &J_GetFloatField;
    env->GetDoubleField = &J_GetDoubleField;
    env->SetObjectField = &J_SetObjectField;
    env->SetBooleanField = &J_SetBooleanField;
    env->SetByteField = &J_SetByteField;
    env->SetCharField = &J_SetCharField;
    env->SetShortField = &J_SetShortField;
    env->SetIntField = &J_SetIntField;
    env->SetLongField = &J_SetLongField;
    env->SetFloatField = &J_SetFloatField;
    env->SetDoubleField = &J_SetDoubleField;

    // Calling instance methods
    env->GetMethodID = &J_GetMethodID;
    env->CallVoidMethod = &J_CallVoidMethod;
    env->CallVoidMethodA = &J_CallVoidMethodA;
    env->CallVoidMethodV = &J_CallVoidMethodV;
    env->CallObjectMethod = &J_CallObjectMethod;
    env->CallObjectMethodA = &J_CallObjectMethodA;
    env->CallObjectMethodV = &J_CallObjectMethodV;
    env->CallBooleanMethod = &J_CallBooleanMethod;
    env->CallBooleanMethodA = &J_CallBooleanMethodA;
    env->CallBooleanMethodV = &J_CallBooleanMethodV;
    env->CallByteMethod = &J_CallByteMethod;
    env->CallByteMethodA = &J_CallByteMethodA;
    env->CallByteMethodV = &J_CallByteMethodV;
    env->CallCharMethod = &J_CallCharMethod;
    env->CallCharMethodA = &J_CallCharMethodA;
    env->CallCharMethodV = &J_CallCharMethodV;
    env->CallShortMethod = &J_CallShortMethod;
    env->CallShortMethodA = &J_CallShortMethodA;
    env->CallShortMethodV = &J_CallShortMethodV;
    env->CallIntMethod = &J_CallIntMethod;
    env->CallIntMethodA = &J_CallIntMethodA;
    env->CallIntMethodV = &J_CallIntMethodV;
    env->CallLongMethod = &J_CallLongMethod;
    env->CallLongMethodA = &J_CallLongMethodA;
    env->CallLongMethodV = &J_CallLongMethodV;
    env->CallFloatMethod = &J_CallFloatMethod;
    env->CallFloatMethodA = &J_CallFloatMethodA;
    env->CallFloatMethodV = &J_CallFloatMethodV;
    env->CallDoubleMethod = &J_CallDoubleMethod;
    env->CallDoubleMethodA = &J_CallDoubleMethodA;
    env->CallDoubleMethodV = &J_CallDoubleMethodV;

    env->CallNonvirtualVoidMethod = &J_CallNonvirtualVoidMethod;
    env->CallNonvirtualVoidMethodA = &J_CallNonvirtualVoidMethodA;
    env->CallNonvirtualVoidMethodV = &J_CallNonvirtualVoidMethodV;
    env->CallNonvirtualObjectMethod = &J_CallNonvirtualObjectMethod;
    env->CallNonvirtualObjectMethodA = &J_CallNonvirtualObjectMethodA;
    env->CallNonvirtualObjectMethodV = &J_CallNonvirtualObjectMethodV;
    env->CallNonvirtualBooleanMethod = &J_CallNonvirtualBooleanMethod;
    env->CallNonvirtualBooleanMethodA = &J_CallNonvirtualBooleanMethodA;
    env->CallNonvirtualBooleanMethodV = &J_CallNonvirtualBooleanMethodV;
    env->CallNonvirtualByteMethod = &J_CallNonvirtualByteMethod;
    env->CallNonvirtualByteMethodA = &J_CallNonvirtualByteMethodA;
    env->CallNonvirtualByteMethodV = &J_CallNonvirtualByteMethodV;
    env->CallNonvirtualCharMethod = &J_CallNonvirtualCharMethod;
    env->CallNonvirtualCharMethodA = &J_CallNonvirtualCharMethodA;
    env->CallNonvirtualCharMethodV = &J_CallNonvirtualCharMethodV;
    env->CallNonvirtualShortMethod = &J_CallNonvirtualShortMethod;
    env->CallNonvirtualShortMethodA = &J_CallNonvirtualShortMethodA;
    env->CallNonvirtualShortMethodV = &J_CallNonvirtualShortMethodV;
    env->CallNonvirtualIntMethod = &J_CallNonvirtualIntMethod;
    env->CallNonvirtualIntMethodA = &J_CallNonvirtualIntMethodA;
    env->CallNonvirtualIntMethodV = &J_CallNonvirtualIntMethodV;
    env->CallNonvirtualLongMethod = &J_CallNonvirtualLongMethod;
    env->CallNonvirtualLongMethodA = &J_CallNonvirtualLongMethodA;
    env->CallNonvirtualLongMethodV = &J_CallNonvirtualLongMethodV;
    env->CallNonvirtualFloatMethod = &J_CallNonvirtualFloatMethod;
    env->CallNonvirtualFloatMethodA = &J_CallNonvirtualFloatMethodA;
    env->CallNonvirtualFloatMethodV = &J_CallNonvirtualFloatMethodV;
    env->CallNonvirtualDoubleMethod = &J_CallNonvirtualDoubleMethod;
    env->CallNonvirtualDoubleMethodA = &J_CallNonvirtualDoubleMethodA;
    env->CallNonvirtualDoubleMethodV = &J_CallNonvirtualDoubleMethodV;

    // Accessing Static Fields
    env->GetStaticFieldID = &J_GetStaticFieldID;
    env->GetStaticObjectField = &J_GetStaticObjectField;
    env->GetStaticBooleanField = &J_GetStaticBooleanField;
    env->GetStaticByteField = &J_GetStaticByteField;
    env->GetStaticCharField = &J_GetStaticCharField;
    env->GetStaticShortField = &J_GetStaticShortField;
    env->GetStaticIntField = &J_GetStaticIntField;
    env->GetStaticLongField = &J_GetStaticLongField;
    env->GetStaticFloatField = &J_GetStaticFloatField;
    env->GetStaticDoubleField = &J_GetStaticDoubleField;
    env->SetStaticObjectField = &J_SetStaticObjectField;
    env->SetStaticBooleanField = &J_SetStaticBooleanField;
    env->SetStaticByteField = &J_SetStaticByteField;
    env->SetStaticCharField = &J_SetStaticCharField;
    env->SetStaticShortField = &J_SetStaticShortField;
    env->SetStaticIntField = &J_SetStaticIntField;
    env->SetStaticLongField = &J_SetStaticLongField;
    env->SetStaticFloatField = &J_SetStaticFloatField;
    env->SetStaticDoubleField = &J_SetStaticDoubleField;

    // Calling Static Methods
    env->GetStaticMethodID = &J_GetStaticMethodID;
    env->CallStaticVoidMethod = &J_CallStaticVoidMethod;
    env->CallStaticVoidMethodA = &J_CallStaticVoidMethodA;
    env->CallStaticVoidMethodV = &J_CallStaticVoidMethodV;
    env->CallStaticObjectMethod = &J_CallStaticObjectMethod;
    env->CallStaticObjectMethodA = &J_CallStaticObjectMethodA;
    env->CallStaticObjectMethodV = &J_CallStaticObjectMethodV;
    env->CallStaticBooleanMethod = &J_CallStaticBooleanMethod;
    env->CallStaticBooleanMethodA = &J_CallStaticBooleanMethodA;
    env->CallStaticBooleanMethodV = &J_CallStaticBooleanMethodV;
    env->CallStaticByteMethod = &J_CallStaticByteMethod;
    env->CallStaticByteMethodA = &J_CallStaticByteMethodA;
    env->CallStaticByteMethodV = &J_CallStaticByteMethodV;
    env->CallStaticCharMethod = &J_CallStaticCharMethod;
    env->CallStaticCharMethodA = &J_CallStaticCharMethodA;
    env->CallStaticCharMethodV = &J_CallStaticCharMethodV;
    env->CallStaticShortMethod = &J_CallStaticShortMethod;
    env->CallStaticShortMethodA = &J_CallStaticShortMethodA;
    env->CallStaticShortMethodV = &J_CallStaticShortMethodV;
    env->CallStaticIntMethod = &J_CallStaticIntMethod;
    env->CallStaticIntMethodA = &J_CallStaticIntMethodA;
    env->CallStaticIntMethodV = &J_CallStaticIntMethodV;
    env->CallStaticLongMethod = &J_CallStaticLongMethod;
    env->CallStaticLongMethodA = &J_CallStaticLongMethodA;
    env->CallStaticLongMethodV = &J_CallStaticLongMethodV;
    env->CallStaticFloatMethod = &J_CallStaticFloatMethod;
    env->CallStaticFloatMethodA = &J_CallStaticFloatMethodA;
    env->CallStaticFloatMethodV = &J_CallStaticFloatMethodV;
    env->CallStaticDoubleMethod = &J_CallStaticDoubleMethod;
    env->CallStaticDoubleMethodA = &J_CallStaticDoubleMethodA;
    env->CallStaticDoubleMethodV = &J_CallStaticDoubleMethodV;

    // String Operations
    env->NewString = &J_NewString;
    env->GetStringLength = &J_GetStringLength;
    env->GetStringChars = &J_GetStringChars;
    env->ReleaseStringChars = &J_ReleaseStringChars;
    env->NewStringUTF = &J_NewStringUTF;
    env->GetStringUTFLength = &J_GetStringUTFLength;
    env->GetStringUTFChars = &J_GetStringUTFChars;
    env->ReleaseStringUTFChars = &J_ReleaseStringUTFChars;

    // Array Operations
    env->GetArrayLength = &J_GetArrayLength;
    env->NewObjectArray = &J_NewObjectArray;
    env->GetObjectArrayElement = &J_GetObjectArrayElement;
    env->SetObjectArrayElement = &J_SetObjectArrayElement;
    env->NewBooleanArray = &J_NewBooleanArray;
    env->NewByteArray = &J_NewByteArray;
    env->NewCharArray = &J_NewCharArray;
    env->NewShortArray = &J_NewShortArray;
    env->NewIntArray = &J_NewIntArray;
    env->NewLongArray = &J_NewLongArray;
    env->NewFloatArray = &J_NewFloatArray;
    env->NewDoubleArray = &J_NewDoubleArray;
    *(void **)&env->GetBooleanArrayElements = (void *)&J_GetPrimitiveArrayElements;
    *(void **)&env->GetByteArrayElements = (void *)&J_GetPrimitiveArrayElements;
    *(void **)&env->GetCharArrayElements = (void *)&J_GetPrimitiveArrayElements;
    *(void **)&env->GetShortArrayElements = (void *)&J_GetPrimitiveArrayElements;
    *(void **)&env->GetIntArrayElements = (void *)&J_GetPrimitiveArrayElements;
    *(void **)&env->GetLongArrayElements = (void *)&J_GetPrimitiveArrayElements;
    *(void **)&env->GetFloatArrayElements = (void *)&J_GetPrimitiveArrayElements;
    *(void **)&env->GetDoubleArrayElements = (void *)&J_GetPrimitiveArrayElements;
    *(void **)&env->ReleaseBooleanArrayElements = (void *)&J_ReleasePrimitiveArrayElements;
    *(void **)&env->ReleaseByteArrayElements = (void *)&J_ReleasePrimitiveArrayElements;
    *(void **)&env->ReleaseCharArrayElements = (void *)&J_ReleasePrimitiveArrayElements;
    *(void **)&env->ReleaseShortArrayElements = (void *)&J_ReleasePrimitiveArrayElements;
    *(void **)&env->ReleaseIntArrayElements = (void *)&J_ReleasePrimitiveArrayElements;
    *(void **)&env->ReleaseLongArrayElements = (void *)&J_ReleasePrimitiveArrayElements;
    *(void **)&env->ReleaseFloatArrayElements = (void *)&J_ReleasePrimitiveArrayElements;
    *(void **)&env->ReleaseDoubleArrayElements = (void *)&J_ReleasePrimitiveArrayElements;
    env->GetBooleanArrayRegion = &J_GetBooleanArrayRegion;
    env->GetByteArrayRegion = &J_GetByteArrayRegion;
    env->GetCharArrayRegion = &J_GetCharArrayRegion;
    env->GetShortArrayRegion = &J_GetShortArrayRegion;
    env->GetIntArrayRegion = &J_GetIntArrayRegion;
    env->GetLongArrayRegion = &J_GetLongArrayRegion;
    env->GetFloatArrayRegion = &J_GetFloatArrayRegion;
    env->GetDoubleArrayRegion = &J_GetDoubleArrayRegion;
    env->SetBooleanArrayRegion = &J_SetBooleanArrayRegion;
    env->SetByteArrayRegion = &J_SetByteArrayRegion;
    env->SetCharArrayRegion = &J_SetCharArrayRegion;
    env->SetShortArrayRegion = &J_SetShortArrayRegion;
    env->SetIntArrayRegion = &J_SetIntArrayRegion;
    env->SetLongArrayRegion = &J_SetLongArrayRegion;
    env->SetFloatArrayRegion = &J_SetFloatArrayRegion;
    env->SetDoubleArrayRegion = &J_SetDoubleArrayRegion;

    // Native method registration
    env->RegisterNatives = &J_RegisterNatives;
    env->UnregisterNatives = &J_UnregisterNatives;

    // Monitor Operations
    env->MonitorEnter = &J_MonitorEnter;
    env->MonitorExit = &J_MonitorExit;

    // JavaVM
    env->GetJavaVM = &J_GetJavaVM;
}

#define CLASSES_ZIP	"classes.zip"
#define SWING_ZIP	"swing.zip"

#define EXTRA_ZIP	"extra.zip"

/*
 * Swing's classes are in swing.zip, next to classes.zip, and packages that
 * only few programs use (XML, preferences, ...) in extra.zip. Only a
 * program that needs them opens these files: the index takes time to read,
 * and memory. How the names in them begin; ci/classpath.sh reads this
 * list, too, and checks that it is complete.
 */
static const char *const swingNames[] = {
	"javax/swing/", "javax/accessibility/", "gnu/javax/swing/", "de/jamiga/swing/", NULL
};
static const char *const extraNames[] = {
	"java/awt/print/", "java/beans/", "java/nio/channels/Channels", "java/nio/charset/", "java/rmi/", "java/sql/", "java/text/Coll", "java/text/DictionaryC", "java/text/RuleB",
	"java/util/logging/", "java/util/prefs/", "javax/crypto/", "javax/imageio/", "javax/naming/", "javax/net/", "javax/print/", "javax/rmi/", "javax/security/cert/", "javax/sound/", "javax/sql/", "javax/xml/", "org/w3c/", "org/xml/",
	"com/sun/crypto/", "com/sun/jndi/", "gnu/java/beans/", "gnu/java/io/ClassLoaderO", "gnu/java/io/decode/DecoderCh", "gnu/java/io/encode/EncoderCh", "gnu/java/lang/ArrayH", "gnu/java/lang/ClassH", "gnu/java/locale/data/names/", "de/jamiga/io/words/",
	"gnu/java/net/protocol/ftp/", "gnu/java/net/protocol/https/", "gnu/java/net/protocol/mailto/", "gnu/java/nio/Channel", "gnu/java/nio/InputS", "gnu/java/nio/OutputS", "gnu/java/nio/charset/", "gnu/java/util/prefs/", "gnu/javax/sound/", "gnu/xml/",
	"de/jamiga/crypto/", "de/jamiga/imageio/", "de/jamiga/ldap/", "de/jamiga/prefs/", "de/jamiga/print/", "de/jamiga/rmi/", "de/jamiga/sound/", "de/jamiga/ssl/", "de/jamiga/xml/", "de/jamiga/xpath/", "de/jamiga/xslt/", NULL
};

/* Tells if a path ends with the name of one of our files */
static int IsZip(const char *path, const char *name) {
	int len = strlen(path) - strlen(name);
	return len >= 0 && !strcmp(path + len, name) && (!len || path[len-1] == '/' || path[len-1] == ':');
}

/*
 * Tells if a name (of a class or a resource) cannot be in a ZIP, so that
 * it need not be opened.
 */
static int NotInZip(const char *zipName, const char *name) {
	const char *const *names = IsZip(zipName, SWING_ZIP) ? swingNames : IsZip(zipName, EXTRA_ZIP) ? extraNames : NULL;
	if(!names) return 0;
	for(; *names; names++) {
		if(**names == *name && !strncmp(name, *names, strlen(*names))) return 0;
	}
	return 1;
}

/**
 * This method initializes a structure that keeps generic information for
 * the VM, such as classpath, settings, etc.
 *
 * @param vm (JavaVM *)
 * @param vmArgs (struct JDK1_1InitArgs *)
 */
void InitializeVMArgs(JavaVM *vm, struct JDK1_1InitArgs *vmArgs) {
	struct VMInfo *vmInfo;
	char *fullPath, *buf;
	int pathCnt=1;
	HEAPHANDLE h = RequestHeapMem(*vm, sizeof(struct VMInfo), MEM_STATUS_ALWAYSREACHED | MEM_STATUS_LOCKED);
	
	if(!h) return;
	vmInfo = GetHeapAddress(*vm, h);
	if(!vmInfo) return;
	vmInfo->userClassPath = strdup(vmArgs->classpath);
#ifdef JAMIGA_JDK17
	// The class library only. Its class loader has the rest (java.class.path)
	{
		const char *sys = java17BootPath ? java17BootPath : FileExists("PROGDIR:lib/modules") ? "PROGDIR:lib/modules" : "lib/modules";
		h = RequestHeapMem(*vm, strlen(sys) + 1, MEM_STATUS_ALWAYSREACHED | MEM_STATUS_LOCKED);
		if(!h) return;
		fullPath = GetHeapAddress(*vm, h);
		if(!fullPath) return;
		strcpy(fullPath, sys);
	}
#else
	// The class library next to the VM comes first (so java works in any
	// directory), unless the class path names a classes.zip itself.
	// (vamos knows no PROGDIR:, there it is classes.zip in the current dir.)
	{
		const char *sys = strstr(vmArgs->classpath, "classes.zip") ? ""
			: FileExists("PROGDIR:classes.zip") ? "PROGDIR:classes.zip," : "classes.zip,";
		char *entry, *zip;
		// Room for two more classes.zip entries, which become swing.zip and extra.zip
		h = RequestHeapMem(*vm, 3 * (strlen(sys) + strlen(vmArgs->classpath)) + 3, MEM_STATUS_ALWAYSREACHED | MEM_STATUS_LOCKED);
		if(!h) return;
		fullPath = GetHeapAddress(*vm, h);
		if(!fullPath) return;
		strcpy(fullPath, sys);
		strcat(fullPath, vmArgs->classpath);
		// swing.zip and extra.zip are next to classes.zip
		zip = strstr(fullPath, CLASSES_ZIP);
		if(zip && (zip[11] == ',' || zip[11] == 0)) {
			int len;
			for(entry = zip; entry > fullPath && entry[-1] != ','; entry--) ;
			len = (int)(zip - entry);	// the directory
			memmove(zip + 11 + 2 * (1 + len + 9), zip + 11, strlen(zip + 11) + 1);
			zip += 11;
			*zip++ = ',';
			memcpy(zip, entry, len);
			memcpy(zip + len, SWING_ZIP, 9);
			zip += len + 9;
			*zip++ = ',';
			memcpy(zip, entry, len);
			memcpy(zip + len, EXTRA_ZIP, 9);
		}
	}
#endif
	// Count the number of classpathes first:
	buf = fullPath;
	while(*buf) {
		if(*(buf++)==',')pathCnt++;
	}
	vmInfo->classPathCount = pathCnt;

	h = RequestHeapMem(*vm, sizeof(char *) * pathCnt, MEM_STATUS_ALWAYSREACHED | MEM_STATUS_LOCKED);
	if(!h) return;
	vmInfo->classPaths = GetHeapAddress(*vm, h);
	if(!vmInfo->classPaths) return;

	buf = fullPath;
	pathCnt = 1;
	vmInfo->classPaths[0] = fullPath;
	while(*buf) {
		if(*buf == ',') {
			*buf = 0;
			vmInfo->classPaths[pathCnt++] = ++buf;
		}
		else buf++;
	}

	// ZIP/JAR indexes are read on first use (plain memory, freed at exit)
	vmInfo->zips = calloc(pathCnt, sizeof(struct ZipIndex *));
	vmInfo->zipState = calloc(pathCnt, 1);

	// Register with VM
	(*vm)->reserved2 = vmInfo;
}

/**
 * Closes the ZIP/JAR files of the class path (at VM exit). Without this
 * every run left the file handle of classes.zip open, which AmigaOS
 * never gets back (Avail shrank a little with every java run).
 *
 * @param vm (JavaVM *) the vm in question
 */
void CloseClassPathZips(JavaVM *vm) {
	struct VMInfo *vmInfo = (struct VMInfo *)(*vm)->reserved2;
	int i;

	if(!vmInfo || !vmInfo->zips) return;
	for(i=0; i<vmInfo->classPathCount; i++) {
		if(vmInfo->zips[i]) ZipFreeIndex(vmInfo->zips[i]);
		vmInfo->zips[i] = NULL;
		if(vmInfo->zipState) vmInfo->zipState[i] = -1;
	}
	free(vmInfo->zips);
	free(vmInfo->zipState);
	vmInfo->zips = NULL;
	vmInfo->zipState = NULL;
}

/**
 * This method creates a stub class for primitive datatypes
 *
 * @param vm (JavaVM *)
 * @param name (char *)
 * @param clazz (jclass)
 * @return the class (jclass)
 */
static jclass GenerateClass(JNIEnv *env, char *name, jclass clazz, jclass superClass, HEAPHANDLE loader) {
    JavaVM *vm = (JavaVM *)((*env)->reserved0);
    HEAPHANDLE h = RequestHeapMem(*vm, sizeof(struct ClassInfo) + 2 * sizeof(HEAPHANDLE), MEM_STATUS_CLASS | MEM_STATUS_ALWAYSREACHED | MEM_STATUS_LOCKED);
    struct ClassInfo *retVal;
    int i;

    if(!h) return NULL;
    retVal = GetHeapAddress(*vm, h);
    if(!retVal) return NULL;

    retVal->object.clazz = clazz;
    retVal->loader = loader;
    retVal->constPoolCount = 0;
    retVal->constPool = NULL;
    retVal->accessFlags = CLASS_FLAG_PRIMITIVE;
    retVal->status = 3;
    retVal->className = name;
    retVal->superClass = superClass;
    if(name[0] == '[') {
        for(i=T_BOOLEAN; i<=T_LONG && primitiveArrays[i].name[1] != name[1]; i++);
        retVal->arrayFlags = i <= T_LONG ? primitiveArrays[i].flags : ARRAY_TYPE_REF;
        retVal->storeAny = 1;		// until J_NewObjectArray() knows the elements
    }
    RegisterHeapClass(*vm, h, loader);
    retVal->interfaceCount = 0;
    retVal->interfaces = NULL;
    retVal->instanceVarCount = 0;
    retVal->instanceVars = NULL;
    retVal->instanceVarEnd = sizeof(struct ObjectInfo);
    retVal->classVarCount = 0;
    retVal->classVars = NULL;
    retVal->methodCount = 0;
    retVal->methods = NULL;

    if(name[0] == '[') {
        // Arrays are no primitive types (isPrimitive() was true for them):
        // public final abstract, Cloneable and Serializable
        retVal->accessFlags = CLASS_FLAG_ARRAY | 0x0001 | 0x0010 | 0x0400;
        retVal->interfaceCount = 2;
        retVal->interfaces = (HEAPHANDLE *)((int)retVal + sizeof(struct ClassInfo));
        retVal->interfaces[0] = (*env)->FindClass(env, "java/lang/Cloneable");
        retVal->interfaces[1] = (*env)->FindClass(env, "java/io/Serializable");
    }
#ifdef JAMIGA_JDK17
    Java17ClassMade(env, h);
#endif

    return h;
}

jclass GeneratePrimitiveClass(JNIEnv *env, char *name, jclass clazz, jclass superClass) {
    return GenerateClass(env, name, clazz, superClass, NULL);
}

/* An array class, whose name is copied. The lock of the class loader must be held. */
static jclass GenerateArrayClass(JNIEnv *env, const char *name, HEAPHANDLE loader) {
    JavaVM *vm = (JavaVM *)(*env)->reserved0;
    HEAPHANDLE h = RequestHeapMem(*vm, strlen(name) + 1, MEM_STATUS_ALWAYSREACHED | MEM_STATUS_LOCKED);
    char *nameCopy = h ? (char *)GetHeapAddress(*vm, h) : NULL;

    if(!nameCopy) return NULL;
    strcpy(nameCopy, name);
    return GenerateClass(env, nameCopy, (*env)->FindClass(env, "java/lang/Class"), (*env)->FindClass(env, "java/lang/Object"), loader);
}

/**
 * This method initilizes the primitive datatypes
 *
 * @param vm (JavaVM *) the java vm
 * @param env (JNIEnv *) the initial environment
 * @return a success/failure flag
 */
int InitializePrimitives(JavaVM *vm, JNIEnv *env) {
    jclass clazz = (*env)->FindClass(env, "java/lang/Class");

    primitiveVoid = GeneratePrimitiveClass(env, "void", clazz, NULL);
    primitiveBoolean = GeneratePrimitiveClass(env, "boolean", clazz, NULL);
    primitiveByte = GeneratePrimitiveClass(env, "byte", clazz, NULL);
    primitiveChar = GeneratePrimitiveClass(env, "char", clazz, NULL);
    primitiveShort = GeneratePrimitiveClass(env, "short", clazz, NULL);
    primitiveInt = GeneratePrimitiveClass(env, "int", clazz, NULL);
    primitiveLong = GeneratePrimitiveClass(env, "long", clazz, NULL);
    primitiveFloat = GeneratePrimitiveClass(env, "float", clazz, NULL);
    primitiveDouble = GeneratePrimitiveClass(env, "double", clazz, NULL);

    return JNI_OK;
}

/************************************************************************
 *
 * V   V EEEEE RRRR   SSSS III  OOO  N   N
 * V   V E     R   R S      I  O   O NN  N
 * V   V EEE   RRRR   SSS   I  O   O N N N
 *  V V  E     R   R     S  I  O   O N  NN
 *   V   EEEEE R   R SSSS  III  OOO  N   N
 *
 ***********************************************************************/

/**
 * Returns the version information about this JNI
 *
 * @param env (JNIEnv *) pointer to the JNIEnv structure
 * @return the version code (jint)
 */
jint J_GetVersion(JNIEnv *env) {
	return JNI_VERSION_1_4;
}

/************************************************************************
 *
 *  CCCC L      AAA   SSSS  SSSS
 * C     L     A   A S     S
 * C     L     AAAAA  SSS   SSS
 * C     L     A   A     S     S
 *  CCCC LLLLL A   A SSSS  SSSS
 *
 ***********************************************************************/

/**
 * Defines (loads) a class from a buffer of raw class data
 *
 * @param env (JNIEnv *)
 * @param name (char *) the class name (Utf8)
 * @param loader (jobject) the loader used
 * @param buf (jbyte *) the byte array
 * @param bufLen (jsize) the size (length) of the buffer
 * @return a java class object
 */
jclass J_DefineClass(JNIEnv *env, const char *name, jobject loader, const jbyte *buf, jsize bufLen) {
	jclass retVal;
	PROF_ENTER(PROF_DEFINE, profSave);
	retVal = loadClass(env, name, loader, buf, bufLen);
	PROF_LEAVE(profSave);
	return retVal;
}

/**
 * Searches the full classpath for a class of the given name, loads it and
 * returns a reference to it.
 *
 * @param env (JNIEnv *)
 * @param name (char *) the class name (Utf8)
 * @return a java class object
 */
static jclass FindClassLocked(JNIEnv *env, const char *name);
static int ReadResourceLocked(JNIEnv *env, const char *name, unsigned char *buf, int bufLen);

/* The last class that nobody found, for the message of an exception */
static char missingClass[140];

/*
 * Class loading is serialized: loadClass() makes a class visible to
 * FindHeapClass() before it is filled in, so a second thread could get a
 * half-loaded class (seen as random interpreter errors when the AWT event
 * thread and the main thread loaded classes at the same time). A class
 * counts as loaded once loadClass() has numbered it.
 */
static struct SignalSemaphore classLoaderSemaphore;
static int classLoaderSemaphoreReady = 0;

jclass J_FindClass(JNIEnv *env, const char *name) {
	JavaVM *vm = (JavaVM *)(*env)->reserved0;
	struct ClassInfo *clInfo;
	jclass retVal;

	// Fast path: completely loaded classes need no lock
	retVal = (jclass)FindHeapClass(*vm, (char *)name, NULL);
	if(retVal) {
		clInfo = (struct ClassInfo *)GetHeapAddress(*vm, (HEAPHANDLE)retVal);
		if(clInfo && (clInfo->status & CLASS_STATUS_NUMBERED)) return retVal;
	}

	if(!classLoaderSemaphoreReady) {
		Forbid();
		if(!classLoaderSemaphoreReady) InitSemaphore(&classLoaderSemaphore);
		classLoaderSemaphoreReady = 1;
		Permit();
	}

	SemObtain(&classLoaderSemaphore);
	retVal = FindClassLocked(env, name);
	ReleaseSemaphore(&classLoaderSemaphore);
	return retVal;
}

/*
 * Classes from classes.zip belong to the boot class loader (getClassLoader()
 * is null); all others are the application's, and getClassLoader() gives
 * the system class loader for them, as programs like BeanShell expect.
 */
/* classes.zip, swing.zip or extra.zip? */
/* Are the classes in one file, not in a directory? */
#ifdef JAMIGA_JDK17
#define IsArchive(path) (strstr(path, ".jar") || strstr(path, ".zip") || (strlen(path) >= 7 && !strcmp((path) + strlen(path) - 7, "modules")))
#else
#define IsArchive(path) (strstr(path, ".jar") || strstr(path, ".zip"))
#endif

static int IsSystemZip(const char *pathEntry) {
	return strstr(pathEntry, CLASSES_ZIP) || strstr(pathEntry, SWING_ZIP) || IsZip(pathEntry, EXTRA_ZIP);
}

static void MarkAppClass(JNIEnv *env, jclass cls, const char *pathEntry) {
	JavaVM *vm = (JavaVM *)(*env)->reserved0;
	struct ClassInfo *clInfo;

#ifdef JAMIGA_JDK17
	return;		// (the others come from a class loader in Java)
#endif
	if(!cls || IsSystemZip(pathEntry)) return;
	clInfo = (struct ClassInfo *)GetHeapAddress(*vm, (HEAPHANDLE)cls);
	if(clInfo) clInfo->status |= CLASS_STATUS_APPCLASS;
}

/* (FileExists() is not for directories) */
static int PathExists(const char *name) {
	BPTR lock = Lock((STRPTR)name, ACCESS_READ);
	if(lock) UnLock(lock);
	return lock != 0;
}

/*
 * Class-Path in the manifest of a JAR: more JARs and directories, whose names
 * begin where the JAR is. They come right behind it in the class path, those
 * that do not exist are left out. The arrays of before stay (the others may be
 * using them; this happens once or twice). The caller has the class loader's
 * semaphore. Returns the number of new entries.
 */
static int AddManifestPath(struct VMInfo *vmInfo, int jar) {
	const char *own = vmInfo->classPaths[jar], *end;
	char *value, *item, *p, *q, *name, **found = NULL, **paths;
	struct ZipIndex **zips;
	signed char *state;
	int dir = 0, i, count = 0, max = 1, total;

	if(IsSystemZip(own)) return 0;
	value = ZipManifestValue(vmInfo->zips[jar], "Class-Path");
	if(!value) return 0;
	for(i = 0; own[i]; i++) if(own[i] == '/' || own[i] == ':') dir = i + 1;
	for(p = value; *p; p++) if(*p == ' ') max++;
	found = malloc(max * sizeof(char *));
	for(item = value; found && *item; item = p) {
		for(p = item; *p && *p != ' '; p++) ;
		end = p;
		while(*p == ' ') p++;
		if(end == item) continue;
		name = malloc(dir + (end - item) + 1);
		if(!name) break;
		q = name;
		if(!strncmp(item, "file:", 5)) {
			// An URL with the whole path (file:/Work:dir/x.jar)
			for(item += 5; item < end && *item == '/'; item++) ;
		}
		else {
			memcpy(name, own, dir);
			q += dir;
			// One level up: without the last directory, or with an empty
			// name, as the Amiga has it (else the same JAR had many names)
			for(;;) {
				if(end - item >= 2 && item[0] == '.' && item[1] == '/') item += 2;
				else if(end - item >= 3 && item[0] == '.' && item[1] == '.' && item[2] == '/') {
					char *up = q - 1;
					item += 3;
					while(up > name && up[-1] != '/' && up[-1] != ':') up--;
					if(q - name >= 2 && up < q - 1) q = up;
					else *q++ = '/';
				}
				else break;
			}
		}
		while(item < end) {
			unsigned int c;
			if(*item == '%' && end - item > 2 && sscanf(item + 1, "%2x", &c) == 1) {
				*q++ = (char)c;
				item += 3;
			}
			else *q++ = *item++;
		}
		*q = 0;
		for(i = 0; i < vmInfo->classPathCount && strcmp(vmInfo->classPaths[i], name); i++) ;
		if(name[0] && i == vmInfo->classPathCount && PathExists(name)) found[count++] = name;
		else free(name);
	}
	total = vmInfo->classPathCount + count;
	if(count) {
		paths = malloc(total * sizeof(char *));
		zips = calloc(total, sizeof(struct ZipIndex *));
		state = calloc(total, 1);
		if(paths && zips && state) {
			int rest = vmInfo->classPathCount - jar - 1;
			memcpy(paths, vmInfo->classPaths, (jar + 1) * sizeof(char *));
			memcpy(zips, vmInfo->zips, (jar + 1) * sizeof(struct ZipIndex *));
			memcpy(state, vmInfo->zipState, jar + 1);
			memcpy(paths + jar + 1, found, count * sizeof(char *));
			memcpy(paths + jar + 1 + count, vmInfo->classPaths + jar + 1, rest * sizeof(char *));
			memcpy(zips + jar + 1 + count, vmInfo->zips + jar + 1, rest * sizeof(struct ZipIndex *));
			memcpy(state + jar + 1 + count, vmInfo->zipState + jar + 1, rest);
			Forbid();
			vmInfo->classPaths = paths;
			vmInfo->zips = zips;
			vmInfo->zipState = state;
			vmInfo->classPathCount = total;
			Permit();
		}
		else count = 0;
	}
	free(found);
	free(value);
	return count;
}

/* Opens a JAR of the class path at its first use. Returns 1 if it is there */
static int OpenClassPathZip(struct VMInfo *vmInfo, int i, int *added) {
	if(!vmInfo->zips || !vmInfo->zipState) return 0;
	if(vmInfo->zipState[i] == 0) {
		PROF_ENTER(PROF_READ, profSave);
		vmInfo->zips[i] = ZipOpenIndex(vmInfo->classPaths[i]);
		vmInfo->zipState[i] = vmInfo->zips[i] ? 1 : -1;
		if(vmInfo->zips[i]) *added += AddManifestPath(vmInfo, i);
		PROF_LEAVE(profSave);
	}
	return vmInfo->zipState[i] == 1;
}

static jclass FindClassLocked(JNIEnv *env, const char *name) {
	JavaVM *vm = (JavaVM *)(*env)->reserved0;
	struct VMInfo *vmInfo = (struct VMInfo *)(*vm)->reserved2;
	HEAPHANDLE h, hf;
	char *myPath;
	unsigned char *buffer;
	int i, n, fileSize, fileRead;
	int first = 0;
	jclass retVal = NULL;

	// Check first, if class was already loaded (or is being loaded by
	// this task further up the call chain):
	retVal = (jclass)FindHeapClass(*vm, (char *)name, NULL);
	if(retVal) {
		return retVal;
	}

        // Now check, if we are talking about an array class
        if(name[0] == '[') {
            // (only of classes that there are; other class loaders make their own)
            const char *element = name;
            while(*element == '[') element++;
            if(*element == 'L' && !JaFindType(env, NULL, element)) return NULL;
            return GenerateArrayClass(env, name, NULL);
        }


	// Okay, not loaded yet, so load class. classes.zip has some programs
	// without a package (HelloWorld): one of the user with the same name goes
	// first, so a first round leaves out our own zip files.
	if(!strchr(name, '/')) first = vmInfo->classPathCount;
	for(n = -first; n<vmInfo->classPathCount; n++) {
		i = n < 0 ? n + first : n;
		if(n < 0 && IsSystemZip(vmInfo->classPaths[i])) continue;
		if(IsArchive(vmInfo->classPaths[i])) {
			// In zipped file (see zipfile.h)
			int added = 0;
			if(NotInZip(vmInfo->classPaths[i], name)) continue;
			if(!OpenClassPathZip(vmInfo, i, &added)) continue;
			if(n < 0) {
				// (the first round has more to do, too)
				first += added;
				n -= added;
			}

			h = RequestHeapMem(*vm, strlen(name) + 8, MEM_STATUS_ALWAYSREACHED | MEM_STATUS_LOCKED);
			if(!h) break;
			myPath = GetHeapAddress(*vm, h);
			if(!myPath) break;
			strcpy(myPath, name);
			strcat(myPath, ".class");

			{
				/* (this reads the entry into the buffer already) */
				PROF_ENTER(PROF_READ, profSave);
				fileSize = ZipEntrySize(vmInfo->zips[i], myPath);
				PROF_LEAVE(profSave);
			}
			if(fileSize == -2) {
				printf("JAmiga: %s in %s is encrypted or in a compression other than deflate\n", myPath, vmInfo->classPaths[i]);
			}
			if(fileSize > 0) {
				hf = RequestHeapMem(*vm, fileSize, MEM_STATUS_ALWAYSREACHED | MEM_STATUS_LOCKED);
				if(!hf) break;
				buffer = GetHeapAddress(*vm, hf);
				if(!buffer) break;

				{
					PROF_ENTER(PROF_READ, profSave);
					fileRead = ZipReadEntry(vmInfo->zips[i], myPath, buffer, fileSize);
					PROF_LEAVE(profSave);
				}
				if(vmProfClasses) VmProfClassLog(myPath);
				if(fileRead != fileSize) {
					printf("JAmiga: cannot read %s in %s (damaged, or not enough memory)\n", myPath, vmInfo->classPaths[i]);
					ReleaseHeapMem(*vm, hf);
					ReleaseHeapMem(*vm, h);
					break;
				}

				retVal = J_DefineClass(env, name, NULL, (jbyte *)buffer, fileSize);
				MarkAppClass(env, retVal, vmInfo->classPaths[i]);
				ReleaseHeapMem(*vm, hf);
				ReleaseHeapMem(*vm, h);
				return retVal;
			}

			ReleaseHeapMem(*vm, h);
		}
		else {
			// Normal Folder
			h = RequestHeapMem(*vm, strlen(vmInfo->classPaths[i]) + 8 + strlen(name), MEM_STATUS_ALWAYSREACHED | MEM_STATUS_LOCKED);
			if(!h) break;
			myPath = GetHeapAddress(*vm, h);
			if(!myPath) break;
			// "." and "" are the current directory; no '/' after "dir/" or "VOL:"
			if(!strcmp(vmInfo->classPaths[i], ".")) myPath[0] = 0;
			else strcpy(myPath, vmInfo->classPaths[i]);
			if(myPath[0] && myPath[strlen(myPath)-1] != '/' && myPath[strlen(myPath)-1] != ':') strcat(myPath, "/");
			strcat(myPath, name);
			strcat(myPath, ".class");

			if(FileExists(myPath)) {
				fileSize = FileSize(myPath);
				if(fileSize <= 0) break;
				hf = RequestHeapMem(*vm, fileSize, MEM_STATUS_ALWAYSREACHED | MEM_STATUS_LOCKED);
				if(!hf) break;
				buffer = GetHeapAddress(*vm, hf);
				if(!buffer) break;

				fileRead = FileReadToBuffer(myPath, buffer, fileSize);
				if(fileRead	!= fileSize) break;

				retVal = J_DefineClass(env, name, NULL, (jbyte *)buffer, fileSize);
				MarkAppClass(env, retVal, vmInfo->classPaths[i]);
				ReleaseHeapMem(*vm, hf);
				ReleaseHeapMem(*vm, h);
				return retVal;
			}

			ReleaseHeapMem(*vm, h);
		}
	}

	if(n == vmInfo->classPathCount) {
		strncpy(missingClass, name, sizeof(missingClass) - 1);
	}
	return NULL;
}

/* A free lock is made at the first use */
static void LockClassLoader(void) {
	if(!classLoaderSemaphoreReady) {
		Forbid();
		if(!classLoaderSemaphoreReady) InitSemaphore(&classLoaderSemaphore);
		classLoaderSemaphoreReady = 1;
		Permit();
	}
	SemObtain(&classLoaderSemaphore);
}

/* Asks a class loader written in Java (loadClass()) */
static jclass AskClassLoader(JNIEnv *env, HEAPHANDLE loader, const char *name) {
	static jmethodID loadMethod = NULL;
	char stackBuf[128];
	char *copy = stackBuf;
	int len = strlen(name), i;
	jstring str;
	jclass clazz, retVal = NULL;
	jthrowable exc, pending;

	if(!loadMethod) {
		clazz = (*env)->FindClass(env, "java/lang/ClassLoader");
		if(clazz) loadMethod = (*env)->GetMethodID(env, clazz, "loadClass", "(Ljava/lang/String;)Ljava/lang/Class;");
		if(!loadMethod) return NULL;
	}
	if(len >= (int)sizeof(stackBuf)) copy = OSAllocMemory(len + 1);
	if(!copy) return NULL;
	for(i = 0; i <= len; i++) copy[i] = name[i] == '/' ? '.' : name[i];
	// The VM may be looking for the handler of an exception right now
	pending = (*env)->ExceptionOccurred(env);
	if(pending) (*env)->ExceptionClear(env);
	str = (*env)->NewStringUTF(env, copy);
	if(copy != stackBuf) OSFreeMemory(copy);
	if(str) retVal = (jclass)(*env)->CallObjectMethod(env, (jobject)loader, loadMethod, str);
	exc = (*env)->ExceptionOccurred(env);
	if(exc) {
		retVal = NULL;
		clazz = (*env)->FindClass(env, "java/lang/ClassNotFoundException");
		if(clazz && (*env)->IsInstanceOf(env, exc, clazz)) {
			(*env)->ExceptionClear(env);
			strncpy(missingClass, name, sizeof(missingClass) - 1);
		}
	}
	if(pending) {
		if((*env)->ExceptionOccurred(env)) (*env)->ExceptionClear(env);
		(*env)->Throw(env, pending);
	}
	return retVal;
}

/**
 * Finds the class that a name stands for in the classes of a class loader:
 * this loader is asked (loadClass()), which usually asks its parent first.
 * The answer is remembered. No lock may be held here, since Java code runs.
 *
 * @param env (JNIEnv *)
 * @param loader (HEAPHANDLE) the class loader, NULL: that of the VM
 * @param name (char *) "java/lang/String", "[I", "[Ljava/lang/String;"
 * @return the class, or NULL (with an exception, unless there is no such class)
 */
jclass JaFindClass(JNIEnv *env, HEAPHANDLE loader, const char *name) {
	JavaVM *vm = (JavaVM *)(*env)->reserved0;
	struct ClassInfo *clInfo;
	jclass retVal;

#ifdef JAMIGA_JDK17
	// (java.sql and others have a class loader written in Java)
	if(!loader) return (*env)->FindClass(env, name);
	if(!strncmp(name, "java/", 5)) {
		retVal = (*env)->FindClass(env, name);
		if(retVal || (*env)->ExceptionOccurred(env)) return retVal;
	}
#else
	if(!loader || !strncmp(name, "java/", 5)) return (*env)->FindClass(env, name);
#endif
	retVal = (jclass)FindHeapClass(*vm, (char *)name, loader);
	if(retVal) {
		clInfo = (struct ClassInfo *)GetHeapAddress(*vm, (HEAPHANDLE)retVal);
		if(name[0] == '[' || (clInfo->status & CLASS_STATUS_NUMBERED)) return retVal;
	}
	if(name[0] == '[') {
		// An array belongs to the loader of its elements
		const char *element = name;
		jclass elClass;

		while(*element == '[') element++;
		if(*element != 'L') return (*env)->FindClass(env, name);
		elClass = JaFindType(env, loader, element);
		if(!elClass) return NULL;
		clInfo = (struct ClassInfo *)GetHeapAddress(*vm, (HEAPHANDLE)elClass);
		if(!clInfo->loader) retVal = (*env)->FindClass(env, name);
		else {
			LockClassLoader();
			retVal = (jclass)FindHeapClass(*vm, (char *)name, clInfo->loader);
			if(!retVal) retVal = GenerateArrayClass(env, name, clInfo->loader);
			ReleaseSemaphore(&classLoaderSemaphore);
		}
		if(retVal && clInfo->loader != loader) RegisterHeapClass(*vm, (HEAPHANDLE)retVal, loader);
		return retVal;
	}
	retVal = AskClassLoader(env, loader, name);
	if(retVal && !FindHeapClass(*vm, (char *)name, loader)) {
		clInfo = (struct ClassInfo *)GetHeapAddress(*vm, (HEAPHANDLE)retVal);
		// (a class of another name would be a mistake of the loader)
		if(strcmp((char *)clInfo->className, name)) return NULL;
		RegisterHeapClass(*vm, (HEAPHANDLE)retVal, loader);
	}
	return retVal;
}

/**
 * The class for the first type in a descriptor ("[I", "Ljava/lang/String;",
 * "[[Ljava/lang/String;"), which must not be a primitive type.
 */
jclass JaFindType(JNIEnv *env, HEAPHANDLE loader, const char *descriptor) {
	char stackBuf[128];
	char *copy = stackBuf;
	const char *end = descriptor;
	int len;
	jclass retVal;

	while(*end == '[') end++;
	if(*end == 'L') while(*end && *end != ';') end++;
	if(*descriptor == 'L') len = end - ++descriptor;
	else len = end + 1 - descriptor;
	if(len >= (int)sizeof(stackBuf)) copy = OSAllocMemory(len + 1);
	if(!copy) return NULL;
	memcpy(copy, descriptor, len);
	copy[len] = 0;
	retVal = JaFindClass(env, loader, copy);
	if(copy != stackBuf) OSFreeMemory(copy);
	return retVal;
}

/**
 * Throws what fits when a class that the program needs was not found: an
 * OutOfMemoryError if there is such a class, but no memory for it, or a
 * NoClassDefFoundError that also names the superclass if that one is
 * missing. Does nothing if there is an exception already.
 *
 * @param env (JNIEnv *)
 * @param name (char *) the name of the class
 * @param refused (unsigned long) osMemRefused before the class was looked for
 */
void JaRaiseNoClass(JNIEnv *env, const char *name, unsigned long refused) {
	char msg[300];
	int size;

	if((*env)->ExceptionOccurred(env)) return;
	if(osMemRefused != refused && strlen(name) < 200) {
		strcpy(msg, name);
		strcat(msg, ".class");
		LockClassLoader();
		size = ReadResourceLocked(env, msg, NULL, 0);
		ReleaseSemaphore(&classLoaderSemaphore);
		if(size > 0) {
			RaiseException(env, "java/lang/OutOfMemoryError", NULL);
			return;
		}
	}
	msg[0] = 0;
	strncat(msg, name, 140);
	if(missingClass[0] && strcmp(missingClass, name)) {
		strcat(msg, " (no ");
		strcat(msg, missingClass);
		strcat(msg, ")");
	}
	RaiseException(env, "java/lang/NoClassDefFoundError", msg);
}

/* JaFindType(), but NULL always means that there is an exception */
jclass JaRequireType(JNIEnv *env, HEAPHANDLE loader, const char *descriptor) {
	unsigned long refused = osMemRefused;
	jclass retVal = JaFindType(env, loader, descriptor);
	char name[140];
	int len = 0;

	if(retVal) return retVal;
	while(*descriptor == '[') descriptor++;
	if(*descriptor == 'L') descriptor++;
	while(*descriptor && *descriptor != ';' && len < (int)sizeof(name) - 1) name[len++] = *descriptor++;
	name[len] = 0;
	JaRaiseNoClass(env, name, refused);
	return NULL;
}

/*
 * Reads a resource (any file, e.g. a .properties file) from the class
 * path, the same places FindClassLocked() searches. With buf NULL only the
 * size is returned. Returns the size, or -1 if there is no such resource.
 */
static int ReadResourceLocked(JNIEnv *env, const char *name, unsigned char *buf, int bufLen) {
	JavaVM *vm = (JavaVM *)(*env)->reserved0;
	struct VMInfo *vmInfo = (struct VMInfo *)(*vm)->reserved2;
	char path[300];
	int i, size;

	while(*name == '/') name++;
	if(!*name || strlen(name) > 200) return -1;
	for(i=0; i<vmInfo->classPathCount; i++) {
		if(IsArchive(vmInfo->classPaths[i])) {
			int added = 0;
			if(NotInZip(vmInfo->classPaths[i], name)) continue;
			if(!OpenClassPathZip(vmInfo, i, &added)) continue;
			size = ZipEntrySize(vmInfo->zips[i], name);
			if(size < 0) continue;
			if(!buf) return size;
			return ZipReadEntry(vmInfo->zips[i], name, buf, bufLen < size ? bufLen : size);
		}
		else {
			if(strlen(vmInfo->classPaths[i]) > 90) continue;
			if(!strcmp(vmInfo->classPaths[i], ".")) path[0] = 0;
			else strcpy(path, vmInfo->classPaths[i]);
			if(path[0] && path[strlen(path)-1] != '/' && path[strlen(path)-1] != ':') strcat(path, "/");
			strcat(path, name);
			if(!FileExists(path)) continue;
			size = FileSize(path);
			if(size < 0) continue;
			if(!buf) return size;
			return FileReadToBuffer(path, buf, bufLen < size ? bufLen : size);
		}
	}
	return -1;
}

/*
 * Returns the bytes of a resource on the class path as a new byte[], or
 * NULL if there is none (see de.jamiga.io.Resources).
 */
jbyteArray JaReadResource(JNIEnv *env, const char *name) {
	jbyteArray arr;
	jbyte *data;
	int size, got;

	if(!classLoaderSemaphoreReady) {
		Forbid();
		if(!classLoaderSemaphoreReady) InitSemaphore(&classLoaderSemaphore);
		classLoaderSemaphoreReady = 1;
		Permit();
	}

	SemObtain(&classLoaderSemaphore);
	size = ReadResourceLocked(env, name, NULL, 0);
	ReleaseSemaphore(&classLoaderSemaphore);
	if(size < 0) return NULL;

	arr = (*env)->NewByteArray(env, size);
	if(!arr) return NULL;
	if(size == 0) return arr;
	data = (*env)->GetByteArrayElements(env, arr, NULL);
	if(!data) return NULL;
	SemObtain(&classLoaderSemaphore);
	got = ReadResourceLocked(env, name, (unsigned char *)data, size);
	ReleaseSemaphore(&classLoaderSemaphore);
	(*env)->ReleaseByteArrayElements(env, arr, data, 0);
	return got == size ? arr : NULL;
}

/**
 * Returns a given class' superclass.
 *
 * @param env (JNIEnv *)
 * @param clazz (jclass) the superclass object
 */
jclass J_GetSuperclass(JNIEnv *env, jclass clazz) {
	JavaVM *vm = (JavaVM *)(*env)->reserved0;
	struct ClassInfo *clInfo = (struct ClassInfo *)GetHeapAddress(*vm, (HEAPHANDLE)clazz);
	return (jclass)clInfo->superClass;
}

/**
 * Checks, if the first class can be cast to the second class.
 *
 * @param env (JNIEnv *)
 * @param clazz1 (jclass) the first class
 * @param clazz2 (jclass) the second class
 * @return if clazz1 can be cast into clazz2 (boolean)
 */
/**
 * The class of an array's components from the part of the array class
 * name after its first '[' ("Ljava/lang/String;" or "[I"), or NULL.
 */
static jclass ArrayComponentClass(JNIEnv *env, HEAPHANDLE loader, const char *name) {
	jclass c;

	jthrowable pending = (*env)->ExceptionOccurred(env);

	c = JaFindType(env, loader, name);
	if(!c) {
		(*env)->ExceptionClear(env);
		if(pending) (*env)->Throw(env, pending);
	}
	return c;
}

jboolean J_IsAssignableFrom(JNIEnv *env, jclass clazz1, jclass clazz2) {
	JavaVM *vm = (JavaVM *)(*env)->reserved0;
	struct ClassInfo *clInfo1 = (struct ClassInfo *)GetHeapAddress(*vm, (HEAPHANDLE)clazz1);
	struct ClassInfo *clInfo2 = (struct ClassInfo *)GetHeapAddress(*vm, (HEAPHANDLE)clazz2);
	struct ClassInfo *interf;
	int i;

	// Directly same class?
	if(clInfo1 == clInfo2) return JNI_TRUE;
	if(!clInfo1 || !clInfo2) return JNI_FALSE;

	// A class (not an interface): only the superclasses count
	if(!((clInfo1->accessFlags | clInfo2->accessFlags) & (CLASS_FLAG_ARRAY | CLASS_FLAG_INTERFACE))) {
		HEAPHANDLE super;
		for(super = clInfo1->superClass; super; super = ((struct ClassInfo *)*super)->superClass)
			if(super == (HEAPHANDLE)clazz2) return JNI_TRUE;
		return JNI_FALSE;
	}

	// Arrays of references: String[] is an Object[], MouseListener[] an
	// EventListener[] (component types compared, arrays are covariant)
	if((clInfo1->accessFlags & CLASS_FLAG_ARRAY) && (clInfo2->accessFlags & CLASS_FLAG_ARRAY)) {
		const char *n1 = (const char *)clInfo1->className + 1;
		const char *n2 = (const char *)clInfo2->className + 1;
		jclass c1, c2;

		if((*n1 != 'L' && *n1 != '[') || (*n2 != 'L' && *n2 != '[')) return JNI_FALSE;
		if(!strcmp(n2, "Ljava/lang/Object;")) return JNI_TRUE;
		c1 = ArrayComponentClass(env, clInfo1->loader, n1);
		c2 = ArrayComponentClass(env, clInfo2->loader, n2);
		if(!c1 || !c2) return JNI_FALSE;
		return J_IsAssignableFrom(env, c1, c2);
	}

	// Otherwise, check Interfaces
	for(i=0; i<clInfo1->interfaceCount; i++) {
		interf = (struct ClassInfo *)GetHeapAddress(*vm, clInfo1->interfaces[i]);
		if(clInfo2 == interf) return JNI_TRUE;
		// interfaces extend other interfaces
		if(interf && interf->interfaceCount && J_IsAssignableFrom(env, (jclass)clInfo1->interfaces[i], clazz2)) return JNI_TRUE;
	}

	// Finally, recursively check superclass
	if(clInfo1->superClass)
		return J_IsAssignableFrom(env, (jclass)clInfo1->superClass, clazz2);

	return JNI_FALSE;
}

/************************************************************************
 *
 * EEEEE X   X  CCCC EEEEE PPPP  TTTTT III  OOO  N   N
 * E      X X  C     E     P   P   T    I  O   O NN  N
 * EEE     X   C     EEE   PPPP    T    I  O   O N N N
 * E      X X  C     E     P       T    I  O   O N  NN
 * EEEEE X   X  CCCC EEEEE P       T   III  OOO  N   N
 *
 ***********************************************************************/

/**
 * This method sets the environment into a state of a thrown exception
 *
 * @param env (JNIEnv *) the environment
 * @param obj (jthrowable) the object to throw
 * @return 0 on success or <0 on failure (jint)
 */
jint J_Throw(JNIEnv *env, jthrowable obj) {
        JavaVM *vm = (JavaVM *)(*env)->reserved0;
	struct VMThread *thrd = (struct VMThread *)(*env)->reserved1;
        jclass clazz = (*env)->GetObjectClass(env, obj);
        struct ClassInfo *clInfo = (struct ClassInfo *)GetHeapAddress(*vm, (HEAPHANDLE)clazz);
#ifdef JAMIGA_DEBUG
	printf("Setting an exception %x (%s)\n", (int)obj, clInfo->className);
#endif
	thrd->exception = (void *)obj;
	return JNI_OK;
}

/**
 * This method throws an exception of a certain class (type)
 *
 * @param env (JNIEnv *) the environment
 * @param clazz (jclass) the class of the exception
 * @param message (const char *)
 * @return 0=success, <0 = failure (jint)
 */
jint J_ThrowNew(JNIEnv *env, jclass clazz, const char *message) {
	jstring str;
	jmethodID method;
	jobject exception;
	jvalue value;

	if(message) {
		str = (*env)->NewStringUTF(env, message);
		method = (*env)->GetMethodID(env, clazz, "<init>", "(Ljava/lang/String;)V");
		value.l = str;

		if(!str || !method) return JNI_ERR;

		// Create Exception Object
		exception = (*env)->NewObjectA(env, clazz, method, &value);
		if(!exception) return JNI_ERR;
	}
	else {
		method = (*env)->GetMethodID(env, clazz, "<init>", "()V");
		if(!method) return JNI_ERR;

		exception = (*env)->NewObjectA(env, clazz, method, NULL);
		if(!exception) return JNI_ERR;
	}

	// Throw Exception
	return (*env)->Throw(env, exception);
}

/**
 * This method returns any exception that may have been thrown
 * or NULL if no exception is thrown
 *
 * @param env (JNIEnv *) the environment
 * @return the exception (jthrowable)
 */
jthrowable J_ExceptionOccurred(JNIEnv *env) {
	struct VMThread *thrd = (struct VMThread *)(*env)->reserved1;

	// (no thread yet: the first classes are loaded while the VM starts.
	// AmigaOS 4.1 stops a program that reads at address 0.)
	return thrd ? thrd->exception : NULL;
}

/**
 * This method is intended for debugging. It prints an exception
 * description to the standard output.
 *
 * @param env (JNIEnv *) the environment
 */
void J_ExceptionDescribe(JNIEnv *env) {
	struct VMThread *thrd = (struct VMThread *)(*env)->reserved1;

	if(thrd->exception) {
		// COME BACK !!!!
		Forbid();
		printf("An Exception %x was thrown\n", (int)thrd);
		Permit();
	}
}

/**
 * This method clears any exception that may have occurred in the VM.
 *
 * @param env (JNIEnv *) the environment
 */
void J_ExceptionClear(JNIEnv *env) {
	struct VMThread *thrd = (struct VMThread *)(*env)->reserved1;

	if(thrd) thrd->exception = NULL;
}

/**
 * This method throws a "Fatal Error" and forcefully quits
 *
 * @param env (JNIEnv *) the environment
 * @param msg (const char *) any message describing the cause
 */
void J_FatalError(JNIEnv *env, const char *msg) {
	Forbid();
	printf("Fatal Error %s\n", msg);
	Permit();
	exit(1);
}

/************************************************************************
 *
 * RRRR  EEEEE FFFFF EEEEE RRRR  EEEEE N   N  CCCC EEEEE  SSSS
 * R   R E     F     E     R   R E     NN  N C     E     S
 * RRRR  EEE   FFF   EEE   RRRR  EEE   N N N C     EEE    SSS
 * R   R E     F     E     R   R E     N  NN C     E         S
 * R   R EEEEE F     EEEEE R   R EEEEE N   N  CCCC EEEEE SSSS
 *
 ***********************************************************************/

/**
 * This method returns a new global reference. As the memory had been
 * reserved as public, this is actually the SAME pointer!!
 *
 * @param env (JNIEnv *) the environment
 * @param obj (jobject) the other object
 * @return the reference
 */
jobject J_NewGlobalRef(JNIEnv *env, jobject obj) {
	return obj;
}

/**
 * This method disposes a global reference. This will actually do NOTHING!
 *
 * @param env (JNIEnv *) the environment
 * @param globalRef (jobject) the global reference
 */
void J_DeleteGlobalRef(JNIEnv *env, jobject globalRef) {
	// Do nothing
}

/**
 * This method deletes a local reference.
 *
 * @param env (JNIEnv *) the environment
 * @param localRef (jobject) the local reference
 */
void J_DeleteLocalRef(JNIEnv *env, jobject localRef) {
	// Do nothing. Garbage collection will do this for us!
}

/************************************************************************
 *
 *  OOO  BBBB  JJJJJ EEEEE  CCCC TTTTT  SSSS
 * O   O B   B     J E     C       T   S
 * O   O BBBB      J EEE   C       T    SSS
 * O   O B   B J   J E     C       T       S
 *  OOO  BBBB   JJJ  EEEEE  CCCC   T   SSSS
 *
 ***********************************************************************/

/**
 * Allocates space for a new object
 *
 * @param env (JNIEnv *) the environment
 * @param clazz (jclass) the class
 * @return the new object reference
 */
jobject J_AllocObject(JNIEnv *env, jclass clazz) {
	JavaVM *vm = (JavaVM *)(*env)->reserved0;
	struct ClassInfo *clInfo = (struct ClassInfo *)GetHeapAddress(*vm, (HEAPHANDLE)clazz);

	// before the memory is requested: this may run Java code (and the GC)
        if(!(clInfo->status & CLASS_STATUS_INITIALIZED) && !InitializeClass(env, (HEAPHANDLE)clazz)) return NULL;

	return NewHeapObject(*vm, (HEAPHANDLE)clazz, clInfo->instanceVarEnd, MEM_STATUS_OBJECT);
}

/**
 * Creates a new object of a certain class, arguments as elipse
 *
 * @param env (JNIEnv *) the environment
 * @param clazz (jclass) the class object
 * @param methodID (jmethodID) the constructor method
 * @param ... (the parameters for the java method call)
 * @return the new object
 */
jobject J_NewObject(JNIEnv *env, jclass clazz, jmethodID methodID, ...) {
	jobject retVal = (*env)->AllocObject(env, clazz);
	va_list ap;

	if(!retVal) return NULL;
	va_start(ap, methodID);
	(*env)->CallVoidMethodV(env, retVal, methodID, ap);
	va_end(ap);

	return retVal;
}

/**
 * Creates a new object of a certain class, arguments as array of jvalue
 *
 * @param env (JNIEnv *) the environment
 * @param clazz (jclass) the class object
 * @param methodID (jmethodID) the constructor method
 * @param args (jvalue *) an array of arguments
 * @return the new object
 */
jobject J_NewObjectA(JNIEnv *env, jclass clazz, jmethodID methodID, jvalue *args) {
	jobject retVal = (*env)->AllocObject(env, clazz);

	if(!retVal) return NULL;
	(*env)->CallVoidMethodA(env, retVal, methodID, args);

	return retVal;
}

/**
 * Creates a new object of a certain class, arguments as va_list
 *
 * @param env (JNIEnv *) the environment
 * @param clazz (jclass) the class object
 * @param methodID (jmethodID) the constructor method
 * @param args (va_list) the arguments
 * @return the new object
 */
jobject J_NewObjectV(JNIEnv *env, jclass clazz, jmethodID methodID, va_list args) {
	jobject retVal = (*env)->AllocObject(env, clazz);

	if(!retVal) return NULL;
	(*env)->CallVoidMethodV(env, retVal, methodID, args);

	return retVal;
}

/**
 * This method returns the class of an object
 *
 * @param env (JNIEnv *) the environment
 * @param obj (jobject) the object
 * @return the class of the object (jclass)
 */
jclass J_GetObjectClass(JNIEnv *env, jobject obj) {
	JavaVM *vm = (JavaVM *)(*env)->reserved0;
	HEAPHANDLE h = (HEAPHANDLE)obj;
	struct ObjectInfo *objInf;
	jclass retVal;

	if(!h) return NULL;
	objInf = LockHeapMem(*vm, h);
	if(!objInf) return NULL;
	retVal = (jclass)objInf->clazz;

	UnlockHeapMem(*vm, h);

	return retVal;
}

/**
 * This method checks, if a given object is an instance of a certain
 * class.
 *
 * @param env (JNIEnv *) the environment
 * @param obj (jobject) the object
 * @param clazz (jclass) the class
 * @return if obj can be cast to clazz (jboolean)
 */
jboolean J_IsInstanceOf(JNIEnv *env, jobject obj, jclass clazz) {
	JavaVM *vm = (JavaVM *)(*env)->reserved0;
	HEAPHANDLE h = (HEAPHANDLE)obj;
	struct ObjectInfo *objInf;
	jboolean retVal;

	if(!h) return JNI_FALSE;
	objInf = LockHeapMem(*vm, h);
	if(!objInf) return JNI_FALSE;

	retVal = (*env)->IsAssignableFrom(env, objInf->clazz, clazz);

	UnlockHeapMem(*vm, h);
	return retVal;
}

/**
 * This method checks, if two references refer to the same object.
 *
 * @param env (JNIEnv *) the environment
 * @param ref1 (jobject) the first reference
 * @param ref2 (jobject) the second reference
 * @return if both refer to the same object (jboolean)
 */
jboolean J_IsSameObject(JNIEnv *env, jobject ref1, jobject ref2) {
	HEAPHANDLE h1 = (HEAPHANDLE)ref1;
	HEAPHANDLE h2 = (HEAPHANDLE)ref2;

	if(!h1 && !h2) return JNI_TRUE;
	if(!h1 || !h2) return JNI_FALSE;

	return (h1 == h2)?JNI_TRUE:JNI_FALSE;
}

/************************************************************************
 *
 * FFFFF III EEEEE L     DDDD   SSSS
 * F      I  E     L     D   D S
 * FFF    I  EEE   L     D   D  SSS
 * F      I  E     L     D   D     S
 * F     III EEEEE LLLLL DDDD  SSSS
 *
 ***********************************************************************/

/**
 * Returns the field ID for a given instance field
 *
 * @param env (JNIEnv *) the environment
 * @param clazz (jclass) the class
 * @param name (const char *) the field name
 * @param sig (const char *) the field type
 * @return the field ID (jfieldID)
 */
jfieldID J_GetFieldID(JNIEnv *env, jclass clazz, const char *name, const char *sig) {
	/* a failed FindClass gives NULL; do not dereference it */
	if(!clazz || !IsValidHeap(*(JavaVM *)(*env)->reserved0, (HEAPHANDLE)clazz)) return 0;
	JavaVM *vm = (JavaVM *)(*env)->reserved0;
	int i;
	struct ClassInfo *clInfo = (struct ClassInfo *)GetHeapAddress(*vm, (HEAPHANDLE)clazz);

	for(i=0; i<clInfo->instanceVarCount; i++) {
		if(!strcmp(name, clInfo->instanceVars[i].name) && !strcmp(sig, clInfo->instanceVars[i].type)) return clInfo->instanceVars[i].position;
	}

	if(clInfo->superClass) return (*env)->GetFieldID(env, (jclass)clInfo->superClass, (const char *)name, (const char *)sig);
	return 0;
}

/**
 * This method returns the content of an "OBJECT" Field
 *
 * @param env (JNIEnv *) the environment
 * @param obj (jobject) the object
 * @param fieldID (jfieldID) the field
 * @return the object content of the field (jobject)
 */
jobject J_GetObjectField(JNIEnv *env, jobject obj, jfieldID fieldID) {
	JavaVM *vm = (JavaVM *)(*env)->reserved0;
	struct ObjectInfo *objInf = (struct ObjectInfo *)LockHeapMem(*vm, (HEAPHANDLE)obj);
	void **objPtr = (void **)((int)objInf + fieldID);
	jobject retVal = (jobject)(*objPtr);
	UnlockHeapMem(*vm, (HEAPHANDLE)obj);

	return retVal;
}

/**
 * This method returns the content of a "boolean" type field
 *
 * @param env (JNIEnv *) the environment
 * @param obj (jobject) the object
 * @param fieldID (jfieldID) the field
 * @return the boolean content of the field (jboolean)
 */
jboolean J_GetBooleanField(JNIEnv *env, jobject obj, jfieldID fieldID) {
	JavaVM *vm = (JavaVM *)(*env)->reserved0;
	struct ObjectInfo *objInf = (struct ObjectInfo *)LockHeapMem(*vm, (HEAPHANDLE)obj);
	unsigned long *objPtr = (unsigned long *)((int)objInf + fieldID);
	jboolean retVal = JNI_FALSE;
	if(*objPtr) retVal = JNI_TRUE;
	UnlockHeapMem(*vm, (HEAPHANDLE)obj);

	return retVal;
}

/**
 * This method returns the content of a "byte" type field
 *
 * @param env (JNIEnv *) the environment
 * @param obj (jobject) the object
 * @param fieldID (jfieldID) the field
 * @return the byte content of the field (jbyte)
 */
jbyte J_GetByteField(JNIEnv *env, jobject obj, jfieldID fieldID) {
	JavaVM *vm = (JavaVM *)(*env)->reserved0;
	struct ObjectInfo *objInf = (struct ObjectInfo *)LockHeapMem(*vm, (HEAPHANDLE)obj);
	signed long *ptr = (unsigned long *)((int)objInf + fieldID);
	jbyte retVal = (signed char)(*ptr);
	UnlockHeapMem(*vm, (HEAPHANDLE)obj);

	return retVal;
}

/**
 * This method returns the content of a "char" type field
 *
 * @param env (JNIEnv *) the environment
 * @param obj (jobject) the object
 * @param fieldID (jfieldID) the field
 * @return the char content of the field (jchar)
 */
jchar J_GetCharField(JNIEnv *env, jobject obj, jfieldID fieldID) {
	JavaVM *vm = (JavaVM *)(*env)->reserved0;
	struct ObjectInfo *objInf = (struct ObjectInfo *)LockHeapMem(*vm, (HEAPHANDLE)obj);
	signed long *ptr = (unsigned long *)((int)objInf + fieldID);
	jchar retVal = (unsigned short)(*ptr);
	UnlockHeapMem(*vm, (HEAPHANDLE)obj);

	return retVal;
}

/**
 * This method returns the content of a "short" type field
 *
 * @param env (JNIEnv *) the environment
 * @param obj (jobject) the object
 * @param fieldID (jfieldID) the field
 * @return the short content of the field (jshort)
 */
jshort J_GetShortField(JNIEnv *env, jobject obj, jfieldID fieldID) {
	JavaVM *vm = (JavaVM *)(*env)->reserved0;
	struct ObjectInfo *objInf = (struct ObjectInfo *)LockHeapMem(*vm, (HEAPHANDLE)obj);
	signed long *ptr = (unsigned long *)((int)objInf + fieldID);
	jshort retVal = (signed short)(*ptr);
	UnlockHeapMem(*vm, (HEAPHANDLE)obj);

	return retVal;
}

/**
 * This method returns the content of an "int" type field
 *
 * @param env (JNIEnv *) the environment
 * @param obj (jobject) the object
 * @param fieldID (jfieldID) the field
 * @return tbe int content of the field (jint)
 */
jint J_GetIntField(JNIEnv *env, jobject obj, jfieldID fieldID) {
	JavaVM *vm = (JavaVM *)(*env)->reserved0;
	struct ObjectInfo *objInf = (struct ObjectInfo *)LockHeapMem(*vm, (HEAPHANDLE)obj);
	signed long *ptr = (unsigned long *)((int)objInf + fieldID);
	jint retVal = (signed long)(*ptr);
	UnlockHeapMem(*vm, (HEAPHANDLE)obj);

	return retVal;
}

/**
 * This method returns the content of a "long" type field
 *
 * @param env (JNIEnv *) the environment
 * @param obj (jobject) the object
 * @param fieldID (jfieldID) the field
 * @return the long content of the field (jlong)
 */
jlong J_GetLongField(JNIEnv *env, jobject obj, jfieldID fieldID) {
	JavaVM *vm = (JavaVM *)(*env)->reserved0;
	struct ObjectInfo *objInf = (struct ObjectInfo *)LockHeapMem(*vm, (HEAPHANDLE)obj);
	signed long long *ptr = (signed long long *)((int)objInf + fieldID);
	jlong retVal = *ptr;
	UnlockHeapMem(*vm, (HEAPHANDLE)obj);

	return retVal;
}

/**
 * This method returns the content of a "float" type field
 *
 * @param env (JNIEnv *) the environment
 * @param obj (jobject) the object
 * @param fieldID (jfieldID) the field
 * @return the float content of the field (jfLoat)
 */
jfloat J_GetFloatField(JNIEnv *env, jobject obj, jfieldID fieldID) {
	JavaVM *vm = (JavaVM *)(*env)->reserved0;
	struct ObjectInfo *objInf = (struct ObjectInfo *)LockHeapMem(*vm, (HEAPHANDLE)obj);
	float	*ptr = (float *)((int)objInf + fieldID);
	jfloat retVal = *ptr;
	UnlockHeapMem(*vm, (HEAPHANDLE)obj);

	return retVal;
}

/**
 * This method returns the content of a "double" type field
 *
 * @param env (JNIEnv *) the environment
 * @param obj (jobject) the object
 * @param fieldID (jfieldID) the field
 * @return the double content of the field (jdouble)
 */
jdouble J_GetDoubleField(JNIEnv *env, jobject obj, jfieldID fieldID) {
	JavaVM *vm = (JavaVM *)(*env)->reserved0;
	struct ObjectInfo *objInf = (struct ObjectInfo *)LockHeapMem(*vm, (HEAPHANDLE)obj);
	double *ptr = (double *)((int)objInf + fieldID);
	jdouble retVal = *ptr;
	UnlockHeapMem(*vm, (HEAPHANDLE)obj);

	return retVal;
}

/**
 * This method sets the value of an object field
 *
 * @param env (JNIEnv *) the environment
 * @param obj (jobject) the object
 * @param fieldID (jfieldID) the field
 * @param value (jobject) the new value
 */
void J_SetObjectField(JNIEnv *env, jobject obj, jfieldID fieldID, jobject value) {
	JavaVM *vm = (JavaVM *)(*env)->reserved0;
	struct ObjectInfo *objInf = (struct ObjectInfo *)LockHeapMem(*vm, (HEAPHANDLE)obj);
	void **objPtr = (void **)((int)objInf + fieldID);
	*objPtr = value;
	UnlockHeapMem(*vm, (HEAPHANDLE)obj);
}

/**
 * This method sets the value of a boolean field
 *
 * @param env (JNIEnv *) the environment
 * @param obj (jobject) the object
 * @param fieldID (jfieldID) the field
 * @param value (jboolean) the new value
 */
void J_SetBooleanField(JNIEnv *env, jobject obj, jfieldID fieldID, jboolean value) {
	JavaVM *vm = (JavaVM *)(*env)->reserved0;
	struct ObjectInfo *objInf = (struct ObjectInfo *)LockHeapMem(*vm, (HEAPHANDLE)obj);
	signed long *ptr = (signed long *)((int)objInf + fieldID);
	*ptr = value;
	UnlockHeapMem(*vm, (HEAPHANDLE)obj);
}

/**
 * This method sets the value of a byte field
 *
 * @param env (JNIEnv *) the environment
 * @param obj (jobject) the object
 * @param fieldID (jfieldID) the field
 * @param value (jbyte) the new value
 */
void J_SetByteField(JNIEnv *env, jobject obj, jfieldID fieldID, jbyte value) {
	JavaVM *vm = (JavaVM *)(*env)->reserved0;
	struct ObjectInfo *objInf = (struct ObjectInfo *)LockHeapMem(*vm, (HEAPHANDLE)obj);
	signed long *ptr = (signed long *)((int)objInf + fieldID);
	*ptr = value;
	UnlockHeapMem(*vm, (HEAPHANDLE)obj);
}

/**
 * This method sets the value of a char field
 *
 * @param env (JNIEnv *) the environment
 * @param obj (jobject) the object
 * @param fieldID (jfieldID) the field
 * @param value (jchar) the new value
 */
void J_SetCharField(JNIEnv *env, jobject obj, jfieldID fieldID, jchar value) {
	JavaVM *vm = (JavaVM *)(*env)->reserved0;
	struct ObjectInfo *objInf = (struct ObjectInfo *)LockHeapMem(*vm, (HEAPHANDLE)obj);
	signed long *ptr = (signed long *)((int)objInf + fieldID);
	*ptr = (unsigned long)value;
	UnlockHeapMem(*vm, (HEAPHANDLE)obj);
}

/**
 * This method sets the value of a short field
 *
 * @param env (JNIEnv *) the environment
 * @param obj (jobject) the object
 * @param fieldID (jfieldID) the field
 * @param value (jshort) the new value
 */
void J_SetShortField(JNIEnv *env, jobject obj, jfieldID fieldID, jshort value) {
	JavaVM *vm = (JavaVM *)(*env)->reserved0;
	struct ObjectInfo *objInf = (struct ObjectInfo *)LockHeapMem(*vm, (HEAPHANDLE)obj);
	signed long *ptr = (signed long *)((int)objInf + fieldID);
	*ptr = value;
	UnlockHeapMem(*vm, (HEAPHANDLE)obj);
}

/**
 * This method sets the value of an integer field
 *
 * @param env (JNIEnv *) the environment
 * @param obj (jobject) the object
 * @param fieldID (jfieldID) the field
 * @param value (jint) the new value
 */
void J_SetIntField(JNIEnv *env, jobject obj, jfieldID fieldID, jint value) {
	JavaVM *vm = (JavaVM *)(*env)->reserved0;
	struct ObjectInfo *objInf = (struct ObjectInfo *)LockHeapMem(*vm, (HEAPHANDLE)obj);
	signed long *ptr = (signed long *)((int)objInf + fieldID);
	*ptr = value;
	UnlockHeapMem(*vm, (HEAPHANDLE)obj);
}

/**
 * This method sets the value of a long field
 *
 * @param env (JNIEnv *) the environment
 * @param obj (jobject) the object
 * @param fieldID (jfieldID) the field
 * @param value (jlong) the new value
 */
void J_SetLongField(JNIEnv *env, jobject obj, jfieldID fieldID, jlong value) {
	JavaVM *vm = (JavaVM *)(*env)->reserved0;
	struct ObjectInfo *objInf = (struct ObjectInfo *)LockHeapMem(*vm, (HEAPHANDLE)obj);
	signed long long *ptr = (signed long long *)((int)objInf + fieldID);
	*ptr = value;
	UnlockHeapMem(*vm, (HEAPHANDLE)obj);
}

/**
 * This method sets the value of a float field
 *
 * @param env (JNIEnv *) the environment
 * @param obj (jobject) the object
 * @param fieldID (jfieldID) the field
 * @param value (jboolean) the new value
 */
void J_SetFloatField(JNIEnv *env, jobject obj, jfieldID fieldID, jfloat value) {
	JavaVM *vm = (JavaVM *)(*env)->reserved0;
	struct ObjectInfo *objInf = (struct ObjectInfo *)LockHeapMem(*vm, (HEAPHANDLE)obj);
	float	*ptr = (float *)((int)objInf + fieldID);
	*ptr = value;
	UnlockHeapMem(*vm, (HEAPHANDLE)obj);
}

/**
 * This method sets the value of a double field
 *
 * @param env (JNIEnv *) the environment
 * @param obj (jobject) the object
 * @param fieldID (jfieldID) the field
 * @param value (jboolean) the new value
 */
void J_SetDoubleField(JNIEnv *env, jobject obj, jfieldID fieldID, jdouble value) {
	JavaVM *vm = (JavaVM *)(*env)->reserved0;
	struct ObjectInfo *objInf = (struct ObjectInfo *)LockHeapMem(*vm, (HEAPHANDLE)obj);
	double *ptr = (double *)((int)objInf + fieldID);
	*ptr = value;
	UnlockHeapMem(*vm, (HEAPHANDLE)obj);
}

/************************************************************************
 *
 * M   M EEEEE TTTTT H   H  OOO  DDDD   SSSS
 * MM MM E       T   H   H O   O D   D S
 * M M M EEE     T   HHHHH O   O D   D  SSS
 * M   M E       T   H   H O   O D   D     S
 * M   M EEEEE   T   H   H  OOO  DDDD  SSSS
 *
 ***********************************************************************/

/* The method of a class itself with this entity ID, static or not */
static struct MethodInfo *OwnMethod(struct ClassInfo *clInfo, int id, int isStatic) {
	struct MethodInfo *m = clInfo->methods;
	int low = 0, high = clInfo->methodCount, middle;

	if(id < 0) return NULL;
	while(low < high) {	// (they are sorted, see NumberClass)
		middle = (low + high) >> 1;
		if(m[middle].entityID < id) low = middle + 1;
		else high = middle;
	}
	if(low == clInfo->methodCount || m[low].entityID != id) return NULL;
	return ((m[low].flags & METHOD_FLAG_STATIC) != 0) == isStatic ? &m[low] : NULL;
}

/* The method of an interface with this entity ID that classes inherit */
static struct MethodInfo *InheritedMethod(struct ClassInfo *inter, int id) {
	struct MethodInfo *m = OwnMethod(inter, id, 0);
	return m && !(m->flags & METHOD_FLAG_PRIVATE) ? m : NULL;
}

/* Is "above" the interface itself or one that it extends? */
static int ExtendsInterface(JavaVM *vm, struct ClassInfo *inter, struct ClassInfo *above) {
	int i;

	if(inter == above) return 1;
	for(i = 0; i < inter->interfaceCount; i++)
		if(inter->interfaces[i] && ExtendsInterface(vm, (struct ClassInfo *)GetHeapAddress(*vm, inter->interfaces[i]), above)) return 1;
	return 0;
}

/* Does another interface of the class (first) have the method, too, and
   extend this one? Then that one counts. */
static int IsOverridden(JavaVM *vm, struct ClassInfo *first, int id, struct ClassInfo *by) {
	struct ClassInfo *clInfo, *inter;
	int i;

	for(clInfo = first; clInfo; clInfo = clInfo->superClass ? (struct ClassInfo *)GetHeapAddress(*vm, clInfo->superClass) : NULL) {
		for(i = 0; i < clInfo->interfaceCount; i++) {
			if(!clInfo->interfaces[i]) continue;
			inter = (struct ClassInfo *)GetHeapAddress(*vm, clInfo->interfaces[i]);
			if(inter != by && InheritedMethod(inter, id) && ExtendsInterface(vm, inter, by)) return 1;
			if(IsOverridden(vm, inter, id, by)) return 1;
		}
	}
	return 0;
}

static void CollectDefaults(JavaVM *vm, struct ClassInfo *first, struct ClassInfo *clInfo, int id, struct MethodInfo **found, int *conflict) {
	struct ClassInfo *inter;
	struct MethodInfo *m;
	int i;

	for(; clInfo; clInfo = clInfo->superClass ? (struct ClassInfo *)GetHeapAddress(*vm, clInfo->superClass) : NULL) {
		for(i = 0; i < clInfo->interfaceCount; i++) {
			if(!clInfo->interfaces[i]) continue;
			inter = (struct ClassInfo *)GetHeapAddress(*vm, clInfo->interfaces[i]);
			if(!(inter->status & CLASS_STATUS_DEFAULTS)) continue;
			m = InheritedMethod(inter, id);
			if(m && m != *found && !(m->flags & METHOD_FLAG_ABSTRACT) && !IsOverridden(vm, first, id, inter)) {
				if(*found) *conflict = 1;
				*found = m;
			}
			CollectDefaults(vm, first, inter, id, found, conflict);
		}
	}
}

/**
 * Looks for the method that a class inherits from its interfaces when neither
 * it nor a superclass has one (JVMS 5.4.6): the default method of the
 * interface that no other one with this method extends.
 *
 * @param vm (JavaVM *) the VM
 * @param clInfo (struct ClassInfo *) the class, or an interface
 * @param id (int) the entity ID of the name and type
 * @param conflict (int *) becomes 1 if there are two of them, may be NULL
 * @return the method, or NULL
 */
struct MethodInfo *FindDefaultMethod(JavaVM *vm, struct ClassInfo *clInfo, int id, int *conflict) {
	struct MethodInfo *found = NULL;
	int two = 0;

	if(clInfo->status & CLASS_STATUS_DEFAULTS) CollectDefaults(vm, clInfo, clInfo, id, &found, &two);
	if(conflict) *conflict = two;
	return two ? NULL : found;
}

/**
 * Looks for an instance method in a class, its superclasses and interfaces
 *
 * @param vm (JavaVM *) the VM
 * @param clazz (jclass) the class (numbered)
 * @param id (int) the entity ID of its name and type
 * @return the method, or NULL
 */
struct MethodInfo *FindInstanceMethod(JavaVM *vm, jclass clazz, int id) {
	struct ClassInfo *first = (struct ClassInfo *)GetHeapAddress(*vm, (HEAPHANDLE)clazz), *clInfo;
	struct MethodInfo *m;
	int i;

	for(clInfo = first; clInfo; clInfo = clInfo->superClass ? (struct ClassInfo *)GetHeapAddress(*vm, (HEAPHANDLE)clInfo->superClass) : NULL) {
		m = OwnMethod(clInfo, id, 0);
		if(m) return m;
	}

	// Not in the classes: an interface method that an abstract class
	// leaves to its subclasses (invokevirtual Base.area() with Base
	// implements Shape). Search the interfaces, and theirs.
	for(clInfo = first; clInfo; clInfo = clInfo->superClass ? (struct ClassInfo *)GetHeapAddress(*vm, (HEAPHANDLE)clInfo->superClass) : NULL) {
		for(i = 0; i < clInfo->interfaceCount; i++) {
			if(!clInfo->interfaces || !clInfo->interfaces[i]) continue;
			m = FindInstanceMethod(vm, (jclass)clInfo->interfaces[i], id);
			if(m) return m;
		}
	}
	return NULL;
}

/** The static initializer of a class (numbered), or NULL */
struct MethodInfo *FindClassInitializer(JavaVM *vm, struct ClassInfo *clInfo) {
	static int id = -1;

	if(id < 0) id = NumberEntity(vm, "<clinit>", "()V");
	return OwnMethod(clInfo, id, 1);
}

/**
 * This method returns a reference to an instance method
 *
 * @param env (JNIEnv *) the environment
 * @param clazz (jclass) the class
 * @param name (const char *) the name of the method
 * @param sig (const char *) the signature (type) of the method
 * @return the method reference (jmethodID)
 */
jmethodID J_GetMethodID(JNIEnv *env, jclass clazz, const char *name, const char *sig) {
	JavaVM *vm = (JavaVM *)(*env)->reserved0;

	/* a failed FindClass gives NULL; do not dereference it */
	if(!clazz || !IsValidHeap(*vm, (HEAPHANDLE)clazz)) return 0;
	return (jmethodID)FindInstanceMethod(vm, clazz, FindEntityID(vm, name, sig));
}

/**
 * This method calls a method that returns void. The parameters are
 * passed in the ellipse
 *
 * @param env (JNIEnv *) the environment
 * @param obj (jobject) the object in question
 * @param methodID (jmethodID) the method that should be called
 * @param ... the parameters for the method
 */
void J_CallVoidMethod(JNIEnv *env, jobject obj, jmethodID methodID, ...) {
	va_list ap;
//    if (debug) Printf("In CallVoidMethod\n");
	va_start(ap, methodID);
	J_CallVoidMethodV(env, obj, methodID, ap);
	va_end(ap);
}

/**
 * This method pushes parameters into the local variables ready to
 * run a method.
 *
 * @param env (JNIEnv *) the environment
 * @param method (struct MethodInfo *) the method
 * @param frame (struct MethodFrame *) the frame
 * @param args (jvalue *) the argument array
 * @param startat (int) to skip the first one for virtual methods
 */
void PushParametersA(JNIEnv *env, struct MethodInfo *method, struct MethodFrame *frame, jvalue *args, int startat) {
	char *type = method->type;
	int pos = 0;

	while(*type && (*type != ')')) {
		switch(*type) {
			case 'Z':
				frame->locals[startat++] = args[pos++].z;
				break;
			case 'B':
				frame->locals[startat++] = args[pos++].b;
				break;
			case 'C':
				frame->locals[startat++] = args[pos++].c;
				break;
			case 'S':
				frame->locals[startat++] = args[pos++].s;
				break;
			case 'I':
			case 'F':
				frame->locals[startat++] = args[pos++].i;
				break;
			case 'J':
			case 'D':
				frame->locals[startat++] = (unsigned long)(args[pos].j >> 32L);
				frame->locals[startat++] = (unsigned long)(args[pos++].j);
				break;
			case 'L':
				frame->locals[startat++] = (unsigned long)args[pos++].l;
				while(*type && (*type != ';')) type++;
				break;
			case '[':
				frame->locals[startat++] = (unsigned long)args[pos++].l;
				while(*type == '[') type++;
				if(*type == 'L') while(*type && (*type != ';')) type ++;
				break;
		}
		type++;
	}
}

/**
 * This method calls a method that returns void. The parameters are
 * passed as an array of jvalues.
 *
 * @param env (JNIEnv *) the environment
 * @param obj (jobject) the object in question
 * @param methodID (jmethodID) the method that should be called
 * @param args (jvalue *) the arguments for the method
 */
void J_CallVoidMethodA(JNIEnv *env, jobject obj, jmethodID methodID, jvalue *args) {
	struct MethodInfo *method = FindVirtualMethod(env, (struct MethodInfo *)methodID, obj);
	struct MethodFrame *frame;

	if(!method) {
JA_DEBUGTRACE("jnienv.exception.1\n");
		RaiseException(env, "java/lang/NoSuchMethodException", NULL);
		return;
	}
	frame = CreateNewFrame(env, method);
	if(!frame) {
JA_DEBUGTRACE("jnienv.exception.2\n");
		RaiseException(env, "java/lang/OutOfMemoryError", NULL);
		return;
	}

	// Push all arguments on frame stack
	PushParametersA(env, method, frame, args, 1);
	frame->locals[0] = (int)obj;

	// Run Method
	RunMethod(env, method, frame);
	RemoveFrame(env, frame);
}

/**
 * This method pushes parameters into the locals of a method frame.
 *
 * @param env (JNIEnv *) the environment
 * @param method (struct MethodInfo *) the method
 * @param frame (struct MethodFrame *) the frame
 * @param args (va_list) the arguments
 * @param startat (int) to skip the first object for "this"
 */
void PushParametersV(JNIEnv *env, struct MethodInfo *method, struct MethodFrame *frame, va_list args, int startat) {
	char *type = method->type;
	jvalue value;

	while(*type && (*type != ')')) {
		switch(*type) {
			case 'Z':
				value.z = va_arg(args, int);
				frame->locals[startat++] = value.z;
				break;
			case 'B':
				value.b = va_arg(args, int);
				frame->locals[startat++] = value.b;
				break;
			case 'C':
				value.c = va_arg(args, int);
				frame->locals[startat++] = value.c;
				break;
			case 'S':
				value.s = va_arg(args, int);
				frame->locals[startat++] = value.s;
				break;
			case 'I':
				value.i = va_arg(args, jint);
				frame->locals[startat++] = value.i;
				break;
			case 'F':
				value.f = (float)va_arg(args, jdouble);
				frame->locals[startat++] = value.i;
				break;
			case 'J':
				value.j = va_arg(args, jlong);
				frame->locals[startat++] = (unsigned long)(value.j >> 32L);
				frame->locals[startat++] = (unsigned long)(value.j);
				break;
			case 'D':
				value.d = va_arg(args, jdouble);
				frame->locals[startat++] = (unsigned long)(value.j >> 32L);
				frame->locals[startat++] = (unsigned long)(value.j);
				break;
			case 'L':
				value.l = va_arg(args, jobject);
				frame->locals[startat++] = (unsigned long)value.l;
				while(*type && (*type != ';')) type++;
				break;
			case '[':
				value.l = va_arg(args, jobject);
				frame->locals[startat++] = (unsigned long)value.l;
				while(*type == '[') type++;
				if(*type == 'L') while(*type && (*type != ';')) type ++;
				break;
		}
		type++;
	}
}

/**
 * This method calls a method that returns void. The parameters are
 * passed as a va_list
 *
 * @param env (JNIEnv *) the environment
 * @param obj (jobject) the object in question
 * @param methodID (jmethodID) the method that should be called
 * @param args (va_list) the arguments for the method
 */
void J_CallVoidMethodV(JNIEnv *env, jobject obj, jmethodID methodID, va_list args) {
	struct MethodInfo *method = FindVirtualMethod(env, (struct MethodInfo *)methodID, obj);
	struct MethodFrame *frame;

	if(!method) {
#ifdef JAMIGA_DEBUG
Printf("jnienv.exception.3 method pointer: %lx, object: %lx, methodID: %lx (%s%s)\n", (int)method, (int)obj, (int)methodID, ((struct MethodInfo *)methodID)->name, ((struct MethodInfo *)methodID)->type);
#endif
		RaiseException(env, "java/lang/NoSuchMethodException", NULL);
		return;
	}
//        if (debug) Printf("Creating new frame\n");
	frame = CreateNewFrame(env, method);
	if(!frame) {
JA_DEBUGTRACE("jnienv.exception.4\n");
		RaiseException(env, "java/lang/OutOfMemoryError", NULL);
		return;
	}

	// Push all arguments on frame stack
	frame->locals[0] = (int)obj;
//        if (debug) Printf("Pushing Parameters\n");
	PushParametersV(env, method, frame, args, 1);

	// Run Method
//        if (debug) Printf("Running Method\n");
	RunMethod(env, method, frame);
	RemoveFrame(env, frame);
}

/**
 * This method calls a method that returns an object value
 *
 * @param env (JNIEnv *) the environment
 * @param obj (jobject) the object in question
 * @param methodID (jmethodID) the method that should be called
 * @param ... the parameters for the method
 * @return an object reference (jobject)
 */
jobject J_CallObjectMethod(JNIEnv *env, jobject obj, jmethodID methodID, ...) {
	va_list ap;
	jobject retVal;

	va_start(ap, methodID);
	retVal = J_CallObjectMethodV(env, obj, methodID, ap);
	va_end(ap);

	return retVal;
}

/**
 * This method calls a method that returns an object. The parameters are
 * passed as an array of jvalues.
 *
 * @param env (JNIEnv *) the environment
 * @param obj (jobject) the object in question
 * @param methodID (jmethodID) the method that should be called
 * @param args (jvalue *) the arguments for the method
 * @return on object reference (jobject)
 */
jobject J_CallObjectMethodA(JNIEnv *env, jobject obj, jmethodID methodID, jvalue *args) {
	struct MethodInfo *method = FindVirtualMethod(env, (struct MethodInfo *)methodID, obj);
	struct MethodFrame *frame;
	jobject retVal = NULL;

	if(!method) {
JA_DEBUGTRACE("jnienv.exception.5\n");
		RaiseException(env, "java/lang/NoSuchMethodException", NULL);
		return retVal;
	}
	frame = CreateNewFrame(env, method);
	if(!frame) {
JA_DEBUGTRACE("jnienv.exception.6\n");
		RaiseException(env, "java/lang/OutOfMemoryError", NULL);
		return retVal;
	}

	// Push all arguments on frame stack
	PushParametersA(env, method, frame, args, 1);
	frame->locals[0] = (int)obj;

	// Run Method
	RunMethod(env, method, frame);
	retVal = (jobject)frame->stack[--frame->stackPointer];
	RemoveFrame(env, frame);

	return retVal;
}

/**
 * This method calls a method that returns an object. The parameters are
 * passed as a va_list
 *
 * @param env (JNIEnv *) the environment
 * @param obj (jobject) the object in question
 * @param methodID (jmethodID) the method that should be called
 * @param args (va_list) the arguments for the method
 * @return an object reference (jobject)
 */
jobject J_CallObjectMethodV(JNIEnv *env, jobject obj, jmethodID methodID, va_list args) {
	struct MethodInfo *method = FindVirtualMethod(env, (struct MethodInfo *)methodID, obj);
	struct MethodFrame *frame;
	jobject retVal = NULL;

	if(!method) {
JA_DEBUGTRACE("jnienv.exception.7\n");
		RaiseException(env, "java/lang/NoSuchMethodException", NULL);
		return retVal;
	}
	frame = CreateNewFrame(env, method);
	if(!frame) {
JA_DEBUGTRACE("jnienv.exception.8\n");
		RaiseException(env, "java/lang/OutOfMemoryError", NULL);
		return retVal;
	}

	// Push all arguments on frame stack
	frame->locals[0] = (int)obj;
	PushParametersV(env, method, frame, args, 1);

	// Run Method
	RunMethod(env, method, frame);
	retVal = (jobject)frame->stack[--frame->stackPointer];
	RemoveFrame(env, frame);

	return retVal;
}

/**
 * This method calls a method that returns a boolean value
 *
 * @param env (JNIEnv *) the environment
 * @param obj (jobject) the object in question
 * @param methodID (jmethodID) the method that should be called
 * @param ... the parameters for the method
 * @return a boolean (jboolean)
 */
jboolean J_CallBooleanMethod(JNIEnv *env, jobject obj, jmethodID methodID, ...) {
	va_list ap;
	jboolean retVal;

	va_start(ap, methodID);
	retVal = J_CallBooleanMethodV(env, obj, methodID, ap);
	va_end(ap);

	return retVal;
}

/**
 * This method calls a method that returns a boolean. The parameters are
 * passed as an array of jvalues.
 *
 * @param env (JNIEnv *) the environment
 * @param obj (jobject) the object in question
 * @param methodID (jmethodID) the method that should be called
 * @param args (jvalue *) the arguments for the method
 * @return a boolean (jboolean)
 */
jboolean J_CallBooleanMethodA(JNIEnv *env, jobject obj, jmethodID methodID, jvalue *args) {
	struct MethodInfo *method = FindVirtualMethod(env, (struct MethodInfo *)methodID, obj);
	struct MethodFrame *frame;
	jboolean retVal = JNI_FALSE;

	if(!method) {
JA_DEBUGTRACE("jnienv.exception.9\n");
		RaiseException(env, "java/lang/NoSuchMethodException", NULL);
		return retVal;
	}
	frame = CreateNewFrame(env, method);
	if(!frame) {
JA_DEBUGTRACE("jnienv.exception.10\n");
		RaiseException(env, "java/lang/OutOfMemoryError", NULL);
		return retVal;
	}

	// Push all arguments on frame stack
	PushParametersA(env, method, frame, args, 1);
	frame->locals[0] = (int)obj;

	// Run Method
	RunMethod(env, method, frame);
	retVal = frame->stack[--frame->stackPointer];
	RemoveFrame(env, frame);

	return retVal;
}

/**
 * This method calls a method that returns a boolean. The parameters are
 * passed as a va_list
 *
 * @param env (JNIEnv *) the environment
 * @param obj (jobject) the object in question
 * @param methodID (jmethodID) the method that should be called
 * @param args (va_list) the arguments for the method
 * @return a boolean (jboolean)
 */
jboolean J_CallBooleanMethodV(JNIEnv *env, jobject obj, jmethodID methodID, va_list args) {
	struct MethodInfo *method = FindVirtualMethod(env, (struct MethodInfo *)methodID, obj);
	struct MethodFrame *frame;
	jboolean retVal = JNI_FALSE;

	if(!method) {
JA_DEBUGTRACE("jnienv.exception.11\n");
		RaiseException(env, "java/lang/NoSuchMethodException", NULL);
		return retVal;
	}
	frame = CreateNewFrame(env, method);
	if(!frame) {
JA_DEBUGTRACE("jnienv.exception.12\n");
		RaiseException(env, "java/lang/OutOfMemoryError", NULL);
		return retVal;
	}

	// Push all arguments on frame stack
	frame->locals[0] = (int)obj;
	PushParametersV(env, method, frame, args, 1);

	// Run Method
	RunMethod(env, method, frame);
	retVal = frame->stack[--frame->stackPointer];
	RemoveFrame(env, frame);

	return retVal;
}

/**
 * This method calls a method that returns a byte value
 *
 * @param env (JNIEnv *) the environment
 * @param obj (jobject) the object in question
 * @param methodID (jmethodID) the method that should be called
 * @param ... the parameters for the method
 * @return a byte (jbyte)
 */
jbyte J_CallByteMethod(JNIEnv *env, jobject obj, jmethodID methodID, ...) {
	va_list ap;
	jbyte retVal;

	va_start(ap, methodID);
	retVal = J_CallByteMethodV(env, obj, methodID, ap);
	va_end(ap);

	return retVal;
}

/**
 * This method calls a method that returns a byte. The parameters are
 * passed as an array of jvalues.
 *
 * @param env (JNIEnv *) the environment
 * @param obj (jobject) the object in question
 * @param methodID (jmethodID) the method that should be called
 * @param args (jvalue *) the arguments for the method
 * @return a byte (jbyte)
 */
jbyte J_CallByteMethodA(JNIEnv *env, jobject obj, jmethodID methodID, jvalue *args) {
	struct MethodInfo *method = FindVirtualMethod(env, (struct MethodInfo *)methodID, obj);
	struct MethodFrame *frame;
	jbyte retVal = 0;

	if(!method) {
JA_DEBUGTRACE("jnienv.exception.13\n");
		RaiseException(env, "java/lang/NoSuchMethodException", NULL);
		return retVal;
	}
	frame = CreateNewFrame(env, method);
	if(!frame) {
JA_DEBUGTRACE("jnienv.exception.14\n");
		RaiseException(env, "java/lang/OutOfMemoryError", NULL);
		return retVal;
	}

	// Push all arguments on frame stack
	PushParametersA(env, method, frame, args, 1);
	frame->locals[0] = (int)obj;

	// Run Method
	RunMethod(env, method, frame);
	retVal = frame->stack[--frame->stackPointer];
	RemoveFrame(env, frame);

	return retVal;
}

/**
 * This method calls a method that returns a byte. The parameters are
 * passed as a va_list
 *
 * @param env (JNIEnv *) the environment
 * @param obj (jobject) the object in question
 * @param methodID (jmethodID) the method that should be called
 * @param args (va_list) the arguments for the method
 * @return a byte (jbyte)
 */
jbyte J_CallByteMethodV(JNIEnv *env, jobject obj, jmethodID methodID, va_list args) {
	struct MethodInfo *method = FindVirtualMethod(env, (struct MethodInfo *)methodID, obj);
	struct MethodFrame *frame;
	jbyte retVal = 0;

	if(!method) {
JA_DEBUGTRACE("jnienv.exception.15\n");
		RaiseException(env, "java/lang/NoSuchMethodException", NULL);
		return retVal;
	}
	frame = CreateNewFrame(env, method);
	if(!frame) {
JA_DEBUGTRACE("jnienv.exception.16\n");
		RaiseException(env, "java/lang/OutOfMemoryError", NULL);
		return retVal;
	}

	// Push all arguments on frame stack
	frame->locals[0] = (int)obj;
	PushParametersV(env, method, frame, args, 1);

	// Run Method
	RunMethod(env, method, frame);
	retVal = frame->stack[--frame->stackPointer];
	RemoveFrame(env, frame);

	return retVal;
}

/**
 * This method calls a method that returns a char value
 *
 * @param env (JNIEnv *) the environment
 * @param obj (jobject) the object in question
 * @param methodID (jmethodID) the method that should be called
 * @param ... the parameters for the method
 * @return a char (jchar)
 */
jchar J_CallCharMethod(JNIEnv *env, jobject obj, jmethodID methodID, ...) {
	va_list ap;
	jchar retVal;

	va_start(ap, methodID);
	retVal = J_CallCharMethodV(env, obj, methodID, ap);
	va_end(ap);

	return retVal;
}

/**
 * This method calls a method that returns a char. The parameters are
 * passed as an array of jvalues.
 *
 * @param env (JNIEnv *) the environment
 * @param obj (jobject) the object in question
 * @param methodID (jmethodID) the method that should be called
 * @param args (jvalue *) the arguments for the method
 * @return a char (jchar)
 */
jchar J_CallCharMethodA(JNIEnv *env, jobject obj, jmethodID methodID, jvalue *args) {
	struct MethodInfo *method = FindVirtualMethod(env, (struct MethodInfo *)methodID, obj);
	struct MethodFrame *frame;
	jchar retVal = 0;

	if(!method) {
JA_DEBUGTRACE("jnienv.exception.17\n");
		RaiseException(env, "java/lang/NoSuchMethodException", NULL);
		return retVal;
	}
	frame = CreateNewFrame(env, method);
	if(!frame) {
JA_DEBUGTRACE("jnienv.exception.18\n");
		RaiseException(env, "java/lang/OutOfMemoryError", NULL);
		return retVal;
	}

	// Push all arguments on frame stack
	PushParametersA(env, method, frame, args, 1);
	frame->locals[0] = (int)obj;

	// Run Method
	RunMethod(env, method, frame);
	retVal = frame->stack[--frame->stackPointer];
	RemoveFrame(env, frame);

	return retVal;
}

/**
 * This method calls a method that returns a char. The parameters are
 * passed as a va_list
 *
 * @param env (JNIEnv *) the environment
 * @param obj (jobject) the object in question
 * @param methodID (jmethodID) the method that should be called
 * @param args (va_list) the arguments for the method
 * @return a char (jchar)
 */
jchar J_CallCharMethodV(JNIEnv *env, jobject obj, jmethodID methodID, va_list args) {
	struct MethodInfo *method = FindVirtualMethod(env, (struct MethodInfo *)methodID, obj);
	struct MethodFrame *frame;
	jchar retVal = 0;

	if(!method) {
JA_DEBUGTRACE("jnienv.exception.19\n");
		RaiseException(env, "java/lang/NoSuchMethodException", NULL);
		return retVal;
	}
	frame = CreateNewFrame(env, method);
	if(!frame) {
JA_DEBUGTRACE("jnienv.exception.20\n");
		RaiseException(env, "java/lang/OutOfMemoryError", NULL);
		return retVal;
	}

	// Push all arguments on frame stack
	frame->locals[0] = (int)obj;
	PushParametersV(env, method, frame, args, 1);

	// Run Method
	RunMethod(env, method, frame);
	retVal = frame->stack[--frame->stackPointer];
	RemoveFrame(env, frame);

	return retVal;
}

/**
 * This method calls a method that returns a short value
 *
 * @param env (JNIEnv *) the environment
 * @param obj (jobject) the object in question
 * @param methodID (jmethodID) the method that should be called
 * @param ... the parameters for the method
 * @return a short (jshort)
 */
jshort J_CallShortMethod(JNIEnv *env, jobject obj, jmethodID methodID, ...) {
	va_list ap;
	jshort retVal;

	va_start(ap, methodID);
	retVal = J_CallShortMethodV(env, obj, methodID, ap);
	va_end(ap);

	return retVal;
}

/**
 * This method calls a method that returns a short. The parameters are
 * passed as an array of jvalues.
 *
 * @param env (JNIEnv *) the environment
 * @param obj (jobject) the object in question
 * @param methodID (jmethodID) the method that should be called
 * @param args (jvalue *) the arguments for the method
 * @return a short (jshort)
 */
jshort J_CallShortMethodA(JNIEnv *env, jobject obj, jmethodID methodID, jvalue *args) {
	struct MethodInfo *method = FindVirtualMethod(env, (struct MethodInfo *)methodID, obj);
	struct MethodFrame *frame;
	jshort retVal = 0;

	if(!method) {
JA_DEBUGTRACE("jnienv.exception.21\n");
		RaiseException(env, "java/lang/NoSuchMethodException", NULL);
		return retVal;
	}
	frame = CreateNewFrame(env, method);
	if(!frame) {
JA_DEBUGTRACE("jnienv.exception.22\n");
		RaiseException(env, "java/lang/OutOfMemoryError", NULL);
		return retVal;
	}

	// Push all arguments on frame stack
	PushParametersA(env, method, frame, args, 1);
	frame->locals[0] = (int)obj;

	// Run Method
	RunMethod(env, method, frame);
	retVal = frame->stack[--frame->stackPointer];
	RemoveFrame(env, frame);

	return retVal;
}

/**
 * This method calls a method that returns a short. The parameters are
 * passed as a va_list
 *
 * @param env (JNIEnv *) the environment
 * @param obj (jobject) the object in question
 * @param methodID (jmethodID) the method that should be called
 * @param args (va_list) the arguments for the method
 * @return a short (jshort)
 */
jshort J_CallShortMethodV(JNIEnv *env, jobject obj, jmethodID methodID, va_list args) {
	struct MethodInfo *method = FindVirtualMethod(env, (struct MethodInfo *)methodID, obj);
	struct MethodFrame *frame;
	jshort retVal = 0;

	if(!method) {
JA_DEBUGTRACE("jnienv.exception.23\n");
		RaiseException(env, "java/lang/NoSuchMethodException", NULL);
		return retVal;
	}
	frame = CreateNewFrame(env, method);
	if(!frame) {
JA_DEBUGTRACE("jnienv.exception.24\n");
		RaiseException(env, "java/lang/OutOfMemoryError", NULL);
		return retVal;
	}

	// Push all arguments on frame stack
	frame->locals[0] = (int)obj;
	PushParametersV(env, method, frame, args, 1);

	// Run Method
	RunMethod(env, method, frame);
	retVal = frame->stack[--frame->stackPointer];
	RemoveFrame(env, frame);

	return retVal;
}

/**
 * This method calls a method that returns an int value
 *
 * @param env (JNIEnv *) the environment
 * @param obj (jobject) the object in question
 * @param methodID (jmethodID) the method that should be called
 * @param ... the parameters for the method
 * @return an int (jint)
 */
jint J_CallIntMethod(JNIEnv *env, jobject obj, jmethodID methodID, ...) {
	va_list ap;
	jint retVal;

	va_start(ap, methodID);
	retVal = J_CallIntMethodV(env, obj, methodID, ap);
	va_end(ap);

	return retVal;
}

/**
 * This method calls a method that returns an int. The parameters are
 * passed as an array of jvalues.
 *
 * @param env (JNIEnv *) the environment
 * @param obj (jobject) the object in question
 * @param methodID (jmethodID) the method that should be called
 * @param args (jvalue *) the arguments for the method
 * @return an int (jint)
 */
jint J_CallIntMethodA(JNIEnv *env, jobject obj, jmethodID methodID, jvalue *args) {
	struct MethodInfo *method = FindVirtualMethod(env, (struct MethodInfo *)methodID, obj);
	struct MethodFrame *frame;
	jint retVal = 0;

	if(!method) {
JA_DEBUGTRACE("jnienv.exception.25\n");
		RaiseException(env, "java/lang/NoSuchMethodException", NULL);
		return retVal;
	}
	frame = CreateNewFrame(env, method);
	if(!frame) {
JA_DEBUGTRACE("jnienv.exception.26\n");
		RaiseException(env, "java/lang/OutOfMemoryError", NULL);
		return retVal;
	}

	// Push all arguments on frame stack
	PushParametersA(env, method, frame, args, 1);
	frame->locals[0] = (int)obj;

	// Run Method
	RunMethod(env, method, frame);
	retVal = frame->stack[--frame->stackPointer];
	RemoveFrame(env, frame);

	return retVal;
}

/**
 * This method calls a method that returns an int. The parameters are
 * passed as a va_list
 *
 * @param env (JNIEnv *) the environment
 * @param obj (jobject) the object in question
 * @param methodID (jmethodID) the method that should be called
 * @param args (va_list) the arguments for the method
 * @return an int (jint)
 */
jint J_CallIntMethodV(JNIEnv *env, jobject obj, jmethodID methodID, va_list args) {
	struct MethodInfo *method = FindVirtualMethod(env, (struct MethodInfo *)methodID, obj);
	struct MethodFrame *frame;
	jint retVal = 0;

	if(!method) {
JA_DEBUGTRACE("jnienv.exception.27\n");
		RaiseException(env, "java/lang/NoSuchMethodException", NULL);
		return retVal;
	}
	frame = CreateNewFrame(env, method);
	if(!frame) {
JA_DEBUGTRACE("jnienv.exception.28\n");
		RaiseException(env, "java/lang/OutOfMemoryError", NULL);
		return retVal;
	}

	// Push all arguments on frame stack
	frame->locals[0] = (int)obj;
	PushParametersV(env, method, frame, args, 1);

	// Run Method
	RunMethod(env, method, frame);
	retVal = frame->stack[--frame->stackPointer];
	RemoveFrame(env, frame);

	return retVal;
}

/**
 * This method calls a method that returns a long value
 *
 * @param env (JNIEnv *) the environment
 * @param obj (jobject) the object in question
 * @param methodID (jmethodID) the method that should be called
 * @param ... the parameters for the method
 * @return a long (jlong)
 */
jlong J_CallLongMethod(JNIEnv *env, jobject obj, jmethodID methodID, ...) {
	va_list ap;
	jlong retVal;

	va_start(ap, methodID);
	retVal = J_CallLongMethodV(env, obj, methodID, ap);
	va_end(ap);

	return retVal;
}

/**
 * This method calls a method that returns a long. The parameters are
 * passed as an array of jvalues.
 *
 * @param env (JNIEnv *) the environment
 * @param obj (jobject) the object in question
 * @param methodID (jmethodID) the method that should be called
 * @param args (jvalue *) the arguments for the method
 * @return a long (jlong)
 */
jlong J_CallLongMethodA(JNIEnv *env, jobject obj, jmethodID methodID, jvalue *args) {
	struct MethodInfo *method = FindVirtualMethod(env, (struct MethodInfo *)methodID, obj);
	struct MethodFrame *frame;
	jlong retVal = 0;

	if(!method) {
JA_DEBUGTRACE("jnienv.exception.29\n");
		RaiseException(env, "java/lang/NoSuchMethodException", NULL);
		return retVal;
	}
	frame = CreateNewFrame(env, method);
	if(!frame) {
JA_DEBUGTRACE("jnienv.exception.30\n");
		RaiseException(env, "java/lang/OutOfMemoryError", NULL);
		return retVal;
	}

	// Push all arguments on frame stack
	PushParametersA(env, method, frame, args, 1);
	frame->locals[0] = (int)obj;

	// Run Method
	RunMethod(env, method, frame);
	retVal = ((jlong *)&(frame->stack[frame->stackPointer-2]))[0];
	RemoveFrame(env, frame);

	return retVal;
}

/**
 * This method calls a method that returns a long. The parameters are
 * passed as a va_list
 *
 * @param env (JNIEnv *) the environment
 * @param obj (jobject) the object in question
 * @param methodID (jmethodID) the method that should be called
 * @param args (va_list) the arguments for the method
 * @return a long (jlong)
 */
jlong J_CallLongMethodV(JNIEnv *env, jobject obj, jmethodID methodID, va_list args) {
	struct MethodInfo *method = FindVirtualMethod(env, (struct MethodInfo *)methodID, obj);
	struct MethodFrame *frame;
	jlong retVal = 0;

	if(!method) {
JA_DEBUGTRACE("jnienv.exception.31\n");
		RaiseException(env, "java/lang/NoSuchMethodException", NULL);
		return retVal;
	}
	frame = CreateNewFrame(env, method);
	if(!frame) {
JA_DEBUGTRACE("jnienv.exception.32\n");
		RaiseException(env, "java/lang/OutOfMemoryError", NULL);
		return retVal;
	}

	// Push all arguments on frame stack
	frame->locals[0] = (int)obj;
	PushParametersV(env, method, frame, args, 1);

	// Run Method
	RunMethod(env, method, frame);
	retVal = ((jlong *)&(frame->stack[frame->stackPointer-2]))[0];
	RemoveFrame(env, frame);

	return retVal;
}

/**
 * This method calls a method that returns a float value
 *
 * @param env (JNIEnv *) the environment
 * @param obj (jobject) the object in question
 * @param methodID (jmethodID) the method that should be called
 * @param ... the parameters for the method
 * @return a float (jfloat)
 */
jfloat J_CallFloatMethod(JNIEnv *env, jobject obj, jmethodID methodID, ...) {
	va_list ap;
	jfloat retVal;

	va_start(ap, methodID);
	retVal = J_CallFloatMethodV(env, obj, methodID, ap);
	va_end(ap);

	return retVal;
}

/**
 * This method calls a method that returns a float. The parameters are
 * passed as an array of jvalues.
 *
 * @param env (JNIEnv *) the environment
 * @param obj (jobject) the object in question
 * @param methodID (jmethodID) the method that should be called
 * @param args (jvalue *) the arguments for the method
 * @return a float (jfloat)
 */
jfloat J_CallFloatMethodA(JNIEnv *env, jobject obj, jmethodID methodID, jvalue *args) {
	struct MethodInfo *method = FindVirtualMethod(env, (struct MethodInfo *)methodID, obj);
	struct MethodFrame *frame;
	jfloat retVal = 0.0;

	if(!method) {
JA_DEBUGTRACE("jnienv.exception.33\n");
		RaiseException(env, "java/lang/NoSuchMethodException", NULL);
		return retVal;
	}
	frame = CreateNewFrame(env, method);
	if(!frame) {
JA_DEBUGTRACE("jnienv.exception.34\n");
		RaiseException(env, "java/lang/OutOfMemoryError", NULL);
		return retVal;
	}

	// Push all arguments on frame stack
	PushParametersA(env, method, frame, args, 1);
	frame->locals[0] = (int)obj;

	// Run Method
	RunMethod(env, method, frame);
	retVal = ((jfloat *)&(frame->stack[--frame->stackPointer]))[0];
	RemoveFrame(env, frame);

	return retVal;
}

/**
 * This method calls a method that returns a float. The parameters are
 * passed as a va_list
 *
 * @param env (JNIEnv *) the environment
 * @param obj (jobject) the object in question
 * @param methodID (jmethodID) the method that should be called
 * @param args (va_list) the arguments for the method
 * @return a float (jfloat)
 */
jfloat J_CallFloatMethodV(JNIEnv *env, jobject obj, jmethodID methodID, va_list args) {
	struct MethodInfo *method = FindVirtualMethod(env, (struct MethodInfo *)methodID, obj);
	struct MethodFrame *frame;
	jfloat retVal = 0.0;

	if(!method) {
JA_DEBUGTRACE("jnienv.exception.35\n");
		RaiseException(env, "java/lang/NoSuchMethodException", NULL);
		return retVal;
	}
	frame = CreateNewFrame(env, method);
	if(!frame) {
JA_DEBUGTRACE("jnienv.exception.36\n");
		RaiseException(env, "java/lang/OutOfMemoryError", NULL);
		return retVal;
	}

	// Push all arguments on frame stack
	frame->locals[0] = (int)obj;
	PushParametersV(env, method, frame, args, 1);

	// Run Method
	RunMethod(env, method, frame);
	retVal = ((jfloat *)&(frame->stack[--frame->stackPointer]))[0];
	RemoveFrame(env, frame);

	return retVal;
}

/**
 * This method calls a method that returns a double value
 *
 * @param env (JNIEnv *) the environment
 * @param obj (jobject) the object in question
 * @param methodID (jmethodID) the method that should be called
 * @param ... the parameters for the method
 * @return a double (jdouble)
 */
jdouble J_CallDoubleMethod(JNIEnv *env, jobject obj, jmethodID methodID, ...) {
	va_list ap;
	jdouble retVal;

	va_start(ap, methodID);
	retVal = J_CallDoubleMethodV(env, obj, methodID, ap);
	va_end(ap);

	return retVal;
}

/**
 * This method calls a method that returns a double. The parameters are
 * passed as an array of jvalues.
 *
 * @param env (JNIEnv *) the environment
 * @param obj (jobject) the object in question
 * @param methodID (jmethodID) the method that should be called
 * @param args (jvalue *) the arguments for the method
 * @return a double (jdouble)
 */
jdouble J_CallDoubleMethodA(JNIEnv *env, jobject obj, jmethodID methodID, jvalue *args) {
	struct MethodInfo *method = FindVirtualMethod(env, (struct MethodInfo *)methodID, obj);
	struct MethodFrame *frame;
	jdouble retVal = 0.0;

	if(!method) {
JA_DEBUGTRACE("jnienv.exception.37\n");
		RaiseException(env, "java/lang/NoSuchMethodException", NULL);
		return retVal;
	}
	frame = CreateNewFrame(env, method);
	if(!frame) {
JA_DEBUGTRACE("jnienv.exception.38\n");
		RaiseException(env, "java/lang/OutOfMemoryError", NULL);
		return retVal;
	}

	// Push all arguments on frame stack
	PushParametersA(env, method, frame, args, 1);
	frame->locals[0] = (int)obj;

	// Run Method
	RunMethod(env, method, frame);
	retVal = ((jdouble *)&(frame->stack[frame->stackPointer-2]))[0];
	RemoveFrame(env, frame);

	return retVal;
}

/**
 * This method calls a method that returns a double. The parameters are
 * passed as a va_list
 *
 * @param env (JNIEnv *) the environment
 * @param obj (jobject) the object in question
 * @param methodID (jmethodID) the method that should be called
 * @param args (va_list) the arguments for the method
 * @return a double (jdouble)
 */
jdouble J_CallDoubleMethodV(JNIEnv *env, jobject obj, jmethodID methodID, va_list args) {
	struct MethodInfo *method = FindVirtualMethod(env, (struct MethodInfo *)methodID, obj);
	struct MethodFrame *frame;
	jdouble retVal = 0.0;

	if(!method) {
JA_DEBUGTRACE("jnienv.exception.39\n");
		RaiseException(env, "java/lang/NoSuchMethodException", NULL);
		return retVal;
	}
	frame = CreateNewFrame(env, method);
	if(!frame) {
JA_DEBUGTRACE("jnienv.exception.40\n");
		RaiseException(env, "java/lang/OutOfMemoryError", NULL);
		return retVal;
	}

	// Push all arguments on frame stack
	frame->locals[0] = (int)obj;
	PushParametersV(env, method, frame, args, 1);

	// Run Method
	RunMethod(env, method, frame);
	retVal = ((jdouble *)&(frame->stack[frame->stackPointer-2]))[0];
	RemoveFrame(env, frame);

	return retVal;
}

/**
 * This method calls a non-virtual method that returns void
 *
 * @param env (JNIEnv *) the environment
 * @param obj (jobject) the object in question
 * @param clazz (jclass) the class in which to look for the method
 * @param methodID (jmethodID) the method that should be called
 * @param ... the parameters for the method
 */
void J_CallNonvirtualVoidMethod(JNIEnv *env, jobject obj, jclass clazz, jmethodID methodID, ...) {
	va_list ap;

	va_start(ap, methodID);
	J_CallNonvirtualVoidMethodV(env, obj, clazz, methodID, ap);
	va_end(ap);
}

/**
 * This method calls a non-virtual method that returns void. The parameters are
 * passed as an array of jvalues.
 *
 * @param env (JNIEnv *) the environment
 * @param obj (jobject) the object in question
 * @param clazz (jclass) the class in which to look for the method
 * @param methodID (jmethodID) the method that should be called
 * @param args (jvalue *) the arguments for the method
 */
void J_CallNonvirtualVoidMethodA(JNIEnv *env, jobject obj, jclass clazz, jmethodID methodID, jvalue *args) {
	struct MethodInfo *method = (struct MethodInfo *)(*env)->GetMethodID(env, clazz, ((struct MethodInfo *)methodID)->name, ((struct MethodInfo *)methodID)->type);
	struct MethodFrame *frame;

	if(!method) {
JA_DEBUGTRACE("jnienv.exception.41\n");
		RaiseException(env, "java/lang/NoSuchMethodException", NULL);
		return;
	}
	frame = CreateNewFrame(env, method);
	if(!frame) {
JA_DEBUGTRACE("jnienv.exception.42\n");
		RaiseException(env, "java/lang/OutOfMemoryError", NULL);
		return;
	}

	// Push all arguments on frame stack
	PushParametersA(env, method, frame, args, 1);
	frame->locals[0] = (int)obj;

	// Run Method
	RunMethod(env, method, frame);
	RemoveFrame(env, frame);
}

/**
 * This method calls a method that returns void. The parameters are
 * passed as a va_list
 *
 * @param env (JNIEnv *) the environment
 * @param obj (jobject) the object in question
 * @param clazz (jclass) the class in which to look for the method
 * @param methodID (jmethodID) the method that should be called
 * @param args (va_list) the arguments for the method
 */
void J_CallNonvirtualVoidMethodV(JNIEnv *env, jobject obj, jclass clazz, jmethodID methodID, va_list args) {
	struct MethodInfo *method = (struct MethodInfo *)(*env)->GetMethodID(env, clazz, ((struct MethodInfo *)methodID)->name, ((struct MethodInfo *)methodID)->type);
	struct MethodFrame *frame;

	if(!method) {
JA_DEBUGTRACE("jnienv.exception.43\n");
		RaiseException(env, "java/lang/NoSuchMethodException", NULL);
		return;
	}
	frame = CreateNewFrame(env, method);
	if(!frame) {
JA_DEBUGTRACE("jnienv.exception.44\n");
		RaiseException(env, "java/lang/OutOfMemoryError", NULL);
		return;
	}

	// Push all arguments on frame stack
	frame->locals[0] = (int)obj;
	PushParametersV(env, method, frame, args, 1);

	// Run Method
	RunMethod(env, method, frame);
	RemoveFrame(env, frame);
}

/**
 * This method calls a non-virtual method that returns a boolean
 *
 * @param env (JNIEnv *) the environment
 * @param obj (jobject) the object in question
 * @param clazz (jclass) the class in which to look for the method
 * @param methodID (jmethodID) the method that should be called
 * @param ... the parameters for the method
 * @return a boolean (jboolean)
 */
jboolean	J_CallNonvirtualBooleanMethod(JNIEnv *env, jobject obj, jclass clazz, jmethodID methodID, ...) {
	va_list ap;
	jboolean retVal;

	va_start(ap, methodID);
	retVal = J_CallNonvirtualBooleanMethodV(env, obj, clazz, methodID, ap);
	va_end(ap);

	return retVal;
}

/**
 * This method calls a non-virtual method that returns a boolean.
 * The parameters are passed as an array of jvalues.
 *
 * @param env (JNIEnv *) the environment
 * @param obj (jobject) the object in question
 * @param clazz (jclass) the class in which to look for the method
 * @param methodID (jmethodID) the method that should be called
 * @param args (jvalue *) the arguments for the method
 * @return a boolean (jboolean)
 */
jboolean	J_CallNonvirtualBooleanMethodA(JNIEnv *env, jobject obj, jclass clazz, jmethodID methodID, jvalue *args) {
	struct MethodInfo *method = (struct MethodInfo *)(*env)->GetMethodID(env, clazz, ((struct MethodInfo *)methodID)->name, ((struct MethodInfo *)methodID)->type);
	struct MethodFrame *frame;
	jboolean retVal = JNI_FALSE;

	if(!method) {
JA_DEBUGTRACE("jnienv.exception.45\n");
		RaiseException(env, "java/lang/NoSuchMethodException", NULL);
		return retVal;
	}
	frame = CreateNewFrame(env, method);
	if(!frame) {
JA_DEBUGTRACE("jnienv.exception.46\n");
		RaiseException(env, "java/lang/OutOfMemoryError", NULL);
		return retVal;
	}

	// Push all arguments on frame stack
	PushParametersA(env, method, frame, args, 1);
	frame->locals[0] = (int)obj;

	// Run Method
	RunMethod(env, method, frame);
	retVal = frame->stack[--frame->stackPointer];
	RemoveFrame(env, frame);

	return retVal;
}

/**
 * This method calls a method that returns a boolean.
 * The parameters are passed as a va_list
 *
 * @param env (JNIEnv *) the environment
 * @param obj (jobject) the object in question
 * @param clazz (jclass) the class in which to look for the method
 * @param methodID (jmethodID) the method that should be called
 * @param args (va_list) the arguments for the method
 * @return a boolean (jboolean)
 */
jboolean	J_CallNonvirtualBooleanMethodV(JNIEnv *env, jobject obj, jclass clazz, jmethodID methodID, va_list args) {
	struct MethodInfo *method = (struct MethodInfo *)(*env)->GetMethodID(env, clazz, ((struct MethodInfo *)methodID)->name, ((struct MethodInfo *)methodID)->type);
	struct MethodFrame *frame;
	jboolean retVal = JNI_FALSE;

	if(!method) {
JA_DEBUGTRACE("jnienv.exception.47\n");
		RaiseException(env, "java/lang/NoSuchMethodException", NULL);
		return retVal;
	}
	frame = CreateNewFrame(env, method);
	if(!frame) {
JA_DEBUGTRACE("jnienv.exception.48\n");
		RaiseException(env, "java/lang/OutOfMemoryError", NULL);
		return retVal;
	}

	// Push all arguments on frame stack
	frame->locals[0] = (int)obj;
	PushParametersV(env, method, frame, args, 1);

	// Run Method
	RunMethod(env, method, frame);
	retVal = frame->stack[--frame->stackPointer];
	RemoveFrame(env, frame);

	return retVal;
}

/**
 * This method calls a non-virtual method that returns a byte
 *
 * @param env (JNIEnv *) the environment
 * @param obj (jobject) the object in question
 * @param clazz (jclass) the class in which to look for the method
 * @param methodID (jmethodID) the method that should be called
 * @param ... the parameters for the method
 * @return a byte (jbyte)
 */
jbyte	J_CallNonvirtualByteMethod(JNIEnv *env, jobject obj, jclass clazz, jmethodID methodID, ...) {
	va_list ap;
	jbyte retVal;

	va_start(ap, methodID);
	retVal = J_CallNonvirtualByteMethodV(env, obj, clazz, methodID, ap);
	va_end(ap);

	return retVal;
}

/**
 * This method calls a non-virtual method that returns a byte.
 * The parameters are passed as an array of jvalues.
 *
 * @param env (JNIEnv *) the environment
 * @param obj (jobject) the object in question
 * @param clazz (jclass) the class in which to look for the method
 * @param methodID (jmethodID) the method that should be called
 * @param args (jvalue *) the arguments for the method
 * @return a byte (jbyte)
 */
jbyte	J_CallNonvirtualByteMethodA(JNIEnv *env, jobject obj, jclass clazz, jmethodID methodID, jvalue *args) {
	struct MethodInfo *method = (struct MethodInfo *)(*env)->GetMethodID(env, clazz, ((struct MethodInfo *)methodID)->name, ((struct MethodInfo *)methodID)->type);
	struct MethodFrame *frame;
	jbyte retVal = 0;

	if(!method) {
JA_DEBUGTRACE("jnienv.exception.49\n");
		RaiseException(env, "java/lang/NoSuchMethodException", NULL);
		return retVal;
	}
	frame = CreateNewFrame(env, method);
	if(!frame) {
JA_DEBUGTRACE("jnienv.exception.50\n");
		RaiseException(env, "java/lang/OutOfMemoryError", NULL);
		return retVal;
	}

	// Push all arguments on frame stack
	PushParametersA(env, method, frame, args, 1);
	frame->locals[0] = (int)obj;

	// Run Method
	RunMethod(env, method, frame);
	retVal = frame->stack[--frame->stackPointer];
	RemoveFrame(env, frame);

	return retVal;
}

/**
 * This method calls a method that returns a byte.
 * The parameters are passed as a va_list
 *
 * @param env (JNIEnv *) the environment
 * @param obj (jobject) the object in question
 * @param clazz (jclass) the class in which to look for the method
 * @param methodID (jmethodID) the method that should be called
 * @param args (va_list) the arguments for the method
 * @return a byte (jbyte)
 */
jbyte	J_CallNonvirtualByteMethodV(JNIEnv *env, jobject obj, jclass clazz, jmethodID methodID, va_list args) {
	struct MethodInfo *method = (struct MethodInfo *)(*env)->GetMethodID(env, clazz, ((struct MethodInfo *)methodID)->name, ((struct MethodInfo *)methodID)->type);
	struct MethodFrame *frame;
	jbyte retVal = 0;

	if(!method) {
JA_DEBUGTRACE("jnienv.exception.51\n");
		RaiseException(env, "java/lang/NoSuchMethodException", NULL);
		return retVal;
	}
	frame = CreateNewFrame(env, method);
	if(!frame) {
JA_DEBUGTRACE("jnienv.exception.52\n");
		RaiseException(env, "java/lang/OutOfMemoryError", NULL);
		return retVal;
	}

	// Push all arguments on frame stack
	frame->locals[0] = (int)obj;
	PushParametersV(env, method, frame, args, 1);

	// Run Method
	RunMethod(env, method, frame);
	retVal = frame->stack[--frame->stackPointer];
	RemoveFrame(env, frame);

	return retVal;
}

/**
 * This method calls a non-virtual method that returns a char
 *
 * @param env (JNIEnv *) the environment
 * @param obj (jobject) the object in question
 * @param clazz (jclass) the class in which to look for the method
 * @param methodID (jmethodID) the method that should be called
 * @param ... the parameters for the method
 * @return a char (jchar)
 */
jchar	J_CallNonvirtualCharMethod(JNIEnv *env, jobject obj, jclass clazz, jmethodID methodID, ...) {
	va_list ap;
	jchar retVal;

	va_start(ap, methodID);
	retVal = J_CallNonvirtualCharMethodV(env, obj, clazz, methodID, ap);
	va_end(ap);

	return retVal;
}

/**
 * This method calls a non-virtual method that returns a char.
 * The parameters are passed as an array of jvalues.
 *
 * @param env (JNIEnv *) the environment
 * @param obj (jobject) the object in question
 * @param clazz (jclass) the class in which to look for the method
 * @param methodID (jmethodID) the method that should be called
 * @param args (jvalue *) the arguments for the method
 * @return a char (jchar)
 */
jchar	J_CallNonvirtualCharMethodA(JNIEnv *env, jobject obj, jclass clazz, jmethodID methodID, jvalue *args) {
	struct MethodInfo *method = (struct MethodInfo *)(*env)->GetMethodID(env, clazz, ((struct MethodInfo *)methodID)->name, ((struct MethodInfo *)methodID)->type);
	struct MethodFrame *frame;
	jchar retVal = 0;

	if(!method) {
JA_DEBUGTRACE("jnienv.exception.53\n");
		RaiseException(env, "java/lang/NoSuchMethodException", NULL);
		return retVal;
	}
	frame = CreateNewFrame(env, method);
	if(!frame) {
JA_DEBUGTRACE("jnienv.exception.54\n");
		RaiseException(env, "java/lang/OutOfMemoryError", NULL);
		return retVal;
	}

	// Push all arguments on frame stack
	PushParametersA(env, method, frame, args, 1);
	frame->locals[0] = (int)obj;

	// Run Method
	RunMethod(env, method, frame);
	retVal = frame->stack[--frame->stackPointer];
	RemoveFrame(env, frame);

	return retVal;
}

/**
 * This method calls a method that returns a char.
 * The parameters are passed as a va_list
 *
 * @param env (JNIEnv *) the environment
 * @param obj (jobject) the object in question
 * @param clazz (jclass) the class in which to look for the method
 * @param methodID (jmethodID) the method that should be called
 * @param args (va_list) the arguments for the method
 * @return a char (jchar)
 */
jchar	J_CallNonvirtualCharMethodV(JNIEnv *env, jobject obj, jclass clazz, jmethodID methodID, va_list args) {
	struct MethodInfo *method = (struct MethodInfo *)(*env)->GetMethodID(env, clazz, ((struct MethodInfo *)methodID)->name, ((struct MethodInfo *)methodID)->type);
	struct MethodFrame *frame;
	jchar retVal = 0;

	if(!method) {
JA_DEBUGTRACE("jnienv.exception.55\n");
		RaiseException(env, "java/lang/NoSuchMethodException", NULL);
		return retVal;
	}
	frame = CreateNewFrame(env, method);
	if(!frame) {
JA_DEBUGTRACE("jnienv.exception.56\n");
		RaiseException(env, "java/lang/OutOfMemoryError", NULL);
		return retVal;
	}

	// Push all arguments on frame stack
	frame->locals[0] = (int)obj;
	PushParametersV(env, method, frame, args, 1);

	// Run Method
	RunMethod(env, method, frame);
	retVal = frame->stack[--frame->stackPointer];
	RemoveFrame(env, frame);

	return retVal;
}

/**
 * This method calls a non-virtual method that returns a short
 *
 * @param env (JNIEnv *) the environment
 * @param obj (jobject) the object in question
 * @param clazz (jclass) the class in which to look for the method
 * @param methodID (jmethodID) the method that should be called
 * @param ... the parameters for the method
 * @return a short (jshort)
 */
jshort J_CallNonvirtualShortMethod(JNIEnv *env, jobject obj, jclass clazz, jmethodID methodID, ...) {
	va_list ap;
	jshort retVal;

	va_start(ap, methodID);
	retVal = J_CallNonvirtualShortMethodV(env, obj, clazz, methodID, ap);
	va_end(ap);

	return retVal;
}

/**
 * This method calls a non-virtual method that returns a short.
 * The parameters are passed as an array of jvalues.
 *
 * @param env (JNIEnv *) the environment
 * @param obj (jobject) the object in question
 * @param clazz (jclass) the class in which to look for the method
 * @param methodID (jmethodID) the method that should be called
 * @param args (jvalue *) the arguments for the method
 * @return a short (jshort)
 */
jshort J_CallNonvirtualShortMethodA(JNIEnv *env, jobject obj, jclass clazz, jmethodID methodID, jvalue *args) {
	struct MethodInfo *method = (struct MethodInfo *)(*env)->GetMethodID(env, clazz, ((struct MethodInfo *)methodID)->name, ((struct MethodInfo *)methodID)->type);
	struct MethodFrame *frame;
	jshort retVal = 0;

	if(!method) {
JA_DEBUGTRACE("jnienv.exception.57\n");
		RaiseException(env, "java/lang/NoSuchMethodException", NULL);
		return retVal;
	}
	frame = CreateNewFrame(env, method);
	if(!frame) {
JA_DEBUGTRACE("jnienv.exception.58\n");
		RaiseException(env, "java/lang/OutOfMemoryError", NULL);
		return retVal;
	}

	// Push all arguments on frame stack
	PushParametersA(env, method, frame, args, 1);
	frame->locals[0] = (int)obj;

	// Run Method
	RunMethod(env, method, frame);
	retVal = frame->stack[--frame->stackPointer];
	RemoveFrame(env, frame);

	return retVal;
}

/**
 * This method calls a method that returns a short.
 * The parameters are passed as a va_list
 *
 * @param env (JNIEnv *) the environment
 * @param obj (jobject) the object in question
 * @param clazz (jclass) the class in which to look for the method
 * @param methodID (jmethodID) the method that should be called
 * @param args (va_list) the arguments for the method
 * @return a short (jshort)
 */
jshort J_CallNonvirtualShortMethodV(JNIEnv *env, jobject obj, jclass clazz, jmethodID methodID, va_list args) {
	struct MethodInfo *method = (struct MethodInfo *)(*env)->GetMethodID(env, clazz, ((struct MethodInfo *)methodID)->name, ((struct MethodInfo *)methodID)->type);
	struct MethodFrame *frame;
	jshort retVal = 0;

	if(!method) {
JA_DEBUGTRACE("jnienv.exception.59\n");
		RaiseException(env, "java/lang/NoSuchMethodException", NULL);
		return retVal;
	}
	frame = CreateNewFrame(env, method);
	if(!frame) {
JA_DEBUGTRACE("jnienv.exception.60\n");
		RaiseException(env, "java/lang/OutOfMemoryError", NULL);
		return retVal;
	}

	// Push all arguments on frame stack
	frame->locals[0] = (int)obj;
	PushParametersV(env, method, frame, args, 1);

	// Run Method
	RunMethod(env, method, frame);
	retVal = frame->stack[--frame->stackPointer];
	RemoveFrame(env, frame);

	return retVal;
}

/**
 * This method calls a non-virtual method that returns an int
 *
 * @param env (JNIEnv *) the environment
 * @param obj (jobject) the object in question
 * @param clazz (jclass) the class in which to look for the method
 * @param methodID (jmethodID) the method that should be called
 * @param ... the parameters for the method
 * @return an int (jint)
 */
jint J_CallNonvirtualIntMethod(JNIEnv *env, jobject obj, jclass clazz, jmethodID methodID, ...) {
	va_list ap;
	jint retVal;

	va_start(ap, methodID);
	retVal = J_CallNonvirtualIntMethodV(env, obj, clazz, methodID, ap);
	va_end(ap);

	return retVal;
}

/**
 * This method calls a non-virtual method that returns an int.
 * The parameters are passed as an array of jvalues.
 *
 * @param env (JNIEnv *) the environment
 * @param obj (jobject) the object in question
 * @param clazz (jclass) the class in which to look for the method
 * @param methodID (jmethodID) the method that should be called
 * @param args (jvalue *) the arguments for the method
 * @return an int (jint)
 */
jint J_CallNonvirtualIntMethodA(JNIEnv *env, jobject obj, jclass clazz, jmethodID methodID, jvalue *args) {
	struct MethodInfo *method = (struct MethodInfo *)(*env)->GetMethodID(env, clazz, ((struct MethodInfo *)methodID)->name, ((struct MethodInfo *)methodID)->type);
	struct MethodFrame *frame;
	jint retVal = 0;

	if(!method) {
JA_DEBUGTRACE("jnienv.exception.61\n");
		RaiseException(env, "java/lang/NoSuchMethodException", NULL);
		return retVal;
	}
	frame = CreateNewFrame(env, method);
	if(!frame) {
JA_DEBUGTRACE("jnienv.exception.62\n");
		RaiseException(env, "java/lang/OutOfMemoryError", NULL);
		return retVal;
	}

	// Push all arguments on frame stack
	PushParametersA(env, method, frame, args, 1);
	frame->locals[0] = (int)obj;

	// Run Method
	RunMethod(env, method, frame);
	retVal = frame->stack[--frame->stackPointer];
	RemoveFrame(env, frame);

	return retVal;
}

/**
 * This method calls a method that returns an int.
 * The parameters are passed as a va_list
 *
 * @param env (JNIEnv *) the environment
 * @param obj (jobject) the object in question
 * @param clazz (jclass) the class in which to look for the method
 * @param methodID (jmethodID) the method that should be called
 * @param args (va_list) the arguments for the method
 * @return an int (jint)
 */
jint J_CallNonvirtualIntMethodV(JNIEnv *env, jobject obj, jclass clazz, jmethodID methodID, va_list args) {
	struct MethodInfo *method = (struct MethodInfo *)(*env)->GetMethodID(env, clazz, ((struct MethodInfo *)methodID)->name, ((struct MethodInfo *)methodID)->type);
	struct MethodFrame *frame;
	jint retVal = 0;

	if(!method) {
JA_DEBUGTRACE("jnienv.exception.63\n");
		RaiseException(env, "java/lang/NoSuchMethodException", NULL);
		return retVal;
	}
	frame = CreateNewFrame(env, method);
	if(!frame) {
JA_DEBUGTRACE("jnienv.exception.64\n");
		RaiseException(env, "java/lang/OutOfMemoryError", NULL);
		return retVal;
	}

	// Push all arguments on frame stack
	frame->locals[0] = (int)obj;
	PushParametersV(env, method, frame, args, 1);

	// Run Method
	RunMethod(env, method, frame);
	retVal = frame->stack[--frame->stackPointer];
	RemoveFrame(env, frame);

	return retVal;
}

/**
 * This method calls a non-virtual method that returns a long
 *
 * @param env (JNIEnv *) the environment
 * @param obj (jobject) the object in question
 * @param clazz (jclass) the class in which to look for the method
 * @param methodID (jmethodID) the method that should be called
 * @param ... the parameters for the method
 * @return a long (jlong)
 */
jlong	J_CallNonvirtualLongMethod(JNIEnv *env, jobject obj, jclass clazz, jmethodID methodID, ...) {
	va_list ap;
	jlong retVal;

	va_start(ap, methodID);
	retVal = J_CallNonvirtualLongMethodV(env, obj, clazz, methodID, ap);
	va_end(ap);

	return retVal;
}

/**
 * This method calls a non-virtual method that returns a long.
 * The parameters are passed as an array of jvalues.
 *
 * @param env (JNIEnv *) the environment
 * @param obj (jobject) the object in question
 * @param clazz (jclass) the class in which to look for the method
 * @param methodID (jmethodID) the method that should be called
 * @param args (jvalue *) the arguments for the method
 * @return a long (jlong)
 */
jlong	J_CallNonvirtualLongMethodA(JNIEnv *env, jobject obj, jclass clazz, jmethodID methodID, jvalue *args) {
	struct MethodInfo *method = (struct MethodInfo *)(*env)->GetMethodID(env, clazz, ((struct MethodInfo *)methodID)->name, ((struct MethodInfo *)methodID)->type);
	struct MethodFrame *frame;
	jlong retVal = 0;

	if(!method) {
JA_DEBUGTRACE("jnienv.exception.65\n");
		RaiseException(env, "java/lang/NoSuchMethodException", NULL);
		return retVal;
	}
	frame = CreateNewFrame(env, method);
	if(!frame) {
JA_DEBUGTRACE("jnienv.exception.66\n");
		RaiseException(env, "java/lang/OutOfMemoryError", NULL);
		return retVal;
	}

	// Push all arguments on frame stack
	PushParametersA(env, method, frame, args, 1);
	frame->locals[0] = (int)obj;

	// Run Method
	RunMethod(env, method, frame);
	retVal = ((jlong *)&(frame->stack[frame->stackPointer-2]))[0];
	RemoveFrame(env, frame);

	return retVal;
}

/**
 * This method calls a method that returns a long.
 * The parameters are passed as a va_list
 *
 * @param env (JNIEnv *) the environment
 * @param obj (jobject) the object in question
 * @param clazz (jclass) the class in which to look for the method
 * @param methodID (jmethodID) the method that should be called
 * @param args (va_list) the arguments for the method
 * @return a long (jlong)
 */
jlong	J_CallNonvirtualLongMethodV(JNIEnv *env, jobject obj, jclass clazz, jmethodID methodID, va_list args) {
	struct MethodInfo *method = (struct MethodInfo *)(*env)->GetMethodID(env, clazz, ((struct MethodInfo *)methodID)->name, ((struct MethodInfo *)methodID)->type);
	struct MethodFrame *frame;
	jlong retVal = 0;

	if(!method) {
JA_DEBUGTRACE("jnienv.exception.67\n");
		RaiseException(env, "java/lang/NoSuchMethodException", NULL);
		return retVal;
	}
	frame = CreateNewFrame(env, method);
	if(!frame) {
JA_DEBUGTRACE("jnienv.exception.68\n");
		RaiseException(env, "java/lang/OutOfMemoryError", NULL);
		return retVal;
	}

	// Push all arguments on frame stack
	frame->locals[0] = (int)obj;
	PushParametersV(env, method, frame, args, 1);

	// Run Method
	RunMethod(env, method, frame);
	retVal = ((jlong *)&(frame->stack[frame->stackPointer-2]))[0];
	RemoveFrame(env, frame);

	return retVal;
}

/**
 * This method calls a non-virtual method that returns a float
 *
 * @param env (JNIEnv *) the environment
 * @param obj (jobject) the object in question
 * @param clazz (jclass) the class in which to look for the method
 * @param methodID (jmethodID) the method that should be called
 * @param ... the parameters for the method
 * @return a float (jfloat)
 */
jfloat J_CallNonvirtualFloatMethod(JNIEnv *env, jobject obj, jclass clazz, jmethodID methodID, ...) {
	va_list ap;
	jfloat retVal;

	va_start(ap, methodID);
	retVal = J_CallNonvirtualFloatMethodV(env, obj, clazz, methodID, ap);
	va_end(ap);

	return retVal;
}

/**
 * This method calls a non-virtual method that returns a float.
 * The parameters are passed as an array of jvalues.
 *
 * @param env (JNIEnv *) the environment
 * @param obj (jobject) the object in question
 * @param clazz (jclass) the class in which to look for the method
 * @param methodID (jmethodID) the method that should be called
 * @param args (jvalue *) the arguments for the method
 * @return a float (jfloat)
 */
jfloat J_CallNonvirtualFloatMethodA(JNIEnv *env, jobject obj, jclass clazz, jmethodID methodID, jvalue *args) {
	struct MethodInfo *method = (struct MethodInfo *)(*env)->GetMethodID(env, clazz, ((struct MethodInfo *)methodID)->name, ((struct MethodInfo *)methodID)->type);
	struct MethodFrame *frame;
	jfloat retVal = 0.0;

	if(!method) {
JA_DEBUGTRACE("jnienv.exception.69\n");
		RaiseException(env, "java/lang/NoSuchMethodException", NULL);
		return retVal;
	}
	frame = CreateNewFrame(env, method);
	if(!frame) {
JA_DEBUGTRACE("jnienv.exception.70\n");
		RaiseException(env, "java/lang/OutOfMemoryError", NULL);
		return retVal;
	}

	// Push all arguments on frame stack
	PushParametersA(env, method, frame, args, 1);
	frame->locals[0] = (int)obj;

	// Run Method
	RunMethod(env, method, frame);
	retVal = ((jfloat *)&(frame->stack[--frame->stackPointer]))[0];
	RemoveFrame(env, frame);

	return retVal;
}

/**
 * This method calls a method that returns a float.
 * The parameters are passed as a va_list
 *
 * @param env (JNIEnv *) the environment
 * @param obj (jobject) the object in question
 * @param clazz (jclass) the class in which to look for the method
 * @param methodID (jmethodID) the method that should be called
 * @param args (va_list) the arguments for the method
 * @return a float (jfloat)
 */
jfloat J_CallNonvirtualFloatMethodV(JNIEnv *env, jobject obj, jclass clazz, jmethodID methodID, va_list args) {
	struct MethodInfo *method = (struct MethodInfo *)(*env)->GetMethodID(env, clazz, ((struct MethodInfo *)methodID)->name, ((struct MethodInfo *)methodID)->type);
	struct MethodFrame *frame;
	jfloat retVal = 0.0;

	if(!method) {
JA_DEBUGTRACE("jnienv.exception.71\n");
		RaiseException(env, "java/lang/NoSuchMethodException", NULL);
		return retVal;
	}
	frame = CreateNewFrame(env, method);
	if(!frame) {
JA_DEBUGTRACE("jnienv.exception.72\n");
		RaiseException(env, "java/lang/OutOfMemoryError", NULL);
		return retVal;
	}

	// Push all arguments on frame stack
	frame->locals[0] = (int)obj;
	PushParametersV(env, method, frame, args, 1);

	// Run Method
	RunMethod(env, method, frame);
	retVal = ((jfloat *)&(frame->stack[--frame->stackPointer]))[0];
	RemoveFrame(env, frame);

	return retVal;
}

/**
 * This method calls a non-virtual method that returns a double
 *
 * @param env (JNIEnv *) the environment
 * @param obj (jobject) the object in question
 * @param clazz (jclass) the class in which to look for the method
 * @param methodID (jmethodID) the method that should be called
 * @param ... the parameters for the method
 * @return a double (jdouble)
 */
jdouble J_CallNonvirtualDoubleMethod(JNIEnv *env, jobject obj, jclass clazz, jmethodID methodID, ...) {
	va_list ap;
	jdouble retVal;

	va_start(ap, methodID);
	retVal = J_CallNonvirtualDoubleMethodV(env, obj, clazz, methodID, ap);
	va_end(ap);

	return retVal;
}

/**
 * This method calls a non-virtual method that returns a double.
 * The parameters are passed as an array of jvalues.
 *
 * @param env (JNIEnv *) the environment
 * @param obj (jobject) the object in question
 * @param clazz (jclass) the class in which to look for the method
 * @param methodID (jmethodID) the method that should be called
 * @param args (jvalue *) the arguments for the method
 * @return a double (jdouble)
 */
jdouble J_CallNonvirtualDoubleMethodA(JNIEnv *env, jobject obj, jclass clazz, jmethodID methodID, jvalue *args) {
	struct MethodInfo *method = (struct MethodInfo *)(*env)->GetMethodID(env, clazz, ((struct MethodInfo *)methodID)->name, ((struct MethodInfo *)methodID)->type);
	struct MethodFrame *frame;
	jdouble retVal = 0.0;

	if(!method) {
JA_DEBUGTRACE("jnienv.exception.73\n");
		RaiseException(env, "java/lang/NoSuchMethodException", NULL);
		return retVal;
	}
	frame = CreateNewFrame(env, method);
	if(!frame) {
JA_DEBUGTRACE("jnienv.exception.74\n");
		RaiseException(env, "java/lang/OutOfMemoryError", NULL);
		return retVal;
	}

	// Push all arguments on frame stack
	PushParametersA(env, method, frame, args, 1);
	frame->locals[0] = (int)obj;

	// Run Method
	RunMethod(env, method, frame);
	retVal = ((jdouble *)&(frame->stack[frame->stackPointer-2]))[0];
	RemoveFrame(env, frame);

	return retVal;
}

/**
 * This method calls a method that returns a double.
 * The parameters are passed as a va_list
 *
 * @param env (JNIEnv *) the environment
 * @param obj (jobject) the object in question
 * @param clazz (jclass) the class in which to look for the method
 * @param methodID (jmethodID) the method that should be called
 * @param args (va_list) the arguments for the method
 * @return a double (jdouble)
 */
jdouble J_CallNonvirtualDoubleMethodV(JNIEnv *env, jobject obj, jclass clazz, jmethodID methodID, va_list args) {
	struct MethodInfo *method = (struct MethodInfo *)(*env)->GetMethodID(env, clazz, ((struct MethodInfo *)methodID)->name, ((struct MethodInfo *)methodID)->type);
	struct MethodFrame *frame;
	jdouble retVal = 0.0;

	if(!method) {
JA_DEBUGTRACE("jnienv.exception.75\n");
		RaiseException(env, "java/lang/NoSuchMethodException", NULL);
		return retVal;
	}
	frame = CreateNewFrame(env, method);
	if(!frame) {
JA_DEBUGTRACE("jnienv.exception.76\n");
		RaiseException(env, "java/lang/OutOfMemoryError", NULL);
		return retVal;
	}

	// Push all arguments on frame stack
	frame->locals[0] = (int)obj;
	PushParametersV(env, method, frame, args, 1);

	// Run Method
	RunMethod(env, method, frame);
	retVal = ((jdouble *)&(frame->stack[frame->stackPointer-2]))[0];
	RemoveFrame(env, frame);

	return retVal;
}

/**
 * This method calls a non-virtual method that returns an object reference
 *
 * @param env (JNIEnv *) the environment
 * @param obj (jobject) the object in question
 * @param clazz (jclass) the class in which to look for the method
 * @param methodID (jmethodID) the method that should be called
 * @param ... the parameters for the method
 * @return an object reference (jobject)
 */
jobject J_CallNonvirtualObjectMethod(JNIEnv *env, jobject obj, jclass clazz, jmethodID methodID, ...) {
	va_list ap;
	jobject retVal;

	va_start(ap, methodID);
	retVal = J_CallNonvirtualObjectMethodV(env, obj, clazz, methodID, ap);
	va_end(ap);

	return retVal;
}

/**
 * This method calls a non-virtual method that returns an object reference.
 * The parameters are passed as an array of jvalues.
 *
 * @param env (JNIEnv *) the environment
 * @param obj (jobject) the object in question
 * @param clazz (jclass) the class in which to look for the method
 * @param methodID (jmethodID) the method that should be called
 * @param args (jvalue *) the arguments for the method
 * @return an object reference (jobject)
 */
jobject J_CallNonvirtualObjectMethodA(JNIEnv *env, jobject obj, jclass clazz, jmethodID methodID, jvalue *args) {
	struct MethodInfo *method = (struct MethodInfo *)(*env)->GetMethodID(env, clazz, ((struct MethodInfo *)methodID)->name, ((struct MethodInfo *)methodID)->type);
	struct MethodFrame *frame;
	jobject retVal = NULL;

	if(!method) {
JA_DEBUGTRACE("jnienv.exception.77\n");
		RaiseException(env, "java/lang/NoSuchMethodException", NULL);
		return retVal;
	}
	frame = CreateNewFrame(env, method);
	if(!frame) {
JA_DEBUGTRACE("jnienv.exception.78\n");
		RaiseException(env, "java/lang/OutOfMemoryError", NULL);
		return retVal;
	}

	// Push all arguments on frame stack
	PushParametersA(env, method, frame, args, 1);
	frame->locals[0] = (int)obj;

	// Run Method
	RunMethod(env, method, frame);
	retVal = (jobject)frame->stack[--frame->stackPointer];
	RemoveFrame(env, frame);

	return retVal;
}

/**
 * This method calls a method that returns an object reference.
 * The parameters are passed as a va_list
 *
 * @param env (JNIEnv *) the environment
 * @param obj (jobject) the object in question
 * @param clazz (jclass) the class in which to look for the method
 * @param methodID (jmethodID) the method that should be called
 * @param args (va_list) the arguments for the method
 * @return an object reference (jobject)
 */
jobject J_CallNonvirtualObjectMethodV(JNIEnv *env, jobject obj, jclass clazz, jmethodID methodID, va_list args) {
	struct MethodInfo *method = (struct MethodInfo *)(*env)->GetMethodID(env, clazz, ((struct MethodInfo *)methodID)->name, ((struct MethodInfo *)methodID)->type);
	struct MethodFrame *frame;
	jobject retVal = NULL;

	if(!method) {
JA_DEBUGTRACE("jnienv.exception.79\n");
		RaiseException(env, "java/lang/NoSuchMethodException", NULL);
		return retVal;
	}
	frame = CreateNewFrame(env, method);
	if(!frame) {
JA_DEBUGTRACE("jnienv.exception.80\n");
		RaiseException(env, "java/lang/OutOfMemoryError", NULL);
		return retVal;
	}

	// Push all arguments on frame stack
	frame->locals[0] = (int)obj;
	PushParametersV(env, method, frame, args, 1);

	// Run Method
	RunMethod(env, method, frame);
	retVal = (jobject)frame->stack[--frame->stackPointer];
	RemoveFrame(env, frame);

	return retVal;
}

/************************************************************************
 *
 *  SSSS TTTTT  AAA  TTTTT III  CCCC FFFFF III EEEEE L     DDDD   SSSS
 * S       T   A   A   T    I  C     F      I  E     L     D   D S
 *  SSS    T   AAAAA   T    I  C     FFF    I  EEE   L     D   D  SSS
 *     S   T   A   A   T    I  C     F      I  E     L     D   D     S
 * SSSS    T   A   A   T   III  CCCC F     III EEEEE LLLLL DDDD  SSSS
 *
 ***********************************************************************/

/**
 * This method returns the identifier of a static field
 *
 * @param env (JNIEnv *) the environment
 * @param clazz (jclass) the class to search
 * @param name (const char *) the name of the field
 * @param sig (const char *) the type of the field
 * @return the field identifier (jfieldID)
 */
jfieldID J_GetStaticFieldID(JNIEnv *env, jclass clazz, const char *name, const char *sig) {
	/* a failed FindClass gives NULL; do not dereference it */
	if(!clazz || !IsValidHeap(*(JavaVM *)(*env)->reserved0, (HEAPHANDLE)clazz)) return 0;
	JavaVM *vm = (JavaVM *)(*env)->reserved0;
	struct ClassInfo *clInfo = (struct ClassInfo *)GetHeapAddress(*vm, (HEAPHANDLE)clazz);
	int i;

	for(i=0; i<clInfo->classVarCount; i++) {
		if(!strcmp(clInfo->classVars[i].name, name) && !strcmp(clInfo->classVars[i].type, sig)) return (i+1);
	}

	return 0;
}

/**
 * This method returns the content of a static object field
 *
 * @param env (JNIEnv *) the environment
 * @param clazz (jclass) the class in question
 * @param fieldID (jfieldID) the field
 * @return the object content
 */
jobject J_GetStaticObjectField(JNIEnv *env, jclass clazz, jfieldID fieldID) {
	JavaVM *vm = (JavaVM *)(*env)->reserved0;
	struct ClassInfo *clInfo = (struct ClassInfo *)GetHeapAddress(*vm, (HEAPHANDLE)clazz);

	if((fieldID <= 0) || (fieldID > clInfo->classVarCount)) {
JA_DEBUGTRACE("jnienv.exception.81\n");
		RaiseException(env, "java/lang/NoSuchFieldException", NULL);
		return NULL;
	}

        // Check if class needs to be initialized
        if(!(clInfo->status & CLASS_STATUS_INITIALIZED) && !InitializeClass(env, (HEAPHANDLE)clazz)) return NULL;

	return clInfo->classVars[fieldID-1].value.l;
}

/**
 * This method returns the content of a static boolean field
 *
 * @param env (JNIEnv *) the environment
 * @param clazz (jclass) the class in question
 * @param fieldID (jfieldID) the field
 * @return the boolean content
 */
jboolean J_GetStaticBooleanField(JNIEnv *env, jclass clazz, jfieldID fieldID) {
	JavaVM *vm = (JavaVM *)(*env)->reserved0;
	struct ClassInfo *clInfo = (struct ClassInfo *)GetHeapAddress(*vm, (HEAPHANDLE)clazz);

	if((fieldID <= 0) || (fieldID > clInfo->classVarCount)) {
JA_DEBUGTRACE("jnienv.exception.82\n");
		RaiseException(env, "java/lang/NoSuchFieldException", NULL);
		return JNI_FALSE;
	}

        // Check if class needs to be initialized
        if(!(clInfo->status & CLASS_STATUS_INITIALIZED) && !InitializeClass(env, (HEAPHANDLE)clazz)) return JNI_FALSE;

	return clInfo->classVars[fieldID-1].value.z;
}

/**
 * This method returns the content of a static byte field
 *
 * @param env (JNIEnv *) the environment
 * @param clazz (jclass) the class in question
 * @param fieldID (jfieldID) the field
 * @return the byte content
 */
jbyte J_GetStaticByteField(JNIEnv *env, jclass clazz, jfieldID fieldID) {
	JavaVM *vm = (JavaVM *)(*env)->reserved0;
	struct ClassInfo *clInfo = (struct ClassInfo *)GetHeapAddress(*vm, (HEAPHANDLE)clazz);

	if((fieldID <= 0) || (fieldID > clInfo->classVarCount)) {
JA_DEBUGTRACE("jnienv.exception.83\n");
		RaiseException(env, "java/lang/NoSuchFieldException", NULL);
		return 0;
	}

        // Check if class needs to be initialized
        if(!(clInfo->status & CLASS_STATUS_INITIALIZED) && !InitializeClass(env, (HEAPHANDLE)clazz)) return 0;

	return clInfo->classVars[fieldID-1].value.b;
}

/**
 * This method returns the content of a static char field
 *
 * @param env (JNIEnv *) the environment
 * @param clazz (jclass) the class in question
 * @param fieldID (jfieldID) the field
 * @return the char content
 */
jchar J_GetStaticCharField(JNIEnv *env, jclass clazz, jfieldID fieldID) {
	JavaVM *vm = (JavaVM *)(*env)->reserved0;
	struct ClassInfo *clInfo = (struct ClassInfo *)GetHeapAddress(*vm, (HEAPHANDLE)clazz);

	if((fieldID <= 0) || (fieldID > clInfo->classVarCount)) {
JA_DEBUGTRACE("jnienv.exception.84\n");
		RaiseException(env, "java/lang/NoSuchFieldException", NULL);
		return 0;
	}

        // Check if class needs to be initialized
        if(!(clInfo->status & CLASS_STATUS_INITIALIZED) && !InitializeClass(env, (HEAPHANDLE)clazz)) return 0;

	return clInfo->classVars[fieldID-1].value.c;
}

/**
 * This method returns the content of a static short field
 *
 * @param env (JNIEnv *) the environment
 * @param clazz (jclass) the class in question
 * @param fieldID (jfieldID) the field
 * @return the short content
 */
jshort J_GetStaticShortField(JNIEnv *env, jclass clazz, jfieldID fieldID) {
	JavaVM *vm = (JavaVM *)(*env)->reserved0;
	struct ClassInfo *clInfo = (struct ClassInfo *)GetHeapAddress(*vm, (HEAPHANDLE)clazz);

	if((fieldID <= 0) || (fieldID > clInfo->classVarCount)) {
JA_DEBUGTRACE("jnienv.exception.85\n");
		RaiseException(env, "java/lang/NoSuchFieldException", NULL);
		return 0;
	}

        // Check if class needs to be initialized
        if(!(clInfo->status & CLASS_STATUS_INITIALIZED) && !InitializeClass(env, (HEAPHANDLE)clazz)) return 0;

	return clInfo->classVars[fieldID-1].value.s;
}

/**
 * This method returns the content of a static int field
 *
 * @param env (JNIEnv *) the environment
 * @param clazz (jclass) the class in question
 * @param fieldID (jfieldID) the field
 * @return the int content
 */
jint J_GetStaticIntField(JNIEnv *env, jclass clazz, jfieldID fieldID) {
	JavaVM *vm = (JavaVM *)(*env)->reserved0;
	struct ClassInfo *clInfo = (struct ClassInfo *)GetHeapAddress(*vm, (HEAPHANDLE)clazz);

	if((fieldID <= 0) || (fieldID > clInfo->classVarCount)) {
JA_DEBUGTRACE("jnienv.exception.86\n");
		RaiseException(env, "java/lang/NoSuchFieldException", NULL);
		return 0;
	}

        // Check if class needs to be initialized
        if(!(clInfo->status & CLASS_STATUS_INITIALIZED) && !InitializeClass(env, (HEAPHANDLE)clazz)) return 0;

	return clInfo->classVars[fieldID-1].value.i;
}

/**
 * This method returns the content of a static long field
 *
 * @param env (JNIEnv *) the environment
 * @param clazz (jclass) the class in question
 * @param fieldID (jfieldID) the field
 * @return the long content
 */
jlong J_GetStaticLongField(JNIEnv *env, jclass clazz, jfieldID fieldID) {
	JavaVM *vm = (JavaVM *)(*env)->reserved0;
	struct ClassInfo *clInfo = (struct ClassInfo *)GetHeapAddress(*vm, (HEAPHANDLE)clazz);

	if((fieldID <= 0) || (fieldID > clInfo->classVarCount)) {
JA_DEBUGTRACE("jnienv.exception.87\n");
		RaiseException(env, "java/lang/NoSuchFieldException", NULL);
		return 0;
	}

        // Check if class needs to be initialized
        if(!(clInfo->status & CLASS_STATUS_INITIALIZED) && !InitializeClass(env, (HEAPHANDLE)clazz)) return 0;

	return clInfo->classVars[fieldID-1].value.j;
}

/**
 * This method returns the content of a static float field
 *
 * @param env (JNIEnv *) the environment
 * @param clazz (jclass) the class in question
 * @param fieldID (jfieldID) the field
 * @return the float content
 */
jfloat J_GetStaticFloatField(JNIEnv *env, jclass clazz, jfieldID fieldID) {
	JavaVM *vm = (JavaVM *)(*env)->reserved0;
	struct ClassInfo *clInfo = (struct ClassInfo *)GetHeapAddress(*vm, (HEAPHANDLE)clazz);

	if((fieldID <= 0) || (fieldID > clInfo->classVarCount)) {
JA_DEBUGTRACE("jnienv.exception.88\n");
		RaiseException(env, "java/lang/NoSuchFieldException", NULL);
		return 0;
	}

        // Check if class needs to be initialized
        if(!(clInfo->status & CLASS_STATUS_INITIALIZED) && !InitializeClass(env, (HEAPHANDLE)clazz)) return 0;

	return clInfo->classVars[fieldID-1].value.f;
}

/**
 * This method returns the content of a static double field
 *
 * @param env (JNIEnv *) the environment
 * @param clazz (jclass) the class in question
 * @param fieldID (jfieldID) the field
 * @return the object content
 */
jdouble J_GetStaticDoubleField(JNIEnv *env, jclass clazz, jfieldID fieldID) {
	JavaVM *vm = (JavaVM *)(*env)->reserved0;
	struct ClassInfo *clInfo = (struct ClassInfo *)GetHeapAddress(*vm, (HEAPHANDLE)clazz);

	if((fieldID <= 0) || (fieldID > clInfo->classVarCount)) {
JA_DEBUGTRACE("jnienv.exception.89\n");
		RaiseException(env, "java/lang/NoSuchFieldException", NULL);
		return 0;
	}

        // Check if class needs to be initialized
        if(!(clInfo->status & CLASS_STATUS_INITIALIZED) && !InitializeClass(env, (HEAPHANDLE)clazz)) return 0;

	return clInfo->classVars[fieldID-1].value.d;
}

/**
 * This method sets the content of a static object field
 *
 * @param env (JNIEnv *) the environment
 * @param clazz (jclass) the class in question
 * @param field (jfieldID) the field that is concerned
 * @param value (jobject) the new value
 */
void J_SetStaticObjectField(JNIEnv *env, jclass clazz, jfieldID fieldID, jobject value) {
	JavaVM *vm = (JavaVM *)(*env)->reserved0;
	struct ClassInfo *clInfo = (struct ClassInfo *)GetHeapAddress(*vm, (HEAPHANDLE)clazz);

	if((fieldID <= 0) || (fieldID > clInfo->classVarCount)) {
JA_DEBUGTRACE("jnienv.exception.90\n");
		RaiseException(env, "java/lang/NoSuchFieldException", NULL);
		return;
	}

        // Check if class needs to be initialized
        if(!(clInfo->status & CLASS_STATUS_INITIALIZED) && !InitializeClass(env, (HEAPHANDLE)clazz)) return;

	clInfo->classVars[fieldID-1].value.l = value;
}

/**
 * This method sets the content of a static boolean field
 *
 * @param env (JNIEnv *) the environment
 * @param clazz (jclass) the class in question
 * @param field (jfieldID) the field that is concerned
 * @param value (jboolean) the new value
 */
void J_SetStaticBooleanField(JNIEnv *env, jclass clazz, jfieldID fieldID, jboolean value) {
	JavaVM *vm = (JavaVM *)(*env)->reserved0;
	struct ClassInfo *clInfo = (struct ClassInfo *)GetHeapAddress(*vm, (HEAPHANDLE)clazz);

	if((fieldID <= 0) || (fieldID > clInfo->classVarCount)) {
JA_DEBUGTRACE("jnienv.exception.91\n");
		RaiseException(env, "java/lang/NoSuchFieldException", NULL);
		return;
	}

        // Check if class needs to be initialized
        if(!(clInfo->status & CLASS_STATUS_INITIALIZED) && !InitializeClass(env, (HEAPHANDLE)clazz)) return;

	clInfo->classVars[fieldID-1].value.z = value;
}

/**
 * This method sets the content of a static byte field
 *
 * @param env (JNIEnv *) the environment
 * @param clazz (jclass) the class in question
 * @param field (jfieldID) the field that is concerned
 * @param value (jbyte) the new value
 */
void J_SetStaticByteField(JNIEnv *env, jclass clazz, jfieldID fieldID, jbyte value) {
	JavaVM *vm = (JavaVM *)(*env)->reserved0;
	struct ClassInfo *clInfo = (struct ClassInfo *)GetHeapAddress(*vm, (HEAPHANDLE)clazz);

	if((fieldID <= 0) || (fieldID > clInfo->classVarCount)) {
JA_DEBUGTRACE("jnienv.exception.92\n");
		RaiseException(env, "java/lang/NoSuchFieldException", NULL);
		return;
	}

        // Check if class needs to be initialized
        if(!(clInfo->status & CLASS_STATUS_INITIALIZED) && !InitializeClass(env, (HEAPHANDLE)clazz)) return;

	clInfo->classVars[fieldID-1].value.b = value;
}

/**
 * This method sets the content of a static char field
 *
 * @param env (JNIEnv *) the environment
 * @param clazz (jclass) the class in question
 * @param field (jfieldID) the field that is concerned
 * @param value (jchar) the new value
 */
void J_SetStaticCharField(JNIEnv *env, jclass clazz, jfieldID fieldID, jchar value) {
	JavaVM *vm = (JavaVM *)(*env)->reserved0;
	struct ClassInfo *clInfo = (struct ClassInfo *)GetHeapAddress(*vm, (HEAPHANDLE)clazz);

	if((fieldID <= 0) || (fieldID > clInfo->classVarCount)) {
JA_DEBUGTRACE("jnienv.exception.93\n");
		RaiseException(env, "java/lang/NoSuchFieldException", NULL);
		return;
	}

        // Check if class needs to be initialized
        if(!(clInfo->status & CLASS_STATUS_INITIALIZED) && !InitializeClass(env, (HEAPHANDLE)clazz)) return;

	clInfo->classVars[fieldID-1].value.c = value;
}

/**
 * This method sets the content of a static short field
 *
 * @param env (JNIEnv *) the environment
 * @param clazz (jclass) the class in question
 * @param field (jfieldID) the field that is concerned
 * @param value (jshort) the new value
 */
void J_SetStaticShortField(JNIEnv *env, jclass clazz, jfieldID fieldID, jshort value) {
	JavaVM *vm = (JavaVM *)(*env)->reserved0;
	struct ClassInfo *clInfo = (struct ClassInfo *)GetHeapAddress(*vm, (HEAPHANDLE)clazz);

	if((fieldID <= 0) || (fieldID > clInfo->classVarCount)) {
JA_DEBUGTRACE("jnienv.exception.94\n");
		RaiseException(env, "java/lang/NoSuchFieldException", NULL);
		return;
	}

        // Check if class needs to be initialized
        if(!(clInfo->status & CLASS_STATUS_INITIALIZED) && !InitializeClass(env, (HEAPHANDLE)clazz)) return;

	clInfo->classVars[fieldID-1].value.s = value;
}

/**
 * This method sets the content of a static int field
 *
 * @param env (JNIEnv *) the environment
 * @param clazz (jclass) the class in question
 * @param field (jfieldID) the field that is concerned
 * @param value (jint) the new value
 */
void J_SetStaticIntField(JNIEnv *env, jclass clazz, jfieldID fieldID, jint value) {
	JavaVM *vm = (JavaVM *)(*env)->reserved0;
	struct ClassInfo *clInfo = (struct ClassInfo *)GetHeapAddress(*vm, (HEAPHANDLE)clazz);

	if((fieldID <= 0) || (fieldID > clInfo->classVarCount)) {
JA_DEBUGTRACE("jnienv.exception.95\n");
		RaiseException(env, "java/lang/NoSuchFieldException", NULL);
		return;
	}

        // Check if class needs to be initialized
        if(!(clInfo->status & CLASS_STATUS_INITIALIZED) && !InitializeClass(env, (HEAPHANDLE)clazz)) return;

	clInfo->classVars[fieldID-1].value.i = value;
}

/**
 * This method sets the content of a static long field
 *
 * @param env (JNIEnv *) the environment
 * @param clazz (jclass) the class in question
 * @param field (jfieldID) the field that is concerned
 * @param value (jlong) the new value
 */
void J_SetStaticLongField(JNIEnv *env, jclass clazz, jfieldID fieldID, jlong value) {
	JavaVM *vm = (JavaVM *)(*env)->reserved0;
	struct ClassInfo *clInfo = (struct ClassInfo *)GetHeapAddress(*vm, (HEAPHANDLE)clazz);

	if((fieldID <= 0) || (fieldID > clInfo->classVarCount)) {
JA_DEBUGTRACE("jnienv.exception.96\n");
		RaiseException(env, "java/lang/NoSuchFieldException", NULL);
		return;
	}

        // Check if class needs to be initialized
        if(!(clInfo->status & CLASS_STATUS_INITIALIZED) && !InitializeClass(env, (HEAPHANDLE)clazz)) return;

	clInfo->classVars[fieldID-1].value.j = value;
}

/**
 * This method sets the content of a static float field
 *
 * @param env (JNIEnv *) the environment
 * @param clazz (jclass) the class in question
 * @param field (jfieldID) the field that is concerned
 * @param value (jfloat) the new value
 */
void J_SetStaticFloatField(JNIEnv *env, jclass clazz, jfieldID fieldID, jfloat value) {
	JavaVM *vm = (JavaVM *)(*env)->reserved0;
	struct ClassInfo *clInfo = (struct ClassInfo *)GetHeapAddress(*vm, (HEAPHANDLE)clazz);

	if((fieldID <= 0) || (fieldID > clInfo->classVarCount)) {
JA_DEBUGTRACE("jnienv.exception.97\n");
		RaiseException(env, "java/lang/NoSuchFieldException", NULL);
		return;
	}

        // Check if class needs to be initialized
        if(!(clInfo->status & CLASS_STATUS_INITIALIZED) && !InitializeClass(env, (HEAPHANDLE)clazz)) return;

	clInfo->classVars[fieldID-1].value.f = value;
}

/**
 * This method sets the content of a static double field
 *
 * @param env (JNIEnv *) the environment
 * @param clazz (jclass) the class in question
 * @param field (jfieldID) the field that is concerned
 * @param value (jdouble) the new value
 */
void J_SetStaticDoubleField(JNIEnv *env, jclass clazz, jfieldID fieldID, jdouble value) {
	JavaVM *vm = (JavaVM *)(*env)->reserved0;
	struct ClassInfo *clInfo = (struct ClassInfo *)GetHeapAddress(*vm, (HEAPHANDLE)clazz);

	if((fieldID <= 0) || (fieldID > clInfo->classVarCount)) {
JA_DEBUGTRACE("jnienv.exception.98\n");
		RaiseException(env, "java/lang/NoSuchFieldException", NULL);
		return;
	}

        // Check if class needs to be initialized
        if(!(clInfo->status & CLASS_STATUS_INITIALIZED) && !InitializeClass(env, (HEAPHANDLE)clazz)) return;

	clInfo->classVars[fieldID-1].value.d = value;
}

/************************************************************************
 *
 *  SSSS TTTTT  AAA  TTTTT III  CCCC M   M EEEEE TTTTT H   H  OOO  DDDD
 * S       T   A   A   T    I  C     MM MM E       T   H   H O   O D   D
 *  SSS    T   AAAAA   T    I  C     M M M EEE     T   HHHHH O   O D   D
 *     S   T   A   A   T    I  C     M   M E       T   H   H O   O D   D
 * SSSS    T   A   A   T   III  CCCC M   M EEEEE   T   H   H  OOO  DDDD
 *
 ***********************************************************************/

/**
 * This method returns the method ID for a static method
 *
 * @param env (JNIEnv *) the environment
 * @param clazz (jclass) the class that should be searched
 * @param name (const char *) the name of the method
 * @param sig (const char *) the type of the method
 * @return a method identifier (jmethodID)
 */
jmethodID J_GetStaticMethodID(JNIEnv *env, jclass clazz, const char *name, const char *sig) {
	/* a failed FindClass gives NULL; do not dereference it */
	if(!clazz || !IsValidHeap(*(JavaVM *)(*env)->reserved0, (HEAPHANDLE)clazz)) return 0;
	JavaVM *vm = (JavaVM *)(*env)->reserved0;
	struct ClassInfo *clInfo = (struct ClassInfo *)GetHeapAddress(*vm, (HEAPHANDLE)clazz);
	int i;
	int id = FindEntityID(vm, name, sig);
	int numbered = (clInfo->status & CLASS_STATUS_NUMBERED) != 0;

	for(i=0; i<clInfo->methodCount; i++) {
		if(clInfo->methods[i].flags & METHOD_FLAG_STATIC) {
			if(numbered ? (id >= 0 && clInfo->methods[i].entityID == id) :
			   (!strcmp(clInfo->methods[i].name, name) && !strcmp(clInfo->methods[i].type, sig))) return (jmethodID)(&clInfo->methods[i]);
		}
	}
        // Check superclasses
        if(clInfo->superClass)
            return J_GetStaticMethodID(env, clInfo->superClass, name, sig);
        else {
JA_DEBUGTRACE("jnienv.exception.99\n");
    	    RaiseException(env, "java/lang/NoSuchMethodError", NULL);
            return NULL;
        }
}

/**
 * This method runs a static method that returns void.
 * The parameters are passed in the ellipse
 *
 * @param env (JNIEnv *) the environment
 * @param clazz (jclass) the class in question
 * @param methodID (jmethodID) the method to run
 * @param ... other parameters
 */
void J_CallStaticVoidMethod(JNIEnv *env, jclass clazz, jmethodID methodID, ...) {
	va_list ap;

	va_start(ap, methodID);
	J_CallStaticVoidMethodV(env, clazz, methodID, ap);
	va_end(ap);
}

/**
 * This method runs a static method that returns void.
 * The parameters are passed as an array of jvalues
 *
 * @param env (JNIEnv *) the environment
 * @param clazz (jclass) the class in question
 * @param methodID (jmethodID) the method to run
 * @param args (jvalue *) the parameters for the method
 */
void J_CallStaticVoidMethodA(JNIEnv *env, jclass clazz, jmethodID methodID, jvalue *args) {
        JavaVM *vm = (JavaVM *)((*env)->reserved0);
	struct MethodInfo *method = (struct MethodInfo *)(*env)->GetStaticMethodID(env, clazz, ((struct MethodInfo *)methodID)->name, ((struct MethodInfo *)methodID)->type);
	struct MethodFrame *frame;
        struct ClassInfo *clInfo = (struct ClassInfo *)GetHeapAddress(*vm, (HEAPHANDLE) clazz);

	if(!method) {
JA_DEBUGTRACE("jnienv.exception.100\n");
		RaiseException(env, "java/lang/NoSuchMethodException", NULL);
		return;
	}
	frame = CreateNewFrame(env, method);
	if(!frame) {
JA_DEBUGTRACE("jnienv.exception.101\n");
		RaiseException(env, "java/lang/OutOfMemoryError", NULL);
		return;
	}

        // Check if class needs to be initialized
        if(!(clInfo->status & CLASS_STATUS_INITIALIZED) && !InitializeClass(env, (HEAPHANDLE)clazz)) {
		RemoveFrame(env, frame);
		return;
	}

	// Push all arguments on frame stack
	PushParametersA(env, method, frame, args, 0);

	// Run Method
	RunMethod(env, method, frame);
	RemoveFrame(env, frame);
}

/**
 * This method runs a static method that returns void.
 * The parameters are passes as a va_list
 *
 * @param env (JNIEnv *) the environment
 * @param clazz (jclass) the class in question
 * @param methodID (jmethodID) the method to run
 * @param args (va_list) the parameters for the method
 */
void J_CallStaticVoidMethodV(JNIEnv *env, jclass clazz, jmethodID methodID, va_list args) {
	JavaVM *vm = (JavaVM *)((*env)->reserved0);
        struct MethodInfo *method = (struct MethodInfo *)(*env)->GetStaticMethodID(env, clazz, ((struct MethodInfo *)methodID)->name, ((struct MethodInfo *)methodID)->type);
	struct MethodFrame *frame;
        struct ClassInfo *clInfo = (struct ClassInfo *)GetHeapAddress(*vm, (HEAPHANDLE) clazz);

	if(!method) {
JA_DEBUGTRACE("jnienv.exception.102\n");
		RaiseException(env, "java/lang/NoSuchMethodException", NULL);
		return;
	}
	frame = CreateNewFrame(env, method);
	if(!frame) {
JA_DEBUGTRACE("jnienv.exception.103\n");
		RaiseException(env, "java/lang/OutOfMemoryError", NULL);
		return;
	}

        // Check if class needs to be initialized
        if(!(clInfo->status & CLASS_STATUS_INITIALIZED) && !InitializeClass(env, (HEAPHANDLE)clazz)) {
		RemoveFrame(env, frame);
		return;
	}

	// Push all arguments on frame stack
	PushParametersV(env, method, frame, args, 0);

	// Run Method
	RunMethod(env, method, frame);
	RemoveFrame(env, frame);
}

/**
 * This method runs a static method that returns an object reference.
 * The parameters are passed in the ellipse
 *
 * @param env (JNIEnv *) the environment
 * @param clazz (jclass) the class in question
 * @param methodID (jmethodID) the method to run
 * @param ... other parameters
 * @return the object reference (jobject)
 */
jobject J_CallStaticObjectMethod(JNIEnv *env, jclass clazz, jmethodID methodID, ...) {
	va_list ap;
	jobject retVal = NULL;

	va_start(ap, methodID);
	retVal = J_CallStaticObjectMethodV(env, clazz, methodID, ap);
	va_end(ap);

	return retVal;
}

/**
 * This method runs a static method that returns an object reference.
 * The parameters are passed as an array of jvalues
 *
 * @param env (JNIEnv *) the environment
 * @param clazz (jclass) the class in question
 * @param methodID (jmethodID) the method to run
 * @param args (jvalue *) the parameters for the method
 * @return the object reference (jobject)
 */
jobject J_CallStaticObjectMethodA(JNIEnv *env, jclass clazz, jmethodID methodID, jvalue *args) {
        JavaVM *vm = (JavaVM *)((*env)->reserved0);
	struct MethodInfo *method = (struct MethodInfo *)(*env)->GetStaticMethodID(env, clazz, ((struct MethodInfo *)methodID)->name, ((struct MethodInfo *)methodID)->type);
	struct MethodFrame *frame;
        struct ClassInfo *clInfo = (struct ClassInfo *)GetHeapAddress(*vm, (HEAPHANDLE)clazz);
	jobject retVal = NULL;

	if(!method) {
JA_DEBUGTRACE("jnienv.exception.104\n");
		RaiseException(env, "java/lang/NoSuchMethodException", NULL);
		return retVal;
	}
	frame = CreateNewFrame(env, method);
	if(!frame) {
JA_DEBUGTRACE("jnienv.exception.105\n");
		RaiseException(env, "java/lang/OutOfMemoryError", NULL);
		return retVal;
	}

        // Check if class needs to be initialized
        if(!(clInfo->status & CLASS_STATUS_INITIALIZED) && !InitializeClass(env, (HEAPHANDLE)clazz)) {
		RemoveFrame(env, frame);
		return retVal;
	}

	// Push all arguments on frame stack
	PushParametersA(env, method, frame, args, 0);

	// Run Method
	RunMethod(env, method, frame);
	retVal = (jobject)frame->stack[--frame->stackPointer];
	RemoveFrame(env, frame);

	return retVal;
}

/**
 * This method runs a static method that returns an object reference.
 * The parameters are passes as a va_list
 *
 * @param env (JNIEnv *) the environment
 * @param clazz (jclass) the class in question
 * @param methodID (jmethodID) the method to run
 * @param args (va_list) the parameters for the method
 * @return the object reference (jobject)
 */
jobject J_CallStaticObjectMethodV(JNIEnv *env, jclass clazz, jmethodID methodID, va_list args) {
        JavaVM *vm = (JavaVM *)((*env)->reserved0);
	struct MethodInfo *method = (struct MethodInfo *)(*env)->GetStaticMethodID(env, clazz, ((struct MethodInfo *)methodID)->name, ((struct MethodInfo *)methodID)->type);
	struct MethodFrame *frame;
        struct ClassInfo *clInfo = (struct ClassInfo *)GetHeapAddress(*vm, (HEAPHANDLE)clazz);
	jobject retVal = NULL;

	if(!method) {
JA_DEBUGTRACE("jnienv.exception.106\n");
		RaiseException(env, "java/lang/NoSuchMethodException", NULL);
		return retVal;
	}
	frame = CreateNewFrame(env, method);
	if(!frame) {
JA_DEBUGTRACE("jnienv.exception.107\n");
		RaiseException(env, "java/lang/OutOfMemoryError", NULL);
		return retVal;
	}

        // Check if class needs to be initialized
        if(!(clInfo->status & CLASS_STATUS_INITIALIZED) && !InitializeClass(env, (HEAPHANDLE)clazz)) {
		RemoveFrame(env, frame);
		return retVal;
	}

	// Push all arguments on frame stack
	PushParametersV(env, method, frame, args, 0);

	// Run Method
	RunMethod(env, method, frame);
	retVal = (jobject)frame->stack[--frame->stackPointer];
	RemoveFrame(env, frame);

	return retVal;
}

/**
 * This method runs a static method that returns a boolean.
 * The parameters are passed in the ellipse
 *
 * @param env (JNIEnv *) the environment
 * @param clazz (jclass) the class in question
 * @param methodID (jmethodID) the method to run
 * @param ... other parameters
 * @return a boolean (jboolean)
 */
jboolean J_CallStaticBooleanMethod(JNIEnv *env, jclass clazz, jmethodID methodID, ...) {
	va_list ap;
	jboolean retVal = JNI_FALSE;

	va_start(ap, methodID);
	retVal = J_CallStaticBooleanMethodV(env, clazz, methodID, ap);
	va_end(ap);

	return retVal;
}

/**
 * This method runs a static method that returns a boolean.
 * The parameters are passed as an array of jvalues
 *
 * @param env (JNIEnv *) the environment
 * @param clazz (jclass) the class in question
 * @param methodID (jmethodID) the method to run
 * @param args (jvalue *) the parameters for the method
 * @return a boolean (jboolean)
 */
jboolean J_CallStaticBooleanMethodA(JNIEnv *env, jclass clazz, jmethodID methodID, jvalue *args) {
        JavaVM *vm = (JavaVM *)((*env)->reserved0);
	struct MethodInfo *method = (struct MethodInfo *)(*env)->GetStaticMethodID(env, clazz, ((struct MethodInfo *)methodID)->name, ((struct MethodInfo *)methodID)->type);
	struct MethodFrame *frame;
        struct ClassInfo *clInfo = (struct ClassInfo *)GetHeapAddress(*vm, (HEAPHANDLE)clazz);
	jboolean retVal = JNI_FALSE;

	if(!method) {
JA_DEBUGTRACE("jnienv.exception.108\n");
		RaiseException(env, "java/lang/NoSuchMethodException", NULL);
		return retVal;
	}
	frame = CreateNewFrame(env, method);
	if(!frame) {
JA_DEBUGTRACE("jnienv.exception.109\n");
		RaiseException(env, "java/lang/OutOfMemoryError", NULL);
		return retVal;
	}

        // Check if class needs to be initialized
        if(!(clInfo->status & CLASS_STATUS_INITIALIZED) && !InitializeClass(env, (HEAPHANDLE)clazz)) {
		RemoveFrame(env, frame);
		return retVal;
	}

	// Push all arguments on frame stack
	PushParametersA(env, method, frame, args, 0);

	// Run Method
	RunMethod(env, method, frame);
	retVal = frame->stack[--frame->stackPointer];
	RemoveFrame(env, frame);

	return retVal;
}

/**
 * This method runs a static method that returns a boolean.
 * The parameters are passes as a va_list
 *
 * @param env (JNIEnv *) the environment
 * @param clazz (jclass) the class in question
 * @param methodID (jmethodID) the method to run
 * @param args (va_list) the parameters for the method
 * @return a boolean (jboolean)
 */
jboolean J_CallStaticBooleanMethodV(JNIEnv *env, jclass clazz, jmethodID methodID, va_list args) {
        JavaVM *vm = (JavaVM *)((*env)->reserved0);
	struct MethodInfo *method = (struct MethodInfo *)(*env)->GetStaticMethodID(env, clazz, ((struct MethodInfo *)methodID)->name, ((struct MethodInfo *)methodID)->type);
	struct MethodFrame *frame;
        struct ClassInfo *clInfo = (struct ClassInfo *)GetHeapAddress(*vm, (HEAPHANDLE)clazz);
	jboolean retVal = JNI_FALSE;

	if(!method) {
JA_DEBUGTRACE("jnienv.exception.110\n");
		RaiseException(env, "java/lang/NoSuchMethodException", NULL);
		return retVal;
	}
	frame = CreateNewFrame(env, method);
	if(!frame) {
JA_DEBUGTRACE("jnienv.exception.111\n");
		RaiseException(env, "java/lang/OutOfMemoryError", NULL);
		return retVal;
	}

        // Check if class needs to be initialized
        if(!(clInfo->status & CLASS_STATUS_INITIALIZED) && !InitializeClass(env, (HEAPHANDLE)clazz)) {
		RemoveFrame(env, frame);
		return retVal;
	}

	// Push all arguments on frame stack
	PushParametersV(env, method, frame, args, 0);

	// Run Method
	RunMethod(env, method, frame);
	retVal = frame->stack[--frame->stackPointer];
	RemoveFrame(env, frame);

	return retVal;
}

/**
 * This method runs a static method that returns a byte.
 * The parameters are passed in the ellipse
 *
 * @param env (JNIEnv *) the environment
 * @param clazz (jclass) the class in question
 * @param methodID (jmethodID) the method to run
 * @param ... other parameters
 * @return a byte (jbyte)
 */
jbyte J_CallStaticByteMethod(JNIEnv *env, jclass clazz, jmethodID methodID, ...) {
	va_list ap;
	jbyte retVal = 0;

	va_start(ap, methodID);
	retVal = J_CallStaticByteMethodV(env, clazz, methodID, ap);
	va_end(ap);

	return retVal;
}

/**
 * This method runs a static method that returns a byte.
 * The parameters are passed as an array of jvalues
 *
 * @param env (JNIEnv *) the environment
 * @param clazz (jclass) the class in question
 * @param methodID (jmethodID) the method to run
 * @param args (jvalue *) the parameters for the method
 * @return a byte (jbyte)
 */
jbyte J_CallStaticByteMethodA(JNIEnv *env, jclass clazz, jmethodID methodID, jvalue *args) {
        JavaVM *vm = (JavaVM *)((*env)->reserved0);
	struct MethodInfo *method = (struct MethodInfo *)(*env)->GetStaticMethodID(env, clazz, ((struct MethodInfo *)methodID)->name, ((struct MethodInfo *)methodID)->type);
	struct MethodFrame *frame;
        struct ClassInfo *clInfo = (struct ClassInfo *)GetHeapAddress(*vm, (HEAPHANDLE)clazz);
	jbyte retVal = 0;

	if(!method) {
JA_DEBUGTRACE("jnienv.exception.112\n");
		RaiseException(env, "java/lang/NoSuchMethodException", NULL);
		return retVal;
	}
	frame = CreateNewFrame(env, method);
	if(!frame) {
JA_DEBUGTRACE("jnienv.exception.113\n");
		RaiseException(env, "java/lang/OutOfMemoryError", NULL);
		return retVal;
	}

        // Check if class needs to be initialized
        if(!(clInfo->status & CLASS_STATUS_INITIALIZED) && !InitializeClass(env, (HEAPHANDLE)clazz)) {
		RemoveFrame(env, frame);
		return retVal;
	}

	// Push all arguments on frame stack
	PushParametersA(env, method, frame, args, 0);

	// Run Method
	RunMethod(env, method, frame);
	retVal = frame->stack[--frame->stackPointer];
	RemoveFrame(env, frame);

	return retVal;
}

/**
 * This method runs a static method that returns a byte.
 * The parameters are passes as a va_list
 *
 * @param env (JNIEnv *) the environment
 * @param clazz (jclass) the class in question
 * @param methodID (jmethodID) the method to run
 * @param args (va_list) the parameters for the method
 * @return a byte (jbyte)
 */
jbyte J_CallStaticByteMethodV(JNIEnv *env, jclass clazz, jmethodID methodID, va_list args) {
        JavaVM *vm = (JavaVM *)((*env)->reserved0);
	struct MethodInfo *method = (struct MethodInfo *)(*env)->GetStaticMethodID(env, clazz, ((struct MethodInfo *)methodID)->name, ((struct MethodInfo *)methodID)->type);
	struct MethodFrame *frame;
        struct ClassInfo *clInfo = (struct ClassInfo *)GetHeapAddress(*vm, (HEAPHANDLE)clazz);
	jbyte retVal = 0;

	if(!method) {
JA_DEBUGTRACE("jnienv.exception.114\n");
		RaiseException(env, "java/lang/NoSuchMethodException", NULL);
		return retVal;
	}
	frame = CreateNewFrame(env, method);
	if(!frame) {
JA_DEBUGTRACE("jnienv.exception.115\n");
		RaiseException(env, "java/lang/OutOfMemoryError", NULL);
		return retVal;
	}

        // Check if class needs to be initialized
        if(!(clInfo->status & CLASS_STATUS_INITIALIZED) && !InitializeClass(env, (HEAPHANDLE)clazz)) {
		RemoveFrame(env, frame);
		return retVal;
	}

	// Push all arguments on frame stack
	PushParametersV(env, method, frame, args, 0);

	// Run Method
	RunMethod(env, method, frame);
	retVal = frame->stack[--frame->stackPointer];
	RemoveFrame(env, frame);

	return retVal;
}

/**
 * This method runs a static method that returns a char.
 * The parameters are passed in the ellipse
 *
 * @param env (JNIEnv *) the environment
 * @param clazz (jclass) the class in question
 * @param methodID (jmethodID) the method to run
 * @param ... other parameters
 * @return a char (jchar)
 */
jchar J_CallStaticCharMethod(JNIEnv *env, jclass clazz, jmethodID methodID, ...) {
	va_list ap;
	jchar retVal = 0;

	va_start(ap, methodID);
	retVal = J_CallStaticCharMethodV(env, clazz, methodID, ap);
	va_end(ap);

	return retVal;
}

/**
 * This method runs a static method that returns a char.
 * The parameters are passed as an array of jvalues
 *
 * @param env (JNIEnv *) the environment
 * @param clazz (jclass) the class in question
 * @param methodID (jmethodID) the method to run
 * @param args (jvalue *) the parameters for the method
 * @return a char (jchar)
 */
jchar J_CallStaticCharMethodA(JNIEnv *env, jclass clazz, jmethodID methodID, jvalue *args) {
        JavaVM *vm = (JavaVM *)((*env)->reserved0);
	struct MethodInfo *method = (struct MethodInfo *)(*env)->GetStaticMethodID(env, clazz, ((struct MethodInfo *)methodID)->name, ((struct MethodInfo *)methodID)->type);
	struct MethodFrame *frame;
        struct ClassInfo *clInfo = (struct ClassInfo *)GetHeapAddress(*vm, (HEAPHANDLE)clazz);
	jchar retVal = 0;

	if(!method) {
JA_DEBUGTRACE("jnienv.exception.116\n");
		RaiseException(env, "java/lang/NoSuchMethodException", NULL);
		return retVal;
	}
	frame = CreateNewFrame(env, method);
	if(!frame) {
JA_DEBUGTRACE("jnienv.exception.117\n");
		RaiseException(env, "java/lang/OutOfMemoryError", NULL);
		return retVal;
	}

        // Check if class needs to be initialized
        if(!(clInfo->status & CLASS_STATUS_INITIALIZED) && !InitializeClass(env, (HEAPHANDLE)clazz)) {
		RemoveFrame(env, frame);
		return retVal;
	}

	// Push all arguments on frame stack
	PushParametersA(env, method, frame, args, 0);

	// Run Method
	RunMethod(env, method, frame);
	retVal = frame->stack[--frame->stackPointer];
	RemoveFrame(env, frame);

	return retVal;
}

/**
 * This method runs a static method that returns a char.
 * The parameters are passes as a va_list
 *
 * @param env (JNIEnv *) the environment
 * @param clazz (jclass) the class in question
 * @param methodID (jmethodID) the method to run
 * @param args (va_list) the parameters for the method
 * @return a char (jchar)
 */
jchar J_CallStaticCharMethodV(JNIEnv *env, jclass clazz, jmethodID methodID, va_list args) {
        JavaVM *vm = (JavaVM *)((*env)->reserved0);
	struct MethodInfo *method = (struct MethodInfo *)(*env)->GetStaticMethodID(env, clazz, ((struct MethodInfo *)methodID)->name, ((struct MethodInfo *)methodID)->type);
	struct MethodFrame *frame;
        struct ClassInfo *clInfo = (struct ClassInfo *)GetHeapAddress(*vm, (HEAPHANDLE)clazz);
	jchar retVal = 0;

	if(!method) {
JA_DEBUGTRACE("jnienv.exception.118\n");
		RaiseException(env, "java/lang/NoSuchMethodException", NULL);
		return retVal;
	}
	frame = CreateNewFrame(env, method);
	if(!frame) {
JA_DEBUGTRACE("jnienv.exception.119\n");
		RaiseException(env, "java/lang/OutOfMemoryError", NULL);
		return retVal;
	}

        // Check if class needs to be initialized
        if(!(clInfo->status & CLASS_STATUS_INITIALIZED) && !InitializeClass(env, (HEAPHANDLE)clazz)) {
		RemoveFrame(env, frame);
		return retVal;
	}

	// Push all arguments on frame stack
	PushParametersV(env, method, frame, args, 0);

	// Run Method
	RunMethod(env, method, frame);
	retVal = frame->stack[--frame->stackPointer];
	RemoveFrame(env, frame);

	return retVal;
}

/**
 * This method runs a static method that returns a short.
 * The parameters are passed in the ellipse
 *
 * @param env (JNIEnv *) the environment
 * @param clazz (jclass) the class in question
 * @param methodID (jmethodID) the method to run
 * @param ... other parameters
 * @return a short (jshort)
 */
jshort J_CallStaticShortMethod(JNIEnv *env, jclass clazz, jmethodID methodID, ...) {
	va_list ap;
	jshort retVal = 0;

	va_start(ap, methodID);
	retVal = J_CallStaticShortMethodV(env, clazz, methodID, ap);
	va_end(ap);

	return retVal;
}

/**
 * This method runs a static method that returns a short.
 * The parameters are passed as an array of jvalues
 *
 * @param env (JNIEnv *) the environment
 * @param clazz (jclass) the class in question
 * @param methodID (jmethodID) the method to run
 * @param args (jvalue *) the parameters for the method
 * @return a short (jshort)
 */
jshort J_CallStaticShortMethodA(JNIEnv *env, jclass clazz, jmethodID methodID, jvalue *args) {
        JavaVM *vm = (JavaVM *)((*env)->reserved0);
	struct MethodInfo *method = (struct MethodInfo *)(*env)->GetStaticMethodID(env, clazz, ((struct MethodInfo *)methodID)->name, ((struct MethodInfo *)methodID)->type);
	struct MethodFrame *frame;
        struct ClassInfo *clInfo = (struct ClassInfo *)GetHeapAddress(*vm, (HEAPHANDLE)clazz);
	jshort retVal = 0;

	if(!method) {
JA_DEBUGTRACE("jnienv.exception.120\n");
		RaiseException(env, "java/lang/NoSuchMethodException", NULL);
		return retVal;
	}
	frame = CreateNewFrame(env, method);
	if(!frame) {
JA_DEBUGTRACE("jnienv.exception.121\n");
		RaiseException(env, "java/lang/OutOfMemoryError", NULL);
		return retVal;
	}

        // Check if class needs to be initialized
        if(!(clInfo->status & CLASS_STATUS_INITIALIZED) && !InitializeClass(env, (HEAPHANDLE)clazz)) {
		RemoveFrame(env, frame);
		return retVal;
	}

	// Push all arguments on frame stack
	PushParametersA(env, method, frame, args, 0);

	// Run Method
	RunMethod(env, method, frame);
	retVal = frame->stack[--frame->stackPointer];
	RemoveFrame(env, frame);

	return retVal;
}

/**
 * This method runs a static method that returns a short.
 * The parameters are passes as a va_list
 *
 * @param env (JNIEnv *) the environment
 * @param clazz (jclass) the class in question
 * @param methodID (jmethodID) the method to run
 * @param args (va_list) the parameters for the method
 * @return a short (jshort)
 */
jshort J_CallStaticShortMethodV(JNIEnv *env, jclass clazz, jmethodID methodID, va_list args) {
        JavaVM *vm = (JavaVM *)((*env)->reserved0);
	struct MethodInfo *method = (struct MethodInfo *)(*env)->GetStaticMethodID(env, clazz, ((struct MethodInfo *)methodID)->name, ((struct MethodInfo *)methodID)->type);
	struct MethodFrame *frame;
        struct ClassInfo *clInfo = (struct ClassInfo *)GetHeapAddress(*vm, (HEAPHANDLE)clazz);
	jshort retVal = 0;

	if(!method) {
JA_DEBUGTRACE("jnienv.exception.122\n");
		RaiseException(env, "java/lang/NoSuchMethodException", NULL);
		return retVal;
	}
	frame = CreateNewFrame(env, method);
	if(!frame) {
JA_DEBUGTRACE("jnienv.exception.123\n");
		RaiseException(env, "java/lang/OutOfMemoryError", NULL);
		return retVal;
	}

        // Check if class needs to be initialized
        if(!(clInfo->status & CLASS_STATUS_INITIALIZED) && !InitializeClass(env, (HEAPHANDLE)clazz)) {
		RemoveFrame(env, frame);
		return retVal;
	}

	// Push all arguments on frame stack
	PushParametersV(env, method, frame, args, 0);

	// Run Method
	RunMethod(env, method, frame);
	retVal = frame->stack[--frame->stackPointer];
	RemoveFrame(env, frame);

	return retVal;
}

/**
 * This method runs a static method that returns a int.
 * The parameters are passed in the ellipse
 *
 * @param env (JNIEnv *) the environment
 * @param clazz (jclass) the class in question
 * @param methodID (jmethodID) the method to run
 * @param ... other parameters
 * @return a int (jint)
 */
jint J_CallStaticIntMethod(JNIEnv *env, jclass clazz, jmethodID methodID, ...) {
	va_list ap;
	jint retVal = 0;

	va_start(ap, methodID);
	retVal = J_CallStaticIntMethodV(env, clazz, methodID, ap);
	va_end(ap);

	return retVal;
}

/**
 * This method runs a static method that returns an int .
 * The parameters are passed as an array of jvalues
 *
 * @param env (JNIEnv *) the environment
 * @param clazz (jclass) the class in question
 * @param methodID (jmethodID) the method to run
 * @param args (jvalue *) the parameters for the method
 * @return an int (jint)
 */
jint J_CallStaticIntMethodA(JNIEnv *env, jclass clazz, jmethodID methodID, jvalue *args) {
        JavaVM *vm = (JavaVM *)((*env)->reserved0);
	struct MethodInfo *method = (struct MethodInfo *)(*env)->GetStaticMethodID(env, clazz, ((struct MethodInfo *)methodID)->name, ((struct MethodInfo *)methodID)->type);
	struct MethodFrame *frame;
        struct ClassInfo *clInfo = (struct ClassInfo *)GetHeapAddress(*vm, (HEAPHANDLE)clazz);
	jint retVal = 0;

	if(!method) {
JA_DEBUGTRACE("jnienv.exception.124\n");
		RaiseException(env, "java/lang/NoSuchMethodException", NULL);
		return retVal;
	}
	frame = CreateNewFrame(env, method);
	if(!frame) {
JA_DEBUGTRACE("jnienv.exception.125\n");
		RaiseException(env, "java/lang/OutOfMemoryError", NULL);
		return retVal;
	}

        // Check if class needs to be initialized
        if(!(clInfo->status & CLASS_STATUS_INITIALIZED) && !InitializeClass(env, (HEAPHANDLE)clazz)) {
		RemoveFrame(env, frame);
		return retVal;
	}

	// Push all arguments on frame stack
	PushParametersA(env, method, frame, args, 0);

	// Run Method
	RunMethod(env, method, frame);
	retVal = frame->stack[--frame->stackPointer];
	RemoveFrame(env, frame);

	return retVal;
}

/**
 * This method runs a static method that returns an int.
 * The parameters are passes as a va_list
 *
 * @param env (JNIEnv *) the environment
 * @param clazz (jclass) the class in question
 * @param methodID (jmethodID) the method to run
 * @param args (va_list) the parameters for the method
 * @return a int (jint)
 */
jint J_CallStaticIntMethodV(JNIEnv *env, jclass clazz, jmethodID methodID, va_list args) {
        JavaVM *vm = (JavaVM *)((*env)->reserved0);
	struct MethodInfo *method = (struct MethodInfo *)(*env)->GetStaticMethodID(env, clazz, ((struct MethodInfo *)methodID)->name, ((struct MethodInfo *)methodID)->type);
	struct MethodFrame *frame;
        struct ClassInfo *clInfo = (struct ClassInfo *)GetHeapAddress(*vm, (HEAPHANDLE)clazz);
	jint retVal = 0;

	if(!method) {
JA_DEBUGTRACE("jnienv.exception.126\n");
		RaiseException(env, "java/lang/NoSuchMethodException", NULL);
		return retVal;
	}
	frame = CreateNewFrame(env, method);
	if(!frame) {
JA_DEBUGTRACE("jnienv.exception.127\n");
		RaiseException(env, "java/lang/OutOfMemoryError", NULL);
		return retVal;
	}

        // Check if class needs to be initialized
        if(!(clInfo->status & CLASS_STATUS_INITIALIZED) && !InitializeClass(env, (HEAPHANDLE)clazz)) {
		RemoveFrame(env, frame);
		return retVal;
	}

	// Push all arguments on frame stack
	PushParametersV(env, method, frame, args, 0);

	// Run Method
	RunMethod(env, method, frame);
	retVal = frame->stack[--frame->stackPointer];
	RemoveFrame(env, frame);

	return retVal;
}

/**
 * This method runs a static method that returns a long.
 * The parameters are passed in the ellipse
 *
 * @param env (JNIEnv *) the environment
 * @param clazz (jclass) the class in question
 * @param methodID (jmethodID) the method to run
 * @param ... other parameters
 * @return a long (jlong)
 */
jlong J_CallStaticLongMethod(JNIEnv *env, jclass clazz, jmethodID methodID, ...) {
	va_list ap;
	jlong retVal = 0;

	va_start(ap, methodID);
	retVal = J_CallStaticLongMethodV(env, clazz, methodID, ap);
	va_end(ap);

	return retVal;
}

/**
 * This method runs a static method that returns a long.
 * The parameters are passed as an array of jvalues
 *
 * @param env (JNIEnv *) the environment
 * @param clazz (jclass) the class in question
 * @param methodID (jmethodID) the method to run
 * @param args (jvalue *) the parameters for the method
 * @return a long (jlong)
 */
jlong J_CallStaticLongMethodA(JNIEnv *env, jclass clazz, jmethodID methodID, jvalue *args) {
        JavaVM *vm = (JavaVM *)((*env)->reserved0);
	struct MethodInfo *method = (struct MethodInfo *)(*env)->GetStaticMethodID(env, clazz, ((struct MethodInfo *)methodID)->name, ((struct MethodInfo *)methodID)->type);
	struct MethodFrame *frame;
        struct ClassInfo *clInfo = (struct ClassInfo *)GetHeapAddress(*vm, (HEAPHANDLE)clazz);
	jlong retVal = 0;

	if(!method) {
JA_DEBUGTRACE("jnienv.exception.128\n");
		RaiseException(env, "java/lang/NoSuchMethodException", NULL);
		return retVal;
	}
	frame = CreateNewFrame(env, method);
	if(!frame) {
JA_DEBUGTRACE("jnienv.exception.129\n");
		RaiseException(env, "java/lang/OutOfMemoryError", NULL);
		return retVal;
	}

        // Check if class needs to be initialized
        if(!(clInfo->status & CLASS_STATUS_INITIALIZED) && !InitializeClass(env, (HEAPHANDLE)clazz)) {
		RemoveFrame(env, frame);
		return retVal;
	}

	// Push all arguments on frame stack
	PushParametersA(env, method, frame, args, 0);

	// Run Method
	RunMethod(env, method, frame);
	retVal = ((jlong *)&(frame->stack[frame->stackPointer-2]))[0];
	RemoveFrame(env, frame);

	return retVal;
}

/**
 * This method runs a static method that returns a long.
 * The parameters are passes as a va_list
 *
 * @param env (JNIEnv *) the environment
 * @param clazz (jclass) the class in question
 * @param methodID (jmethodID) the method to run
 * @param args (va_list) the parameters for the method
 * @return a long (jlong)
 */
jlong J_CallStaticLongMethodV(JNIEnv *env, jclass clazz, jmethodID methodID, va_list args) {
        JavaVM *vm = (JavaVM *)((*env)->reserved0);
	struct MethodInfo *method = (struct MethodInfo *)(*env)->GetStaticMethodID(env, clazz, ((struct MethodInfo *)methodID)->name, ((struct MethodInfo *)methodID)->type);
	struct MethodFrame *frame;
        struct ClassInfo *clInfo = (struct ClassInfo *)GetHeapAddress(*vm, (HEAPHANDLE)clazz);
	jlong retVal = 0;

	if(!method) {
JA_DEBUGTRACE("jnienv.exception.130\n");
		RaiseException(env, "java/lang/NoSuchMethodException", NULL);
		return retVal;
	}
	frame = CreateNewFrame(env, method);
	if(!frame) {
JA_DEBUGTRACE("jnienv.exception.131\n");
		RaiseException(env, "java/lang/OutOfMemoryError", NULL);
		return retVal;
	}

        // Check if class needs to be initialized
        if(!(clInfo->status & CLASS_STATUS_INITIALIZED) && !InitializeClass(env, (HEAPHANDLE)clazz)) {
		RemoveFrame(env, frame);
		return retVal;
	}

	// Push all arguments on frame stack
	PushParametersV(env, method, frame, args, 0);

	// Run Method
	RunMethod(env, method, frame);
	retVal = ((jlong *)&(frame->stack[frame->stackPointer-2]))[0];
	RemoveFrame(env, frame);

	return retVal;
}

/**
 * This method runs a static method that returns a float.
 * The parameters are passed in the ellipse
 *
 * @param env (JNIEnv *) the environment
 * @param clazz (jclass) the class in question
 * @param methodID (jmethodID) the method to run
 * @param ... other parameters
 * @return a float (jfloat)
 */
jfloat J_CallStaticFloatMethod(JNIEnv *env, jclass clazz, jmethodID methodID, ...) {
	va_list ap;
	jfloat retVal = 0.0;

	va_start(ap, methodID);
	retVal = J_CallStaticFloatMethodV(env, clazz, methodID, ap);
	va_end(ap);

	return retVal;
}

/**
 * This method runs a static method that returns a float.
 * The parameters are passed as an array of jvalues
 *
 * @param env (JNIEnv *) the environment
 * @param clazz (jclass) the class in question
 * @param methodID (jmethodID) the method to run
 * @param args (jvalue *) the parameters for the method
 * @return a float (jfloat)
 */
jfloat J_CallStaticFloatMethodA(JNIEnv *env, jclass clazz, jmethodID methodID, jvalue *args) {
        JavaVM *vm = (JavaVM *)((*env)->reserved0);
	struct MethodInfo *method = (struct MethodInfo *)(*env)->GetStaticMethodID(env, clazz, ((struct MethodInfo *)methodID)->name, ((struct MethodInfo *)methodID)->type);
	struct MethodFrame *frame;
        struct ClassInfo *clInfo = (struct ClassInfo *)GetHeapAddress(*vm, (HEAPHANDLE)clazz);
	jfloat retVal = 0.0;

	if(!method) {
JA_DEBUGTRACE("jnienv.exception.132\n");
		RaiseException(env, "java/lang/NoSuchMethodException", NULL);
		return retVal;
	}
	frame = CreateNewFrame(env, method);
	if(!frame) {
JA_DEBUGTRACE("jnienv.exception.133\n");
		RaiseException(env, "java/lang/OutOfMemoryError", NULL);
		return retVal;
	}

        // Check if class needs to be initialized
        if(!(clInfo->status & CLASS_STATUS_INITIALIZED) && !InitializeClass(env, (HEAPHANDLE)clazz)) {
		RemoveFrame(env, frame);
		return retVal;
	}

	// Push all arguments on frame stack
	PushParametersA(env, method, frame, args, 0);

	// Run Method
	RunMethod(env, method, frame);
	retVal = ((jfloat *)&(frame->stack[--frame->stackPointer]))[0];
	RemoveFrame(env, frame);

	return retVal;
}

/**
 * This method runs a static method that returns a float.
 * The parameters are passes as a va_list
 *
 * @param env (JNIEnv *) the environment
 * @param clazz (jclass) the class in question
 * @param methodID (jmethodID) the method to run
 * @param args (va_list) the parameters for the method
 * @return a float (jfloat)
 */
jfloat J_CallStaticFloatMethodV(JNIEnv *env, jclass clazz, jmethodID methodID, va_list args) {
        JavaVM *vm = (JavaVM *)((*env)->reserved0);
	struct MethodInfo *method = (struct MethodInfo *)(*env)->GetStaticMethodID(env, clazz, ((struct MethodInfo *)methodID)->name, ((struct MethodInfo *)methodID)->type);
	struct MethodFrame *frame;
        struct ClassInfo *clInfo = (struct ClassInfo *)GetHeapAddress(*vm, (HEAPHANDLE)clazz);
	jfloat retVal = 0.0;

	if(!method) {
JA_DEBUGTRACE("jnienv.exception.134\n");
		RaiseException(env, "java/lang/NoSuchMethodException", NULL);
		return retVal;
	}
	frame = CreateNewFrame(env, method);
	if(!frame) {
JA_DEBUGTRACE("jnienv.exception.135\n");
		RaiseException(env, "java/lang/OutOfMemoryError", NULL);
		return retVal;
	}

        // Check if class needs to be initialized
        if(!(clInfo->status & CLASS_STATUS_INITIALIZED) && !InitializeClass(env, (HEAPHANDLE)clazz)) {
		RemoveFrame(env, frame);
		return retVal;
	}

	// Push all arguments on frame stack
	PushParametersV(env, method, frame, args, 0);

	// Run Method
	RunMethod(env, method, frame);
	retVal = ((jfloat *)&(frame->stack[--frame->stackPointer]))[0];
	RemoveFrame(env, frame);

	return retVal;
}

/**
 * This method runs a static method that returns a double.
 * The parameters are passed in the ellipse
 *
 * @param env (JNIEnv *) the environment
 * @param clazz (jclass) the class in question
 * @param methodID (jmethodID) the method to run
 * @param ... other parameters
 * @return a double (jdouble)
 */
jdouble J_CallStaticDoubleMethod(JNIEnv *env, jclass clazz, jmethodID methodID, ...) {
	va_list ap;
	jdouble retVal = 0.0;

	va_start(ap, methodID);
	retVal = J_CallStaticDoubleMethodV(env, clazz, methodID, ap);
	va_end(ap);

	return retVal;
}

/**
 * This method runs a static method that returns a double.
 * The parameters are passed as an array of jvalues
 *
 * @param env (JNIEnv *) the environment
 * @param clazz (jclass) the class in question
 * @param methodID (jmethodID) the method to run
 * @param args (jvalue *) the parameters for the method
 * @return a double (jdouble)
 */
jdouble J_CallStaticDoubleMethodA(JNIEnv *env, jclass clazz, jmethodID methodID, jvalue *args) {
        JavaVM *vm = (JavaVM *)((*env)->reserved0);
	struct MethodInfo *method = (struct MethodInfo *)(*env)->GetStaticMethodID(env, clazz, ((struct MethodInfo *)methodID)->name, ((struct MethodInfo *)methodID)->type);
	struct MethodFrame *frame;
        struct ClassInfo *clInfo = (struct ClassInfo *)GetHeapAddress(*vm, (HEAPHANDLE)clazz);
	jdouble retVal = 0.0;

	if(!method) {
JA_DEBUGTRACE("jnienv.exception.136\n");
		RaiseException(env, "java/lang/NoSuchMethodException", NULL);
		return retVal;
	}
	frame = CreateNewFrame(env, method);
	if(!frame) {
JA_DEBUGTRACE("jnienv.exception.137\n");
		RaiseException(env, "java/lang/OutOfMemoryError", NULL);
		return retVal;
	}

        // Check if class needs to be initialized
        if(!(clInfo->status & CLASS_STATUS_INITIALIZED) && !InitializeClass(env, (HEAPHANDLE)clazz)) {
		RemoveFrame(env, frame);
		return retVal;
	}

	// Push all arguments on frame stack
	PushParametersA(env, method, frame, args, 0);

	// Run Method
	RunMethod(env, method, frame);
	retVal = ((jdouble *)&(frame->stack[frame->stackPointer-2]))[0];
	RemoveFrame(env, frame);

	return retVal;
}

/**
 * This method runs a static method that returns a double.
 * The parameters are passes as a va_list
 *
 * @param env (JNIEnv *) the environment
 * @param clazz (jclass) the class in question
 * @param methodID (jmethodID) the method to run
 * @param args (va_list) the parameters for the method
 * @return a double (jdouble)
 */
jdouble J_CallStaticDoubleMethodV(JNIEnv *env, jclass clazz, jmethodID methodID, va_list args) {
        JavaVM *vm = (JavaVM *)((*env)->reserved0);
	struct MethodInfo *method = (struct MethodInfo *)(*env)->GetStaticMethodID(env, clazz, ((struct MethodInfo *)methodID)->name, ((struct MethodInfo *)methodID)->type);
	struct MethodFrame *frame;
        struct ClassInfo *clInfo = (struct ClassInfo *)GetHeapAddress(*vm, (HEAPHANDLE)clazz);
	jdouble retVal = 0.0;

	if(!method) {
JA_DEBUGTRACE("jnienv.exception.138\n");
		RaiseException(env, "java/lang/NoS      uchMethodException", NULL);
		return retVal;
	}
	frame = CreateNewFrame(env, method);
	if(!frame) {
JA_DEBUGTRACE("jnienv.exception.139\n");
		RaiseException(env, "java/lang/OutOfMemoryError", NULL);
		return retVal;
	}

        // Check if class needs to be initialized
        if(!(clInfo->status & CLASS_STATUS_INITIALIZED) && !InitializeClass(env, (HEAPHANDLE)clazz)) {
		RemoveFrame(env, frame);
		return retVal;
	}

	// Push all arguments on frame stack
	PushParametersV(env, method, frame, args, 0);

	// Run Method
	RunMethod(env, method, frame);
	retVal = ((jdouble *)&(frame->stack[frame->stackPointer-2]))[0];
	RemoveFrame(env, frame);

	return retVal;
}

/************************************************************************
 *
 *  SSSS TTTTT RRRR  III N   N  GGGG  OOO  PPPP   SSSS
 * S       T   R   R  I  NN  N G     O   O P   P S
 *  SSS    T   RRRR   I  N N N G  GG O   O PPPP   SSS
 *     S   T   R   R  I  N  NN G   G O   O P         S
 * SSSS    T   R   R III N   N  GGGG  OOO  P     SSSS
 *
 ***********************************************************************/

/**
 * This method generates a new String Object off an array of java chars.
 *
 * @param env (JNIEnv *) the environment
 * @param unicodeChars (const jchar *) the char content
 * @param len (jsize) the length of the string
 * @return the new string object (jstring)
 */
#ifndef JAMIGA_JDK17	/* (java17/strings.c) */
static jobject NewStringObject(JNIEnv *env, jsize len, jcharArray *arrOut);

jstring J_NewString(JNIEnv *env, const jchar *unicodeChars, jsize len) {
	jcharArray arr;
	jobject retVal = NewStringObject(env, len, &arr);

	if(!retVal) return NULL;
	if(len > 0) (*env)->SetCharArrayRegion(env, arr, 0, len, (jchar *)unicodeChars);
	return retVal;
}

/*
 * java.lang.String (GNU Classpath) keeps its characters in the fields
 * value (char[]), offset and count. The string functions read them
 * directly: calling toCharArray() made a new array for every call, cost a
 * Java call each time and left the array locked (ReleaseStringChars got a
 * different copy), so every drawString() leaked two arrays.
 */
static jfieldID strValueID = 0, strOffsetID = 0, strCountID = 0;

static int StringFieldIDs(JNIEnv *env, jstring string) {
	jclass clazz;
	if(strCountID) return 1;
	clazz = (*env)->GetObjectClass(env, string);
	if(!clazz) return 0;
	strValueID = (*env)->GetFieldID(env, clazz, "value", "[C");
	strOffsetID = (*env)->GetFieldID(env, clazz, "offset", "I");
	strCountID = (*env)->GetFieldID(env, clazz, "count", "I");
	if(!strValueID || !strOffsetID || !strCountID) {
		Printf("JAmiga: java.lang.String has no value/offset/count fields\n");
		strValueID = strOffsetID = strCountID = 0;
		return 0;
	}
	return 1;
}

/*
 * Makes a String of len characters (all 0) the way the String(char[])
 * constructor would: value = a new char[len], offset 0, count len. The
 * fields are set from C instead of running the constructor, which copied
 * the array once more. The array is returned in *arrOut for filling.
 */
static jobject NewStringObject(JNIEnv *env, jsize len, jcharArray *arrOut) {
	static jclass strCls = NULL;
	jobject retVal;
	jcharArray arr;

	if(!strCls) strCls = (*env)->FindClass(env, "java/lang/String");
	retVal = strCls ? (*env)->AllocObject(env, strCls) : NULL;
	if(!retVal || !StringFieldIDs(env, retVal)) return NULL;
	// a GC root while the array is made (NewCharArray may run the GC)
	Forbid();
	((struct JavaHeapEntry *)retVal)->status |= MEM_STATUS_ALWAYSREACHED;
	Permit();
	arr = (*env)->NewCharArray(env, len);
	Forbid();
	((struct JavaHeapEntry *)retVal)->status &= ~MEM_STATUS_ALWAYSREACHED;
	Permit();
	if(!arr) {
JA_DEBUGTRACE("jnienv.exception.148\n");
		RaiseException(env, "java/lang/OutOfMemoryError", NULL);
		return NULL;
	}
	(*env)->SetObjectField(env, retVal, strValueID, arr);
	(*env)->SetIntField(env, retVal, strOffsetID, 0);
	(*env)->SetIntField(env, retVal, strCountID, len);
	*arrOut = arr;
	return retVal;
}

/**
 * This method returns the length of a string
 *
 * @param env (JNIEnv *) the environment
 * @param string (jstring) the string
 * @return the number of characters (jsize)
 */
jsize J_GetStringLength(JNIEnv *env, jstring string) {
	if(!string) {
JA_DEBUGTRACE("jnienv.exception.140\n");
		RaiseException(env, "java/lang/NullPointerException", NULL);
		return 0;
	}
	if(!StringFieldIDs(env, string)) return 0;
	return (*env)->GetIntField(env, string, strCountID);
}

static const jchar emptyChars[1] = { 0 };

/**
 * This method returns the content of the string as an array of chars
 * (not copied: the string's own array is locked until
 * ReleaseStringChars).
 *
 * @param env (JNIEnv *) the environment
 * @param string (jstring) the string object
 * @param isCopy (jboolean *) a flag
 * @return the string content (const jchar *)
 */
const jchar *J_GetStringChars(JNIEnv *env, jstring string, jboolean *isCopy) {
	JavaVM *vm = (JavaVM *)(*env)->reserved0;
	jobject arr;
	struct ArrayObjectInfo *arrObjInf = NULL;

	if(isCopy) *isCopy = JNI_FALSE;
	if(!string) {
JA_DEBUGTRACE("jnienv.exception.141\n");
		RaiseException(env, "java/lang/NullPointerException", NULL);
		return NULL;
	}
	if(!StringFieldIDs(env, string)) return NULL;
	arr = (*env)->GetObjectField(env, string, strValueID);
	if(!arr) return emptyChars;

	arrObjInf = (struct ArrayObjectInfo *)LockHeapMem(*vm, (HEAPHANDLE)arr);
	if(!arrObjInf) {
JA_DEBUGTRACE("jnienv.exception.143\n");
		RaiseException(env, "java/lang/NullPointerException", NULL);
		return NULL;
	}

	return ((jchar *)((int)arrObjInf + sizeof(struct ArrayObjectInfo))) + (*env)->GetIntField(env, string, strOffsetID);
}

/**
 * This method releases any locked array from a GetStringChars request
 *
 * @param env (JNIEnv *) the environment
 * @param string (jstring) the string
 * @param chars (const jchar *) the char array that can be released
 */
void J_ReleaseStringChars(JNIEnv *env, jstring string, const jchar *chars) {
	JavaVM *vm = (JavaVM *)(*env)->reserved0;
	jobject arr;

	if(!string || !chars || chars == emptyChars || !strValueID) return;
	arr = (*env)->GetObjectField(env, string, strValueID);
	if(arr) UnlockHeapMem(*vm, (HEAPHANDLE)arr);
}

/**
 * This method creates a new string off a UTF8 encoded array
 *
 * @param env (JNIEnv *) the environment
 * @param bytes (const char *) the null-terminated UTF8 String
 * @return the string object (jstring)
 */
jstring J_NewStringUTF(JNIEnv *env, const char *bytes) {
	JavaVM *vm = (JavaVM *)(*env)->reserved0;
	const unsigned char *buf = (const unsigned char *)bytes;
	int javaStrLen = 0;
	jcharArray arr;
	jobject retVal;
	struct ArrayObjectInfo *arrInf;
	jchar *dst;

	// First, calculate string length for java string
	while(*buf) {
		if((*buf & 0xF0) == 0xE0) buf+=3;	// step over two
		else if((*buf & 0xE0) == 0xC0) buf+=2;	// step over one
		else buf++;
		javaStrLen++;
	}

	retVal = NewStringObject(env, javaStrLen, &arr);
	if(!retVal) return NULL;

	// Fill the array directly (it used to be one SetCharArrayRegion()
	// call per character and a Java constructor that copied it again)
	arrInf = (struct ArrayObjectInfo *)LockHeapMem(*vm, (HEAPHANDLE)arr);
	if(!arrInf) return NULL;
	dst = (jchar *)((int)arrInf + sizeof(struct ArrayObjectInfo));
	buf = (const unsigned char *)bytes;
	while(*buf) {
		if((*buf & 0xF0) == 0xE0) {
			*dst++ = (((unsigned short)(buf[0] & 0xF))<<12) + (((unsigned short)(buf[1] & 0x3F))<<6) + (((unsigned short)(buf[2] & 0x3F)));
			buf+=3;
		}
		else if((*buf & 0xE0) == 0xC0) {
			*dst++ = (((unsigned short)(buf[0] & 0x1F))<<6) + (((unsigned short)(buf[1] & 0x3F)));
			buf+=2;
		}
		else {
			*dst++ = (unsigned short)*buf;
			buf++;
		}
	}
	UnlockHeapMem(*vm, (HEAPHANDLE)arr);

	return retVal;
}

#endif

/**
 * This method returns the length that will be required when encoding a
 * String as UTF8.
 *
 * @param env (JNIEnv *) the environment
 * @param string (jstring) the string
 * @return the utf8-size required (jsize)
 */
jsize J_GetStringUTFLength(JNIEnv *env, jstring string) {
	const jchar *content = (*env)->GetStringChars(env, string, NULL);
	int javaLen = (*env)->GetStringLength(env, string);
	int i;
	int counter = 0;

	if(content) {
		for(i=0; i<javaLen; i++) {
			if((content[i] == 0) || (((content[i] >= 0x0080) && (content[i] <= 0x07FF))))
				counter += 2;
			else if(content[i] >= 0x0800)
				counter += 3;
			else
				counter ++;
		}
	}

	(*env)->ReleaseStringChars(env, string, content);

	return counter;
}

/**
 * This method returns the content of a string encoded as an array of
 * 8bit chars using UTF8.
 *
 * @param env (JNIEnv *) the environment
 * @param string (jstring) the string
 * @param isCopy (jboolean *) a copy flag
 * @return a link to the char array (const char *)
 */
const char *J_GetStringUTFChars(JNIEnv *env, jstring string, jboolean *isCopy) {
	int utfLen = (*env)->GetStringUTFLength(env, string);
	int javaLen = (*env)->GetStringLength(env, string);
	char *retVal = NULL;
	const jchar *content = (*env)->GetStringChars(env, string, NULL);
	int i;
	int pos=0;

	// Reserve from "regular" memory !!!!
	retVal = OSAllocMemory(utfLen+1);
	if(retVal) {
		// Fill content
		for(i=0; i<javaLen; i++) {
			if(content[i] >= 0x0800) {
				retVal[pos++] = ((content[i]>>12) & 0x0F) | 0xE0;
				retVal[pos++] = ((content[i]>>6) & 0x3F) | 0x80;
				retVal[pos++] = (content[i] & 0x3F) | 0x80;
			}
			else if((content[i] == 0) || ((content[i] >= 0x0080) && (content[i] <= 0x07FF))){
				retVal[pos++] = ((content[i]>>6) &0x1F) | 0xC0;
				retVal[pos++] = (content[i] & 0x3F) | 0x80;
			}
			else {
				retVal[pos++] = (unsigned char)content[i];
			}
		}
                retVal[pos++] = 0;
	}

	(*env)->ReleaseStringChars(env, string, content);
	return retVal;
}

/**
 * This method releases anything related to a previous GetStringUTFChars
 * call.
 *
 * @param env (JNIEnv *) the environment
 * @param string (jstring) the string
 * @param utf (const char *) the string link
 */
void J_ReleaseStringUTFChars(JNIEnv *env, jstring string, const char *utf) {
	OSFreeMemory((void *)utf);
}

/************************************************************************
 *
 *  AAA  RRRR  RRRR   AAA  Y   Y  OOO  PPPP   SSSS
 * A   A R   R R   R A   A Y   Y O   O P   P S
 * AAAAA RRRR  RRRR  AAAAA  Y Y  O   O PPPP   SSS
 * A   A R   R R   R A   A   Y   O   O P         S
 * A   A R   R R   R A   A   Y    OOO  P     SSSS
 *
 ***********************************************************************/

/**
 * This method returns the length of an array
 *
 * @param env (JNIEnv *) the environment
 * @param array (jarray) the array
 * @return the size of the array (jsize)
 */
jsize J_GetArrayLength(JNIEnv *env, jarray array) {
	JavaVM *vm = (JavaVM *)(*env)->reserved0;
	struct ArrayObjectInfo *objInf = (struct ArrayObjectInfo *)LockHeapMem(*vm, (HEAPHANDLE)array);
	jsize retVal = 0;

	if(!objInf) {
JA_DEBUGTRACE("jnienv.exception.149\n");
		RaiseException(env, "java/lang/NullPointerException", NULL);
		return retVal;
	}

	retVal = objInf->arrayLength;
//        printf("Obtaining array length of: %i\n", retVal);
	UnlockHeapMem(*vm, (HEAPHANDLE)array);

	return retVal;
}

/**
 * This method creates a new object array with a given size and fills
 * all entries with a certain preset
 *
 * @param env (JNIEnv *) the environment
 * @param length (jsize) the length of the array
 * @param elementClass (jclass)
 * @param initialElement (jobject) the initializer
 * @return the object array (jobjectArray)
 */
jobjectArray J_NewObjectArray(JNIEnv *env, jsize length, jclass elementClass, jobject initialElement) {
	JavaVM *vm = (JavaVM *)(*env)->reserved0;
	jclass clazz;
	struct ClassInfo *clInfo = (struct ClassInfo *)GetHeapAddress(*vm, (HEAPHANDLE)elementClass);
	struct ClassInfo *arrInfo;
	HEAPHANDLE h;
	int i, n;
	jobject *buf2;
	char nameBuf[260];

	if(!clInfo) return NULL;
	if(length < 0) {
		RaiseNumber(env, "java/lang/NegativeArraySizeException", length);
		return NULL;
	}
	clazz = (jclass)clInfo->arrayClass;
	if(!clazz) {
		// Array class name: "[" + "[I" for arrays, "[Lname;" for classes
		// (FindClass keeps its own copy of the name of a new array class)
		n = strlen(clInfo->className);
		if(n + 4 > (int)sizeof(nameBuf)) return NULL;
		if(clInfo->className[0] == '[') {
			nameBuf[0] = '[';
			strcpy(nameBuf + 1, clInfo->className);
		}
		else {
			nameBuf[0] = '['; nameBuf[1] = 'L';
			strcpy(nameBuf + 2, clInfo->className);
			nameBuf[n + 2] = ';'; nameBuf[n + 3] = 0;
		}
		clazz = JaFindClass(env, clInfo->loader, nameBuf);
		if(!clazz) return NULL;
		arrInfo = (struct ClassInfo *)GetHeapAddress(*vm, (HEAPHANDLE)clazz);
		Forbid();
		if(arrInfo->elementClass && arrInfo->elementClass != (HEAPHANDLE)elementClass) arrInfo->elementsMixed = 1;
		arrInfo->elementClass = arrInfo->elementsMixed ? NULL : (HEAPHANDLE)elementClass;
		// (Object is the only class without a superclass)
		arrInfo->storeAny = !arrInfo->elementClass || !clInfo->superClass;
		Permit();
		clInfo->arrayClass = (HEAPHANDLE)clazz;
	}

	h = NewArrayObject(vm, (HEAPHANDLE)clazz, length, 2, 0);
	if(!h) return NULL;

	// Initialize array elements (null: OSAllocMemory() clears the memory)
	if(initialElement) {
		buf2 = (jobject *)((int)GetHeapAddress(*vm, h) + sizeof(struct ArrayObjectInfo));
		for(i=0; i<length; buf2[i++] = initialElement);
	}

	return h;
}

/**
 * This method returns an element at a certain position in an object array
 *
 * @param env (JNIEnv *) the environment
 * @param array (jobjectArray) the array
 * @param index (jsize) the element number
 * @return the element (jobject)
 */
jobject J_GetObjectArrayElement(JNIEnv *env, jobjectArray array, jsize index) {
	JavaVM *vm = (JavaVM *)(*env)->reserved0;
	struct ArrayObjectInfo *objInf = (struct ArrayObjectInfo *)LockHeapMem(*vm, (HEAPHANDLE)array);
	jobject retVal = NULL;

	if(!objInf) {
JA_DEBUGTRACE("jnienv.exception.150\n");
		RaiseException(env, "java/lang/NullPointerException", NULL);
		return retVal;
	}

	if((index < 0) || (index >= objInf->arrayLength)) {
JA_DEBUGTRACE("jnienv.exception.151\n");
		RaiseNumber(env, "java/lang/ArrayIndexOutOfBoundsException", index);
		return retVal;
	}

	// Return array element
	retVal = ((jobject *)((int)objInf + sizeof(struct ArrayObjectInfo)))[index];
	UnlockHeapMem(*vm, array);

	return retVal;
}

/**
 * This method sets the value of an object array at a given index
 *
 * @param env (JNIEnv *) the environment
 * @param array (jobjectArray) the array
 * @param index (jsize) the index in the array
 * @param value (jobject) the new value
 */
void J_SetObjectArrayElement(JNIEnv *env, jobjectArray array, jsize index, jobject value) {
	JavaVM *vm = (JavaVM *)(*env)->reserved0;
	struct ArrayObjectInfo *objInf = (struct ArrayObjectInfo *)LockHeapMem(*vm, (HEAPHANDLE)array);

	if(!objInf) {
		RaiseException(env, "java/lang/NullPointerException", NULL);
		return;
	}

	if((index < 0) || (index >= objInf->arrayLength)) {
		RaiseNumber(env, "java/lang/ArrayIndexOutOfBoundsException", index);
		UnlockHeapMem(*vm, array);
		return;
	}
	// Check if class is assignable (null always is)
	if(!JaCanStore(env, objInf, (HEAPHANDLE)value)) {
		UnlockHeapMem(*vm, array);
		return;
	}
	// Set array element
	((jobject *)((int)objInf + sizeof(struct ArrayObjectInfo)))[index] = value;
	UnlockHeapMem(*vm, array);
}

/*
 * Arrays of primitive types by the type code of the newarray byte code
 * (T_BOOLEAN ... T_LONG). The class is looked up only once.
 */
struct PrimitiveArray primitiveArrays[T_LONG + 1] = {
	{ NULL, NULL, 0, 0 }, { NULL, NULL, 0, 0 }, { NULL, NULL, 0, 0 }, { NULL, NULL, 0, 0 },
	{ "[Z", NULL, ARRAY_TYPE_BOOLEAN, 0 },
	{ "[C", NULL, ARRAY_TYPE_CHAR, 1 },
	{ "[F", NULL, ARRAY_TYPE_FLOAT, 2 },
	{ "[D", NULL, ARRAY_TYPE_DOUBLE, 3 },
	{ "[B", NULL, ARRAY_TYPE_BYTE, 0 },
	{ "[S", NULL, ARRAY_TYPE_SHORT, 1 },
	{ "[I", NULL, ARRAY_TYPE_INT, 2 },
	{ "[J", NULL, ARRAY_TYPE_LONG, 3 },
};

/**
 * Creates an array of any type with all elements zero
 *
 * @param vm (JavaVM *) the virtual machine
 * @param clazz (HEAPHANDLE) the class of the array
 * @param length (jsize) the number of elements
 * @param shift (int) log2 of the size of an element
 * @param fast (int) nonzero: only if that needs neither the GC nor waiting
 * @return the array, or NULL
 */
HEAPHANDLE NewArrayObject(JavaVM *vm, HEAPHANDLE clazz, jsize length, int shift, int fast) {
	struct ArrayObjectInfo *objInf;
	HEAPHANDLE h;
	int size;

	// (also negative lengths)
	if((unsigned long)length > (0x7FFFFFFFUL - 1024) >> shift) return NULL;
	size = sizeof(struct ArrayObjectInfo) + (length << shift);
	h = fast ? FastHeapObject(*vm, clazz, size, MEM_STATUS_OBJECT | MEM_STATUS_ARRAY) :
	           NewHeapObject(*vm, clazz, size, MEM_STATUS_OBJECT | MEM_STATUS_ARRAY);
	if(!h) return NULL;
	objInf = (struct ArrayObjectInfo *)GetHeapAddress(*vm, h);
	objInf->arrayLength = length;
	return h;
}

static jarray NewPrimitiveArray(JNIEnv *env, int type, jsize length) {
	struct PrimitiveArray *a = &primitiveArrays[type];

	if(!a->clazz) a->clazz = (HEAPHANDLE)(*env)->FindClass(env, a->name);
	return (jarray)NewArrayObject((JavaVM *)(*env)->reserved0, a->clazz, length, a->shift, 0);
}

/**
 * This method creates a new array of booleans
 *
 * @param env (JNIEnv *) the environment
 * @param length (jsize) the number of elements
 * @return the array (jbooleanArray)
 */
jbooleanArray J_NewBooleanArray(JNIEnv *env, jsize length) {
	return NewPrimitiveArray(env, T_BOOLEAN, length);
}

/**
 * This method creates a new array of bytes
 *
 * @param env (JNIEnv *) the environment
 * @param length (jsize) the number of elements
 * @return the array (jbyteArray)
 */
jbyteArray J_NewByteArray(JNIEnv *env, jsize length) {
	return NewPrimitiveArray(env, T_BYTE, length);
}

/**
 * This method creates a new array of chars
 *
 * @param env (JNIEnv *) the environment
 * @param length (jsize) the number of elements
 * @return the array (jcharArray)
 */
jcharArray J_NewCharArray(JNIEnv *env, jsize length) {
	return NewPrimitiveArray(env, T_CHAR, length);
}

/**
 * This method creates a new array of shorts
 *
 * @param env (JNIEnv *) the environment
 * @param length (jsize) the number of elements
 * @return the array (jshortArray)
 */
jshortArray J_NewShortArray(JNIEnv *env, jsize length) {
	return NewPrimitiveArray(env, T_SHORT, length);
}

/**
 * This method creates a new array of ints
 *
 * @param env (JNIEnv *) the environment
 * @param length (jsize) the number of elements
 * @return the array (jintArray)
 */
jintArray J_NewIntArray(JNIEnv *env, jsize length) {
	return NewPrimitiveArray(env, T_INT, length);
}

/**
 * This method creates a new array of longs
 *
 * @param env (JNIEnv *) the environment
 * @param length (jsize) the number of elements
 * @return the array (jlongArray)
 */
jlongArray J_NewLongArray(JNIEnv *env, jsize length) {
	return NewPrimitiveArray(env, T_LONG, length);
}

/**
 * This method creates a new array of floats
 *
 * @param env (JNIEnv *) the environment
 * @param length (jsize) the number of elements
 * @return the array (jfloatArray)
 */
jfloatArray J_NewFloatArray(JNIEnv *env, jsize length) {
	return NewPrimitiveArray(env, T_FLOAT, length);
}

/**
 * This method creates a new array of doubles
 *
 * @param env (JNIEnv *) the environment
 * @param length (jsize) the number of elements
 * @return the array (jdoubleArray)
 */
jdoubleArray J_NewDoubleArray(JNIEnv *env, jsize length) {
	return NewPrimitiveArray(env, T_DOUBLE, length);
}

/**
 * This method returns a pointer to the content of a boolean array
 *
 * @param env (JNIEnv *)
 * @param array (jbooleanArray)
 * @param isCopy (jboolean *)
 * @return a pointer to the content
 */
void *J_GetPrimitiveArrayElements(JNIEnv *env, jarray array, jboolean *isCopy) {
	JavaVM *vm = (JavaVM *)(*env)->reserved0;
	struct ArrayObjectInfo *arr = (struct ArrayObjectInfo *)LockHeapMem(*vm, (HEAPHANDLE)array);

	if(!arr) {
JA_DEBUGTRACE("jnienv.exception.155\n");
		RaiseException(env, "java/lang/NullPointerException", NULL);
		return NULL;
	}

	if(isCopy) *isCopy = JNI_FALSE;

	return (void *)((int)arr + sizeof(struct ArrayObjectInfo));
}

/**
 * This method releases a locked array object after a GetPrimitiveArrayElements
 * call
 *
 * @param env (JNIEnv *) the environment
 * @param array (jarray) the array
 * @param elems (void *) the previously requested pointer
 * @param mode (jint) - ignored
 */
void J_ReleasePrimitiveArrayElements(JNIEnv *env, jarray array, void *elems, jint mode) {
	JavaVM *vm = (JavaVM *)(*env)->reserved0;

	UnlockHeapMem(*vm, (HEAPHANDLE)array);
}

/**
 * This method fills a region of an array into a provided buffer
 *
 * @param env (JNIEnv *) the environment
 * @param array (jbooleanArray) the array
 * @param start (jsize) the offset where copying starts
 * @param len (jsize) the number of elements to copy
 * @param buf (jboolean *) the destination buffer
 */
void J_GetBooleanArrayRegion(JNIEnv *env, jbooleanArray array, jsize start, jsize len, jboolean *buf) {
	JavaVM *vm = (JavaVM *)(*env)->reserved0;
	struct ArrayObjectInfo *arr = (struct ArrayObjectInfo *)LockHeapMem(*vm, (HEAPHANDLE)array);
	jboolean *src;
	int i;

	if(!arr) {
JA_DEBUGTRACE("jnienv.exception.156\n");
		RaiseException(env, "java/lang/NullPointerException", NULL);
		return;
	}

	if((start < 0) || (start+len > arr->arrayLength)) {
JA_DEBUGTRACE("jnienv.exception.157\n");
		RaiseException(env, "java/lang/ArrayIndexOutOfBoundsException", NULL);
		UnlockHeapMem(*vm, (HEAPHANDLE)array);
		return;
	}

	// Copy elements
	src = (jboolean *)((int)arr + sizeof(struct ArrayObjectInfo));
	for(i=0; i<len; i++) buf[i] = src[i+start];
	
	UnlockHeapMem(*vm, (HEAPHANDLE)array);
}

/**
 * This method fills a region of an array into a provided buffer
 *
 * @param env (JNIEnv *) the environment
 * @param array (jbyteArray) the array
 * @param start (jsize) the offset where copying starts
 * @param len (jsize) the number of elements to copy
 * @param buf (jbyte *) the destination buffer
 */
void J_GetByteArrayRegion(JNIEnv *env, jbyteArray array, jsize start, jsize len, jbyte *buf) {
	JavaVM *vm = (JavaVM *)(*env)->reserved0;
	struct ArrayObjectInfo *arr = (struct ArrayObjectInfo *)LockHeapMem(*vm, (HEAPHANDLE)array);
	jbyte *src;
	int i;

	if(!arr) {
JA_DEBUGTRACE("jnienv.exception.158\n");
		RaiseException(env, "java/lang/NullPointerException", NULL);
		return;
	}

	if((start < 0) || (start+len > arr->arrayLength)) {
JA_DEBUGTRACE("jnienv.exception.159\n");
		RaiseException(env, "java/lang/ArrayIndexOutOfBoundsException", NULL);
		UnlockHeapMem(*vm, (HEAPHANDLE)array);
		return;
	}

	// Copy elements
	src = (jbyte *)((int)arr + sizeof(struct ArrayObjectInfo));
	for(i=0; i<len; i++) buf[i] = src[i+start];

	UnlockHeapMem(*vm, (HEAPHANDLE)array);
}

/**
 * This method fills a region of an array into a provided buffer
 *
 * @param env (JNIEnv *) the environment
 * @param array (jcharArray) the array
 * @param start (jsize) the offset where copying starts
 * @param len (jsize) the number of elements to copy
 * @param buf (jchar *) the destination buffer
 */
void J_GetCharArrayRegion(JNIEnv *env, jcharArray array, jsize start, jsize len, jchar *buf) {
	JavaVM *vm = (JavaVM *)(*env)->reserved0;
	struct ArrayObjectInfo *arr = (struct ArrayObjectInfo *)LockHeapMem(*vm, (HEAPHANDLE)array);
	jchar *src;
	int i;

	if(!arr) {
JA_DEBUGTRACE("jnienv.exception.160\n");
		RaiseException(env, "java/lang/NullPointerException", NULL);
		return;
	}

	if((start < 0) || (start+len > arr->arrayLength)) {
JA_DEBUGTRACE("jnienv.exception.161\n");
		RaiseException(env, "java/lang/ArrayIndexOutOfBoundsException", NULL);
		UnlockHeapMem(*vm, (HEAPHANDLE)array);
		return;
	}

	// Copy elements
	src = (jchar *)((int)arr + sizeof(struct ArrayObjectInfo));
	for(i=0; i<len; i++) buf[i] = src[i+start];

	UnlockHeapMem(*vm, (HEAPHANDLE)array);
}

/**
 * This method fills a region of an array into a provided buffer
 *
 * @param env (JNIEnv *) the environment
 * @param array (jshortArray) the array
 * @param start (jsize) the offset where copying starts
 * @param len (jsize) the number of elements to copy
 * @param buf (jshort *) the destination buffer
 */
void J_GetShortArrayRegion(JNIEnv *env, jshortArray array, jsize start, jsize len, jshort *buf) {
	JavaVM *vm = (JavaVM *)(*env)->reserved0;
	struct ArrayObjectInfo *arr = (struct ArrayObjectInfo *)LockHeapMem(*vm, (HEAPHANDLE)array);
	jshort *src;
	int i;

	if(!arr) {
JA_DEBUGTRACE("jnienv.exception.162\n");
		RaiseException(env, "java/lang/NullPointerException", NULL);
		return;
	}

	if((start < 0) || (start+len > arr->arrayLength)) {
JA_DEBUGTRACE("jnienv.exception.163\n");
		RaiseException(env, "java/lang/ArrayIndexOutOfBoundsException", NULL);
		UnlockHeapMem(*vm, (HEAPHANDLE)array);
		return;
	}

	// Copy elements
	src = (jshort *)((int)arr + sizeof(struct ArrayObjectInfo));
	for(i=0; i<len; i++) buf[i] = src[i+start];

	UnlockHeapMem(*vm, (HEAPHANDLE)array);
}

/**
 * This method fills a region of an array into a provided buffer
 *
 * @param env (JNIEnv *) the environment
 * @param array (jintArray) the array
 * @param start (jsize) the offset where copying starts
 * @param len (jsize) the number of elements to copy
 * @param buf (jint *) the destination buffer
 */
void J_GetIntArrayRegion(JNIEnv *env, jintArray array, jsize start, jsize len, jint *buf) {
	JavaVM *vm = (JavaVM *)(*env)->reserved0;
	struct ArrayObjectInfo *arr = (struct ArrayObjectInfo *)LockHeapMem(*vm, (HEAPHANDLE)array);
	jint *src;
	int i;

	if(!arr) {
JA_DEBUGTRACE("jnienv.exception.164\n");
		RaiseException(env, "java/lang/NullPointerException", NULL);
		return;
	}

	if((start < 0) || (start+len > arr->arrayLength)) {
JA_DEBUGTRACE("jnienv.exception.165\n");
		RaiseException(env, "java/lang/ArrayIndexOutOfBoundsException", NULL);
		UnlockHeapMem(*vm, (HEAPHANDLE)array);
		return;
	}

	// Copy elements
	src = (jint *)((int)arr + sizeof(struct ArrayObjectInfo));
	for(i=0; i<len; i++) buf[i] = src[i+start];

	UnlockHeapMem(*vm, (HEAPHANDLE)array);
}

/**
 * This method fills a region of an array into a provided buffer
 *
 * @param env (JNIEnv *) the environment
 * @param array (jlongArray) the array
 * @param start (jsize) the offset where copying starts
 * @param len (jsize) the number of elements to copy
 * @param buf (jlong *) the destination buffer
 */
void J_GetLongArrayRegion(JNIEnv *env, jlongArray array, jsize start, jsize len, jlong *buf) {
	JavaVM *vm = (JavaVM *)(*env)->reserved0;
	struct ArrayObjectInfo *arr = (struct ArrayObjectInfo *)LockHeapMem(*vm, (HEAPHANDLE)array);
	jlong *src;
	int i;

	if(!arr) {
JA_DEBUGTRACE("jnienv.exception.166\n");
		RaiseException(env, "java/lang/NullPointerException", NULL);
		return;
	}

	if((start < 0) || (start+len > arr->arrayLength)) {
JA_DEBUGTRACE("jnienv.exception.167\n");
		RaiseException(env, "java/lang/ArrayIndexOutOfBoundsException", NULL);
		UnlockHeapMem(*vm, (HEAPHANDLE)array);
		return;
	}

	// Copy elements
	src = (jlong *)((int)arr + sizeof(struct ArrayObjectInfo));
	for(i=0; i<len; i++) buf[i] = src[i+start];

	UnlockHeapMem(*vm, (HEAPHANDLE)array);
}

/**
 * This method fills a region of an array into a provided buffer
 *
 * @param env (JNIEnv *) the environment
 * @param array (jfloatArray) the array
 * @param start (jsize) the offset where copying starts
 * @param len (jsize) the number of elements to copy
 * @param buf (jfloat *) the destination buffer
 */
void J_GetFloatArrayRegion(JNIEnv *env, jfloatArray array, jsize start, jsize len, jfloat *buf) {
	JavaVM *vm = (JavaVM *)(*env)->reserved0;
	struct ArrayObjectInfo *arr = (struct ArrayObjectInfo *)LockHeapMem(*vm, (HEAPHANDLE)array);
	jfloat *src;
	int i;

	if(!arr) {
JA_DEBUGTRACE("jnienv.exception.168\n");
		RaiseException(env, "java/lang/NullPointerException", NULL);
		return;
	}

	if((start < 0) || (start+len > arr->arrayLength)) {
JA_DEBUGTRACE("jnienv.exception.169\n");
		RaiseException(env, "java/lang/ArrayIndexOutOfBoundsException", NULL);
		UnlockHeapMem(*vm, (HEAPHANDLE)array);
		return;
	}

	// Copy elements
	src = (jfloat *)((int)arr + sizeof(struct ArrayObjectInfo));
	for(i=0; i<len; i++) buf[i] = src[i+start];

	UnlockHeapMem(*vm, (HEAPHANDLE)array);
}

/**
 * This method fills a region of an array into a provided buffer
 *
 * @param env (JNIEnv *) the environment
 * @param array (jdoubleArray) the array
 * @param start (jsize) the offset where copying starts
 * @param len (jsize) the number of elements to copy
 * @param buf (jdouble *) the destination buffer
 */
void J_GetDoubleArrayRegion(JNIEnv *env, jdoubleArray array, jsize start, jsize len, jdouble *buf) {
	JavaVM *vm = (JavaVM *)(*env)->reserved0;
	struct ArrayObjectInfo *arr = (struct ArrayObjectInfo *)LockHeapMem(*vm, (HEAPHANDLE)array);
	jdouble *src;
	int i;

	if(!arr) {
JA_DEBUGTRACE("jnienv.exception.170\n");
		RaiseException(env, "java/lang/NullPointerException", NULL);
		return;
	}

	if((start < 0) || (start+len > arr->arrayLength)) {
JA_DEBUGTRACE("jnienv.exception.171\n");
		RaiseException(env, "java/lang/ArrayIndexOutOfBoundsException", NULL);
		UnlockHeapMem(*vm, (HEAPHANDLE)array);
		return;
	}

	// Copy elements
	src = (jdouble *)((int)arr + sizeof(struct ArrayObjectInfo));
	for(i=0; i<len; i++) buf[i] = src[i+start];

	UnlockHeapMem(*vm, (HEAPHANDLE)array);
}

/**
 * This method fills a region of an array with a provided buffer
 *
 * @param env (JNIEnv *) the environment
 * @param array (jbooleanArray) the array
 * @param start (jsize) the offset where copying starts
 * @param len (jsize) the number of elements to copy
 * @param buf (jboolean *) the destination buffer
 */
void J_SetBooleanArrayRegion(JNIEnv *env, jbooleanArray array, jsize start, jsize len, jboolean *buf) {
	JavaVM *vm = (JavaVM *)(*env)->reserved0;
	struct ArrayObjectInfo *arr = (struct ArrayObjectInfo *)LockHeapMem(*vm, (HEAPHANDLE)array);
	jboolean *src;
	int i;

	if(!arr) {
JA_DEBUGTRACE("jnienv.exception.172\n");
		RaiseException(env, "java/lang/NullPointerException", NULL);
		return;
	}

	if((start < 0) || (start+len > arr->arrayLength)) {
JA_DEBUGTRACE("jnienv.exception.173\n");
		RaiseException(env, "java/lang/ArrayIndexOutOfBoundsException", NULL);
		UnlockHeapMem(*vm, (HEAPHANDLE)array);
		return;
	}

	// Copy elements
	src = (jboolean *)((int)arr + sizeof(struct ArrayObjectInfo));
	for(i=0; i<len; i++) src[i+start] = buf[i];

	UnlockHeapMem(*vm, (HEAPHANDLE)array);
}

/**
 * This method fills a region of an array with a provided buffer
 *
 * @param env (JNIEnv *) the environment
 * @param array (jbyteArray) the array
 * @param start (jsize) the offset where copying starts
 * @param len (jsize) the number of elements to copy
 * @param buf (jbyte *) the destination buffer
 */
void J_SetByteArrayRegion(JNIEnv *env, jbyteArray array, jsize start, jsize len, jbyte *buf) {
	JavaVM *vm = (JavaVM *)(*env)->reserved0;
	struct ArrayObjectInfo *arr = (struct ArrayObjectInfo *)LockHeapMem(*vm, (HEAPHANDLE)array);
	jbyte *src;
	int i;

	if(!arr) {
JA_DEBUGTRACE("jnienv.exception.174\n");
		RaiseException(env, "java/lang/NullPointerException", NULL);
		return;
	}

	if((start < 0) || (start+len > arr->arrayLength)) {
JA_DEBUGTRACE("jnienv.exception.175\n");
		RaiseException(env, "java/lang/ArrayIndexOutOfBoundsException", NULL);
		UnlockHeapMem(*vm, (HEAPHANDLE)array);
		return;
	}

	// Copy elements
	src = (jbyte *)((int)arr + sizeof(struct ArrayObjectInfo));
	for(i=0; i<len; i++) src[i+start] = buf[i];

	UnlockHeapMem(*vm, (HEAPHANDLE)array);
}

/**
 * This method fills a region of an array with a provided buffer
 *
 * @param env (JNIEnv *) the environment
 * @param array (jcharArray) the array
 * @param start (jsize) the offset where copying starts
 * @param len (jsize) the number of elements to copy
 * @param buf (jchar *) the destination buffer
 */
void J_SetCharArrayRegion(JNIEnv *env, jcharArray array, jsize start, jsize len, jchar *buf) {
	JavaVM *vm = (JavaVM *)(*env)->reserved0;
	struct ArrayObjectInfo *arr = (struct ArrayObjectInfo *)LockHeapMem(*vm, (HEAPHANDLE)array);
	jchar *src;
	int i;

	if(!arr) {
JA_DEBUGTRACE("jnienv.exception.176\n");
		RaiseException(env, "java/lang/NullPointerException", NULL);
		return;
	}

	if((start < 0) || (start+len > arr->arrayLength)) {
JA_DEBUGTRACE("jnienv.exception.177\n");
		RaiseException(env, "java/lang/ArrayIndexOutOfBoundsException", NULL);
		UnlockHeapMem(*vm, (HEAPHANDLE)array);
		return;
	}

	// Copy elements
	src = (jchar *)((int)arr + sizeof(struct ArrayObjectInfo));
	for(i=0; i<len; i++) src[i+start] = buf[i];

	UnlockHeapMem(*vm, (HEAPHANDLE)array);
}

/**
 * This method fills a region of an array with a provided buffer
 *
 * @param env (JNIEnv *) the environment
 * @param array (jshortArray) the array
 * @param start (jsize) the offset where copying starts
 * @param len (jsize) the number of elements to copy
 * @param buf (jshort *) the destination buffer
 */
void J_SetShortArrayRegion(JNIEnv *env, jshortArray array, jsize start, jsize len, jshort *buf) {
	JavaVM *vm = (JavaVM *)(*env)->reserved0;
	struct ArrayObjectInfo *arr = (struct ArrayObjectInfo *)LockHeapMem(*vm, (HEAPHANDLE)array);
	jshort *src;
	int i;

	if(!arr) {
JA_DEBUGTRACE("jnienv.exception.178\n");
		RaiseException(env, "java/lang/NullPointerException", NULL);
		return;
	}

	if((start < 0) || (start+len > arr->arrayLength)) {
JA_DEBUGTRACE("jnienv.exception.179\n");
		RaiseException(env, "java/lang/ArrayIndexOutOfBoundsException", NULL);
		UnlockHeapMem(*vm, (HEAPHANDLE)array);
		return;
	}

	// Copy elements
	src = (jshort *)((int)arr + sizeof(struct ArrayObjectInfo));
	for(i=0; i<len; i++) src[i+start] = buf[i];

	UnlockHeapMem(*vm, (HEAPHANDLE)array);
}

/**
 * This method fills a region of an array with a provided buffer
 *
 * @param env (JNIEnv *) the environment
 * @param array (jintArray) the array
 * @param start (jsize) the offset where copying starts
 * @param len (jsize) the number of elements to copy
 * @param buf (jint *) the destination buffer
 */
void J_SetIntArrayRegion(JNIEnv *env, jintArray array, jsize start, jsize len, jint *buf) {
	JavaVM *vm = (JavaVM *)(*env)->reserved0;
	struct ArrayObjectInfo *arr = (struct ArrayObjectInfo *)LockHeapMem(*vm, (HEAPHANDLE)array);
	jint *src;
	int i;

	if(!arr) {
JA_DEBUGTRACE("jnienv.exception.180\n");
		RaiseException(env, "java/lang/NullPointerException", NULL);
		return;
	}

	if((start < 0) || (start+len > arr->arrayLength)) {
JA_DEBUGTRACE("jnienv.exception.181\n");
		RaiseException(env, "java/lang/ArrayIndexOutOfBoundsException", NULL);
		UnlockHeapMem(*vm, (HEAPHANDLE)array);
		return;
	}

	// Copy elements
	src = (jint *)((int)arr + sizeof(struct ArrayObjectInfo));
	for(i=0; i<len; i++) src[i+start] = buf[i];

	UnlockHeapMem(*vm, (HEAPHANDLE)array);
}

/**
 * This method fills a region of an array with a provided buffer
 *
 * @param env (JNIEnv *) the environment
 * @param array (jlongArray) the array
 * @param start (jsize) the offset where copying starts
 * @param len (jsize) the number of elements to copy
 * @param buf (jlong *) the destination buffer
 */
void J_SetLongArrayRegion(JNIEnv *env, jlongArray array, jsize start, jsize len, jlong *buf) {
	JavaVM *vm = (JavaVM *)(*env)->reserved0;
	struct ArrayObjectInfo *arr = (struct ArrayObjectInfo *)LockHeapMem(*vm, (HEAPHANDLE)array);
	jlong *src;
	int i;

	if(!arr) {
JA_DEBUGTRACE("jnienv.exception.182\n");
		RaiseException(env, "java/lang/NullPointerException", NULL);
		return;
	}

	if((start < 0) || (start+len > arr->arrayLength)) {
JA_DEBUGTRACE("jnienv.exception.183\n");
		RaiseException(env, "java/lang/ArrayIndexOutOfBoundsException", NULL);
		UnlockHeapMem(*vm, (HEAPHANDLE)array);
		return;
	}

	// Copy elements
	src = (jlong *)((int)arr + sizeof(struct ArrayObjectInfo));
	for(i=0; i<len; i++) src[i+start] = buf[i];

	UnlockHeapMem(*vm, (HEAPHANDLE)array);
}

/**
 * This method fills a region of an array with a provided buffer
 *
 * @param env (JNIEnv *) the environment
 * @param array (jfloatArray) the array
 * @param start (jsize) the offset where copying starts
 * @param len (jsize) the number of elements to copy
 * @param buf (jfloat *) the destination buffer
 */
void J_SetFloatArrayRegion(JNIEnv *env, jfloatArray array, jsize start, jsize len, jfloat *buf) {
	JavaVM *vm = (JavaVM *)(*env)->reserved0;
	struct ArrayObjectInfo *arr = (struct ArrayObjectInfo *)LockHeapMem(*vm, (HEAPHANDLE)array);
	jfloat *src;
	int i;

	if(!arr) {
JA_DEBUGTRACE("jnienv.exception.184\n");
		RaiseException(env, "java/lang/NullPointerException", NULL);
		return;
	}

	if((start < 0) || (start+len > arr->arrayLength)) {
JA_DEBUGTRACE("jnienv.exception.185\n");
		RaiseException(env, "java/lang/ArrayIndexOutOfBoundsException", NULL);
		UnlockHeapMem(*vm, (HEAPHANDLE)array);
		return;
	}

	// Copy elements
	src = (jfloat *)((int)arr + sizeof(struct ArrayObjectInfo));
	for(i=0; i<len; i++) src[i+start] = buf[i];

	UnlockHeapMem(*vm, (HEAPHANDLE)array);
}

/**
 * This method fills a region of an array with a provided buffer
 *
 * @param env (JNIEnv *) the environment
 * @param array (jdoubleArray) the array
 * @param start (jsize) the offset where copying starts
 * @param len (jsize) the number of elements to copy
 * @param buf (jdouble *) the destination buffer
 */
void J_SetDoubleArrayRegion(JNIEnv *env, jdoubleArray array, jsize start, jsize len, jdouble *buf) {
	JavaVM *vm = (JavaVM *)(*env)->reserved0;
	struct ArrayObjectInfo *arr = (struct ArrayObjectInfo *)LockHeapMem(*vm, (HEAPHANDLE)array);
	jdouble *src;
	int i;

	if(!arr) {
JA_DEBUGTRACE("jnienv.exception.186\n");
		RaiseException(env, "java/lang/NullPointerException", NULL);
		return;
	}

	if((start < 0) || (start+len > arr->arrayLength)) {
JA_DEBUGTRACE("jnienv.exception.187\n");
		RaiseException(env, "java/lang/ArrayIndexOutOfBoundsException", NULL);
		UnlockHeapMem(*vm, (HEAPHANDLE)array);
		return;
	}

	// Copy elements
	src = (jdouble *)((int)arr + sizeof(struct ArrayObjectInfo));
	for(i=0; i<len; i++) src[i+start] = buf[i];

	UnlockHeapMem(*vm, (HEAPHANDLE)array);
}

/************************************************************************
 *
 * N   N  AAA  TTTTT III V   V EEEEE  SSSS
 * NN  N A   A   T    I  V   V E     S
 * N N N AAAAA   T    I  V   V EEE    SSS
 * N  NN A   A   T    I   V V  E         S
 * N   N A   A   T   III   V   EEEEE SSSS
 *
 ***********************************************************************/

/**
 * This method registers native methods with a class.
 *
 * @param env (JNIEnv *) the environment
 * @param clazz (jclass) the class that the methods should be registered with
 * @param methods (const JNINativeMethod *) the methods
 * @param nMethods (jint) the number of methods in the array
 * @return a success/failure flag (jint)
 */
jint J_RegisterNatives(JNIEnv *env, jclass clazz, const JNINativeMethod *methods, jint nMethods) {
	// COME BACK !!!!
	return JNI_ERR;
}

/**
 * This method unregisters the native methods from a class again.
 *
 * @param env (JNIEnv *) the environment
 * @param clazz (jclass) the class
 * @return a success/failure flag (jint)
 */
jint J_UnregisterNatives(JNIEnv *env, jclass clazz) {
	// COME BACK !!!!
	return JNI_ERR;
}

/************************************************************************
 *
 * M   M  OOO  N   N III TTTTT  OOO  RRRR
 * MM MM O   O NN  N  I    T   O   O R   R
 * M M M O   O N N N  I    T   O   O RRRR
 * M   M O   O N  NN  I    T   O   O R   R
 * M   M  OOO  N   N III   T    OOO  R   R
 *
 ***********************************************************************/

/**
 * This method enters the current thread into a monitor on the given
 * object.
 *
 * @param env (JNIEnv *) the environment
 * @param obj (jobject) the object to enter a monitor on
 * @return a success/failure flag (jint)
 */
jint J_MonitorEnter(JNIEnv *env, jobject obj) {
	JavaVM *vm = (JavaVM *)(*env)->reserved0;
	jint retVal = JNI_ERR;

	if(!GetHeapAddress(*vm, (HEAPHANDLE)obj)) return retVal;

	retVal = ObjectLock(env, (HEAPHANDLE)obj);
	if(retVal == LOCK_OK) retVal = JNI_OK;

	return retVal;
}

/**
 * This method exits/closes a monitor on an object.
 *
 * @param env (JNIEnv *) the environment
 * @param obj (jobject) the object to remove monitor from
 * @return a success/failure flag (jint)
 */
jint J_MonitorExit(JNIEnv *env, jobject obj) {
	JavaVM *vm = (JavaVM *)(*env)->reserved0;
	jint retVal = JNI_ERR;

	if(!GetHeapAddress(*vm, (HEAPHANDLE)obj)) return retVal;

	retVal = ObjectUnlock(env, (HEAPHANDLE)obj);
	if(retVal == LOCK_OK) retVal = JNI_OK;

	return retVal;
}

/************************************************************************
 *
 * V   V M   M III N   N TTTTT EEEEE RRRR  FFFFF  AAA   CCCC EEEEE
 * V   V MM MM  I  NN  N   T   E     R   R F     A   A C     E
 * V   V M M M  I  N N N   T   EEE   RRRR  FFF   AAAAA C     EEE
 *  V V  M   M  I  N  NN   T   E     R   R F     A   A C     E
 *   V   M   M III N   N   T   EEEE  R   R F     A   A  CCCC EEEEE
 *
 ***********************************************************************/

/**
 * This method returns the currently running vm
 *
 * @param env (JNIEnv *) the environment
 * @param vm (JavaVM **) the destination buffer
 * @return a success/failure flag (jint)
 */
jint J_GetJavaVM(JNIEnv *env, JavaVM **vm) {
	*vm = (JavaVM *)(*env)->reserved0;
	return JNI_OK;
}



