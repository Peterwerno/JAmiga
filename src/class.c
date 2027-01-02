/*
 * File:    src/class.c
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
 * This file implements the various methods that are needed to operate
 * JAmiga classes
 */

#include <string.h>
#include <stdlib.h>
#include <stddef.h>
#include "config.h"
#include "jni.h"
#include "class.h"
#include "java_lang_VMSystem.h"
#include "interpreter.h"
#include "vmprof.h"
#include "bufread.h"
#include "gc.h"
#include "locking.h"
#include "monitor.h"
#include "lines.h"

#define INTERN_MIN 12

/**
 * This method counts the number of static fields in a field array
 *
 * @param buf (unsigned char *) the position of the first field in the file
 * @param fieldCount (int) the total number of fields
 * @return the number of static fields
 */
int CountStaticFields(unsigned char *buf, int fieldCount) {
	int pos = 0;
	int retVal = 0;
	int accessFlags;
	int help;
	int i;

	while(pos < fieldCount) {
		accessFlags = readWordFromClass(&buf);
		if(accessFlags & FIELD_FLAG_STATIC) retVal++;
		// read name & descriptor index
		readLongFromClass(&buf);

		// read number of attributes
		accessFlags = readWordFromClass(&buf);
		for(i=0; i<accessFlags; i++) {
			// overread name
			readWordFromClass(&buf);
			// read length
			help = readLongFromClass(&buf);
			buf+=help;
		}
		pos++;
	}

	return retVal;
}

/*
 * Sorts fields or methods by entity ID. libnix qsort() needed a call per
 * comparison and a multiplication per index (no MULS.L on the 68000);
 * here the IDs are sorted on their own (insertion sort: the arrays are
 * small and often almost in order) and the elements are then copied once
 * into their places.
 */
struct SortKey {
    int id;
    int index;
};

static void SortByEntityID(void *base, int count, int size, int idOffset) {
    struct SortKey keyBuf[64], *keys = keyBuf, k;
    char *elems = (char *)base, *copy;
    int i, j, sorted = 1;

    if(count < 2) return;
    if(count > 64) {
        keys = (struct SortKey *)OSAllocMemory(sizeof(struct SortKey) * count);
        if(!keys) return;
    }
    for(i = 0; i < count; i++) {
        keys[i].id = *(int *)(elems + i * size + idOffset);
        keys[i].index = i;
        if(i && keys[i].id < keys[i - 1].id) sorted = 0;
    }
    if(!sorted) {
        for(i = 1; i < count; i++) {
            k = keys[i];
            for(j = i; j > 0 && keys[j - 1].id > k.id; j--) keys[j] = keys[j - 1];
            keys[j] = k;
        }
        copy = (char *)OSAllocMemory(count * size);
        if(copy) {
            memcpy(copy, elems, count * size);
            for(i = 0; i < count; i++)
                CopySmall(elems + i * size, copy + keys[i].index * size, size);
            OSFreeMemory(copy);
        }
    }
    if(keys != keyBuf) OSFreeMemory(keys);
}

/* Does this method of an interface have code that a class can inherit? */
static int IsDefaultMethod(struct MethodInfo *m) {
	return !(m->flags & (METHOD_FLAG_ABSTRACT | METHOD_FLAG_STATIC | METHOD_FLAG_PRIVATE));
}

#ifdef JAMIGA_JDK17
/* For the GC: which words of an object of this class are references. An int
   can be equal to a handle by chance, above all the hash codes of strings:
   with millions of handles some always are, and each can keep everything that
   a program has given up */
static void FindReferences(struct ClassInfo *clazz, struct ClassInfo *superClass) {
	int i, n, words = (clazz->instanceVarEnd - (int)sizeof(struct ObjectInfo)) / 4, more = (words + 31) / 32 - 1;

	if(superClass && !superClass->refKnown) return;
	if(superClass) clazz->refWords = superClass->refWords;
	if(more > 0) {
		clazz->refMore = ClassMemAlloc(more * sizeof(long));
		if(!clazz->refMore) return;
		memset(clazz->refMore, 0, more * sizeof(long));
		n = superClass ? ((superClass->instanceVarEnd - (int)sizeof(struct ObjectInfo)) / 4 + 31) / 32 - 1 : 0;
		if(n > 0) memcpy(clazz->refMore, superClass->refMore, n * sizeof(long));
	}
	for(i = 0; i < clazz->instanceVarCount; i++) {
		if(clazz->instanceVars[i].type[0] != 'L' && clazz->instanceVars[i].type[0] != '[') continue;
		n = (clazz->instanceVars[i].position - (int)sizeof(struct ObjectInfo)) / 4;
		if(n < 32) clazz->refWords |= 1UL << n;
		else clazz->refMore[n / 32 - 1] |= 1UL << (n & 31);
	}
	clazz->refKnown = 1;
}
#endif

/**
 * This method calculates the position of the various variables in the
 * final object. This is done by "chaining" the classes by inheritance,
 * i.e. the java.lang.Object's variables come first, then those of any
 * subclass, ...
 *
 * This makes it easy to determine, where in an object the variable is
 * stored, assuming alignment at 32bit!
 *
 * @param clazz (struct ClassInfo *)
 */
