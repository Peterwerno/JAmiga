/*
 * Stack.cpp
 *
 * This file implements the Stacks for classes,
 * objects and Threads!
 */

#include <stdio.h>
#include <string.h>

#include <debug.h>

#include <clib/exec_protos.h>
#include <clib/dos_protos.h>

#include "Stack.h"
#include "Frame.h"
#include "Exceptions.h"

#ifdef DEBUG
#define D(x) x
#else
#define D(x)
#endif

/*
 * FFFFF RRRR   AAA  M   M EEEEE  SSSS TTTTT  AAA   CCCC K   K
 * F     R   R A   A MM MM E     S       T   A   A C     K  K
 * FFF   RRRR  AAAAA M M M EEE    SSS    T   AAAAA C     KKK
 * F     R   R A   A M   M E         S   T   A   A C     K  K
 * F     R   R A   A M   M EEEEE SSSS    T   A   A  CCCC K   K
 */
//<
/* FrameStack
 *
 * create and initialize a new FrameStack-Object
 */

FrameStack::FrameStack() {
	stack = NULL;
	stackSize = 0;
}

/* Destructor FrameStack
 *
 * Free all memory that was used by all remaining
 * Frames and clear Stack
 */

FrameStack::~FrameStack() {
	if(stack && (stackSize>0)) {
		for(int i=0; i<stackSize; i++) {
			delete stack[i];
		}
		delete[] stack;
	}
}

/* getNewFrame
 *
 * creates a new Frame on the Stack and returns it
 */

Frame *FrameStack::getNewFrame(int localSize, int iStackSize, Frame *parent, unsigned long threadHash) {
	Forbid();
	Frame *retVal = new Frame(localSize, iStackSize, parent, threadHash);

	if(retVal) {
		Frame **helper = new Frame *[stackSize+1];

		for(int i=0; i<stackSize; i++) helper[i] = stack[i];
		helper[stackSize] = retVal;

		if(stack) delete[] stack;
		stack = helper;
		stackSize++;
	}

	Permit();
	return retVal;
}

/* removeFrame
 *
 * removes a Frame from the Stack AND Removes the
 * Frame from memory !!!
 */

void FrameStack::removeFrame(Frame *oldFrame) {
	Forbid();

	for(int i=0; i<stackSize; i++) {
		if(stack[i] == oldFrame) {
			removeFrame(i);
			break;
		}
	}

	if(oldFrame) delete oldFrame;

	Permit();
}

/* removeFrame
 *
 * removes the frame from the stack at the given
 * position
 */

void FrameStack::removeFrame(int position) {
	int i;

	Forbid();

	Frame **helper = new Frame *[stackSize-1];

	for(i=0; i<position; i++) helper[i] = stack[i];
	for(i=position+1; i<stackSize; i++) helper[i-1] = stack[i];

	delete[] stack;
	stackSize--;
	stack = helper;

	Permit();
}

/* hasReference
 *
 * Checks all Frames if they have a reference to
 * the given hash
 * This should usually be used by the garbage
 * collection
 */

int FrameStack::hasReference(unsigned long hash) {
	for(int i=0; i<stackSize; i++) {
		if(stack[i]->find(hash)) return 1;
	}

	return 0;
}
//>
/*
 * TTTTT H   H RRRR  EEEEE  AAA  DDDD   SSSS TTTTT  AAA   CCCC K   K
 *   T   H   H R   R E     A   A D   D S       T   A   A C     K  K
 *   T   HHHHH RRRR  EEE   AAAAA D   D  SSS    T   AAAAA C     KKK
 *   T   H   H R   R E     A   A D   D     S   T   A   A C     K  K
 *   T   H   H R   R EEEEE A   A DDDD  SSSS    T   A   A  CCCC K   K
 */
//<
ThreadStack::ThreadStack() {
	threadCount = 0;
	threadHashs = NULL;
	newThreadStack = 20;
	newThreadStackPtr = 0;
	newThreads = new unsigned long[20];
	if(!newThreads) throw new OutOfMemoryException();
}

