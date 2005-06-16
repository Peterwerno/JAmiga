/*
 * File:    java-lang/java_lang_reflect_Field.c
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
 * This file contains the implementation of native methods of the
 * class java.lang.reflect.Field
 */

#include "config.h"
#include "java_lang_reflect_Field.h"
#include "java_lang_reflect_Const.h"
#include "natives.h"
#include "class.h"
#include "gc.h"
#include "jnienv.h"

/**
 * This method tries to find a field in a class and returns the appropriate
 * FieldInfo structure
 *
 * @param env (JNIEnv *) the environment
 * @param fieldObj (jobject) the object describing the field
 * @return the field structure (struct FieldInfo *)
 */
struct FieldInfo *FindFieldInfo(JNIEnv *env, jobject fieldObj, struct MethodFrame *frame) {
    jclass ownClass;
    jfieldID fieldID;
    jclass repClass;
    int slot;
    struct ClassInfo *clInfo;

    ownClass = (*env)->FindClass(env, "java/lang/reflect/Field");
    if(!ownClass) {
Printf("java.lang.reflect.Field.exception.1\n");
	ThrowException(env, frame, "java/lang/ClassNotFoundException", NULL);
	return NULL;
    }
    fieldID = (*env)->GetFieldID(env, ownClass, "declaringClass", "Ljava/lang/Class;");
    if(!fieldID) {
Printf("java.lang.reflect.Field.exception.2\n");
	ThrowException(env, frame, "java/lang/NoSuchFieldError", NULL);
	return NULL;
    }
    repClass = (jclass)(*env)->GetObjectField(env, fieldObj, fieldID);
    if(!repClass) {
Printf("java.lang.reflect.Field.exception.3\n");
	ThrowException(env, frame, "java/lang/NullPointerException", NULL);
	return NULL;
    }
    fieldID = (*env)->GetFieldID(env, ownClass, "slot", "I");
    if(!fieldID) {
Printf("java.lang.reflect.Field.exception.4\n");
	ThrowException(env, frame, "java/lang/NoSuchFieldError", NULL);
	return NULL;
    }
    slot = (int)(*env)->GetIntField(env, fieldObj, fieldID);
    clInfo = *((struct ClassInfo **)repClass);

    if(slot < 0) {
	// static fields
	return &clInfo->classVars[-slot-1];
    }
    else {
	// Non-static fields
	return &clInfo->instanceVars[slot];
    }
    return NULL;
}

/**
 * This method returns the modifiers of the field
 *
 * Class: 	java.lang.reflect.Field
 * Method:	getModifiers
 * Type:		()I
 *
 * @param env (JNIEnv *) the environment
 * @param frame (struct MethodFrame *)
 */
void JAmiga_java_lang_reflect_Field_getModifiers(JNIEnv *env, struct MethodFrame *frame) {
    jobject fieldObj = (jobject)frame->locals[0];
    struct FieldInfo *field = FindFieldInfo(env, fieldObj, frame);

    if(field) frame->stack[frame->stackPointer++] = (int)field->flags;
}

/**
 * This method returns the type of a Field
 *
 * Class:	java.lang.reflect.Field
 * Method:	getType
 * Type:		()Ljava/lang/Class;
 *
 * @param env (JNIEnv *) the environment
 * @param frame (struct MethodFrame *)
 */
