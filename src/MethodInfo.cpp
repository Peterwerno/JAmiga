/*
 * File:    MethodInfo.cpp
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
 * MethodInfo represents the wrapper for a method declaration in the Java Class
 */

#include <string.h>

#include "MethodInfo.h"
#include "Exceptions.h"
#include "StringRepository.h"
#include "Stack.h"
#include "AmigaSpec.h"
#include "JAmiga.h"

// Create a new instance of MethodInfo

MethodInfo::MethodInfo(JavaStream *streamLoader, ConstPoolItem **iConstPool, int iConstPoolCount, Java *iParent) : FieldInfo(streamLoader, iConstPool, iConstPoolCount, iParent) {
	refClassName = globalStringRepository->addString("<classname>");
	refPrimitive = globalStringRepository->addString("<primitive>");

	paramCount = getParamCount();
	codeAttribute = getCode();
}

// Remove MethodInfo from memory

MethodInfo::~MethodInfo() {
    // Don't do nothing (yet) !!!
}

// isSynchronized: returns true, if this method is flagged as "synchronized"

int MethodInfo::isSynchronized() {
    return (accessFlags & JAVA_FLAG_SYNCHRONIZED)?1:0;
}

// isNative: returns true, if this method is flagges as "native"

int MethodInfo::isNative() {
    return (accessFlags & JAVA_FLAG_NATIVE)?1:0;
}

// isAbstract: returns true, if this method is flagged as "abstract"

int MethodInfo::isAbstract() {
    return (accessFlags & JAVA_FLAG_ABSTRACT)?1:0;
}

// isStrict: returns true, if this method is flagged as "strict"

int MethodInfo::isStrict() {
    return (accessFlags & JAVA_FLAG_STRICT)?1:0;
}

// registerName: registers the method-name (including descriptor) with the string repository

void MethodInfo::registerName() {
    if(!specifierID) {
        char *string = new char[strlen(getName()) + strlen(getDescriptor()) + 1];
        if(!string) {
            errorCode = ERR_OUT_OF_MEMORY;
            return;
        }

        strcpy(string, getName());
        strcat(string, getDescriptor());

        specifierID = globalStringRepository->addString(string);

        delete[] string;
    }
}

// getMethodNum: returns the specifier ID for this method

int MethodInfo::getMethodNum() {
    return specifierID;
}

// getParamCount: returns the number of parameters that this method expects

int MethodInfo::getParamCount() {
    int paramCnt = 0;
    char *descriptor = getDescriptor();

	 if(!descriptor) return 0;

    while(*descriptor) {
        switch(*descriptor) {
            case 'B':	// BYTE
            case 'C':	// CHAR
            case 'F':	// FLOAT
            case 'I':	// INT
            case 'S':	// SHORT
            case 'Z':	// BOOLEAN
                paramCnt++;
                descriptor++;
                break;

            case 'D':	// DOUBLE
            case 'J':	// LONG
                paramCnt +=2;
                descriptor++;
                break;

            case 'L':	// CLASS REFERENCE
                paramCnt++;
                while(*descriptor && (*descriptor != ';')) descriptor++;
                if(*descriptor == ';') descriptor++;
                break;

            case '[':	// ARRAY
                paramCnt++;
                while(*descriptor == '[') descriptor++;
                switch(*descriptor) {
                    case 'B':
                    case 'C':
                    case 'D':
                    case 'F':
                    case 'I':
                    case 'J':
                    case 'S':
                    case 'Z':
                        descriptor++;
                        break;

                    case 'L':
                        while(*descriptor && (*descriptor != ';')) descriptor++;
                        if(*descriptor == ';') descriptor++;
                }
                break;

            case ')':	// End
                while(*descriptor) descriptor++;
                break;

            default:
                descriptor++;
                break;
        }
    }

    return paramCnt;
}

int MethodInfo::getReturnSize() {
	char *descriptor = getDescriptor();

	if(!descriptor) return 0;

	while(*descriptor && (*descriptor != ')')) descriptor++;
	if(*descriptor) {
		descriptor++;
		switch(*descriptor) {
			case 'V':
				return 0;

			case 'Z':
			case 'B':
			case 'C':
			case 'S':
			case 'I':
			case '[':
			case 'L':
				return 1;

			case 'J':
			case 'D':
				return 2;

			default:
				// This is actually an error COME BACK !!!! (????)
				return 0;
		}
	}
        return 0;
}

// getParamCountReal: returns the REAL number of Parameters
// (not counting longs or doubles twice !!!!)

