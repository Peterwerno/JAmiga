/*
 * File:    Java.cpp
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
 * Implements tha "BASE" Java-class-handler
 * This class is used to correctly load any (non-native) Java classes.
 * Native classes should be derived off this class.
 */

#include <string.h>

#include "Java.h"
#include "JavaStream.h"
#include "Exceptions.h"
#include "AmigaSpec.h"
#include "CodeAttribute.h"
#include "StringRepository.h"
#include "Stack.h"
#include "JAmiga.h"

// Create a new (blank) instance of "Java"

Java::Java() : Base() {
    initVars();
    errorCode = ERR_CLASS_FILE_CORRUPTED;
}

// Create a new instance of "Java" from a filename

Java::Java(char *fileName) : Base() {
    initVars();
    JavaFileStream *myStream = new JavaFileStream(fileName);
	 if(myStream) {
        errorCode = myStream->getError();
        if(errorCode != 0) {
        		   delete myStream;
        		   return;
        }

		  load(myStream);
        delete myStream;
    }
}

// Create a new instance of "Java" from a stream

Java::Java(JavaStream *myStream) : Base() {
    initVars();
    if(myStream) {
        errorCode = myStream->getError();
        if(errorCode != 0) return;

        load(myStream);
    }
}

// Remove class from memory

Java::~Java() {
    int i;
    if(constPool) {
        for(i=0; i<constPoolCount; i++)
            if(constPool[i]) delete constPool[i];
        delete[] constPool;
    }

    if(interfaces) delete[] interfaces;

    if(fields) {
        for(i=0; i<fieldsCount; i++)
            delete fields[i];
        delete[] fields;
    }

    if(methods) {
        for(i=0; i<methodsCount; i++)
            delete methods[i];
        delete[] methods;
    }

    if(attributes) {
        for(i=0; i<attributesCount; i++)
            delete attributes[i];
        delete[] attributes;
    }
}

// initVars: Initialize object variables to an "unloaded corrupted" state

void Java::initVars() {
    status          = 0x00;
    classHashRef    = JAVA_NULL;

    magic           = 0L;
    minorVersion    = 0L;
    majorVersion    = 0L;
    constPoolCount  = 0;
    constPool       = NULL;
    accessFlags     = 0;
    thisClass       = 0;
    superClass      = 0;
    interfacesCount = 0;
    interfaces      = NULL;
    fieldsCount     = 0;
    fields          = NULL;
    methodsCount    = 0;
    methods         = NULL;
    attributesCount = 0;
    attributes      = NULL;
    className = superClassName = NULL;
}

// load: Load the class (for JAVA-classloaders)

void Java::load() {
    if(status & JAVA_STATUS_LOADED) return;
    status |= JAVA_STATUS_LOADED | JAVA_STATUS_ERROR;
    errorCode = ERR_CLASS_FILE_CORRUPTED;
}

// load: load the class from filename

void Java::load(char *fileName) {
    JavaFileStream *myStream = new JavaFileStream(fileName);
    if(myStream) {
        errorCode = myStream->getError();
        if(errorCode != 0) {
            delete myStream;
            return;
        }
		  load(myStream);
        delete myStream;
    }
}

// load: Load the class from stream