static void NumberClassInner(JNIEnv *env, struct ClassInfo *clazz) {
	JavaVM *vm = (JavaVM *)(*env)->reserved0;
	int i,j, pos=sizeof(struct ObjectInfo);	  // never 0: that is "error" for a jfieldID
	struct ClassInfo *superClass = NULL;
	// Do we still need to number this class?
	if(clazz->status & CLASS_STATUS_NUMBERED) return;

	// First, make sure that superclasses are numbered.
	if(clazz->superClass) {
		superClass = (struct ClassInfo *)GetHeapAddress(*vm, clazz->superClass);
		if(!(superClass->status & CLASS_STATUS_NUMBERED)) NumberClass(env, superClass);
		pos = superClass->instanceVarEnd;
	}

	// Finally, number the object variables
	for(i=0; i<clazz->instanceVarCount; i++) {
                clazz->instanceVars[i].entityID = NumberEntity(vm, clazz->instanceVars[i].name, clazz->instanceVars[i].type);
		clazz->instanceVars[i].position = pos;
		switch(clazz->instanceVars[i].type[0]) {
			case 'Z':
			case 'B':
			case 'S':
			case 'C':
			case 'I':
			case 'F':
			case '[':
			case 'L':
				pos += 4;
				break;
			case 'J':
			case 'D':
				pos += 8;
				break;
		}
	}
	clazz->instanceVarEnd = pos;
#ifdef JAMIGA_JDK17
	FindReferences(clazz, superClass);
#endif
	if(pos > (int)offsetof(struct ClassInfo, loader) && !strcmp((char *)clazz->className, "java/lang/Class"))
		Printf("JAmiga: CLASS_JAVA_FIELDS is too small for java.lang.Class\n");

        // Now number the methods on a global list
        for(i=0; i<clazz->methodCount; i++) {
            clazz->methods[i].entityID = NumberEntity(vm, clazz->methods[i].name, clazz->methods[i].type);
        }

        // Now number the static variables
        for(i=0; i<clazz->classVarCount; i++) {
            clazz->classVars[i].entityID = NumberEntity(vm, clazz->classVars[i].name, clazz->classVars[i].type);
        }

        // Finally, sort by ID (the interpreter looks methods up by binary
        // search).
        SortByEntityID(clazz->instanceVars, clazz->instanceVarCount, sizeof(struct FieldInfo), offsetof(struct FieldInfo, entityID));
        SortByEntityID(clazz->classVars, clazz->classVarCount, sizeof(struct FieldInfo), offsetof(struct FieldInfo, entityID));
        SortByEntityID(clazz->methods, clazz->methodCount, sizeof(struct MethodInfo), offsetof(struct MethodInfo, entityID));

        // Name-and-type entries of the constant pool are numbered when the
        // interpreter resolves them (most are never used: at start-up the
        // eager loop here was a quarter of the numbering time)

	// status is also changed by InitializeClass in other tasks: keep the
	// read-modify-write atomic, or a lost update can leave a class
	// "in initializer" forever
	Forbid();
	clazz->status |= CLASS_STATUS_NUMBERED;
	Permit();
}

/**
 * This method counts the number of 32 bit parameters to a method. It
 * counts all 64bit parameters as 2 32 bit ones.
 *
 * @param descriptor (char *) the method type descriptor
 * @return the number of 32 bit parameters (int)
 */
int CountMethodParameters(char *descriptor) {
	int retVal = 0;

	while(*descriptor && (*descriptor != ')')) {
		switch(*descriptor) {
			case 'Z':
			case 'B':
			case 'C':
			case 'S':
			case 'I':
			case 'F':
				retVal++;
				break;

                        case 'J':
                        case 'D':
                                retVal+=2;
                                break;
			case 'L':
				retVal++;
				while(*descriptor && (*descriptor != ';')) descriptor++;
				break;
			case '[':
				retVal++;
				while(*descriptor == '[') descriptor++;
				switch(*descriptor) {
					case 'L':
						while(*descriptor && (*descriptor != ';')) descriptor++;
						break;
				}
				break;
		}
		descriptor++;
	}
	return retVal;
}

/**
 * This method returns a return-type flag for a method descriptor. This
 * return type indicates, if:
 *		0 = method returns void
 *		1 = method returns ONE stack entry (32 bit)
 *		2 = method returns TWO stack entries (64 bit)
 *
 * @param type (char *) the method descriptor
 * @return the return type of the method (int)
 */
int GetReturnType(char *type) {
	while(*type && (*type != ')')) type++;
	if(!*type) return 0;

	type++;
	switch(*type) {
		case 'D':
		case 'J':
			return 2;

		case 'V':
			return 0;

		default:
			return 1;
	}
}

/*
 * Parameter count, return type and extra arguments of a method from one
 * pass over its descriptor (the same results as CountMethodParameters(),
 * GetReturnType() and CalcExtraArgs(), which each walked it once).
 */
static void ScanMethodDescriptor(struct MethodInfo *method) {
    const char *sig = method->type;
    int params = 0, iargs = 0, fargs = 0, margs = 0;

    if(*sig == '(') sig++;
    while(*sig && *sig != ')') {
        switch(*sig) {
            case 'J':
                params += 2;
                iargs = (iargs + 3) & ~1;
                if(iargs > 8) margs = (margs + 3) & ~1;
                break;
            case 'D':
                params += 2;
                if(++fargs > 8) margs = (margs + 3) & ~1;
                break;
            case 'F':
                params++;
                if(++fargs > 8) margs++;
                break;
            default:
                params++;
                if(++iargs > 8) margs++;
                while(*sig == '[') sig++;
                if(*sig == 'L') while(*sig && *sig != ';') sig++;
                break;
        }
        if(*sig) sig++;
    }
    method->parameterCount = params;
    method->extraArgs = margs;
    if(!*sig) { method->returnType = 0; return; }
    sig++;
    method->returnType = (*sig == 'V') ? 0 : (*sig == 'J' || *sig == 'D') ? 2 : 1;
}

/**
 * This method loads a class from a given buffer into the VM.
 *
 * @param env (JNIEnv *)
 * @param name (const char *) the class name
 * @param loader (jobject)
 * @param buf (jbyte *)
 * @param buflen (jsize)
 * @return the loaded class (ClassInfo *)
 */
struct ClassInfo *loadClass(JNIEnv *env, const char *name, jobject loader, const jbyte *buf, jsize bufLen) {
    JavaVM *vm = (JavaVM *)(*env)->reserved0;
    HEAPHANDLE h = RequestHeapMem(*vm, sizeof(struct ClassInfo), MEM_STATUS_CLASS | MEM_STATUS_ALWAYSREACHED | MEM_STATUS_LOCKED);
    struct ClassInfo *retVal;
    unsigned char *bufReader = (unsigned char *)buf;
    int finished = 0;
    int i,j;
    int len;
    int instPos, clPos;
    int attr;
    int codeIdx = 0, constValueIdx = 0, throwsIdx = 0, linesIdx = 0;	// pool indices of "Code", "ConstantValue", "Exceptions" and "LineNumberTable"
    HEAPHANDLE help;

