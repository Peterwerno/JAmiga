#ifndef EXCEPTIONS_H
#define EXCEPTIONS_H

class Exception {
protected:
	char *message;
public:
	Exception();
	Exception(char *msg);
	virtual ~Exception();
	
	void printMessage();
	char *getMessage();
};

class OutOfMemoryException : public Exception {
public:
	OutOfMemoryException();
	OutOfMemoryException(char *msg);
};

class IndexOutOfBoundsException: public Exception {
public:
	IndexOutOfBoundsException();
	IndexOutOfBoundsException(char *msg);
};

class StackOverflowException : public Exception {
public:
	StackOverflowException();
	StackOverflowException(char *msg);
};

#endif