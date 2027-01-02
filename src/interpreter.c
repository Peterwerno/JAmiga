/*
 * File:    src/interpreter.c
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
 * This file implements the Java Bytecode interpreter
 */

#include <string.h>
#include <math.h>
#include "config.h"
#include "interpreter.h"
#include "class.h"
#include "jnienv.h"
#include "monitor.h"
#include "jni.h"
#include "runtime.h"
#include "mnemonics.h"
#include "jit.h"
#include "gc.h"
#include "jconv.h"
#include "ctrlc.h"
#include "java_lang_VMSystem.h"

volatile int debug=0;	// DEBUG_... (ctrlc.h)

/* For the case that there is not even enough memory for an OutOfMemoryError */
static jobject spareNoMemory = NULL;

/**
 * Makes the spare OutOfMemoryError while the VM starts. Its constructor does
 * not run: a stack trace from here would only be misleading.
 *
 * @param env (JNIEnv *) the environment
 */
void MakeSpareNoMemory(JNIEnv *env) {
	jclass clazz = (*env)->FindClass(env, "java/lang/OutOfMemoryError");

	spareNoMemory = clazz ? (*env)->AllocObject(env, clazz) : NULL;
	if(spareNoMemory) ((struct JavaHeapEntry *)spareNoMemory)->status |= MEM_STATUS_ALWAYSREACHED;
}

/**
 * This method raises an exception into the current environment
 *
 * @param env (JNIEnv *) the environment
 * @param clName (const char *) the name of the exception class
 * @param info (const char *) additional information
 */
void RaiseException(JNIEnv *env, const char *clName, const char *info) {
	struct VMThread *thrd = (struct VMThread *)(*env)->reserved1;
	jclass clazz;
	int noMemory = !strcmp(clName, "java/lang/OutOfMemoryError");

	// The exception itself needs some memory
	if(noMemory) osMemEmergency++;
	// No frame for a call: too many of them (see CreateNewFrame)
	if(thrd->heapFrames >= VMTHREAD_MAX_FRAMES && noMemory)
		clName = "java/lang/StackOverflowError";
	// Making the exception takes some frames as well
	thrd->heapFrames -= 100;
	clazz = (*env)->FindClass(env, clName);
	if(clazz) (*env)->ThrowNew(env, clazz, info);
	thrd->heapFrames += 100;
	if(noMemory) {
		osMemEmergency--;
		// Without an exception the program would go on with a null reference
		if(!thrd->exception) thrd->exception = (HEAPHANDLE)spareNoMemory;
	}
}

/* The same with a number as the message: an array index or size */
void RaiseNumber(JNIEnv *env, const char *clName, long number) {
	char text[16];

	sprintf(text, "%ld", number);
	RaiseException(env, clName, text);
}

#ifdef JAMIGA_JDK17
#define RAISE_INDEX RaiseIndex(env, array, index)
static void RaiseIndex(JNIEnv *env, jarray array, int index) {
	char text[80];

	sprintf(text, "Index %d out of bounds for length %d", index, (int)(*env)->GetArrayLength(env, array));
	RaiseException(env, "java/lang/ArrayIndexOutOfBoundsException", text);
}
#else
#define RAISE_INDEX RaiseNumber(env, "java/lang/ArrayIndexOutOfBoundsException", index)
#endif

/* The name of an object's class as Java writes it, shortened if necessary */
static char *ClassNameOf(HEAPHANDLE object, char *buf, int size) {
	struct ClassInfo *cl = *(struct ClassInfo **)(*(struct ObjectInfo **)object)->clazz;
	int i;

	for(i = 0; i < size - 1 && cl->className[i]; i++) buf[i] = cl->className[i] == '/' ? '.' : cl->className[i];
	buf[i] = 0;
	return buf;
}

/**
 * ClassCastException with the names of both classes
 *
 * @param object (jobject) the object
 * @param index (int) the class it is not: number in the constant pool of the method's class
 */
void RaiseCastError(JNIEnv *env, struct MethodInfo *method, int index, jobject object) {
	struct ClassInfo *cl = *(struct ClassInfo **)method->clazz;
	struct ConstPoolClassContent *target = (struct ConstPoolClassContent *)cl->constPool[index].content;
	const char *name = (const char *)cl->constPool[target->nameIndex].content;
	char text[300];
	int n;

	// The class could not be loaded: that is the error
	if((*env)->ExceptionOccurred(env)) return;
#ifdef JAMIGA_JDK17
	if(target->classHandle) {
		Java17CastError(env, (*(struct ObjectInfo **)object)->clazz, (HEAPHANDLE)target->classHandle);
		return;
	}
#endif
	ClassNameOf((HEAPHANDLE)object, text, 140);
	strcat(text, " cannot be cast to ");
	for(n = strlen(text); n < (int)sizeof(text) - 1 && *name; name++) text[n++] = *name == '/' ? '.' : *name;
	text[n] = 0;
	RaiseException(env, "java/lang/ClassCastException", text);
}

/* Remembers a class whose objects may be stored in the arrays of this class.
   storePass is what native code looks at first. */
static void StorePassed(struct ClassInfo *arrayClass, HEAPHANDLE clazz) {
	arrayClass->storeMore[2] = arrayClass->storeMore[1];
	arrayClass->storeMore[1] = arrayClass->storeMore[0];
	arrayClass->storeMore[0] = arrayClass->storePass;
	arrayClass->storePass = clazz;
}

/**
 * May this object be stored in the array? If not, there is an
 * ArrayStoreException afterwards.
 *
 * @param array (struct ArrayObjectInfo *) an array of references
 * @param value (HEAPHANDLE) the object or null
 */
int JaCanStore(JNIEnv *env, struct ArrayObjectInfo *array, HEAPHANDLE value) {
	struct ClassInfo *cl = *(struct ClassInfo **)array->object.clazz;
	HEAPHANDLE clazz, elements;
	char text[200];

	if(cl->storeAny || !value) return 1;
	clazz = (*(struct ObjectInfo **)value)->clazz;
	if(clazz == cl->storePass || clazz == cl->storeMore[0] || clazz == cl->storeMore[1] || clazz == cl->storeMore[2]) return 1;
	elements = cl->elementClass;
	if(!elements) return 1;
	if((*env)->IsAssignableFrom(env, (jclass)clazz, (jclass)elements) == JNI_TRUE) {
		StorePassed(cl, clazz);
		return 1;
	}
	RaiseException(env, "java/lang/ArrayStoreException", ClassNameOf(value, text, sizeof(text)));
	return 0;
}

/*
 * The same for native code, for classes that are not storePass (JitStoreStub):
 * 0 = the interpreter has to do it. That is so for arrays of arrays, too, where
 * the check may have to load classes.
 */
long JitStoreCheck(JNIEnv *env, struct ClassInfo *arrayClass, HEAPHANDLE clazz) {
	HEAPHANDLE elements = arrayClass->elementClass;

	if(!elements) return 1;
	if((*(struct ClassInfo **)elements)->accessFlags & CLASS_FLAG_ARRAY) return 0;
	if((*env)->IsAssignableFrom(env, (jclass)clazz, (jclass)elements) != JNI_TRUE) return 0;
	StorePassed(arrayClass, clazz);
	return 1;
}

/*
 * NoSuchMethodError/NoSuchFieldError naming the member ("Class.name(desc)"),
 * so a failing program says what it missed
 */
#ifdef JAMIGA_JDK17
/* As the JDK writes a type: "java.lang.String[]"; returns the end of the descriptor */
static const char *AddType(char *msg, int size, const char *desc) {
	static const char names[] = "Zboolean Bbyte Cchar Sshort Iint Jlong Ffloat Ddouble Vvoid ";
	int arrays = 0, len = strlen(msg);
	const char *p;

	while(*desc == '[') desc++, arrays++;
	if(*desc == 'L') {
		for(desc++; *desc && *desc != ';'; desc++) if(len < size - 1) msg[len++] = *desc == '/' ? '.' : *desc;
	}
	else for(p = names; *p; p++) if(*p == *desc && (p == names || p[-1] == ' ')) {
		while(*++p != ' ') if(len < size - 1) msg[len++] = *p;
		break;
	}
	while(arrays-- > 0 && len < size - 2) msg[len++] = '[', msg[len++] = ']';
	msg[len] = 0;
	return *desc ? desc + 1 : desc;
}

static void RaiseMemberError(JNIEnv *env, const char *clName, const char *cls, const char *name, const char *desc) {
	char msg[400];
	const char *p;
	int len;

	if(!cls || !name || !desc || *desc != '(' || !(p = strchr(desc, ')'))) {
		RaiseException(env, clName, name ? name : "?");
		return;
	}
	strcpy(msg, "'");
	AddType(msg, sizeof(msg), p + 1);
	len = strlen(msg);
	snprintf(msg + len, sizeof(msg) - len, " %s.%s(", cls, name);
	for(; msg[len] && msg[len] != '('; len++) if(msg[len] == '/') msg[len] = '.';
	for(desc++; *desc && *desc != ')';) {
		desc = AddType(msg, sizeof(msg), desc);
		if(*desc != ')') strncat(msg, ", ", sizeof(msg) - strlen(msg) - 1);
	}
	strncat(msg, ")'", sizeof(msg) - strlen(msg) - 1);
	RaiseException(env, clName, msg);
}
#else
static void RaiseMemberError(JNIEnv *env, const char *clName, const char *cls, const char *name, const char *desc) {
	char msg[200];
	int len = 0;
	const char *parts[3];
	int k;

	parts[0] = cls ? cls : "?";
	parts[1] = name ? name : "?";
	parts[2] = desc ? desc : "";
	for(k = 0; k < 3; k++) {
		const char *p = parts[k];
		if(k == 1 && len < (int)sizeof(msg) - 1) msg[len++] = '.';
		while(*p && len < (int)sizeof(msg) - 1) {
			msg[len++] = (k == 0 && *p == '/') ? '.' : *p;
			p++;
		}
	}
	msg[len] = 0;
	RaiseException(env, clName, msg);
}
#endif

#ifndef JAMIGA_JDK17
/* Lambdas and what else needs java.lang.invoke */
static void NoDynamicYet(JNIEnv *env) {
	RaiseException(env, "java/lang/LinkageError", "JAmiga does not know invokedynamic yet");
}
#endif

/*
 * The class of a constant pool entry, cached in the entry once the class
 * is completely loaded: FindClass by name (loader semaphore, hash, string
 * compare) cost about 1,200 cycles on every new, anewarray, checkcast and
 * instanceof, and for every method and field that is used the first time.
 * The class loader of the class with the entry finds it. NULL: exception.
 */
static jclass CachedClass(JNIEnv *env, struct ClassInfo *clInf, struct ConstPoolClassContent *classCP) {
	JavaVM *vm = (JavaVM *)(*env)->reserved0;
	jclass clazz = (jclass)classCP->classHandle;
	struct ClassInfo *newInf;
	char *name;
	unsigned long refused = osMemRefused;

	if(clazz) return clazz;
	name = (char *)clInf->constPool[classCP->nameIndex].content;
	clazz = JaFindClass(env, clInf->loader, name);
	if(!clazz) {
		JaRaiseNoClass(env, name, refused);
		return NULL;
	}
	newInf = (struct ClassInfo *)GetHeapAddress(*vm, (HEAPHANDLE)clazz);
	if(newInf && (newInf->status & CLASS_STATUS_NUMBERED)) classCP->classHandle = clazz;
	return clazz;
}

#ifdef JAMIGA_JDK17
/* For java17/invoke.c */
jclass Java17PoolClass(JNIEnv *env, struct ClassInfo *cl, int index) {
	return CachedClass(env, cl, (struct ConstPoolClassContent *)cl->constPool[index].content);
}
#endif

/* The entity ID (name and type) of a constant pool entry, see NumberEntity() */
static int EntityOf(JavaVM *vm, struct ClassInfo *clInf, struct ConstPoolNameAndTypeContent *nameAndTypeCP) {
	if(nameAndTypeCP->entityID < 0)
		nameAndTypeCP->entityID = NumberEntity(vm, (char *)clInf->constPool[nameAndTypeCP->nameIndex].content, (char *)clInf->constPool[nameAndTypeCP->descriptorIndex].content);
	return nameAndTypeCP->entityID;
}

/**
 * This method pushes a value from an instance field onto the stack
 *
 * @param env (JNIEnv *) the environment
 * @param method (struct MethodInfo *) method
 * @param frame (struct MethodFrame *) the frame
 * @param fieldDesc (int) a link into the constPool describing the field
 */
void Jop_GetField(JNIEnv *env, struct MethodInfo *method, struct MethodFrame *frame, int fieldDesc) {
    JavaVM *vm = (JavaVM *)(*env)->reserved0;
    struct ClassInfo *clInfo = (struct ClassInfo *)GetHeapAddress(*vm, method->clazz);
    struct ConstPoolRefContent *refCP;
    struct ConstPoolClassContent *classCP;
    struct ConstPoolNameAndTypeContent *nameAndTypeCP;
    struct ObjectInfo *objInf;
    struct FieldInfo *fieldRef;
    jclass clazz;
    jobject obj;
    int i;
    unsigned long *addr;

    if((fieldDesc <= 0) || (fieldDesc >= clInfo->constPoolCount) ||
       (clInfo->constPool[fieldDesc].type != CONSTPOOL_TYPE_FIELDREF)) {
        JA_DEBUGTRACE("Interpreter.exception.1\n");
        RaiseException(env, "java/lang/ClassFormatError", "Constant Pool Access out of range");
        return;
    }
    refCP = (struct ConstPoolRefContent *)clInfo->constPool[fieldDesc].content;

    if(!refCP->reference) {
        struct ClassInfo *clInf;

        // Obtain reference if it wasn't there before!
        if((refCP->classIndex <= 0) || (refCP->classIndex >= clInfo->constPoolCount) || (clInfo->constPool[refCP->classIndex].type != CONSTPOOL_TYPE_CLASS) ||
           (refCP->nameAndTypeIndex <= 0) || (refCP->nameAndTypeIndex >= clInfo->constPoolCount) || (clInfo->constPool[refCP->nameAndTypeIndex].type != CONSTPOOL_TYPE_NAMEANDTYPE)) {
        JA_DEBUGTRACE("Interpreter.exception.2\n");
            RaiseException(env, "java/lang/ClassFormatError", NULL);
            return;
        }
        classCP = (struct ConstPoolClassContent *)clInfo->constPool[refCP->classIndex].content;
        nameAndTypeCP = (struct ConstPoolNameAndTypeContent *)clInfo->constPool[refCP->nameAndTypeIndex].content;
        if(!classCP || (classCP->nameIndex <= 0) || (classCP->nameIndex >= clInfo->constPoolCount) || (clInfo->constPool[classCP->nameIndex].type != CONSTPOOL_TYPE_UTF8) ||
           !nameAndTypeCP || (nameAndTypeCP->nameIndex <= 0) || (nameAndTypeCP->nameIndex >= clInfo->constPoolCount) || (clInfo->constPool[nameAndTypeCP->nameIndex].type != CONSTPOOL_TYPE_UTF8) ||
           (nameAndTypeCP->descriptorIndex <= 0) || (nameAndTypeCP->descriptorIndex >= clInfo->constPoolCount) || (clInfo->constPool[nameAndTypeCP->descriptorIndex].type != CONSTPOOL_TYPE_UTF8)) {
        JA_DEBUGTRACE("Interpreter.exception.3\n");
            RaiseException(env, "java/lang/ClassFormatError", NULL);
            return;
        }

        clazz = CachedClass(env, clInfo, classCP);
        if(!clazz) return;
        if(!classCP->clInfo) {
            classCP->clInfo = GetHeapAddress(*vm, (HEAPHANDLE)clazz);
        }
        clInf = GetHeapAddress(*vm, (HEAPHANDLE)clazz);
        EntityOf(vm, clInfo, nameAndTypeCP);
        while(!refCP->reference) {
            for(i=0; i<clInf->instanceVarCount; i++) {
                if(clInf->instanceVars[i].entityID == nameAndTypeCP->entityID) {
                    refCP->reference = &(clInf->instanceVars[i]);
                    break;
                }
            }
            if(!refCP->reference) {
                if(clInf->superClass) {
                    clInf = GetHeapAddress(*vm, clInf->superClass);
                }
                else break;
            }
        }
    }
    fieldRef = (struct FieldInfo *)refCP->reference;
    obj = (jobject)frame->stack[--frame->stackPointer];
    objInf = GetHeapAddress(*vm, (HEAPHANDLE)obj);
    if(!objInf) {
        RaiseException(env, "java/lang/NullPointerException", NULL);
        return;
    }
    addr = ((unsigned long *)((int)objInf + fieldRef->position));
    switch(fieldRef->type[0]) {
        case 'Z':
            frame->stack[frame->stackPointer++] = *addr==JNI_TRUE?JNI_TRUE:JNI_FALSE;
            break;
        case 'B':
            frame->stack[frame->stackPointer++] = (signed long)((signed char)(*addr));
            break;
        case 'C':
            frame->stack[frame->stackPointer++] = *addr & 0x0000FFFF;
            break;
        case 'S':
            frame->stack[frame->stackPointer++] = (signed long)((signed short)(*addr));
            break;
        case 'I':
        case 'L':
        case '[':
        case 'F':
            frame->stack[frame->stackPointer++] = *addr;
            break;

        case 'J':
        case 'D':
            frame->stack[frame->stackPointer++] = *addr++;
            frame->stack[frame->stackPointer++] = *addr;
            break;
    }

}

/**
 * This method puts a value into an instance field
 *
 * @param env (JNIEnv *) the environment
 * @paran method (struct MethodInfo *) the method that is currntly run
 * @param frame (struct MethodFrame *) the frame containing the data
 * @param fieldDesc (int) a link into the constPool describing the field
 */
void Jop_PutField(JNIEnv *env, struct MethodInfo *method, struct MethodFrame *frame, int fieldDesc) {
    JavaVM *vm = (JavaVM *)(*env)->reserved0;
    struct ClassInfo *clInfo = (struct ClassInfo *)GetHeapAddress(*vm, method->clazz);
    struct ConstPoolRefContent *refCP;
    struct ConstPoolClassContent *classCP;
    struct ConstPoolNameAndTypeContent *nameAndTypeCP;
    struct ObjectInfo *objInf;
    struct FieldInfo *fieldRef;
    jclass clazz;
    jobject obj;
    int i;
    unsigned long *addr;

    if((fieldDesc <= 0) || (fieldDesc >= clInfo->constPoolCount) ||
       (clInfo->constPool[fieldDesc].type != CONSTPOOL_TYPE_FIELDREF)) {
        JA_DEBUGTRACE("Interpreter.exception.4\n");
        RaiseException(env, "java/lang/VirtualMachineError", "Constant Pool Access out of range");
        return;
    }

    refCP = (struct ConstPoolRefContent *)clInfo->constPool[fieldDesc].content;
    if(!refCP->reference) {
        struct ClassInfo *clInf;

        // Obtain reference if it wasn't there before!
        if((refCP->classIndex <= 0) || (refCP->classIndex >= clInfo->constPoolCount) || (clInfo->constPool[refCP->classIndex].type != CONSTPOOL_TYPE_CLASS) ||
           (refCP->nameAndTypeIndex <= 0) || (refCP->nameAndTypeIndex >= clInfo->constPoolCount) || (clInfo->constPool[refCP->nameAndTypeIndex].type != CONSTPOOL_TYPE_NAMEANDTYPE)) {
        JA_DEBUGTRACE("Interpreter.exception.5\n");
            RaiseException(env, "java/lang/ClassFormatError", NULL);
            return;
        }
        classCP = (struct ConstPoolClassContent *)clInfo->constPool[refCP->classIndex].content;
        nameAndTypeCP = (struct ConstPoolNameAndTypeContent *)clInfo->constPool[refCP->nameAndTypeIndex].content;
        if(!classCP || (classCP->nameIndex <= 0) || (classCP->nameIndex >= clInfo->constPoolCount) || (clInfo->constPool[classCP->nameIndex].type != CONSTPOOL_TYPE_UTF8) ||
           !nameAndTypeCP || (nameAndTypeCP->nameIndex <= 0) || (nameAndTypeCP->nameIndex >= clInfo->constPoolCount) || (clInfo->constPool[nameAndTypeCP->nameIndex].type != CONSTPOOL_TYPE_UTF8) ||
           (nameAndTypeCP->descriptorIndex <= 0) || (nameAndTypeCP->descriptorIndex >= clInfo->constPoolCount) || (clInfo->constPool[nameAndTypeCP->descriptorIndex].type != CONSTPOOL_TYPE_UTF8)) {
        JA_DEBUGTRACE("Interpreter.exception.6\n");
            RaiseException(env, "java/lang/ClassFormatError", NULL);
            return;
        }

        clazz = CachedClass(env, clInfo, classCP);
        if(!clazz) return;
        if(!classCP->clInfo) {
            classCP->clInfo = GetHeapAddress(*vm, (HEAPHANDLE)clazz);
        }
        clInf = GetHeapAddress(*vm, (HEAPHANDLE)clazz);
        EntityOf(vm, clInfo, nameAndTypeCP);
        while(!refCP->reference) {
            for(i=0; i<clInf->instanceVarCount; i++) {
                if(clInf->instanceVars[i].entityID == nameAndTypeCP->entityID) {
                    refCP->reference = &(clInf->instanceVars[i]);
                    break;
                }
            }
            if(!refCP->reference) {
                if(clInf->superClass) {
                    clInf = GetHeapAddress(*vm, clInf->superClass);
                }
                else break;
            }
        }
    }
    fieldRef = (struct FieldInfo *)refCP->reference;
    if((fieldRef->type[0] == 'J') || (fieldRef->type[0] == 'D'))
       obj = (jobject)frame->stack[frame->stackPointer-3];
    else
       obj = (jobject)frame->stack[frame->stackPointer-2];
    objInf = GetHeapAddress(*vm, (HEAPHANDLE)obj);
    if(!objInf) {
        RaiseException(env, "java/lang/NullPointerException", NULL);
        return;
    }
    addr = ((unsigned long *)((int)objInf + fieldRef->position));
    switch(fieldRef->type[0]) {
        case 'Z':
        case 'B':
        case 'C':
        case 'S':
        case 'I':
        case 'L':
        case '[':
        case 'F':
            *addr = (unsigned long)frame->stack[frame->stackPointer-1];
            frame->stackPointer-=2;
            break;

        case 'J':
        case 'D':
            *addr++ = (unsigned long)frame->stack[frame->stackPointer-2];
            *addr   = (unsigned long)frame->stack[frame->stackPointer-1];
            frame->stackPointer-=3;
            break;
    }

}

