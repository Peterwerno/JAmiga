/*
 * File:    LocalVariableTableAttribute.h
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
 * Definition of the LocalVariableTableAttribute class
 */

#ifndef LOCALVARIABLETABLEATTRIBUTE_H
#define LOCALVARIABLETABLEATTRIBUTE_H

#include "AttributeHandler.h"
#include "ConstPool.h"
#include "JavaStream.h"

class Java;

struct local_variable_info {
    unsigned short startPC;
    unsigned short length;
    unsigned short nameIndex;
    unsigned short descriptorIndex;
    unsigned short index;
};

class LocalVariableTableAttribute : public AttributeHandler {
protected:
    unsigned short localVariableTableLength;
    local_variable_info *localVariableTable;
    
public:
    LocalVariableTableAttribute(JavaStream *streamLoader, ConstPoolItem **iConstPool, int iConstPoolCount, unsigned long iLength, Java *iParent);
    virtual ~LocalVariableTableAttribute();
};

#endif

