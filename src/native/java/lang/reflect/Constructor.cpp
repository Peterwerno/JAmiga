/*
 * File:    native/java/lang/reflect/Constructor.cpp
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
 */


/*
 * Implementation of the native methods of the Constructor-class
 */

#include "Constructor.h"
#include "StringRepository.h"
#include "AmigaSpec.h"
#include "Stack.h"

JConstructor::JConstructor() : Java() {
	load("java/lang/reflect/Constructor.class");

	ref_getModifiers = globalStringRepository->addString("getModifiers()I");
	ref_constructNativeALLI = globalStringRepository->addString("constructNative([Ljava/lang/Object;Ljava/lang/Class;I)Ljava/lang/Object;");

	refMethodNum      = globalStringRepository->addString("slot");
	refClassHandler   = globalStringRepository->addString("clazz");
	refClassHandlerVM = globalStringRepository->addString("<classhandler>");
	refSize           = globalStringRepository->addString("<size>");
	refContent        = globalStringRepository->addString("<content>");
}

JConstructor::~JConstructor() {
	// Do nothing
}

unsigned long JConstructor::runMethod(int methodNum, Frame *callerFrame) {
	if(!(status & JAVA_STATUS_INITIALIZED)) initialize();
#ifdef JDEBUG
	if(debug) {
		D( kprintf("Running JConstructor::%s\n", methodName) );
	}
#endif

	if(methodNum == ref_getModifiers) return j_getModifiers(callerFrame);
	if(methodNum == ref_constructNativeALLI) return j_constructNativeALLI(callerFrame);
	return Java::runMethod(methodNum, callerFrame);
}

unsigned long JConstructor::j_getModifiers(Frame *callerFrame) {
	unsigned long me = callerFrame->pop();
	ObjectInfo *objInf = globalObjectStack->getObjectInfo(me);
	if(!objInf) return newException("java/lang/NullPointerException", callerFrame);
	ObjectField *field = objInf->getField(refMethodNum);
	if(!field) return newException("java/lang/NullPointerException", callerFrame);
	signed long methodNum = field->getLong();
	field = objInf->getField(refClassHandler);
	if(!field) return newException("java/lang/NullPointerException", callerFrame);
	unsigned long classHash = field->getLong();

	ObjectInfo *clInf = globalObjectStack->getObjectInfo(classHash);
	if(!clInf) return newException("java/lang/NullPointerException", callerFrame);
	field = clInf->getField(refClassHandlerVM);
	if(!field) return newException("java/lang/NullPointerException", callerFrame);
	Java *hdl = (Java *)field->getLong();
//	Java *hdl = clInf->getClassHandler();
	if(!hdl) return newException("java/lang/NullPointerException", callerFrame);

	int methodTtl = hdl->getMethodCount();
	int found = 0;
	for(int i=0; i<methodTtl; i++) {
		MethodInfo *mi = hdl->getMethodInfo(i);
		if(mi && (mi->getMethodNum() == methodNum)) {
			found = 1;
			callerFrame->push(mi->getAccessFlags());
			break;
		}
	}

	if(!found) callerFrame->push(0L);
	return 0L;
}

unsigned long JConstructor::j_constructNativeALLI(Frame *callerFrame) {
	unsigned long slot  = callerFrame->pop();
	unsigned long clRef = callerFrame->pop();
	unsigned long arrRef= callerFrame->pop();
	/*unsigned long me    =*/ callerFrame->pop();

	// For the time being, only accept for Constructors with no Parameters.
	// COME BACK !!!!

	ObjectInfo *clInf = globalObjectStack->getObjectInfo(clRef);
	ObjectInfo *arrInf= globalObjectStack->getObjectInfo(arrRef);
	if(!clInf) return newException("java/lang/NullPointerException", callerFrame);
	ObjectField *field = clInf->getField(refClassHandlerVM);
	if(!field) return newException("java/lang/NullPointerException", callerFrame);
	Java *clHdl = (Java *)field->getLong();
	if(!clHdl) return newException("java/lang/NullPointerException", callerFrame);
	signed long size=0;
	unsigned long *content = NULL;
	if(arrInf) {
		field = arrInf->getField(refSize);
		if(!field) return newException("java/lang/NullPointerException", callerFrame);
		size = field->getLong();
		field = arrInf->getField(refContent);
		if(!field) return newException("java/lang/NullPointerException", callerFrame);
		content = (unsigned long *)field->getGeneric();
	}

	unsigned long retVal = clHdl->instantiate();
	callerFrame->push(retVal);
	for(int i=0; i<size; i++)
		callerFrame->push(content[i]);

	unsigned long exc = clHdl->runMethod(slot, callerFrame);
	if(exc != 0L) return exc;

	callerFrame->push(retVal);
	return 0L;
}
