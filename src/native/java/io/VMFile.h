/*
 * File:    native/java/io/VMFile.h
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
 * Definition of the VMFile class
 */

#ifndef JAVA_IO_FILE_H
#define JAVA_IO_FILE_H

#include "Java.h"

class JFile : public Java {
protected:
    int ref_isFileInternalL;
    int ref_isDirectoryInternalL;
    int ref_canReadInternalL;
    int ref_canWriteInternalL;
    int ref_deleteInternalL;
    int ref_existsInternalL;
    int ref_lastModifiedInternalL;
    int ref_lengthInternalL;
    int ref_listInternalL;
    int ref_mkdirInternalL;
    int ref_createInternalL;
    int ref_setReadOnlyInternalL;
    int ref_renameToInternalLL;
    int ref_setLastModifiedInternalLJ;
    
    int refSize;
    int refLength;
    int refContent;
    
#ifdef __AMIGA__
    int ref_listRoots;
    virtual unsigned long j_listRoots(Frame *callerFrame);
#endif

    virtual unsigned long j_isFileInternalL(Frame *callerFrame);
    virtual unsigned long j_isDirectoryInternalL(Frame *callerFrame);
    virtual unsigned long j_canReadInternalL(Frame *callerFrame);
    virtual unsigned long j_canWriteInternalL(Frame *callerFrame);
    virtual unsigned long j_deleteInternalL(Frame *callerFrame);
    virtual unsigned long j_existsInternalL(Frame *callerFrame);
    virtual unsigned long j_lastModifiedInternalL(Frame *callerFrame);
    virtual unsigned long j_lengthInternalL(Frame *callerFrame);
    virtual unsigned long j_listInternalL(Frame *callerFrame);
    virtual unsigned long j_mkdirInternalL(Frame *callerFrame);
    virtual unsigned long j_createInternalL(Frame *callerFrame);
    virtual unsigned long j_setReadOnlyInternalL(Frame *callerFrame);
    virtual unsigned long j_renameToInternalLL(Frame *callerFrame);
    virtual unsigned long j_setLastModifiedInternalLJ(Frame *callerFrame);

    virtual char *turnToCString(unsigned long hashRef);
public:
    JFile();
    virtual ~JFile();
    
    virtual unsigned long runMethod(int methodNum, Frame *callerFrame);
};

#endif