int MethodInfo::getParamCountReal() {
    int paramCnt = 0;
    char *descriptor = getDescriptor();

	 if(!descriptor) return 0;

    while(*descriptor) {
        switch(*descriptor) {
            case 'B':	// BYTE
            case 'C':	// CHAR
            case 'F':	// FLOAT
            case 'I':	// INT
            case 'S':	// SHORT
            case 'Z':	// BOOLEAN
                paramCnt++;
                descriptor++;
                break;

            case 'D':	// DOUBLE
            case 'J':	// LONG
                paramCnt ++;
                descriptor++;
                break;

            case 'L':	// CLASS REFERENCE
                paramCnt++;
                while(*descriptor && (*descriptor != ';')) descriptor++;
                if(*descriptor == ';') descriptor++;
                break;

            case '[':	// ARRAY
                paramCnt++;
                while(*descriptor == '[') descriptor++;
                switch(*descriptor) {
                    case 'B':
                    case 'C':
                    case 'D':
                    case 'F':
                    case 'I':
                    case 'J':
                    case 'S':
                    case 'Z':
                        descriptor++;
                        break;

                    case 'L':
                        while(*descriptor && (*descriptor != ';')) descriptor++;
                        if(*descriptor == ';') descriptor++;
                }
                break;

            case ')':	// End
                while(*descriptor) descriptor++;
                break;

            default:
                descriptor++;
                break;
        }
    }

    return paramCnt;
}

// getParamClass: returns a class-object-reference for the nth parameter

unsigned long MethodInfo::getParamClass(int paramNum) {
    int paramCnt = 0;
    char *descriptor = getDescriptor();
    Java *vmClass = globalClassStack->loadClass("java/lang/VMClass");
    Java *rlClass = globalClassStack->loadClass("java/lang/Class");

    descriptor++;
    while(*descriptor) {
        if(paramCnt == paramNum) {
            char *className = NULL;
            int primitive = 0;
            switch(*descriptor) {
                case 'B':	// BYTE
                    className = "byte";
                    primitive=1;
                    break;
                case 'C':	// CHAR
                    className = "char";
                    primitive=1;
                    break;
                case 'F':	// FLOAT
                    className = "float";
                    primitive=1;
                    break;
                case 'I':	// INT
                    className = "integer";
                    primitive=1;
                    break;
                case 'S':	// SHORT
                    className = "short";
                    primitive=1;
                    break;
                case 'Z':	// BOOLEAN
                    className = "boolean";
                    primitive=1;
                    break;
                case 'D':	// DOUBLE
                    className = "double";
                    primitive=1;
                    break;
                case 'J':	// LONG
                    className = "long";
                    primitive=1;
                    break;
                case 'L':	// Class
                    className = descriptor;
                    primitive=0;
                    break;
                case '[':	// ARRAY
                    return JAVA_NULL;
            }

            if(primitive) {
                unsigned long vmClassRef = vmClass->instantiate();
                unsigned long classHashRef = rlClass->instantiate();
                ObjectInfo *vmClassInf = globalObjectStack->getObjectInfo(vmClassRef);
                if(!vmClassInf) return JAVA_NULL;
                ObjectField *field = vmClassInf->addField(refClassName, "I");
                if(field) field->setLong((unsigned long)className);
                field = vmClassInf->addField(refPrimitive, "I");
                if(field) field->setLong(primitive);
                unsigned long *threadSignal = new unsigned long;
                if(!threadSignal) return JAVA_NULL;
                *threadSignal = THREAD_SIGNAL_NONE;
                Frame *myFrame = globalFrameStack->getNewFrame(100, 100, NULL, JAVA_NULL, NULL, 0L, threadSignal); // COME BACK !!!!
                if(!myFrame) { delete threadSignal; return JAVA_NULL; }
                myFrame->push(vmClassRef);
                myFrame->push(JAVA_NULL);
                vmClass->runMethod("<init>(Lgnu/classpath/RawData;)V", myFrame);

                myFrame->push(classHashRef);
                myFrame->push(vmClassRef);
                rlClass->runMethod("<init>(Ljava/lang/VMClass;)V", myFrame);
                globalFrameStack->removeFrame(myFrame);
                delete threadSignal;
                return classHashRef;
            }
            else {
                descriptor++;
                char *helper = new char[strlen(descriptor)+1];
                if(!helper) return JAVA_NULL;
                for(unsigned int pos=0; pos<strlen(descriptor); pos++) {
                    helper[pos] = descriptor[pos];
                    if(helper[pos]==';') {
                        helper[pos] = 0;
                        break;
                    }
                }
                unsigned long retVal = JAVA_NULL;
                Java *clPar = globalClassStack->loadClass(helper);
                if(clPar) retVal = clPar->getClassObject();
                delete[] helper;
                return retVal;
            }
        }
        switch(*descriptor) {
            case 'B':	// BYTE
            case 'C':	// CHAR
            case 'F':	// FLOAT
            case 'I':	// INT
            case 'S':	// SHORT
            case 'Z':	// BOOLEAN
                paramCnt++;
                descriptor++;
                break;

            case 'D':	// DOUBLE
            case 'J':	// LONG
                paramCnt ++;
                descriptor++;
                break;

            case 'L':	// CLASS REFERENCE
                paramCnt++;
                while(*descriptor && (*descriptor != ';')) descriptor++;
                if(*descriptor == ';') descriptor++;
                break;

            case '[':	// ARRAY
                paramCnt++;
                while(*descriptor == '[') descriptor++;
                switch(*descriptor) {
                    case 'B':
                    case 'C':
                    case 'D':
                    case 'F':
                    case 'I':
                    case 'J':
                    case 'S':
                    case 'Z':
                        descriptor++;
                        break;

                    case 'L':
                        while(*descriptor && (*descriptor != ';')) descriptor++;
                        if(*descriptor == ';') descriptor++;
                }
                break;

            case ')':	// End
                while(*descriptor) descriptor++;
                break;

            default:
                descriptor++;
                break;
        }
    }

    return paramCnt;
	return JAVA_NULL;
}

