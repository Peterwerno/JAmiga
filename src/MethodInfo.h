/*
 * File:    MethodInfo.h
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
 * Definition of the MethodInfo class
 */

#ifndef METHODINFO_H
#define METHODINFO_H

#include "FieldInfo.h"
#include "JavaStream.h"
#include "CodeAttribute.h"
#include "Frame.h"

class MethodInfo : public FieldInfo {
protected:
	int paramCount;
	CodeAttribute *codeAttribute;
	
	int refClassName;
	int refPrimitive;
	
public:
    MethodInfo(JavaStream *streamLoader, ConstPoolItem **iConstPool, int iConstPoolCount, Java *iParent);
    virtual ~MethodInfo();
    
    virtual int isSynchronized();
    virtual int isNative();
    virtual int isAbstract();
    virtual int isStrict();
    
    virtual void registerName();
    
    virtual int getMethodNum();
    virtual int getParamCount();
    virtual int getParamCountReal();
    virtual int getReturnSize();
    virtual unsigned long getParamClass(int paramNum);
    
    virtual unsigned long run(Frame *callerFrame);
    
    virtual CodeAttribute *getCode();
};

#endif

