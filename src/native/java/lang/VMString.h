/*
 * File:    native/java/lang/VMString.h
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
 * Definition of the String class
 *
 * EXCEPTION:
 * This filename has a prepended VM to avoid confusion with the standard
 * c include <string.h>
 */

#ifndef JAVA_LANG_STRING_H
#define JAVA_LANG_STRING_H

#include "Java.h"

class JString : public Java {
protected:
	int refSize;
	int refLength;
	int refContent;

	int ref_clinit;
	int ref_init;
	int ref_initAB;
	int ref_initABI;
	int ref_initABII;
	int ref_initABIII;
	int ref_initABIIL;
	int ref_initABL;
	int ref_initAC;
	int ref_initACII;
	int ref_initL;
	int ref_initL2;

	int ref_charAtI;
	int ref_compareToL;
	int ref_compareToL2;
	int ref_compareToIgnoreCaseL;
	int ref_concatL;
	int ref_copyValueOfAC;
	int ref_copyValueOfACII;
	int ref_endsWithL;
	int ref_equalsL;
	int ref_equalsIgnoreCaseL;
	int ref_getBytes;
	int ref_getBytesIIABI;
	int ref_getBytesL;
	int ref_getCharsIIACI;
	int ref_hashCode;
	int ref_indexOfI;
	int ref_indexOfII;
	int ref_indexOfL;
	int ref_indexOfLI;
	int ref_intern;
	int ref_lastIndexOfI;
	int ref_lastIndexOfII;
	int ref_lastIndexOfL;
	int ref_lastIndexOfLI;
	int ref_length;
	int ref_regionMatchesZILII;
	int ref_regionMatchesILII;
	int ref_replaceCC;
	int ref_startsWithL;
	int ref_startsWithLI;
	int ref_substringI;
	int ref_substringII;
	int ref_toCharArray; 
	int ref_toLowerCase; 
	int ref_toLowerCaseL;
	int ref_toString;
	int ref_toUpperCase;
	int ref_toUpperCaseL;
	int ref_trim;
	int ref_valueOfZ;
	int ref_valueOfC;
	int ref_valueOfAC;
	int ref_valueOfACII;
	int ref_valueOfD;
	int ref_valueOfF;
	int ref_valueOfI;
	int ref_valueOfJ;
	int ref_valueOfL;
	int ref_zeroBasedStringValueL;
	int ref_finalize;


	virtual unsigned long j_clinit(Frame *callerFrame);
	virtual unsigned long j_init(Frame *callerFrame);
	virtual unsigned long j_initAB(Frame *callerFrame);
	virtual unsigned long j_initABI(Frame *callerFrame);
	virtual unsigned long j_initABII(Frame *callerFrame);
	virtual unsigned long j_initABIII(Frame *callerFrame);
	virtual unsigned long j_initABIIL(Frame *callerFrame);
	virtual unsigned long j_initABL(Frame *callerFrame);
	virtual unsigned long j_initAC(Frame *callerFrame);
	virtual unsigned long j_initACII(Frame *callerFrame);
	virtual unsigned long j_initL(Frame *callerFrame);
	virtual unsigned long j_initL2(Frame *callerFrame);
	
	virtual unsigned long j_charAtI(Frame *callerFrame);
	virtual unsigned long j_compareToL(Frame *callerFrame);
	virtual unsigned long j_compareToL2(Frame *callerFrame);
	virtual unsigned long j_compareToIgnoreCaseL(Frame *callerFrame);
	virtual unsigned long j_concatL(Frame *callerFrame);
	virtual unsigned long j_copyValueOfAC(Frame *callerFrame);
	virtual unsigned long j_copyValueOfACII(Frame *callerFrame);
	virtual unsigned long j_endsWithL(Frame *callerFrame);
	virtual unsigned long j_equalsL(Frame *callerFrame);
	virtual unsigned long j_equalsIgnoreCaseL(Frame *callerFrame);
	virtual unsigned long j_getBytes(Frame *callerFrame);
	virtual unsigned long j_getBytesIIABI(Frame *callerFrame);
	virtual unsigned long j_getBytesL(Frame *callerFrame);
	virtual unsigned long j_getCharsIIACI(Frame *callerFrame);
	virtual unsigned long j_hashCode(Frame *callerFrame);
	virtual unsigned long j_indexOfI(Frame *callerFrame);
	virtual unsigned long j_indexOfII(Frame *callerFrame);
	virtual unsigned long j_indexOfL(Frame *callerFrame);
	virtual unsigned long j_indexOfLI(Frame *callerFrame);
	virtual unsigned long j_intern(Frame *callerFrame);
	virtual unsigned long j_lastIndexOfI(Frame *callerFrame);
	virtual unsigned long j_lastIndexOfII(Frame *callerFrame);
	virtual unsigned long j_lastIndexOfL(Frame *callerFrame);
	virtual unsigned long j_lastIndexOfLI(Frame *callerFrame);
	virtual unsigned long j_length(Frame *callerFrame);
	virtual unsigned long j_regionMatchesZILII(Frame *callerFrame);
	virtual unsigned long j_regionMatchesILII(Frame *callerFrame);
	virtual unsigned long j_replaceCC(Frame *callerFrame);
	virtual unsigned long j_startsWithL(Frame *callerFrame);
	virtual unsigned long j_startsWithLI(Frame *callerFrame);
	virtual unsigned long j_substringI(Frame *callerFrame);
	virtual unsigned long j_substringII(Frame *callerFrame);
	virtual unsigned long j_toCharArray(Frame *callerFrame); 
	virtual unsigned long j_toLowerCase(Frame *callerFrame); 
	virtual unsigned long j_toLowerCaseL(Frame *callerFrame);
	virtual unsigned long j_toString(Frame *callerFrame);
	virtual unsigned long j_toUpperCase(Frame *callerFrame);
	virtual unsigned long j_toUpperCaseL(Frame *callerFrame);
	virtual unsigned long j_trim(Frame *callerFrame);
	virtual unsigned long j_valueOfZ(Frame *callerFrame);
	virtual unsigned long j_valueOfC(Frame *callerFrame);
	virtual unsigned long j_valueOfAC(Frame *callerFrame);
	virtual unsigned long j_valueOfACII(Frame *callerFrame);
	virtual unsigned long j_valueOfD(Frame *callerFrame);
	virtual unsigned long j_valueOfF(Frame *callerFrame);
	virtual unsigned long j_valueOfI(Frame *callerFrame);
	virtual unsigned long j_valueOfJ(Frame *callerFrame);
	virtual unsigned long j_valueOfL(Frame *callerFrame);
	virtual unsigned long j_zeroBasedStringValueL(Frame *callerFrame);
	
public:
	JString();
	virtual ~JString();
	
	virtual unsigned long instantiate();
	virtual unsigned long runMethod(int methodNum, Frame *callerFrame);
	
	virtual void initStringFromConst(unsigned long hashRef, ConstPoolItem *cpi);
	virtual void initStringFromCString(unsigned long hashRef, char *content);
	
	virtual void print(unsigned long hashRef);
};

#endif
