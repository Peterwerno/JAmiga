/*
 * File:    ConstPool.h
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
 * Definition of the ConstPool Class
 */

#ifndef CONSTPOOL_H
#define CONSTPOOL_H

#include "Base.h"
#include "JavaStream.h"

#define JAVA_CONST_NONE		0
#define JAVA_CONST_UTF8		1
#define JAVA_CONST_INTEGER	3
#define JAVA_CONST_FLOAT	4
#define JAVA_CONST_LONG		5
#define JAVA_CONST_DOUBLE	6
#define JAVA_CONST_CLASS	7
#define JAVA_CONST_STRING	8
#define JAVA_CONST_FIELDREF	9
#define JAVA_CONST_METHODREF	10
#define JAVA_CONST_INTERFACEMETHODREF	11
#define JAVA_CONST_NAMEANDTYPE	12

class Java;

class ConstPoolItem : public Base {
protected:
    int type;
    unsigned short wordValue;
    unsigned short wordValue2;
    unsigned long longValue;
    unsigned char *strValue;
    unsigned char qWordValue[8];
    int poolItemNum;
    Java *parent;

public:
    ConstPoolItem(JavaStream *streamLoader, Java *iParent, int itemNum);
    virtual ~ConstPoolItem();
    
    virtual int isClass();
    virtual int isFieldRef();
    virtual int isMethodRef();
    virtual int isInterfaceMethodRef();
    virtual int isString();
    virtual int isInteger();
    virtual int isFloat();
    virtual int isLong();
    virtual int isDouble();
    virtual int isNameAndType();
    virtual int isUtf8();
    virtual int getUtf8Length();
    virtual void getUtf8String(unsigned short *buffer);
    virtual char *getCString();
    
    virtual unsigned short getWord();
    virtual unsigned short getWord2();
    virtual unsigned long getLong();
    virtual unsigned char *getQWord();
    virtual unsigned long getQWordHi();
    virtual unsigned long getQWordLo();
    
    virtual unsigned short getType();
};

#endif