ThreadStack::~ThreadStack() {
	if(threadHashs) delete[] threadHashs;
	if(newThreads)  delete[] newThreads;
}

int ThreadStack::getThreadCount() {
	return threadCount;
}

int ThreadStack::getTotalThreads() {
	return threadCount + newThreadStackPtr;
}

void ThreadStack::addThread(unsigned long hash) {
	unsigned long *help = new unsigned long[++threadCount];

	Forbid();
	for(int i=0; i<threadCount-1; i++)
		help[i] = threadHashs[i];
	help[threadCount-1] = hash;

	delete[] threadHashs;
	threadHashs = help;
	Permit();
}

unsigned long ThreadStack::getThread(int threadNum) {
	if((threadNum >= 0) && (threadNum < threadCount)) {
		return threadHashs[threadNum];
	}
	return 0xFF000000L;
}

void ThreadStack::removeThread(unsigned long hash) {
	for(int i=0; i<threadCount; i++) {
		if(threadHashs[i] == hash) {
			removeThreadNum(i);
			return;
		}
	}
}

void ThreadStack::removeThreadNum(int threadNum) {
	Forbid();
	if((threadNum >= 0) && (threadNum < threadCount)) {
		unsigned long *help = new unsigned long[threadCount - 1];
		int i;

		for(i=0; i<threadNum; i++) {
			help[i] = threadHashs[i];
		}

		for(i=threadNum+1; i<threadCount; i++) {
			help[i-1] = threadHashs[i];
		}

		delete[] threadHashs;
		threadHashs = help;
		threadCount--;
	}
	Permit();
}

void ThreadStack::pushNew(unsigned long hash) {
	if(newThreadStackPtr < newThreadStack) {
		newThreads[newThreadStackPtr++] = hash;
	}
}

unsigned long ThreadStack::popNew() {
	if(newThreadStackPtr > 0) {
		return newThreads[--newThreadStackPtr];
	}
	return 0xFF000000L;
}

int ThreadStack::newStackSize() {
	return newThreadStackPtr;
}
//>
/*
 *  CCCC L      AAA   SSSS  SSSS  SSSS TTTTT  AAA   CCCC K   K
 * C     L     A   A S     S     S       T   A   A C     K  K
 * C     L     AAAAA  SSS   SSS   SSS    T   AAAAA C     KKK
 * C     L     A   A     S     S     S   T   A   A C     K  K
 *  CCCC LLLLL A   A SSSS  SSSS  SSSS    T   A   A  CCCC K   K
 */
//<
/* Constructor:
 *
 * This class only has one default constructor that
 * makes sure that no classes and handlers are there
 * initially!
 */

ClassStack::ClassStack() {
	loaders      = NULL;
	classes      = NULL;
	classNames   = NULL;
	loaderCount  = 0;
	classesCount = 0;
	classPath    = "";
	cpBackup     = NULL;
	cpCount      = NULL;
	classPathList= NULL;

#ifdef JDEBUG
	debugFile = fopen("debugout.txt", "w");
#endif
}

/* Destructor:
 *
 * The destructor cleans up any memory used by the
 * Classes, the className-list and the Package-Loaders!
 * This is very important, you DO NOT NEED TO REMOVE
 * THE LOADERS YOURSELF !!! (Indeed, the computer would
 * potentially crash if you did)
 */

ClassStack::~ClassStack() {
	int i;

	// Remove Loaders
	if(loaderCount) {
		for(i=0; i<loaderCount; i++) {
			if(loaders[i]) delete loaders[i];
		}
	}
	if(loaders) delete[] loaders;

	// Remove Classes and Class-Name-List
	if(classesCount) {
		for(i=0; i<classesCount; i++) {
			if(classes[i]) delete classes[i];
			if(classNames[i]) delete[] classNames[i];
		}
	}
	if(classes) 	delete[] classes;
	if(classNames)	delete[] classNames;

	// Remove the stripped classpath-stuff
	if(cpBackup) delete[] cpBackup;
	if(classPathList) delete[] classPathList;

#ifdef JDEBUG
	if(debugFile) fclose(debugFile);
#endif
}

