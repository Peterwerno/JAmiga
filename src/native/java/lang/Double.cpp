/*
 * File:    native/java/lang/Double.cpp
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
 * Implementation of native methods within the Double class
 */

#include <stdlib.h>

#include "native/java/lang/Double.h"
#include "native/java/lang/VMString.h"
#include "Stack.h"
#include "StringRepository.h"
#include "AmigaSpec.h"

// Create a new instance of JDouble

JDouble::JDouble() : Java() {
	load("java/lang/Double.class");

	ref_parseDoubleL = globalStringRepository->addString("parseDouble(Ljava/lang/String;)D");
	ref_toStringDZ = globalStringRepository->addString("toString(DZ)Ljava/lang/String;");
	ref_initIDs = globalStringRepository->addString("initIDs()V");

	refLength = globalStringRepository->addString("<length>");
	refContent = globalStringRepository->addString("<content>");
}

// Remove JDouble from memory

JDouble::~JDouble() {
	// Do nothing (yet)
}

// runMethod: filter calls to native methods

unsigned long JDouble::runMethod(int methodNum, Frame *callerFrame) {
	if(!(status & JAVA_STATUS_INITIALIZED)) initialize();

	if(methodNum == ref_parseDoubleL) return j_parseDoubleL(callerFrame);
	if(methodNum == ref_toStringDZ) return j_toStringDZ(callerFrame);
	if(methodNum == ref_initIDs) return j_initIDs(callerFrame);
	return Java::runMethod(methodNum, callerFrame);
}

// j_parseDoubleL: Turn a String into a double

unsigned long JDouble::j_parseDoubleL(Frame *callerFrame) {
	// static method
	unsigned long strRef = callerFrame->pop();
	ObjectInfo *strInf= globalObjectStack->getObjectInfo(strRef);
	if(!strInf) return newException("java/lang/NullPointerException", callerFrame);
	ObjectField *field = strInf->getField(refLength);
	if(!field) return newException("java/lang/NullPointerException", callerFrame);
	unsigned long strLength = field->getLong();
	field = strInf->getField(refContent);
	if(!field) return newException("java/lang/NullPointerException", callerFrame);
	unsigned short *content = (unsigned short *)field->getGeneric();
	if(!content) return newException("java/lang/NullPointerException", callerFrame);

	// Transfer to a "C" String
	char *buffer = new char[strLength + 1];
	if(!buffer) return newException("java/lang/OutOfMemoryError", callerFrame);
	for(unsigned long i=0; i<strLength; i++) buffer[i] = (char)content[i];
	buffer[strLength] = 0;

	Forbid();
	double dbVal = atof(buffer);
	Permit();

	delete[] buffer;

	unsigned long *dbPtr = (unsigned long *)&dbVal;

	callerFrame->push(dbPtr[0]);
	callerFrame->push(dbPtr[1]);
	return 0L;
}

// j_toStringDZ: Turn a Double into a String

unsigned long JDouble::j_toStringDZ(Frame *callerFrame) {
	// static method
	/*unsigned long isFloat = */callerFrame->pop();
	double dbVal = 0.0;
	unsigned long *dbPtr = (unsigned long *)&dbVal;
	dbPtr[1] = callerFrame->pop();
	dbPtr[0] = callerFrame->pop();

	JString *strCl = (JString *)globalClassStack->loadClass("java/lang/String");
	if(!strCl) return newException("java/lang/VirtualMachineError", callerFrame);

	char *dbBuffer = new char[128];
	if(!dbBuffer) return newException("java/lang/OutOfMemoryError", callerFrame);

	unsigned long strRef = strCl->instantiate();

	Forbid();
	sprintf(dbBuffer, "%f", (float)dbVal);
	Permit();

	strCl->initStringFromCString(strRef, dbBuffer);

	delete[] dbBuffer;

	callerFrame->push(strRef);
	return 0L;
}

// j_initIDs: Do nothing ...

unsigned long JDouble::j_initIDs(Frame *callerFrame) {
	// static method. Don't do anything here!
	return 0L;
}