/**
 * Looks for a static field: first in the class itself, then in its
 * interfaces (constants), then in the superclass. The class that has it gets
 * initialized.
 *
 * @param env (JNIEnv *) the environment
 * @param clInfo (struct ClassInfo *) the class
 * @param entityID (int) its name and type
 * @return the field or NULL
 */
static struct FieldInfo *FindStaticField(JNIEnv *env, struct ClassInfo *clInfo, int entityID) {
    JavaVM *vm = (JavaVM *)(*env)->reserved0;
    struct FieldInfo *found;
    int i;

    for(;;) {
        for(i=0; i<clInfo->classVarCount; i++)
            if(clInfo->classVars[i].entityID == entityID) return &(clInfo->classVars[i]);
        for(i=0; i<clInfo->interfaceCount; i++) {
            struct ClassInfo *inter = GetHeapAddress(*vm, clInfo->interfaces[i]);
            found = FindStaticField(env, inter, entityID);
            if(found) {
                if(!(inter->status & CLASS_STATUS_INITIALIZED) && !InitializeClass(env, clInfo->interfaces[i])) return NULL;
                return found;
            }
        }
        if(!clInfo->superClass) return NULL;
        if(!InitializeClass(env, clInfo->superClass)) return NULL;
        clInfo = GetHeapAddress(*vm, clInfo->superClass);
    }
}

/**
 * This method pushes a value from a static field onto the stack
 *
 * @param env (JNIEnv *) the environment
 * @param method (struct MethodInfo *) method
 * @param frame (struct MethodFrame *) the frame
 * @param fieldDesc (int) a link into the constPool describing the field
 */
void Jop_GetStatic(JNIEnv *env, struct MethodInfo *method, struct MethodFrame *frame, int fieldDesc) {
    JavaVM *vm = (JavaVM *)(*env)->reserved0;
    struct ClassInfo *clInfo = (struct ClassInfo *)GetHeapAddress(*vm, method->clazz);
    struct ConstPoolRefContent *refCP;
    struct ConstPoolClassContent *classCP;
    struct ConstPoolNameAndTypeContent *nameAndTypeCP;
    struct FieldInfo *fieldRef;
    jclass clazz;

    if((fieldDesc <= 0) || (fieldDesc >= clInfo->constPoolCount) || (clInfo->constPool[fieldDesc].type != CONSTPOOL_TYPE_FIELDREF)) {
        JA_DEBUGTRACE("Interpreter.exception.7\n");
        RaiseException(env, "java/lang/ClassFormatError", NULL);
        return;
    }
    // assume everything else is correct for now
    refCP = (struct ConstPoolRefContent *)clInfo->constPool[fieldDesc].content;
    if(!refCP->reference) {
        struct ClassInfo *clInf;

        if((refCP->classIndex <= 0) || (refCP->classIndex >= clInfo->constPoolCount) || (clInfo->constPool[refCP->classIndex].type != CONSTPOOL_TYPE_CLASS) || !clInfo->constPool[refCP->classIndex].content ||
           (refCP->nameAndTypeIndex <= 0) || (refCP->nameAndTypeIndex >= clInfo->constPoolCount) || (clInfo->constPool[refCP->nameAndTypeIndex].type != CONSTPOOL_TYPE_NAMEANDTYPE) || !clInfo->constPool[refCP->nameAndTypeIndex].content) {
        JA_DEBUGTRACE("Interpreter.exception.8\n");
            RaiseException(env, "java/lang/ClassFormatError", NULL);
            return;
        }

        classCP = (struct ConstPoolClassContent *)clInfo->constPool[refCP->classIndex].content;
        nameAndTypeCP = (struct ConstPoolNameAndTypeContent *)clInfo->constPool[refCP->nameAndTypeIndex].content;

        if((classCP->nameIndex <= 0) || (classCP->nameIndex >= clInfo->constPoolCount) || (clInfo->constPool[classCP->nameIndex].type != CONSTPOOL_TYPE_UTF8) || !clInfo->constPool[classCP->nameIndex].content ||
           (nameAndTypeCP->nameIndex <= 0) || (nameAndTypeCP->nameIndex >= clInfo->constPoolCount) || (clInfo->constPool[classCP->nameIndex].type != CONSTPOOL_TYPE_UTF8) || !clInfo->constPool[nameAndTypeCP->nameIndex].content ||
           (nameAndTypeCP->descriptorIndex <= 0) || (nameAndTypeCP->descriptorIndex >= clInfo->constPoolCount) || (clInfo->constPool[nameAndTypeCP->descriptorIndex].type != CONSTPOOL_TYPE_UTF8) || !clInfo->constPool[nameAndTypeCP->descriptorIndex].content) {
        JA_DEBUGTRACE("Interpreter.exception.9\n");
            RaiseException(env, "java/lang/ClassFormatError", NULL);
            return;
        }

        clazz = CachedClass(env, clInfo, classCP);
        if(!clazz) return;
        if(!classCP->clInfo) classCP->clInfo = GetHeapAddress(*vm, (HEAPHANDLE)clazz);
        // The class entry may have been resolved by an instruction that
        // does not initialize (getfield, checkcast, ...), so check here.
        if(!(classCP->clInfo->status & CLASS_STATUS_INITIALIZED) && !InitializeClass(env, clazz)) return;
        clInf = GetHeapAddress(*vm, (HEAPHANDLE)clazz);
        refCP->reference = FindStaticField(env, clInf, EntityOf(vm, clInfo, nameAndTypeCP));
        if(!refCP->reference) {
            // (or the initializer of an interface failed)
            if(!(*env)->ExceptionOccurred(env)) RaiseException(env, "java/lang/NoSuchFieldError", NULL);
            return;
        }
    }
    fieldRef = (struct FieldInfo *)refCP->reference;

    switch(fieldRef->type[0]) {
        case 'Z':
            frame->stack[frame->stackPointer++] = (signed long)fieldRef->value.z;
            break;
        case 'B':
            frame->stack[frame->stackPointer++] = (signed long)fieldRef->value.b;
            break;
        case 'C':
            frame->stack[frame->stackPointer++] = fieldRef->value.c;
            break;
        case 'S':
            frame->stack[frame->stackPointer++] = (signed long)fieldRef->value.s;
            break;
        case 'I':
        case 'L':
        case '[':
        case 'F':
            frame->stack[frame->stackPointer++] = fieldRef->value.i;
            break;

        case 'J':
        case 'D':
            ((unsigned long long *)&frame->stack[frame->stackPointer])[0] = fieldRef->value.j;
            frame->stackPointer+=2;
            break;
    }
}

/**
 * This method puts a value into a static field
 *
 * @param env (JNIEnv *) the environment
 * @paran method (struct MethodInfo *) the method that is currntly run
 * @param frame (struct MethodFrame *) the frame containing the data
 * @param fieldDesc (int) a link into the constPool describing the field
 */
void Jop_PutStatic(JNIEnv *env, struct MethodInfo *method, struct MethodFrame *frame, int fieldDesc) {
    JavaVM *vm = (JavaVM *)(*env)->reserved0;
    struct ClassInfo *clInfo = (struct ClassInfo *)GetHeapAddress(*vm, method->clazz);
    struct ConstPoolRefContent *refCP;
    struct ConstPoolClassContent *classCP;
    struct ConstPoolNameAndTypeContent *nameAndTypeCP;
    struct FieldInfo *fieldRef;
    jclass clazz;

    if((fieldDesc <= 0) || (fieldDesc >= clInfo->constPoolCount) || (clInfo->constPool[fieldDesc].type != CONSTPOOL_TYPE_FIELDREF)) {
        JA_DEBUGTRACE("Interpreter.exception.10\n");
        RaiseException(env, "java/lang/ClassFormatError", NULL);
        return;
    }
    // assume everything else is correct for now
    refCP = (struct ConstPoolRefContent *)clInfo->constPool[fieldDesc].content;
    if(!refCP->reference) {
        struct ClassInfo *clInf;

        if((refCP->classIndex <= 0) || (refCP->classIndex >= clInfo->constPoolCount) || (clInfo->constPool[refCP->classIndex].type != CONSTPOOL_TYPE_CLASS) || !clInfo->constPool[refCP->classIndex].content ||
           (refCP->nameAndTypeIndex <= 0) || (refCP->nameAndTypeIndex >= clInfo->constPoolCount) || (clInfo->constPool[refCP->nameAndTypeIndex].type != CONSTPOOL_TYPE_NAMEANDTYPE) || !clInfo->constPool[refCP->nameAndTypeIndex].content) {
        JA_DEBUGTRACE("Interpreter.exception.11\n");
            RaiseException(env, "java/lang/ClassFormatError", NULL);
            return;
        }

        classCP = (struct ConstPoolClassContent *)clInfo->constPool[refCP->classIndex].content;
        nameAndTypeCP = (struct ConstPoolNameAndTypeContent *)clInfo->constPool[refCP->nameAndTypeIndex].content;

        if((classCP->nameIndex <= 0) || (classCP->nameIndex >= clInfo->constPoolCount) || (clInfo->constPool[classCP->nameIndex].type != CONSTPOOL_TYPE_UTF8) || !clInfo->constPool[classCP->nameIndex].content ||
           (nameAndTypeCP->nameIndex <= 0) || (nameAndTypeCP->nameIndex >= clInfo->constPoolCount) || (clInfo->constPool[classCP->nameIndex].type != CONSTPOOL_TYPE_UTF8) || !clInfo->constPool[nameAndTypeCP->nameIndex].content ||
           (nameAndTypeCP->descriptorIndex <= 0) || (nameAndTypeCP->descriptorIndex >= clInfo->constPoolCount) || (clInfo->constPool[nameAndTypeCP->descriptorIndex].type != CONSTPOOL_TYPE_UTF8) || !clInfo->constPool[nameAndTypeCP->descriptorIndex].content) {
        JA_DEBUGTRACE("Interpreter.exception.12\n");
            RaiseException(env, "java/lang/ClassFormatError", NULL);
            return;
        }

        clazz = CachedClass(env, clInfo, classCP);
        if(!clazz) return;
        if(!classCP->clInfo) classCP->clInfo = GetHeapAddress(*vm, (HEAPHANDLE)clazz);
        // The class entry may have been resolved by an instruction that
        // does not initialize (getfield, checkcast, ...), so check here.
        if(!(classCP->clInfo->status & CLASS_STATUS_INITIALIZED) && !InitializeClass(env, clazz)) return;
        clInf = GetHeapAddress(*vm, (HEAPHANDLE)clazz);
        refCP->reference = FindStaticField(env, clInf, EntityOf(vm, clInfo, nameAndTypeCP));
        if(!refCP->reference) {
            // (or the initializer of an interface failed)
            if(!(*env)->ExceptionOccurred(env)) RaiseException(env, "java/lang/NoSuchFieldError", NULL);
            return;
        }
    }
    fieldRef = (struct FieldInfo *)refCP->reference;

    switch(fieldRef->type[0]) {
        case 'Z':
            fieldRef->value.z = (frame->stack[--frame->stackPointer]?JNI_TRUE:JNI_FALSE);
            break;
        case 'B':
            fieldRef->value.b = frame->stack[--frame->stackPointer];
            break;
        case 'C':
            fieldRef->value.c = frame->stack[--frame->stackPointer];
            break;
        case 'S':
            fieldRef->value.s = frame->stack[--frame->stackPointer];
            break;
        case 'I':
        case 'L':
        case '[':
        case 'F':
            fieldRef->value.i = frame->stack[--frame->stackPointer];
            break;

        case 'J':
        case 'D':
            fieldRef->value.j = ((unsigned long long *)(&frame->stack[frame->stackPointer-2]))[0];
            frame->stackPointer-=2;
            break;
    }
}

/**
 * Thie method loads data from the constant pool to the stack
 *
 * @param env (JNIEnv *) the environment
 * @param method (struct MethodInfo *) the method
 * @param frame (struct MethodFrame *) the frame
 * @param index (int) the index into the const pool
 * @param type (int) 1 = 32bit, 2 = 64 bit
 */
void LoadDataFromConstPool(JNIEnv *env, struct MethodInfo *method, struct MethodFrame *frame, int index, int type) {
	JavaVM *vm = (JavaVM *)(*env)->reserved0;
	struct ClassInfo *clazz = (struct ClassInfo *)GetHeapAddress(*vm, method->clazz);
	struct ConstPoolStringContent *strCP;
	struct ConstPoolIntegerContent *intCP;
	struct ConstPoolLongContent *longCP;
	jstring string;

	// First, check if index is consistent
	if((index <= 0) || (index >= clazz->constPoolCount)) {
        JA_DEBUGTRACE("Interpreter.exception.13\n");
		RaiseException(env, "java/lang/VirtualMachineError", "Constant Pool Access out of range");
		return;
	}

	switch(clazz->constPool[index].type) {
		case CONSTPOOL_TYPE_CLASS: {	// (since Java 5; it does not initialize the class)
			jclass value = CachedClass(env, clazz, (struct ConstPoolClassContent *)clazz->constPool[index].content);

			if(!value) return;
			if(frame->stackPointer >= frame->stackSize)
				RaiseException(env, "java/lang/StackOverflowError", NULL);
			else
				frame->stack[frame->stackPointer++] = (unsigned long)value;
			return;
		}

		case CONSTPOOL_TYPE_METHODHANDLE:
		case CONSTPOOL_TYPE_METHODTYPE:
		case CONSTPOOL_TYPE_DYNAMIC:
#ifdef JAMIGA_JDK17
			Java17LoadConstant(env, method, frame, index);
#else
			NoDynamicYet(env);
#endif
			return;

		case CONSTPOOL_TYPE_INTEGER:
		case CONSTPOOL_TYPE_FLOAT:
			if(type != 1) {
        JA_DEBUGTRACE("Interpreter.exception.14\n");
				RaiseException(env, "java/lang/ClassFormatError", NULL);
				return;
			}
			intCP = (struct ConstPoolIntegerContent *)clazz->constPool[index].content;
			frame->stack[frame->stackPointer++] = intCP->intValue;
			if(frame->stackPointer >= frame->stackSize) {
        JA_DEBUGTRACE("Interpreter.exception.15\n");
                            RaiseException(env, "java/lang/StackOverflowError", NULL);
                        }
			return;

		case CONSTPOOL_TYPE_LONG:
		case CONSTPOOL_TYPE_DOUBLE:
			if(type != 2) {
        JA_DEBUGTRACE("Interpreter.exception.16\n");
				RaiseException(env, "java/lang/ClassFormatError", NULL);
				return;
			}
			longCP = (struct ConstPoolLongContent *)clazz->constPool[index].content;
			if(frame->stackPointer+2 >= frame->stackSize) {
        JA_DEBUGTRACE("Interpreter.exception.17\n");
				RaiseException(env, "java/lang/StackOverflowError", NULL);
                        }
			else {
				frame->stack[frame->stackPointer++] = (unsigned long)(longCP->longValue>>32L);
				frame->stack[frame->stackPointer++] = (unsigned long)(longCP->longValue);
			}
			return;

		case CONSTPOOL_TYPE_STRING:
			if(type != 1) {
        JA_DEBUGTRACE("Interpreter.exception.18\n");
				RaiseException(env, "java/lang/StackOverflowError", NULL);
				return;
			}
			strCP = (struct ConstPoolStringContent *)clazz->constPool[index].content;
			index = strCP->stringIndex;
			if((index <= 0) || (index >= clazz->constPoolCount)) {
        JA_DEBUGTRACE("Interpreter.exception.19\n");
				RaiseException(env, "java/lang/ClassFormatError", NULL);
				return;
			}
			if(clazz->constPool[index].type != CONSTPOOL_TYPE_UTF8) {
        JA_DEBUGTRACE("Interpreter.exception.20\n");
				RaiseException(env, "java/lang/ClassFormatError", NULL);
				return;
			}
			// Literals are interned (the same String object each time)
			if(!strCP->string)
				strCP->string = InternString(env, (char *)clazz->constPool[index].content, NULL);
			string = (jstring)strCP->string;
			if(frame->stackPointer >= frame->stackSize) {
        JA_DEBUGTRACE("Interpreter.exception.21\n");
				RaiseException(env, "java/lang/StackOverflowError", NULL);
                        }
			else
				frame->stack[frame->stackPointer++] = (unsigned long)string;
			return;
	}
        JA_DEBUGTRACE("Interpreter.exception.22\n");
	RaiseException(env, "java/lang/ClassFormatException", NULL);
}

/**
 * This method returns the content of an array at a given position
 *
 * @param env (JNIEnv *) the environment
 * @param array (jintArray) the array
 * @param index (int) the position in the array
 * @return the array content
 */
unsigned long Jop_ArrayLoad(JNIEnv *env, jarray array, int index) {
	JavaVM *vm = (JavaVM *)(*env)->reserved0;
	struct ArrayObjectInfo *arrInf = (struct ArrayObjectInfo *)GetHeapAddress(*vm, (HEAPHANDLE)array);
	unsigned long retVal = 0;

	if(!arrInf) {
		RaiseException(env, "java/lang/NullPointerException", NULL);
		return 0;
	}
	if((index < 0) || (index >= arrInf->arrayLength)) {
        JA_DEBUGTRACE("Interpreter.exception.23\n");
		RAISE_INDEX;
		return retVal;
	}

	switch(ARRAY_FLAGS(arrInf)) {
		case ARRAY_TYPE_REF:
		case ARRAY_TYPE_FLOAT:
		case ARRAY_TYPE_INT:
			retVal = ((signed long *)((int)arrInf + sizeof(struct ArrayObjectInfo)))[index];
			break;

		case ARRAY_TYPE_BOOLEAN:
		case ARRAY_TYPE_BYTE:
			retVal = (signed long)(((signed char *)((int)arrInf + sizeof(struct ArrayObjectInfo)))[index]);
			break;

		case ARRAY_TYPE_CHAR:
			retVal = ((unsigned short *)((int)arrInf + sizeof(struct ArrayObjectInfo)))[index];
			break;

		case ARRAY_TYPE_SHORT:
			retVal = (signed long)(((signed short *)((int)arrInf + sizeof(struct ArrayObjectInfo)))[index]);
			break;

		default:
        JA_DEBUGTRACE("Interpreter.exception.24\n");
			RaiseException(env, "java/lang/ClassFormatException", NULL);
			break;
	}

	return retVal;
}

/**
 * This method returns the content of an array at a given position where
 * the array elements are 64bit wide
 *
 * @param env (JNIEnv *) the environment
 * @param array (jintArray) the array
 * @param index (int) the position in the array
 * @return the array content
 */
unsigned long long Jop_ArrayLoad64(JNIEnv *env, jarray array, int index) {
	JavaVM *vm = (JavaVM *)(*env)->reserved0;
	struct ArrayObjectInfo *arrInf = (struct ArrayObjectInfo *)GetHeapAddress(*vm, (HEAPHANDLE)array);
	unsigned long long retVal = 0;

	if(!arrInf) {
		RaiseException(env, "java/lang/NullPointerException", NULL);
		return 0;
	}
	if((index < 0) || (index >= arrInf->arrayLength)) {
        JA_DEBUGTRACE("Interpreter.exception.25\n");
		RAISE_INDEX;
		return retVal;
	}

	switch(ARRAY_FLAGS(arrInf)) {
		case ARRAY_TYPE_LONG:
		case ARRAY_TYPE_DOUBLE:
			retVal = ((unsigned long long *)((int)arrInf + sizeof(struct ArrayObjectInfo)))[index];
			break;

		default:
        JA_DEBUGTRACE("Interpreter.exception.26\n");
			RaiseException(env, "java/lang/ClassFormatException", NULL);
			break;
	}

	return retVal;
}

/**
 * This method stores a value in an array at a given position
 *
 * @param env (JNIEnv *) the environment
 * @param array (jintArray) the array
 * @param index (int) the position in the array
 * @param value (unsigned long) the new value
 */
void Jop_ArrayStore(JNIEnv *env, jarray array, int index, unsigned long value) {
	JavaVM *vm = (JavaVM *)(*env)->reserved0;
	struct ArrayObjectInfo *arrInf = (struct ArrayObjectInfo *)GetHeapAddress(*vm, (HEAPHANDLE)array);

	if(!arrInf) {
		RaiseException(env, "java/lang/NullPointerException", NULL);
		return;
	}
	if((index < 0) || (index >= arrInf->arrayLength)) {
        JA_DEBUGTRACE("Interpreter.exception.27\n");
		RAISE_INDEX;
		return;
	}

	switch(ARRAY_FLAGS(arrInf)) {
		case ARRAY_TYPE_REF:
			if(!JaCanStore(env, arrInf, (HEAPHANDLE)value)) break;
			/* fall through */
		case ARRAY_TYPE_FLOAT:
		case ARRAY_TYPE_INT:
			((signed long *)((int)arrInf + sizeof(struct ArrayObjectInfo)))[index] = (signed long)value;
			break;

		case ARRAY_TYPE_BOOLEAN:
		case ARRAY_TYPE_BYTE:
			((signed char *)((int)arrInf + sizeof(struct ArrayObjectInfo)))[index] = (signed char)value;
			break;

		case ARRAY_TYPE_CHAR:
			((unsigned short *)((int)arrInf + sizeof(struct ArrayObjectInfo)))[index] = (unsigned short)value;
			break;

		case ARRAY_TYPE_SHORT:
			((signed short *)((int)arrInf + sizeof(struct ArrayObjectInfo)))[index] = (signed short)value;
			break;

		default:
        JA_DEBUGTRACE("Interpreter.exception.28\n");
			RaiseException(env, "java/lang/ClassFormatException", NULL);
			break;
	}

}

/**
 * This method stores a value in an array at a given position where
 * the array elements are 64bit wide
 *
 * @param env (JNIEnv *) the environment
 * @param array (jintArray) the array
 * @param index (int) the position in the array
 * @param value (unsigned long long) the new value
 */
void Jop_ArrayStore64(JNIEnv *env, jarray array, int index, unsigned long long value) {
	JavaVM *vm = (JavaVM *)(*env)->reserved0;
	struct ArrayObjectInfo *arrInf = (struct ArrayObjectInfo *)GetHeapAddress(*vm, (HEAPHANDLE)array);

	if(!arrInf) {
		RaiseException(env, "java/lang/NullPointerException", NULL);
		return;
	}
	if((index < 0) || (index >= arrInf->arrayLength)) {
        JA_DEBUGTRACE("Interpreter.exception.29\n");
		RAISE_INDEX;
		return;
	}

	switch(ARRAY_FLAGS(arrInf)) {
		case ARRAY_TYPE_LONG:
		case ARRAY_TYPE_DOUBLE:
			((unsigned long long *)((int)arrInf + sizeof(struct ArrayObjectInfo)))[index] = value;
			break;

		default:
        JA_DEBUGTRACE("Interpreter.exception.30\n");
			RaiseException(env, "java/lang/ClassFormatException", NULL);
			break;
	}

}