#ifdef JDEBUG
void ClassStack::debugLog(char *str) {
	if(debugFile)
		fprintf(debugFile, "%s\n", str);
}
#endif

/* addHandler
 *
 * This method can be used to add a PackageLoader-
 * Handler. See Java.h for declaration and
 * java_lang.h for an example-implementation
 */

void ClassStack::addHandler(PackageLoader *newHandler) {
	Forbid();
	PackageLoader **newLoaders = new PackageLoader *[loaderCount+1];

	for(int i=0; i<loaderCount; i++) {
		newLoaders[i] = loaders[i];
	}
	newLoaders[loaderCount] = newHandler;
	if(loaderCount) delete[] loaders;
	loaderCount++;
	loaders = newLoaders;

	Permit();
}

/* loadClass
 *
 * This Method should be GLOBALLY used to load
 * classes. There will be another method to add
 * classes that have already been loaded, but THIS
 * ONE SHOULD BE THE DEFAULT!
 */

Java *ClassStack::loadClass(char *className) {
	Java *retVal = loadClassNoObject(className);
	// Create later

	return retVal;
}

/* loadClassNoObject
 *
 * This Method can be used to load classes initially
 * without generating Class-Objects. This is important
 * for startup, when neither the Class- nor the
 * ClassLoader-Classes have been loaded and cannot
 * be instantiated!
 * This Method should be used with extreme care!
 */

Java *ClassStack::loadClassNoObject(char *className) {
	Java *retVal = NULL;
	for(int i=0; i<loaderCount; i++) {
		if(loaders[i]->handleClass(className)) {
			retVal = loaders[i]->loadClass(className);
		}
	}

	if(!retVal) {
		char *fullClassName = new char[strlen(className)+8];
		strcpy(fullClassName, className);
		strcat(fullClassName, ".class");
		retVal = new Java(fullClassName);
		delete[] fullClassName;
	}

	if(registerClass(retVal, className)) {
#ifdef JDEBUG
	if(debugFile) fprintf(debugFile, "Class Loaded: %s\n", className);
#endif
		return retVal;
	}
	else {
		delete retVal;
		return NULL;
	}
}

/* registerClass
 *
 * This Method adds an (already loaded) class to
 * the list of available classes. It can be used
 * to add classes that have been loaded with self-
 * written class-loaders.
 * If a class with the given name already exists,
 * this method will NOT add the class and returns 0
 * YOU will have to clean up memory for this class
 * then!!
 * If everything worked fine, the method will
 * return 1
 */

int ClassStack::registerClass(Java *newClass, char *className) {
	Forbid();
	int i=0, offset=0;

	// First check, if class-name already exists
	if(hasClass(className)) {
		Permit();
		return 0;
	}

	// Okay, add class in the list (alphabetically sorted !!)
	Java **newClassList = new Java *[classesCount+1];
	char **newClassNames= new char *[classesCount+1];

	for(i=0; i<classesCount; i++) {
		if(!offset) {
			if(strcmp(classNames[i], className) > 0) {
				newClassList[i] = newClass;
				newClassNames[i] = new char[strlen(className)+1];
				strcpy(newClassNames[i], className);
				offset = 1;
			}
		}
		newClassList[i+offset] = classes[i];
		newClassNames[i+offset]= classNames[i];
	}
	if(!offset) {
		newClassList[classesCount] = newClass;
		newClassNames[classesCount]= new char[strlen(className)+1];
		strcpy(newClassNames[classesCount], className);
	}
	classesCount++;

	delete[] classes;
	delete[] classNames;

	classes    = newClassList;
	classNames = newClassNames;

	Permit();
	return 1;
}

/* hasClass
 *
 * This Method checks, if a class has already been
 * loaded and returns 1 if so, otherwise it returns
 * 0
 */

