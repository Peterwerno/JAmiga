/*
 * File:    native/java/io/JavaIOLoader.cpp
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
 * This file implements the package loader for native classes within the
 * java.io - package
 */

#include "JavaIOLoader.h"
#include "StringRepository.h"

#include "FileDescriptor.h"
#include "VMFile.h"
#include "ObjectInputStream.h"
#include "VMStdOut.h"

// Create new instance of JavaIOLoader

JavaIOLoader::JavaIOLoader() {
    addRef(refFile = globalStringRepository->addString("java/io/File"));
    addRef(refFileDescriptor = globalStringRepository->addString("java/io/FileDescriptor"));
    addRef(refObjectInputStream = globalStringRepository->addString("java/io/ObjectInputStream"));
    addRef(refVMStdOut = globalStringRepository->addString("java/io/VMStdOut"));
    addRef(refVMStdIn  = globalStringRepository->addString("java/io/VMStdIn"));
}

// Remove JavaIOLoader from memory

JavaIOLoader::~JavaIOLoader() {
    // Nothing to be done
}

// loadClass: load a class

Java *JavaIOLoader::loadClass(int classRef) {
    if(classRef == refFile) return new JFile();
    if(classRef == refFileDescriptor) return new JFileDescriptor();
    if(classRef == refObjectInputStream) return new JObjectInputStream();
    if(classRef == refVMStdOut) return new JVMStdOut();
    return NULL;
}
