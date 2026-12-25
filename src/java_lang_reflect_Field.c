/*
 * File:    java-lang/java_lang_reflect_Field.c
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
 * This file contains the implementation of native methods of the
 * class java.lang.reflect.Field
 */

#include <string.h>
#include "config.h"
#include "java_lang_reflect_Field.h"
#include "java_lang_reflect_Const.h"
#include "natives.h"
#include "class.h"
#include "gc.h"
#include "jnienv.h"
#include "interpreter.h"

static struct ReflectMember fieldMembers = { "java/lang/reflect/Field", "declaringClass" };

/**
 * This method tries to find a field in a class and returns the appropriate
 * FieldInfo structure
 *
 * @param env (JNIEnv *) the environment
 * @param fieldObj (jobject) the object describing the field
 * @return the field structure (struct FieldInfo *)
 */
struct FieldInfo *FindFieldInfo(JNIEnv *env, jobject fieldObj, struct MethodFrame *frame) {
    int slot;
    struct ClassInfo *clInfo = FindReflected(env, fieldObj, &fieldMembers, &slot, frame);

    if(!clInfo) return NULL;
    // static fields have negative slots
    return slot < 0 ? &clInfo->classVars[-slot-1] : &clInfo->instanceVars[slot];
}

/**
 * Like FindFieldInfo, for reading or writing the field: a static one needs its
 * class to be initialized.
 */
static struct FieldInfo *FindUsableField(JNIEnv *env, jobject fieldObj, struct MethodFrame *frame) {
    struct FieldInfo *field = FindFieldInfo(env, fieldObj, frame);

    if(field && (field->flags & FIELD_FLAG_STATIC)) {
        jclass clazz = (jclass)(*env)->GetObjectField(env, fieldObj, fieldMembers.classID);

        if(!((*((struct ClassInfo **)clazz))->status & CLASS_STATUS_INITIALIZED) && !InitializeClass(env, (HEAPHANDLE)clazz)) return NULL;
    }
    return field;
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

/* The class of the values of a field, NULL = exception */
static jclass FieldClass(JNIEnv *env, struct FieldInfo *field) {
	char *type = field->type;
	char *copy;
	jclass retVal = NULL;
	int len;

	switch(type[0]) {
		case 'Z': return primitiveBoolean;
		case 'B': return primitiveByte;
		case 'C': return primitiveChar;
		case 'S': return primitiveShort;
		case 'I': return primitiveInt;
		case 'J': return primitiveLong;
		case 'F': return primitiveFloat;
		case 'D': return primitiveDouble;
		case '[': return (*env)->FindClass(env, type);
	}
	// "Ljava/lang/String;" -> "java/lang/String"
	len = strlen(type) - 2;
	copy = OSAllocMemory(len + 1);
	if(copy) {
		memcpy(copy, type + 1, len);
		copy[len] = 0;
		retVal = (*env)->FindClass(env, copy);
		OSFreeMemory(copy);
	}
	return retVal;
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
	struct FieldInfo *field = FindFieldInfo(env, (jobject)frame->locals[0], frame);

	if(field) frame->stack[frame->stackPointer++] = (unsigned long)FieldClass(env, field);
}

/* No access for a wrong object or a wrong type: always the same exception */
static int BadArgument(JNIEnv *env) {
	if(!(*env)->ExceptionOccurred(env))
		RaiseException(env, "java/lang/IllegalArgumentException", "argument type mismatch");
	return 0;
}

/**
 * This method checks the object a field is read from or written to
 *
 * @param env (JNIEnv *) the environment
 * @param frame (struct MethodFrame *) locals: the Field, the object
 * @param field (struct FieldInfo *) the field
 * @return 1 if the object has this field (static fields need no object)
 */
static int CheckObject(JNIEnv *env, struct MethodFrame *frame, struct FieldInfo *field) {
	JavaVM *vm = (*env)->reserved0;
	jobject obj = (jobject)frame->locals[1];
	struct ClassInfo *clInfo;

	if(field->flags & FIELD_FLAG_STATIC) return 1;
	if(!obj) {
		RaiseException(env, "java/lang/NullPointerException", NULL);
		return 0;
	}
	// most objects are of the class that has the field, not of a subclass
	clInfo = GetHeapAddress(*vm, (HEAPHANDLE)((struct ObjectInfo *)GetHeapAddress(*vm, (HEAPHANDLE)obj))->clazz);
	if(field >= clInfo->instanceVars && field < clInfo->instanceVars + clInfo->instanceVarCount) return 1;
	if(!(*env)->IsInstanceOf(env, obj, (jclass)(*env)->GetObjectField(env, (jobject)frame->locals[0], fieldMembers.classID)))
		return BadArgument(env);
	return 1;
}

/**
 * This method reads the field of a Field object
 *
 * @param env (JNIEnv *) the environment
 * @param frame (struct MethodFrame *) locals: the Field, the object
 * @param value (jvalue *) receives the content
 * @return the type of the field ('L' for arrays, too), 0 = exception
 */
static char ReadField(JNIEnv *env, struct MethodFrame *frame, jvalue *value) {
	JavaVM *vm = (*env)->reserved0;
	struct FieldInfo *field = FindUsableField(env, (jobject)frame->locals[0], frame);
	jobject obj = (jobject)frame->locals[1];
	unsigned long *ptr;

	if(!field || !CheckObject(env, frame, field)) return 0;

	if(field->flags & FIELD_FLAG_STATIC) *value = field->value;
	else {
		// small types fill a slot of 32 bits
		ptr = (unsigned long *)((int)LockHeapMem(*vm, (HEAPHANDLE)obj) + field->position);
		switch(field->type[0]) {
			case 'Z': value->z = *ptr; break;
			case 'B': value->b = *ptr; break;
			case 'C': value->c = *ptr; break;
			case 'S': value->s = *ptr; break;
			case 'J':
			case 'D': value->j = *(jlong *)ptr; break;
			default:  value->i = *ptr;
		}
		UnlockHeapMem(*vm, (HEAPHANDLE)obj);
	}
	return field->type[0] == '[' ? 'L' : field->type[0];
}

/**
 * This method finds the field of a Field object for a change
 *
 * @param env (JNIEnv *) the environment
 * @param frame (struct MethodFrame *) locals: the Field, the object
 * @return the field, NULL = exception
 */
static struct FieldInfo *FindWritableField(JNIEnv *env, struct MethodFrame *frame) {
	static jfieldID accessible = 0;
	jobject fieldObj = (jobject)frame->locals[0];
	struct FieldInfo *field = FindUsableField(env, fieldObj, frame);