int ClassStack::hasClass(char *className) {
	// REPLACE WITH QUICKSEARCH LATER, AS LIST IS ALREADY SORTED !!!!
	for(int i=0; i<classesCount; i++) {
		if(!strcmp(classNames[i], className)) return 1;
	}
	return 0;
}

/* getClass
 *
 */

Java *ClassStack::getClass(char *className) {
	// REPLACE WITH QUICKSEARCH LATER, AS LIST IS ALREADY SORTED !!!!
	if(!hasClass(className)) loadClass(className);

	for(int i=0; i<classesCount; i++) {
		if(!strcmp(classNames[i], className)) return classes[i];
	}
	return NULL;
}

/* setClassPath
 *
 * Sets the classpath-value. Attention, this is
 * the single-string, comma-separated list
 * of folders/jar-files of the classpath
 */

void ClassStack::setClassPath(char *newClassPath) {
	classPath = newClassPath;
	scanClasspath();
}

/* getClassPath
 *
 * returns the comma-separated list of
 * the classpath.
 */

char *ClassStack::getClassPath() {
	return classPath;
}

/* getClassPath(i)
 *
 * Returns the i-th entry in the classpath-list
 */

char *ClassStack::getClassPath(int i) {
	if((i>=0) && (i<cpCount))
		return classPathList[i];
	else
		return NULL;
}

/* getClassPathCount()
 *
 * Returns the number of entries in the classpath
 */

int ClassStack::getClassPathCount() {
	return cpCount;
}

/* scanClasspath
 *
 * This method will browse the comma-separated
 * List of entries in the classpath-variable
 * and splits it up into an array of chars.
 */

void ClassStack::scanClasspath() {
	if(classPathList) delete[] classPathList;
	if(cpBackup) delete[] cpBackup;
	cpCount = 1;
	classPathList = NULL;

	cpBackup = new char[strlen(classPath)+1];
	strcpy(cpBackup, classPath);

	// Count Semicolons:
	char *cpIt = cpBackup;
	while(*cpIt) {
		if(*cpIt == ',') cpCount++;
		cpIt++;
	}

	classPathList = new char* [cpCount];

	// Now replace ; with 0 and arrange pointers

	int cpPos = 1;
	classPathList[0] = cpBackup;
	cpIt = cpBackup;
	while(*cpIt) {
		if(*cpIt == ',') {
			*cpIt = 0;
			cpIt++;
			classPathList[cpPos++] = cpIt;
		}
		cpIt++;
	}

	cpCount = cpPos;
}

//>
/*
 * FFFFF III L     EEEEE  SSSS TTTTT  AAA   CCCC K   K
 * F      I  L     E     S       T   A   A C     K  K
 * FFF    I  L     EEE    SSS    T   AAAAA C     KKK
 * F      I  L     E         S   T   A   A C     K  K
 * F     III LLLLL EEEEE SSSS    T   A   A  CCCC K   K
 */
//<

FileStack::FileStack() {
	count = 0;
	fileList = new FILE *[0];
}

FileStack::~FileStack() {
	if(fileList) {
		for(int i=0; i<count; i++) {
			fclose(fileList[i]);
		}
		delete[] fileList;
	}
}

int FileStack::findNextAvailable() {
	int i;

	Forbid();
	for(i=0; i<count; i++) {
		if(!fileList[i]) { Permit(); return i; }
	}

	FILE **newList = new FILE *[count+1];
	for(i=0; i<count; i++) newList[i] = fileList[i];
	fileList[count] = NULL;
	count++;
	delete[] fileList;
	fileList = newList;
	Permit();
	return count-1;
}

int FileStack::openFileRead(char *fileName) {
	int handleNum;
	Forbid();

	handleNum = findNextAvailable();
	fileList[handleNum] = fopen(fileName, "r");

	Permit();

	if(fileList[handleNum])
		return handleNum;
	else
		return -1;
}

int FileStack::openFileWrite(char *fileName) {
	int handleNum;
	Forbid();

	handleNum = findNextAvailable();
	fileList[handleNum] = fopen(fileName, "w");

	Permit();

	if(fileList[handleNum])
		return handleNum;
	else
		return -1;
}