void Java::load(JavaStream *streamLoader) {
    int i;

    if(status & JAVA_STATUS_LOADED) return;
    status |= JAVA_STATUS_LOADED;

    if(streamLoader) {
        errorCode = streamLoader->getError();
        if(errorCode != 0) return;
        magic = streamLoader->readLong();
        if(magic != 0xCAFEBABE) {
            status |= JAVA_STATUS_ERROR;
            errorCode = ERR_CLASS_FILE_CORRUPTED;
            return;
        }

        errorCode = streamLoader->getError();
        if(errorCode != 0) return;
        minorVersion = streamLoader->readWord();

        errorCode = streamLoader->getError();
        if(errorCode != 0) return;
        majorVersion = streamLoader->readWord();

        errorCode = streamLoader->getError();
        if(errorCode != 0) return;
        constPoolCount = streamLoader->readWord();

		  if(constPoolCount > 0) {
            constPool = new ConstPoolItem *[constPoolCount];
            if(!constPool) {
                status |= JAVA_STATUS_ERROR;
                errorCode = ERR_OUT_OF_MEMORY;
                return;
            }

            for(i=0; i<constPoolCount; constPool[i++] = NULL);
            for(i=1; i<constPoolCount; i++) {
                constPool[i] = new ConstPoolItem(streamLoader, this, i);
                if(constPool[i]) {
                    errorCode = constPool[i]->getError();
                    if(errorCode != 0) return;
                }
                else {
                    errorCode = ERR_OUT_OF_MEMORY;
                    return;
                }

                if(constPool[i]->isLong() || constPool[i]->isDouble()) i++;
            }
        }

        errorCode = streamLoader->getError();
        if(errorCode != 0) return;
        accessFlags = streamLoader->readWord();

        errorCode = streamLoader->getError();
        if(errorCode != 0) return;
        thisClass = streamLoader->readWord();

        errorCode = streamLoader->getError();
        if(errorCode != 0) return;
        superClass = streamLoader->readWord();

        errorCode = streamLoader->getError();
        if(errorCode != 0) return;
        interfacesCount = streamLoader->readWord();

		  if(interfacesCount > 0) {
            interfaces = new unsigned short[interfacesCount];
            if(!interfaces) {
                errorCode = ERR_OUT_OF_MEMORY;
                return;
            }
            for(i=0; i<interfacesCount; interfaces[i++] = NULL);
            for(i=0; i<interfacesCount; i++) {
                errorCode = streamLoader->getError();
                if(errorCode != 0) return;
                interfaces[i] = streamLoader->readWord();
            }
        }

        errorCode = streamLoader->getError();
        if(errorCode != 0) return;
        fieldsCount = streamLoader->readWord();
		  if(fieldsCount > 0) {
            fields = new FieldInfo *[fieldsCount];
            if(!fields) {
                errorCode = ERR_OUT_OF_MEMORY;
                return;
            }
            for(i=0; i<fieldsCount; fields[i++] = NULL);
            for(i=0; i<fieldsCount; i++) {
                fields[i] = new FieldInfo(streamLoader, constPool, constPoolCount, this);
                if(!fields[i]) {
                    errorCode = ERR_OUT_OF_MEMORY;
                    return;
                }
                else {
                    errorCode = fields[i]->getError();
                    if(errorCode != 0) return;
                }
                fields[i]->registerName();
            }
        }

        errorCode = streamLoader->getError();
        if(errorCode != 0) return;
        methodsCount = streamLoader->readWord();
		  if(methodsCount > 0) {
            methods = new MethodInfo *[methodsCount];
            if(!methods) {
                errorCode = ERR_OUT_OF_MEMORY;
                return;
            }
            for(i=0; i<methodsCount; methods[i++] = NULL);
            for(i=0; i<methodsCount; i++) {
					 methods[i] = new MethodInfo(streamLoader, constPool, constPoolCount, this);
                if(!methods[i]) {
                    errorCode = ERR_OUT_OF_MEMORY;
                    printf("Out of memory for method %i\n", (int)i);
                    return;
                }
                else {
                    errorCode = methods[i]->getError();
                    if(errorCode != 0) { printf("Error reading method %i\n", (int)i); return; }
                }
					 methods[i]->registerName();
            }
        }

        errorCode = streamLoader->getError();
        if(errorCode != 0) return;
        attributesCount = streamLoader->readWord();
		  if(attributesCount > 0) {
            attributes = new AttributeInfo *[attributesCount];
            if(!attributes) {
                errorCode = ERR_OUT_OF_MEMORY;
                return;
            }
            for(i=0; i<attributesCount; attributes[i++] = NULL);
            for(i=0; i<attributesCount; i++) {
                attributes[i] = new AttributeInfo(streamLoader, constPool, constPoolCount, this);
                if(!attributes[i]) {
                    errorCode = ERR_OUT_OF_MEMORY;
                    return;
                }
                else {
                    errorCode = attributes[i]->getError();
                    if(errorCode != 0) return;
                }
            }
		  }
    }
    else {
        errorCode = ERR_CLASS_FILE_CORRUPTED;
        status |= JAVA_STATUS_ERROR;
    }

    // Okay, now that everything is loaded, preset the classname and superclassname:

	 className = superClassName = NULL;
    if((thisClass > 0) && (thisClass < constPoolCount)) {
        ConstPoolItem *help = constPool[thisClass];
        if(help) {
            if(help->isClass()) {
                int nameindex = help->getWord();
                if((nameindex > 0) && (nameindex < constPoolCount)) {
                    help = constPool[nameindex];
                    if(help) {
                        if(help->isUtf8()) {
                            className = help->getCString();
                        }
                    }
                }
            }
        }
    }
    if((superClass > 0) && (superClass < constPoolCount)) {
        ConstPoolItem *help = constPool[superClass];
        if(help) {
            if(help->isClass()) {
                int nameindex = help->getWord();
                if((nameindex > 0) && (nameindex < constPoolCount)) {
                    help = constPool[nameindex];
                    if(help) {
                        if(help->isUtf8()) {
                            superClassName = help->getCString();
                        }
                    }
                }
            }
        }
	 }
}