    for(;;) {
	// Code this as a FOR loop. Whenever it fails, set h to NULL and break immediately
	if(!h) return NULL;
	retVal = GetHeapAddress(*vm, h);

	if(!retVal) {
	    ReleaseHeapMem(*vm, h);
	    return NULL;
	}

	if(!strcmp(name, "java/lang/Class"))
	    retVal->object.clazz = h;
	else
	    retVal->object.clazz = (HEAPHANDLE)(*env)->FindClass(env, "java/lang/Class");

	retVal->status = 0;
	retVal->instanceVarEnd = 0;
	retVal->sourceFile = 0;
	retVal->loader = (HEAPHANDLE)loader;

	// Read Magic cookie
	if(readLongFromClass(&bufReader) != 0xCAFEBABE) break;

	// Read and ignore minor & major version
	readLongFromClass(&bufReader);

	// CONSTANT POOL
	// Texts from INTERN_MIN characters on are shared by all classes (saves
	// half of their memory), for shorter ones that is not worth the time.
	// The pool and all its entries are taken from class memory in one
	// piece: a first pass over the pool adds up the sizes. ClassMemAlloc()
	// per entry (about 100 per class, each with Forbid()/Permit()) and
	// memcpy() per string (a CopyMem() call each) were a third of the
	// time spent defining classes.
	retVal->constPoolCount = readWordFromClass(&bufReader);
        if(retVal->constPoolCount) {
	    int count = retVal->constPoolCount;
	    int structBytes = 0, utfBytes = 0;
	    int noMemory = 0;
	    unsigned char *scan = bufReader;
	    char *mem, *utfMem;
	    struct ConstPoolEntry *cp;

	    for(i=1; i<count; i++) {
		switch(*scan++) {
		    case CONSTPOOL_TYPE_UTF8:
			len = (scan[0] << 8) | scan[1];
			scan += 2 + len;
			if(len < INTERN_MIN) utfBytes += len + 1;
			break;
		    case CONSTPOOL_TYPE_INTEGER:
		    case CONSTPOOL_TYPE_FLOAT:
			scan += 4;
			structBytes += (sizeof(struct ConstPoolIntegerContent) + 3) & ~3;
			break;
		    case CONSTPOOL_TYPE_LONG:
		    case CONSTPOOL_TYPE_DOUBLE:
			scan += 8;
			structBytes += (sizeof(struct ConstPoolLongContent) + 3) & ~3;
			i++;
			break;
		    case CONSTPOOL_TYPE_CLASS:
			scan += 2;
			structBytes += (sizeof(struct ConstPoolClassContent) + 3) & ~3;
			break;
		    case CONSTPOOL_TYPE_STRING:
			scan += 2;
			structBytes += (sizeof(struct ConstPoolStringContent) + 3) & ~3;
			break;
		    case CONSTPOOL_TYPE_FIELDREF:
			scan += 4;
			structBytes += CONSTPOOL_FIELDREF_SIZE;
			break;
		    case CONSTPOOL_TYPE_METHODREF:
		    case CONSTPOOL_TYPE_INTERFACEMETHODREF:
			scan += 4;
			structBytes += (sizeof(struct ConstPoolRefContent) + 3) & ~3;
			break;
		    case CONSTPOOL_TYPE_NAMEANDTYPE:
			scan += 4;
			structBytes += (sizeof(struct ConstPoolNameAndTypeContent) + 3) & ~3;
			break;
		    case CONSTPOOL_TYPE_METHODHANDLE:
			scan += 3;
#ifdef JAMIGA_JDK17
			structBytes += sizeof(struct ConstPoolHandleContent);
#endif
			break;
		    case CONSTPOOL_TYPE_METHODTYPE:
#ifdef JAMIGA_JDK17
			structBytes += sizeof(struct ConstPoolHandleContent);
#endif
		    case CONSTPOOL_TYPE_MODULE:
		    case CONSTPOOL_TYPE_PACKAGE:
			scan += 2;
			break;
		    case CONSTPOOL_TYPE_DYNAMIC:
		    case CONSTPOOL_TYPE_INVOKEDYNAMIC:
			scan += 4;
#ifdef JAMIGA_JDK17
			structBytes += sizeof(struct ConstPoolRefContent);
#endif
			break;
		    default:
			i = count + 1;	// unknown tag: broken class file
			break;
		}
		if((int)scan - (int)buf > bufLen) i = count + 1;
	    }
	    if(i > count) break;

	    // cleared memory (see ClassMemAlloc): unused fields start as 0/NULL
	    mem = ClassMemAlloc(sizeof(struct ConstPoolEntry) * count + 3 + structBytes + utfBytes);
	    if(!mem) break;
	    cp = (struct ConstPoolEntry *)mem;
	    retVal->constPool = cp;
	    mem += sizeof(struct ConstPoolEntry) * count;
	    mem = (char *)(((int)mem + 3) & ~3);
	    utfMem = mem + structBytes;

    	    for(i=1; i<count; i++) {
		unsigned char type = *bufReader++;
		cp[i].type = type;
		switch(type) {
		    case CONSTPOOL_TYPE_UTF8:
			len = (bufReader[0] << 8) | bufReader[1];
			bufReader += 2;
			if(len < INTERN_MIN) {
			    char *dst = utfMem;
			    cp[i].content = dst;
			    utfMem += len + 1;
			    while(len-- > 0) *dst++ = *bufReader++;
			    *dst = 0;
			    break;
			}
			cp[i].content = InternUtf8(bufReader, len);
			if(!cp[i].content) noMemory = 1;
			bufReader += len;
			break;

		    case CONSTPOOL_TYPE_INTEGER:
		    case CONSTPOOL_TYPE_FLOAT:
			cp[i].content = mem;
			mem += (sizeof(struct ConstPoolIntegerContent) + 3) & ~3;
			((struct ConstPoolIntegerContent *)cp[i].content)->intValue = readLongFromClass(&bufReader);
			break;

		    case CONSTPOOL_TYPE_LONG:
		    case CONSTPOOL_TYPE_DOUBLE:
			cp[i].content = mem;
			mem += (sizeof(struct ConstPoolLongContent) + 3) & ~3;
			((struct ConstPoolLongContent *)cp[i].content)->longValue = readLongLongFromClass(&bufReader);
			i++;
			break;

		    case CONSTPOOL_TYPE_CLASS:
			cp[i].content = mem;
			mem += (sizeof(struct ConstPoolClassContent) + 3) & ~3;
			((struct ConstPoolClassContent *)cp[i].content)->nameIndex = readWordFromClass(&bufReader);
			break;

		    case CONSTPOOL_TYPE_STRING:
			cp[i].content = mem;
			mem += (sizeof(struct ConstPoolStringContent) + 3) & ~3;
			((struct ConstPoolStringContent *)cp[i].content)->stringIndex = readWordFromClass(&bufReader);
			break;

		    case CONSTPOOL_TYPE_FIELDREF:
		    case CONSTPOOL_TYPE_METHODREF:
		    case CONSTPOOL_TYPE_INTERFACEMETHODREF:
			cp[i].content = mem;
			mem += type == CONSTPOOL_TYPE_FIELDREF ? CONSTPOOL_FIELDREF_SIZE : (sizeof(struct ConstPoolRefContent) + 3) & ~3;
			((struct ConstPoolRefContent *)cp[i].content)->classIndex = readWordFromClass(&bufReader);
			((struct ConstPoolRefContent *)cp[i].content)->nameAndTypeIndex = readWordFromClass(&bufReader);
			break;

		    case CONSTPOOL_TYPE_NAMEANDTYPE:
			cp[i].content = mem;
			mem += (sizeof(struct ConstPoolNameAndTypeContent) + 3) & ~3;
			((struct ConstPoolNameAndTypeContent *)cp[i].content)->nameIndex = readWordFromClass(&bufReader);
			((struct ConstPoolNameAndTypeContent *)cp[i].content)->descriptorIndex = readWordFromClass(&bufReader);
                        ((struct ConstPoolNameAndTypeContent *)cp[i].content)->entityID = -1;
			break;

#ifdef JAMIGA_JDK17
		    case CONSTPOOL_TYPE_METHODHANDLE:
		    case CONSTPOOL_TYPE_METHODTYPE:
			cp[i].content = mem;
			mem += sizeof(struct ConstPoolHandleContent);
			if(type == CONSTPOOL_TYPE_METHODHANDLE) ((struct ConstPoolHandleContent *)cp[i].content)->kind = *bufReader++;
			((struct ConstPoolHandleContent *)cp[i].content)->index = readWordFromClass(&bufReader);
			break;
		    case CONSTPOOL_TYPE_DYNAMIC:
		    case CONSTPOOL_TYPE_INVOKEDYNAMIC:
			cp[i].content = mem;
			mem += sizeof(struct ConstPoolRefContent);
			((struct ConstPoolRefContent *)cp[i].content)->classIndex = readWordFromClass(&bufReader);
			((struct ConstPoolRefContent *)cp[i].content)->nameAndTypeIndex = readWordFromClass(&bufReader);
			break;
		    case CONSTPOOL_TYPE_MODULE:
		    case CONSTPOOL_TYPE_PACKAGE:
			bufReader += 2;
			break;
#else
		    // Only the byte codes that use them fail (NoDynamicYet())
		    case CONSTPOOL_TYPE_METHODHANDLE:
			bufReader += 3;
			break;
		    case CONSTPOOL_TYPE_METHODTYPE:
		    case CONSTPOOL_TYPE_MODULE:
		    case CONSTPOOL_TYPE_PACKAGE:
			bufReader += 2;
			break;
		    case CONSTPOOL_TYPE_DYNAMIC:
		    case CONSTPOOL_TYPE_INVOKEDYNAMIC:
			bufReader += 4;
			break;
#endif
		}
	    }
	    if(noMemory) break;
        }

	// Access Flags
	retVal->accessFlags = readWordFromClass(&bufReader) & CLASS_FLAGS_JAVA;

	// Class name index:
	i = readWordFromClass(&bufReader);
	if(retVal->constPool[i].type != CONSTPOOL_TYPE_CLASS) break;
	i = ((struct ConstPoolClassContent *)retVal->constPool[i].content)->nameIndex;
	if(retVal->constPool[i].type != CONSTPOOL_TYPE_UTF8) break;
	retVal->className = (char *)retVal->constPool[i].content;
#ifdef JAMIGA_JDK17
	// A hidden class: only its own constant pool knows it by its name
	if(name[0] == 1) {
	    retVal->className = ClassMemAlloc(strlen((char *)retVal->constPool[i].content) + strlen(name));
	    if(!retVal->className) break;
	    strcpy((char *)retVal->className, (char *)retVal->constPool[i].content);
	    strcat((char *)retVal->className, name + 1);
	    for(j=1; j<retVal->constPoolCount; j++)
		if(retVal->constPool[j].type == CONSTPOOL_TYPE_CLASS && ((struct ConstPoolClassContent *)retVal->constPool[j].content)->nameIndex == i)
		    ((struct ConstPoolClassContent *)retVal->constPool[j].content)->classHandle = h;
	}
#endif
	RegisterHeapClass(*vm, h, loader);

	// Superclass
	i = readWordFromClass(&bufReader);
	if(i != 0) {
	    if(retVal->constPool[i].type != CONSTPOOL_TYPE_CLASS) break;
	    i = ((struct ConstPoolClassContent *)retVal->constPool[i].content)->nameIndex;
	    if(retVal->constPool[i].type != CONSTPOOL_TYPE_UTF8) break;
	    retVal->superClass = JaFindClass(env, retVal->loader, (char *)retVal->constPool[i].content);
	    // (nothing works without it; a missing interface does no harm)
	    if(!retVal->superClass) break;
	    retVal->status |= ((struct ClassInfo *)GetHeapAddress(*vm, retVal->superClass))->status & CLASS_STATUS_DEFAULTS;
	}
	else
	    retVal->superClass = NULL;

	// Interfaces:
	retVal->interfaceCount = readWordFromClass(&bufReader);
	if(retVal->interfaceCount) {
	    retVal->interfaces = ClassMemAlloc(sizeof(HEAPHANDLE *) * retVal->interfaceCount);
	    if(!retVal->interfaces) break;
	    for(i=0; i<retVal->interfaceCount; i++) {
		j = readWordFromClass(&bufReader);
		if((j<=0) || (j >= retVal->constPoolCount)) break;
		if(retVal->constPool[j].type != CONSTPOOL_TYPE_CLASS) break;
		j = ((struct ConstPoolClassContent *)retVal->constPool[j].content)->nameIndex;
		if(retVal->constPool[j].type != CONSTPOOL_TYPE_UTF8) break;
		retVal->interfaces[i] = JaFindClass(env, retVal->loader, (char *)retVal->constPool[j].content);
		if((*env)->ExceptionOccurred(env)) break;
		if(retVal->interfaces[i])
		    retVal->status |= ((struct ClassInfo *)GetHeapAddress(*vm, retVal->interfaces[i]))->status & CLASS_STATUS_DEFAULTS;
	    }
	    if(i < retVal->interfaceCount) break;
	}

	// Fields
	i = readWordFromClass(&bufReader);
	j = CountStaticFields(bufReader, i);
	retVal->classVarCount = j;
	retVal->instanceVarCount = i-j;
	// Now we know how many static & dynamic fields there are
	// FIRST create class object to store static variables in:

        if(retVal->classVarCount) {
	    retVal->classVars = ClassMemAlloc(sizeof(struct FieldInfo) * retVal->classVarCount);
	    if(!retVal->classVars) break;
        }

        if(retVal->instanceVarCount) {
	    retVal->instanceVars = ClassMemAlloc(sizeof(struct FieldInfo) * retVal->instanceVarCount);
	    if(!retVal->instanceVars) break;
        }
	len = i;
	instPos = clPos = 0;
	for(i=0; i<len; i++) {
	    j = readWordFromClass(&bufReader);
	    if(j & FIELD_FLAG_STATIC) {
		retVal->classVars[clPos].flags = j;
#ifdef JAMIGA_JDK17
		retVal->classVars[clPos].order = i;
#endif
		// Field Name
		j = readWordFromClass(&bufReader);
		if((j <= 0) || (j >= retVal->constPoolCount)) break;
		if(retVal->constPool[j].type != CONSTPOOL_TYPE_UTF8) break;
		retVal->classVars[clPos].name = (char *)retVal->constPool[j].content;
		// Field Type
		j = readWordFromClass(&bufReader);
		if((j <= 0) || (j >= retVal->constPoolCount)) break;
		if(retVal->constPool[j].type != CONSTPOOL_TYPE_UTF8) break;
		retVal->classVars[clPos].type = (char *)retVal->constPool[j].content;
		retVal->classVars[clPos].initValue = 0;
		retVal->classVars[clPos].value.j = 0;
		retVal->classVars[clPos].value.i = 0;
		// Eventually there is an initialization value in the attributes
		j = readWordFromClass(&bufReader);
		while(j) {
		    attr = readWordFromClass(&bufReader);
		    if((attr <= 0) || (attr >= retVal->constPoolCount)) break;
		    if(retVal->constPool[attr].type != CONSTPOOL_TYPE_UTF8) break;
		    if(attr == constValueIdx || (!constValueIdx && !strcmp("ConstantValue", retVal->constPool[attr].content) && (constValueIdx = attr))) {
			if(readLongFromClass(&bufReader) != 2) break;
			attr = readWordFromClass(&bufReader);
			if((attr <= 0) || (attr >= retVal->constPoolCount)) break;
			retVal->classVars[clPos].initValue = attr;
		    }
		    else {
#ifdef JAMIGA_JDK17
			int index = attr;
#endif
			attr = readLongFromClass(&bufReader);
#ifdef JAMIGA_JDK17
			if(!Java17Attribute(retVal, retVal->classVars[clPos].name, retVal->classVars[clPos].type, index, bufReader, attr, bufLen - ((int)bufReader - (int)buf))) break;
#endif
			bufReader += attr;
		    }
		    j--;
		}
		if(j) break;
		clPos++;
	    }
	    else {
		retVal->instanceVars[instPos].flags = j;
#ifdef JAMIGA_JDK17
		retVal->instanceVars[instPos].order = i;
#endif
		// Field Name
		j = readWordFromClass(&bufReader);
		if((j <= 0) || (j >= retVal->constPoolCount)) break;
		if(retVal->constPool[j].type != CONSTPOOL_TYPE_UTF8) break;
		retVal->instanceVars[instPos].name = (char *)retVal->constPool[j].content;
		// Field Type
		j = readWordFromClass(&bufReader);
		if((j <= 0) || (j >= retVal->constPoolCount)) break;
		if(retVal->constPool[j].type != CONSTPOOL_TYPE_UTF8) break;
		retVal->instanceVars[instPos].type = (char *)retVal->constPool[j].content;
		retVal->instanceVars[instPos].initValue = 0;
		instPos++;
		// Read and ignore attributes:
		j = readWordFromClass(&bufReader);
		while(j > 0) {
#ifdef JAMIGA_JDK17
		    int index = readWordFromClass(&bufReader);
#else
		    readWordFromClass(&bufReader);
#endif
		    attr = readLongFromClass(&bufReader);
#ifdef JAMIGA_JDK17
		    if(!Java17Attribute(retVal, retVal->instanceVars[instPos - 1].name, retVal->instanceVars[instPos - 1].type, index, bufReader, attr, bufLen - ((int)bufReader - (int)buf))) break;
#endif
		    bufReader += attr;
		    j--;
		}
	    }
	}
	if(i < len) break;

	// Read METHODS
	retVal->methodCount = readWordFromClass(&bufReader);
        if(retVal->methodCount) {
	    retVal->methods = ClassMemAlloc(sizeof(struct MethodInfo) * retVal->methodCount);
	    if(!retVal->methods) break;
	    for(i=0; i<retVal->methodCount; i++) {
		// Set the class "callback"
		retVal->methods[i].clazz = h;
		// Flags
		retVal->methods[i].flags = readWordFromClass(&bufReader);
		retVal->methods[i].address = NULL;
		// Name
		j = readWordFromClass(&bufReader);
		if((j <= 0) || (j >= retVal->constPoolCount)) break;
		if(retVal->constPool[j].type != CONSTPOOL_TYPE_UTF8) break;
		retVal->methods[i].name = (char *)retVal->constPool[j].content;
		// Type
		j = readWordFromClass(&bufReader);
		if((j <= 0) || (j >= retVal->constPoolCount)) break;
		if(retVal->constPool[j].type != CONSTPOOL_TYPE_UTF8) break;
		retVal->methods[i].type = (char *)retVal->constPool[j].content;
		ScanMethodDescriptor(&(retVal->methods[i]));
		// attributes
		len = readWordFromClass(&bufReader);
		for(j=0; j<len; j++) {
		    attr = readWordFromClass(&bufReader);
		    if((attr <= 0) || (attr >= retVal->constPoolCount)) break;
		    if(retVal->constPool[attr].type != CONSTPOOL_TYPE_UTF8) break;
		    if(attr == codeIdx || (!codeIdx && !strcmp("Code", retVal->constPool[attr].content) && (codeIdx = attr))) {
			// Ignore length
			readLongFromClass(&bufReader);
			// Max Stack, max Locals & code length
			retVal->methods[i].maxStack = readWordFromClass(&bufReader);
			retVal->methods[i].maxLocals = readWordFromClass(&bufReader);
			retVal->methods[i].codeLength = readLongFromClass(&bufReader);
			// Read java bytecode
			// and, behind it, the line numbers (see lines.c). The class
			// file has the exception table between them
			{
			    unsigned char *attrs = bufReader + retVal->methods[i].codeLength;
			    int lines;

			    attrs += 2 + 8 * ((attrs[0] << 8) | attrs[1]);
			    lines = EncodeLines(attrs, retVal, &linesIdx, NULL);
			    retVal->methods[i].code = ClassMemAlloc(retVal->methods[i].codeLength + lines);
			    if(!retVal->methods[i].code) break;
			    CopySmall(retVal->methods[i].code, bufReader, retVal->methods[i].codeLength);
			    if(lines) {
				EncodeLines(attrs, retVal, &linesIdx, retVal->methods[i].code + retVal->methods[i].codeLength);
				retVal->methods[i].flags |= METHOD_FLAG_LINES;
			    }
			}
			bufReader += retVal->methods[i].codeLength;

			// Exception table
			retVal->methods[i].exceptionTableLength = readWordFromClass(&bufReader);
			if(retVal->methods[i].exceptionTableLength > 0) {
			    retVal->methods[i].exceptionTable = ClassMemAlloc(sizeof(struct ExceptionTableInfo) * retVal->methods[i].exceptionTableLength);
			    if(!retVal->methods[i].exceptionTable) break;
			    for(attr=0; attr<retVal->methods[i].exceptionTableLength; attr++) {
				retVal->methods[i].exceptionTable[attr].startPC = readWordFromClass(&bufReader);
				retVal->methods[i].exceptionTable[attr].endPC = readWordFromClass(&bufReader);
				retVal->methods[i].exceptionTable[attr].handlerPC = readWordFromClass(&bufReader);
				retVal->methods[i].exceptionTable[attr].catchType = readWordFromClass(&bufReader);
			    }
			}

			// Attributes:
			instPos = readWordFromClass(&bufReader);
			while(instPos) {
			    // Ignore type
			    readWordFromClass(&bufReader);
			    // Length
			    attr = readLongFromClass(&bufReader);
			    bufReader += attr;
			    instPos--;
			}
		    }
		    else if(attr == throwsIdx || (!throwsIdx && !strcmp("Exceptions", retVal->constPool[attr].content) && (throwsIdx = attr))) {
			struct ThrowsInfo *info;

			readLongFromClass(&bufReader);
			attr = readWordFromClass(&bufReader);
			info = ClassMemAlloc(sizeof(struct ThrowsInfo) + sizeof(info->classes[0]) * attr);
			if(!info) break;
			info->name = retVal->methods[i].name;
			info->type = retVal->methods[i].type;
			info->count = attr;
			for(instPos=0; instPos<attr; instPos++) info->classes[instPos] = readWordFromClass(&bufReader);
			info->next = retVal->throwsInfo;
			retVal->throwsInfo = info;
		    }
		    else {
#ifdef JAMIGA_JDK17
			int index = attr;
#endif
			attr = readLongFromClass(&bufReader);
#ifdef JAMIGA_JDK17
			if(!Java17Attribute(retVal, retVal->methods[i].name, retVal->methods[i].type, index, bufReader, attr, bufLen - ((int)bufReader - (int)buf))) break;
#endif
			bufReader += attr;
		    }
		}
		if(j < len) break;
		if((retVal->accessFlags & CLASS_FLAG_INTERFACE) && IsDefaultMethod(&(retVal->methods[i])))
		    retVal->status |= CLASS_STATUS_DEFAULTS;
	    }
	    if(i < retVal->methodCount) break;
        }

	// Class attributes: the name of the source file and the inner classes
	for(j = readWordFromClass(&bufReader); j > 0 && (int)bufReader - (int)buf + 6 <= bufLen; j--) {
	    i = readWordFromClass(&bufReader);
	    attr = readLongFromClass(&bufReader);
	    if(attr == 2 && i > 0 && i < retVal->constPoolCount && retVal->constPool[i].type == CONSTPOOL_TYPE_UTF8 &&
	       !strcmp("SourceFile", (char *)retVal->constPool[i].content)) {
		i = (bufReader[0] << 8) | bufReader[1];
		if(i > 0 && i < retVal->constPoolCount && retVal->constPool[i].type == CONSTPOOL_TYPE_UTF8) retVal->sourceFile = i;
	    }
	    else if(attr >= 10 && !retVal->innerInfo && i > 0 && i < retVal->constPoolCount && retVal->constPool[i].type == CONSTPOOL_TYPE_UTF8 &&
	            !strcmp("InnerClasses", (char *)retVal->constPool[i].content)) {
		len = (bufReader[0] << 8) | bufReader[1];
		if(attr == 2 + 8 * len && (int)bufReader - (int)buf + attr <= bufLen) {
		    retVal->innerInfo = ClassMemAlloc(sizeof(struct InnerInfo) + sizeof(struct InnerEntry) * len);
		    if(!retVal->innerInfo) break;
		    retVal->innerInfo->count = len;
		    // (the bytes of the file are four 16 bit words each, too)
		    for(i=0; i<4 * len; i++)
			((unsigned short *)retVal->innerInfo->entries)[i] = (bufReader[2 + 2 * i] << 8) | bufReader[3 + 2 * i];
		}
	    }
#ifdef JAMIGA_JDK17
	    else if(attr > 2 && i > 0 && i < retVal->constPoolCount && retVal->constPool[i].type == CONSTPOOL_TYPE_UTF8 &&
	            (int)bufReader - (int)buf + attr <= bufLen && !strcmp("BootstrapMethods", (char *)retVal->constPool[i].content)) {
		retVal->bootstrapMethods = ClassMemAlloc(attr);
		if(!retVal->bootstrapMethods) break;
		memcpy(retVal->bootstrapMethods, bufReader, attr);
	    }
	    else if(!Java17Attribute(retVal, NULL, NULL, i, bufReader, attr, bufLen - ((int)bufReader - (int)buf))) break;
#endif
	    bufReader += attr;
	}

	// Safety check for overrun:
	if((int)bufReader - (int)buf > bufLen) break;

	finished = 1;
	break;
    }

