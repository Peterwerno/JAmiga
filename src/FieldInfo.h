/*
 * File:    FieldInfo.h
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
 * Definition of the FieldInfo class
 */

#ifndef FIELDINFO_H
#define FIELDINFO_H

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

#include "Base.h"
#include "ConstPool.h"
#include "AttributeInfo.h"
#include "ObjectInfo.h"

class Java;

class FieldInfo : public Base {
protected:
    int constPoolCount;
    ConstPoolItem **constPool;
    unsigned short accessFlags;
    unsigned short nameIndex;
    unsigned short descriptorIndex;
    unsigned short attributesCount;
    AttributeInfo **attributes;
    Java *parent;
    int specifierID;
    
public:
    FieldInfo(JavaStream *streamLoader, ConstPoolItem **iConstPool, int iConstPoolCount, Java *iParent);
    virtual ~FieldInfo();
    
    virtual int isPublic();
    virtual int isPrivate();
    virtual int isProtected();
    virtual int isStatic();
    virtual int isFinal();
    virtual int isVolatile();
    virtual int isTransient();
    
    virtual int getAccessFlags();
    
    virtual void registerName();
    
    virtual char *getName();
    virtual int getFieldNum();
    virtual char *getDescriptor();
    virtual unsigned short getNameIndex();
    virtual unsigned short getDescriptorIndex();
    
    virtual void addObjectField(ObjectInfo *objInstance);
};

#endif

