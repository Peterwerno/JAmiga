/*
 * File:    Java.h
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
 * Definition of the Java - class (base class for all native implementations)
 */

#ifndef JAVA_H
#define JAVA_H

#define JAVA_NULL		0xFF000000L
#define JAVA_REFBASE		0xFE000000L
#define JAVA_REFMASK		0x00FFFFFFL

#define JAVA_STATUS_LOADED	0x01
#define JAVA_STATUS_VERIFIED	0x02
#define JAVA_STATUS_LINKED	0x04
#define JAVA_STATUS_INITIALIZED	0x08
#define JAVA_STATUS_ERROR	0x80

#define JAVA_FLAG_PUBLIC	0x0001
#define JAVA_FLAG_PRIVATE	0x0002
#define JAVA_FLAG_PROTECTED	0x0004
#define JAVA_FLAG_STATIC	0x0008
#define JAVA_FLAG_FINAL		0x0010
#define JAVA_FLAG_SUPER		0x0020
#define JAVA_FLAG_SYNCHRONIZED	0x0020
#define JAVA_FLAG_VOLATILE	0x0040
#define JAVA_FLAG_TRANSIENT	0x0080
#define JAVA_FLAG_NATIVE	0x0100
#define JAVA_FLAG_INTERFACE	0x0200
#define JAVA_FLAG_ABSTRACT	0x0400
#define JAVA_FLAG_STRICT	0x0800

#include "JavaStream.h"
#include "ConstPool.h"
#include "FieldInfo.h"
#include "MethodInfo.h"
#include "AttributeInfo.h"
#include "ObjectInfo.h"
#include "Frame.h"
#include "CodeAttribute.h"

class Java : public Base {
protected:
    int status;
    
    unsigned long classHashRef;
    
    unsigned long magic;
    unsigned short minorVersion;
    unsigned short majorVersion;
    unsigned short constPoolCount;
    ConstPoolItem **constPool;
    unsigned short accessFlags;
    unsigned short thisClass;
    unsigned short superClass;
    unsigned short interfacesCount;
    unsigned short *interfaces;
    unsigned short fieldsCount;
    FieldInfo **fields;
    unsigned short methodsCount;
    MethodInfo **methods;
    unsigned short attributesCount;
    AttributeInfo **attributes;
    
    char *className;
    char *superClassName;
    
    void initVars();
    
    void sortMethods();
    
public:
    Java();			// Create an empty class
    Java(char *fileName);	// Create a class and load from filename
    Java(JavaStream *myStream);	// Create a class and load from Stream
    virtual ~Java();
    
    virtual void load();
    virtual void load(char *fileName);
    virtual void load(JavaStream *streamLoader);
    virtual void link();
    virtual void verify();
    virtual void initialize();
    virtual void initializeStaticFields(ObjectInfo *objInf);
    
    virtual void *sendMessage(int messageType, unsigned long hashRef, char *message, unsigned long size);
    virtual void *sendMessage(int messageType, unsigned long hashRef, char *message);
    
    virtual unsigned long runMethod(char *methodName, Frame *callerFrame);
    virtual unsigned long runMethod(int methodNum, Frame *callerFrame);
    
    virtual CodeAttribute *getMethod(char *methodName);
    virtual CodeAttribute *getMethod(int methodNum);
    virtual unsigned long getMethodCount();
    virtual MethodInfo *getMethodInfo(int methodNum);
    virtual MethodInfo *getMethodInfoByID(int methodNum);
    
    virtual unsigned long getInterfaceCount();
    virtual char *getInterfaceName(int interfaceNum);
    
    virtual unsigned long instantiate();
    
    virtual void addObjectFields(ObjectInfo *objInstance);
    
    virtual ObjectField *getStaticField(char *fieldName, char *fieldDescriptor);
    virtual ObjectField *getStaticField(char *fieldName);
    virtual ObjectField *getStaticField(int fieldNum);
    
    virtual char *getSuperClass();
    virtual char *getClassName();
    
    virtual unsigned long getClassObject();
    
    virtual int isSuperClass(char *className);
    virtual int isSuperClass(Java *classRef);
    virtual int checkCast(char *className);
    virtual int checkCast(Java *classRef);
    virtual int instanceOf(char *className);
    virtual int instanceOf(Java *classRef);
    
    virtual unsigned long newException(char *className, Frame *exceptionFrame);
    
    virtual int getFlags();
    virtual int isPublic();
    virtual int isFinal();
    virtual int isSuper();
    virtual int isInterface();
    virtual int isAbstract();
    
//    virtual char *turnToCString(unsigned long hashRef);
    
    virtual void printClassInfo();
    virtual void printClassInfo(int disassemble);
    virtual void printConstPool();
    virtual void printFields();
    virtual void printMethods(int diassemble);
};

#endif