void JAmiga_java_lang_reflect_Field_getType(JNIEnv *env, struct MethodFrame *frame) {
    jobject fieldObj = (jobject)frame->locals[0];
    struct FieldInfo *field = FindFieldInfo(env, fieldObj, frame);
    char *type = NULL;
    jclass retVal = NULL;
    char *copy = NULL;
    int i, len;

    if(field) {
	type = field->type;
	switch(type[0]) {
	    case 'Z':
                retVal = primitiveBoolean;
		break;
	    case 'B':
                retVal = primitiveByte;
		break;
	    case 'C':
                retVal = primitiveChar;
		break;
	    case 'S':
                retVal = primitiveShort;
		break;
	    case 'I':
                retVal = primitiveInt;
		break;
    	    case 'J':
                retVal = primitiveLong;
		break;
	    case 'F':
                retVal = primitiveFloat;
		break;
	    case 'D':
                retVal = primitiveDouble;
		break;
	    case '[':
                retVal = (*env)->FindClass(env, type);
		break;
	    case 'L':
                len = 0;
                copy = type;
                copy++;
                while(*copy && (*copy != ';')) {
                    len++;
                    copy++;
                }
                copy = OSAllocMemory(len+2);
                if(copy) {
                    for(i=0; i<len; i++) copy[i] = type[i+1];
                    copy[len] = 0;
                    retVal = (*env)->FindClass(env, copy);
                    OSFreeMemory(copy);
                }
		break;
	}
	frame->stack[frame->stackPointer++] = (int)retVal;
    }
}

/**
 * This method returns the content of an object field
 *
 * Class:	java.lang.reflect.Field
 * Method:	get
 * Type:		(Ljava/lang/Object;)Ljava/lang/Object;
 *
 * @param env (JNIEnv *) the environment
 * @param frame (struct MethodFrame *)
 */
void JAmiga_java_lang_reflect_Field_get(JNIEnv *env, struct MethodFrame *frame) {
    JavaVM *vm = (*env)->reserved0;
    jobject fieldObj = (jobject)frame->locals[0];
    jobject obj = (jobject)frame->locals[1];
    struct FieldInfo *field = FindFieldInfo(env, fieldObj, frame);
    struct ObjectInfo *objInf;
    unsigned long *ptr;

    if(field) {
	if(field->flags & FIELD_FLAG_STATIC) {
	    // static field, ignore obj
	    frame->stack[frame->stackPointer++] = (int)field->value.l;
	}
	else {
	    // object (non-static) field
	    objInf = LockHeapMem(*vm, (HEAPHANDLE)obj);
	    ptr = (unsigned long *)((int)objInf + objInf->instanceVarStart + field->position);
	    frame->stack[frame->stackPointer++] = *ptr;
	    UnlockHeapMem(*vm, (HEAPHANDLE)obj);
	}
    }
}

/**
 * This method returns the content of an object field
 *
 * Class:	java.lang.reflect.Field
 * Method:	getBoolean
 * Type:		(Ljava/lang/Object;)Z
 *
 * @param env (JNIEnv *) the environment
 * @param frame (struct MethodFrame *)
 */
void JAmiga_java_lang_reflect_Field_getBoolean(JNIEnv *env, struct MethodFrame *frame) {
	JavaVM *vm = (*env)->reserved0;
	jobject fieldObj = (jobject)frame->locals[0];
	jobject obj = (jobject)frame->locals[1];
	struct FieldInfo *field = FindFieldInfo(env, fieldObj, frame);
	struct ObjectInfo *objInf;
	unsigned long *ptr;

	if(field) {
		if(field->flags & FIELD_FLAG_STATIC) {
			// static field, ignore obj
			frame->stack[frame->stackPointer++] = (int)field->value.z;
		}
		else {
			// object (non-static) field
			objInf = LockHeapMem(*vm, (HEAPHANDLE)obj);
			ptr = (unsigned long *)((int)objInf + objInf->instanceVarStart + field->position);
			frame->stack[frame->stackPointer++] = *ptr;
			UnlockHeapMem(*vm, (HEAPHANDLE)obj);
		}
	}
}

/**
 * This method returns the content of an object field
 *
 * Class:	java.lang.reflect.Field
 * Method:	getByte
 * Type:		(Ljava/lang/Object;)B
 *
 * @param env (JNIEnv *) the environment
 * @param frame (struct MethodFrame *)
 */