int FileStack::openFileAppend(char *fileName) {
	int handleNum;
	Forbid();

	handleNum = findNextAvailable();
	fileList[handleNum] = fopen(fileName, "a");

	Permit();

	if(fileList[handleNum])
		return handleNum;
	else
		return -1;
}

int FileStack::openFileRW(char *fileName) {
	int handleNum;
	Forbid();

	handleNum = findNextAvailable();
	fileList[handleNum] = fopen(fileName, "r+");

	Permit();

	if(fileList[handleNum])
		return handleNum;
	else
		return -1;
}

void FileStack::closeFile(int handle) {
	Forbid();

	if(fileList[handle]) fclose(fileList[handle]);
	fileList[handle] = NULL;

	Permit();
}

FILE *FileStack::getFileHandle(int handle) {
	if(handle < count) return fileList[handle];
	return NULL;
}

int FileStack::isValidHandle(int handle) {
	if(handle < count) {
		if(fileList[handle]) return 1;
	}
	return 0;
}

unsigned long FileStack::fileSize(int handle) {
	// COME BACK !!!! add semaphore !!!!
	if(handle < count) {
		if(fileList[handle]) {
			long currPos = ftell(fileList[handle]);
			fseek(fileList[handle], 0, SEEK_END);
			long len = ftell(fileList[handle]);
			fseek(fileList[handle], currPos, SEEK_SET);
			return len;
		}
	}
	return 0L;
}

unsigned long FileStack::setLength(int handle, unsigned long length) {
	// COME BACK !!!! This needs to be coded to
	// eventually expand or shrink a file !!!
	return 0L;
}

unsigned long FileStack::skip(int handle, unsigned long bytes) {
	if(handle < count) {
		if(fileList[handle]) {
			long currPos = ftell(fileList[handle]);
			fseek(fileList[handle], bytes, SEEK_CUR);
			long len = ftell(fileList[handle]);
			return len-currPos;
		}
	}
	return 0L;
}

unsigned long FileStack::setPos(int handle, unsigned long pos) {
	if(handle < count) {
		if(fileList[handle]) {
			fseek(fileList[handle], pos, SEEK_SET);
			return ftell(fileList[handle]);
		}
	}
	return 0L;
}

unsigned long FileStack::getPos(int handle) {
	if(handle < count) {
		if(fileList[handle]) {
			return ftell(fileList[handle]);
		}
	}
	return 0L;
}

unsigned long FileStack::read(int handle, char *buffer, unsigned long size) {
	// COME BACK !!!! add semaphore!
	if(handle < count) {
		if(fileList[handle]) {
			int read = fread(buffer, size, 1, fileList[handle]);
			if(read == 0) {
				if(feof(fileList[handle])) read = -1; // to indicate EOF
			}
			return read;
		}
	}
	return 0L;
}

unsigned long FileStack::write(int handle, char *buffer, unsigned long size) {
	if(handle < count) {
		if(fileList[handle]) {
			return fwrite(buffer, size, 1, fileList[handle]);
		}
	}
	return 0L;
}

//>
/*
 *  OOO  BBBB  JJJJJ EEEEE  CCCC TTTTT  SSSS TTTTT  AAA   CCCC K   K
 * O   O B   B     J E     C       T   S       T   A   A C     K  K
 * O   O BBBB      J EEE   C       T    SSS    T   AAAAA C     KKK
 * O   O B   B J   J E     C       T       S   T   A   A C     K  K
 *  OOO  BBBB   JJJ  EEEEE  CCCC   T   SSSS    T   A   A  CCCC K   K
 */
//<
ObjectStack::ObjectStack() {
	maxObjects = 1024;
	objects = new ObjectInfo *[maxObjects];
	for(int i=0; i<maxObjects; objects[i++] = NULL);
}

ObjectStack::~ObjectStack() {
	if(objects && (maxObjects > 0)) {
		for(int i=0; i<maxObjects; i++) {
			if(objects[i]) delete objects[i];
			objects[i] = NULL;
		}

		delete[] objects;
	}
}

