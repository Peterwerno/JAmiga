/*
 * File:    native/java/lang/VMClass.cpp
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
 * Implementation of the native VMClass
 */

#include <string.h>

#include "VMClass.h"
#include "StringRepository.h"
#include "Stack.h"
#include "VMString.h"
#include "AmigaSpec.h"

#include "native/java/lang/reflect/Constructor.h"
#include "native/java/lang/reflect.h"

#ifdef __AMIGA__
#include <proto/exec.h>
#include <proto/dos.h>
//#include <clib/exec_protos.h>
//#include <clib/dos_protos.h>
#endif

// Create a new instance of VMClass

JVMClass::JVMClass() : Java() {
    load("java/lang/VMClass.class");

    ref_isInitialized = globalStringRepository->addString("isInitialized()Z");
    ref_setInitialized = globalStringRepository->addString("setInitialized()V");
    ref_step7 = globalStringRepository->addString("step7()V");
    ref_step8 = globalStringRepository->addString("step8()V");
    ref_isInstanceL = globalStringRepository->addString("isInstance(Ljava/lang/Object;)Z");
    ref_isAssignableFromL = globalStringRepository->addString("isAssignableFrom(Ljava/lang/Class;)Z");
    ref_isInterface = globalStringRepository->addString("isInterface()Z");
    ref_isPrimitive = globalStringRepository->addString("isPrimitive()Z");
    ref_getName = globalStringRepository->addString("getName()Ljava/lang/String;");
    ref_getSuperclass = globalStringRepository->addString("getSuperclass()Ljava/lang/Class;");
    ref_getInterfaces = globalStringRepository->addString("getInterfaces()[Ljava/lang/Class;");
    ref_getComponentType = globalStringRepository->addString("getComponentType()Ljava/lang/Class;");
    ref_getModifiers = globalStringRepository->addString("getModifiers()I");
    ref_getDeclaringClass = globalStringRepository->addString("getDeclaringClass()Ljava/lang/Class;");
    ref_getDeclaredClassesZ = globalStringRepository->addString("getDeclaredClasses(Z)[Ljava/lang/Class;");
    ref_getDeclaredFieldsZ = globalStringRepository->addString("getDeclaredFields(Z)[Ljava/lang/reflect/Field;");
    ref_getDeclaredMethodsZ = globalStringRepository->addString("getDeclaredMethods(Z)[Ljava/lang/reflect/Method;");
    ref_getDeclaredConstructorsZ = globalStringRepository->addString("getDeclaredConstructors(Z)[Ljava/lang/reflect/Constructor;");
    ref_getClassLoader = globalStringRepository->addString("getClassLoader()Ljava/lang/ClassLoader");
    ref_forNameL = globalStringRepository->addString("forName(Ljava/lang/String;)Ljava/lang/Class;");
    ref_isArray = globalStringRepository->addString("isArray()I");
    ref_initialize = globalStringRepository->addString("initialize()V");
    ref_loadArrayClassLL = globalStringRepository->addString("loadArrayClass(Ljava/lang/String;Ljava/lang/ClassLoader;)Ljava/lang/String;");
    ref_throwExceptionL = globalStringRepository->addString("throwException(Ljava/lang/Throwable)V");

    refClassName    = globalStringRepository->addString("<classname>");
    refClassHandler = globalStringRepository->addString("<classhandler>");
    refPrimitive    = globalStringRepository->addString("<primitive>");
    refLength       = globalStringRepository->addString("<length>");
    refContent      = globalStringRepository->addString("<content>");
    refType         = globalStringRepository->addString("<type>");
    refParameterTypes = globalStringRepository->addString("parameterTypes");
    refExceptionTypes = globalStringRepository->addString("exceptionTypes");
}

// Remove JVMClass object from memory

JVMClass::~JVMClass() {
    // Do nothing (for now)
}

// addObjectFields: adds the native fields <classname> and <classhandler>

void JVMClass::addObjectFields(ObjectInfo *objInstance) {
    objInstance->addField(refClassName, "G");
    objInstance->addField(refClassHandler, "G");

    Java::addObjectFields(objInstance);
}

// runMethod: runs one of the native methods