    if(!finished) {
	ReleaseHeapMem(*vm, h);
	return NULL;
    }
    NumberClass(env, retVal);
#ifdef JAMIGA_JDK17
    Java17ClassMade(env, h);
#endif
    return (jclass)h;
}

/*
 * Initializes the interfaces of a class that have default methods, those
 * above them first. All others wait until one of their fields is used.
 */
static int InitializeDefaults(JNIEnv *env, struct ClassInfo *clInfo) {
	JavaVM *vm = (JavaVM *)(*env)->reserved0;
	struct ClassInfo *inter;
	int i, j;

	for(i=0; i<clInfo->interfaceCount; i++) {
		if(!clInfo->interfaces[i]) continue;
		inter = (struct ClassInfo *)GetHeapAddress(*vm, clInfo->interfaces[i]);
		if(!(inter->status & CLASS_STATUS_DEFAULTS)) continue;
		if(!InitializeDefaults(env, inter)) return 0;
		if(inter->status & CLASS_STATUS_INITIALIZED) continue;
		for(j=0; j<inter->methodCount; j++) {
			if(!IsDefaultMethod(&(inter->methods[j]))) continue;
			if(!InitializeClass(env, clInfo->interfaces[i])) return 0;
			break;
		}
	}
	return 1;
}

/*
 * Replaces the pending exception of a static initializer by an
 * ExceptionInInitializerError with that exception as its cause. Errors stay
 * what they are.
 */
