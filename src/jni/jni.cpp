/*
 * File:    jni/jni.cpp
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

#include "Java.h"
#include "Stack.h"
#include "StringRepository.h"
#include "jni/jni.h"

jint GetVersion(JNIEnv *env) {
	return 48;	// COME BACK !!!! (no idea what this should return!!)
}

jclass DefineClass(JNIEnv *env, const char *name, jobject loader, const jbyte *buf, jsize len) {
	// Come back !!!!
	return (jclass)JAVA_NULL;
}

jclass FindClass(JNIEnv *env, const char *name) {
	char *clName = (char *)&name[0];
	Java *clRef = globalClassStack->loadClass(clName);
	unsigned long retVal = JAVA_NULL;
	if(clRef) retVal = clRef->getClassObject();
	return (jclass)retVal;
}

jmethodID FromReflectedMethod(JNIEnv *env, jobject method) {
	return 0L;	// COME BACK !!!!
}

jfieldID FromReflectedField(JNIEnv *env, jobject field) {
	return 0L;	// COME BACK !!!!
}

jobject ToReflectedMethod(JNIEnv *env, jclass cls, jmethodID methodID, jboolean isStatic) {
	return (jobject)JAVA_NULL;	// COME BACK !!!!
}

jclass GetSuperclass(JNIEnv *env, jclass sub) {
	ObjectInfo *objInf = globalObjectStack->getObjectInfo((unsigned long)sub);
	if(!objInf) return (jclass)JAVA_NULL;
	int strID = globalStringRepository->addString("<classname>");
	ObjectField *field = objInf->getField(strID);
	if(!field) return (jclass)JAVA_NULL;
	char *clName = field->getGeneric();
	if(!clName) return (jclass)JAVA_NULL;

	Java *clRef = globalClassStack->loadClass(clName);
	if(!clRef) return (jclass)JAVA_NULL;
	char *supCl = clRef->getSuperClass();
	if(!supCl) return (jclass)JAVA_NULL;
	Java *supClHdl = globalClassStack->loadClass(supCl);
	if(!supClHdl) return (jclass)JAVA_NULL;
	return (jclass)supClHdl->getClassObject();
}

jboolean IsAssignableFrom(JNIEnv *env, jclass sub, jclass sup) {
	return 0L;	// COME BACK !!!!
}

jobject ToReflectedField(JNIEnv *env, jclass cls, jfieldID fieldID, jboolean isStatic) {
	return (jobject)JAVA_NULL;	// COME BACK !!!!
}

jint Throw(JNIEnv *env, jthrowable obj) {
	return 0L;	// COME BACK !!!!
}

jint ThrowNew(JNIEnv *env, jclass clazz, const char *msg) {
	return 0L;	// COME BACK !!!!
}

// Initialize JNI Structure

struct JNINativeInterface_ *initializeJNI() {
	struct JNINativeInterface_ *retVal = new struct JNINativeInterface_;
	if(retVal) {
		retVal->GetVersion          = &GetVersion;
		retVal->DefineClass         = &DefineClass;
		retVal->FindClass           = &FindClass;
		retVal->FromReflectedMethod = &FromReflectedMethod;
		retVal->FromReflectedField  = &FromReflectedField;
		retVal->ToReflectedMethod   = &ToReflectedMethod;
		retVal->GetSuperclass       = &GetSuperclass;
		retVal->IsAssignableFrom    = &IsAssignableFrom;
		retVal->ToReflectedField    = &ToReflectedField;
		retVal->Throw               = &Throw;
		retVal->ThrowNew            = &ThrowNew;
	}
	return retVal;
}

void makeThisFileNotEmpty2() {
	return;
}