unsigned long JVMClass::runMethod(int methodNum, Frame *callerFrame) {
    if(!(status & JAVA_STATUS_INITIALIZED)) initialize();

    if(methodNum == ref_isInitialized) return j_isInitialized(callerFrame);
    if(methodNum == ref_setInitialized) return j_setInitialized(callerFrame);
    if(methodNum == ref_step7) return j_step7(callerFrame);
    if(methodNum == ref_step8) return j_step8(callerFrame);
    if(methodNum == ref_isInstanceL) return j_isInstanceL(callerFrame);
    if(methodNum == ref_isAssignableFromL) return j_isAssignableFromL(callerFrame);
    if(methodNum == ref_isInterface) return j_isInterface(callerFrame);
    if(methodNum == ref_isPrimitive) return j_isPrimitive(callerFrame);
    if(methodNum == ref_getName) return j_getName(callerFrame);
    if(methodNum == ref_getSuperclass) return j_getSuperclass(callerFrame);
    if(methodNum == ref_getInterfaces) return j_getInterfaces(callerFrame);
    if(methodNum == ref_getComponentType) return j_getComponentType(callerFrame);
    if(methodNum == ref_getModifiers) return j_getModifiers(callerFrame);
    if(methodNum == ref_getDeclaringClass) return j_getDeclaringClass(callerFrame);
    if(methodNum == ref_getDeclaredClassesZ) return j_getDeclaredClassesZ(callerFrame);
    if(methodNum == ref_getDeclaredFieldsZ) return j_getDeclaredFieldsZ(callerFrame);
    if(methodNum == ref_getDeclaredMethodsZ) return j_getDeclaredMethodsZ(callerFrame);
    if(methodNum == ref_getDeclaredConstructorsZ) return j_getDeclaredConstructorsZ(callerFrame);
    if(methodNum == ref_getClassLoader) return j_getClassLoader(callerFrame);
    if(methodNum == ref_forNameL) return j_forNameL(callerFrame);
    if(methodNum == ref_isArray) return j_isArray(callerFrame);
    if(methodNum == ref_initialize) return j_initialize(callerFrame);
    if(methodNum == ref_loadArrayClassLL) return j_loadArrayClassLL(callerFrame);
    if(methodNum == ref_throwExceptionL) return j_throwExceptionL(callerFrame);
    return Java::runMethod(methodNum, callerFrame);
}

// j_isInitialized: steps to initialize class

unsigned long JVMClass::j_isInitialized(Frame *callerFrame) {
    callerFrame->pop();	// get the class-object off the stack
    if(status & JAVA_STATUS_INITIALIZED)
        callerFrame->push(1L);
    else
        callerFrame->push(0L);
    return 0L;
}

// j_setInitialized: steps to initialize class

unsigned long JVMClass::j_setInitialized(Frame *callerFrame) {
    // This is completely useless, because when it gets here,
    // class IS already initialized!

    callerFrame->pop();	// get class-object off the stack
    return 0L;
}

// j_step7: steps to initialize class

unsigned long JVMClass::j_step7(Frame *callerFrame) {
    // Do nothing
    callerFrame->pop();	// get class-object off the stack
    return 0L;
}

// j_step8: steps to initialize class

unsigned long JVMClass::j_step8(Frame *callerFrame) {
    // Do nothing
    callerFrame->pop();	// get class-object off stack
    return 0L;
}

// j_isInstanceL: checks, if the given object is an instance of this clas

unsigned long JVMClass::j_isInstanceL(Frame *callerFrame) {
    unsigned long objRef = callerFrame->pop();
    unsigned long me     = callerFrame->pop();

    ObjectInfo *objInf = globalObjectStack->getObjectInfo(objRef);
    ObjectInfo *meInf  = globalObjectStack->getObjectInfo(me);

    if(!objInf || !meInf) return newException("java/lang/NullPointerException", callerFrame);

    ObjectField *field = meInf->getField(refClassHandler);
    if(!field) return newException("java/lang/NullPointerException", callerFrame);

    Java *meCls = (Java *)field->getLong();

    callerFrame->push(meCls->instanceOf(objInf->getClassHandler()));

    return 0L;
}

// j_isAssignableFromL: returns, if a given class can be casted in this class

unsigned long JVMClass::j_isAssignableFromL(Frame *callerFrame) {
    unsigned long clsRef = callerFrame->pop();
    unsigned long me     = callerFrame->pop();

    ObjectInfo *objInf = globalObjectStack->getObjectInfo(clsRef);
    ObjectInfo *meInf  = globalObjectStack->getObjectInfo(me);

    if(!objInf || !meInf) return newException("java/lang/NullPointerException", callerFrame);

    ObjectField *field = meInf->getField(refClassHandler);
    if(!field) return newException("java/lang/NullPointerException", callerFrame);

    Java *meCls = (Java *)field->getLong();

    callerFrame->push(meCls->checkCast(objInf->getClassHandler()));

    return 0L;
}

