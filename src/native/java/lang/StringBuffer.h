/*
 * File:    native/java/lang/StringBuffer.h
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
 * Definitions for the natively implemented StringBuffer Class
 */

#ifndef JAVA_LANG_STRINGBUFFER_H
#define JAVA_LANG_STRINGBUFFER_H

#include "Java.h"

class JStringBuffer : public Java {
protected:
    int ref_clinit;
    int ref_init;
    int ref_initI;
    int ref_initL;
    int ref_appendZ;
    int ref_appendC;
    int ref_appendAC;
    int ref_appendACII;
    int ref_appendD;
    int ref_appendF;
    int ref_appendI;
    int ref_appendJ;
    int ref_appendL;
    int ref_appendL2;
    int ref_capacity;
    int ref_charAtI;
    int ref_deleteII;
    int ref_deleteCharAtI;
    int ref_ensureCapacityI;
    int ref_getCharsIIACI;
    int ref_insertIZ;
    int ref_insertIC;
    int ref_insertIAC;
    int ref_insertIACII;
    int ref_insertID;
    int ref_insertIF;
    int ref_insertII;
    int ref_insertIJ;
    int ref_insertIL;
    int ref_insertIL2;
    int ref_length;
    int ref_replaceIIL;
    int ref_reverse;
    int ref_setCharAtIC;
    int ref_setLengthI;
    int ref_substringI;
    int ref_substringII;
    int ref_toString;
    
    int refSize;
    int refContent;
    int refLength;

    virtual unsigned long j_clinit(Frame *callerFrame);
    virtual unsigned long j_init(Frame *callerFrame);
    virtual unsigned long j_initI(Frame *callerFrame);
    virtual unsigned long j_initL(Frame *callerFrame);

    virtual unsigned long j_appendZ(Frame *callerFrame);
    virtual unsigned long j_appendC(Frame *callerFrame);
    virtual unsigned long j_appendAC(Frame *callerFrame);
    virtual unsigned long j_appendACII(Frame *callerFrame);
    virtual unsigned long j_appendD(Frame *callerFrame);
    virtual unsigned long j_appendF(Frame *callerFrame);
    virtual unsigned long j_appendI(Frame *callerFrame);
    virtual unsigned long j_appendJ(Frame *callerFrame);
    virtual unsigned long j_appendL(Frame *callerFrame);
    virtual unsigned long j_appendL2(Frame *callerFrame);
    virtual unsigned long j_capacity(Frame *callerFrame);
    virtual unsigned long j_charAtI(Frame *callerFrame);
    virtual unsigned long j_deleteII(Frame *callerFrame);
    virtual unsigned long j_deleteCharAtI(Frame *callerFrame);
    virtual unsigned long j_ensureCapacityI(Frame *callerFrame);
    virtual unsigned long j_getCharsIIACI(Frame *callerFrame);
    virtual unsigned long j_insertIZ(Frame *callerFrame);
    virtual unsigned long j_insertIC(Frame *callerFrame);
    virtual unsigned long j_insertIAC(Frame *callerFrame);
    virtual unsigned long j_insertIACII(Frame *callerFrame);
    virtual unsigned long j_insertID(Frame *callerFrame);
    virtual unsigned long j_insertIF(Frame *callerFrame);
    virtual unsigned long j_insertII(Frame *callerFrame);
    virtual unsigned long j_insertIJ(Frame *callerFrame);
    virtual unsigned long j_insertIL(Frame *callerFrame);
    virtual unsigned long j_insertIL2(Frame *callerFrame);
    virtual unsigned long j_length(Frame *callerFrame);
    virtual unsigned long j_replaceIIL(Frame *callerFrame);
    virtual unsigned long j_reverse(Frame *callerFrame);
    virtual unsigned long j_setCharAtIC(Frame *callerFrame);
    virtual unsigned long j_setLengthI(Frame *callerFrame);
    virtual unsigned long j_substringI(Frame *callerFrame);
    virtual unsigned long j_substringII(Frame *callerFrame);
    virtual unsigned long j_toString(Frame *callerFrame);

public:
    JStringBuffer();
    virtual ~JStringBuffer();

    virtual unsigned long runMethod(int methodNum, Frame *callerFrame);
};

#endif