void JAmiga_java_lang_reflect_Field_getByte(JNIEnv *env, struct MethodFrame *frame) {
	JavaVM *vm = (*env)->reserved0;
	jobject fieldObj = (jobject)frame->locals[0];
	jobject obj = (jobject)frame->locals[1];
	struct FieldInfo *field = FindFieldInfo(env, fieldObj, frame);
	struct ObjectInfo *objInf;
	unsigned long *ptr;

	if(field) {
		if(field->flags & FIELD_FLAG_STATIC) {
			// static field, ignore obj
			frame->stack[frame->stackPointer++] = (int)field->value.b;
		}
		else {
			// object (non-static) field
			objInf = LockHeapMem(*vm, (HEAPHANDLE)obj);
			ptr = (unsigned long *)((int)objInf + objInf->instanceVarStart + field->position);
			frame->stack[frame->stackPointer++] = *ptr;
			UnlockHeapMem(*vm, (HEAPHANDLE)obj);
		}
	}
}

/**
 * This method returns the content of an object field
 *
 * Class:	java.lang.reflect.Field
 * Method:	getChar
 * Type:		(Ljava/lang/Object;)C
 *
 * @param env (JNIEnv *) the environment
 * @param frame (struct MethodFrame *)
 */
void JAmiga_java_lang_reflect_Field_getChar(JNIEnv *env, struct MethodFrame *frame) {
	JavaVM *vm = (*env)->reserved0;
	jobject fieldObj = (jobject)frame->locals[0];
	jobject obj = (jobject)frame->locals[1];
	struct FieldInfo *field = FindFieldInfo(env, fieldObj, frame);
	struct ObjectInfo *objInf;
	unsigned long *ptr;

	if(field) {
		if(field->flags & FIELD_FLAG_STATIC) {
			// static field, ignore obj
			frame->stack[frame->stackPointer++] = (int)field->value.c;
		}
		else {
			// object (non-static) field
			objInf = LockHeapMem(*vm, (HEAPHANDLE)obj);
			ptr = (unsigned long *)((int)objInf + objInf->instanceVarStart + field->position);
			frame->stack[frame->stackPointer++] = *ptr;
			UnlockHeapMem(*vm, (HEAPHANDLE)obj);
		}
	}
}

/**
 * This method returns the content of an object field
 *
 * Class:	java.lang.reflect.Field
 * Method:	getShort
 * Type:		(Ljava/lang/Object;)Ljava/lang/Object;
 *
 * @param env (JNIEnv *) the environment
 * @param frame (struct MethodFrame *)
 */
void JAmiga_java_lang_reflect_Field_getShort(JNIEnv *env, struct MethodFrame *frame) {
	JavaVM *vm = (*env)->reserved0;
	jobject fieldObj = (jobject)frame->locals[0];
	jobject obj = (jobject)frame->locals[1];
	struct FieldInfo *field = FindFieldInfo(env, fieldObj, frame);
	struct ObjectInfo *objInf;
	unsigned long *ptr;

	if(field) {
		if(field->flags & FIELD_FLAG_STATIC) {
			// static field, ignore obj
			frame->stack[frame->stackPointer++] = (int)field->value.s;
		}
		else {
			// object (non-static) field
			objInf = LockHeapMem(*vm, (HEAPHANDLE)obj);
			ptr = (unsigned long *)((int)objInf + objInf->instanceVarStart + field->position);
			frame->stack[frame->stackPointer++] = *ptr;
			UnlockHeapMem(*vm, (HEAPHANDLE)obj);
		}
	}
}

/**
 * This method returns the content of an object field
 *
 * Class:	java.lang.reflect.Field
 * Method:	getInt
 * Type:		(Ljava/lang/Object;)I
 *
 * @param env (JNIEnv *) the environment
 * @param frame (struct MethodFrame *)
 */