// verify: Verify the class according to the SUN Documentation

void Java::verify() {
    if(status & JAVA_STATUS_VERIFIED) return;
    status |= JAVA_STATUS_VERIFIED;
    if(!(status & JAVA_STATUS_LOADED)) load();

    // Do verification here (COME BACK !!!!)
}

// link: Load required classes & interfaces, etc.

void Java::link() {
    if(status & JAVA_STATUS_LINKED) return;
    status |= JAVA_STATUS_LINKED;
    if(!(status & JAVA_STATUS_VERIFIED)) verify();

    // Link superclass:

    if(superClass) {
        globalClassStack->loadClass(getSuperClass());
    }

    // Link interfaces:

    for(int i=0; i<interfacesCount; i++) {
        int cp = interfaces[i];
        if((cp > 0) && (cp < constPoolCount) && constPool[cp]) {
            if(constPool[cp]->isClass()) {
                cp = constPool[cp]->getWord();
                if((cp > 0) && (cp < constPoolCount) && constPool[cp]) {
                    if(constPool[cp]->isUtf8()) {
                        globalClassStack->loadClass(constPool[cp]->getCString());
                    }
                    else {
                        errorCode = ERR_CLASS_FILE_CORRUPTED;
                        return;
                    }
                }
                else {
                    errorCode = ERR_ARRAY_INDEX_OUT_OF_BOUNDS;
                    return;
                }
            }
            else {
                errorCode = ERR_CLASS_FILE_CORRUPTED;
                return;
            }
        }
        else {
            errorCode = ERR_ARRAY_INDEX_OUT_OF_BOUNDS;
            return;
        }
    }

    // If static linking, then code this here!
}