// run: runs the method

unsigned long MethodInfo::run(Frame *callerFrame) {
    if(isNative()) {
        printf("ATTENTION!! Native Method called\n");
        Java *clRef = globalClassStack->loadClass("java/lang/NoSuchMethodError");
        if(!clRef) return JAVA_NULL;
        unsigned long exc = clRef->instantiate();
        callerFrame->push(exc);
        clRef->runMethod("<init>()V", callerFrame);
        return exc;
    }

    CodeAttribute *code = codeAttribute; //getCode();
    if(!code) return 0L;

    Frame *methodFrame = globalFrameStack->getNewFrame(code->getMaxLocals()+100, code->getMaxStack()+100, callerFrame, callerFrame->getThreadHash(), parent, specifierID, callerFrame->threadSignal);
    if(!methodFrame) return JAVA_NULL;

    int i;

    // Copy parameters from callerFrame to methodFrame:
    int paramCnt = paramCount;
/*    char *descriptor = getDescriptor();

    while(*descriptor) {
        switch(*descriptor) {
            case 'B':	// BYTE
            case 'C':	// CHAR
            case 'F':	// FLOAT
            case 'I':	// INT
            case 'S':	// SHORT
            case 'Z':	// BOOLEAN
                paramCnt++;
                descriptor++;
                break;

            case 'D':	// DOUBLE
            case 'J':	// LONG
                paramCnt +=2;
                descriptor++;
                break;

            case 'L':	// CLASS REFERENCE
                paramCnt++;
                while(*descriptor && (*descriptor != ';')) descriptor++;
                if(*descriptor == ';') descriptor++;
                break;

            case '[':	// ARRAY
                paramCnt++;
                while(*descriptor == '[') descriptor++;
                switch(*descriptor) {
                    case 'B':
                    case 'C':
                    case 'D':
                    case 'F':
                    case 'I':
                    case 'J':
                    case 'S':
                    case 'Z':
                        descriptor++;
                        break;

                    case 'L':
                        while(*descriptor && (*descriptor != ';')) descriptor++;
                        if(*descriptor == ';') descriptor++;
                }
                break;

            case ')':	// End
                while(*descriptor) descriptor++;
                break;

            default:
                descriptor++;
                break;
        }
    }*/

    if(!isStatic()) paramCnt++;

    for(i=paramCnt-1; i>=0; i--) {
        methodFrame->set(i, callerFrame->pop());
    }
    // check for monitoring...

    ObjectInfo *monitorObj = NULL;
    if(isSynchronized()) {
        if(isStatic())
            monitorObj = globalObjectStack->getObjectInfo(parent->getClassObject());
        else
            monitorObj = globalObjectStack->getObjectInfo(methodFrame->get(0));
    }

    if(monitorObj) monitorObj->monitor->monitorEnter(callerFrame->getThreadHash());
    unsigned long retVal = code->run(methodFrame);
    if(monitorObj) monitorObj->monitor->monitorExit(callerFrame->getThreadHash());

    globalFrameStack->removeFrame(methodFrame);
    return retVal;
}

// getCode: returns the CodeAttribute handler

CodeAttribute *MethodInfo::getCode() {
    for(int i=0; i<attributesCount; i++) {
        if(attributes[i]->isCode())
            return attributes[i]->getCodeAttribute();
    }
    return NULL;
}