void JAmiga_java_lang_reflect_Field_getInt(JNIEnv *env, struct MethodFrame *frame) {
	JavaVM *vm = (*env)->reserved0;
	jobject fieldObj = (jobject)frame->locals[0];
	jobject obj = (jobject)frame->locals[1];
	struct FieldInfo *field = FindFieldInfo(env, fieldObj, frame);
	struct ObjectInfo *objInf;
	unsigned long *ptr;

	if(field) {
		if(field->flags & FIELD_FLAG_STATIC) {
			// static field, ignore obj
			frame->stack[frame->stackPointer++] = (int)field->value.i;
		}
		else {
			// object (non-static) field
			objInf = LockHeapMem(*vm, (HEAPHANDLE)obj);
			ptr = (unsigned long *)((int)objInf + objInf->instanceVarStart + field->position);
			frame->stack[frame->stackPointer++] = *ptr;
			UnlockHeapMem(*vm, (HEAPHANDLE)obj);
		}
	}
}

/**
 * This method returns the content of an object field
 *
 * Class:	java.lang.reflect.Field
 * Method:	getLong
 * Type:		(Ljava/lang/Object;)J
 *
 * @param env (JNIEnv *) the environment
 * @param frame (struct MethodFrame *)
 */
void JAmiga_java_lang_reflect_Field_getLong(JNIEnv *env, struct MethodFrame *frame) {
	JavaVM *vm = (*env)->reserved0;
	jobject fieldObj = (jobject)frame->locals[0];
	jobject obj = (jobject)frame->locals[1];
	struct FieldInfo *field = FindFieldInfo(env, fieldObj, frame);
	struct ObjectInfo *objInf;
	unsigned long long *ptr;

	if(field) {
		if(field->flags & FIELD_FLAG_STATIC) {
			// static field, ignore obj
			((unsigned long long *)&frame->stack[frame->stackPointer])[0] = field->value.j;
		}
		else {
			// object (non-static) field
			objInf = LockHeapMem(*vm, (HEAPHANDLE)obj);
			ptr = (unsigned long long *)((int)objInf + objInf->instanceVarStart + field->position);
			((unsigned long long *)&frame->stack[frame->stackPointer])[0] = *ptr;
			UnlockHeapMem(*vm, (HEAPHANDLE)obj);
		}
		frame->stackPointer += 2;
	}
}

/**
 * This method returns the content of an object field
 *
 * Class:	java.lang.reflect.Field
 * Method:	getFloat
 * Type:		(Ljava/lang/Object;)F
 *
 * @param env (JNIEnv *) the environment
 * @param frame (struct MethodFrame *)
 */
void JAmiga_java_lang_reflect_Field_getFloat(JNIEnv *env, struct MethodFrame *frame) {
	JavaVM *vm = (*env)->reserved0;
	jobject fieldObj = (jobject)frame->locals[0];
	jobject obj = (jobject)frame->locals[1];
	struct FieldInfo *field = FindFieldInfo(env, fieldObj, frame);
	struct ObjectInfo *objInf;
	unsigned long *ptr;

	if(field) {
		if(field->flags & FIELD_FLAG_STATIC) {
			// static field, ignore obj
			((float *)&frame->stack[frame->stackPointer++])[0] = field->value.f;
		}
		else {
			// object (non-static) field
			objInf = LockHeapMem(*vm, (HEAPHANDLE)obj);
			ptr = (unsigned long *)((int)objInf + objInf->instanceVarStart + field->position);
			frame->stack[frame->stackPointer++] = *ptr;
			UnlockHeapMem(*vm, (HEAPHANDLE)obj);
		}
	}
}

/**
 * This method returns the content of an object field
 *
 * Class:	java.lang.reflect.Field
 * Method:	getDouble
 * Type:		(Ljava/lang/Object;)D
 *
 * @param env (JNIEnv *) the environment
 * @param frame (struct MethodFrame *)
 */
