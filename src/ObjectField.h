/*
 * File:    ObjectField.h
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
 * Definition of the ObjectField class
 */

#ifndef OBJECTFIELD_H
#define OBJECTFIELD_H

#include "Base.h"

class ObjectField : public Base {
protected:
    int fieldNum;
    char *type;
    char *generic;
    
    unsigned long longValue;
    char value[8];
    
public:
    ObjectField(int iFieldNum, char *iFieldType);
    virtual ~ObjectField();
    
    virtual int getFieldNum();
    virtual char *getType();
    
    virtual int isQWord();
    virtual void setLong(unsigned long value);
    virtual unsigned long getLong();
    virtual char *getGeneric();
    virtual void setGeneric(char *string);
    virtual void setQWord(unsigned long hi, unsigned long lo);
    virtual void setQWord(unsigned char *bytes);
    virtual unsigned char *getQWord();
    virtual unsigned long getQWordHi();
    virtual unsigned long getQWordLo();
};

#endif