// j_isInterface: returns, if this class is an interface

unsigned long JVMClass::j_isInterface(Frame *callerFrame) {
    unsigned long me = callerFrame->pop();
    ObjectInfo *objInf = globalObjectStack->getObjectInfo(me);
    if(!objInf) return newException("java/lang/NullPointerException", callerFrame);
    ObjectField *field = objInf->getField(refClassHandler);
    if(!field) return newException("java/lang/NullPointerException", callerFrame);
    Java *clRef = (Java *)field->getLong();
    callerFrame->push(clRef->isInterface());
    return 0L;
}

// j_isPrimitive: returns, if this class is a primitive class

unsigned long JVMClass::j_isPrimitive(Frame *callerFrame) {
    unsigned long me = callerFrame->pop();
    ObjectInfo *objInf = globalObjectStack->getObjectInfo(me);
    if(!objInf) return newException("java/lang/NullPointerException", callerFrame);
    ObjectField *field = objInf->getField(refPrimitive);
    unsigned long prim = 0L;
    if(field) prim = field->getLong();
    callerFrame->push(prim);
    return 0L;
}

// j_getName: returns the classname

unsigned long JVMClass::j_getName(Frame *callerFrame) {
    unsigned long me = callerFrame->pop();
    ObjectInfo *objInf = globalObjectStack->getObjectInfo(me);
    if(!objInf) return newException("java/lang/NullPointerException", callerFrame);
    ObjectField *field = objInf->getField(refClassName);
    if(!field) return newException("java/lang/NullPointerException", callerFrame);
    JString *strCl = (JString *)globalClassStack->loadClass("java/lang/String");
    unsigned long strRef = strCl->instantiate();
    strCl->initStringFromCString(strRef, (char *)field->getLong());
    callerFrame->push(strRef);
    callerFrame->push('/');
    callerFrame->push('.');
    return strCl->runMethod(globalStringRepository->addString("replace(CC)Ljava/lang/String;"), callerFrame);
}

// j_getSuperclass: returns the classes' superclass

unsigned long JVMClass::j_getSuperclass(Frame *callerFrame) {
    unsigned long me = callerFrame->pop();
    ObjectInfo *objInf = globalObjectStack->getObjectInfo(me);
    if(!objInf) return newException("java/lang/NullPointerException", callerFrame);
    ObjectField *field = objInf->getField(refClassHandler);
    if(!field) return newException("java/lang/NullPointerException", callerFrame);
    Java *clRef = (Java *)field->getLong();
    Java *supCl = globalClassStack->loadClass(clRef->getSuperClass());
    if(!supCl) return newException("java/lang/NullPointerException", callerFrame);
    callerFrame->push(supCl->getClassObject());
    return 0L;
}

// j_getInterfaces: returns an array of all interfaces

unsigned long JVMClass::j_getInterfaces(Frame *callerFrame) {
	unsigned long me = callerFrame->pop();
	ObjectInfo *objInf = globalObjectStack->getObjectInfo(me);
	if(!objInf) return newException("java/lang/NullPointerException", callerFrame);
	ObjectField *field = objInf->getField(refClassHandler);
	if(!field) return newException("java/lang/NullPointerException", callerFrame);
	Java *clRef = (Java *)field->getLong();
	int interfCnt = clRef->getInterfaceCount();
	JArray *arrCl = (JArray *)globalClassStack->loadClass("java/lang/reflect/Array");
	unsigned long arrRef = arrCl->aCreate("Ljava/lang/Class;", interfCnt);
	ObjectInfo *arrInf = globalObjectStack->getObjectInfo(arrRef);
	field = arrInf->getField(refContent);
	unsigned long *content = (unsigned long *)field->getGeneric();
	if(!content) return newException("java/lang/NullPointerException", callerFrame);

	for(int i=0; i<interfCnt; i++) {
		content[i] = JAVA_NULL;
		char *interfName = clRef->getInterfaceName(i);
		Java *intCl = globalClassStack->loadClass(interfName);
		if(intCl) content[i] = intCl->getClassObject();
	}

	callerFrame->push(arrRef);
	return 0L;
}

// j_getComponentType: if array, return component Type

unsigned long JVMClass::j_getComponentType(Frame *callerFrame) {
	// COME BACK !!!!
	callerFrame->pop();	// Remove "me" from stack
	callerFrame->push(JAVA_NULL);
	return 0L;
}

// j_getModifiers: retursn the modifiers (accessFlag)

