/*
 * File:    native/java/lang/VMSystem.h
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
 * Declaration for the VMSystem-class (defined by GNU classpath project)
 */

#ifndef JAVA_LANG_VMSYSTEM_H
#define JAVA_LANG_VMSYSTEM_H

#include "Java.h"
#include "Frame.h"
#include "Base.h"

class JVMSystem : public Java {
protected:
    int ref_arraycopyLILII;
    int ref_identityHashCodeL;
    int ref_isWordsBigEndian;
    int ref_mapLibraryNameL;
    int ref_setInL;
    int ref_setOutL;
    int ref_setErrL;
    int ref_currentTimeMillis;
    
    int ref_makeStandardInputStream;
    int ref_makeStandardOutputStream;
    int ref_makeStandardErrorStream;
    
    int refType;
    int refSize;
    int refContent;
    int refIn;
    int refOut;
    int refErr;
    
    unsigned long j_arraycopyLILII(Frame *callerFrame);
    unsigned long j_identityHashCodeL(Frame *callerFrame);
    unsigned long j_isWordsBigEndian(Frame *callerFrame);
    unsigned long j_mapLibraryNameL(Frame *callerFrame);
    unsigned long j_setInL(Frame *callerFrame);
    unsigned long j_setOutL(Frame *callerFrame);
    unsigned long j_setErrL(Frame *callerFrame);
    unsigned long j_currentTimeMillis(Frame *callerFrame);
    
    unsigned long j_makeStandardInputStream(Frame *callerFrame);
    unsigned long j_makeStandardOutputStream(Frame *callerFrame);
    unsigned long j_makeStandardErrorStream(Frame *callerFrame);
    
public:
    JVMSystem();
    virtual ~JVMSystem();
    
    virtual unsigned long runMethod(int methodNum, Frame *callerFrame);
};

#endif

