/*
 * File:    native/java/lang/VMDouble.h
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
 * Definition of VMDouble class
 */

#ifndef JAVA_LANG_VMDOUBLE_H
#define JAVA_LANG_VMDOUBLE_H

#include "Java.h"

class JVMDouble : public Java {
protected:
	int ref_doubleToLongBitsD;
	int ref_doubleToRawLongBitsD;
	int ref_longBitsToDoubleJ;
	
	unsigned long j_doubleToLongBitsD(Frame *callerFrame);
	
public:
	JVMDouble();
	virtual ~JVMDouble();
	
	virtual unsigned long runMethod(int methodNum, Frame *callerFrame);
};

#endif