void JAmiga_java_lang_reflect_Field_getDouble(JNIEnv *env, struct MethodFrame *frame) {
	JavaVM *vm = (*env)->reserved0;
	jobject fieldObj = (jobject)frame->locals[0];
	jobject obj = (jobject)frame->locals[1];
	struct FieldInfo *field = FindFieldInfo(env, fieldObj, frame);
	struct ObjectInfo *objInf;
	double *ptr;

	if(field) {
		if(field->flags & FIELD_FLAG_STATIC) {
			// static field, ignore obj
			((double *)&frame->stack[frame->stackPointer])[0] = field->value.d;
		}
		else {
			// object (non-static) field
			objInf = LockHeapMem(*vm, (HEAPHANDLE)obj);
			ptr = (double *)((int)objInf + objInf->instanceVarStart + field->position);
			((double *)&frame->stack[frame->stackPointer])[0] = *ptr;
			UnlockHeapMem(*vm, (HEAPHANDLE)obj);
		}
		frame->stackPointer += 2;
	}
}

/**
 * This method sets the content of an object field
 *
 * Class:	java.lang.reflect.Field
 * Method:	set
 * Type:		(Ljava/lang/Object;Ljava/lang/Object;)V
 *
 * @param env (JNIEnv *) the environment
 * @param frame (struct MethodFrame *)
 */
void JAmiga_java_lang_reflect_Field_set(JNIEnv *env, struct MethodFrame *frame) {
	JavaVM *vm = (*env)->reserved0;
	jobject fieldObj = (jobject)frame->locals[0];
	jobject obj = (jobject)frame->locals[1];
	jobject value = (jobject)frame->locals[2];
	struct FieldInfo *field = FindFieldInfo(env, fieldObj, frame);
	struct ObjectInfo *objInf;
	unsigned long *ptr;

	if(field) {
		if(field->flags & FIELD_FLAG_STATIC) {
			// static field, ignore obj
			field->value.l = value;
		}
		else {
			// object (non-static) field
			objInf = LockHeapMem(*vm, (HEAPHANDLE)obj);
			ptr = (unsigned long *)((int)objInf + objInf->instanceVarStart + field->position);
			*ptr = (unsigned long)value;
			UnlockHeapMem(*vm, (HEAPHANDLE)obj);
		}
	}
}

/**
 * This method sets the content of an object field
 *
 * Class:	java.lang.reflect.Field
 * Method:	setBoolean
 * Type:		(Ljava/lang/Object;Z)V
 *
 * @param env (JNIEnv *) the environment
 * @param frame (struct MethodFrame *)
 */
void JAmiga_java_lang_reflect_Field_setBoolean(JNIEnv *env, struct MethodFrame *frame) {
	JavaVM *vm = (*env)->reserved0;
	jobject fieldObj = (jobject)frame->locals[0];
	jobject obj = (jobject)frame->locals[1];
	jboolean value = (jboolean)frame->locals[2];
	struct FieldInfo *field = FindFieldInfo(env, fieldObj, frame);
	struct ObjectInfo *objInf;
	unsigned long *ptr;

	if(field) {
		if(field->flags & FIELD_FLAG_STATIC) {
			// static field, ignore obj
			field->value.z = value;
		}
		else {
			// object (non-static) field
			objInf = LockHeapMem(*vm, (HEAPHANDLE)obj);
			ptr = (unsigned long *)((int)objInf + objInf->instanceVarStart + field->position);
			*ptr = (signed long)value;
			UnlockHeapMem(*vm, (HEAPHANDLE)obj);
		}
	}
}

/**
 * This method sets the content of an object field
 *
 * Class:	java.lang.reflect.Field
 * Method:	setByte
 * Type:		(Ljava/lang/Object;B)V
 *
 * @param env (JNIEnv *) the environment
 * @param frame (struct MethodFrame *)
 */
void JAmiga_java_lang_reflect_Field_setByte(JNIEnv *env, struct MethodFrame *frame) {
	JavaVM *vm = (*env)->reserved0;
	jobject fieldObj = (jobject)frame->locals[0];
	jobject obj = (jobject)frame->locals[1];
	jbyte value = (jbyte)frame->locals[2];
	struct FieldInfo *field = FindFieldInfo(env, fieldObj, frame);
	struct ObjectInfo *objInf;
	unsigned long *ptr;

	if(field) {
		if(field->flags & FIELD_FLAG_STATIC) {
			// static field, ignore obj
			field->value.b = value;
		}
		else {
			// object (non-static) field
			objInf = LockHeapMem(*vm, (HEAPHANDLE)obj);
			ptr = (unsigned long *)((int)objInf + objInf->instanceVarStart + field->position);
			*ptr = (signed long)value;
			UnlockHeapMem(*vm, (HEAPHANDLE)obj);
		}
	}
}

