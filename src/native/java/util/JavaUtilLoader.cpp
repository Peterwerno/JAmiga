/*
 * File:    native/java/util/JavaUtilLoader.cpp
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
 * This file implements the package loader for native classes in the
 * java.util - package
 */

#include "JavaUtilLoader.h"
#include "StringRepository.h"

#include "TimeZone.h"

// Create new instance of JavaIOLoader

JavaUtilLoader::JavaUtilLoader() {
    addRef(refTimeZone = globalStringRepository->addString("java/util/TimeZone"));
}

// Remove JavaIOLoader from memory

JavaUtilLoader::~JavaUtilLoader() {
    // Nothing to be done
}

// loadClass: load a class

Java *JavaUtilLoader::loadClass(int classRef) {
    if(classRef == refTimeZone) return new JTimeZone();
    return NULL;
}
