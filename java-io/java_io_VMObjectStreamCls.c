/*
 * File:    java-io/java_io_VMObjectStreamClass.c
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
 * java.io.VMObjectStreamClass
 */

#include "java_io_VMObjectStreamCls.h"
#include "jni.h"

/**
 * This method returns, if a certain class has a class initializer
 *
 * Class:   java_io_VMObjectStreamClass
 * Method:  hasClassInitializer
 * Type:    (Ljava/lang/Class;)Z
 *
 * @param env (JNIEnv *) the environment
 * @param clazz (jclass) the method class (static method)
 * @param refCl (jclass) the class in question
 * @return if the class has an initializer (jboolean)
 */
JNIEXPORT jboolean JNICALL Java_java_io_VMObjectStreamClass_hasClassInitializer(JNIEnv *env, jclass clazz, jclass refCl) {
    jmethodID id = (*env)->GetStaticMethodID(env, refCl, "<clinit>", "()V");

    if(!id) {
        (*env)->ExceptionClear(env);
        return JNI_FALSE;
    }

    return JNI_TRUE;
}

/**
 * This method returns the jfieldID reference for a given
 * java.lang.reflect.Field object.
 *
 * @param env (JNIEnv *) the environment
 * @param field (jobject) the reflect.Field object
 * @param type (const char *)
 * @return the fieldID
 */
jfieldID getFieldReference(JNIEnv *env, jobject field, const char *type) {
    jclass classClass;
    jclass typeClass;
    jclass fieldClass;
    jclass declaringClass;
    jmethodID mid;
    jstring name;
    jstring typeStr;
    char *fieldName = NULL;
    char *typeName = NULL;
    jfieldID retVal = NULL;

    // first, get the name of the field
    fieldClass = (*env)->GetObjectClass(env, field);
    mid = (*env)->GetMethodID(env, fieldClass, "getName", "()Ljava/lang/String;");
    if(!mid) return NULL;

    name = (*env)->CallObjectMethod(env, field, mid);
    fieldName = (char *)((*env)->GetStringUTFChars(env, name, NULL));

    // now get the class in which it is defined
    mid = (*env)->GetMethodID(env, fieldClass, "getDeclaringClass", "()Ljava/lang/Class;");
    if(!mid) return NULL;

    declaringClass = (*env)->CallObjectMethod(env, field, mid);

    // if necessary, obtain "type"
    if(!type) {
        mid = (*env)->GetMethodID(env, fieldClass, "getType", "()Ljava/lang/Class;");
        if(!mid) return NULL;

        typeClass = (*env)->CallObjectMethod(env, field, mid);
        classClass = (*env)->FindClass(env, "java/lang/Class");

        mid = (*env)->GetMethodID(env, classClass, "getName", "()Ljava/lang/String;");
        if(!mid) return NULL;

        typeStr = (*env)->CallObjectMethod(env, typeClass, mid);
        typeName = (char *)((*env)->GetStringUTFChars(env, typeStr, NULL));

        // COME BACK !!!! (Check for static fields??)
        retVal = (*env)->GetFieldID(env, declaringClass, fieldName, typeName);
        (*env)->ReleaseStringUTFChars(env, typeStr, typeName);
    }
    else {
        retVal = (*env)->GetFieldID(env, declaringClass, fieldName, type);
    }

    (*env)->ReleaseStringUTFChars(env, name, fieldName);
    return retVal;
}

/**
 * This method sets a boolean field
 *
 * Class:   java_io_VMObjectStreamClass
 * Method:  setBooleanNative
 * Type:    (Ljava/lang/reflect/Field;Ljava/lang/Object;Z)V
 *
 * @param env (JNIEnv *) the environment
 * @param clazz (jclass) the method class (static method)
 * @param field (jobject) the reflect.Field object
 * @param obj (jobject) the underlying object
 * @param val (jboolean) the value to be filled in the field
 */
JNIEXPORT void JNICALL Java_java_io_VMObjectStreamClass_setBooleanNative(JNIEnv *env, jclass clazz, jobject field, jobject obj, jboolean val) {
    jfieldID fid = getFieldReference(env, field, "Z");

    if(fid) (*env)->SetBooleanField(env, obj, fid, val);
}

/**
 * This method sets a byte field
 *
 * Class:   java_io_VMObjectStreamClass
 * Method:  setByteNative
 * Type:    (Ljava/lang/reflect/Field;Ljava/lang/Object;B)V
 *
 * @param env (JNIEnv *) the environment
 * @param clazz (jclass) the method class (static method)
 * @param field (jobject) the reflect.Field object
 * @param obj (jobject) the underlying object
 * @param val (jbyte) the value to be filled in the field
 */
JNIEXPORT void JNICALL Java_java_io_VMObjectStreamClass_setByteNative(JNIEnv *env, jclass clazz, jobject field, jobject obj, jbyte val) {
    jfieldID fid = getFieldReference(env, field, "B");

    if(fid) (*env)->SetByteField(env, obj, fid, val);
}

/**
 * This method sets a char field
 *
 * Class:   java_io_VMObjectStreamClass
 * Method:  setCharNative
 * Type:    (Ljava/lang/reflect/Field;Ljava/lang/Object;C)V
 *
 * @param env (JNIEnv *) the environment
 * @param clazz (jclass) the method class (static method)
 * @param field (jobject) the reflect.Field object
 * @param obj (jobject) the underlying object
 * @param val (jchar) the value to be filled in the field
 */