static void WrapInitializerException(JNIEnv *env) {
	jthrowable cause = (*env)->ExceptionOccurred(env);
	jclass clazz;
	jmethodID init;
	jvalue arg;
	jobject wrapped = NULL;

	(*env)->ExceptionClear(env);
	clazz = (*env)->FindClass(env, "java/lang/Error");
	if(!clazz || !(*env)->IsInstanceOf(env, cause, clazz)) {
		clazz = (*env)->FindClass(env, "java/lang/ExceptionInInitializerError");
		init = clazz ? (*env)->GetMethodID(env, clazz, "<init>", "(Ljava/lang/Throwable;)V") : NULL;
		arg.l = cause;
		if(init) wrapped = (*env)->NewObjectA(env, clazz, init, &arg);
	}
	// (another one now: no memory or no stack for the wrapper)
	if(!(*env)->ExceptionOccurred(env)) (*env)->Throw(env, wrapped ? wrapped : cause);
}

/* The end of an initialization: wakes the threads that wait for it */
static void InitializerDone(JNIEnv *env, HEAPHANDLE clHdl, int status) {
	struct ClassInfo *clazz = *(struct ClassInfo **)clHdl;

	ObjectLock(env, clHdl);
	Forbid();
	clazz->status = (clazz->status & ~CLASS_STATUS_ININITIALIZER) | status;
	Permit();
	clazz->initializerTask = NULL;
	ObjectNotify(env, clHdl, 1);
	ObjectUnlock(env, clHdl);
}