unsigned long JVMClass::j_getModifiers(Frame *callerFrame) {
    unsigned long me = callerFrame->pop();
    ObjectInfo *objInf = globalObjectStack->getObjectInfo(me);
    if(!objInf) return newException("java/lang/NullPointerException", callerFrame);
    ObjectField *field = objInf->getField(refClassHandler);
    if(!field) return newException("java/lang/NullPointerException", callerFrame);
    Java *clRef = (Java *)field->getLong();
    printf("Now getting Modifiers. Result is: %i\n", (int)clRef->getFlags());
    callerFrame->push(clRef->getFlags());
    return 0L;
}

// j_getDeclaringClass: returns the declaring class (for inner classes)

unsigned long JVMClass::j_getDeclaringClass(Frame *callerFrame) {
    // COME BACK !!!!
    callerFrame->pop();	// get "me" off the stack
    callerFrame->push(JAVA_NULL);
    return 0L;
}

// j_getDeclaredClassesZ: returns all (inner) classes that are declared in this class

unsigned long JVMClass::j_getDeclaredClassesZ(Frame *callerFrame) {
    // COME BACK !!!!
    callerFrame->pop();	// get bool off the stack
    callerFrame->pop();	// get "me" off the stack
    callerFrame->push(JAVA_NULL);
    return 0L;
}

// j_getDeclaredFieldsZ: returns all fields of this class

unsigned long JVMClass::j_getDeclaredFieldsZ(Frame *callerFrame) {
    // COME BACK !!!!
    callerFrame->pop();	// get bool off the stack
    callerFrame->pop();	// get "me" off the stack
    callerFrame->push(JAVA_NULL);
    return 0L;
}

// j_getDeclaredMethodsZ: returns all methods of this class

unsigned long JVMClass::j_getDeclaredMethodsZ(Frame *callerFrame) {
    // COME BACK !!!!
    callerFrame->pop();	// get bool off the stack
    callerFrame->pop();	// get "me" off the stack
    callerFrame->push(JAVA_NULL);
    return 0L;
}

// j_getDeclaredConstructorsZ: returns all constructors of this class

unsigned long JVMClass::j_getDeclaredConstructorsZ(Frame *callerFrame) {
	unsigned long boolVal = callerFrame->pop();
	unsigned long me = callerFrame->pop();
	int i;

	ObjectInfo *objInf = globalObjectStack->getObjectInfo(me);
	if(!objInf) return newException("java/lang/NullPointerException", callerFrame);
	ObjectField *field = objInf->getField(refClassHandler);
	if(!field) return newException("java/lang/NullPointerException", callerFrame);
	Java *clRef = (Java *)field->getLong();

	// Count constructors first
	int methodTtl = clRef->getMethodCount();
	int constCount = 0;
	for(i=0; i<methodTtl; i++) {
		MethodInfo *mi = clRef->getMethodInfo(i);
		if(mi) {
			if(!boolVal || mi->isPublic()) {
				char *fName = globalStringRepository->getEntry(mi->getMethodNum())->getCString();
				if(fName && (strlen(fName)>5)) {
					if((fName[0] == '<') && (fName[1] == 'i') && (fName[2] == 'n') &&
					   (fName[3] == 'i') && (fName[4] == 't') && (fName[5] == '>')) {
						constCount++;
					}
				}
			}
		}
	}

	JArray *arrCl = (JArray *)globalClassStack->loadClass("java/lang/reflect/Array");
	Java *conCl = globalClassStack->loadClass("java/lang/reflect/Constructor");
	unsigned long arrRef = arrCl->aCreate("Ljava/lang/reflect/Constructor;", constCount);
	ObjectInfo *arrInf = globalObjectStack->getObjectInfo(arrRef);
	field = arrInf->getField(refContent);
	unsigned long *content = (unsigned long *)field->getGeneric();

	int pos = 0;
	for(i=0; i<methodTtl; i++) {
		MethodInfo *mi = clRef->getMethodInfo(i);
		if(mi) {
			if(!boolVal || mi->isPublic()) {
				char *fName = globalStringRepository->getEntry(mi->getMethodNum())->getCString();
				if(fName && (strlen(fName)>5)) {
					if((fName[0] == '<') && (fName[1] == 'i') && (fName[2] == 'n') &&
					   (fName[3] == 'i') && (fName[4] == 't') && (fName[5] == '>')) {
						content[pos] = conCl->instantiate();

						callerFrame->push(content[pos]);
						callerFrame->push(me);
						callerFrame->push((unsigned long)mi->getMethodNum());

						conCl->runMethod("<init>(Ljava/lang/Class;I)V", callerFrame);

						ObjectInfo *constInf = globalObjectStack->getObjectInfo(content[pos]);

						// Now setting <parameters> array
						int paramCount = mi->getParamCountReal();

						unsigned long parmArrRef = arrCl->aCreate("Ljava/lang/Class;", paramCount);
						ObjectInfo *parmArrInf = globalObjectStack->getObjectInfo(parmArrRef);
						ObjectField *parmArrFld = parmArrInf->getField(refContent);
						unsigned long *parContent = (unsigned long *)parmArrFld->getGeneric();

						for(int parm=0; parm<paramCount; parm++) {
							parContent[parm] = mi->getParamClass(parm);
						}
						parmArrFld = constInf->getField(refParameterTypes);
						if(parmArrFld) parmArrFld->setLong(parmArrRef);

						// Now setting <exceptions> array

						pos++;
					}
				}
			}
		}
	}

	callerFrame->push(arrRef);
	return 0L;
}