JNIEXPORT void JNICALL Java_java_io_VMObjectStreamClass_setCharNative(JNIEnv *env, jclass clazz, jobject field, jobject obj, jchar val) {
    jfieldID fid = getFieldReference(env, field, "C");

    if(fid) (*env)->SetCharField(env, obj, fid, val);
}

/**
 * This method sets a short field
 *
 * Class:   java_io_VMObjectStreamClass
 * Method:  setShortNative
 * Type:    (Ljava/lang/reflect/Field;Ljava/lang/Object;S)V
 *
 * @param env (JNIEnv *) the environment
 * @param clazz (jclass) the method class (static method)
 * @param field (jobject) the reflect.Field object
 * @param obj (jobject) the underlying object
 * @param val (jshort) the value to be filled in the field
 */
JNIEXPORT void JNICALL Java_java_io_VMObjectStreamClass_setShortNative(JNIEnv *env, jclass clazz, jobject field, jobject obj, jshort val) {
    jfieldID fid = getFieldReference(env, field, "S");

    if(fid) (*env)->SetShortField(env, obj, fid, val);
}

/**
 * This method sets an int field
 *
 * Class:   java_io_VMObjectStreamClass
 * Method:  setIntNative
 * Type:    (Ljava/lang/reflect/Field;Ljava/lang/Object;I)V
 *
 * @param env (JNIEnv *) the environment
 * @param clazz (jclass) the method class (static method)
 * @param field (jobject) the reflect.Field object
 * @param obj (jobject) the underlying object
 * @param val (jint) the value to be filled in the field
 */
JNIEXPORT void JNICALL Java_java_io_VMObjectStreamClass_setIntNative(JNIEnv *env, jclass clazz, jobject field, jobject obj, jint val) {
    jfieldID fid = getFieldReference(env, field, "I");

    if(fid) (*env)->SetIntField(env, obj, fid, val);
}

/**
 * This method sets a long field
 *
 * Class:   java_io_VMObjectStreamClass
 * Method:  setLongNative
 * Type:    (Ljava/lang/reflect/Field;Ljava/lang/Object;J)V
 *
 * @param env (JNIEnv *) the environment
 * @param clazz (jclass) the method class (static method)
 * @param field (jobject) the reflect.Field object
 * @param obj (jobject) the underlying object
 * @param val (jlong) the value to be filled in the field
 */
JNIEXPORT void JNICALL Java_java_io_VMObjectStreamClass_setLongNative(JNIEnv *env, jclass clazz, jobject field, jobject obj, jlong val) {
    jfieldID fid = getFieldReference(env, field, "J");

    if(fid) (*env)->SetLongField(env, obj, fid, val);
}

/**
 * This method sets a float field
 *
 * Class:   java_io_VMObjectStreamClass
 * Method:  setFloatNative
 * Type:    (Ljava/lang/reflect/Field;Ljava/lang/Object;F)V
 *
 * @param env (JNIEnv *) the environment
 * @param clazz (jclass) the method class (static method)
 * @param field (jobject) the reflect.Field object
 * @param obj (jobject) the underlying object
 * @param val (jfloat) the value to be filled in the field
 */
JNIEXPORT void JNICALL Java_java_io_VMObjectStreamClass_setFloatNative(JNIEnv *env, jclass clazz, jobject field, jobject obj, jfloat val) {
    jfieldID fid = getFieldReference(env, field, "F");

    if(fid) (*env)->SetFloatField(env, obj, fid, val);
}

/**
 * This method sets a double field
 *
 * Class:   java_io_VMObjectStreamClass
 * Method:  setBooleanNative
 * Type:    (Ljava/lang/reflect/Field;Ljava/lang/Object;D)V
 *
 * @param env (JNIEnv *) the environment
 * @param clazz (jclass) the method class (static method)
 * @param field (jobject) the reflect.Field object
 * @param obj (jobject) the underlying object
 * @param val (jdouble) the value to be filled in the field
 */
JNIEXPORT void JNICALL Java_java_io_VMObjectStreamClass_setDoubleNative(JNIEnv *env, jclass clazz, jobject field, jobject obj, jdouble val) {
    jfieldID fid = getFieldReference(env, field, "D");

    if(fid) (*env)->SetDoubleField(env, obj, fid, val);
}

/**
 * This method sets an object field
 *
 * Class:   java_io_VMObjectStreamClass
 * Method:  setObjectNative
 * Type:    (Ljava/lang/reflect/Field;Ljava/lang/Object;Ljava/lang/Object)V
 *
 * @param env (JNIEnv *) the environment
 * @param clazz (jclass) the method class (static method)
 * @param field (jobject) the reflect.Field object
 * @param obj (jobject) the underlying object
 * @param val (jobject) the value to be filled in the field
 */
JNIEXPORT void JNICALL Java_java_io_VMObjectStreamClass_setObjectNative(JNIEnv *env, jclass clazz, jobject field, jobject obj, jobject val) {
    jfieldID fid = getFieldReference(env, field, NULL);

    if(fid) (*env)->SetObjectField(env, obj, fid, val);
}