float fround(float value) {
	return (float)((int)value);
}

double dround(double value) {
	return (double)((signed long long)value);
}

/**
 * Rounds a float to the nearest int, with a tendency towards even numbers
 *
 * @param value (float)
 * @return the rounded value (float)
 */
float fintof(float value) {
	float val = value + 0.5;
	float val2;
	if(fround(val) == value) {
		val2 = val/2;
		if(fround(val2)*2 == val)
			return val;
		else
			return val-1.0;
	}
	else return val;
}

#ifdef JA_NATIVE_PPC
/* (fmod() of clib2 gives x instead of NaN for a zero y) */
#define JA_FMOD(x, y) ((y) == 0 ? (y) / (y) : fmod(x, y))
#else
#define JA_FMOD(x, y) fmod(x, y)
#endif

/**
 * This method calculates the result of the "frem" opcode
 *
 * @param env (JNIEnv *) the environment
 * @param value1 (float) the first value
 * @param value2 (float) the second value
 * @return the result (frem -> float)
 */
float Jop_Frem(JNIEnv *env, float value1, float value2) {
	// Java % on floats: remainder of the truncated division, like fmod()
	return (float)JA_FMOD((double)value1, (double)value2);
}

/**
 * Rounds a double to the nearest int, with a tendency towards even numbers
 *
 * @param value (double)
 * @return the rounded value (double)
 */
double dintof(double value) {
	double val = value + 0.5;
	double val2;
	if(dround(val) == value) {
		val2 = val/2;
		if(dround(val2)*2 == val)
			return val;
		else
			return val-1.0;
	}
	else return val;
}

/**
 * This method calculates the result of the "drem" opcode
 *
 * @param env (JNIEnv *) the environment
 * @param value1 (double) the first value
 * @param value2 (double) the second value
 * @return the result (drem -> double)
 */
double Jop_Drem(JNIEnv *env, double value1, double value2) {
	// Java % on doubles: remainder of the truncated division, like fmod()
	return JA_FMOD(value1, value2);
}

/* The methods found last by LookupVirtualMethod(). An entry is written under
   Forbid(), so a reader only has to check that it did not change meanwhile:
   volatile, or the compiler reads the method only once, after the class. */
#ifdef JAMIGA_JDK17
#define METHOD_CACHE_SLOTS 4096
#else
#define METHOD_CACHE_SLOTS 512
#endif
static volatile struct {
    struct ClassInfo *clazz;
    int entityID;
    struct MethodInfo *method;
} methodCache[METHOD_CACHE_SLOTS];

/**
 * Looks for a method in the methods of one class or interface, which are
 * sorted by entityID. There may be none at all (methods is NULL then), and
 * AmigaOS 4 does not allow a read near address 0.
 *
 * @param clInfo (struct ClassInfo *) the class
 * @param entityID (int) the number of the method's name and type
 * @return the method or NULL
 */
static struct MethodInfo *MethodByEntity(struct ClassInfo *clInfo, int entityID) {
    int min = 0, max = clInfo->methodCount - 1, pos;

    while(min <= max) {
        pos = (min + max) >> 1;
        if(clInfo->methods[pos].entityID > entityID) max = pos - 1;
        else if(clInfo->methods[pos].entityID < entityID) min = pos + 1;
        else return &(clInfo->methods[pos]);
    }
    return NULL;
}

/**
 * Looks for a method in a class and its superclasses, then for a default
 * method in their interfaces.
 *
 * @param vm (JavaVM *) the VM
 * @param clazz (struct ClassInfo *) the class of the object
 * @param entityID (int) the number of the method's name and type
 * @return the method or NULL
 */
static struct MethodInfo *LookupVirtualMethod(JavaVM *vm, struct ClassInfo *clazz, int entityID) {
    int slot = (((unsigned long)clazz >> 3) ^ entityID) & (METHOD_CACHE_SLOTS - 1);
    struct ClassInfo *search = clazz;
    struct MethodInfo *found = methodCache[slot].method, *hidden = NULL;

    if(methodCache[slot].clazz == clazz && methodCache[slot].entityID == entityID && methodCache[slot].method == found && found)
        return found;

    for(;;) {
        found = MethodByEntity(search, entityID);
        // private and static ones do not count if there is a default method
        if(found && (clazz->status & CLASS_STATUS_DEFAULTS) && (found->flags & (METHOD_FLAG_PRIVATE | METHOD_FLAG_STATIC))) {
            if(!hidden) hidden = found;
            found = NULL;
        }
        if(!found && !search->superClass) {
            found = FindDefaultMethod(vm, clazz, entityID, NULL);
            if(!found) found = hidden;
            if(!found) return NULL;
        }
        if(found) {
            Forbid();
            methodCache[slot].clazz = clazz;
            methodCache[slot].entityID = entityID;
            methodCache[slot].method = found;
            Permit();
            return found;
        }
        search = GetHeapAddress(*vm, search->superClass);
    }
}

/* The object's class has no method to call: throws the error of the caller,
   or the one for two default methods that are equally good */
static void RaiseNoVirtual(JNIEnv *env, struct ClassInfo *clazz, struct MethodInfo *method, const char *error) {
    int conflict;

    FindDefaultMethod((JavaVM *)(*env)->reserved0, clazz, method->entityID, &conflict);
    RaiseMemberError(env, conflict ? "java/lang/IncompatibleClassChangeError" : error, (char *)clazz->className, method->name, method->type);
}

#ifdef JAMIGA_JDK17
/* The method that an object has for this one. NULL: exception */
struct MethodInfo *Java17VirtualMethod(JNIEnv *env, HEAPHANDLE object, struct MethodInfo *method) {
    struct ClassInfo *cl = *(struct ClassInfo **)(*(struct ObjectInfo **)object)->clazz;
    JavaVM *vm = (JavaVM *)(*env)->reserved0;
    struct MethodInfo *found = PackageMethod(vm, cl, method, LookupVirtualMethod(vm, cl, method->entityID));

    if(!found) RaiseNoVirtual(env, cl, method, "java/lang/AbstractMethodError");
    return found;
}
#endif

/**
 * This method obtains a method structure and creates a new frame
 * for its execution
 *
 * @param env (JNIEnv *)
 * @param method (struct MethodInfo *) the currently running method
 * @param frame (struct MethodFrame *) the active frame
 * @param index (int) the index into the const pool
 * @return the new method's frame
 */
struct MethodFrame *Jop_InvokeVirtual(JNIEnv *env, struct MethodInfo *method, struct MethodFrame *frame, int index) {
    JavaVM *vm = (JavaVM *)(*env)->reserved0;
    struct ClassInfo *mthClass = (struct ClassInfo *)GetHeapAddress(*vm, (HEAPHANDLE)method->clazz);
    struct ConstPoolRefContent *cpRef;
    struct ConstPoolClassContent *classCP;
    struct ConstPoolNameAndTypeContent *nameAndTypeCP;
    jclass clazz;
    struct MethodInfo *searchMethod;
    struct MethodInfo *newMethod = NULL;
    jobject obj;
    struct MethodFrame *newFrame;
    struct ObjectInfo *objInf;
    struct ClassInfo *objClInfo;

    int min;

    if((!mthClass) || (index <= 0) || (index >= mthClass->constPoolCount)) {
        JA_DEBUGTRACE("Interpreter.exception.31\n");
        RaiseException(env, "java/lang/ClassFormatError", NULL);
        return NULL;
    }
    if((mthClass->constPool[index].type != CONSTPOOL_TYPE_METHODREF) &&
       (mthClass->constPool[index].type != CONSTPOOL_TYPE_INTERFACEMETHODREF)) {
        JA_DEBUGTRACE("Interpreter.exception.32\n");
        RaiseException(env, "java/lang/ClassFormatError", NULL);
        return NULL;
    }

    // Obtain ref object
    cpRef = (struct ConstPoolRefContent *)mthClass->constPool[index].content;
    if(!cpRef) {
        JA_DEBUGTRACE("Interpreter.exception.33\n");
        RaiseException(env, "java/lang/ClassFormatError", NULL);
        return NULL;
    }

    // If method reference wasn't initialized, do so now!!
    if(!cpRef->reference) {
        if((cpRef->classIndex <= 0) || (cpRef->classIndex >= mthClass->constPoolCount) || (mthClass->constPool[cpRef->classIndex].type != CONSTPOOL_TYPE_CLASS) ||
           (cpRef->nameAndTypeIndex <= 0) || (cpRef->nameAndTypeIndex >= mthClass->constPoolCount) || (mthClass->constPool[cpRef->nameAndTypeIndex].type != CONSTPOOL_TYPE_NAMEANDTYPE)) {
        JA_DEBUGTRACE("Interpreter.exception.34\n");
            RaiseException(env, "java/lang/ClassFormatError", NULL);
            return NULL;
        }

        classCP = (struct ConstPoolClassContent *)mthClass->constPool[cpRef->classIndex].content;
        nameAndTypeCP = (struct ConstPoolNameAndTypeContent *)mthClass->constPool[cpRef->nameAndTypeIndex].content;

        if((!classCP) || (classCP->nameIndex <= 0) || (classCP->nameIndex >= mthClass->constPoolCount) || (mthClass->constPool[classCP->nameIndex].type != CONSTPOOL_TYPE_UTF8) ||
           (!nameAndTypeCP) || (nameAndTypeCP->nameIndex <= 0) || (nameAndTypeCP->nameIndex >= mthClass->constPoolCount) || (mthClass->constPool[nameAndTypeCP->nameIndex].type != CONSTPOOL_TYPE_UTF8) ||
           (nameAndTypeCP->descriptorIndex <= 0) || (nameAndTypeCP->descriptorIndex >= mthClass->constPoolCount) || (mthClass->constPool[nameAndTypeCP->descriptorIndex].type != CONSTPOOL_TYPE_UTF8)) {
        JA_DEBUGTRACE("Interpreter.exception.35\n");
            RaiseException(env, "java/lang/ClassFormatError", NULL);
            return NULL;
        }

#ifdef JAMIGA_JDK17
        if(Java17Invoke(env, method, frame, cpRef, &newFrame)) return newFrame;
#endif
        clazz = CachedClass(env, mthClass, classCP);
        if(!clazz) return NULL;
        classCP->clInfo = (struct ClassInfo *)GetHeapAddress(*vm, clazz);

        newMethod = FindInstanceMethod(vm, clazz, EntityOf(vm, mthClass, nameAndTypeCP));
        if(!newMethod) {
        JA_DEBUGTRACE("Interpreter.exception.37\n");
#ifdef JAMIGA_JDK17
            RaiseMemberError(env, "java/lang/NoSuchMethodError", (char *)mthClass->constPool[classCP->nameIndex].content, (char *)mthClass->constPool[nameAndTypeCP->nameIndex].content, (char *)mthClass->constPool[nameAndTypeCP->descriptorIndex].content);
#else
            RaiseException(env, "java/lang/ClassFormatError", NULL);
#endif
            return NULL;
        }
        cpRef->reference = (void *)newMethod;
    }

    searchMethod = (struct MethodInfo *)cpRef->reference;
//    Printf("Search for entityID: %ld (%s%s)\n", searchMethod->entityID, searchMethod->name, searchMethod->type);

    obj = (jobject)frame->stack[frame->stackPointer - searchMethod->parameterCount - 1];
    if(!IsValidHeap(*vm, obj)) {
#ifdef JAMIGA_DEBUG
        Printf("Interpreter.exception.38 Trying to call %s%s on %lx\n", searchMethod->name, searchMethod->type, (int)obj);
#endif
        RaiseException(env, "java/lang/NullPointerException", NULL);
        return NULL;
    }
    objInf = GetHeapAddress(*vm, obj);
    objClInfo = GetHeapAddress(*vm, objInf->clazz);
    newMethod = NULL;

    // Inline cache: most call sites always see the same receiver class
    if(cpRef->cacheClass == (void *)objInf->clazz) newMethod = (struct MethodInfo *)cpRef->cacheMethod;

    // Find Virtual Method
    // (since Java 11 private methods are called like this, too)
    if(!newMethod) newMethod = (searchMethod->flags & METHOD_FLAG_PRIVATE) ? searchMethod :
        PackageMethod(vm, objClInfo, searchMethod, LookupVirtualMethod(vm, objClInfo, searchMethod->entityID));
    if(!newMethod) {
        RaiseNoVirtual(env, objClInfo, searchMethod, "java/lang/NoSuchMethodError");
        return NULL;
    }

    if(!cpRef->cacheClass) {
        Forbid();
        if(!cpRef->cacheClass) {
            cpRef->cacheMethod = newMethod;
            cpRef->cacheClass = (void *)objInf->clazz;
        }
        Permit();
    }

    // Create new method frame
    newFrame = CreateNewFrame(env, newMethod);
    if(!newFrame) {
        JA_DEBUGTRACE("Interpreter.exception.40\n");
        RaiseException(env, "java/lang/OutOfMemoryError", NULL);
        return NULL;
    }
    newFrame->prev = frame;
    newFrame->caller = frame;

    // fill call parameters
    for(min=0; min<=newMethod->parameterCount; min++) {
        newFrame->locals[min] = frame->stack[frame->stackPointer - newMethod->parameterCount - 1 + min];
    }
    frame->stackPointer -= newMethod->parameterCount+1;
    if(newMethod->flags & METHOD_FLAG_SYNCHRONIZED) {
        if(newFrame->locals[0]) ObjectLock(env, (HEAPHANDLE)newFrame->locals[0]);
    }

    // That's it
    return newFrame;
}

/**
 * Additional checker for the special case of "invokespecial" to check
 * if the resolved class is a superclass of the current class.
 *
 * @param env (JNIEnv *) the environment
 * @param currentClass (jclass) the current class
 * @param resolvedClass (jclass) the class
 * @return if resolved class is superclass of current class
 */
int IsSuperclass(JNIEnv *env, jclass currentClass, jclass resolvedClass) {
    jclass currentSuper = (*env)->GetSuperclass(env, currentClass);

    if(currentSuper) {
        return (*env)->IsAssignableFrom(env, currentSuper, resolvedClass);
    }
    return JNI_FALSE;
}

/**
 * This method obtains a method structure and creates a new frame
 * for its execution. The method call is a special case, e.g. for
 * recursively calling a constructor...
 *
 * @param env (JNIEnv *)
 * @param method (struct MethodInfo *) the currently running method
 * @param frame (struct MethodFrame *) the active frame
 * @param index (int) the index into the const pool
 * @return the new method's frame
 */
struct MethodFrame *Jop_InvokeSpecial(JNIEnv *env, struct MethodInfo *method, struct MethodFrame *frame, int index) {
    JavaVM *vm = (JavaVM *)(*env)->reserved0;
    struct ClassInfo *mthClass = (struct ClassInfo *)GetHeapAddress(*vm, (HEAPHANDLE)method->clazz);
    struct ConstPoolRefContent *cpRef;
    struct ConstPoolClassContent *classCP;
    struct ConstPoolNameAndTypeContent *nameAndTypeCP;
    jclass clazz;
    struct MethodInfo *newMethod;
    struct MethodInfo *searchMethod;
    struct MethodFrame *newFrame;
    int min;
    jobject obj;
    struct ClassInfo *objClInfo;

    if(!mthClass || (index <= 0) || (index >= mthClass->constPoolCount) || (mthClass->constPool[index].type != CONSTPOOL_TYPE_METHODREF && mthClass->constPool[index].type != CONSTPOOL_TYPE_INTERFACEMETHODREF) || !mthClass->constPool[index].content) {
        JA_DEBUGTRACE("Interpreter.exception.41\n");
        RaiseException(env, "java/lang/ClassFormatError", NULL);
        return NULL;
    }
    cpRef = (struct ConstPoolRefContent *)mthClass->constPool[index].content;
    if(!cpRef->reference) {
        if((cpRef->classIndex <= 0) || (cpRef->classIndex >= mthClass->constPoolCount) || (mthClass->constPool[cpRef->classIndex].type != CONSTPOOL_TYPE_CLASS) ||
           (cpRef->nameAndTypeIndex <= 0) || (cpRef->nameAndTypeIndex >= mthClass->constPoolCount) || (mthClass->constPool[cpRef->nameAndTypeIndex].type != CONSTPOOL_TYPE_NAMEANDTYPE)) {
        JA_DEBUGTRACE("Interpreter.exception.42\n");
            RaiseException(env, "java/lang/ClassFormatError", NULL);
            return NULL;
        }

        classCP = (struct ConstPoolClassContent *)mthClass->constPool[cpRef->classIndex].content;
        nameAndTypeCP = (struct ConstPoolNameAndTypeContent *)mthClass->constPool[cpRef->nameAndTypeIndex].content;

        if((!classCP) || (classCP->nameIndex <= 0) || (classCP->nameIndex >= mthClass->constPoolCount) || (mthClass->constPool[classCP->nameIndex].type != CONSTPOOL_TYPE_UTF8) ||
           (!nameAndTypeCP) || (nameAndTypeCP->nameIndex <= 0) || (nameAndTypeCP->nameIndex >= mthClass->constPoolCount) || (mthClass->constPool[nameAndTypeCP->nameIndex].type != CONSTPOOL_TYPE_UTF8) ||
           (nameAndTypeCP->descriptorIndex <= 0) || (nameAndTypeCP->descriptorIndex >= mthClass->constPoolCount) || (mthClass->constPool[nameAndTypeCP->descriptorIndex].type != CONSTPOOL_TYPE_UTF8)) {
        JA_DEBUGTRACE("Interpreter.exception.43\n");
            RaiseException(env, "java/lang/ClassFormatError", NULL);
            return NULL;
        }

        clazz = CachedClass(env, mthClass, classCP);
        if(!clazz) return NULL;
        classCP->clInfo = (struct ClassInfo *)GetHeapAddress(*vm, clazz);

        newMethod = FindInstanceMethod(vm, clazz, EntityOf(vm, mthClass, nameAndTypeCP));
//        Printf("Have obtained method %s.%s%s\n", (char *)mthClass->constPool[classCP->nameIndex].content, (char *)mthClass->constPool[nameAndTypeCP->nameIndex].content, (char *)mthClass->constPool[nameAndTypeCP->descriptorIndex].content);
        if(!newMethod) {
        JA_DEBUGTRACE("Interpreter.exception.45\n");
#ifdef JAMIGA_JDK17
            RaiseMemberError(env, "java/lang/NoSuchMethodError", (char *)mthClass->constPool[classCP->nameIndex].content, (char *)mthClass->constPool[nameAndTypeCP->nameIndex].content, (char *)mthClass->constPool[nameAndTypeCP->descriptorIndex].content);
#else
            RaiseException(env, "java/lang/ClassFormatError", NULL);
#endif
            return NULL;
        }
        cpRef->reference = (void *)newMethod;
    }

    searchMethod = (struct MethodInfo *)cpRef->reference;
    clazz = searchMethod->clazz;
//    Printf("Search for entityID: %ld (%s%s)\n", searchMethod->entityID, searchMethod->name, searchMethod->type);

    obj = (jobject)frame->stack[frame->stackPointer - searchMethod->parameterCount - 1];
    if(!IsValidHeap(*vm, obj)) {
        JA_DEBUGTRACE("Interpreter.exception.46\n");
        RaiseException(env, "java/lang/NullPointerException", NULL);
        return NULL;
    }
    objClInfo = GetHeapAddress(*vm, method->clazz);
    objClInfo = GetHeapAddress(*vm, objClInfo->superClass);

    // The method only depends on this constant pool entry: look it up once
    if(cpRef->specialMethod)
        newMethod = (struct MethodInfo *)cpRef->specialMethod;
    else if(((struct ClassInfo *)GetHeapAddress(*vm, clazz))->accessFlags & CLASS_FLAG_INTERFACE) {
        // Interface.super.method(), super.method() with a default method, or
        // a private method of an interface
        classCP = (struct ConstPoolClassContent *)mthClass->constPool[cpRef->classIndex].content;
        objClInfo = (struct ClassInfo *)GetHeapAddress(*vm, CachedClass(env, mthClass, classCP));
        newMethod = searchMethod;
        if(!(searchMethod->flags & METHOD_FLAG_PRIVATE) && GetHeapAddress(*vm, clazz) != objClInfo)
            newMethod = FindDefaultMethod(vm, objClInfo, searchMethod->entityID, NULL);
        if(!newMethod || (newMethod->flags & METHOD_FLAG_ABSTRACT)) {
            RaiseNoVirtual(env, objClInfo, searchMethod, "java/lang/AbstractMethodError");
            return NULL;
        }
    }
    else if((mthClass->accessFlags & CLASS_FLAG_SUPER) && IsSuperclass(env, method->clazz, clazz) && (strcmp((char *)searchMethod->name, "<init>") !=0)) {
        newMethod = NULL;
        // Find Virtual Method
        do {
//            Printf("Class object at: %lx (%s)\n", (int)objClInfo, objClInfo->className);
            newMethod = MethodByEntity(objClInfo, searchMethod->entityID);
            if(!newMethod) {
                if(objClInfo->superClass) {
                    objClInfo = GetHeapAddress(*vm, objClInfo->superClass);
                }
                else {
                    Printf("NOT FOUND !!!!\n");
        JA_DEBUGTRACE("Interpreter.exception.47\n");
                    RaiseException(env, "java/lang/NoSuchMethodError", NULL);
                    return NULL;
                }
            }
        } while(!newMethod);
    }
    else
        newMethod = searchMethod;
    cpRef->specialMethod = newMethod;

    // Create new method frame
    newFrame = CreateNewFrame(env, newMethod);
    if(!newFrame) {
        JA_DEBUGTRACE("Interpreter.exception.48\n");
        RaiseException(env, "java/lang/OutOfMemoryError", NULL);
        return NULL;
    }
    newFrame->prev = frame;
    newFrame->caller = frame;

    // fill call parameters
    for(min=0; min<=newMethod->parameterCount; min++) {
        newFrame->locals[min] = frame->stack[frame->stackPointer - newMethod->parameterCount - 1 + min];
    }
    frame->stackPointer -= newMethod->parameterCount+1;

    if(newMethod->flags & METHOD_FLAG_SYNCHRONIZED) {
        if(newFrame->locals[0]) ObjectLock(env, (HEAPHANDLE)newFrame->locals[0]);
    }

    // That's it
    return newFrame;
}

/**
 * This method obtains a method structure and creates a new frame
 * for its execution. The method call is for static methods
 *
 * @param env (JNIEnv *)
 * @param method (struct MethodInfo *) the currently running method
 * @param frame (struct MethodFrame *) the active frame
 * @param index (int) the index into the const pool
 * @return the new method's frame
 */
