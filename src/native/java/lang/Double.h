/*
 * File:    native/java/lang/Double.h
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
 * Definition of the Double Class
 */

#ifndef JAVA_LANG_DOUBLE_H
#define JAVA_LANG_DOUBLE_H

#include "Java.h"

class JDouble : public Java {
protected:
	int ref_parseDoubleL;
	int ref_toStringDZ;
	int ref_initIDs;
	int refLength;
	int refContent;
	
	virtual unsigned long j_parseDoubleL(Frame *callerFrame);
	virtual unsigned long j_toStringDZ(Frame *callerFrame);
	virtual unsigned long j_initIDs(Frame *callerFrame);
	
public:
	JDouble();
	virtual ~JDouble();
	
	virtual unsigned long runMethod(int methodNum, Frame *callerFrame);
};

#endif