// initialize: initializes the static parts of this class
void Java::initialize() {
    if((status & JAVA_STATUS_INITIALIZED) != 0) return;
    status |= JAVA_STATUS_INITIALIZED;
    if(!(status & JAVA_STATUS_LINKED)) link();

    if(classHashRef == JAVA_NULL) {
        // If no class-object exists, create one!

        Java *classClass = globalClassStack->loadClass("java/lang/Class");
        Java *vmClassClass = globalClassStack->loadClass("java/lang/VMClass");

        if(!classClass || !vmClassClass) {
            errorCode = ERR_OUT_OF_MEMORY;
            return;
        }
        errorCode = classClass->getError();
        if(errorCode != 0) return;
        errorCode = vmClassClass->getError();
        if(errorCode != 0) return;

        classHashRef = classClass->instantiate();
        unsigned long vmClassHashRef = vmClassClass->instantiate();
        ObjectInfo *vmInf = globalObjectStack->getObjectInfo(vmClassHashRef);
        if(vmInf) {
            ObjectField *field = vmInf->addField(globalStringRepository->addString("<classname>"), "G");
            if(field) field->setLong((unsigned long)getClassName());
            field = vmInf->addField(globalStringRepository->addString("<classhandler>"), "G");
            if(field) field->setLong((unsigned long)this);
        }

        unsigned long *threadSignal = new unsigned long;
        if(!threadSignal) { errorCode = ERR_OUT_OF_MEMORY; return; }
        *threadSignal = THREAD_SIGNAL_NONE;

        Frame *myFrame = globalFrameStack->getNewFrame(100, 100, NULL, JAVA_NULL, this, 0, threadSignal); // COME BACK !!!!
        if(!myFrame) { delete threadSignal; errorCode = ERR_OUT_OF_MEMORY; return; }
        myFrame->push(vmClassHashRef);
        myFrame->push(JAVA_NULL);
        vmClassClass->runMethod("<init>(Lgnu/classpath/RawData;)V", myFrame);

        myFrame->push(classHashRef);
        myFrame->push(vmClassHashRef);
        classClass->runMethod("<init>(Ljava/lang/VMClass;)V", myFrame);
        globalFrameStack->removeFrame(myFrame);
        delete threadSignal;
    }

    if(superClass) {
        Java *superCl = globalClassStack->loadClass(getSuperClass());
        if(!superCl) {
            errorCode = ERR_OUT_OF_MEMORY;
            return;
        }
        errorCode = superCl->getError();
        if(errorCode != 0) return;

        superCl->initialize();
    }

    for(int interf=0; interf<interfacesCount; interf++) {
        int cp = interfaces[interf];
        if((cp > 0) && (cp < constPoolCount) && constPool[cp]) {
            if(constPool[cp]->isClass()) {
                cp = constPool[cp]->getWord();
                if((cp > 0) && (cp < constPoolCount) && constPool[cp]) {
                    if(constPool[cp]->isUtf8()) {
                        Java *interfClass = globalClassStack->loadClass(constPool[cp]->getCString());
                        if(!interfClass) {
                            errorCode = ERR_OUT_OF_MEMORY;
                            return;
                        }
                        errorCode = interfClass->getError();
                        if(errorCode != 0) return;

                        interfClass->initialize();
                    }
                    else {
                        errorCode = ERR_CLASS_FILE_CORRUPTED;
                        return;
                    }
                }
                else {
                    errorCode = ERR_ARRAY_INDEX_OUT_OF_BOUNDS;
                    return;
                }
            }
            else {
                errorCode = ERR_CLASS_FILE_CORRUPTED;
                return;
            }
        }
        else {
            errorCode = ERR_ARRAY_INDEX_OUT_OF_BOUNDS;
            return;
        }
    }

    ObjectInfo *objInf = globalObjectStack->getObjectInfo(classHashRef);
    if(!objInf) {
        errorCode = ERR_OUT_OF_MEMORY;
        return;
    }
    errorCode = objInf->getError();
    if(errorCode != 0) return;

    // Initialize CLASS variables

    // set CLASSNAME property
    int nameRef = globalStringRepository->addString("<classname>");
    ObjectField *field = objInf->addField(nameRef, "G");
    if(!field) { errorCode = ERR_OUT_OF_MEMORY; return; }
    if(!getClassName()) {
        Forbid();
        printf("ERROR: getClassName() returned NULL\n");
        Permit();
        return;
    }
    char *nameCopy = new char[strlen(getClassName())+1];
    if(!nameCopy) { errorCode = ERR_OUT_OF_MEMORY; return; }
    strcpy(nameCopy, getClassName());
    field->setGeneric(nameCopy);

    // set CLASSLOADER property
    nameRef = globalStringRepository->addString("<classloader>");
    field = objInf->addField(nameRef, "G");
    if(!field) { errorCode = ERR_OUT_OF_MEMORY; return; }
    nameCopy = new char[22];
    if(!nameCopy) { errorCode = ERR_OUT_OF_MEMORY; return; }
    strcpy(nameCopy, "java/lang/ClassLoader");
    field->setGeneric(nameCopy);

    // set all class-related variables
    initializeStaticFields(objInf);

    // call class-initialization-method:
    unsigned long *threadSignal = new unsigned long;
    if(!threadSignal) { errorCode = ERR_OUT_OF_MEMORY; return; }
    *threadSignal = THREAD_SIGNAL_NONE;
    Frame *myFrame = globalFrameStack->getNewFrame(100, 100, NULL, JAVA_NULL, this, 0, threadSignal);
    if(!myFrame) { delete threadSignal; errorCode = ERR_OUT_OF_MEMORY; return; }
	 runMethod("<clinit>()V", myFrame);
    globalFrameStack->removeFrame(myFrame);
    delete threadSignal;
}

// initializeStaticFields: Does exactly what the name suggests

