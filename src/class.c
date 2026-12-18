/*
 * File:    src/class.c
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
 *                                              ^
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
 * This file implements the various methods that are needed to operate
 * JAmiga classes
 */

#include <string.h>
#include "config.h"
#include "jni.h"
#include "class.h"
#include "bufread.h"
#include "gc.h"
#include "locking.h"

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
void NumberClass(JNIEnv *env, struct ClassInfo *clazz) {
	JavaVM *vm = (JavaVM *)(*env)->reserved0;
	int i,j, pos=4;	  // Making sure that 0 is reserved for "error"
	struct ClassInfo *superClass;
        struct ConstPoolNameAndTypeContent *cpnat;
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

        // Now number the methods on a global list
        for(i=0; i<clazz->methodCount; i++) {
            clazz->methods[i].entityID = NumberEntity(vm, clazz->methods[i].name, clazz->methods[i].type);
        }

        // Now number the static variables
        for(i=0; i<clazz->classVarCount; i++) {
            clazz->classVars[i].entityID = NumberEntity(vm, clazz->classVars[i].name, clazz->classVars[i].type);
        }

        // Finally, sort by ID (COME BACK !!!!)
        for(i=0; i<clazz->instanceVarCount-1; i++) {
            for(j=i+1; j<clazz->instanceVarCount; j++) {
                if(clazz->instanceVars[i].entityID > clazz->instanceVars[j].entityID) {
                    struct FieldInfo copy = clazz->instanceVars[i];
                    clazz->instanceVars[i] = clazz->instanceVars[j];
                    clazz->instanceVars[j] = copy;
                }
            }
        }
        for(i=0; i<clazz->classVarCount-1; i++) {
            for(j=i+1; j<clazz->classVarCount; j++) {
                if(clazz->classVars[i].entityID > clazz->classVars[j].entityID) {
                    struct FieldInfo copy = clazz->classVars[i];
                    clazz->classVars[i] = clazz->classVars[j];
                    clazz->classVars[j] = copy;
                }
            }
        }
        for(i=0; i<clazz->methodCount-1; i++) {
            for(j=i+1; j<clazz->methodCount; j++) {
                if(clazz->methods[i].entityID > clazz->methods[j].entityID) {
                    struct MethodInfo copy = clazz->methods[i];
                    clazz->methods[i] = clazz->methods[j];
                    clazz->methods[j] = copy;
                }
            }
        }

        // Now number the const pool array
        for(i=1; i<clazz->constPoolCount; i++) {
            switch (clazz->constPool[i].type) {
                case CONSTPOOL_TYPE_LONG:
                case CONSTPOOL_TYPE_DOUBLE:
                    i++;
                    break;

                case CONSTPOOL_TYPE_NAMEANDTYPE:
                    cpnat = (struct ConstPoolNameAndTypeContent *)clazz->constPool[i].content;
                    cpnat->entityID = NumberEntity(vm, (char *)clazz->constPool[cpnat->nameIndex].content, (char *)clazz->constPool[cpnat->descriptorIndex].content);
                    break;
            }
        }


	clazz->status |= CLASS_STATUS_NUMBERED;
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
    HEAPHANDLE h = RequestHeapMem(*vm, sizeof(struct ClassInfo) + 100, MEM_STATUS_CLASS | MEM_STATUS_ALWAYSREACHED | MEM_STATUS_LOCKED);
    struct ClassInfo *retVal;
    unsigned char *bufReader = (unsigned char *)buf;
    int finished = 0;
    int i,j;
    int len;
    int instPos, clPos;
    int attr;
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

	InitializeLock(vm, &(retVal->object.lock));
	retVal->object.instanceVarStart = sizeof(struct ClassInfo);
	retVal->object.instanceVarCount = 100;
	retVal->status = 0;
	retVal->instanceVarEnd = 0;

	// Read Magic cookie
	if(readLongFromClass(&bufReader) != 0xCAFEBABE) break;

	// Read and ignore minor & major version
	readLongFromClass(&bufReader);

	// CONSTANT POOL
	// Read constPool
	retVal->constPoolCount = readWordFromClass(&bufReader);
        if(retVal->constPoolCount) {
	    // Request memory for constant pool list
	    help = RequestHeapMem(*vm, sizeof(struct ConstPoolEntry) * retVal->constPoolCount, MEM_STATUS_ALWAYSREACHED | MEM_STATUS_LOCKED);
	    if(!help) break;
	    retVal->constPool = GetHeapAddress(*vm, help);

	    for(i=0; i<retVal->constPoolCount; i++) {
		retVal->constPool[i].type = 0;
		retVal->constPool[i].content = NULL;
	    }
    	    for(i=1; i<retVal->constPoolCount; i++) {
		retVal->constPool[i].type = readByteFromClass(&bufReader);
		len = 0;	// Control var for error checking
		switch(retVal->constPool[i].type) {
		    case CONSTPOOL_TYPE_UTF8:
			len = readWordFromClass(&bufReader);
			help = RequestHeapMem(*vm, len+1, MEM_STATUS_ALWAYSREACHED | MEM_STATUS_LOCKED);
			if(!help) break;
			retVal->constPool[i].content = GetHeapAddress(*vm, help);
			if(!retVal->constPool[i].content) break;

			for(j=0; j<len; ((char *)retVal->constPool[i].content)[j++] = readByteFromClass(&bufReader));
			((char *)retVal->constPool[i].content)[len] = 0;
			len = 1;
			break;

		    case CONSTPOOL_TYPE_INTEGER:
		    case CONSTPOOL_TYPE_FLOAT:
			help = RequestHeapMem(*vm, sizeof(struct ConstPoolIntegerContent), MEM_STATUS_ALWAYSREACHED | MEM_STATUS_LOCKED);
			if(!help) break;
			retVal->constPool[i].content = GetHeapAddress(*vm, help);
			if(!retVal->constPool[i].content) break;
			((struct ConstPoolIntegerContent *)retVal->constPool[i].content)->intValue = readLongFromClass(&bufReader);
			len = 1;
			break;

		    case CONSTPOOL_TYPE_LONG:
		    case CONSTPOOL_TYPE_DOUBLE:
			help = RequestHeapMem(*vm, sizeof(struct ConstPoolLongContent), MEM_STATUS_ALWAYSREACHED | MEM_STATUS_LOCKED);
			if(!help) break;
			retVal->constPool[i].content = GetHeapAddress(*vm, help);
			if(!retVal->constPool[i].content) break;
			((struct ConstPoolLongContent *)retVal->constPool[i].content)->longValue = readLongLongFromClass(&bufReader);
			i++;
			len = 1;
			break;

		    case CONSTPOOL_TYPE_CLASS:
			help = RequestHeapMem(*vm, sizeof(struct ConstPoolClassContent), MEM_STATUS_ALWAYSREACHED | MEM_STATUS_LOCKED);
			if(!help) break;
			retVal->constPool[i].content = GetHeapAddress(*vm, help);
			if(!retVal->constPool[i].content) break;
			((struct ConstPoolClassContent *)retVal->constPool[i].content)->nameIndex = readWordFromClass(&bufReader);
                        ((struct ConstPoolClassContent *)retVal->constPool[i].content)->clInfo = NULL;
			len = 1;
			break;

		    case CONSTPOOL_TYPE_STRING:
			help = RequestHeapMem(*vm, sizeof(struct ConstPoolStringContent), MEM_STATUS_ALWAYSREACHED | MEM_STATUS_LOCKED);
			if(!help) break;
			retVal->constPool[i].content = GetHeapAddress(*vm, help);
			if(!retVal->constPool[i].content) break;
			((struct ConstPoolStringContent *)retVal->constPool[i].content)->stringIndex = readWordFromClass(&bufReader);
			len = 1;
			break;

		    case CONSTPOOL_TYPE_FIELDREF:
		    case CONSTPOOL_TYPE_METHODREF:
		    case CONSTPOOL_TYPE_INTERFACEMETHODREF:
			help = RequestHeapMem(*vm, sizeof(struct ConstPoolRefContent), MEM_STATUS_ALWAYSREACHED | MEM_STATUS_LOCKED);
			if(!help) break;
			retVal->constPool[i].content = GetHeapAddress(*vm, help);
			if(!retVal->constPool[i].content) break;
			((struct ConstPoolRefContent *)retVal->constPool[i].content)->classIndex = readWordFromClass(&bufReader);
			((struct ConstPoolRefContent *)retVal->constPool[i].content)->nameAndTypeIndex = readWordFromClass(&bufReader);
                        ((struct ConstPoolRefContent *)retVal->constPool[i].content)->reference = NULL;
			len = 1;
			break;

		    case CONSTPOOL_TYPE_NAMEANDTYPE:
			help = RequestHeapMem(*vm, sizeof(struct ConstPoolNameAndTypeContent), MEM_STATUS_ALWAYSREACHED | MEM_STATUS_LOCKED);
			if(!help) break;
			retVal->constPool[i].content = GetHeapAddress(*vm, help);
			if(!retVal->constPool[i].content) break;
			((struct ConstPoolNameAndTypeContent *)retVal->constPool[i].content)->nameIndex = readWordFromClass(&bufReader);
			((struct ConstPoolNameAndTypeContent *)retVal->constPool[i].content)->descriptorIndex = readWordFromClass(&bufReader);
                        ((struct ConstPoolNameAndTypeContent *)retVal->constPool[i].content)->entityID = -1;
			len = 1;
			break;
		}
		if(!len) break;
	    }

	    if(i<retVal->constPoolCount) break;
        }

	// Access Flags
	retVal->accessFlags = readWordFromClass(&bufReader);

	// Class name index:
	i = readWordFromClass(&bufReader);
	if(retVal->constPool[i].type != CONSTPOOL_TYPE_CLASS) break;
	i = ((struct ConstPoolClassContent *)retVal->constPool[i].content)->nameIndex;
	if(retVal->constPool[i].type != CONSTPOOL_TYPE_UTF8) break;
	retVal->className = (char *)retVal->constPool[i].content;

	// Superclass
	i = readWordFromClass(&bufReader);
	if(i != 0) {
	    if(retVal->constPool[i].type != CONSTPOOL_TYPE_CLASS) break;
	    i = ((struct ConstPoolClassContent *)retVal->constPool[i].content)->nameIndex;
	    if(retVal->constPool[i].type != CONSTPOOL_TYPE_UTF8) break;
	    retVal->superClass = J_FindClass(env, (char *)retVal->constPool[i].content);
	}
	else
	    retVal->superClass = NULL;

	// Interfaces:
	retVal->interfaceCount = readWordFromClass(&bufReader);
	if(retVal->interfaceCount) {
	    help = RequestHeapMem(*vm, sizeof(HEAPHANDLE *) * retVal->interfaceCount, MEM_STATUS_ALWAYSREACHED | MEM_STATUS_LOCKED);
	    if(!help) break;
	    retVal->interfaces = GetHeapAddress(*vm, help);
	    if(!retVal->interfaces) break;
	    for(i=0; i<retVal->interfaceCount; i++) {
		j = readWordFromClass(&bufReader);
		if((j<=0) || (j >= retVal->constPoolCount)) break;
		if(retVal->constPool[j].type != CONSTPOOL_TYPE_CLASS) break;
		j = ((struct ConstPoolClassContent *)retVal->constPool[j].content)->nameIndex;
		if(retVal->constPool[j].type != CONSTPOOL_TYPE_UTF8) break;
		retVal->interfaces[i] = (*env)->FindClass(env, (char *)retVal->constPool[j].content);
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
	    help = RequestHeapMem(*vm, sizeof(struct FieldInfo) * retVal->classVarCount, MEM_STATUS_ALWAYSREACHED | MEM_STATUS_LOCKED);
	    if(!help) break;
	    retVal->classVars = GetHeapAddress(*vm, help);
	    if(!retVal->classVars) break;
        }

        if(retVal->instanceVarCount) {
	    help = RequestHeapMem(*vm, sizeof(struct FieldInfo) * retVal->instanceVarCount, MEM_STATUS_ALWAYSREACHED | MEM_STATUS_LOCKED);
	    if(!help) break;
	    retVal->instanceVars = GetHeapAddress(*vm, help);
	    if(!retVal->instanceVars) break;
        }
	len = i;
	instPos = clPos = 0;
	for(i=0; i<len; i++) {
	    j = readWordFromClass(&bufReader);
	    if(j & FIELD_FLAG_STATIC) {
		retVal->classVars[clPos].flags = j;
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
		    if(!strcmp("ConstantValue", retVal->constPool[attr].content)) {
			if(readLongFromClass(&bufReader) != 2) break;
			attr = readWordFromClass(&bufReader);
			if((attr <= 0) || (attr >= retVal->constPoolCount)) break;
			retVal->classVars[clPos].initValue = attr;
		    }
		    else {
			attr = readLongFromClass(&bufReader);
			bufReader += attr;
		    }
		    j--;
		}
		if(j) break;
		clPos++;
	    }
	    else {
		retVal->instanceVars[instPos].flags = j;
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
		    readWordFromClass(&bufReader);
		    attr = readLongFromClass(&bufReader);
		    bufReader += attr;
		    j--;
		}
	    }
	}
	if(i < len) break;

	// Read METHODS
	retVal->methodCount = readWordFromClass(&bufReader);
        if(retVal->methodCount) {
	    help = RequestHeapMem(*vm, sizeof(struct MethodInfo) * retVal->methodCount, MEM_STATUS_ALWAYSREACHED | MEM_STATUS_LOCKED);
	    if(!help) break;
	    retVal->methods = GetHeapAddress(*vm, help);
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
		retVal->methods[i].returnType = GetReturnType(retVal->methods[i].type);

		retVal->methods[i].parameterCount = CountMethodParameters(retVal->methods[i].type);
		// attributes
		len = readWordFromClass(&bufReader);
		for(j=0; j<len; j++) {
		    attr = readWordFromClass(&bufReader);
		    if((attr <= 0) || (attr >= retVal->constPoolCount)) break;
		    if(retVal->constPool[attr].type != CONSTPOOL_TYPE_UTF8) break;
		    if(!strcmp("Code", retVal->constPool[attr].content)) {
			// Ignore length
			readLongFromClass(&bufReader);
			// Max Stack, max Locals & code length
			retVal->methods[i].maxStack = readWordFromClass(&bufReader);
			retVal->methods[i].maxLocals = readWordFromClass(&bufReader);
			retVal->methods[i].codeLength = readLongFromClass(&bufReader);
			// Read java bytecode
			help = RequestHeapMem(*vm, retVal->methods[i].codeLength, MEM_STATUS_ALWAYSREACHED | MEM_STATUS_LOCKED);
			if(!help) break;
			retVal->methods[i].code = GetHeapAddress(*vm, help);
			if(!retVal->methods[i].code) break;
			for(attr=0; attr<retVal->methods[i].codeLength; retVal->methods[i].code[attr++] = *bufReader++);

			// Exception table
			retVal->methods[i].exceptionTableLength = readWordFromClass(&bufReader);
			if(retVal->methods[i].exceptionTableLength > 0) {
			    help = RequestHeapMem(*vm, sizeof(struct ExceptionTableInfo) * retVal->methods[i].exceptionTableLength, MEM_STATUS_ALWAYSREACHED | MEM_STATUS_LOCKED);
			    if(!help) break;
			    retVal->methods[i].exceptionTable = GetHeapAddress(*vm, help);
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
		    else {
			attr = readLongFromClass(&bufReader);
			bufReader += attr;
		    }
		}
		if(j < len) break;
                CalcExtraArgs(&(retVal->methods[i]));
	    }
	    if(i < retVal->methodCount) break;
        }

	// Read Class Attributes: (Ignore this for now)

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
    return (jclass)h;
}

