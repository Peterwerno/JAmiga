/*
 * File:    native/java/lang/Runtime.h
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
 * Definition of the Runtime class
 */

#ifndef JAVA_LANG_RUNTIME_H
#define JAVA_LANG_RUNTIME_H

#include "Java.h"

class JRuntime : public Java {
protected:
    int ref_availableProcessors;
    int ref_freeMemory;
    int ref_totalMemory;
    int ref_maxMemory;
    int ref_gc;
    int ref_runFinalization;
    int ref_traceInstructionsZ;
    int ref_traceMethodCallsZ;
    int ref_runFinalizersOnExitInternalZ;
    int ref_exitInternalI;
    int ref_nativeLoadL;
    int ref_nativeGetLibnameLL;
    int ref_execInternalALALL;
    int ref_insertSystemPropertiesL;
    int ref_loadLibraryL;
    
    virtual unsigned long j_availableProcessors(Frame *callerFrame);
    virtual unsigned long j_freeMemory(Frame *callerFrame);
    virtual unsigned long j_totalMemory(Frame *callerFrame);
    virtual unsigned long j_maxMemory(Frame *callerFrame);
    virtual unsigned long j_gc(Frame *callerFrame);
    virtual unsigned long j_runFinalization(Frame *callerFrame);
    virtual unsigned long j_traceInstructionsZ(Frame *callerFrame);
    virtual unsigned long j_traceMethodCallsZ(Frame *callerFrame);
    virtual unsigned long j_runFinalizersOnExitInternalZ(Frame *callerFrame);
    virtual unsigned long j_exitInternalI(Frame *callerFrame);
    virtual unsigned long j_nativeLoadL(Frame *callerFrame);
    virtual unsigned long j_nativeGetLibnameLL(Frame *callerFrame);
    virtual unsigned long j_execInternalALALL(Frame *callerFrame);
    virtual unsigned long j_insertSystemPropertiesL(Frame *callerFrame);
    virtual unsigned long j_loadLibraryL(Frame *callerFrame);
    
    virtual unsigned long addProperty(Frame *callerFrame, unsigned long propHash, char *key, char *val);
public:
    JRuntime();
    virtual ~JRuntime();
    
    virtual unsigned long runMethod(int methodNum, Frame *callerFrame);
};


#endif