void Java::initializeStaticFields(ObjectInfo *objInf) {
    if(!(status & JAVA_STATUS_INITIALIZED)) { initialize(); return; }

    // Add superclass's fields:
    if(superClass) {
        Java *superClassClass = globalClassStack->loadClass(getSuperClass());
        if(!superClassClass) {
            errorCode = ERR_OUT_OF_MEMORY;
            return;
        }
        errorCode = superClassClass->getError();
        if(errorCode != 0) return;

        superClassClass->initializeStaticFields(objInf);
    }

    // Add all static fields
    if(objInf) {
        for(int i=0; i<fieldsCount; i++) {
            if(fields[i]->isStatic())
                fields[i]->addObjectField(objInf);
        }
    }
}

// sendMessage: sends a Message to the controller

void *Java::sendMessage(int messageType, unsigned long hashRef, char *message) {
    return sendMessage(messageType, hashRef, message, 0L);
}

// sendMessage: sends a Message to the controller

void * Java::sendMessage(int messageType, unsigned long hashRef, char *message, unsigned long size) {
    struct MsgPort *replyport;
    struct Message *replyMsg;
    struct java_message *mainMsg = new java_message;

    void *retVal = NULL;

    if(!mainMsg) return NULL;

    mainMsg->amigaMessage.mn_Length = sizeof(struct java_message);
    mainMsg->messageType = messageType;
    mainMsg->hashRef     = hashRef;
    mainMsg->sizeRef     = size;
    mainMsg->message     = message;

    replyport = CreatePort(NULL, 0);
    if(!replyport) {
        delete mainMsg;
        return NULL;
    }

    mainMsg->amigaMessage.mn_Node.ln_Name = NULL;
    mainMsg->amigaMessage.mn_ReplyPort = replyport;

    // Send Message to syncer:
    PutMsg(globalPort, (Message *)mainMsg);

    // Now wait for reply:
    WaitPort(replyport);
	 while((replyMsg = GetMsg(replyport)));
    DeletePort(replyport);

    retVal = (void *)mainMsg->message;

    delete mainMsg;
    return retVal;
}

// runMethod: runs a method (by name)

unsigned long Java::runMethod(char *methodName, Frame *callerFrame) {
    int methodRef = globalStringRepository->addString(methodName);
    callerFrame->setMethodNum(methodRef);
    return runMethod(methodRef, callerFrame);
}

// runMethod: runs a method (by ID)

unsigned long Java::runMethod(int methodNum, Frame *callerFrame) {
    if(!(status & JAVA_STATUS_INITIALIZED)) initialize();

    // try this class first
    for(int i=0; i<methodsCount; i++) {
        if(methods[i]->getMethodNum() == methodNum) {
            int retVal = methods[i]->run(callerFrame);
            if(retVal != 0L) {
                ObjectInfo *objInf = globalObjectStack->getObjectInfo(retVal);
                Java *excCl = objInf->getClassHandler();
                printf("Method is %i / %s in %s, exc: %s\n", methodNum, globalStringRepository->getEntry(methodNum)->getCString(), getClassName(), excCl->getClassName());
            }
            return retVal;
        }
    }

    // Check if method is a class-initializer or constructor. Then do NOT
    // check superclass(es):
    char *methodName = globalStringRepository->getEntry(methodNum)->getCString();

    // when here, superclass(es) need to be tested
    if(superClass && (methodName[0] != '<')) {
        Java *supCl = globalClassStack->loadClass(getSuperClass());
        if(!supCl) return newException("java/lang/VirtualMachineError", callerFrame);
        return supCl->runMethod(methodNum, callerFrame);
    }

    if((methodName[0] != '<') && (methodName[1] != 'c')) {
        printf("Java:: cannot find %s::%s\n", getClassName(), globalStringRepository->getEntry(methodNum)->getCString());
        return newException("java/lang/NoSuchMethodError", callerFrame);
    }
    else
        return JAVA_NULL;
}

// getMethod: returns a CodeAttribute Object (by Name)

CodeAttribute *Java::getMethod(char *methodName) {
    int methodRef = globalStringRepository->addString(methodName);
    return getMethod(methodRef);
}

// getMethod: returns a CodeAttribute Object (by ID)

CodeAttribute *Java::getMethod(int methodNum) {
    for(int i=0; i<methodsCount; i++) {
        if(methods[i]->getMethodNum() == methodNum) return methods[i]->getCode();
    }
    return NULL;
}

