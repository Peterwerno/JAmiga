/*
 * File:    StringRepository.h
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
 * Definition of the StringRepository class
 */

#ifndef STRINGREPOSITORY_H
#define STRINGREPOSITORY_H

#define STRINGREPOSITORY_THRESHOLD	64;

#include "Base.h"

class RepositoryEntry : public Base {
protected:
    char *stringValue;
    int javaStringLength;
    unsigned short *javaString;
    int stringID;
    
    void makeJavaString();
    void makeCString();
    
public:
    RepositoryEntry(char *iStringValue, int iID);
    RepositoryEntry(char *iStringValue, int iID, int duplicate);
    RepositoryEntry(int iStringLength, unsigned short *iJavaString, int iID);
    RepositoryEntry(int iStringLength, unsigned short *iJavaString, int iID, int duplicate);
    virtual ~RepositoryEntry();
    
    virtual char *getCString();
    virtual int getJavaStringLength();
    virtual unsigned short *getJavaString();
    virtual int getStringID();
	 virtual void setStringID(int newID);
};

class StringRepository : public Base {
protected:
    int idCounter;
    int repositorySize;
    int repositoryThreshold;
    RepositoryEntry **sortedByID;
    RepositoryEntry **sortedByString;
    
    virtual void addEntry(RepositoryEntry *entry);
    virtual int getNextID();
    
public:
    StringRepository();
    virtual ~StringRepository();
    
    virtual int addString(char *string);
    virtual int addJavaString(unsigned long size, unsigned short *buffer);
    
//    virtual void removeEntry(int entryID);
    
    virtual int getString(char *string);
    virtual int getString(unsigned long size, unsigned short *buffer);
    
    virtual RepositoryEntry *getEntry(int entryID);
};

extern StringRepository *globalStringRepository;

#endif