	if(!field || !CheckObject(env, frame, field)) return NULL;

	if(field->flags & FIELD_FLAG_FINAL) {
		// only allowed after setAccessible(true), and never for static fields
		if(!accessible)
			accessible = (*env)->GetFieldID(env, (*env)->GetObjectClass(env, fieldObj), "flag", "Z");
		if((field->flags & FIELD_FLAG_STATIC) || !accessible || !(*env)->GetBooleanField(env, fieldObj, accessible)) {
			if(!(*env)->ExceptionOccurred(env))
				RaiseException(env, "java/lang/IllegalAccessException", "Field is final");
			return NULL;
		}
	}
	return field;
}

/* Stores a value that has the type of the field already */
static void StoreValue(JNIEnv *env, struct MethodFrame *frame, struct FieldInfo *field, jvalue *value) {
	JavaVM *vm = (*env)->reserved0;
	jobject obj = (jobject)frame->locals[1];
	unsigned long *ptr;

	if(field->flags & FIELD_FLAG_STATIC) field->value = *value;
	else {
		ptr = (unsigned long *)((int)LockHeapMem(*vm, (HEAPHANDLE)obj) + field->position);
		switch(field->type[0]) {
			case 'Z': *ptr = value->z; break;
			case 'B': *ptr = (signed long)value->b; break;
			case 'C': *ptr = value->c; break;
			case 'S': *ptr = (signed long)value->s; break;
			case 'J':
			case 'D': *(jlong *)ptr = value->j; break;
			default:  *ptr = value->i;
		}
		UnlockHeapMem(*vm, (HEAPHANDLE)obj);
	}
}

/* The getXxx methods: read the field as a value of this type */
static void GetAs(JNIEnv *env, struct MethodFrame *frame, char type) {
	jvalue value;
	char fieldType = ReadField(env, frame, &value);

	if(!fieldType) return;
	if(!WidenPrimitive(&value, fieldType, type)) {
		BadArgument(env);
		return;
	}
	switch(type) {
		case 'Z': frame->stack[frame->stackPointer++] = value.z; break;
		case 'B': frame->stack[frame->stackPointer++] = (signed long)value.b; break;
		case 'C': frame->stack[frame->stackPointer++] = value.c; break;
		case 'S': frame->stack[frame->stackPointer++] = (signed long)value.s; break;
		case 'J':
		case 'D':
			((jlong *)&frame->stack[frame->stackPointer])[0] = value.j;
			frame->stackPointer += 2;
			break;
		default:  frame->stack[frame->stackPointer++] = value.i;
	}
}

/* The setXxx methods: the argument of this type is in locals[2] */
static void SetFrom(JNIEnv *env, struct MethodFrame *frame, char type) {
	jvalue value;
	struct FieldInfo *field = FindWritableField(env, frame);

	if(!field) return;
	switch(type) {
		case 'Z': value.z = frame->locals[2] ? JNI_TRUE : JNI_FALSE; break;
		case 'B': value.b = frame->locals[2]; break;
		case 'C': value.c = frame->locals[2]; break;
		case 'S': value.s = frame->locals[2]; break;
		case 'J':
		case 'D': value.j = ((jlong *)&frame->locals[2])[0]; break;
		default:  value.i = frame->locals[2];
	}
	if(WidenPrimitive(&value, type, field->type[0])) StoreValue(env, frame, field, &value);
	else BadArgument(env);
}

/**
 * This method returns the content of a field, primitive values as an
 * object (Integer, Boolean, ...)
 *
 * Class:	java.lang.reflect.Field
 * Method:	get
 * Type:	(Ljava/lang/Object;)Ljava/lang/Object;
 *
 * @param env (JNIEnv *) the environment
 * @param frame (struct MethodFrame *)
 */
void JAmiga_java_lang_reflect_Field_get(JNIEnv *env, struct MethodFrame *frame) {
	jvalue value;
	char type = ReadField(env, frame, &value);
	jobject retVal;

	if(!type) return;
	retVal = type == 'L' ? value.l : BoxPrimitive(env, type, &value);
	if(type != 'L' && !retVal) return;	// (no memory)
	frame->stack[frame->stackPointer++] = (unsigned long)retVal;
}

/**
 * This method sets the content of a field, primitive values are taken out
 * of their object
 *
 * Class:	java.lang.reflect.Field
 * Method:	set
 * Type:	(Ljava/lang/Object;Ljava/lang/Object;)V
 *
 * @param env (JNIEnv *) the environment
 * @param frame (struct MethodFrame *)
 */
void JAmiga_java_lang_reflect_Field_set(JNIEnv *env, struct MethodFrame *frame) {
	jobject obj = (jobject)frame->locals[2];
	struct FieldInfo *field = FindWritableField(env, frame);
	jclass clazz;
	jvalue value;

	if(!field) return;
	if(field->type[0] == 'L' || field->type[0] == '[') {
		if(obj) {
			clazz = FieldClass(env, field);
			if(!clazz) return;
			if(!(*env)->IsInstanceOf(env, obj, clazz)) {
				BadArgument(env);
				return;
			}
		}
		value.l = obj;
	}
	else if(UnboxPrimitive(env, obj, &value, field->type[0]) != JNI_OK) {
		BadArgument(env);
		return;
	}
	StoreValue(env, frame, field, &value);
}

/* getBoolean(Object) ... getDouble(Object) and
   setBoolean(Object, boolean) ... setDouble(Object, double) */
void JAmiga_java_lang_reflect_Field_getBoolean(JNIEnv *env, struct MethodFrame *frame) { GetAs(env, frame, 'Z'); }
void JAmiga_java_lang_reflect_Field_getByte(JNIEnv *env, struct MethodFrame *frame) { GetAs(env, frame, 'B'); }
void JAmiga_java_lang_reflect_Field_getChar(JNIEnv *env, struct MethodFrame *frame) { GetAs(env, frame, 'C'); }
void JAmiga_java_lang_reflect_Field_getShort(JNIEnv *env, struct MethodFrame *frame) { GetAs(env, frame, 'S'); }
void JAmiga_java_lang_reflect_Field_getInt(JNIEnv *env, struct MethodFrame *frame) { GetAs(env, frame, 'I'); }
void JAmiga_java_lang_reflect_Field_getLong(JNIEnv *env, struct MethodFrame *frame) { GetAs(env, frame, 'J'); }
void JAmiga_java_lang_reflect_Field_getFloat(JNIEnv *env, struct MethodFrame *frame) { GetAs(env, frame, 'F'); }
void JAmiga_java_lang_reflect_Field_getDouble(JNIEnv *env, struct MethodFrame *frame) { GetAs(env, frame, 'D'); }

void JAmiga_java_lang_reflect_Field_setBoolean(JNIEnv *env, struct MethodFrame *frame) { SetFrom(env, frame, 'Z'); }
void JAmiga_java_lang_reflect_Field_setByte(JNIEnv *env, struct MethodFrame *frame) { SetFrom(env, frame, 'B'); }
void JAmiga_java_lang_reflect_Field_setChar(JNIEnv *env, struct MethodFrame *frame) { SetFrom(env, frame, 'C'); }
void JAmiga_java_lang_reflect_Field_setShort(JNIEnv *env, struct MethodFrame *frame) { SetFrom(env, frame, 'S'); }
void JAmiga_java_lang_reflect_Field_setInt(JNIEnv *env, struct MethodFrame *frame) { SetFrom(env, frame, 'I'); }
void JAmiga_java_lang_reflect_Field_setLong(JNIEnv *env, struct MethodFrame *frame) { SetFrom(env, frame, 'J'); }
void JAmiga_java_lang_reflect_Field_setFloat(JNIEnv *env, struct MethodFrame *frame) { SetFrom(env, frame, 'F'); }
void JAmiga_java_lang_reflect_Field_setDouble(JNIEnv *env, struct MethodFrame *frame) { SetFrom(env, frame, 'D'); }