/**
 * This method sets the content of an object field
 *
 * Class:	java.lang.reflect.Field
 * Method:	setChar
 * Type:		(Ljava/lang/Object;C)V
 *
 * @param env (JNIEnv *) the environment
 * @param frame (struct MethodFrame *)
 */
void JAmiga_java_lang_reflect_Field_setChar(JNIEnv *env, struct MethodFrame *frame) {
	JavaVM *vm = (*env)->reserved0;
	jobject fieldObj = (jobject)frame->locals[0];
	jobject obj = (jobject)frame->locals[1];
	jchar value = (jchar)frame->locals[2];
	struct FieldInfo *field = FindFieldInfo(env, fieldObj, frame);
	struct ObjectInfo *objInf;
	unsigned long *ptr;

	if(field) {
		if(field->flags & FIELD_FLAG_STATIC) {
			// static field, ignore obj
			field->value.c = value;
		}
		else {
			// object (non-static) field
			objInf = LockHeapMem(*vm, (HEAPHANDLE)obj);
			ptr = (unsigned long *)((int)objInf + objInf->instanceVarStart + field->position);
			*ptr = (unsigned long)value;
			UnlockHeapMem(*vm, (HEAPHANDLE)obj);
		}
	}
}

/**
 * This method sets the content of an object field
 *
 * Class:	java.lang.reflect.Field
 * Method:	setShort
 * Type:		(Ljava/lang/Object;S)V
 *
 * @param env (JNIEnv *) the environment
 * @param frame (struct MethodFrame *)
 */
void JAmiga_java_lang_reflect_Field_setShort(JNIEnv *env, struct MethodFrame *frame) {
	JavaVM *vm = (*env)->reserved0;
	jobject fieldObj = (jobject)frame->locals[0];
	jobject obj = (jobject)frame->locals[1];
	jshort value = (jshort)frame->locals[2];
	struct FieldInfo *field = FindFieldInfo(env, fieldObj, frame);
	struct ObjectInfo *objInf;
	unsigned long *ptr;

	if(field) {
		if(field->flags & FIELD_FLAG_STATIC) {
			// static field, ignore obj
			field->value.s = value;
		}
		else {
			// object (non-static) field
			objInf = LockHeapMem(*vm, (HEAPHANDLE)obj);
			ptr = (unsigned long *)((int)objInf + objInf->instanceVarStart + field->position);
			*ptr = (signed long)value;
			UnlockHeapMem(*vm, (HEAPHANDLE)obj);
		}
	}
}

/**
 * This method sets the content of an object field
 *
 * Class:	java.lang.reflect.Field
 * Method:	setInt
 * Type:		(Ljava/lang/Object;I)V
 *
 * @param env (JNIEnv *) the environment
 * @param frame (struct MethodFrame *)
 */
void JAmiga_java_lang_reflect_Field_setInt(JNIEnv *env, struct MethodFrame *frame) {
	JavaVM *vm = (*env)->reserved0;
	jobject fieldObj = (jobject)frame->locals[0];
	jobject obj = (jobject)frame->locals[1];
	jint value = (jint)frame->locals[2];
	struct FieldInfo *field = FindFieldInfo(env, fieldObj, frame);
	struct ObjectInfo *objInf;
	unsigned long *ptr;

	if(field) {
		if(field->flags & FIELD_FLAG_STATIC) {
			// static field, ignore obj
			field->value.i = value;
		}
		else {
			// object (non-static) field
			objInf = LockHeapMem(*vm, (HEAPHANDLE)obj);
			ptr = (unsigned long *)((int)objInf + objInf->instanceVarStart + field->position);
			*ptr = (unsigned long)value;
			UnlockHeapMem(*vm, (HEAPHANDLE)obj);
		}
	}
}

