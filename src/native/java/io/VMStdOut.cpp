/*
 * File:    native/java/io/VMStdOut.cpp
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
 * Implements the Standard output as a FileDescriptor - class
 */

#include "VMStdOut.h"
#include "JAmiga.h"
#include "Stack.h"
#include "StringRepository.h"

// Creates a new instance of JVMStdOut

JVMStdOut::JVMStdOut() : JFileDescriptor() {
    refSize = globalStringRepository->addString("<size>");
    refContent = globalStringRepository->addString("<content>");
}

// Remove JVMStdOut from memory

JVMStdOut::~JVMStdOut() {
    // Do nothing for now
}

// j_nativeWriteByteJB: Writes a byte to the standard output

unsigned long JVMStdOut::j_nativeWriteByteJB(Frame *callerFrame) {
    unsigned long theByte = callerFrame->pop();
    callerFrame->pop();	// lo part
    callerFrame->pop(); // hi part of fileHandleNum (ignored here)
    printf("Printing a byte: %i\n", (int)theByte);

    char help[2];
    help[0] = (char)theByte;
    help[1] = 0;

    void *result = sendMessage(MESSAGE_TYPE_WRITESTDOUT, 0L, help);
    if(result) return 0L;
    return 0L;
}

// j_nativeWriteBufJABII: Writes an array of byte to the standard output

unsigned long JVMStdOut::j_nativeWriteBufJABII(Frame *callerFrame) {
    signed long length = callerFrame->pop();
    signed long offset = callerFrame->pop();
    unsigned long arrRef = callerFrame->pop();
    callerFrame->pop();	// lo value
    callerFrame->pop();	// hi value of fileHandleNum (ignored)

    ObjectInfo *arrInf = globalObjectStack->getObjectInfo(arrRef);
    if(!arrInf) return newException("java/lang/NullPointerException", callerFrame);

    signed long arrSize = 0L;
    char *content = NULL;
    ObjectField *field = arrInf->getField(refSize);
    if(!field) return newException("java/lang/NullPointerException", callerFrame);
    arrSize = field->getLong();

    field = arrInf->getField(refContent);
    if(!field) return newException("java/lang/NullPointerException", callerFrame);
    content = (char *)field->getGeneric();

    if((offset+length >= arrSize) || (offset > arrSize))
        return newException("java/lang/ArrayIndexOutOfBoundsException", callerFrame);

    char *output = new char[length+1];
    if(!output) return newException("java/lang/OutOfMemoryError", callerFrame);
    for(int i=0; i<length; i++) output[i] = content[i+offset];
    output[length] = 0;

    void *result = sendMessage(MESSAGE_TYPE_WRITESTDOUT, 0L, output);
    delete[] output;
    if(result) return 0L;
    return 0L;
}