struct MethodFrame *Jop_InvokeStatic(JNIEnv *env, struct MethodInfo *method, struct MethodFrame *frame, int index) {
    JavaVM *vm = (JavaVM *)(*env)->reserved0;
    struct ClassInfo *mthClass = (struct ClassInfo *)GetHeapAddress(*vm, (HEAPHANDLE)method->clazz);
    struct ClassInfo *clInfo;
    struct ConstPoolRefContent *cpRef;
    struct ConstPoolClassContent *classCP;
    struct ConstPoolNameAndTypeContent *nameAndTypeCP;
    jclass clazz;

    struct MethodInfo *newMethod = NULL;
    struct MethodFrame *newFrame;
    int min, findID;

    if(!mthClass || (index <= 0) || (index >= mthClass->constPoolCount) || (mthClass->constPool[index].type != CONSTPOOL_TYPE_METHODREF && mthClass->constPool[index].type != CONSTPOOL_TYPE_INTERFACEMETHODREF) || !mthClass->constPool[index].content) {
        JA_DEBUGTRACE("Interpreter.exception.49\n");
        RaiseException(env, "java/lang/ClassFormatError", NULL);
        return NULL;
    }
    cpRef = (struct ConstPoolRefContent *)mthClass->constPool[index].content;
    if(!cpRef->reference) {
        if((cpRef->classIndex <= 0) || (cpRef->classIndex >= mthClass->constPoolCount) || (mthClass->constPool[cpRef->classIndex].type != CONSTPOOL_TYPE_CLASS) || !mthClass->constPool[cpRef->classIndex].content ||
           (cpRef->nameAndTypeIndex <= 0) || (cpRef->nameAndTypeIndex >= mthClass->constPoolCount) || (mthClass->constPool[cpRef->nameAndTypeIndex].type != CONSTPOOL_TYPE_NAMEANDTYPE) || !mthClass->constPool[cpRef->nameAndTypeIndex].content) {
        JA_DEBUGTRACE("Interpreter.exception.50\n");
            RaiseException(env, "java/lang/ClassFormatError", NULL);
            return NULL;
        }
        classCP = (struct ConstPoolClassContent *)mthClass->constPool[cpRef->classIndex].content;
        nameAndTypeCP = (struct ConstPoolNameAndTypeContent *)mthClass->constPool[cpRef->nameAndTypeIndex].content;

        if((classCP->nameIndex <= 0) || (classCP->nameIndex >= mthClass->constPoolCount) || (mthClass->constPool[classCP->nameIndex].type != CONSTPOOL_TYPE_UTF8) ||
           (nameAndTypeCP->nameIndex <= 0) || (nameAndTypeCP->nameIndex >= mthClass->constPoolCount) || (mthClass->constPool[nameAndTypeCP->nameIndex].type != CONSTPOOL_TYPE_UTF8) ||
           (nameAndTypeCP->descriptorIndex <= 0) || (nameAndTypeCP->descriptorIndex >= mthClass->constPoolCount) || (mthClass->constPool[nameAndTypeCP->descriptorIndex].type != CONSTPOOL_TYPE_UTF8)) {
        JA_DEBUGTRACE("Interpreter.exception.51\n");
            RaiseException(env, "java/lang/ClassFormatError", NULL);
            return NULL;
        }

#ifdef JAMIGA_JDK17
        if(Java17Invoke(env, method, frame, cpRef, &newFrame)) return newFrame;
#endif
        clazz = CachedClass(env, mthClass, classCP);
        if(!clazz) return NULL;
        clInfo = (struct ClassInfo *)GetHeapAddress(*vm, clazz);
        if(!(clInfo->status & CLASS_STATUS_INITIALIZED) && !InitializeClass(env, clazz)) return NULL;
        if(!classCP->clInfo) {
            classCP->clInfo = clInfo;
        }
        findID = EntityOf(vm, mthClass, nameAndTypeCP);

        do {
            newMethod = MethodByEntity(clInfo, findID);
            if(!newMethod) {
                if(clInfo->superClass) {
                    clInfo = (struct ClassInfo *)GetHeapAddress(*vm, clInfo->superClass);
                }
                else {
        JA_DEBUGTRACE("Interpreter.exception.52\n");
                    RaiseMemberError(env, "java/lang/NoSuchMethodError", (char *)mthClass->constPool[classCP->nameIndex].content,
                                     (char *)mthClass->constPool[nameAndTypeCP->nameIndex].content, (char *)mthClass->constPool[nameAndTypeCP->descriptorIndex].content);
                    return NULL;
                }
            }
        } while(!newMethod);

        cpRef->reference = newMethod;
    }

    newMethod = (struct MethodInfo *)(cpRef->reference);

    // Create new method frame
    newFrame = CreateNewFrame(env, newMethod);
    if(!newFrame) {
        JA_DEBUGTRACE("Interpreter.exception.53\n");
        RaiseException(env, "java/lang/OutOfMemoryError", NULL);
        return frame;
    }
    newFrame->prev = frame;
    newFrame->caller = frame;

    // fill call parameters
    for(min=0; min<newMethod->parameterCount; min++) {
        newFrame->locals[min] = frame->stack[frame->stackPointer - newMethod->parameterCount + min];
    }
    frame->stackPointer -= newMethod->parameterCount;

    // if synchronized, lock
    if(newMethod->flags & METHOD_FLAG_SYNCHRONIZED) {
        ObjectLock(env, newMethod->clazz);
    }

    // That's it
    return newFrame;
}

/**
 * This method checks in superinterfaces to find a regular entity
 * of a method
 *
 * @param env (JNIEnv *) the environment
 * @param clInfo (struct ClassInfo *) the base class
 * @param entityID (int) the method entity ID
 * @return the method (struct MethodInfo *)
 */
struct MethodInfo *GetSuperInterfaceMethod(JavaVM *vm, struct ClassInfo *clInfo, int entityID) {
    struct MethodInfo *retVal = MethodByEntity(clInfo, entityID);
    int i;

    if(retVal) return retVal;
    for(i=0; i<clInfo->interfaceCount; i++) {
        retVal = GetSuperInterfaceMethod(vm, GetHeapAddress(*vm, clInfo->interfaces[i]), entityID);
        if(retVal) return retVal;
    }
    return NULL;
}

/**
 * This method obtains a method structure and creates a new frame
 * for its execution. The method call is for interface methods.
 *
 * @param env (JNIEnv *)
 * @param method (struct MethodInfo *) the currently running method
 * @param frame (struct MethodFrame *) the active frame
 * @param index (int) the index into the const pool
 * @return the new method's frame
 */
struct MethodFrame *Jop_InvokeInterface(JNIEnv *env, struct MethodInfo *method, struct MethodFrame *frame, int index) {
    JavaVM *vm = (JavaVM *)(*env)->reserved0;
    struct ClassInfo *mthClass = (struct ClassInfo *)GetHeapAddress(*vm, (HEAPHANDLE)method->clazz);
    struct ConstPoolRefContent *cpRef;
    struct ConstPoolClassContent *classCP;
    struct ConstPoolNameAndTypeContent *nameAndTypeCP;
    jclass clazz;
    struct MethodInfo *searchMethod;
    struct MethodInfo *newMethod = NULL;
    jobject obj;
    struct MethodFrame *newFrame;
    struct ObjectInfo *objInf;
    struct ClassInfo *objClInfo;

    int min;

    if((!mthClass) || (index <= 0) || (index >= mthClass->constPoolCount)) {
        JA_DEBUGTRACE("Interpreter.exception.55\n");
        RaiseException(env, "java/lang/ClassFormatError", NULL);
        return NULL;
    }
    if((mthClass->constPool[index].type != CONSTPOOL_TYPE_METHODREF) &&
       (mthClass->constPool[index].type != CONSTPOOL_TYPE_INTERFACEMETHODREF)) {
        JA_DEBUGTRACE("Interpreter.exception.56\n");
        RaiseException(env, "java/lang/ClassFormatError", NULL);
        return NULL;
    }

    // Obtain ref object
    cpRef = (struct ConstPoolRefContent *)mthClass->constPool[index].content;
    if(!cpRef) {
        JA_DEBUGTRACE("Interpreter.exception.57\n");
        RaiseException(env, "java/lang/ClassFormatError", NULL);
        return NULL;
    }

    // If method reference wasn't initialized, do so now!!
    if(!cpRef->reference) {
        if((cpRef->classIndex <= 0) || (cpRef->classIndex >= mthClass->constPoolCount) || (mthClass->constPool[cpRef->classIndex].type != CONSTPOOL_TYPE_CLASS) ||
           (cpRef->nameAndTypeIndex <= 0) || (cpRef->nameAndTypeIndex >= mthClass->constPoolCount) || (mthClass->constPool[cpRef->nameAndTypeIndex].type != CONSTPOOL_TYPE_NAMEANDTYPE)) {
        JA_DEBUGTRACE("Interpreter.exception.58\n");
            RaiseException(env, "java/lang/ClassFormatError", NULL);
            return NULL;
        }

        classCP = (struct ConstPoolClassContent *)mthClass->constPool[cpRef->classIndex].content;
        nameAndTypeCP = (struct ConstPoolNameAndTypeContent *)mthClass->constPool[cpRef->nameAndTypeIndex].content;

        if((!classCP) || (classCP->nameIndex <= 0) || (classCP->nameIndex >= mthClass->constPoolCount) || (mthClass->constPool[classCP->nameIndex].type != CONSTPOOL_TYPE_UTF8) ||
           (!nameAndTypeCP) || (nameAndTypeCP->nameIndex <= 0) || (nameAndTypeCP->nameIndex >= mthClass->constPoolCount) || (mthClass->constPool[nameAndTypeCP->nameIndex].type != CONSTPOOL_TYPE_UTF8) ||
           (nameAndTypeCP->descriptorIndex <= 0) || (nameAndTypeCP->descriptorIndex >= mthClass->constPoolCount) || (mthClass->constPool[nameAndTypeCP->descriptorIndex].type != CONSTPOOL_TYPE_UTF8)) {
        JA_DEBUGTRACE("Interpreter.exception.59\n");
            RaiseException(env, "java/lang/ClassFormatError", NULL);
            return NULL;
        }

        clazz = CachedClass(env, mthClass, classCP);
        if(!clazz) return NULL;
        classCP->clInfo = (struct ClassInfo *)GetHeapAddress(*vm, clazz);

        nameAndTypeCP->entityID = NumberEntity(vm, (char *)mthClass->constPool[nameAndTypeCP->nameIndex].content, (char *)mthClass->constPool[nameAndTypeCP->descriptorIndex].content);
        newMethod = GetSuperInterfaceMethod(vm, classCP->clInfo, nameAndTypeCP->entityID);
        // (a method of Object, as javac of Java 18 and later calls it)
        if(!newMethod) newMethod = FindInstanceMethod(vm, clazz, nameAndTypeCP->entityID);

        if(!newMethod) {
            Printf("Method %s%s not found in class %s\n", (char *)mthClass->constPool[nameAndTypeCP->nameIndex].content, (char *)mthClass->constPool[nameAndTypeCP->descriptorIndex].content, classCP->clInfo->className);
        JA_DEBUGTRACE("Interpreter.exception.61\n");
            RaiseException(env, "java/lang/ClassFormatError", NULL);
            return NULL;
        }
        cpRef->reference = (void *)newMethod;
    }

    searchMethod = (struct MethodInfo *)cpRef->reference;

    obj = (jobject)frame->stack[frame->stackPointer - searchMethod->parameterCount - 1];
    if(!IsValidHeap(*vm, obj)) {
        JA_DEBUGTRACE("Interpreter.exception.62\n");
        RaiseException(env, "java/lang/NullPointerException", NULL);
        return NULL;
    }
//    Printf("Search for entityID: %ld (%s%s) in object %lx parameters: %ld\n", searchMethod->entityID, searchMethod->name, searchMethod->type, (int)obj, searchMethod->parameterCount);
    objInf = GetHeapAddress(*vm, obj);
    objClInfo = GetHeapAddress(*vm, objInf->clazz);
    newMethod = NULL;

    // Find Virtual Method
    newMethod = (searchMethod->flags & METHOD_FLAG_PRIVATE) ? searchMethod :
        PackageMethod(vm, objClInfo, searchMethod, LookupVirtualMethod(vm, objClInfo, searchMethod->entityID));
    if(!newMethod) {
        RaiseNoVirtual(env, objClInfo, searchMethod, "java/lang/AbstractMethodError");
        return NULL;
    }

    // Create new method frame
    newFrame = CreateNewFrame(env, newMethod);
    if(!newFrame) {
        JA_DEBUGTRACE("Interpreter.exception.64\n");
        RaiseException(env, "java/lang/OutOfMemoryError", NULL);
        return NULL;
    }
    newFrame->prev = frame;
    newFrame->caller = frame;

    // fill call parameters
    for(min=0; min<=searchMethod->parameterCount; min++) {
        newFrame->locals[min] = frame->stack[frame->stackPointer - searchMethod->parameterCount - 1 + min];
    }
    frame->stackPointer -= searchMethod->parameterCount+1;
    if(newMethod->flags & METHOD_FLAG_SYNCHRONIZED) {
        if(newFrame->locals[0]) ObjectLock(env, (HEAPHANDLE)newFrame->locals[0]);
    }

    // That's it
    return newFrame;
}

/**
 * This method moves to the previous frame and removes the old frame
 * from the heap
 *
 */
struct MethodFrame *RemoveAndPrev(JNIEnv *env, struct MethodFrame *frame) {
    struct MethodFrame *retVal = frame->prev;
    jobject lockObj;

    // If synchronized, release lock
    if(frame->runningMethod->flags & METHOD_FLAG_SYNCHRONIZED) {
        if(frame->runningMethod->flags & METHOD_FLAG_STATIC) {
            // lock was on class
            lockObj = frame->runningMethod->clazz;
        }
        else {
            // lock was on "this"
            lockObj = (jobject)frame->locals[0];
        }
        if(lockObj) ObjectUnlock(env, (HEAPHANDLE)lockObj);
    }



//    JavaVM *vm = (JavaVM *)((*env)->reserved0);
    RemoveFrame(env, frame);

//    ReleaseHeapMem(*vm, frame->ownHandle);

    return retVal;
}

/**
 * This method returns a newly created but not constructed object
 *
 * @param env (JNIEnv *) the environment
 * @param method (struct MethodInfo *) the currently running method
 * @param index (int) an index into the constPool declaring a class
 * @return the new created object
 */
jobject Jop_New(JNIEnv *env, struct MethodInfo *method, int index) {
	JavaVM *vm = (JavaVM *)(*env)->reserved0;
	struct ClassInfo *clInf = (struct ClassInfo *)GetHeapAddress(*vm, method->clazz);
	struct ConstPoolClassContent *classCP;
	jclass clazz;
	jobject retVal = NULL;

	if((index <= 0) || (index >= clInf->constPoolCount) || (clInf->constPool[index].type != CONSTPOOL_TYPE_CLASS)) {
        JA_DEBUGTRACE("Interpreter.exception.65\n");
		RaiseException(env, "java/lang/ClassFormatError", NULL);
		return retVal;
	}

	classCP = (struct ConstPoolClassContent *)clInf->constPool[index].content;
	if(!classCP || (classCP->nameIndex <= 0) || (classCP->nameIndex >= clInf->constPoolCount) || (clInf->constPool[classCP->nameIndex].type != CONSTPOOL_TYPE_UTF8)) {
        JA_DEBUGTRACE("Interpreter.exception.66\n");
		RaiseException(env, "java/lang/ClassFormatError", NULL);
		return retVal;
	}

	clazz = CachedClass(env, clInf, classCP);
	if(!clazz) return retVal;

	retVal = (*env)->AllocObject(env, clazz);
	// (a pending exception: from the initializer of the class)
	if(!retVal && !(*env)->ExceptionOccurred(env)) {
        JA_DEBUGTRACE("Interpreter.exception.68\n");
            RaiseException(env, "java/lang/OutOfMemoryError", NULL);
        }
	return retVal;
}

/**
 * This method creates a new array of objects
 *
 * @param env (JNIEnv *) the environment
 * @param method (struct MethodInfo *) the current method
 * @param index (int) the index into the const pool
 * @param length (int) the length (size) of the array
 * @return the new array object (jobjectArray)
 */
jobjectArray Jop_AnewArray(JNIEnv *env, struct MethodInfo *method, int index, int length) {
	JavaVM *vm = (JavaVM *)(*env)->reserved0;
	struct ClassInfo *clInf = (struct ClassInfo *)GetHeapAddress(*vm, method->clazz);
	struct ConstPoolClassContent *classCP;
	jclass clazz;

	if((index <= 0) || (index >= clInf->constPoolCount) || (clInf->constPool[index].type != CONSTPOOL_TYPE_CLASS)) {
        JA_DEBUGTRACE("Interpreter.exception.69\n");
		RaiseException(env, "java/lang/ClassFormatException", NULL);
		return NULL;
	}
	classCP = (struct ConstPoolClassContent *)clInf->constPool[index].content;
	if((classCP->nameIndex <= 0) || (classCP->nameIndex >= clInf->constPoolCount) || (clInf->constPool[classCP->nameIndex].type != CONSTPOOL_TYPE_UTF8)) {
        JA_DEBUGTRACE("Interpreter.exception.70\n");
		RaiseException(env, "java/lang/ClassFormatException", NULL);
		return NULL;
	}
	clazz = CachedClass(env, clInf, classCP);
	if(!clazz) return NULL;

	{
		jobjectArray array = (*env)->NewObjectArray(env, length, clazz, NULL);
		if(!array && length >= 0) RaiseException(env, "java/lang/OutOfMemoryError", NULL);
		return array;
	}
}

/**
 * This method checks, if a certain object can be cast into a given class
 *
 * @param env (JNIEnv *) the environment
 * @param method (struct MethodInfo *) the current method
 * @param classIndex (int) an index into the constant pool
 * @param object (jobject) the object to compare
 * @return if object can be cast (1/0) (int)
 */
int Jop_CheckCast(JNIEnv *env, struct MethodInfo *method, int classIndex, jobject object) {
	JavaVM *vm = (JavaVM *)(*env)->reserved0;
	struct ClassInfo *clInf = (struct ClassInfo *)GetHeapAddress(*vm, method->clazz);
	struct ConstPoolClassContent *classCP;
	jclass clazz;
	jclass objClazz;

	if((!clInf) || (classIndex <= 0) || (classIndex >= clInf->constPoolCount) || (clInf->constPool[classIndex].type != CONSTPOOL_TYPE_CLASS)) {
        JA_DEBUGTRACE("Interpreter.exception.72\n");
		RaiseException(env, "java/lang/ClassFormatError", NULL);
		return 0;
	}
	classCP = (struct ConstPoolClassContent *)clInf->constPool[classIndex].content;
	if((!classCP) || (classCP->nameIndex <= 0) || (classCP->nameIndex >= clInf->constPoolCount) || (clInf->constPool[classCP->nameIndex].type != CONSTPOOL_TYPE_UTF8)) {
        JA_DEBUGTRACE("Interpreter.exception.73\n");
		RaiseException(env, "java/lang/ClassFormatError", NULL);
		return 0;
	}

	// A class that nobody has loaded yet cannot have objects (its subclasses
	// would have loaded it): not worth reading it from the disk. Swing asks
	// for many classes that most programs never use.
	if(!classCP->classHandle) {
		const char *name = (const char *)clInf->constPool[classCP->nameIndex].content;
		if(name[0] != '[' && !IsClassLoaded(name)) return 0;
	}
	clazz = CachedClass(env, clInf, classCP);
	if(!clazz) return 0;

	objClazz = (*env)->GetObjectClass(env, object);
	if(!objClazz) {
		// Null POinter ???
		return 1;
	}

	if((*env)->IsAssignableFrom(env, objClazz, clazz) != JNI_TRUE) return 0;
	return 1;
}

/**
 * Creates one array of the type typeName (an array descriptor such as
 * "[I", "[[D" or "[Ljava/lang/String;") with count elements, for
 * multianewarray.
 */
static jarray NewArrayOfType(JNIEnv *env, HEAPHANDLE loader, const char *typeName, int count) {
    const char *el = typeName + 1;
    jclass clazz;

    switch(*el) {
        case 'Z': return (*env)->NewBooleanArray(env, count);
        case 'B': return (*env)->NewByteArray(env, count);
        case 'C': return (*env)->NewCharArray(env, count);
        case 'S': return (*env)->NewShortArray(env, count);
        case 'I': return (*env)->NewIntArray(env, count);
        case 'J': return (*env)->NewLongArray(env, count);
        case 'F': return (*env)->NewFloatArray(env, count);
        case 'D': return (*env)->NewDoubleArray(env, count);
        default:
            clazz = JaRequireType(env, loader, el);
            if(!clazz) return NULL;
            break;
    }
    return (*env)->NewObjectArray(env, count, clazz, NULL);
}

/**
 * Fills the array arr (type typeName, counts[0] elements) with new arrays
 * for the remaining dimensions. Each new array is stored in its parent
 * before it is filled, so the garbage collector always reaches it.
 */
static int FillMultiArray(JNIEnv *env, HEAPHANDLE loader, jarray arr, const char *typeName, const long *counts, int dimensions) {
    JavaVM *vm = (JavaVM *)(*env)->reserved0;
    struct ArrayObjectInfo *aoi;
    jarray sub;
    int i;

    for(i = 0; i < counts[0]; i++) {
        sub = NewArrayOfType(env, loader, typeName + 1, counts[1]);
        if(!sub) return 0;
        aoi = (struct ArrayObjectInfo *)GetHeapAddress(*vm, (HEAPHANDLE)arr);
        ((jobject *)((int)aoi + sizeof(struct ArrayObjectInfo)))[i] = sub;
        if(dimensions > 2 && !FillMultiArray(env, loader, sub, typeName + 1, counts + 1, dimensions - 1)) return 0;
    }
    return 1;
}

/**
 * This method creates a multiple-dimension array object.
 *
 * @param env (JNIEnv *) the environment
 * @param method (struct MethodInfo *) the current method
 * @param frame (struct MethodFrame *) the current frame
 * @param index (int) an index describing the constant pool entry
 * @param dimensions (int)
 * @return the array object
 */