/**
 * This method initializes a class (i.e. a class object for a class)
 *
 * If the static initializer ends with an exception, the class cannot be
 * used: this call throws an ExceptionInInitializerError (or the Error itself),
 * every later one a NoClassDefFoundError.
 *
 * @param env (JNIEnv *) the environment
 * @param clazz (struct ClassInfo *) the class that should be initialized
 * @return 1, or 0 with an exception
 */
int InitializeClass(JNIEnv *env, HEAPHANDLE clHdl) {
	JavaVM *vm = (JavaVM *)(*env)->reserved0;
	struct VMThread *thrd = (struct VMThread *)(*env)->reserved1;
	struct ClassInfo *clazz = (struct ClassInfo *)GetHeapAddress(*vm, clHdl);
	struct ClassInfo *superClass;
	jmethodID clInitMethod;
	jthrowable safeExc;
	struct MethodFrame *oldFrame;
	char *oldFloor;
        struct Task *myTask = FindTask(NULL);
	int i, ok = 1;

        // Obtain lock on the class object
        ObjectLock(env, clHdl);

        // If class is already in the initializatio by THIS thread, exit!
        if((clazz->status & CLASS_STATUS_ININITIALIZER) && (clazz->initializerTask == myTask)) {
            ObjectUnlock(env, clHdl);
            return 1;
        }

        // Otherwise, wait for other task to finish!
        // (timed, so a missed notification cannot block forever)
        while(clazz->status & CLASS_STATUS_ININITIALIZER) {
            ObjectWait(env, clHdl, 1000, 0);
        }

	// First check, if class is already initialized
	if(clazz->status & CLASS_STATUS_INITIALIZED) {
            ObjectUnlock(env, clHdl);
            return 1;
        }
	if(clazz->status & CLASS_STATUS_FAILED) {
		char msg[200];
		int len;

		ObjectUnlock(env, clHdl);
		strcpy(msg, "Could not initialize class ");
		len = strlen(msg);
		for(i = 0; clazz->className[i] && len < (int)sizeof(msg) - 1; i++)
			msg[len++] = (clazz->className[i] == '/') ? '.' : clazz->className[i];
		msg[len] = 0;
		RaiseException(env, "java/lang/NoClassDefFoundError", msg);
#ifdef JAMIGA_JDK17
		Java17WhyFailed(env, clHdl);
#endif
		return 0;
	}
        Forbid();
	clazz->status |= CLASS_STATUS_ININITIALIZER;
        Permit();
        clazz->initializerTask = myTask;
        ObjectUnlock(env, clHdl);

	// Check, if class has already been numbered
	if(!(clazz->status & CLASS_STATUS_NUMBERED)) NumberClass(env, clazz);

	// Now check, if superclasses need to be initialized:
	if(clazz->superClass) {
		superClass = (struct ClassInfo *)GetHeapAddress(*vm, clazz->superClass);
		if(!(superClass->status & CLASS_STATUS_INITIALIZED) && !InitializeClass(env, clazz->superClass)) {
#ifdef JAMIGA_JDK17
			Java17InitializerFailed(env, clHdl);
#endif
			InitializerDone(env, clHdl, CLASS_STATUS_FAILED);
			return 0;
		}
	}
	if((clazz->status & CLASS_STATUS_DEFAULTS) && !(clazz->accessFlags & CLASS_FLAG_INTERFACE) &&
	   !InitializeDefaults(env, clazz)) {
#ifdef JAMIGA_JDK17
		Java17InitializerFailed(env, clHdl);
#endif
		InitializerDone(env, clHdl, CLASS_STATUS_FAILED);
		return 0;
	}

	// Initialize class variables
	for(i=0; i<clazz->classVarCount; i++) {
		if(clazz->classVars[i].initValue) {
			switch(clazz->constPool[clazz->classVars[i].initValue].type) {
				case CONSTPOOL_TYPE_INTEGER:
				case CONSTPOOL_TYPE_FLOAT:
					clazz->classVars[i].value.i = ((struct ConstPoolIntegerContent *)clazz->constPool[clazz->classVars[i].initValue].content)->intValue;
					break;

				case CONSTPOOL_TYPE_LONG:
				case CONSTPOOL_TYPE_DOUBLE:
					clazz->classVars[i].value.j = ((struct ConstPoolLongContent *)clazz->constPool[clazz->classVars[i].initValue].content)->longValue;
					break;

				case CONSTPOOL_TYPE_STRING: {
					struct ConstPoolStringContent *strCP = (struct ConstPoolStringContent *)clazz->constPool[clazz->classVars[i].initValue].content;
					if(strCP && strCP->stringIndex > 0 && strCP->stringIndex < clazz->constPoolCount &&
					   clazz->constPool[strCP->stringIndex].type == CONSTPOOL_TYPE_UTF8) {
						if(!strCP->string)
							strCP->string = InternString(env, (char *)clazz->constPool[strCP->stringIndex].content, NULL);
						clazz->classVars[i].value.i = (unsigned long)strCP->string;
					}
					break;
				}
			}
		}
	}

	// CALL <clinit>

	clInitMethod = (jmethodID)FindClassInitializer(vm, clazz);
	{
		if(clInitMethod) {
			// (an exception that is already pending would keep the
			// initializer from running)
			safeExc = (*env)->ExceptionOccurred(env);
			if(safeExc) (*env)->ExceptionClear(env);
			oldFrame = thrd->currentFrame;
			oldFloor = thrd->frameFloor;
			if(oldFrame) thrd->frameFloor = oldFrame->end;
			thrd->currentFrame = NULL;
		        {
		            unsigned long profStart = vmProfNatives ? VmProfTicks() : 0;
		            (*env)->CallStaticVoidMethodA(env, (jclass)clHdl, clInitMethod, NULL);
		            if(vmProfNatives) VmProfNativeDone((struct MethodInfo *)clInitMethod, (char *)clazz->className, profStart);
		        }
			thrd->currentFrame = oldFrame;
			thrd->frameFloor = oldFloor;
			if((*env)->ExceptionOccurred(env)) {
				ok = 0;
#ifdef JAMIGA_JDK17
				Java17InitializerFailed(env, clHdl);
#endif
				WrapInitializerException(env);
			}
			if(safeExc) (*env)->Throw(env, safeExc);
		}
	}

	InitializerDone(env, clHdl, ok ? CLASS_STATUS_INITIALIZED : CLASS_STATUS_FAILED);
	return ok;
}

/**
 * This method calculates the number of extra-arguments required
 *
 * @param method (struct MethodInfo *)
 */
void CalcExtraArgs(struct MethodInfo *method) {
    char *sig = method->type;
    int iargs = 0;
    int fargs = 0;
    int margs = 0;

    while(*++sig != ')') {
        switch (*sig) {
            case 'J':
                iargs = (iargs + 3) & ~1;
                if(iargs > 8) margs = (margs + 3) & ~1;
                break;

            case 'D':
                if(++fargs > 8) margs = (margs + 3) & ~1;
                break;

            case 'F':
                if(++fargs > 8) margs++;
                break;

            default:
                if(++iargs > 8) margs++;
                if(*sig == '[') while(*++sig == '[');
                if(*sig == 'L') while(*++sig != ';');
                break;
        };
    }

    method->extraArgs = margs;
}





void NumberClass(JNIEnv *env, struct ClassInfo *clazz) {
	PROF_ENTER(PROF_NUMBER, profSave);
	NumberClassInner(env, clazz);
	PROF_LEAVE(profSave);
}
