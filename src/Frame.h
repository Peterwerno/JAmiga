#ifndef FRAME_H
#define FRAME_H

class Frame {
protected:
	int maxLocals;
	int maxStack;
	unsigned long *locals;
	unsigned long *stack;
	unsigned long threadHash;
	int stackPtr;
	Frame *parent;
	
	virtual void resizeLocals(int newSize);
	
public:
	Frame(int iMaxLocals, int iMaxStack, Frame *parentFrame, unsigned long newThreadHash);
	virtual ~Frame();
	
	virtual unsigned long get(int position);
	virtual void set(int position, unsigned long value);
	virtual void push(unsigned long value);
	virtual unsigned long pop();
	virtual unsigned long peek(int offset);
	virtual int find(unsigned long value);
	
	virtual unsigned long *getLocals();
	virtual int getLocalSize();
	
	virtual unsigned long getThreadHash();
	virtual void setThreadHash(unsigned long newThreadHash);
	
	virtual Frame *getParent();
	
	virtual void printStack();
};

#endif