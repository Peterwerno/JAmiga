/*
 * File: JIT.cpp
 *
 * Implements the JIT-Compiler for JAmiga
 *
 * Version: 1.0
 * Author: Peter Werno
 */

#include "JIT.h"

JIT::JIT(JavaStream *streamLoader, ConstPoolItem **iConstPool, unsigned long iLength, Java *iParent) :
CodeAttribute(streamLoader, iConstPool, iLength, iParent) {
	compiledMethod = NULL;
}

JIT::~JIT() {
	if(compiledMethod) delete[] compiledMethod;
}

unsigned long JIT::run(Frame *methodFrame) {
	if(!compiledMethod) compile();
	if(compiledMethod)
		return compiledMethod(methodFrame);
	else
		return CodeAttribute::run(methodFrame);
}

#ifndef PPC
void JIT::compile() {
	if((length == 4) && (code[0] == 0x1A) && (code[1] == 0x05) && (code[2] == 0x60) && (code[3] == 0xAC)) {
		// Okay, we are in "TEST PROC", so compile it to something DIFFEREN !!!

	}
}
#endif

#ifdef PPC
void JIT::compile() {
	// LATER !!!
}
#endif