/*
 * File:    native/java/io/FileDescriptor.h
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
 * Definition of the FileDescriptor class
 */

#ifndef JAVA_IO_FILEDESCRIPTOR_H
#define JAVA_IO_FILEDESCRIPTOR_H

#include "Java.h"

class JFileDescriptor : public Java {
protected:
    int ref_nativeInit;
    int ref_nativeOpenLI;
    int ref_nativeCloseJ;
    int ref_nativeWriteByteJB;
    int ref_nativeWriteBufJABII;
    int ref_nativeReadByteJ;
    int ref_nativeReadBufJABII;
    int ref_nativeAvailableJ;
    int ref_nativeSeekJJIZ;
    int ref_nativeGetFilePointerJ;
    int ref_nativeGetLengthJ;
    int ref_nativeSetLengthJJ;
    int ref_nativeValidJ;
    int ref_nativeSyncJ;
    
    int refSize;
    int refContent;
    
    virtual unsigned long j_nativeInit(Frame *callerFrame);
    virtual unsigned long j_nativeOpenLI(Frame *callerFrame);
    virtual unsigned long j_nativeCloseJ(Frame *callerFrame);
    virtual unsigned long j_nativeWriteByteJB(Frame *callerFrame);
    virtual unsigned long j_nativeWriteBufJABII(Frame *callerFrame);
    virtual unsigned long j_nativeReadByteJ(Frame *callerFrame);
    virtual unsigned long j_nativeReadBufJABII(Frame *callerFrame);
    virtual unsigned long j_nativeAvailableJ(Frame *callerFrame);
    virtual unsigned long j_nativeSeekJJIZ(Frame *callerFrame);
    virtual unsigned long j_nativeGetFilePointerJ(Frame *callerFrame);
    virtual unsigned long j_nativeGetLengthJ(Frame *callerFrame);
    virtual unsigned long j_nativeSetLengthJJ(Frame *callerFrame);
    virtual unsigned long j_nativeValidJ(Frame *callerFrame);
    virtual unsigned long j_nativeSyncJ(Frame *callerFrame);

public:
    JFileDescriptor();
    virtual ~JFileDescriptor();
    
    virtual unsigned long runMethod(int methodNum, Frame *callerFrame);
};

#endif

