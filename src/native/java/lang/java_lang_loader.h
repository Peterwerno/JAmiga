#ifndef JAVA_LANG_LOADER_H
#define JAVA_LANG_LOADER_H

#include "Java.h"
#include "Stack.h"

class JavaLangLoader : public PackageLoader {
public:
	JavaLangLoader();
	virtual ~JavaLangLoader();
	
	virtual int handleClass(char *className);
	virtual Java *loadClass(char *className);
};

#endif