/**
 * This method sets the content of an object field
 *
 * Class:	java.lang.reflect.Field
 * Method:	setLong
 * Type:		(Ljava/lang/Object;J)V
 *
 * @param env (JNIEnv *) the environment
 * @param frame (struct MethodFrame *)
 */
void JAmiga_java_lang_reflect_Field_setLong(JNIEnv *env, struct MethodFrame *frame) {
	JavaVM *vm = (*env)->reserved0;
	jobject fieldObj = (jobject)frame->locals[0];
	jobject obj = (jobject)frame->locals[1];
	unsigned long long value = ((unsigned long long *)&frame->locals[2])[0];
	struct FieldInfo *field = FindFieldInfo(env, fieldObj, frame);
	struct ObjectInfo *objInf;
	unsigned long long *ptr;

	if(field) {
		if(field->flags & FIELD_FLAG_STATIC) {
			// static field, ignore obj
			field->value.j = value;
		}
		else {
			// object (non-static) field
			objInf = LockHeapMem(*vm, (HEAPHANDLE)obj);
			ptr = (unsigned long long *)((int)objInf + objInf->instanceVarStart + field->position);
			*ptr = value;
			UnlockHeapMem(*vm, (HEAPHANDLE)obj);
		}
	}
}

/**
 * This method sets the content of an object field
 *
 * Class:	java.lang.reflect.Field
 * Method:	setFloat
 * Type:		(Ljava/lang/Object;F)V
 *
 * @param env (JNIEnv *) the environment
 * @param frame (struct MethodFrame *)
 */
void JAmiga_java_lang_reflect_Field_setFloat(JNIEnv *env, struct MethodFrame *frame) {
	JavaVM *vm = (*env)->reserved0;
	jobject fieldObj = (jobject)frame->locals[0];
	jobject obj = (jobject)frame->locals[1];
	float value = ((float *)&frame->locals[2])[0];
	struct FieldInfo *field = FindFieldInfo(env, fieldObj, frame);
	struct ObjectInfo *objInf;
	float	*ptr;

	if(field) {
		if(field->flags & FIELD_FLAG_STATIC) {
			// static field, ignore obj
			field->value.f = value;
		}
		else {
			// object (non-static) field
			objInf = LockHeapMem(*vm, (HEAPHANDLE)obj);
			ptr = (float *)((int)objInf + objInf->instanceVarStart + field->position);
			*ptr = value;
			UnlockHeapMem(*vm, (HEAPHANDLE)obj);
		}
	}
}

/**
 * This method sets the content of an object field
 *
 * Class:	java.lang.reflect.Field
 * Method:	setDouble
 * Type:		(Ljava/lang/Object;D)V
 *
 * @param env (JNIEnv *) the environment
 * @param frame (struct MethodFrame *)
 */
void JAmiga_java_lang_reflect_Field_setDouble(JNIEnv *env, struct MethodFrame *frame) {
	JavaVM *vm = (*env)->reserved0;
	jobject fieldObj = (jobject)frame->locals[0];
	jobject obj = (jobject)frame->locals[1];
	double value = ((double *)&frame->locals[2])[0];
	struct FieldInfo *field = FindFieldInfo(env, fieldObj, frame);
	struct ObjectInfo *objInf;
	double *ptr;

	if(field) {
		if(field->flags & FIELD_FLAG_STATIC) {
			// static field, ignore obj
			field->value.d = value;
		}
		else {
			// object (non-static) field
			objInf = LockHeapMem(*vm, (HEAPHANDLE)obj);
			ptr = (double *)((int)objInf + objInf->instanceVarStart + field->position);
			*ptr = value;
			UnlockHeapMem(*vm, (HEAPHANDLE)obj);
		}
	}
}













