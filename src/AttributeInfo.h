/*
 * File:    AttributeInfo.h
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
 * Definition of the AttributeInfo class
 */

#ifndef ATTRIBUTEINFO_H
#define ATTRIBUTEINFO_H

#define JAVA_ATTR_UNDEFINED		0
#define JAVA_ATTR_CONSTANTVALUE		1
#define JAVA_ATTR_CODE			2
#define JAVA_ATTR_EXCEPTIONS		3
#define JAVA_ATTR_INNERCLASSES		4
#define JAVA_ATTR_SYNTHETIC		5
#define JAVA_ATTR_SOURCEFILE		6
#define JAVA_ATTR_LINENUMBERTABLE	7
#define JAVA_ATTR_LOCALVARIABLETABLE	8
#define JAVA_ATTR_DEPRECATED		9

#include "Base.h"
#include "AttributeHandler.h"
#include "ConstPool.h"

class Java;
class CodeAttribute;
class ConstantValueAttribute;

class AttributeInfo : public Base {
protected:
    int type;
    ConstPoolItem **constPool;
    int constPoolCount;
    unsigned short attributeNameIndex;
    unsigned long attributeLength;
    AttributeHandler *handler;
    Java *parent;

public:
    AttributeInfo(JavaStream *streamLoader, ConstPoolItem **iConstPool, int iConstPoolCount, Java *iParent);
    virtual ~AttributeInfo();
    
    virtual int isConstantValue();
    virtual int isCode();
    virtual int isExceptions();
    virtual int isInnerClasses();
    virtual int isSynthetic();
    virtual int isSourceFile();
    virtual int isLineNumberTable();
    virtual int isLocalVariableTable();
    virtual int isDeprecated();
    virtual int getType();
    
    virtual unsigned long getLength();
    
    virtual AttributeHandler *getAttribute();
    virtual CodeAttribute *getCodeAttribute();
    virtual ConstantValueAttribute *getConstantValueAttribute();
};

#endif
