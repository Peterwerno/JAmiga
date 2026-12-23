/*
 * File:    jamiga/jamint/org_jamiga_int_FileReq.h
 * Project: JAmiga
 *
 * Peter Werno <pwerno@gmx.de>, LGPL 2.1 or later
 */

/*
 * This file contains the native methods of the class
 * org.jamiga.intuition.FileRequester
 */

#ifndef ORG_JAMIGA_INTUITION_FILEREQ_H
#define ORG_JAMIGA_INTUITION_FILEREQ_H

#include "jni.h"

JNIEXPORT jint JNICALL Java_org_jamiga_intuition_FileRequester_nativeCreate(JNIEnv *env, jobject obj, jstring title, jstring drawer, jstring file, jboolean save, jboolean filter, jint x, jint y);
JNIEXPORT jboolean JNICALL Java_org_jamiga_intuition_FileRequester_nativeRequest(JNIEnv *env, jobject obj, jint ptr);
JNIEXPORT jstring JNICALL Java_org_jamiga_intuition_FileRequester_nativeResult(JNIEnv *env, jobject obj, jint ptr, jboolean file);
JNIEXPORT void JNICALL Java_org_jamiga_intuition_FileRequester_nativeAbort(JNIEnv *env, jobject obj, jint ptr);
JNIEXPORT void JNICALL Java_org_jamiga_intuition_FileRequester_nativeFree(JNIEnv *env, jobject obj, jint ptr);

#endif /* ORG_JAMIGA_INTUITION_FILEREQ_H */