void ObjectStack::garbageCollect() {
	// COME BACK !!!!
}

unsigned long ObjectStack::getNewInstance(Java *classHandler) {
	Forbid();
	unsigned long i;
	for(i=0L; i<maxObjects; i++) {
		if(!objects[i]) {
			// Okay, free Memory found, so create ObjectInfo
			objects[i] = new ObjectInfo(classHandler, i | 0xFE000000L);
			Permit();
			return i | 0xFE000000;
		}
	}

	// If execution gets here, then new memory
	// needs to be allocated!

	int nextMaxObjects = maxObjects + 1024;
	ObjectInfo **helper = new ObjectInfo *[nextMaxObjects];

	for(i=0L; i<maxObjects; i++) {
		helper[i] = objects[i];
	}
	for(i=maxObjects; i<nextMaxObjects; i++) {
		helper[i] = NULL;
	}

	delete[] objects;
	objects = helper;

	Permit();

	return getNewInstance(classHandler);
}

ObjectInfo *ObjectStack::getObjectInfo(unsigned long hashRef) {
	unsigned long index = hashRef & 0x00FFFFFFL;

	if(((hashRef & 0xFF000000L) == 0xFF000000L) ||
	   (index >= maxObjects)) return NULL;

	return objects[index];
}
//>
/*
 *  OOO  BBBB  JJJJJ EEEEE  CCCC TTTTT III N   N FFFFF  OOO
 * O   O B   B     J E     C       T    I  NN  N F     O   O
 * O   O BBBB      J EEE   C       T    I  N N N FFF   O   O
 * O   O B   B J   J E     C       T    I  N  NN F     O   O
 *  OOO  BBBB   JJJ  EEEEE  CCCC   T   III N   N F      OOO
 */
//<
/* ObjectInfo
 *
 * Create a new "ObjectInfo" object that holds
 * all the (non-static) fields
 */

ObjectInfo::ObjectInfo(Java *iClassHandler, unsigned long iHashRef) {
	classHandler = iClassHandler;
	hashRef = iHashRef;
	fieldsCount = 0;
	fields = NULL;
}

/* Destructor ObjectInfo
 *
 * remove all memory needed by the Fields
 */

ObjectInfo::~ObjectInfo() {
	if(fields && (fieldsCount > 0)) {
		for(int i=0; i<fieldsCount; i++) {
			delete fields[i];
		}
		delete[] fields;
	}
}

/* addField
 *
 * add a new field to this Object
 */

void ObjectInfo::addField(char *fieldName, char *fieldType) {
	int i,j;

	if(fields && (fieldsCount > 0)) {
		for(i=0; i<fieldsCount; i++) {
			if(!strcmp(fields[i]->getName(), fieldName)) return;
		}
	}
	// Getting here means field doesn't exist!

	ObjectField **helper = new ObjectField *[fieldsCount+1];

	for(i=0; i<fieldsCount; i++) helper[i] = fields[i];

	helper[fieldsCount] = new ObjectField(fieldName, fieldType);

	if(fields) delete[] fields;
	fields = helper;

	// Sort fields (makes finding them faster)

	for(i=0; i<(fieldsCount-1); i++) {
		for(j=i+1; j<fieldsCount; j++) {
			if(strcmp(fields[i]->getName(), fields[j]->getName()) > 0) {
				ObjectField *hlp = fields[i];
				fields[i] = fields[j];
				fields[j] = hlp;
			}
		}
	}

	fieldsCount++;
}

/* getField(char *)
 *
 * searches a field in the list
 */

ObjectField *ObjectInfo::getField(char *fieldName) {
	for(int i=0; i<fieldsCount; i++) {
		if(!strcmp(fields[i]->getName(), fieldName)) return fields[i];
	}
	return NULL;
}

/* getField(int)
 *
 * returns the ith field from the list
 */

ObjectField *ObjectInfo::getField(int num) {
	if((num >= 0) && (num <fieldsCount))
		return fields[num];
	else
		return NULL;
}

