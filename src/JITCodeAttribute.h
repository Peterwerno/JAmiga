/*
 * File:    JITCodeAttribute.h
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
 * This file defines the JITCodeAttribute class which is a JIT Compiler and an
 * interface for running the precompiled method
 */

#ifndef JITCODEATTRIBUTE_H
#define JITCODEATTRIBUTE_H

#define INITIALJITSIZE	1024
#define JIT_PUSHER_THRESHOLD	64

#define PUSHER_TYPE_CONST	0
#define PUSHER_TYPE_VAR		1
#define PUSHER_TYPE_REG		2

#include "CodeAttribute.h"

struct pusherType {
	int type;
	unsigned long value;
	unsigned long jitOffset;
};

struct addressChecker {
	unsigned long pc;
	unsigned long jitPos;
	struct addressChecker *next;
};

class JITCodeAttribute : public CodeAttribute {
protected:
	unsigned char *compileArea;
	int areaSize;
	int codeSize;
	
	int requireLocals;
	
	int pusherThreshold;
	int pusherPos;
	struct pusherType *myPushStack;
	struct addressChecker *checkerList;
	
	unsigned long *jumpTable;
	
	unsigned long (*runMethod)(JITCodeAttribute *code, Frame *methodFrame);
	unsigned long (*compiledMethod)(unsigned long *locals, Frame *methodFrame);
	
	virtual void addPusher(int type, unsigned long value, unsigned long jitOffset);
	virtual void removePushers();
	virtual int howManyPushers();
	virtual pusherType *getPusher();
	
	virtual void addAddressChecker(unsigned long pc, unsigned long jitPos);
	
	virtual void makeJumpTable();
	
	virtual int write(unsigned char val1);
	virtual int write(unsigned char val1, unsigned char val2);
	virtual int write(unsigned char val1, unsigned char val2, unsigned char val3);
	virtual int write(unsigned char val1, unsigned char val2, unsigned char val3, unsigned char val4);
	virtual int write(unsigned char val1, unsigned char val2, unsigned char val3, unsigned char val4, unsigned char val5, unsigned char val6);
	virtual int write(unsigned char val1, unsigned char val2, unsigned char val3, unsigned char val4, unsigned char val5, unsigned char val6, unsigned char val7, unsigned char val8);

public:
	JITCodeAttribute(JavaStream *streamLoader, ConstPoolItem **iConstPool, int iConstPoolCount, unsigned long iLength, Java *iParent);
	virtual ~JITCodeAttribute();
	
	virtual int compile();
	
	virtual unsigned long run(Frame *methodFrame);
	virtual unsigned long runInterpreted(Frame *methodFrame);
	virtual unsigned long runCompiled(Frame *methodFrame);
	
	virtual void setRunMethod(unsigned long (* newRunMethod)(JITCodeAttribute *code, Frame *methodFrame));
};

#endif