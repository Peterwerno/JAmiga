/*
 * File: JIT.h
 *
 * Defines the JIT-Compiler - Class(es)
 *
 * Version: 1.0
 * Author: Peter Werno
 */

#ifndef JIT_H
#define JIT_H

#include "Java.h"

class JIT : public CodeAttribute {
protected:
	unsigned long (*compiledMethod)(Frame *methodFrame);
public:
	JIT(JavaStream *streamLoader, ConstPoolItem **iConstPool, unsigned long iLength, Java *iParent);
	virtual ~JIT();
	virtual unsigned long run(Frame *methodFrame);
	virtual void compile();
};


#endif