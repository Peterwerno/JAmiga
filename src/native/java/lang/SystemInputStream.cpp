/*
 * File:    native.java.lang.SystemInputStream.cpp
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
 * Implements the console input stream
 */

#include "SystemInputStream.h"

#include "StringRepository.h"

JSystemInputStream::JSystemInputStream() : Java() {
	JavaStream *myStream = new JavaFileStream("java/io/InputStream.class");
	load(myStream);
	delete myStream;
    ref_clinit = globalStringRepository->addString("<clinit>()V");
}

JSystemInputStream::~JSystemInputStream() {
	// Do Nothing
}

unsigned long JSystemInputStream::runMethod(int methodNum, Frame *callerFrame) {
	if(!(status & JAVA_STATUS_INITIALIZED)) initialize();
#ifdef JDEBUG
	if(debug) {
		Forbid();
		printf("Running JSystemInputStream::%i\n", methodNum);
		Permit();
	}
#endif
	if(methodNum == ref_clinit) return j_clinit(callerFrame);
	return Java::runMethod(methodNum, callerFrame);
}

/* j_clinit
 *
 * Necessary for the VM to run
 */

unsigned long JSystemInputStream::j_clinit(Frame *callerFrame) {
	return 0L;
}
