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

#define JIT_THRESHOLD 1024
#define JIT_PUSHER_THRESHOLD	32

#define PUSHER_TYPE_CONST	1
#define PUSHER_TYPE_VAR		2

#include "Java.h"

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

class JIT : public CodeAttribute {
protected:
	int inCompilation;
	int isCompiled;
	int compileFailed;
	int requireLocals;
	int threshold;
	int offset;
	int jitPos;
	
	int pusherThreshold;
	int pusherPos;
	struct pusherType *myPushStack;
	
	struct addressChecker *checkerList;
	
	unsigned char *methodPointer;
	
	unsigned long (*compiledMethod)(unsigned long *locals, Frame *methodFrame);
	
	virtual void resizeMethod();
	
	virtual void addPusher(int type, unsigned long value, unsigned long jitOffset);
	virtual void removePushers();
	virtual int howManyPushers();
	virtual pusherType *getPusher();
	
	virtual void addAddressChecker(unsigned long pc, unsigned long jitPos);
	
	virtual void putMethod(unsigned char a);
	virtual void putMethod(unsigned char a, unsigned char b);
	virtual void putMethod(unsigned char a, unsigned char b, unsigned char c, unsigned char d);
	virtual void putMethod(unsigned char a, unsigned char b, unsigned char c, unsigned char d, unsigned char e, unsigned char f); 
	virtual void putMethod(unsigned char a, unsigned char b, unsigned char c, unsigned char d, unsigned char e, unsigned char f, unsigned char g, unsigned char h); 
	virtual void clearMethod();
	
public:
	JIT(JavaStream *streamLoader, ConstPoolItem **iConstPool, unsigned long iLength, Java *iParent);
	virtual ~JIT();
	virtual unsigned long run(Frame *methodFrame);
	virtual void compile();
};


#endif