/*
 * File:    native/java/lang/VMThread.cpp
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
 * This class implements the "initial" thread which will call another
 * classes' main - method
 */

#include <string.h>

#include "VMThread.h"
#include "StringRepository.h"
#include "Stack.h"
#include "Exceptions.h"
#include "reflect.h"
#include "VMString.h"
#include "ObjectInfo.h"
#include "ObjectField.h"
#include "AmigaSpec.h"
#include "JAmiga.h"

// Create a new instance of VMThread:

JVMThread::JVMThread() : Java() {
    refRun = globalStringRepository->addString("run()V");
    load("org/jamiga/startup/StartupThread.class");
    mainThreadSignal = new unsigned long;
    if(mainThreadSignal) *mainThreadSignal = THREAD_SIGNAL_NONE;
}

// Remove thread from mem

JVMThread::~JVMThread() {
}

// setMainClass: sets the initial values for the startup

void JVMThread::setMainClass(char *className, int argsCount, char *args[], int hashRef) {
    ObjectInfo *objInf = globalObjectStack->getObjectInfo(hashRef);
    if(!objInf) { errorCode = ERR_INTERNAL_ERROR; return; }
    int nameRef = globalStringRepository->addString("<classname>");
    ObjectField *field = objInf->addField(nameRef, "G");
    if(!field) { errorCode = ERR_INTERNAL_ERROR; return; }
    char *cnCopy = new char[strlen(className)+1];
    if(!cnCopy) { errorCode = ERR_INTERNAL_ERROR; return; }
    strcpy(cnCopy, className);
    field->setGeneric(cnCopy);

    // Putting argsCount and args in Object:
    field = objInf->addField(globalStringRepository->addString("<argsCount>"), "I");
    if(!field) { errorCode = ERR_INTERNAL_ERROR; return; }
    field->setLong(argsCount);

    field = objInf->addField(globalStringRepository->addString("<args>"), "I");
    if(!field) { errorCode = ERR_INTERNAL_ERROR; return; }
    field->setLong((unsigned long)args);

    field = objInf->addField(globalStringRepository->addString("<threadSignal>"), "G");
    if(!field) { errorCode = ERR_INTERNAL_ERROR; return; }
    field->setGeneric((char *)mainThreadSignal);
}

// runMethod: overwrites the standard Java runMethod to cater native methods

unsigned long JVMThread::runMethod(int methodNum, Frame *callerFrame) {
    if(!(status & JAVA_STATUS_INITIALIZED)) initialize(); // COME BACK !!!! ????
    if(methodNum == refRun) return j_run(callerFrame);
    return Java::runMethod(methodNum, callerFrame);
}

// j_run: implements the native RUN method

unsigned long JVMThread::j_run(Frame *callerFrame) {
    unsigned long me = callerFrame->pop();

    // Setting fields:
    ObjectInfo *ownInf = globalObjectStack->getObjectInfo(me);
    if(ownInf) Java::addObjectFields(ownInf);

    callerFrame->setThreadHash(JAVA_NULL);

    // Set Thread Group
    Java *grpCl = globalClassStack->loadClass("java/lang/ThreadGroup");
    unsigned long grpClRef = grpCl->getClassObject();
    ObjectInfo *grpInf = globalObjectStack->getObjectInfo(grpClRef);
    if(!grpInf) return newException("java/lang/VirtualMachineError", callerFrame);
    ObjectField *grpField = grpInf->getField(globalStringRepository->addString("root"));
    if(!grpField) return newException("java/lang/VirtualMachineError", callerFrame);
//    unsigned long grpRef = grpField->getLong();
    callerFrame->push(me);
    runMethod(globalStringRepository->addString("<init>()V"), callerFrame);
    // INit ThreadGroup...
    ObjectInfo *objInf = globalObjectStack->getObjectInfo(me);
    if(!objInf) return newException("java/lang/VirtualMachineError", callerFrame);
/*		ObjectField *field = objInf->addField(globalStringRepository->addString("group"), "Ljava/lang/Threadgroup;");
    if(!field) return newException("java/lang/NoSuchMethodError", callerFrame);
    field->setLong(grpRef);*/

    // Get Class
    int nameRef = globalStringRepository->addString("<classname>");
    ObjectField *field = objInf->getField(nameRef);
    if(!field) return newException("java/lang/NoSuchMethodError", callerFrame);
    Java *clRef = globalClassStack->loadClass(field->getGeneric());
    if(!clRef) {
    	Forbid();
    	printf("Class %s not found\n", field->getGeneric());
    	Permit();
    	return newException("java/lang/NoClassDefFoundError", callerFrame);
    }

    // Now get parameter array
    field = objInf->getField(globalStringRepository->addString("<argsCount>"));
    if(!field) return newException("java/lang/NoSuchMethodError", callerFrame);
    int argsCount = field->getLong();

    field = objInf->getField(globalStringRepository->addString("<args>"));
    if(!field) return newException("java/lang/NoSuchMethodError", callerFrame);
    char **args = (char **)field->getLong();


    JArray *arrayClass = (JArray *)globalClassStack->loadClass("java/lang/reflect/Array");
    JString *stringClass = (JString *)globalClassStack->loadClass("java/lang/String");
    if(!arrayClass || !stringClass) return newException("java/lang/VirtualMachineError", callerFrame);

    unsigned long paramArray = arrayClass->aCreate("Ljava/lang/String;", argsCount-1);

    // Uploading Strings to Array:
    ObjectInfo *arrInf = globalObjectStack->getObjectInfo(paramArray);
    if(!arrInf) return newException("java/lang/VirtualMachineError", callerFrame);
    field = arrInf->getField(globalStringRepository->addString("<content>"));
    if(!field) return newException("java/lang/VirtualMachineError", callerFrame);
    unsigned long *strRefs = (unsigned long *)field->getGeneric();

    for(int i=1; i<argsCount; i++) {
        strRefs[i-1] = stringClass->instantiate();
        stringClass->initStringFromCString(strRefs[i-1], args[i]);
    }

    callerFrame->setThreadHash(me);
    callerFrame->push(paramArray);
    unsigned long retVal = clRef->runMethod("main([Ljava/lang/String;)V", callerFrame);
    if(retVal != 0L) {
        printf("Exception thrown by main method\n");
        ObjectInfo *objInf = globalObjectStack->getObjectInfo(retVal);
        if(objInf) {
            Java *clRef=objInf->getClassHandler();
            if(clRef) {
                printf("Exception is: %s\n", clRef->getClassName());
            }
        }
    }
    return retVal;
}