void Jop_MultiANewArray(JNIEnv *env, struct MethodInfo *method, struct MethodFrame *frame, int index, int dimensions) {
    JavaVM *vm = (JavaVM *)(*env)->reserved0;
    jarray retVal;
    struct ClassInfo *clInfo;
    struct ConstPoolClassContent *classCP;
    const char *typeName;
    long counts[256];
    int i;

    // Resolve the class first
    clInfo = (struct ClassInfo *)GetHeapAddress(*vm, method->clazz);
    if(!clInfo || (index <= 0) || (index >= clInfo->constPoolCount) || (clInfo->constPool[index].type != CONSTPOOL_TYPE_CLASS)) {
        RaiseException(env, "java/lang/ClassFormatError", NULL);
        return;
    }
    classCP = (struct ConstPoolClassContent *)clInfo->constPool[index].content;
    if(!classCP || (classCP->nameIndex <= 0) || (classCP->nameIndex >= clInfo->constPoolCount) || (clInfo->constPool[classCP->nameIndex].type != CONSTPOOL_TYPE_UTF8)) {
        RaiseException(env, "java/lang/ClassFormatError", NULL);
        return;
    }
    typeName = (const char *)clInfo->constPool[classCP->nameIndex].content;

    // The counts are on the stack, outermost first
    frame->stackPointer -= dimensions;
    for(i = 0; i < dimensions; i++) {
        counts[i] = (long)frame->stack[frame->stackPointer + i];
        if(counts[i] < 0) {
            RaiseNumber(env, "java/lang/NegativeArraySizeException", counts[i]);
            return;
        }
    }

    retVal = NewArrayOfType(env, clInfo->loader, typeName, counts[0]);
    // On the stack while the inner arrays are created (reachable for the GC)
    if(retVal) frame->stack[frame->stackPointer++] = (unsigned long)retVal;
    if(!retVal || (dimensions > 1 && !FillMultiArray(env, clInfo->loader, retVal, typeName, counts, dimensions))) {
        if(!(*env)->ExceptionOccurred(env)) RaiseException(env, "java/lang/OutOfMemoryError", NULL);
    }
}

/**
 * This method checks, if a thrown exception is handled by a certain
 * Exception-Handler
 *
 * @param env (JNIEnv *) the environment
 * @param method (struct MethodInfo *) the current method
 * @param index (int) the index into the constant pool
 * @return a flag, if this is a correct handler (1/0) (int)
 */
int IsExceptionHandler(JNIEnv *env, struct MethodInfo *method, int index) {
	JavaVM *vm = (JavaVM *)(*env)->reserved0;
	struct VMThread *thrd = (struct VMThread *)(*env)->reserved1;
	struct ClassInfo *clInf = (struct ClassInfo *)GetHeapAddress(*vm, method->clazz);
	struct ConstPoolClassContent *classCP;
	jclass clazz;
	jclass objClazz;

	if(index == 0) return 1;
	if(!clInf) {
        JA_DEBUGTRACE("Interpreter.exception.76\n");
		RaiseException(env, "java/lang/ClassFormatError", NULL);
		return 0;
	}

	if((index <= 0) || (index >= clInf->constPoolCount) || (clInf->constPool[index].type != CONSTPOOL_TYPE_CLASS)) {
        JA_DEBUGTRACE("Interpreter.exception.77\n");
		RaiseException(env, "java/lang/ClassFormatError", NULL);
		return 0;
	}
	classCP = (struct ConstPoolClassContent *)clInf->constPool[index].content;
	if((!classCP) || (classCP->nameIndex <= 0) || (classCP->nameIndex >= clInf->constPoolCount) || (clInf->constPool[classCP->nameIndex].type != CONSTPOOL_TYPE_UTF8)) {
        JA_DEBUGTRACE("Interpreter.exception.78\n");
		RaiseException(env, "java/lang/ClassFormatError", NULL);
		return 0;
	}

	// Nobody has loaded this class, so there cannot be such an exception
	if(!classCP->classHandle && !IsClassLoaded((const char *)clInf->constPool[classCP->nameIndex].content)) return 0;
	clazz = CachedClass(env, clInf, classCP);
	if(!clazz) return 0;

	objClazz = (*env)->GetObjectClass(env, (jobject)thrd->exception);

	if((*env)->IsAssignableFrom(env, objClazz, clazz) == JNI_TRUE)
		return 1;
	else
		return 0;
}

/**
 * This method interprets a java bytecode method
 *
 * @param env (JNIEnv *) the environment
 * @param method (struct MethodInfo *) the method to run
 * @param frame (struct MethodFrame *) the frame
 */
void InterpretMethod(JNIEnv *env, struct MethodInfo *method, struct MethodFrame *frame) {
	frame->pc = 0;
	InterpretMethodAt(env, method, frame, 0);
}

static void TraceByteCode(JNIEnv *env, struct MethodInfo *method, struct MethodFrame *frame) {
	struct VMThread *thrd = (struct VMThread *)(*env)->reserved1;
	struct ClassInfo *clInfo = (struct ClassInfo *)GetHeapAddress(NULL, method->clazz);
	int top = 0;

	if(frame->stackPointer>0) top = frame->stack[frame->stackPointer-1];
	Forbid();
	printf("%x: %s.%s%s ->%3x %s, Stack: %x, stackpointer: %i\n", (int)thrd->systemTask, clInfo ? (char *)clInfo->className : "?", method->name, method->type, frame->pc, (mnemonicName[method->code[frame->pc]]), top, frame->stackPointer);
	Permit();
}

/*
 * The byte codes that most code consists of, as far as they need no other
 * part of the VM: no calls, no exceptions, nothing that is used for the first
 * time. Runs from frame->pc to the first other one, which is left to
 * InterpretMethodAt(), like branches backwards (it counts them for the JIT).
 * At the start of a program most code runs once or twice and is never
 * translated, so this is about a tenth of the time until a Swing window opens.
 */
static void FastByteCodes(struct MethodInfo *method, struct MethodFrame *frame) {
	const unsigned char *code = method->code, *p = code + frame->pc;
	unsigned long *sp = frame->stack + frame->stackPointer;	/* first free slot */
	unsigned long *locals = frame->locals;
	struct ConstPoolEntry *pool = NULL;
	unsigned long value;
	long left, right;

/* Entry of the constant pool; the table is only fetched when needed */
#define POOL(index) ((pool ? pool : (pool = (*(struct ClassInfo **)method->clazz)->constPool))[index])
#define INDEX ((p[1] << 8) | p[2])
/* (the operands stay on the stack if the branch goes backwards) */
#define BRANCH(count, condition) \
		if(condition) { \
			if(p[1] & 0x80) break; \
			p += INDEX; \
		} \
		else p += 3; \
		sp -= count; \
		continue

	for(;;) {
		switch(*p) {
			case JOP_NOP: p++; continue;
			case JOP_ACONST_NULL: *sp++ = 0; p++; continue;
			case JOP_ICONST_M1: case JOP_ICONST_0: case JOP_ICONST_1: case JOP_ICONST_2:
			case JOP_ICONST_3: case JOP_ICONST_4: case JOP_ICONST_5:
				*sp++ = (long)*p++ - JOP_ICONST_0; continue;
			case JOP_BIPUSH: *sp++ = (long)(signed char)p[1]; p += 2; continue;
			case JOP_SIPUSH: *sp++ = (long)(short)INDEX; p += 3; continue;

			case JOP_LDC: case JOP_LDC_W: {
				struct ConstPoolEntry *e = &POOL(*p == JOP_LDC ? p[1] : INDEX);
				if(e->type == CONSTPOOL_TYPE_STRING) {
					value = (unsigned long)((struct ConstPoolStringContent *)e->content)->string;
					if(!value) break;	/* the first time */
				}
				else if(e->type == CONSTPOOL_TYPE_INTEGER || e->type == CONSTPOOL_TYPE_FLOAT)
					value = ((struct ConstPoolIntegerContent *)e->content)->intValue;
				else break;
				*sp++ = value;
				p += *p == JOP_LDC ? 2 : 3;
				continue;
			}

			case JOP_ILOAD: case JOP_FLOAD: case JOP_ALOAD: *sp++ = locals[p[1]]; p += 2; continue;
			case JOP_ILOAD_0: case JOP_FLOAD_0: case JOP_ALOAD_0: *sp++ = locals[0]; p++; continue;
			case JOP_ILOAD_1: case JOP_FLOAD_1: case JOP_ALOAD_1: *sp++ = locals[1]; p++; continue;
			case JOP_ILOAD_2: case JOP_FLOAD_2: case JOP_ALOAD_2: *sp++ = locals[2]; p++; continue;
			case JOP_ILOAD_3: case JOP_FLOAD_3: case JOP_ALOAD_3: *sp++ = locals[3]; p++; continue;
			case JOP_ISTORE: case JOP_FSTORE: case JOP_ASTORE: locals[p[1]] = *--sp; p += 2; continue;
			case JOP_ISTORE_0: case JOP_FSTORE_0: case JOP_ASTORE_0: locals[0] = *--sp; p++; continue;
			case JOP_ISTORE_1: case JOP_FSTORE_1: case JOP_ASTORE_1: locals[1] = *--sp; p++; continue;
			case JOP_ISTORE_2: case JOP_FSTORE_2: case JOP_ASTORE_2: locals[2] = *--sp; p++; continue;
			case JOP_ISTORE_3: case JOP_FSTORE_3: case JOP_ASTORE_3: locals[3] = *--sp; p++; continue;

			case JOP_POP: sp--; p++; continue;
			case JOP_DUP: sp[0] = sp[-1]; sp++; p++; continue;
			case JOP_DUP_X1: sp[0] = value = sp[-1]; sp[-1] = sp[-2]; sp[-2] = value; sp++; p++; continue;

			case JOP_IADD: sp--; sp[-1] += sp[0]; p++; continue;
			case JOP_ISUB: sp--; sp[-1] -= sp[0]; p++; continue;
			case JOP_IAND: sp--; sp[-1] &= sp[0]; p++; continue;
			case JOP_IOR: sp--; sp[-1] |= sp[0]; p++; continue;
			case JOP_ARRAYLENGTH: {
				struct ArrayObjectInfo **array = (struct ArrayObjectInfo **)sp[-1];
				if(!array) break;
				sp[-1] = (*array)->arrayLength;
				p++;
				continue;
			}
			case JOP_IALOAD: case JOP_FALOAD: case JOP_AALOAD: case JOP_CALOAD: {
				struct ArrayObjectInfo **array = (struct ArrayObjectInfo **)sp[-2];
				value = sp[-1];
				if(!array || value >= (unsigned long)(*array)->arrayLength) break;
				if(*p == JOP_CALOAD) value = ((unsigned short *)(*array + 1))[value];
				else value = ((unsigned long *)(*array + 1))[value];
				sp--;
				sp[-1] = value;
				p++;
				continue;
			}
			case JOP_IINC: locals[p[1]] += (long)(signed char)p[2]; p += 3; continue;

			case JOP_IFEQ: case JOP_IFNULL: BRANCH(1, sp[-1] == 0);
			case JOP_IFNE: case JOP_IFNONNULL: BRANCH(1, sp[-1] != 0);
			case JOP_IFLT: BRANCH(1, (long)sp[-1] < 0);
			case JOP_IFGE: BRANCH(1, (long)sp[-1] >= 0);
			case JOP_IFGT: BRANCH(1, (long)sp[-1] > 0);
			case JOP_IFLE: BRANCH(1, (long)sp[-1] <= 0);
			case JOP_IF_ICMPEQ: case JOP_IF_ACMPEQ: BRANCH(2, sp[-2] == sp[-1]);
			case JOP_IF_ICMPNE: case JOP_IF_ACMPNE: BRANCH(2, sp[-2] != sp[-1]);
			case JOP_IF_ICMPLT: left = sp[-2]; right = sp[-1]; BRANCH(2, left < right);
			case JOP_IF_ICMPGE: left = sp[-2]; right = sp[-1]; BRANCH(2, left >= right);
			case JOP_IF_ICMPGT: left = sp[-2]; right = sp[-1]; BRANCH(2, left > right);
			case JOP_IF_ICMPLE: left = sp[-2]; right = sp[-1]; BRANCH(2, left <= right);
			case JOP_GOTO:
				// (an empty loop: nothing would ever end it)
				if(!INDEX) break;
				BRANCH(0, 1);

			case JOP_GETFIELD: case JOP_PUTFIELD: case JOP_GETSTATIC: case JOP_PUTSTATIC: {
				struct ConstPoolEntry *e = &POOL(INDEX);
				struct FieldInfo *f;
				char type;

				if(e->type != CONSTPOOL_TYPE_FIELDREF) break;
				f = (struct FieldInfo *)((struct ConstPoolRefContent *)e->content)->reference;
				if(!f) break;		/* the first time */
				type = f->type[0];
				if(type != 'L' && type != 'I' && type != '[' && type != 'F' && (type != 'Z' || (*p != JOP_GETFIELD && *p != JOP_PUTFIELD))) break;
				if(*p == JOP_GETSTATIC) *sp++ = f->value.i;
				else if(*p == JOP_PUTSTATIC) f->value.i = *--sp;
				else if(*p == JOP_GETFIELD) {
					char **object = (char **)sp[-1];
					if(!object) break;
					value = *(unsigned long *)(*object + f->position);
					sp[-1] = type == 'Z' ? value == JNI_TRUE : value;
				}
				else {
					char **object = (char **)sp[-2];
					if(!object) break;
					*(unsigned long *)(*object + f->position) = sp[-1];
					sp -= 2;
				}
				p += 3;
				continue;
			}
		}
		break;
	}
#undef BRANCH
#undef INDEX
#undef POOL
	frame->pc = p - code;
	frame->stackPointer = sp - frame->stack;
}

/**
 * Like InterpretMethod, but starts at frame->pc. With skipJit set, the
 * first byte code runs in the interpreter even where there is native code
 * (the native code just returned there).
 */
