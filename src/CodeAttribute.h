/*
 * File:    CodeAttribute.h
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
 * Definition of the CodeAttribute Class
 */

#ifndef CODEATTRIBUTE_H
#define CODEATTRIBUTE_H

#include "AttributeHandler.h"
#include "AttributeInfo.h"
#include "Frame.h"
#include "JavaStream.h"
#include "ConstPool.h"

struct exception_table {
    unsigned short startPC;
    unsigned short endPC;
    unsigned short handlerPC;
    unsigned short catchType;
};

class AttributeInfo;
class Java;

class CodeAttribute : public AttributeHandler {
protected:
    unsigned short maxStack;
    unsigned short maxLocals;
    unsigned long codeLength;
    unsigned char *code;
    unsigned short exceptionTableLength;
    struct exception_table *exceptionTable;
    unsigned short attributesCount;
    AttributeInfo **attributes;
    
    int refSize;
    int refType;
    int refContent;
    
public:
    CodeAttribute(JavaStream *streamLoader, ConstPoolItem **iConstPool, int iConstPoolCount, unsigned long iLength, Java *iParent);
    virtual ~CodeAttribute();
    
    virtual unsigned short getMaxStack();
    virtual unsigned short getMaxLocals();
    
    virtual void disassembleCode();
    virtual unsigned long run(Frame *methodFrame);
};

#endif

