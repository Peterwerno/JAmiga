/*
 * File:    native/java/lang/VMClass.h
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
 * Definition of the VMClass
 */

#ifndef JAVA_LANG_VMCLASS_H
#define JAVA_LANG_VMCLASS_H

#include "Java.h"

class JVMClass : public Java {
protected:
    int ref_isInitialized;
    int ref_setInitialized;
    int ref_step7;
    int ref_step8;
    int ref_isInstanceL;
    int ref_isAssignableFromL;
    int ref_isInterface;
    int ref_isPrimitive;
    int ref_getName;
    int ref_getSuperclass;
    int ref_getInterfaces;
    int ref_getComponentType;
    int ref_getModifiers;
    int ref_getDeclaringClass;
    int ref_getDeclaredClassesZ;
    int ref_getDeclaredFieldsZ;
    int ref_getDeclaredMethodsZ;
    int ref_getDeclaredConstructorsZ;
    int ref_getClassLoader;
    int ref_forNameL;
    int ref_isArray;
    int ref_initialize;
    int ref_loadArrayClassLL;
    int ref_throwExceptionL;
    
    int refClassName;
    int refPrimitive;
    int refClassHandler;
    int refLength;
    int refContent;
    int refType;
    int refParameterTypes;
    int refExceptionTypes;
    
    virtual unsigned long j_isInitialized(Frame *callerFrame);
    virtual unsigned long j_setInitialized(Frame *callerFrame);
    virtual unsigned long j_step7(Frame *callerFrame);
    virtual unsigned long j_step8(Frame *callerFrame);
    virtual unsigned long j_isInstanceL(Frame *callerFrame);
    virtual unsigned long j_isAssignableFromL(Frame *callerFrame);
    virtual unsigned long j_isInterface(Frame *callerFrame);
    virtual unsigned long j_isPrimitive(Frame *callerFrame);
    virtual unsigned long j_getName(Frame *callerFrame);
    virtual unsigned long j_getSuperclass(Frame *callerFrame);
    virtual unsigned long j_getInterfaces(Frame *callerFrame);
    virtual unsigned long j_getComponentType(Frame *callerFrame);
    virtual unsigned long j_getModifiers(Frame *callerFrame);
    virtual unsigned long j_getDeclaringClass(Frame *callerFrame);
    virtual unsigned long j_getDeclaredClassesZ(Frame *callerFrame);
    virtual unsigned long j_getDeclaredFieldsZ(Frame *callerFrame);
    virtual unsigned long j_getDeclaredMethodsZ(Frame *callerFrame);
    virtual unsigned long j_getDeclaredConstructorsZ(Frame *callerFrame);
    virtual unsigned long j_getClassLoader(Frame *callerFrame);
    virtual unsigned long j_forNameL(Frame *callerFrame);
    virtual unsigned long j_isArray(Frame *callerFrame);
    virtual unsigned long j_initialize(Frame *callerFrame);
    virtual unsigned long j_loadArrayClassLL(Frame *callerFrame);
    virtual unsigned long j_throwExceptionL(Frame *callerFrame);
    
public:
    JVMClass();
    virtual ~JVMClass();
    
    virtual void addObjectFields(ObjectInfo *objInstance);
    
    virtual unsigned long runMethod(int methodNum, Frame *callerFrame);
};

#endif
