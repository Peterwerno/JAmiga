/*
 * File:    native/java/lang/reflect/Constructor.h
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
 */


/*
 * Definition of the Constructor class
 */

#ifndef CONSTRUCTOR_H
#define CONSTRUCTOR_H

#include "Java.h"

class JConstructor : public Java {
protected:
	int ref_getModifiers;
	int ref_constructNativeALLI;
	
	int refMethodNum;
	int refClassHandler;
	int refClassHandlerVM;
	int refSize;
	int refContent;

	virtual unsigned long j_getModifiers(Frame *callerFrame);
	virtual unsigned long j_constructNativeALLI(Frame *callerFrame);

public:
	JConstructor();
	virtual ~JConstructor();
	
	virtual unsigned long runMethod(int methodNum, Frame *callerFrame);
};

#endif