/*
 * File:    native/java/lang/SystemPrintStream.h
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
 * Definition of the SystemPrintStream class
 */

#ifndef JAVA_LANG_SYSTEMPRINTSTREAM_H
#define JAVA_LANG_SYSTEMPRINTSTREAM_H

#include "Java.h"

class JSystemPrintStream : public Java {
protected:
    int ref_initL;
    int ref_initLZ;
    int ref_clinit;
    int ref_checkError;
    int ref_close;
    int ref_flush;
    int ref_printZ;
    int ref_printC;
    int ref_printAC;
    int ref_printD;
    int ref_printF;
    int ref_printI;
    int ref_printJ;
    int ref_printL;
    int ref_printL2;
    int ref_println;
    int ref_printlnZ;
    int ref_printlnC;
    int ref_printlnAC;
    int ref_printlnD;
    int ref_printlnF;
    int ref_printlnI;
    int ref_printlnJ;
    int ref_printlnL;
    int ref_printlnL2;
    int ref_setError;
    int ref_writeABII;
    int ref_writeAB;
    int ref_writeI;
     
	virtual unsigned long j_initL(Frame *callerFrame);
	virtual unsigned long j_initLZ(Frame *callerFrame);
	virtual unsigned long j_clinit(Frame *callerFrame);
	virtual unsigned long j_checkError(Frame *callerFrame);
	virtual unsigned long j_close(Frame *callerFrame);
	virtual unsigned long j_flush(Frame *callerFrame);
	virtual unsigned long j_printZ(Frame *callerFrame);
	virtual unsigned long j_printC(Frame *callerFrame);
	virtual unsigned long j_printAC(Frame *callerFrame);
	virtual unsigned long j_printD(Frame *callerFrame);
	virtual unsigned long j_printF(Frame *callerFrame);
	virtual unsigned long j_printI(Frame *callerFrame);
	virtual unsigned long j_printJ(Frame *callerFrame);
	virtual unsigned long j_printL(Frame *callerFrame);
	virtual unsigned long j_printL2(Frame *callerFrame);
	virtual unsigned long j_println(Frame *callerFrame);
	virtual unsigned long j_printlnZ(Frame *callerFrame);
	virtual unsigned long j_printlnC(Frame *callerFrame);
	virtual unsigned long j_printlnAC(Frame *callerFrame);
	virtual unsigned long j_printlnD(Frame *callerFrame);
	virtual unsigned long j_printlnF(Frame *callerFrame);
	virtual unsigned long j_printlnI(Frame *callerFrame);
	virtual unsigned long j_printlnJ(Frame *callerFrame);
	virtual unsigned long j_printlnL(Frame *callerFrame);
	virtual unsigned long j_printlnL2(Frame *callerFrame);
	virtual unsigned long j_setError(Frame *callerFrame);
	virtual unsigned long j_writeABII(Frame *callerFrame);
	virtual unsigned long j_writeAB(Frame *callerFrame);
	virtual unsigned long j_writeI(Frame *callerFrame);
	
	virtual void printString(char *str);
	virtual void printLnOnly();
	
public:
	JSystemPrintStream();
	virtual ~JSystemPrintStream();
	
	virtual unsigned long runMethod(int methodNum, Frame *callerFrame);
};


#endif