/* getFieldCount
 *
 * returns the number of fields in the list
 */

int ObjectInfo::getFieldCount() {
	return fieldsCount;
}

/* getClassHandler
 *
 * returns the Java - Object that handles this
 * object's class !!
 */

Java *ObjectInfo::getClassHandler() {
	return classHandler;
}

//>
/*
 *  OOO  BBBB  JJJJJ EEEEE  CCCC TTTTT FFFFF III EEEEE L     DDDD
 * O   O B   B     J E     C       T   F      I  E     L     D   D
 * O   O BBBB      J EEE   C       T   FFF    I  EEE   L     D   D
 * O   O B   B J   J E     C       T   F      I  E     L     D   D
 *  OOO  BBBB   JJJ  EEEEE  CCCC   T   F     III EEEEE LLLLL DDDD
 */
//<
/* ObjectField
 *
 * Create a single field-entry (usually within a
 * ObjectInfo class)
 */

ObjectField::ObjectField(char *fieldName, char *fieldType) {
	if(fieldName) {
		name = new char[strlen(fieldName)+1];
		strcpy(name, fieldName);
	}

	if(fieldType) {
		type = new char[strlen(fieldType)+1];
		strcpy(type, fieldType);
	}

	for(int i=0; i<8; value[i++] = 0);
	longValue = 0L;
	if((type[0] == '[') || (type[0] == 'L')) longValue = 0xFF000000L;
	generic = NULL;
}

/* Destructor ObjectField
 *
 * Free up memory used by the name(s)
 */

ObjectField::~ObjectField() {
	if(name) delete[] name;
	if(type) delete[] type;
	if(generic) delete[] generic;
}

/* getName
 *
 * return the field-name
 */

char *ObjectField::getName() {
	return name;
}

/* getType
 *
 * return the field-Type
 */

char *ObjectField::getType() {
	return type;
}

/* isQWord
 *
 * returns 1, if the content of this field is
 * 8 bytes long (i.e. Java-types "long" or "double"
 */

int ObjectField::isQWord() {
	if(type) {
		if((type[0] == 'J') || (type[0] == 'D')) return 1;
	}

	return 0;
}

/* setLong
 *
 * sets the (usual) long-value of the field
 */

void ObjectField::setLong(unsigned long val) {
	longValue = val;
}

/* getLong
 *
 * returns the (usual) long-value of the field
 */

unsigned long ObjectField::getLong() {
	return longValue;
}

/* getGeneric
 *
 * returns a string. This is not available to
 * anything else than the JVM!!!
 */

char *ObjectField::getGeneric() {
	return generic;
}

/* setGeneric
 *
 * assigns a new Pointer to the Generic-Object
 * ATTENTION, this does NOT copy the string, but
 * the CALLER MUST NOT free up the memory of the
 * string, this is done by this class's
 * destructor !!!
 */

void ObjectField::setGeneric(char *string) {
	generic = string;
}

/* setQWord (double-C-long-wise)
 *
 * sets the 8-byte value
 */

void ObjectField::setQWord(unsigned long hi, unsigned long lo) {
	value[0] = ((hi & 0xFF000000L) >> 24);
	value[1] = ((hi & 0x00FF0000L) >> 16);
	value[2] = ((hi & 0x0000FF00L) >> 8);
	value[3] = ((hi & 0x000000FFL));
	value[4] = ((lo & 0xFF000000L) >> 24);
	value[5] = ((lo & 0x00FF0000L) >> 16);
	value[6] = ((lo & 0x0000FF00L) >> 8);
	value[7] = ((lo & 0x000000FFL));
}

/* setQWord (byte-wise)
 *
 * sets the 8-byte value
 */

void ObjectField::setQWord(unsigned char *bytes) {
	if(bytes){
		for(int i=0; i<8; i++) value[i] = bytes[i];
	}
}

/* getQWord
 *
 * returns a pointer to the 8-byte-value
 */

