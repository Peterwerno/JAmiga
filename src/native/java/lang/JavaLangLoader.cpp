/*
 * File:    native/java/lang/JavaLangLoader.cpp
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
 * handles loading of natively-overloaded classes from the JAVA.LANG - Package
 */

#include "native/java/lang/JavaLangLoader.h"
#include "StringRepository.h"
#include "native/java/lang/VMObject.h"
#include "native/java/lang/VMThread.h"
#include "native/java/lang/VMSystem.h"
#include "native/java/lang/VMClass.h"
#include "native/java/lang/VMSecurityManager.h"
#include "native/java/lang/VMClassLoader.h"

#include "native/java/lang/Object.h"
#include "native/java/lang/VMString.h"
#include "native/java/lang/StringBuffer.h"
#include "native/java/lang/SystemPrintStream.h"
#include "native/java/lang/SystemInputStream.h"
#include "native/java/lang/Thread.h"
#include "native/java/lang/Runtime.h"
#include "native/java/lang/VMMath.h"

#include "native/java/lang/Double.h"
#include "native/java/lang/VMDouble.h"
#include "native/java/lang/VMFloat.h"

#include "native/java/lang/reflect.h"

#include "native/java/lang/reflect/Constructor.h"

// Create a new instance of JavaLangLoader

JavaLangLoader::JavaLangLoader() {
	 addRef(refVMSystem = globalStringRepository->addString("java/lang/VMSystem"));
    addRef(refVMClassLoader = globalStringRepository->addString("java/lang/VMClassLoader"));
    addRef(refVMObject = globalStringRepository->addString("java/lang/VMObject"));
    addRef(refVMSecurityManager = globalStringRepository->addString("java/lang/VMSecurityManager"));
 	 addRef(refVMThread = globalStringRepository->addString("org/jamiga/startup/StartupThread"));

 	 addRef(refVMClass = globalStringRepository->addString("java/lang/VMClass"));

    addRef(refObject = globalStringRepository->addString("java/lang/Object"));
    addRef(refString = globalStringRepository->addString("java/lang/String"));
    addRef(refStringBuffer = globalStringRepository->addString("java/lang/StringBuffer"));
//		addRef(refClassLoader = globalStringRepository->addString("java/lang/ClassLoader"));
    addRef(refThread = globalStringRepository->addString("java/lang/Thread"));
    addRef(refRuntime = globalStringRepository->addString("java/lang/Runtime"));
    addRef(refMath = globalStringRepository->addString("java/lang/Math"));

    addRef(refDouble = globalStringRepository->addString("java/lang/Double"));
    addRef(refVMDouble = globalStringRepository->addString("java/lang/VMDouble"));
    addRef(refVMFloat = globalStringRepository->addString("java/lang/VMFloat"));

    addRef(refSystemPrintStream = globalStringRepository->addString("java/lang/VMSystemPrintStream"));
    addRef(refSystemInputStream = globalStringRepository->addString("java/lang/VMSystemInputStream"));

    addRef(refArray = globalStringRepository->addString("java/lang/reflect/Array"));

	 addRef(refConstructor = globalStringRepository->addString("java/lang/reflect/Constructor"));
}

// Remove Loader from memory

JavaLangLoader::~JavaLangLoader() {
    // Nothing to be done ...
}

// loadClass: returns a new C-Classinstance reflecting a JAVA Class

#include "AmigaSpec.h"

Java *JavaLangLoader::loadClass(int classRef) {
    if(classRef == refVMObject) return new JVMObject();
    if(classRef == refVMSystem) return new JVMSystem();
	 if(classRef == refVMThread) return new JVMThread();
    if(classRef == refVMClass) return new JVMClass();
    if(classRef == refVMSecurityManager) return new JVMSecurityManager();
    if(classRef == refVMClassLoader) return new JVMClassLoader();

    if(classRef == refObject) return new JObject();
    if(classRef == refString) return new JString();
    if(classRef == refStringBuffer) return new JStringBuffer();
    if(classRef == refMath) return new JMath();
    if(classRef == refSystemPrintStream) return new JSystemPrintStream();
    if(classRef == refSystemInputStream) return new JSystemInputStream();
    if(classRef == refThread) return new JThread();
    if(classRef == refRuntime) return new JRuntime();

    if(classRef == refDouble) return new JDouble();
    if(classRef == refVMDouble) return new JVMDouble();
    if(classRef == refVMFloat) return new JVMFloat();

    if(classRef == refArray) return new JArray();

    if(classRef == refConstructor) return new JConstructor();

	 printf("No Success!!!!!\n");
	 Delay(50);

    return NULL;
}