void InterpretMethodAt(JNIEnv *env, struct MethodInfo *method, struct MethodFrame *frame, int skipJit) {
	JavaVM *vm = (JavaVM *)(*env)->reserved0;
	struct VMThread *thrd = (struct VMThread *)(*env)->reserved1;
	int addr, addr2;
	int wide=0;
#ifdef JAMIGA_JIT
	int jitSkip = skipJit;
#endif
        struct MethodFrame *nextFrame;

	while(1) {
		// Check for exceptions
		while(thrd->exception) {
			for(addr = 0; addr < method->exceptionTableLength; addr++) {
				if((frame->pc > method->exceptionTable[addr].startPC) &&
					(frame->pc <=method->exceptionTable[addr].endPC) &&
					(IsExceptionHandler(env, method, method->exceptionTable[addr].catchType))) {
					frame->pc = method->exceptionTable[addr].handlerPC;
					// a handler starts with an empty operand stack
					frame->stackPointer = 0;
					frame->stack[frame->stackPointer++] = (unsigned long)thrd->exception;
					thrd->exception = NULL;
					break;
				}
			}

			if(thrd->exception) {
				// When execution gets here, exception cannot be handled by current method, therefore
				// go to the previous method
                                if(frame->flags & METHODFRAME_FLAG_RETURN) return;
				if(frame->prev) {
					frame = RemoveAndPrev(env, frame);
					method = frame->runningMethod;
					thrd->currentFrame = frame;
					if(method->flags & METHOD_FLAG_NATIVE) return;
				}
				else
					return;
			}
		}
		if(wide) wide--;

#ifdef JAMIGA_JIT
		// JIT: run native code where there is some; it returns at the first
		// byte code it does not translate, which the interpreter then executes
		if(jitEnabled) {
			if(jitSkip)
				jitSkip = 0;
			else if(method->jitCode) {
				if(!wide && !(method->jitEntry[frame->pc] & JIT_NOENTER) && JIT_CAN_RUN(frame)) {
					JitRun(env, method, frame);
					jitSkip = 1;
					continue;
				}
			}
			else if(method->jitState == 0) {
				if(frame->pc == 0) {
					method->jitCount++;
					if(method->jitCalls < 255) method->jitCalls++;
				}
				if(method->jitCount >= jitThreshold) {
					JitCompile(env, method);
					if(method->jitCode) continue;
				}
			}
		}
#endif

		// Trace output only when debugging: this ran before every byte code
		// or while the VM looks for a place to end this thread
		if(debug) {
			if(debug & DEBUG_POLL) {
				JaPoll(env);
				if(thrd->exception) {
					// Thread.stop(): as if this byte code had
					// thrown it (a handler looks behind it)
					frame->pc++;
					wide = 0;
					continue;
				}
			}
			if(debug & DEBUG_TRACE) TraceByteCode(env, method, frame);
		}
		// (where there is native code it goes on after one byte code)
		else if(!wide && !method->jitCode) FastByteCodes(method, frame);

		switch(method->code[frame->pc]) {
			case JOP_NOP:
				frame->pc++;
				break;
			
			case JOP_ACONST_NULL:
			case JOP_ICONST_0:
				frame->stack[frame->stackPointer++] = 0;
				if(frame->stackPointer >= frame->stackSize) {
        JA_DEBUGTRACE("Interpreter.exception.81\n");
                                    RaiseException(env, "java/lang/StackOverflowError", NULL);
                                }
				frame->pc++;
				break;

			case JOP_ICONST_M1:
				frame->stack[frame->stackPointer++] = -1;
				if(frame->stackPointer >= frame->stackSize) {
        JA_DEBUGTRACE("Interpreter.exception.82\n");
                                    RaiseException(env, "java/lang/StackOverflowError", NULL);
                                }
				frame->pc++;
				break;

			case JOP_ICONST_1:
			case JOP_ICONST_2:
			case JOP_ICONST_3:
			case JOP_ICONST_4:
			case JOP_ICONST_5:
				frame->stack[frame->stackPointer++] = method->code[frame->pc] - JOP_ICONST_1 + 1;
				if(frame->stackPointer >= frame->stackSize) {
        JA_DEBUGTRACE("Interpreter.exception.83\n");
                                    RaiseException(env, "java/lang/StackOverflowError", NULL);
                                }
				frame->pc++;
				break;

			case JOP_LCONST_0:
			case JOP_LCONST_1:
				if(frame->stackPointer+2 >= frame->stackSize) {
        JA_DEBUGTRACE("Interpreter.exception.84\n");
					RaiseException(env, "java/lang/StackOverflowError", NULL);
                                }
				else {
					frame->stack[frame->stackPointer++] = 0;
					frame->stack[frame->stackPointer++] = method->code[frame->pc] - JOP_LCONST_0;
				}
				frame->pc++;
				break;

			case JOP_FCONST_0:
				frame->stack[frame->stackPointer++] = JAVA_FLOAT_ZERO;
				if(frame->stackPointer >= frame->stackSize) {
        JA_DEBUGTRACE("Interpreter.exception.85\n");
                                    RaiseException(env, "java/lang/StackOverflowError", NULL);
                                }
				frame->pc++;
				break;

			case JOP_FCONST_1:
				frame->stack[frame->stackPointer++] = JAVA_FLOAT_ONE;
				if(frame->stackPointer >= frame->stackSize) {
        JA_DEBUGTRACE("Interpreter.exception.86\n");
                                    RaiseException(env, "java/lang/StackOverflowError", NULL);
                                }
				frame->pc++;
				break;

			case JOP_FCONST_2:
				frame->stack[frame->stackPointer++] = JAVA_FLOAT_TWO;
				if(frame->stackPointer >= frame->stackSize) {
        JA_DEBUGTRACE("Interpreter.exception.87\n");
                                    RaiseException(env, "java/lang/StackOverflowError", NULL);
                                }
				frame->pc++;
				break;

			case JOP_DCONST_0:
				if(frame->stackPointer+2 >= frame->stackSize) {
        JA_DEBUGTRACE("Interpreter.exception.88\n");
					RaiseException(env, "java/lang/StackOverflowError", NULL);
                                }
				else {
					frame->stack[frame->stackPointer++] = JAVA_DOUBLE_ZERO_HI;
					frame->stack[frame->stackPointer++] = JAVA_DOUBLE_ZERO_LO;
				}
				frame->pc++;
				break;

			case JOP_DCONST_1:
				if(frame->stackPointer+2 >= frame->stackSize) {
        JA_DEBUGTRACE("Interpreter.exception.89\n");
					RaiseException(env, "java/lang/StackOverflowError", NULL);
                                }
				else {
					frame->stack[frame->stackPointer++] = JAVA_DOUBLE_ONE_HI;
					frame->stack[frame->stackPointer++] = JAVA_DOUBLE_ONE_LO;
				}
				frame->pc++;
				break;

			case JOP_BIPUSH:
				frame->stack[frame->stackPointer++] = (signed long)((signed char)method->code[frame->pc+1]);
				if(frame->stackPointer >= frame->stackSize) {
        JA_DEBUGTRACE("Interpreter.exception.90\n");
                                    RaiseException(env, "java/lang/StackOverflowError", NULL);
                                }
				frame->pc += 2;
				break;

			case JOP_SIPUSH:
				addr = (signed long)((signed short)((((unsigned short)method->code[frame->pc+1])<<8) | ((unsigned short)method->code[frame->pc+2])));
				frame->stack[frame->stackPointer++] = addr;
				if(frame->stackPointer >= frame->stackSize) {
        JA_DEBUGTRACE("Interpreter.exception.91\n");
                                    RaiseException(env, "java/lang/StackOverflowError", NULL);
                                }
				frame->pc += 3;
				break;

			case JOP_LDC:
				frame->pc += 2;
				LoadDataFromConstPool(env, method, frame, (unsigned long)method->code[frame->pc-1], 1);
				break;

			case JOP_LDC_W:
				addr = (((unsigned short)method->code[frame->pc+1])<<8) | ((unsigned short)method->code[frame->pc+2]);
				frame->pc += 3;
				LoadDataFromConstPool(env, method, frame, addr, 1);
				break;

			case JOP_LDC2_W:
				addr = (((unsigned short)method->code[frame->pc+1])<<8) | ((unsigned short)method->code[frame->pc+2]);
				frame->pc += 3;
				LoadDataFromConstPool(env, method, frame, addr, 2);
				break;

			case JOP_ILOAD:
			case JOP_FLOAD:
			case JOP_ALOAD:
				if(wide)
					addr = (((unsigned long)method->code[frame->pc+1])<<8) | ((unsigned long)method->code[frame->pc+2]);
				else
					addr = ((unsigned long)method->code[frame->pc+1]);

				if(frame->stackPointer >= frame->stackSize) {
        JA_DEBUGTRACE("Interpreter.exception.92\n");
					RaiseException(env, "java/lang/StackOverflowError", NULL);
                                }
				else
					frame->stack[frame->stackPointer++] = frame->locals[addr];

				frame->pc += 2+wide;
				break;

			case JOP_LLOAD:
			case JOP_DLOAD:
				if(wide)
					addr = (((unsigned long)method->code[frame->pc+1])<<8) | ((unsigned long)method->code[frame->pc+2]);
				else
					addr = ((unsigned long)method->code[frame->pc+1]);

				if(frame->stackPointer+2 > frame->stackSize) {
        JA_DEBUGTRACE("Interpreter.exception.93\n");
					RaiseException(env, "java/lang/StackOverflowError", NULL);
                                }
				else {
					frame->stack[frame->stackPointer++] = frame->locals[addr++];
					frame->stack[frame->stackPointer++] = frame->locals[addr];
				}
				frame->pc += 2+wide;
				break;

			case JOP_ILOAD_0:
			case JOP_FLOAD_0:
			case JOP_ALOAD_0:
				if(frame->stackPointer >= frame->stackSize) {
        JA_DEBUGTRACE("Interpreter.exception.94\n");
					RaiseException(env, "java/lang/StackOverflowError", NULL);
                                }
				else
					frame->stack[frame->stackPointer++] = frame->locals[0];
				frame->pc++;
				break;
			
			case JOP_ILOAD_1:
			case JOP_FLOAD_1:
			case JOP_ALOAD_1:
				if(frame->stackPointer >= frame->stackSize) {
        JA_DEBUGTRACE("Interpreter.exception.95\n");
					RaiseException(env, "java/lang/StackOverflowError", NULL);
                                }
				else
					frame->stack[frame->stackPointer++] = frame->locals[1];
				frame->pc++;
				break;

			case JOP_ILOAD_2:
			case JOP_FLOAD_2:
			case JOP_ALOAD_2:
				if(frame->stackPointer >= frame->stackSize) {
        JA_DEBUGTRACE("Interpreter.exception.96\n");
					RaiseException(env, "java/lang/StackOverflowError", NULL);
                                }
				else
					frame->stack[frame->stackPointer++] = frame->locals[2];
				frame->pc++;
				break;

			case JOP_ILOAD_3:
			case JOP_FLOAD_3:
			case JOP_ALOAD_3:
				if(frame->stackPointer >= frame->stackSize) {
        JA_DEBUGTRACE("Interpreter.exception.97\n");
					RaiseException(env, "java/lang/StackOverflowError", NULL);
                                }
				else
					frame->stack[frame->stackPointer++] = frame->locals[3];
				frame->pc++;
				break;

			case JOP_LLOAD_0:
			case JOP_DLOAD_0:
				if(frame->stackPointer+2 > frame->stackSize) {
        JA_DEBUGTRACE("Interpreter.exception.98\n");
					RaiseException(env, "java/lang/StackOverflowError", NULL);
                                }
				else {
					frame->stack[frame->stackPointer++] = frame->locals[0];
					frame->stack[frame->stackPointer++] = frame->locals[1];
				}
				frame->pc++;
				break;

			case JOP_LLOAD_1:
			case JOP_DLOAD_1:
				if(frame->stackPointer+2 > frame->stackSize) {
        JA_DEBUGTRACE("Interpreter.exception.99\n");
					RaiseException(env, "java/lang/StackOverflowError", NULL);
                                }
				else {
					frame->stack[frame->stackPointer++] = frame->locals[1];
					frame->stack[frame->stackPointer++] = frame->locals[2];
				}
				frame->pc++;
				break;

			case JOP_LLOAD_2:
			case JOP_DLOAD_2:
				if(frame->stackPointer+2 > frame->stackSize) {
        JA_DEBUGTRACE("Interpreter.exception.100\n");
					RaiseException(env, "java/lang/StackOverflowError", NULL);
                                }
				else {
					frame->stack[frame->stackPointer++] = frame->locals[2];
					frame->stack[frame->stackPointer++] = frame->locals[3];
				}
				frame->pc++;
				break;

			case JOP_LLOAD_3:
			case JOP_DLOAD_3:
				if(frame->stackPointer+2 > frame->stackSize) {
        JA_DEBUGTRACE("Interpreter.exception.101\n");
					RaiseException(env, "java/lang/StackOverflowError", NULL);
                                }
				else {
					frame->stack[frame->stackPointer++] = frame->locals[3];
					frame->stack[frame->stackPointer++] = frame->locals[4];
				}
				frame->pc++;
				break;

			case JOP_IALOAD:
			case JOP_FALOAD:
			case JOP_AALOAD:
			case JOP_BALOAD:
			case JOP_CALOAD:
			case JOP_SALOAD:
				if(frame->stackPointer < 2) {
        JA_DEBUGTRACE("Interpreter.exception.102\n");
					RaiseException(env, "java/lang/StackOverflowError", NULL);
                                }
				else {
					addr2 = frame->stack[--frame->stackPointer]; // The array index
					addr = frame->stack[--frame->stackPointer]; // The array itself

					frame->stack[frame->stackPointer++] = Jop_ArrayLoad(env, (jarray)addr, addr2);
				}
				frame->pc++;
				break;

			case JOP_LALOAD:
			case JOP_DALOAD:
				if(frame->stackPointer < 2) {
        JA_DEBUGTRACE("Interpreter.exception.103\n");
					RaiseException(env, "java/lang/StackOverflowError", NULL);
                                }
				else {
					addr2 = frame->stack[--frame->stackPointer]; // The array index
					addr = frame->stack[--frame->stackPointer]; // The array itself

					((unsigned long long *)&frame->stack[frame->stackPointer])[0] = Jop_ArrayLoad64(env, (jarray)addr, addr2);
					frame->stackPointer+=2;
				}
				frame->pc++;
				break;

			case JOP_ISTORE:
			case JOP_FSTORE:
			case JOP_ASTORE:
				if(wide)
					addr = (((unsigned long)method->code[frame->pc+1])<<8) | ((unsigned long)method->code[frame->pc+2]);
				else
					addr = ((unsigned long)method->code[frame->pc+1]);

				if(frame->stackPointer < 1) {
        JA_DEBUGTRACE("Interpreter.exception.104\n");
					RaiseException(env, "java/lang/StackOverflowError", NULL);
                                }
				else
					frame->locals[addr] = frame->stack[--frame->stackPointer];

				frame->pc += 2+wide;
				break;

			case JOP_LSTORE:
			case JOP_DSTORE:
				if(wide)
					addr = (((unsigned long)method->code[frame->pc+1])<<8) | ((unsigned long)method->code[frame->pc+2]);
				else
					addr = ((unsigned long)method->code[frame->pc+1]);

				if(frame->stackPointer < 2) {
        JA_DEBUGTRACE("Interpreter.exception.105\n");
					RaiseException(env, "java/lang/StackOverflowError", NULL);
                                }
				else {
					frame->locals[addr+1] = frame->stack[--frame->stackPointer];
					frame->locals[addr] = frame->stack[--frame->stackPointer];
				}

				frame->pc += 2+wide;
				break;

			case JOP_ISTORE_0:
			case JOP_FSTORE_0:
			case JOP_ASTORE_0:
				if(frame->stackPointer < 1) {
        JA_DEBUGTRACE("Interpreter.exception.106\n");
					RaiseException(env, "java/lang/StackOverflowError", NULL);
                                }
				else
					frame->locals[0] = frame->stack[--frame->stackPointer];

				frame->pc++;
				break;

			case JOP_ISTORE_1:
			case JOP_FSTORE_1:
			case JOP_ASTORE_1:
				if(frame->stackPointer < 1) {
        JA_DEBUGTRACE("Interpreter.exception.107\n");
					RaiseException(env, "java/lang/StackOverflowError", NULL);
                                }
				else
					frame->locals[1] = frame->stack[--frame->stackPointer];

				frame->pc++;
				break;

			case JOP_ISTORE_2:
			case JOP_FSTORE_2:
			case JOP_ASTORE_2:
				if(frame->stackPointer < 1) {
        JA_DEBUGTRACE("Interpreter.exception.108\n");
					RaiseException(env, "java/lang/StackOverflowError", NULL);
                                }
				else
					frame->locals[2] = frame->stack[--frame->stackPointer];

				frame->pc++;
				break;

			case JOP_ISTORE_3:
			case JOP_FSTORE_3:
			case JOP_ASTORE_3:
				if(frame->stackPointer < 1) {
        JA_DEBUGTRACE("Interpreter.exception.109\n");
					RaiseException(env, "java/lang/StackOverflowError", NULL);
                                }
				else
					frame->locals[3] = frame->stack[--frame->stackPointer];

				frame->pc++;
				break;

			case JOP_LSTORE_0:
			case JOP_DSTORE_0:
				if(frame->stackPointer < 2) {
        JA_DEBUGTRACE("Interpreter.exception.110\n");
					RaiseException(env, "java/lang/StackOverflowError", NULL);
                                }
				else {
					frame->locals[1] = frame->stack[--frame->stackPointer];
					frame->locals[0] = frame->stack[--frame->stackPointer];
				}

				frame->pc++;
				break;

			case JOP_LSTORE_1:
			case JOP_DSTORE_1:
				if(frame->stackPointer < 2) {
        JA_DEBUGTRACE("Interpreter.exception.111\n");
					RaiseException(env, "java/lang/StackOverflowError", NULL);
                                }
				else {
					frame->locals[2] = frame->stack[--frame->stackPointer];
					frame->locals[1] = frame->stack[--frame->stackPointer];
				}

				frame->pc++;
				break;

			case JOP_LSTORE_2:
			case JOP_DSTORE_2:
				if(frame->stackPointer < 2) {
        JA_DEBUGTRACE("Interpreter.exception.112\n");
					RaiseException(env, "java/lang/StackOverflowError", NULL);
                                }
				else {
					frame->locals[3] = frame->stack[--frame->stackPointer];
					frame->locals[2] = frame->stack[--frame->stackPointer];
				}

				frame->pc++;
				break;

			case JOP_LSTORE_3:
			case JOP_DSTORE_3:
				if(frame->stackPointer < 2) {
        JA_DEBUGTRACE("Interpreter.exception.113\n");
					RaiseException(env, "java/lang/StackOverflowError", NULL);
                                }
				else {
					frame->locals[4] = frame->stack[--frame->stackPointer];
					frame->locals[3] = frame->stack[--frame->stackPointer];
				}

				frame->pc++;
				break;

			case JOP_IASTORE:
			case JOP_FASTORE:
			case JOP_AASTORE:
			case JOP_BASTORE:
			case JOP_CASTORE:
			case JOP_SASTORE:
				if(frame->stackPointer < 3) {
        JA_DEBUGTRACE("Interpreter.exception.114\n");
					RaiseException(env, "java/lang/StackOverflowError", NULL);
                                }
				else {
					wide = frame->stack[--frame->stackPointer]; // the value
					addr2 = frame->stack[--frame->stackPointer]; // The array index
					addr = frame->stack[--frame->stackPointer]; // The array itself

					Jop_ArrayStore(env, (jarray)addr, addr2, wide);
					wide = 0;
				}
				frame->pc++;
				break;

			case JOP_LASTORE:
			case JOP_DASTORE:
				if(frame->stackPointer < 4) {
        JA_DEBUGTRACE("Interpreter.exception.115\n");
					RaiseException(env, "java/lang/StackOverflowError", NULL);
                                }
				else {
					addr2 = frame->stack[frame->stackPointer-3]; // The array index
					addr = frame->stack[frame->stackPointer-4]; // The array itself

					Jop_ArrayStore64(env, (jarray)addr, addr2, ((unsigned long long *)&frame->stack[frame->stackPointer-2])[0]);
					frame->stackPointer-=4;
				}
				frame->pc++;
				break;

			case JOP_POP:
				if(frame->stackPointer < 1) {
        JA_DEBUGTRACE("Interpreter.exception.116\n");
					RaiseException(env, "java/lang/StackOverflowError", NULL);
                                }
				else
					frame->stackPointer--;
				frame->pc++;
				break;

			case JOP_POP2:
				if(frame->stackPointer < 2) {
        JA_DEBUGTRACE("Interpreter.exception.117\n");
					RaiseException(env, "java/lang/StackOverflowError", NULL);
                                }
				else
					frame->stackPointer -= 2;
				frame->pc++;
				break;

			case JOP_DUP:
				if((frame->stackPointer < 1) || (frame->stackPointer >= frame->stackSize)) {
        JA_DEBUGTRACE("Interpreter.exception.118\n");
					RaiseException(env, "java/lang/StackOverflowError", NULL);
                                }
				else {
					frame->stack[frame->stackPointer] = frame->stack[frame->stackPointer-1];
					frame->stackPointer++;
				}
				frame->pc++;
				break;

			case JOP_DUP_X1:
				if((frame->stackPointer < 2) || (frame->stackPointer >= frame->stackSize)) {
        JA_DEBUGTRACE("Interpreter.exception.119\n");
					RaiseException(env, "java/lang/StackOverflowError", NULL);
                                }
				else {
					frame->stack[frame->stackPointer]   = frame->stack[frame->stackPointer-1];
					frame->stack[frame->stackPointer-1] = frame->stack[frame->stackPointer-2];
					frame->stack[frame->stackPointer-2] = frame->stack[frame->stackPointer];
					frame->stackPointer++;
				}
				frame->pc++;
				break;

			case JOP_DUP_X2:
				if((frame->stackPointer < 3) || (frame->stackPointer >= frame->stackSize)) {
        JA_DEBUGTRACE("Interpreter.exception.120\n");
					RaiseException(env, "java/lang/StackOverflowError", NULL);
                                }
				else {
					frame->stack[frame->stackPointer]   = frame->stack[frame->stackPointer-1];
					frame->stack[frame->stackPointer-1] = frame->stack[frame->stackPointer-2];
					frame->stack[frame->stackPointer-2] = frame->stack[frame->stackPointer-3];
					frame->stack[frame->stackPointer-3] = frame->stack[frame->stackPointer];
					frame->stackPointer++;
				}
				frame->pc++;
				break;

			case JOP_DUP2:
				if((frame->stackPointer < 2) || (frame->stackPointer+2 > frame->stackSize)) {
        JA_DEBUGTRACE("Interpreter.exception.121\n");
					RaiseException(env, "java/lang/StackOverflowError", NULL);
                                }
				else {
					frame->stack[frame->stackPointer]   = frame->stack[frame->stackPointer-2];
					frame->stack[frame->stackPointer+1] = frame->stack[frame->stackPointer-1];
					frame->stackPointer+=2;
				}
				frame->pc++;
				break;

			case JOP_DUP2_X1:
				if((frame->stackPointer < 3) || (frame->stackPointer+2 > frame->stackSize)) {
        JA_DEBUGTRACE("Interpreter.exception.122\n");
					RaiseException(env, "java/lang/StackOverflowError", NULL);
                                }
				else {
					frame->stack[frame->stackPointer+1] = frame->stack[frame->stackPointer-1];
					frame->stack[frame->stackPointer]   = frame->stack[frame->stackPointer-2];
					frame->stack[frame->stackPointer-1] = frame->stack[frame->stackPointer-3];
					frame->stack[frame->stackPointer-2] = frame->stack[frame->stackPointer+1];
					frame->stack[frame->stackPointer-3] = frame->stack[frame->stackPointer];
					frame->stackPointer+=2;
				}
				frame->pc++;
				break;

			case JOP_DUP2_X2:
				if((frame->stackPointer < 4) || (frame->stackPointer+2 > frame->stackSize)) {
        JA_DEBUGTRACE("Interpreter.exception.123\n");
					RaiseException(env, "java/lang/StackOverflowError", NULL);
                                }
				else {
					frame->stack[frame->stackPointer+1] = frame->stack[frame->stackPointer-1];
					frame->stack[frame->stackPointer]   = frame->stack[frame->stackPointer-2];
					frame->stack[frame->stackPointer-1] = frame->stack[frame->stackPointer-3];
					frame->stack[frame->stackPointer-2] = frame->stack[frame->stackPointer-4];
					frame->stack[frame->stackPointer-3] = frame->stack[frame->stackPointer+1];
					frame->stack[frame->stackPointer-4] = frame->stack[frame->stackPointer];
					frame->stackPointer += 2;
				}
				frame->pc++;
				break;

			case JOP_SWAP:
				if(frame->stackPointer < 2) {
        JA_DEBUGTRACE("Interpreter.exception.124\n");
					RaiseException(env, "java/lang/StackOverflowError", NULL);
                                }
				else {
					addr = frame->stack[frame->stackPointer-1];
					frame->stack[frame->stackPointer-1] = frame->stack[frame->stackPointer-2];
					frame->stack[frame->stackPointer-2] = addr;
				}
				frame->pc++;
				break;

			case JOP_IADD:
				if(frame->stackPointer < 2) {
        JA_DEBUGTRACE("Interpreter.exception.125\n");
					RaiseException(env, "java/lang/StackOverflowError", NULL);
                                }
				else {
					frame->stack[frame->stackPointer-2] += frame->stack[frame->stackPointer-1];
					frame->stackPointer--;
				}
				frame->pc++;
				break;

			case JOP_LADD:
				if(frame->stackPointer < 4) {
        JA_DEBUGTRACE("Interpreter.exception.126\n");
					RaiseException(env, "java/lang/StackOverflowError", NULL);
                                }
				else {
					((signed long long *)&frame->stack[frame->stackPointer-4])[0] += ((signed long long *)&frame->stack[frame->stackPointer-2])[0];
					frame->stackPointer -= 2;
				}
				frame->pc++;
				break;

			case JOP_FADD:
				if(frame->stackPointer < 2) {
        JA_DEBUGTRACE("Interpreter.exception.127\n");
					RaiseException(env, "java/lang/StackOverflowError", NULL);
                                }
				else {
					((float *)&frame->stack[frame->stackPointer-2])[0] = JaFAdd(((float *)&frame->stack[frame->stackPointer-2])[0], ((float *)&frame->stack[frame->stackPointer-1])[0]);
					frame->stackPointer--;
				}
				frame->pc++;
				break;

			case JOP_DADD:
				if(frame->stackPointer < 4) {
        JA_DEBUGTRACE("Interpreter.exception.128\n");
					RaiseException(env, "java/lang/StackOverflowError", NULL);
                                }
				else {
					((double *)&frame->stack[frame->stackPointer-4])[0] = JaDAdd(((double *)&frame->stack[frame->stackPointer-4])[0], ((double *)&frame->stack[frame->stackPointer-2])[0]);
					frame->stackPointer-=2;
				}
				frame->pc++;
				break;

			case JOP_ISUB:
				if(frame->stackPointer < 2) {
        JA_DEBUGTRACE("Interpreter.exception.129\n");
					RaiseException(env, "java/lang/StackOverflowError", NULL);
                                }
				else {
					frame->stack[frame->stackPointer-2] -= frame->stack[frame->stackPointer-1];
					frame->stackPointer--;
				}
				frame->pc++;
				break;

			case JOP_LSUB:
				if(frame->stackPointer < 4) {
        JA_DEBUGTRACE("Interpreter.exception.130\n");
					RaiseException(env, "java/lang/StackOverflowError", NULL);
                                }
				else {
					((signed long long *)&frame->stack[frame->stackPointer-4])[0] -= ((signed long long *)&frame->stack[frame->stackPointer-2])[0];
					frame->stackPointer -= 2;
				}
				frame->pc++;
				break;

			case JOP_FSUB:
				if(frame->stackPointer < 2) {
        JA_DEBUGTRACE("Interpreter.exception.131\n");
					RaiseException(env, "java/lang/StackOverflowError", NULL);
                                }
				else {
					((float *)&frame->stack[frame->stackPointer-2])[0] = JaFSub(((float *)&frame->stack[frame->stackPointer-2])[0], ((float *)&frame->stack[frame->stackPointer-1])[0]);
					frame->stackPointer--;
				}
				frame->pc++;
				break;

			case JOP_DSUB:
				if(frame->stackPointer < 4) {
        JA_DEBUGTRACE("Interpreter.exception.132\n");
					RaiseException(env, "java/lang/StackOverflowError", NULL);
                                }
				else {
					((double *)&frame->stack[frame->stackPointer-4])[0] = JaDSub(((double *)&frame->stack[frame->stackPointer-4])[0], ((double *)&frame->stack[frame->stackPointer-2])[0]);
					frame->stackPointer-=2;
				}
				frame->pc++;
				break;

			case JOP_IMUL:
				if(frame->stackPointer < 2) {
        JA_DEBUGTRACE("Interpreter.exception.133\n");
					RaiseException(env, "java/lang/StackOverflowError", NULL);
                                }
				else {
					frame->stack[frame->stackPointer-2] *= frame->stack[frame->stackPointer-1];
					frame->stackPointer--;
				}
				frame->pc++;
				break;

			case JOP_LMUL:
				if(frame->stackPointer < 4) {
        JA_DEBUGTRACE("Interpreter.exception.134\n");
					RaiseException(env, "java/lang/StackOverflowError", NULL);
                                }
				else {
					((signed long long *)&frame->stack[frame->stackPointer-4])[0] *= ((signed long long *)&frame->stack[frame->stackPointer-2])[0];
					frame->stackPointer -= 2;
				}
				frame->pc++;
				break;

			case JOP_FMUL:
				if(frame->stackPointer < 2) {
        JA_DEBUGTRACE("Interpreter.exception.135\n");
					RaiseException(env, "java/lang/StackOverflowError", NULL);
                                }
				else {
					((float *)&frame->stack[frame->stackPointer-2])[0] = JaFMul(((float *)&frame->stack[frame->stackPointer-2])[0], ((float *)&frame->stack[frame->stackPointer-1])[0]);
					frame->stackPointer--;
				}
				frame->pc++;
				break;

			case JOP_DMUL:
				if(frame->stackPointer < 4) {
        JA_DEBUGTRACE("Interpreter.exception.136\n");
					RaiseException(env, "java/lang/StackOverflowError", NULL);
                                }
				else {
					((double *)&frame->stack[frame->stackPointer-4])[0] = JaDMul(((double *)&frame->stack[frame->stackPointer-4])[0], ((double *)&frame->stack[frame->stackPointer-2])[0]);
					frame->stackPointer-=2;
				}
				frame->pc++;
				break;

			case JOP_IDIV:
				if(frame->stackPointer < 2) {
        JA_DEBUGTRACE("Interpreter.exception.137\n");
					RaiseException(env, "java/lang/StackOverflowError", NULL);
                                }
				else if(!frame->stack[frame->stackPointer-1]) {
        JA_DEBUGTRACE("Interpreter.exception.138\n");
					RaiseException(env, "java/lang/ArithmeticException", "/ by zero");
				}
				else {
					/* signed (the stack slots are unsigned); MIN_VALUE / -1 = MIN_VALUE */
					long dividend = (long)frame->stack[frame->stackPointer-2];
					long divisor = (long)frame->stack[frame->stackPointer-1];
					frame->stack[frame->stackPointer-2] = divisor == -1
						? 0UL - (unsigned long)dividend : (unsigned long)(dividend / divisor);
					frame->stackPointer--;
				}
				frame->pc++;
				break;

			case JOP_LDIV:
				if(frame->stackPointer < 4) {
        JA_DEBUGTRACE("Interpreter.exception.139\n");
					RaiseException(env, "java/lang/StackOverflowError", NULL);
                                }
				else if(!((signed long long *)&frame->stack[frame->stackPointer-2])[0]) {
        JA_DEBUGTRACE("Interpreter.exception.140\n");
					RaiseException(env, "java/lang/ArithmeticException", "/ by zero");
                                }
				else {
					((signed long long *)&frame->stack[frame->stackPointer-4])[0] /= ((signed long long *)&frame->stack[frame->stackPointer-2])[0];
					frame->stackPointer -= 2;
				}
				frame->pc++;
				break;

			case JOP_FDIV:
				if(frame->stackPointer < 2) {
        JA_DEBUGTRACE("Interpreter.exception.141\n");
					RaiseException(env, "java/lang/StackOverflowError", NULL);
                                }
				else {
					((float *)&frame->stack[frame->stackPointer-2])[0] = JaFDiv(((float *)&frame->stack[frame->stackPointer-2])[0], ((float *)&frame->stack[frame->stackPointer-1])[0]);
					frame->stackPointer--;
				}
				frame->pc++;
				break;

			case JOP_DDIV:
				if(frame->stackPointer < 4) {
        JA_DEBUGTRACE("Interpreter.exception.142\n");
					RaiseException(env, "java/lang/StackOverflowError", NULL);
                                }
				else {
					((double *)&frame->stack[frame->stackPointer-4])[0] = JaDDiv(((double *)&frame->stack[frame->stackPointer-4])[0], ((double *)&frame->stack[frame->stackPointer-2])[0]);
					frame->stackPointer-=2;
				}
				frame->pc++;
				break;

			case JOP_IREM:
				if(frame->stackPointer < 2) {
        JA_DEBUGTRACE("Interpreter.exception.143\n");
					RaiseException(env, "java/lang/StackOverflowError", NULL);
                                }
				else if(!frame->stack[frame->stackPointer-1]) {
        JA_DEBUGTRACE("Interpreter.exception.144\n");
					RaiseException(env, "java/lang/ArithmeticException", "/ by zero");
                                }
				else {
					long dividend = (long)frame->stack[frame->stackPointer-2];
					long divisor = (long)frame->stack[frame->stackPointer-1];
					frame->stack[frame->stackPointer-2] = divisor == -1
						? 0 : (unsigned long)(dividend % divisor);
					frame->stackPointer--;
				}
				frame->pc++;
				break;

			case JOP_LREM:
				if(frame->stackPointer < 4) {
        JA_DEBUGTRACE("Interpreter.exception.145\n");
					RaiseException(env, "java/lang/StackOverflowError", NULL);
                                }
				else if(!((signed long long *)&frame->stack[frame->stackPointer-2])[0]) {
        JA_DEBUGTRACE("Interpreter.exception.146\n");
					RaiseException(env, "java/lang/ArithmeticException", "/ by zero");
                                }
				else {
					((signed long long *)&frame->stack[frame->stackPointer-4])[0] %= ((signed long long *)&frame->stack[frame->stackPointer-2])[0];
					frame->stackPointer -= 2;
				}
				frame->pc++;
				break;

			case JOP_FREM:
				if(frame->stackPointer < 2) {
        JA_DEBUGTRACE("Interpreter.exception.147\n");
					RaiseException(env, "java/lang/StackOverflowError", NULL);
                                }
				else {
					((float *)&frame->stack[frame->stackPointer-2])[0] = Jop_Frem(env, ((float *)&frame->stack[frame->stackPointer-2])[0], ((float *)&frame->stack[frame->stackPointer-1])[0]);
					frame->stackPointer--;
				}
				frame->pc++;
				break;

			case JOP_DREM:
				if(frame->stackPointer < 4) {
        JA_DEBUGTRACE("Interpreter.exception.148\n");
					RaiseException(env, "java/lang/StackOverflowError", NULL);
                                }
				else {
					((double *)&frame->stack[frame->stackPointer-4])[0] = Jop_Drem(env, ((double *)&frame->stack[frame->stackPointer-4])[0], ((double *)&frame->stack[frame->stackPointer-2])[0]);
					frame->stackPointer-=2;
				}
				frame->pc++;
				break;

			case JOP_INEG:
				if(frame->stackPointer < 1) {
        JA_DEBUGTRACE("Interpreter.exception.149\n");
					RaiseException(env, "java/lang/StackOverflowError", NULL);
                                }
				else
					frame->stack[frame->stackPointer-1] = -frame->stack[frame->stackPointer-1];
				frame->pc++;
				break;

			case JOP_LNEG:
				if(frame->stackPointer < 2) {
        JA_DEBUGTRACE("Interpreter.exception.150\n");
					RaiseException(env, "java/lang/StackOverflowError", NULL);
                                }
				else
					((signed long long *)&frame->stack[frame->stackPointer-2])[0] = -((signed long long *)&frame->stack[frame->stackPointer-2])[0];
				frame->pc++;
				break;

			case JOP_FNEG:
				if(frame->stackPointer < 1) {
        JA_DEBUGTRACE("Interpreter.exception.151\n");
					RaiseException(env, "java/lang/StackOverflowError", NULL);
                                }
				else
					((float *)&frame->stack[frame->stackPointer-1])[0] = -((float *)&frame->stack[frame->stackPointer-1])[0];
				frame->pc++;
				break;

			case JOP_DNEG:
				if(frame->stackPointer < 2) {
        JA_DEBUGTRACE("Interpreter.exception.152\n");
					RaiseException(env, "java/lang/StackOverflowError", NULL);
                                }
				else
					((double *)&frame->stack[frame->stackPointer-2])[0] = -((double *)&frame->stack[frame->stackPointer-2])[0];
				frame->pc++;
				break;

			case JOP_ISHL:
				if(frame->stackPointer < 2) {
        JA_DEBUGTRACE("Interpreter.exception.153\n");
					RaiseException(env, "java/lang/StackOverflowError", NULL);
                                }
				else {
					addr = frame->stack[--frame->stackPointer] & 0x1F;
					frame->stack[frame->stackPointer-1] <<= addr;
				}
				frame->pc++;
				break;

			case JOP_LSHL:
				if(frame->stackPointer < 3) {
        JA_DEBUGTRACE("Interpreter.exception.154\n");
					RaiseException(env, "java/lang/StackOverflowError", NULL);
                                }
				else {
					addr = frame->stack[--frame->stackPointer] & 0x3F;
					((signed long long *)&frame->stack[frame->stackPointer-2])[0] <<= addr;
				}
				frame->pc++;
				break;

			case JOP_ISHR:
				if(frame->stackPointer < 2) {
        JA_DEBUGTRACE("Interpreter.exception.155\n");
					RaiseException(env, "java/lang/StackOverflowError", NULL);
                                }
				else {
					addr = frame->stack[--frame->stackPointer] & 0x1F;
					addr2 = frame->stack[frame->stackPointer-1] & 0x80000000;

					for(wide=0; wide<addr; wide++) {
						frame->stack[frame->stackPointer-1] >>= 1;
						frame->stack[frame->stackPointer-1] |= addr2;
					}
					wide=0;
				}
				frame->pc++;
				break;

			case JOP_LSHR:
				if(frame->stackPointer < 3) {
        JA_DEBUGTRACE("Interpreter.exception.156\n");
					RaiseException(env, "java/lang/StackOverflowError", NULL);
                                }
				else {
					addr = frame->stack[--frame->stackPointer] & 0x3F;
					addr2 = 0;
					if(frame->stack[frame->stackPointer-2] & 0x80000000) addr2=1;

					for(wide=0; wide<addr; wide++) {
						((signed long long *)&frame->stack[frame->stackPointer-2])[0] >>= 1;
						if(addr2) frame->stack[frame->stackPointer-2] |= 0x80000000;
					}
					wide=0;
				}
				frame->pc++;
				break;

			case JOP_IUSHR:
				if(frame->stackPointer < 2) {
        JA_DEBUGTRACE("Interpreter.exception.157\n");
					RaiseException(env, "java/lang/StackOverflowError", NULL);
                                }
				else {
					addr = frame->stack[--frame->stackPointer] & 0x1F;
					frame->stack[frame->stackPointer-1] >>= addr;
				}
				frame->pc++;
				break;

			case JOP_LUSHR:
				if(frame->stackPointer < 3) {
        JA_DEBUGTRACE("Interpreter.exception.158\n");
					RaiseException(env, "java/lang/StackOverflowError", NULL);
                                }
				else {
					addr = frame->stack[--frame->stackPointer] & 0x3F;
					((unsigned long long *)&frame->stack[frame->stackPointer-2])[0] >>= addr;
				}
				frame->pc++;
				break;

			case JOP_IAND:
				if(frame->stackPointer < 2) {
        JA_DEBUGTRACE("Interpreter.exception.159\n");
					RaiseException(env, "java/lang/StackOverflowError", NULL);
                                }
				else {
					frame->stack[frame->stackPointer-2] &= frame->stack[frame->stackPointer-1];
					frame->stackPointer--;
				}
				frame->pc++;
				break;

			case JOP_LAND:
				if(frame->stackPointer < 4) {
        JA_DEBUGTRACE("Interpreter.exception.160\n");
					RaiseException(env, "java/lang/StackOverflowError", NULL);
                                }
				else {
					frame->stack[frame->stackPointer-4] &= frame->stack[frame->stackPointer-2];
					frame->stack[frame->stackPointer-3] &= frame->stack[frame->stackPointer-1];
					frame->stackPointer-=2;
				}
				frame->pc++;
				break;

			case JOP_IOR:
				if(frame->stackPointer < 2) {
        JA_DEBUGTRACE("Interpreter.exception.161\n");
					RaiseException(env, "java/lang/StackOverflowError", NULL);
                                }
				else {
					frame->stack[frame->stackPointer-2] |= frame->stack[frame->stackPointer-1];
					frame->stackPointer--;
				}
				frame->pc++;
				break;

			case JOP_LOR:
				if(frame->stackPointer < 4) {
        JA_DEBUGTRACE("Interpreter.exception.162\n");
					RaiseException(env, "java/lang/StackOverflowError", NULL);
                                }
				else {
					frame->stack[frame->stackPointer-4] |= frame->stack[frame->stackPointer-2];
					frame->stack[frame->stackPointer-3] |= frame->stack[frame->stackPointer-1];
					frame->stackPointer-=2;
				}
				frame->pc++;
				break;

			case JOP_IXOR:
				if(frame->stackPointer < 2) {
        JA_DEBUGTRACE("Interpreter.exception.163\n");
					RaiseException(env, "java/lang/StackOverflowError", NULL);
                                }
				else {
					frame->stack[frame->stackPointer-2] ^= frame->stack[frame->stackPointer-1];
					frame->stackPointer--;
				}
				frame->pc++;
				break;

			case JOP_LXOR:
				if(frame->stackPointer < 4) {
        JA_DEBUGTRACE("Interpreter.exception.164\n");
					RaiseException(env, "java/lang/StackOverflowError", NULL);
                                }
				else {
					frame->stack[frame->stackPointer-4] ^= frame->stack[frame->stackPointer-2];
					frame->stack[frame->stackPointer-3] ^= frame->stack[frame->stackPointer-1];
					frame->stackPointer-=2;
				}
				frame->pc++;
				break;

			case JOP_IINC:
				if(wide) {
					addr = (((unsigned long)method->code[frame->pc+1])<<8) | ((unsigned long)method->code[frame->pc+2]);
					addr2= (signed long)((signed short)((((unsigned short)method->code[frame->pc+3])<<8) | ((unsigned short)method->code[frame->pc+4])));
				}
				else {
					addr = ((unsigned long)method->code[frame->pc+1]);
					addr2= ((signed long)((signed char)method->code[frame->pc+2]));
				}

				frame->locals[addr] += addr2;
				frame->pc+=3 + (wide)*2;
				break;

			case JOP_I2L:
				if((frame->stackPointer < 1) || (frame->stackPointer >= frame->stackSize)) {
        JA_DEBUGTRACE("Interpreter.exception.165\n");
					RaiseException(env, "java/lang/StackOverflowError", NULL);
                                }
				else {
					frame->stack[frame->stackPointer] = frame->stack[frame->stackPointer-1];
					if(frame->stack[frame->stackPointer] & 0x80000000)
						frame->stack[frame->stackPointer-1] = 0xFFFFFFFF;
					else
						frame->stack[frame->stackPointer-1] = 0;
					frame->stackPointer++;
				}
				frame->pc++;
				break;

			case JOP_I2F:
				if(frame->stackPointer < 1) {
        JA_DEBUGTRACE("Interpreter.exception.166\n");
					RaiseException(env, "java/lang/StackOverflowError", NULL);
                                }
				else {
					((float *)&frame->stack[frame->stackPointer-1])[0] = JaI2F((signed long)frame->stack[frame->stackPointer-1]);
				}
				frame->pc++;
				break;

			case JOP_I2D:
				if((frame->stackPointer < 1) || (frame->stackPointer >= frame->stackSize)) {
        JA_DEBUGTRACE("Interpreter.exception.167\n");
					RaiseException(env, "java/lang/StackOverflowError", NULL);
                                }
				else {
					((double *)&frame->stack[frame->stackPointer-1])[0] = JaI2D((signed long)frame->stack[frame->stackPointer-1]);
					frame->stackPointer++;
				}
				frame->pc++;
				break;

			case JOP_L2I:
				if(frame->stackPointer < 2) {
        JA_DEBUGTRACE("Interpreter.exception.168\n");
					RaiseException(env, "java/lang/StackOverflowError", NULL);
                                }
				else {
					frame->stack[frame->stackPointer-2] = frame->stack[frame->stackPointer-1];
					frame->stackPointer--;
				}
				frame->pc++;
				break;

			case JOP_L2F:
				if(frame->stackPointer < 2) {
        JA_DEBUGTRACE("Interpreter.exception.169\n");
					RaiseException(env, "java/lang/StackOverflowError", NULL);
                                }
				else {
					((float *)&frame->stack[frame->stackPointer-2])[0] = JaL2F(((signed long long *)&frame->stack[frame->stackPointer-2])[0]);
					frame->stackPointer--;
				}
				frame->pc++;
				break;

			case JOP_L2D:
				if(frame->stackPointer < 2) {
        JA_DEBUGTRACE("Interpreter.exception.170\n");
					RaiseException(env, "java/lang/StackOverflowError", NULL);
                                }
				else {
					((double *)&frame->stack[frame->stackPointer-2])[0] = JaL2D(((signed long long *)&frame->stack[frame->stackPointer-2])[0]);
				}
				frame->pc++;
				break;

			case JOP_F2I:
				if(frame->stackPointer < 1) {
        JA_DEBUGTRACE("Interpreter.exception.171\n");
					RaiseException(env, "java/lang/StackOverflowError", NULL);
                                }
				else {
					frame->stack[frame->stackPointer-1] = JaF2I(((float *)&frame->stack[frame->stackPointer-1])[0]);
				}
				frame->pc++;
				break;

			case JOP_F2L:
				if((frame->stackPointer < 1) || (frame->stackPointer >= frame->stackSize)) {
        JA_DEBUGTRACE("Interpreter.exception.172\n");
					RaiseException(env, "java/lang/StackOverflowError", NULL);
                                }
				else {
					((signed long long *)&frame->stack[frame->stackPointer-1])[0] = JaF2L(((float *)&frame->stack[frame->stackPointer-1])[0]);
					frame->stackPointer++;
				}
				frame->pc++;
				break;

			case JOP_F2D:
				if((frame->stackPointer < 1) || (frame->stackPointer >= frame->stackSize)) {
        JA_DEBUGTRACE("Interpreter.exception.173\n");
					RaiseException(env, "java/lang/StackOverflowError", NULL);
                                }
				else {
					((double *)&frame->stack[frame->stackPointer-1])[0] = JaF2D(((float *)&frame->stack[frame->stackPointer-1])[0]);
					frame->stackPointer++;
				}
				frame->pc++;
				break;

			case JOP_D2I:
				if(frame->stackPointer < 2) {
        JA_DEBUGTRACE("Interpreter.exception.174\n");
					RaiseException(env, "java/lang/StackOverflowError", NULL);
                                }
				else {
					frame->stack[frame->stackPointer-2] = JaD2I(((double *)&frame->stack[frame->stackPointer-2])[0]);
					frame->stackPointer--;
				}
				frame->pc++;
				break;

			case JOP_D2L:
				if(frame->stackPointer < 2) {
        JA_DEBUGTRACE("Interpreter.exception.175\n");
					RaiseException(env, "java/lang/StackOverflowError", NULL);
                                }
				else {
					((signed long long *)&frame->stack[frame->stackPointer-2])[0] = JaD2L(((double *)&frame->stack[frame->stackPointer-2])[0]);
				}
				frame->pc++;
				break;

			case JOP_D2F:
				if(frame->stackPointer < 2) {
        JA_DEBUGTRACE("Interpreter.exception.176\n");
					RaiseException(env, "java/lang/StackOverflowError", NULL);
                                }
				else {
					((float *)&frame->stack[frame->stackPointer-2])[0] = JaD2F(((double *)&frame->stack[frame->stackPointer-2])[0]);
					frame->stackPointer--;
				}
				frame->pc++;
				break;

			case JOP_I2B:
				if(frame->stackPointer < 1) {
        JA_DEBUGTRACE("Interpreter.exception.177\n");
					RaiseException(env, "java/lang/StackOverflowError", NULL);
                                }
				else
					frame->stack[frame->stackPointer-1] = (signed long)((signed char)frame->stack[frame->stackPointer-1]);
				frame->pc++;
				break;

			case JOP_I2C:
				if(frame->stackPointer < 1) {
        JA_DEBUGTRACE("Interpreter.exception.178\n");
					RaiseException(env, "java/lang/StackOverflowError", NULL);
                                }
				else
					frame->stack[frame->stackPointer-1] = frame->stack[frame->stackPointer-1] & 0x0000FFFF;
				frame->pc++;
				break;

			case JOP_I2S:
				if(frame->stackPointer < 1) {
        JA_DEBUGTRACE("Interpreter.exception.179\n");
					RaiseException(env, "java/lang/StackOverflowError", NULL);
                                }
				else
					frame->stack[frame->stackPointer-1] = (signed long)((signed short)frame->stack[frame->stackPointer-1]);
				frame->pc++;
				break;

			case JOP_LCMP:
				if(frame->stackPointer < 4) {
        JA_DEBUGTRACE("Interpreter.exception.180\n");
					RaiseException(env, "java/lang/StackOverflowError", NULL);
                                }
				else {
					if(((signed long long *)&frame->stack[frame->stackPointer-4])[0] > ((signed long long *)&frame->stack[frame->stackPointer-2])[0])
						frame->stack[frame->stackPointer-4] = 1;
					else if(((signed long long *)&frame->stack[frame->stackPointer-4])[0] < ((signed long long *)&frame->stack[frame->stackPointer-2])[0])
						frame->stack[frame->stackPointer-4] = 0xFFFFFFFF;
					else
						frame->stack[frame->stackPointer-4] = 0;
					frame->stackPointer -= 3;
				}
				frame->pc++;
				break;

			case JOP_FCMPL:
			case JOP_FCMPG:
				if(frame->stackPointer < 2) {
        JA_DEBUGTRACE("Interpreter.exception.181\n");
					RaiseException(env, "java/lang/StackOverflowError", NULL);
                                }
				else {
					frame->stack[frame->stackPointer-2] = JaFCmp(((float *)&frame->stack[frame->stackPointer-2])[0], ((float *)&frame->stack[frame->stackPointer-1])[0], (method->code[frame->pc] == JOP_FCMPL) ? -1 : 1);
					frame->stackPointer--;
				}
				frame->pc++;
				break;

			case JOP_DCMPL:
			case JOP_DCMPG:
				if(frame->stackPointer < 4) {
        JA_DEBUGTRACE("Interpreter.exception.182\n");
					RaiseException(env, "java/lang/StackOverflowError", NULL);
                                }
				else {
					frame->stack[frame->stackPointer-4] = JaDCmp(((double *)&frame->stack[frame->stackPointer-4])[0], ((double *)&frame->stack[frame->stackPointer-2])[0], (method->code[frame->pc] == JOP_DCMPL) ? -1 : 1);
					frame->stackPointer-=3;
				}
				frame->pc++;
				break;

			case JOP_IF_ICMPEQ:
			case JOP_IF_ICMPNE:
			case JOP_IF_ICMPLT:
			case JOP_IF_ICMPLE:
			case JOP_IF_ICMPGT:
			case JOP_IF_ICMPGE:
			case JOP_IF_ACMPEQ:
			case JOP_IF_ACMPNE:
				if(frame->stackPointer < 2) {
        JA_DEBUGTRACE("Interpreter.exception.183\n");
					RaiseException(env, "java/lang/StackOverflowError", NULL);
					frame->pc+=3;
					break;
				}

				// compare instead of subtracting: a - b overflows for large values
				addr = (signed long)frame->stack[frame->stackPointer-2];
				addr2 = (signed long)frame->stack[frame->stackPointer-1];
				frame->stack[frame->stackPointer-2] = (addr < addr2) ? -1 : ((addr > addr2) ? 1 : 0);
				frame->stackPointer--;

			case JOP_IFEQ:
			case JOP_IFNE:
			case JOP_IFLT:
			case JOP_IFLE:
			case JOP_IFGT:
			case JOP_IFGE:
				if(frame->stackPointer < 1) {
        JA_DEBUGTRACE("Interpreter.exception.184\n");
					RaiseException(env, "java/lang/StackOverflowError", NULL);
                                }
				else {
					addr = (signed long)((signed short)((((unsigned short)method->code[frame->pc+1])<<8) | ((unsigned short)method->code[frame->pc+2])));
					addr2 = frame->stack[--frame->stackPointer];
					wide = 0;

					switch(method->code[frame->pc]) {
						case JOP_IFEQ:
						case JOP_IF_ICMPEQ:
						case JOP_IF_ACMPEQ:
							if(addr2 == 0) wide=1;
							break;
						case JOP_IFNE:
						case JOP_IF_ICMPNE:
						case JOP_IF_ACMPNE:
							if(addr2 != 0) wide=1;
							break;
						case JOP_IFLT:
						case JOP_IF_ICMPLT:
							if((signed long)addr2 < 0) wide=1;
							break;
						case JOP_IFLE:
						case JOP_IF_ICMPLE:
							if((signed long)addr2 <= 0) wide=1;
							break;
						case JOP_IFGT:
						case JOP_IF_ICMPGT:
							if((signed long)addr2 > 0) wide=1;
							break;
						case JOP_IFGE:
						case JOP_IF_ICMPGE:
							if((signed long)addr2 >= 0) wide=1;
							break;
					}
					if(wide) {
						frame->pc += addr;
#ifdef JAMIGA_JIT
						if(addr < 0) method->jitCount++;
#endif
					}
					else
						frame->pc += 3;
					wide = 0;
				}
				break;

			case JOP_GOTO:
				addr = (signed long)((signed short)((((unsigned short)method->code[frame->pc+1])<<8) | ((unsigned short)method->code[frame->pc+2])));
				frame->pc += addr;
#ifdef JAMIGA_JIT
				if(addr < 0) method->jitCount++;
#endif
				break;

			case JOP_JSR:
				if(frame->stackPointer >= frame->stackSize) {
        JA_DEBUGTRACE("Interpreter.exception.185\n");
					RaiseException(env, "java/lang/StackOverflowError", NULL);
					frame->pc+=3;
				}
				else {
					addr = (signed long)((signed short)((((unsigned short)method->code[frame->pc+1])<<8) | ((unsigned short)method->code[frame->pc+2])));
					frame->stack[frame->stackPointer++] = frame->pc+3;
					frame->pc += addr;
				}
				break;

			case JOP_RET:
				if(wide)
					addr = (((unsigned long)method->code[frame->pc+1])<<8) | ((unsigned long)method->code[frame->pc+2]);
				else
					addr = ((unsigned long)method->code[frame->pc+1]);

				frame->pc = frame->locals[addr];
				break;

			case JOP_TABLESWITCH:
				if(frame->stackPointer < 1) {
        JA_DEBUGTRACE("Interpreter.exception.186\n");
					RaiseException(env, "java/lang/StackOverflowError", NULL);
					frame->pc++;
					break;
				}

				frame->stackPointer--;
				// "default" address:
				wide = ((unsigned long *)&method->code[(frame->pc+4)&0xFFFFFFFC])[0];
				// "low" and "high":
				addr = ((unsigned long *)&method->code[(frame->pc+4)&0xFFFFFFFC])[1];
				addr2= ((unsigned long *)&method->code[(frame->pc+4)&0xFFFFFFFC])[2];

				// Check, if we need to jump to "default" address:
				if(((signed long)frame->stack[frame->stackPointer] < (signed long)addr) || ((signed long)frame->stack[frame->stackPointer] > (signed long)addr2)) {
					frame->pc += wide;
					wide = 0;
					break;
				}

				// Otherwise, jump to an entry in the code:
				wide = ((unsigned long *)&method->code[(frame->pc+4)&0xFFFFFFFC])[3 + frame->stack[frame->stackPointer] - addr];
				frame->pc += wide;
				wide = 0;
				break;

			case JOP_LOOKUPSWITCH:
				if(frame->stackPointer < 1) {
        JA_DEBUGTRACE("Interpreter.exception.187\n");
					RaiseException(env, "java/lang/StackOverflowError", NULL);
					frame->pc++;
					break;
				}

				frame->stackPointer--;
				// "default" address:
				wide = ((unsigned long *)&method->code[(frame->pc+4)&0xFFFFFFFC])[0];
				// Number of entries:
				addr = ((unsigned long *)&method->code[(frame->pc+4)&0xFFFFFFFC])[1];

				for(addr2=0; addr2<addr; addr2++) {
					if(frame->stack[frame->stackPointer] == ((unsigned long *)&method->code[(frame->pc+4)&0xFFFFFFFC])[2 + 2*addr2]) {
						frame->pc += ((signed long *)&method->code[(frame->pc+4)&0xFFFFFFFC])[3+2*addr2];
						wide = 0;
						break;
					}
				}

				// If no match, go to default
				if(wide) {
					frame->pc += wide;
					wide = 0;
				}
				break;

			case JOP_IRETURN:
			case JOP_FRETURN:
			case JOP_ARETURN:
				if(frame->prev) {
					// Load previous frame & method
                                        if(frame->flags & METHODFRAME_FLAG_RETURN) return;
					addr = frame->stack[--frame->stackPointer];
					frame = RemoveAndPrev(env, frame);
					method = frame->runningMethod;
					thrd->currentFrame = frame;
					// COME BACK !!!! remove old Frame !!!
					frame->stack[frame->stackPointer++] = addr;
					if(method->flags & METHOD_FLAG_NATIVE) return;
				}
				else {
					return;
				}
				break;

			case JOP_LRETURN:
			case JOP_DRETURN:
				if(frame->prev) {
					// Load previous frame & method
                                        if(frame->flags & METHODFRAME_FLAG_RETURN) return;
					addr2 = frame->stack[--frame->stackPointer];
					addr = frame->stack[--frame->stackPointer];
					frame = RemoveAndPrev(env, frame);
					method = frame->runningMethod;
					thrd->currentFrame = frame;
					// COME BACK !!!! remove old Frame !!!
					frame->stack[frame->stackPointer++] = addr;
					frame->stack[frame->stackPointer++] = addr2;
					if(method->flags & METHOD_FLAG_NATIVE) return;
				}
				else {
					return;
				}
				break;

			case JOP_RETURN:
				if(frame->prev) {
					// Load previous frame & method
                                        if(frame->flags & METHODFRAME_FLAG_RETURN) return;
					frame = RemoveAndPrev(env, frame);
					method = frame->runningMethod;
					thrd->currentFrame = frame;
					if(method->flags & METHOD_FLAG_NATIVE) return;
				}
				else {
					return;
				}
				break;

			case JOP_GETSTATIC:
				addr = (((unsigned int)method->code[frame->pc + 1]) << 8) | ((unsigned int)method->code[frame->pc + 2]);
				Jop_GetStatic(env, method, frame, addr);
				frame->pc+=3;
				break;

			case JOP_PUTSTATIC:
				addr = (((unsigned int)method->code[frame->pc + 1]) << 8) | ((unsigned int)method->code[frame->pc + 2]);
				Jop_PutStatic(env, method, frame, addr);
				frame->pc+=3;
				break;

			case JOP_GETFIELD:
				addr = (((unsigned int)method->code[frame->pc + 1]) << 8) | ((unsigned int)method->code[frame->pc + 2]);
				Jop_GetField(env, method, frame, addr);
				frame->pc+=3;
				break;

			case JOP_PUTFIELD:
				addr = (((unsigned int)method->code[frame->pc + 1]) << 8) | ((unsigned int)method->code[frame->pc + 2]);
				Jop_PutField(env, method, frame, addr);
				frame->pc+=3;
				break;

			case JOP_INVOKEVIRTUAL:
				addr = (((unsigned int)method->code[frame->pc + 1]) << 8) | ((unsigned int)method->code[frame->pc + 2]);
				frame->pc+=3;
				nextFrame = Jop_InvokeVirtual(env, method, frame, addr);
				if(!nextFrame) {
//        JA_DEBUGTRACE("Interpreter.exception.188\n");
//					  RaiseException(env, "java/lang/VirtualMachineError", NULL);
					break;
				}
                                frame = nextFrame;

				method = frame->runningMethod;
                                thrd->currentFrame = frame;
				if(method->flags & METHOD_FLAG_NATIVE) {
					RunMethod(env, method, frame);
					switch(method->returnType) {
						case 0:
							frame = RemoveAndPrev(env, frame);
							method = frame->runningMethod;
							break;
						case 1:
							addr = frame->stack[--frame->stackPointer];
							frame = RemoveAndPrev(env, frame);
							method = frame->runningMethod;
							frame->stack[frame->stackPointer++] = addr;
							break;
						case 2:
							addr2 = frame->stack[--frame->stackPointer];
							addr = frame->stack[--frame->stackPointer];
							frame = RemoveAndPrev(env, frame);
							method = frame->runningMethod;
							frame->stack[frame->stackPointer++] = addr;
							frame->stack[frame->stackPointer++] = addr2;
							break;
					}
				}
				break;

			case JOP_INVOKESPECIAL:
				addr = (((unsigned int)method->code[frame->pc + 1]) << 8) | ((unsigned int)method->code[frame->pc + 2]);
				frame->pc += 3;
				nextFrame = Jop_InvokeSpecial(env, method, frame, addr);
				if(!nextFrame) {
//        JA_DEBUGTRACE("Interpreter.exception.189\n");
//					  RaiseException(env, "java/lang/VirtualMachineError", NULL);
					break;
				}
                                frame = nextFrame;
				method = frame->runningMethod;
                                thrd->currentFrame = frame;
				if(!method) {
        JA_DEBUGTRACE("Interpreter.exception.190\n");
					RaiseException(env, "java/lang/NoSuchMethodException", NULL);
					break;
				}
				if(method->flags & METHOD_FLAG_NATIVE) {
					RunMethod(env, method, frame);
					switch(method->returnType) {
						case 0:
							frame = RemoveAndPrev(env, frame);
							method = frame->runningMethod;
							break;
						case 1:
							addr = frame->stack[--frame->stackPointer];
							frame = RemoveAndPrev(env, frame);
							method = frame->runningMethod;
							frame->stack[frame->stackPointer++] = addr;
							break;
						case 2:
							addr2 = frame->stack[--frame->stackPointer];
							addr = frame->stack[--frame->stackPointer];
							frame = RemoveAndPrev(env, frame);
							method = frame->runningMethod;
							frame->stack[frame->stackPointer++] = addr;
							frame->stack[frame->stackPointer++] = addr2;
							break;
					}
				}
				break;

			case JOP_INVOKESTATIC:
				addr = (((unsigned int)method->code[frame->pc + 1]) << 8) | ((unsigned int)method->code[frame->pc + 2]);
				frame->pc += 3;
				nextFrame = Jop_InvokeStatic(env, method, frame, addr);
				if(!nextFrame) {
//        JA_DEBUGTRACE("Interpreter.exception.191\n");
//					   RaiseException(env, "java/lang/VirtualMachineError", NULL);
					 break;
				}
                                frame = nextFrame;
				method = frame->runningMethod;
                                thrd->currentFrame = frame;
				if(method->flags & METHOD_FLAG_NATIVE) {
					RunMethod(env, method, frame);
					switch(method->returnType) {
						case 0:
							frame = RemoveAndPrev(env, frame);
							method = frame->runningMethod;
							break;
						case 1:
							addr = frame->stack[--frame->stackPointer];
							frame = RemoveAndPrev(env, frame);
							method = frame->runningMethod;
							frame->stack[frame->stackPointer++] = addr;
							break;
						case 2:
							addr2 = frame->stack[--frame->stackPointer];
							addr = frame->stack[--frame->stackPointer];
							frame = RemoveAndPrev(env, frame);
							method = frame->runningMethod;
							frame->stack[frame->stackPointer++] = addr;
							frame->stack[frame->stackPointer++] = addr2;
							break;
					}
				}
				break;

			case JOP_INVOKEINTERFACE:
				addr = (((unsigned int)method->code[frame->pc + 1]) << 8) | ((unsigned int)method->code[frame->pc + 2]);
				frame->pc += 5;
				nextFrame = Jop_InvokeInterface(env, method, frame, addr);
				if(!nextFrame) {
//        JA_DEBUGTRACE("Interpreter.exception.192\n");
//					  RaiseException(env, "java/lang/AbstractMethodError", NULL);
					break;
				}
                                frame = nextFrame;
				method = frame->runningMethod;
                                thrd->currentFrame = frame;
				if(method->flags & METHOD_FLAG_NATIVE) {
					RunMethod(env, method, frame);
					switch(method->returnType) {
						case 0:
							frame = RemoveAndPrev(env, frame);
							method = frame->runningMethod;
							break;
						case 1:
							addr = frame->stack[--frame->stackPointer];
							frame = RemoveAndPrev(env, frame);
							method = frame->runningMethod;
							frame->stack[frame->stackPointer++] = addr;
							break;
						case 2:
							addr2 = frame->stack[--frame->stackPointer];
							addr = frame->stack[--frame->stackPointer];
							frame = RemoveAndPrev(env, frame);
							method = frame->runningMethod;
							frame->stack[frame->stackPointer++] = addr;
							frame->stack[frame->stackPointer++] = addr2;
							break;
					}
				}
				break;

			case JOP_NEW:
				addr = (((unsigned int)method->code[frame->pc + 1]) << 8) | ((unsigned int)method->code[frame->pc + 2]);
				if(frame->stackPointer >= frame->stackSize) {
        JA_DEBUGTRACE("Interpreter.exception.193\n");
					RaiseException(env, "java/lang/StackOverflowError", NULL);
                                }
				else {
					frame->stack[frame->stackPointer++] = (unsigned long)Jop_New(env, method, addr);
				}
				frame->pc += 3;
				break;

			case JOP_NEWARRAY:
				if(frame->stackPointer < 1) {
        JA_DEBUGTRACE("Interpreter.exception.194\n");
					RaiseException(env, "java/lang/StackOverflowError", NULL);
                                }
				else {
					addr2 = (unsigned long)method->code[frame->pc+1];
					addr = frame->stack[--frame->stackPointer];
					if((signed long)addr < 0) {
        JA_DEBUGTRACE("Interpreter.exception.195\n");
						RaiseNumber(env, "java/lang/NegativeArraySizeException", (long)addr);
                                        }
					else {
						switch(addr2) {
							case 4:	// T_BOOLEAN
								wide = (int)(*env)->NewBooleanArray(env, addr);
								break;
							case 5:	// T_CHAR
								wide = (int)(*env)->NewCharArray(env, addr);
								break;
							case 6:	// T_FLOAT
								wide = (int)(*env)->NewFloatArray(env, addr);
								break;
							case 7:	// T_DOUBLE
								wide = (int)(*env)->NewDoubleArray(env, addr);
								break;
							case 8:	// T_BYTE
								wide = (int)(*env)->NewByteArray(env, addr);
								break;
							case 9:	// T_SHORT
								wide = (int)(*env)->NewShortArray(env, addr);
								break;
							case 10:	// T_INT
								wide = (int)(*env)->NewIntArray(env, addr);
								break;
							case 11:	// T_LONG
								wide = (int)(*env)->NewLongArray(env, addr);
								break;
							default:
								wide = 0;
								break;
						}
						frame->stack[frame->stackPointer++] = wide;
						if(!wide) RaiseException(env, "java/lang/OutOfMemoryError", NULL);
						wide = 0;
					}
				}
				frame->pc+=2;
				break;

			case JOP_ANEWARRAY:
				if(frame->stackPointer < 1) {
        JA_DEBUGTRACE("Interpreter.exception.196\n");
					RaiseException(env, "java/lang/StackOverflowError", NULL);
                                }
				else {
					addr = (((unsigned long)method->code[frame->pc+1])<<8) | ((unsigned long)method->code[frame->pc+2]);
					addr2 = frame->stack[--frame->stackPointer];

					addr = (unsigned long)Jop_AnewArray(env, method, addr, addr2);
					frame->stack[frame->stackPointer++] = addr;
				}
				frame->pc += 3;
				break;

			case JOP_ARRAYLENGTH:
				if(frame->stackPointer < 1) {
        JA_DEBUGTRACE("Interpreter.exception.197\n");
					RaiseException(env, "java/lang/StackOverflowError", NULL);
                                }
				else {
					addr = frame->stack[--frame->stackPointer];
					if(!addr) RaiseException(env, "java/lang/NullPointerException", NULL);
					else frame->stack[frame->stackPointer++] = (*env)->GetArrayLength(env, (jarray)addr);
				}
				frame->pc++;
				break;

			case JOP_ATHROW:
				if(frame->stackPointer < 1) {
        JA_DEBUGTRACE("Interpreter.exception.198\n");
					RaiseException(env, "java/lang/StackOverflowError", NULL);
                                }
				else {
					addr = frame->stack[--frame->stackPointer];
					// (throw null)
					if(addr) thrd->exception = (HEAPHANDLE)addr;
					else RaiseException(env, "java/lang/NullPointerException", NULL);
				}
				frame->pc++;
				break;

			case JOP_CHECKCAST:
				if(frame->stackPointer < 1) {
        JA_DEBUGTRACE("Interpreter.exception.199\n");
					RaiseException(env, "java/lang/StackOverflowError", NULL);
                                }
				else {
					addr = (((unsigned long)method->code[frame->pc+1])<<8) | ((unsigned long)method->code[frame->pc+2]);
					addr2 = frame->stack[frame->stackPointer-1];

					if(addr2) {
						if(!Jop_CheckCast(env, method, addr, (jobject)addr2)) {
        JA_DEBUGTRACE("Interpreter.exception.200\n");
							RaiseCastError(env, method, addr, (jobject)addr2);
                                                }
					}
				}
				frame->pc += 3;
				break;

			case JOP_INSTANCEOF:
				if(frame->stackPointer < 1) {
        JA_DEBUGTRACE("Interpreter.exception.201\n");
					RaiseException(env, "java/lang/StackOverflowError", NULL);
                                }
				else {
					addr = (((unsigned long)method->code[frame->pc+1])<<8) | ((unsigned long)method->code[frame->pc+2]);
					addr2 = frame->stack[frame->stackPointer-1];

					if(addr2)
						frame->stack[frame->stackPointer-1] = Jop_CheckCast(env, method, addr, (jobject)addr2);
					else
						frame->stack[frame->stackPointer-1] = 0;
				}
				frame->pc += 3;
				break;

			case JOP_MONITORENTER:
				if(frame->stackPointer < 1) {
        JA_DEBUGTRACE("Interpreter.exception.202\n");
					RaiseException(env, "java/lang/StackOverflowError", NULL);
                                }
				else {
					addr = frame->stack[--frame->stackPointer];
					if(!IsValidHeap(*vm, (HEAPHANDLE)addr)) {
        JA_DEBUGTRACE("Interpreter.exception.203\n");
						RaiseException(env, "java/lang/NullPointerException", NULL);
                                        }
					else
						(*env)->MonitorEnter(env, (jobject)addr);
				}
				frame->pc++;
				break;
			case JOP_MONITOREXIT:
				if(frame->stackPointer < 1) {
        JA_DEBUGTRACE("Interpreter.exception.204\n");
					RaiseException(env, "java/lang/StackOverflowError", NULL);
                                }
				else {
					addr = frame->stack[--frame->stackPointer];
					if(!IsValidHeap(*vm, (HEAPHANDLE)addr)) {
        JA_DEBUGTRACE("Interpreter.exception.205\n");
						RaiseException(env, "java/lang/NullPointerException", NULL);
                                        }
					else
						if((*env)->MonitorExit(env, (jobject)addr) != JNI_OK) {
        JA_DEBUGTRACE("Interpreter.exception.206\n");
							RaiseException(env, "java/lang/IllegalMonitorStateException", NULL);
                                                }
				}
				frame->pc++;
				break;

			case JOP_WIDE:
				wide = 2;
				frame->pc+=1;
				break;

			case JOP_MULTIANEWARRAY:
				addr = (((unsigned long)method->code[frame->pc+1])<<8) | ((unsigned long)method->code[frame->pc+2]);
				addr2= ((unsigned long)method->code[frame->pc+3]);

				if(frame->stackPointer < addr2) {
        JA_DEBUGTRACE("Interpreter.exception.207\n");
					RaiseException(env, "java/lang/StackOverflowError", NULL);
                                }
				else {
					Jop_MultiANewArray(env, method, frame, addr, addr2);
				}
				frame->pc+=4;
				break;

			case JOP_IFNULL:
			case JOP_IFNONNULL:
				if(frame->stackPointer < 1) {
        JA_DEBUGTRACE("Interpreter.exception.208\n");
					RaiseException(env, "java/lang/StackOverflowError", NULL);
					frame->pc+=3;
				}
				else {
					addr = (signed long)((signed short)((((unsigned short)method->code[frame->pc+1])<<8) | ((unsigned short)method->code[frame->pc+2])));
					addr2 = frame->stack[--frame->stackPointer];
					wide = 0;

					switch(method->code[frame->pc]) {
						case JOP_IFNULL:
							if(!IsValidHeap(*vm, (HEAPHANDLE)addr2)) wide=1;
							break;
						case JOP_IFNONNULL:
							if(IsValidHeap(*vm, (HEAPHANDLE)addr2)) wide=1;
							break;
					}
					if(wide)
						frame->pc += addr;
					else
						frame->pc += 3;
					wide = 0;
				}
				break;

			case JOP_GOTO_W:
				addr = (((unsigned long)method->code[frame->pc+1])<<24) | (((unsigned long)method->code[frame->pc+2])<<16) | (((unsigned long)method->code[frame->pc+3])<<8) | ((unsigned long)method->code[frame->pc+4]);
				frame->pc += addr;
				break;

			case JOP_JSR_W:
				if(frame->stackPointer >= frame->stackSize) {
        JA_DEBUGTRACE("Interpreter.exception.209\n");
					RaiseException(env, "java/lang/StackOverflowError", NULL);
					frame->pc+=3;
				}
				else {
					addr = (((unsigned long)method->code[frame->pc+1])<<24) | (((unsigned long)method->code[frame->pc+2])<<16) | (((unsigned long)method->code[frame->pc+3])<<8) | ((unsigned long)method->code[frame->pc+4]);
					frame->stack[frame->stackPointer++] = frame->pc+3;
					frame->pc += addr;
				}
				break;

#ifdef JAMIGA_JDK17
			case JOP_INVOKEDYNAMIC:
				addr = (((unsigned int)method->code[frame->pc + 1]) << 8) | ((unsigned int)method->code[frame->pc + 2]);
				frame->pc += 5;
				nextFrame = Java17InvokeDynamic(env, method, frame, addr);
				if(!nextFrame) {
//        JA_DEBUGTRACE("Interpreter.exception.191\n");
//					   RaiseException(env, "java/lang/VirtualMachineError", NULL);
					 break;
				}
                                frame = nextFrame;
				method = frame->runningMethod;
                                thrd->currentFrame = frame;
				if(method->flags & METHOD_FLAG_NATIVE) {
					RunMethod(env, method, frame);
					switch(method->returnType) {
						case 0:
							frame = RemoveAndPrev(env, frame);
							method = frame->runningMethod;
							break;
						case 1:
							addr = frame->stack[--frame->stackPointer];
							frame = RemoveAndPrev(env, frame);
							method = frame->runningMethod;
							frame->stack[frame->stackPointer++] = addr;
							break;
						case 2:
							addr2 = frame->stack[--frame->stackPointer];
							addr = frame->stack[--frame->stackPointer];
							frame = RemoveAndPrev(env, frame);
							method = frame->runningMethod;
							frame->stack[frame->stackPointer++] = addr;
							frame->stack[frame->stackPointer++] = addr2;
							break;
					}
				}
				break;
#else
			case JOP_INVOKEDYNAMIC:
				NoDynamicYet(env);
				break;
#endif

			default:	// If unknown command, raise exception
                                printf("ClassFormatError END\n");
        JA_DEBUGTRACE("Interpreter.exception.210\n");
				RaiseException(env, "java/lang/ClassFormatError", "unsupported java bytecode");
				break;
		}
	}
}