unsigned char *ObjectField::getQWord() {
	return (unsigned char *)&(value[0]);
}
//>
/*
 *  SSSS PPPP  EEEEE  CCCC  SSSS TTTTT  AAA   CCCC K   K
 * S     P   P E     C     S       T   A   A C     K  K
 *  SSS  PPPP  EEE   C      SSS    T   AAAAA C     KKK
 *     S P     E     C         S   T   A   A C     K  K
 * SSSS  P     EEEEE  CCCC SSSS    T   A   A  CCCC K   K
 */
//<

SpecStack::SpecStack() {
	specThreshold = DEFAULT_SPEC_THRESHOLD;
	specCount = 0;

	specifierArray = new struct specifier *[specThreshold];
	nameSortedArray = new struct specifier *[specThreshold];
	for(int i=0; i<specThreshold; i++) {
		specifierArray[i] = NULL;
		nameSortedArray[i] = NULL;
	}
}

SpecStack::~SpecStack() {
	for(int i=0; i<specCount; i++) {
		if(specifierArray[i]) {
			if(specifierArray[i]->specifierName)
				delete[] specifierArray[i]->specifierName;
			delete specifierArray[i];
		}
	}
	delete[] specifierArray;
	delete[] nameSortedArray;
}

void SpecStack::increaseSpecs() {
	Forbid();

	struct specifier **newSA = new struct specifier *[specThreshold + DEFAULT_SPEC_THRESHOLD];
	struct specifier **newNSA= new struct specifier *[specThreshold + DEFAULT_SPEC_THRESHOLD];
	int i;

	if(newSA && newNSA) {
		for(i=0; i<specCount; i++) {
			newSA[i] = specifierArray[i];
			newNSA[i]= nameSortedArray[i];
		}
		for(i=specCount; i<(specThreshold + DEFAULT_SPEC_THRESHOLD); i++) {
			newSA[i] = newNSA[i] = NULL;
		}

		struct specifier **helper1 = specifierArray;
		struct specifier **helper2 = nameSortedArray;

		specifierArray = newSA;
		nameSortedArray= newNSA;

		delete[] helper1;
		delete[] helper2;

		specThreshold += DEFAULT_SPEC_THRESHOLD;
	}

	Permit();
}

void SpecStack::insertSpec(struct specifier *sp) {
	Forbid();
	for(int i=specCount; i>=0; i--) {
		if(i>0) {
			if(strcmp(nameSortedArray[i-1]->specifierName, sp->specifierName) > 0) {
				nameSortedArray[i] = nameSortedArray[i-1];
			}
			else {
				nameSortedArray[i] = sp;
				break;
			}
		}
		else
			nameSortedArray[0] = sp;
	}
	Permit();
}

int SpecStack::addSpecifier(char *specifierName) {
	Forbid();
	specifier *check = findSpecifier(specifierName);
	if(!check) {
		// Okay, not yet in list, so add:
		if(specCount >= specThreshold) increaseSpecs();

		check = new specifier;
		specifierArray[specCount] = check;
		check->identifier = specCount;
		check->specifierName = new char[strlen(specifierName)+1];
		if(check->specifierName) strcpy(check->specifierName, specifierName);
		insertSpec(check);
		specCount++;
	}
	Permit();
	return check->identifier;
}

struct specifier *SpecStack::findSpecifier(int specifierIdentifier) {
	if((specifierIdentifier >=0) && (specifierIdentifier < specCount))
		return specifierArray[specifierIdentifier];
	return NULL;
}

struct specifier *SpecStack::findSpecifier(char *specifierName) {
	// Search the sorted array here
	double pos = (double)specCount / 2.0;
	double off = pos / 2.0;

	while(off > 0.10) {
		int i = strcmp(nameSortedArray[(int)pos]->specifierName, specifierName);

		if(i < 0) pos+=off;
		else if(i > 0) pos-=off;
		else {
			return nameSortedArray[(int)pos];
		}
		off /= 2.0;
	}
	return NULL;
}

int SpecStack::findSpecifierID(char *specifierName) {
	return findSpecifier(specifierName)->identifier;
}

//>
