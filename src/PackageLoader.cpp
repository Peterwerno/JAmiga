/*
 * File:    PackageLoader.cpp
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
 * This is the base class Package Loader. It should be treated like an
 * abstract class and all package loaders should be based on this class.
 */

#include "PackageLoader.h"
#include "StringRepository.h"
#include "AmigaSpec.h"
#include "Exceptions.h"

// Create a new instance of PackageLoader

PackageLoader::PackageLoader() : Base() {
    loaderRefs = NULL;
    refsCount = 0;
}

// Remove loader from memory

PackageLoader::~PackageLoader() {
    if(loaderRefs) delete[] loaderRefs;
}

// addRef: Adds a new reference ID to the list of handled classes

void PackageLoader::addRef(int ref) {
    LockObject(this);
    int *help = new int[refsCount+1];
    if(!help) {
        errorCode = ERR_OUT_OF_MEMORY;
        UnLockObject(this);
        return;
    }

    for(int i=0; i<refsCount; i++) help[i] = loaderRefs[i];
    help[refsCount] = ref;

    int *helper = loaderRefs;
    loaderRefs = help;
    if(helper) delete[] helper;
    refsCount++;

    UnLockObject(this);
}

// handleClass: returns wether or not this class handles a given java-class (by name)

int PackageLoader::handleClass(char *className) {
    int stringRef = globalStringRepository->addString(className);
    if(stringRef >= 0) return handleClass(stringRef);
    return 0;
}

// handleClass: returns wether or not this class handles a given java-class (by ref)

int PackageLoader::handleClass(int classRef) {
    for(int i=0; i<refsCount; i++)
        if(loaderRefs[i] == classRef) return 1;
    return 0;
}

// loadClass: loads a given class (by name)

Java *PackageLoader::loadClass(char *className) {
    int stringRef = globalStringRepository->addString(className);
    if(stringRef >= 0) return loadClass(stringRef);
    return NULL;
}

// loadClass: loads a given class (by ref)

Java *PackageLoader::loadClass(int classRef) {
    return NULL;
}
