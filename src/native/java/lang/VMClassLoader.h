/*
 * File:    native/java/lang/VMClassLoader.h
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
 * Definition of the VMClassLoader class
 */

#ifndef JAVA_LANG_VMCLASSLOADER_H
#define JAVA_LANG_VMCLASSLOADER_H

#include "Java.h"

class JVMClassLoader : public Java {
protected:
    int ref_defineClassLLABII;
    int ref_resolveClassL;
    int ref_getPrimitiveClassL;
    
    virtual unsigned long j_defineClassLLABII(Frame *callerFrame);
    virtual unsigned long j_resolveClassL(Frame *callerFrame);
    virtual unsigned long j_getPrimitiveClassL(Frame *callerFrame);
    
public:
    JVMClassLoader();
    virtual ~JVMClassLoader();
    
    virtual unsigned long runMethod(int methodNum, Frame *callerFrame);
};

#endif

