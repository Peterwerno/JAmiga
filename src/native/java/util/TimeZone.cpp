/*
 * File:    native/java/util/TimeZone.cpp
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
 * Implementation of the java.util.TimeZone - native method
 */

#include "TimeZone.h"
#include "StringRepository.h"
#include "native/java/lang/VMString.h"
#include "Stack.h"

// Create a new instance of JTimeZone

JTimeZone::JTimeZone() : Java() {
    load("java/util/TimeZone.class");

    ref_getDefaultTimeZoneId = globalStringRepository->addString("getDefaultTimeZoneId()Ljava/lang/String;");
}

// Remove JTimeZone from memory again

JTimeZone::~JTimeZone() {
    // Do nothing yet
}

// runMethod: check if native method called and redirect if necessary

unsigned long JTimeZone::runMethod(int methodNum, Frame *callerFrame) {
    if(!(status & JAVA_STATUS_INITIALIZED)) initialize();

    if(methodNum == ref_getDefaultTimeZoneId) return j_getDefaultTimeZoneId(callerFrame);
    return Java::runMethod(methodNum, callerFrame);
}

// j_getDefaultTimeZoneId: native method

unsigned long JTimeZone::j_getDefaultTimeZoneId(Frame *callerFrame) {
    // static method
    JString *strCl = (JString *)globalClassStack->loadClass("java/lang/String");
    unsigned long strRef = strCl->instantiate();
    strCl->initStringFromCString(strRef, "CET-1");
    callerFrame->push(strRef);
    return 0L;
}