/*
 * File: VMObject.cpp
 *
 * Implementation of the native methods of
 * VMObject-class.
 *
 * Version: 1.0
 * Author: Peter Werno
 */

#include "native/java/lang/VMObject.h"

#include <string.h>
#include <clib/exec_protos.h>

JVMObject::JVMObject() {
	JavaStream *myStream = new JavaFileStream("java/lang/VMObject.class");
	load(myStream);
	delete myStream;
}

JVMObject::~JVMObject() {
	// Do nothing !!
}

unsigned long JVMObject::runMethod(char *methodName, Frame *callerFrame) {
	if(!(status & JAVA_STATUS_INITIALIZED)) initialize();
#ifdef JDEBUG
	if(debug) {
		Forbid();
		printf("Running VMObject::%s\n", methodName);
		Permit();
	}
#endif
	if(!strcmp(methodName, "clone(Ljava/lang/Cloneable;)Ljava/lang/Object;")) return j_cloneL(callerFrame);
	if(!strcmp(methodName, "notify(Ljava/lang/Object;)V")) return j_notifyL(callerFrame);
	if(!strcmp(methodName, "notifyAll(Ljava/lang/Object;)V")) return j_notifyAllL(callerFrame);
	if(!strcmp(methodName, "wait(Ljava/lang/Object;JI)V")) return j_waitLJI(callerFrame);
	return Java::runMethod(methodName, callerFrame);
}

unsigned long JVMObject::j_cloneL(Frame *callerFrame) {
	unsigned long objRef = callerFrame->pop();
	ObjectInfo *objInf = globalObjectStack->getObjectInfo(objRef);
	if(!objInf) return newException("java/lang/NullPointerException", callerFrame);
	Java *clRef = objInf->getClassHandler();
	if(!clRef) return newException("java/lang/NullPointerException", callerFrame);
	unsigned long newRef = clRef->instantiate();
	ObjectInfo *newInf = globalObjectStack->getObjectInfo(newRef);
	if(!newInf) return newException("java/lang/InstantiationException", callerFrame);

	// Copy field-content:
	int fieldCount = objInf->getFieldCount();
	for(int i=0; i<fieldCount; i++) {
		ObjectField *field = objInf->getField(i);
		if(field) {
			newInf->addField(field->getName(), field->getType());
			ObjectField *newField = newInf->getField(field->getName());
			if(newField) {
				newField->setQWord(field->getQWord());
				newField->setLong(field->getLong());
			}
		}
	}

	callerFrame->push(newRef);
	return 0L;	// COME BACK !!!!
}

unsigned long JVMObject::j_notifyL(Frame *callerFrame) {
	unsigned long objRef = callerFrame->pop();
	return 0L;	// COME BACK !!!!
}

unsigned long JVMObject::j_notifyAllL(Frame *callerFrame) {
	unsigned long objRef = callerFrame->pop();
	return 0L;	// COME BACK !!!!
}

unsigned long JVMObject::j_waitLJI(Frame *callerFrame) {
	unsigned long intVal = callerFrame->pop();
	unsigned long lnHi   = callerFrame->pop();
	unsigned long lnLo   = callerFrame->pop();
	unsigned long objRef = callerFrame->pop();
	return 0L;	// COME BACK !!!!
}