// getMethodCount: returns the number of methods

unsigned long Java::getMethodCount() {
	 return methodsCount;
}

// getMethodInfo: returns the n-th entry in the methods-table (not by ID !!!)

MethodInfo *Java::getMethodInfo(int methodNum) {
	 if((methodNum >= 0) && (methodNum < methodsCount))
		  return methods[methodNum];
	 return NULL;
}

// getMethodInfoByID: returns the entry that corresponds to the given ID

MethodInfo *Java::getMethodInfoByID(int methodNum) {
    for(int i=0; i<methodsCount; i++) {
        if(methods[i]->getMethodNum() == methodNum) return methods[i];
    }
    return NULL;
}

// getInterfaceCount: returns the number of interfaces that this class
// DIRECTLY implements

unsigned long Java::getInterfaceCount() {
	 return interfacesCount;
}

// getInterfaceName: returns a certain interface´s name

char *Java::getInterfaceName(int interfaceNum) {
	 if((interfaceNum>=0) && (interfaceNum<interfacesCount)) {
		  ConstPoolItem *cp1 = constPool[interfaces[interfaceNum]];
		  if(cp1->isClass()) {
				cp1 = constPool[cp1->getWord()];
				if(cp1->isUtf8()) return cp1->getCString();
		  }
	 }
	 return NULL;
}

// instantiate: creates and returns a new (JAVA) instance of the class

unsigned long Java::instantiate() {
    if(!(status & JAVA_STATUS_INITIALIZED)) initialize();
    unsigned long retVal = globalObjectStack->getNewInstance(this);

    if((retVal & JAVA_NULL) == JAVA_REFBASE) {
        ObjectInfo *objInf = globalObjectStack->getObjectInfo(retVal);
        if(objInf) addObjectFields(objInf);
    }

    return retVal;
}

// addObjectFields: when creating a new instance, this will add all (non-static)
// fields to the new object

void Java::addObjectFields(ObjectInfo *objInstance) {
    // First add and initialize the superclass's fields:
    if(superClass) {
        Java *supCl = globalClassStack->loadClass(getSuperClass());
        if(supCl) supCl->addObjectFields(objInstance);
    }

    // then add any new fields (only non-static ones):
    if(fieldsCount && fields) {
        for(int i=0; i<fieldsCount; i++) {
            if(!fields[i]->isStatic()) {
                fields[i]->addObjectField(objInstance);
            }
        }
    }
}

// getStaticField: returns the ObjectField reference for a static field (by Name & Type)

ObjectField *Java::getStaticField(char *fieldName, char *fieldDescriptor) {
    int specID = globalStringRepository->addString(fieldName);
    return getStaticField(specID);
}

// getStaticField: returns the ObjectField reference for a static field (by Name)

ObjectField *Java::getStaticField(char *fieldName) {
    int specID = globalStringRepository->addString(fieldName);
    return getStaticField(specID);
}

// getStaticField: returns the ObjectField reference for a static field (by ID)

ObjectField *Java::getStaticField(int fieldNum) {
    if(!(status & JAVA_STATUS_INITIALIZED)) initialize();

    ObjectInfo *objInf = globalObjectStack->getObjectInfo(classHashRef);
    if(!objInf) return NULL;
    return objInf->getField(fieldNum);
}

// getClassName: returns the classname

char *Java::getClassName() {
    return className;
}

// getSuperClass: returns the superclass's name

char *Java::getSuperClass() {
    return superClassName;
}

// getClassObject: returns the object-reference representing the JAVA CLASS
// (this reference will include static variables)

unsigned long Java::getClassObject() {
    if(!(status & JAVA_STATUS_INITIALIZED)) initialize();

    return classHashRef;
}

// isSuperClass: returns true, if the given name is a superclass of the current class

int Java::isSuperClass(char *otherClassName) {
    if(!strcmp(className, otherClassName)) return 0;
    return checkCast(otherClassName);
}

// isSuperClass: returns true, if the given name is a superclass of the current class

int Java::isSuperClass(Java *classRef) {
    return isSuperClass(classRef->getClassName());
}

// checkCast: checks, if the current class can be cast into the named other class