/**
 * This method initializes a class (i.e. a class object for a class)
 *
 * @param env (JNIEnv *) the environment
 * @param clazz (struct ClassInfo *) the class that should be initialized
 */
void InitializeClass(JNIEnv *env, HEAPHANDLE clHdl) {
	JavaVM *vm = (JavaVM *)(*env)->reserved0;
	struct VMThread *thrd = (struct VMThread *)(*env)->reserved1;
	struct ClassInfo *clazz = (struct ClassInfo *)GetHeapAddress(*vm, clHdl);
	struct ClassInfo *superClass;
	jmethodID clInitMethod;
	jthrowable safeExc;
	struct MethodFrame *oldFrame;
        struct Task *myTask = FindTask(NULL);
	int i;

        // Obtain lock on the class object
        JAmigaLock(&(clazz->object.lock));

        // If class is already in the initializatio by THIS thread, exit!
        if((clazz->status & CLASS_STATUS_ININITIALIZER) && (clazz->initializerTask == myTask)) {
            JAmigaUnlock(&(clazz->object.lock));
            return;
        }

        // Otherwise, wait for other task to finish!
        while(clazz->status & CLASS_STATUS_ININITIALIZER) {
            JAmigaWait(&(clazz->object.lock));
        }

	// First check, if class is already initialized
	if(clazz->status & CLASS_STATUS_INITIALIZED) {
            JAmigaUnlock(&(clazz->object.lock));
            return;
        }
	clazz->status |= CLASS_STATUS_ININITIALIZER;
        clazz->initializerTask = myTask;
        JAmigaUnlock(&(clazz->object.lock));

	// Check, if class has already been numbered
	if(!(clazz->status & CLASS_STATUS_NUMBERED)) NumberClass(env, clazz);

	// Now check, if superclasses need to be initialized:
	if(clazz->superClass) {
		superClass = (struct ClassInfo *)GetHeapAddress(*vm, clazz->superClass);
		if(!(superClass->status & CLASS_STATUS_INITIALIZED)) InitializeClass(env, clazz->superClass);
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

				case CONSTPOOL_TYPE_STRING:
					// COME BACK !!!!
					break;
			}
		}
	}

	// CALL <clinit>

	for(i=0; i<clazz->methodCount; i++) {
		if((clazz->methods[i].flags & METHOD_FLAG_STATIC) && !strcmp(clazz->methods[i].name, "<clinit>") && !strcmp(clazz->methods[i].type, "()V")) {
			clInitMethod = (jmethodID)&clazz->methods[i];
			safeExc = (*env)->ExceptionOccurred(env);
			oldFrame = thrd->currentFrame;
			thrd->currentFrame = NULL;
		        (*env)->CallStaticVoidMethodA(env, (jclass)clHdl, clInitMethod, NULL);
			if(!safeExc && (*env)->ExceptionOccurred(env)) {
				struct ClassInfo *excCls = GetHeapAddress(*vm, (*env)->GetObjectClass(env, (*env)->ExceptionOccurred(env)));
				Printf("JAmiga: %s in static initializer of %s\n", excCls ? (char *)excCls->className : "exception", clazz->className);
			}
			if(!safeExc)
				(*env)->ExceptionClear(env);
			else
				(*env)->Throw(env, safeExc);

			thrd->currentFrame = oldFrame;
			break;
		}
	}

        JAmigaLock(&(clazz->object.lock));
        clazz->status &= ~CLASS_STATUS_ININITIALIZER;
        clazz->status |= CLASS_STATUS_INITIALIZED;
        clazz->initializerTask = NULL;
        JAmigaNotifyAll(&(clazz->object.lock));
        JAmigaUnlock(&(clazz->object.lock));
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




