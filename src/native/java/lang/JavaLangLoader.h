/*
 * File:    native/java/lang/JavaLangLoader.h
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
 * Definition of the JavaLangLoader class
 */

#ifndef JAVALANGLOADER_H
#define JAVALANGLOADER_H

#include "PackageLoader.h"

class JavaLangLoader : public PackageLoader {
protected:
    int refVMSystem;
    int refVMClassLoader;
    int refVMObject;
    int refVMSecurityManager;
    int refVMThread;
    int refVMClass;
    
    int refObject;
    int refString;
    int refStringBuffer;
    int refClassLoader;
    int refThread;
    int refRuntime;
    int refMath;
    int refSystemPrintStream;
    int refSystemInputStream;
    
    int refDouble;
    int refVMDouble;
    int refVMFloat;
    
    int refArray;
    
    int refConstructor;
    
public:
    JavaLangLoader();
    virtual ~JavaLangLoader();
    
    virtual Java *loadClass(int classRef);
};

#endif