int Java::checkCast(char *otherClassName) {
    // Check direct class or superclass
    if(!strcmp(className, otherClassName)) return 1;
    if(superClass) if(!strcmp(superClassName, otherClassName)) return 1;

    // recursively check superclasses:
    if(superClass) {
        Java *clObj = globalClassStack->loadClass(getSuperClass());
        if(clObj) {
            if(clObj->checkCast(otherClassName)) return 1;
        }
    }

    // Finally check Interfaces:
    for(int i=0; i<interfacesCount; i++) {
        if(constPool[interfaces[i]]->isClass()) {
            unsigned short nameIndex = constPool[interfaces[i]]->getWord();
            if(constPool[nameIndex]->isUtf8()) {
                if(!strcmp(constPool[nameIndex]->getCString(), otherClassName)) return 1;

                // Recursively Check Interface(s)

                Java *clObj = globalClassStack->loadClass(constPool[nameIndex]->getCString());
                if(clObj) {
                    if(clObj->checkCast(otherClassName)) return 1;
                }
            }
        }
    }
    return 0;
}

// checkCast: checks, if the current class can be cast into the other clas

int Java::checkCast(Java *classRef) {
    return checkCast(classRef->getClassName());
}

// instanceOf: returns, wether the current class is an instance of the given Class name

int Java::instanceOf(char *className) {
    return checkCast(className);
}

// instanceOf: returns, wether ther current class is an instance of the given Class

int Java::instanceOf(Java *classRef) {
    return instanceOf(classRef->getClassName());
}

// newException: Makes throwing Exceptions a littlebit easier

unsigned long Java::newException(char *classname, Frame *exceptionFrame) {
    Java *clRef = globalClassStack->loadClass(classname);
    if(!clRef) return JAVA_NULL;
    unsigned long retVal = clRef->instantiate();
    exceptionFrame->push(retVal);
    clRef->runMethod("<init>()", exceptionFrame);
    return retVal;
}

// getFlags: returns the flags

int Java::getFlags() {
    return accessFlags;
}

// isPublic: returns 1, if the "PUBLIC" flag is set

int Java::isPublic() {
    return (accessFlags & JAVA_FLAG_PUBLIC)?1:0;
}

// isFinal: returns 1, if the "FINAL" flag is set

int Java::isFinal() {
    return (accessFlags & JAVA_FLAG_FINAL)?1:0;
}

// isSuper: returns 1, if the "SUPER" flag is set

int Java::isSuper() {
    return (accessFlags & JAVA_FLAG_SUPER)?1:0;
}

// isInterface: returns 1, if the "INTERFACE" flag is set

int Java::isInterface() {
    return (accessFlags & JAVA_FLAG_INTERFACE)?1:0;
}

// isAbstract: returns 1, if the "ABSTRACT" flag is set

int Java::isAbstract() {
    return (accessFlags & JAVA_FLAG_ABSTRACT)?1:0;
}

// printClassInfo: prints the Class-Information to stdout

void Java::printClassInfo() {
    printClassInfo(1);
}

// printClassInfo: prints the Class-Information to stdout (disassemble parameter)

void Java::printClassInfo(int disassemble) {
    LockObject(this);

    printf("================================\n");
    printf("Classfile:  (%i) %s\n", (int)thisClass, className);
    if(superClass)
        printf("Superclass: (%i) %s\n", (int)superClass, superClassName);
    printf("Classfile-Version: %i.%i\n", (int)majorVersion, (int)minorVersion);
    printf("Access-Flags (%i) : ", (int)accessFlags);
    if(isPublic()) printf("public ");
    if(isFinal()) printf("final ");
    if(isSuper()) printf("super ");
    if(isInterface()) printf("interface ");
    if(isAbstract()) printf("abstract ");
    printf("\n");
    printf("--------------------------------\n");
    printConstPool();
    printf("--------------------------------\n");
    printFields();
    printf("--------------------------------\n");
    printMethods(disassemble);

    UnLockObject(this);
}