// j_getClassLoader: returns the class's classloader

unsigned long JVMClass::j_getClassLoader(Frame *callerFrame) {
    // COME BACK !!!!
    callerFrame->pop();	// get "me" off the stack
    callerFrame->push(JAVA_NULL);
    return 0L;
}

// j_forNameL: loads a class and returns the appropriate class-object

unsigned long JVMClass::j_forNameL(Frame *callerFrame) {
	// static method
	unsigned long strRef = callerFrame->pop();
	signed long strLength = 0L;
	unsigned short *strContent = NULL;

	ObjectInfo *objInf = globalObjectStack->getObjectInfo(strRef);
	if(!objInf) return newException("java/lang/NullPointerException", callerFrame);
	ObjectField *field = objInf->getField(refLength);
	if(!field) return newException("java/lang/NullPointerException", callerFrame);
	strLength = field->getLong();
	field = objInf->getField(refContent);
	if(!field) return newException("java/lang/NullPointerException", callerFrame);
	strContent = (unsigned short *)field->getGeneric();

	// Transfer Class-Name to C-String!
	// COME BACK !!!! (replace this with UTF-8.- Encoding later

	char *buffer = new char[strLength+7];
	char *cString = NULL;
	for(int i=0; i<strLength; i++) buffer[i] = strContent[i];
	buffer[strLength] = 0;

	if(*buffer == '[') {
		// COME BACK !!!!
		delete buffer;
		return newException("java/lang/NoClassDefFoundError", callerFrame);
	}
	else {
		cString = buffer;
	}

	// Replace all .s with $:
	char *help = cString;
	while(*help) {
		if(*help == '.') *help = '$';
		help++;
	}
	help = cString;
	strcat(cString, ".class");

	// Now try
	JavaFileStream *myStream = new JavaFileStream(cString);
	while(!myStream->exists()) {
		delete myStream;
		myStream = NULL;

		if((help =strchr(help, '$'))) *help = '/';
		else break;

		myStream = new JavaFileStream(cString);
		if(!myStream) break;
	}

	if(myStream) {
		delete myStream;
		cString[strlen(cString)-6] = '\0';
		Java *clInf = globalClassStack->loadClass(cString);
		callerFrame->push(clInf->getClassObject());
		delete[] buffer;
		return 0L;
	}
	else {
		delete[] buffer;
		return newException("java/lang/NoClassDefFoundError", callerFrame);
	}
}

// j_isArray: returns, if this class is an array

unsigned long JVMClass::j_isArray(Frame *callerFrame) {
    // COME BACK !!!!
    callerFrame->pop();	// get bool off the stack
    callerFrame->pop();	// get "me" off the stack
    callerFrame->push(0L);	// say "NO" (for now)
    return 0L;
}

// j_initialize: should trigger initialization

unsigned long JVMClass::j_initialize(Frame *callerFrame) {
    // This is unneccessary, as class HAS always been initialized

    callerFrame->pop();	// get "me" off the stack
    return 0L;
}

// j_loadArrayClassLL: Dunno

unsigned long JVMClass::j_loadArrayClassLL(Frame *callerFrame) {
    // COME BACK !!!!
    callerFrame->pop();	// get ClassLoader off the stack
    callerFrame->pop();	// get String off the Stack
    callerFrame->pop();	// get "me" off the stack
    callerFrame->push(JAVA_NULL);
    return 0L;
}

// j_throwExceptionL: throw an exception

unsigned long JVMClass::j_throwExceptionL(Frame *callerFrame) {
    return callerFrame->pop();
}
