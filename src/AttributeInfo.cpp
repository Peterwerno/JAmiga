/*
 * File:    AttributeInfo.cpp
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
 * Implements the AttributeInfo class
 */

#include <string.h>
#include "AttributeInfo.h"
#include "Exceptions.h"
#include "ConstantValueAttribute.h"
#include "CodeAttribute.h"
#include "JITCodeAttribute.h"
#include "ExceptionsAttribute.h"
#include "InnerClassesAttribute.h"
#include "SyntheticAttribute.h"
#include "SourceFileAttribute.h"
#include "LineNumberTableAttribute.h"
#include "LocalVariableTableAttribute.h"
#include "DeprecatedAttribute.h"

extern int jit_on;

// Create a new instance of AttributeInfo

AttributeInfo::AttributeInfo(JavaStream *streamLoader, ConstPoolItem **iConstPool, int iConstPoolCount, Java *iParent) {
    constPool = iConstPool;
    constPoolCount = iConstPoolCount;
    parent = iParent;
    handler = NULL;

	 errorCode = streamLoader->getError();
    if(errorCode != 0) return;
    attributeNameIndex = streamLoader->readWord();

    errorCode = streamLoader->getError();
    if(errorCode != 0) return;
    attributeLength = streamLoader->readLong();

    char *help = "";
    if(attributeNameIndex >= constPoolCount) {
        errorCode = ERR_ARRAY_INDEX_OUT_OF_BOUNDS;
        return;
    }
    if(constPool[attributeNameIndex]->isUtf8()) {
        help = constPool[attributeNameIndex]->getCString();
    }

	 if(!strcmp(help, "ConstantValue")) {
        handler = new ConstantValueAttribute(streamLoader, constPool, constPoolCount, attributeLength, iParent);
        type = JAVA_ATTR_CONSTANTVALUE;
    }
	 else if(!strcmp(help, "Code")) {
#ifdef USE_JIT
        if(jit_on == 1)
            handler = new JITCodeAttribute(streamLoader, constPool, constPoolCount, attributeLength, iParent);
        else
	         handler = new CodeAttribute(streamLoader, constPool, constPoolCount, attributeLength, iParent);
#else
		  handler =new CodeAttribute(streamLoader, constPool, constPoolCount, attributeLength, iParent);
#endif
        type = JAVA_ATTR_CODE;
	 }
	 else if(!strcmp(help, "Exceptions")) {
        handler = new ExceptionsAttribute(streamLoader, constPool, constPoolCount, attributeLength, iParent);
        type = JAVA_ATTR_EXCEPTIONS;
    }
	 else if(!strcmp(help, "InnerClasses")) {
        handler = new InnerClassesAttribute(streamLoader, constPool, constPoolCount, attributeLength, iParent);
        type = JAVA_ATTR_INNERCLASSES;
    }
	 else if(!strcmp(help, "Synthetic")) {
        handler = new SyntheticAttribute(streamLoader, constPool, constPoolCount, attributeLength, iParent);
        type = JAVA_ATTR_SYNTHETIC;
    }
	 else if(!strcmp(help, "SourceFile")) {
        handler = new SourceFileAttribute(streamLoader, constPool, constPoolCount, attributeLength, iParent);
        type = JAVA_ATTR_SOURCEFILE;
    }
	 else if(!strcmp(help, "LineNumberTable")) {
        handler = new LineNumberTableAttribute(streamLoader, constPool, constPoolCount, attributeLength, iParent);
        type = JAVA_ATTR_LINENUMBERTABLE;
    }
	 else if(!strcmp(help, "LocalVariableTable")) {
        handler = new LocalVariableTableAttribute(streamLoader, constPool, constPoolCount, attributeLength, iParent);
        type = JAVA_ATTR_LOCALVARIABLETABLE;
    }
	 else if(!strcmp(help, "Deprecated")) {
        handler = new DeprecatedAttribute(streamLoader, constPool, constPoolCount, attributeLength, iParent);
        type = JAVA_ATTR_DEPRECATED;
	 }
	 else {
        handler = new AttributeHandler(streamLoader, constPool, constPoolCount, attributeLength, iParent);
        type = JAVA_ATTR_UNDEFINED;
	 }

    if(!handler) {
        errorCode = ERR_OUT_OF_MEMORY;
        return;
    }
    errorCode = handler->getError();
}

// Remove AttributeInfo from Memory

AttributeInfo::~AttributeInfo() {
    if(handler) delete handler;
}

// isConstantValue: returns 1, if this attribute is a "ConstantValue"

int AttributeInfo::isConstantValue() {
    return (type == JAVA_ATTR_CONSTANTVALUE);
}

// isCode: returns 1, if this is a "Code" Attribute

int AttributeInfo::isCode() {
    return (type == JAVA_ATTR_CODE);
}

// isExceptions: returns 1, if this is an "Exceptions" Attribute

int AttributeInfo::isExceptions() {
    return (type == JAVA_ATTR_EXCEPTIONS);
}

// isInnerClasses: returns 1, if this is an "Inner Classes" Attribute

int AttributeInfo::isInnerClasses() {
    return (type == JAVA_ATTR_INNERCLASSES);
}

// isSynthetic: returns 1, if this is a "Synthetic" Attribute

int AttributeInfo::isSynthetic() {
    return (type == JAVA_ATTR_SYNTHETIC);
}

// isSourceFile: returns 1, if this is a "SourceFile" Attribute

int AttributeInfo::isSourceFile() {
    return (type == JAVA_ATTR_SOURCEFILE);
}

// isLineNumberTable: returns 1, if this is a "LineNumberTable" Attribute

int AttributeInfo::isLineNumberTable() {
    return (type == JAVA_ATTR_LINENUMBERTABLE);
}

// isLocalVariableTable: returns 1, if this is a "LocalVariableTable" Attribute

int AttributeInfo::isLocalVariableTable() {
    return (type == JAVA_ATTR_LOCALVARIABLETABLE);
}

// isDeprecated: returns 1, if this is "Deprecated" Attribute

int AttributeInfo::isDeprecated() {
    return (type == JAVA_ATTR_DEPRECATED);
}

// getType: returns the type-information

int AttributeInfo::getType() {
    return type;
}

// getLength: returns the length of the Attribute-Content

unsigned long AttributeInfo::getLength() {
    return attributeLength;
}

// getAttribute: returns the AttributeHandler (the object that encapsulates the CONTENT)

AttributeHandler *AttributeInfo::getAttribute() {
    return handler;
}

// getCodeAttribute: if this attribute is a Code-Attribute, it returns the CodeAttribute - Handler

CodeAttribute *AttributeInfo::getCodeAttribute() {
    if(isCode()) return (CodeAttribute *)handler;
    return NULL;
}

// getConstantValueAttribute: if this is a "ConstValue" Attr., it returns the correct handler

ConstantValueAttribute *AttributeInfo::getConstantValueAttribute() {
    if(isConstantValue()) return (ConstantValueAttribute *)handler;
    return NULL;
}