void Java::printConstPool() {
    LockObject(this);

    printf("There are %i constant Pool Entries\n", (int)constPoolCount);
    for(int i=1; i<constPoolCount; i++) {
        if(constPool[i]) {
            printf("CP Item #%i is type: ", (int)i);
            switch(constPool[i]->getType()) {
                case JAVA_CONST_UTF8:
                    printf("UTF8: (%s)\n", constPool[i]->getCString()); break;
                case JAVA_CONST_INTEGER:
                    printf("INT: (%ld)\n", constPool[i]->getLong()); break;
                case JAVA_CONST_FLOAT:
                    {
                        float helper = 0.0;
                        unsigned long *flPt = (unsigned long *)&helper;
                        *flPt = constPool[i]->getLong();
                        printf("FLOAT: (%f)\n", (float)helper);
                    }
                    break;
                case JAVA_CONST_LONG:
                    printf("LONG: (%lx%lx)\n", constPool[i]->getQWordHi(), constPool[i]->getQWordLo()); break;
                case JAVA_CONST_DOUBLE:
                    {
                        double helper = 0.0;
                        unsigned long *dbPt = (unsigned long *)&helper;
                        dbPt[0] = constPool[i]->getQWordHi();
                        dbPt[1] = constPool[i]->getQWordLo();
                        printf("DOUBLE: (%f)\n", (float)helper);
                    }
                    break;
                case JAVA_CONST_CLASS:
                    printf("CLASS: (ref %i)\n", (int)constPool[i]->getWord()); break;
                case JAVA_CONST_STRING:
                    printf("STRING: (ref %i)\n", (int)constPool[i]->getWord()); break;
                case JAVA_CONST_FIELDREF:
                    printf("FIELD: (class %i, name and type %i)\n", (int)constPool[i]->getWord(), (int)constPool[i]->getWord2()); break;
                case JAVA_CONST_METHODREF:
                    printf("METHOD: (class %i, name and type %i)\n", (int)constPool[i]->getWord(), (int)constPool[i]->getWord2()); break;
                case JAVA_CONST_INTERFACEMETHODREF:
                    printf("InterfaceMETHOD: (class %i, name and type %i)\n", (int)constPool[i]->getWord(), (int)constPool[i]->getWord2()); break;
                case JAVA_CONST_NAMEANDTYPE:
                    printf("Name and Type: (name %i, type %i)\n", (int)constPool[i]->getWord(), (int)constPool[i]->getWord2()); break;
                default:
                    printf("ILLEGAL\n"); break;
            }
        }
    }

    UnLockObject(this);
}

void Java::printFields() {
    LockObject(this);

    printf("There are %i fields\n", (int)fieldsCount);
    for(int i=0; i<fieldsCount; i++) {
        printf("Field: #%i: fieldNum: %i, fieldName: %s\n", (int)i, (int)fields[i]->getFieldNum(), fields[i]->getName());
        printf("  Type: %s\n", fields[i]->getDescriptor());
        printf("  Access-Flags: ");
        if(fields[i]->isPublic()) printf("public ");
        if(fields[i]->isPrivate()) printf("private ");
        if(fields[i]->isProtected()) printf("protected ");
        if(fields[i]->isStatic()) printf("static ");
        if(fields[i]->isFinal()) printf("final ");
        if(fields[i]->isVolatile()) printf("volatile ");
        if(fields[i]->isTransient()) printf("transient ");
        printf("\n");
//        printf("  Descriptor
    }

    UnLockObject(this);
}

void Java::printMethods(int disassemble) {
    LockObject(this);

    printf("There are %i Methods\n", (int)methodsCount);
    for(int i=0; i<methodsCount; i++) {
        printf("Method %i, methodNum: %i name: %s%s\n", (int)i, (int)methods[i]->getMethodNum(), methods[i]->getName(), methods[i]->getDescriptor());
        printf("  Access-Flags: ");
        if(methods[i]->isPublic()) printf("public ");
        if(methods[i]->isPrivate()) printf("private ");
        if(methods[i]->isProtected()) printf("protected ");
        if(methods[i]->isStatic()) printf("static ");
        if(methods[i]->isFinal()) printf("final ");
        if(methods[i]->isSynchronized()) printf("synchronized ");
        if(methods[i]->isNative()) printf("native ");
        if(methods[i]->isAbstract()) printf("abstract ");
        printf("\n");
        if(disassemble) {
            CodeAttribute *help = methods[i]->getCode();
            if(help) {
                printf("    DISASSEMBLING:\n");
                help->disassembleCode();
            }
        }
    }

    UnLockObject(this);
}
