#ifndef STACK_H
#define STACK_H

#include "Java.h"
#include "Frame.h"

#define DEFAULT_SPEC_THRESHOLD	128

class FrameStack {
protected:
	Frame **stack;
	int stackSize;
	
	void removeFrame(int position);
	
public:
	FrameStack();
	~FrameStack();
	
	Frame *getNewFrame(int localSize, int iStackSize, Frame *parent, unsigned long threadHash);
	void removeFrame(Frame *oldFrame);
	int hasReference(unsigned long hash);
};

class ThreadStack {
protected:
	int threadCount;
	unsigned long *threadHashs;
	int newThreadStack;
	int newThreadStackPtr;
	unsigned long *newThreads;
	
public:
	ThreadStack();
	virtual ~ThreadStack();

	virtual int getThreadCount();
	virtual int getTotalThreads();
	virtual void addThread(unsigned long hash);
	virtual unsigned long getThread(int threadNum);
	virtual void removeThread(unsigned long hash);
	virtual void removeThreadNum(int threadNum);
	
	virtual void pushNew(unsigned long hash);
	virtual unsigned long popNew();
	virtual int newStackSize();
};

class PackageLoader;
class Java;

class ClassStack {
protected:
	PackageLoader **loaders;
	int loaderCount;
	Java **classes;
	char **classNames;
	int classesCount;
	char *classPath;
	char *cpBackup;
	char **classPathList;
	int cpCount;
	
	virtual void scanClasspath();
	
#ifdef JDEBUG
	FILE *debugFile;
#endif
	
public:
	ClassStack();
	virtual ~ClassStack();
	
	virtual void addHandler(PackageLoader *newHandler);
	virtual Java *loadClass(char *className);
	virtual Java *loadClassNoObject(char *className);
	virtual int registerClass(Java *newClass, char *className);
	virtual int hasClass(char *className);
	virtual Java *getClass(char *className);
	virtual void setClassPath(char *newClassPath);
	virtual char *getClassPath();
	virtual int getClassPathCount();
	virtual char *getClassPath(int num);
	
#ifdef JDEBUG
	virtual void debugLog(char *str);
#endif
};

class FileStack {
protected:
	FILE **fileList;
	int count;
	
	virtual int findNextAvailable();

public:
	FileStack();
	virtual ~FileStack();
	
	virtual int openFileRead(char *fileName);
	virtual int openFileWrite(char *fileName);
	virtual int openFileAppend(char *fileName);
	virtual int openFileRW(char *fileName);
	virtual void closeFile(int handle);
	virtual FILE *getFileHandle(int handle);
	virtual int isValidHandle(int handle);
	virtual unsigned long fileSize(int handle);
	virtual unsigned long setLength(int handle, unsigned long length);
	virtual unsigned long skip(int handle, unsigned long bytes);
	virtual unsigned long setPos(int handle, unsigned long pos);
	virtual unsigned long getPos(int handle);
	virtual unsigned long read(int handle, char *buffer, unsigned long size);
	virtual unsigned long write(int handle, char *buffer, unsigned long size);
};

class ObjectField {
protected:
	char *name;
	char *type;
	char *generic;
	
	unsigned long longValue;
	char value[8];
	
public:
	ObjectField(char *fieldName, char *fieldType);
	virtual ~ObjectField();
	
	virtual char *getName();
	virtual char *getType();
	
	virtual int isQWord();
	virtual void setLong(unsigned long val);
	virtual unsigned long getLong();
	virtual char *getGeneric();
	virtual void setGeneric(char *string);
	virtual void setQWord(unsigned long hi, unsigned long lo);
	virtual void setQWord(unsigned char *bytes);
	virtual unsigned char *getQWord();
};

class ObjectInfo {
protected:
	Java *classHandler;
	unsigned long hashRef;
	ObjectField **fields;
	int fieldsCount;
	
public:
	ObjectInfo(Java *classHandler, unsigned long hashRef);
	virtual ~ObjectInfo();
	
	virtual void addField(char *fieldName, char *fieldType);
	virtual ObjectField *getField(char *fieldName);
	virtual int getFieldCount();
	virtual ObjectField *getField(int num);
	
	virtual Java *getClassHandler();
};

class ObjectStack {
	ObjectInfo **objects;
	int maxObjects;
	
public:
	ObjectStack();
	virtual ~ObjectStack();
	
	virtual unsigned long getNewInstance(Java *classHandler);
	virtual ObjectInfo *getObjectInfo(unsigned long hashRef);
	
	virtual void garbageCollect();
};

struct specifier {
	int identifier;
	char *specifierName;
};

class SpecStack {
	struct specifier **specifierArray;
	struct specifier **nameSortedArray;
	int specCount;
	int specThreshold;
	
	virtual void increaseSpecs();
	virtual void insertSpec(struct specifier *sp);
	
public:
	SpecStack();
	virtual ~SpecStack();
	
	virtual int addSpecifier(char *specifierName);
	virtual specifier *findSpecifier(int specifierIdentifier);
	virtual specifier *findSpecifier(char *specifierName);
	virtual int findSpecifierID(char *specifierName);
};

extern ThreadStack *globalThreadStack;
extern ClassStack  *globalClassStack;
extern ObjectStack *globalObjectStack;
extern FrameStack  *globalFrameStack;
extern FileStack   *globalFileStack;
extern SpecStack   *globalMethodSpecStack;
extern SpecStack   *globalFieldSpecStack;

#endif