/*
 * File: Java.h
 *
 * Defines for Java.cpp and all other files that code
 * implementations of the Java-Class
 */

#ifndef JAVA_H
#define JAVA_H

#define JAVA_STATUS_LOADED			0x01
#define JAVA_STATUS_VERIFIED		0x02
#define JAVA_STATUS_LINKED			0x04
#define JAVA_STATUS_INITIALIZED	0x08
#define JAVA_STATUS_ERROR			0x80

#define JAVA_CONST_NONE						0
#define JAVA_CONST_UTF8						1
#define JAVA_CONST_INTEGER					3
#define JAVA_CONST_FLOAT					4
#define JAVA_CONST_LONG						5
#define JAVA_CONST_DOUBLE					6
#define JAVA_CONST_CLASS					7
#define JAVA_CONST_STRING					8
#define JAVA_CONST_FIELDREF				9
#define JAVA_CONST_METHODREF				10
#define JAVA_CONST_INTERFACEMETHODREF	11
#define JAVA_CONST_NAMEANDTYPE			12

#define JAVA_FLAG_PUBLIC			0x0001
#define JAVA_FLAG_PRIVATE			0x0002
#define JAVA_FLAG_PROTECTED		0x0004
#define JAVA_FLAG_STATIC			0x0008
#define JAVA_FLAG_FINAL				0x0010
#define JAVA_FLAG_SUPER				0x0020
#define JAVA_FLAG_SYNCHRONIZED	0x0020
#define JAVA_FLAG_VOLATILE			0x0040
#define JAVA_FLAG_TRANSIENT		0x0080
#define JAVA_FLAG_NATIVE			0x0100
#define JAVA_FLAG_INTERFACE		0x0200
#define JAVA_FLAG_ABSTRACT			0x0400
#define JAVA_FLAG_STRICT			0x0800

#define JAVA_ATTR_UNDEFINED				0
#define JAVA_ATTR_CONSTANTVALUE			1
#define JAVA_ATTR_CODE						2
#define JAVA_ATTR_EXCEPTIONS				3
#define JAVA_ATTR_INNERCLASSES			4
#define JAVA_ATTR_SYNTHETIC				5
#define JAVA_ATTR_SOURCEFILE				6
#define JAVA_ATTR_LINENUMBERTABLE		7
#define JAVA_ATTR_LOCALVARIABLETABLE	8
#define JAVA_ATTR_DEPRECATED				9

#include "Frame.h"
#include "JavaStream.h"
#include "Stack.h"

class ConstPoolItem {
protected:
	int type;
	unsigned short wordValue;
	unsigned short wordValue2;
	unsigned long  longValue;
	unsigned char *strValue;
	unsigned char  qWordValue[8];
	
public:
	ConstPoolItem(JavaStream *streamLoader);
	virtual ~ConstPoolItem();
	
	virtual int getPoolType();
	virtual int isClass();
	virtual int isFieldRef();
	virtual int isMethodRef();
	virtual int isInterfaceMethodRef();
	virtual int isString();
	virtual int isInteger();
	virtual int isFloat();
	virtual int isLong();
	virtual int isDouble();
	virtual int isNameAndType();
	virtual int isUtf8();
	virtual int getUtf8Length();
	virtual void getUtf8String(unsigned short *buffer);
	virtual char *getCString();
	
	virtual unsigned short getWord();
	virtual unsigned short  getWord2();
	virtual unsigned long getLong();
	virtual unsigned char *getQWord();
};

class Java;

class AttributeHandler {
protected:
	ConstPoolItem **constPool;
	unsigned long length;
	unsigned char *dummyData;
	Java *parent;
	
public:
	AttributeHandler(JavaStream *streamLoader, ConstPoolItem **iConstpool, unsigned long iLength, Java *iParent);
	virtual ~AttributeHandler();
};

class ConstantValueAttribute : public AttributeHandler {
protected:
	unsigned short constantValueIndex;
public:
	ConstantValueAttribute(JavaStream *streamLoader, ConstPoolItem **iConstPool, unsigned long iLength, Java *iParent);
	virtual ~ConstantValueAttribute();
	
	virtual unsigned short getConstPoolIndex();
};

struct exception_table {
	unsigned short startPC;
	unsigned short endPC;
	unsigned short handlerPC;
	unsigned short catchType;
};

class AttributeInfo;

class CodeAttribute : public AttributeHandler {
protected:
	unsigned short maxStack;
	unsigned short maxLocals;
	unsigned long codeLength;
	unsigned char *code;
	unsigned short exceptionTableLength;
	struct exception_table *exceptionTable;
	unsigned short attributesCount;
	AttributeInfo **attributes;
	
public:
	CodeAttribute(JavaStream *streamLoader, ConstPoolItem **iConstPool, unsigned long iLength, Java *iParent);
	virtual ~CodeAttribute();
	
	virtual unsigned short getMaxStack();
	virtual unsigned short getMaxLocals();
	
	virtual void disassembleCode();
	virtual unsigned long run(Frame *methodFrame);
};

class ExceptionsAttribute : public AttributeHandler {
protected:
	unsigned short numberOfExceptions;
	unsigned short *exceptionIndexTable;
	
public:
	ExceptionsAttribute(JavaStream *streamLoader, ConstPoolItem **iConstPool, unsigned long iLength, Java *iParent);
	virtual ~ExceptionsAttribute();
};

struct inner_class_info {
	unsigned short innerClassInfoIndex;
	unsigned short outerClassInfoIndex;
	unsigned short innerNameIndex;
	unsigned short innerClassAccessFlags;
};

class InnerClassesAttribute : public AttributeHandler {
protected:
	unsigned short numberOfClasses;
	inner_class_info *classes;
	
public:
	InnerClassesAttribute(JavaStream *streamLoader, ConstPoolItem **iConstPool, unsigned long iLength, Java *iParent);
	virtual ~InnerClassesAttribute();
};

class SyntheticAttribute : public AttributeHandler {
public:
	SyntheticAttribute(JavaStream *streamLoader, ConstPoolItem **iConstPool, unsigned long iLength, Java *iParent);
	virtual ~SyntheticAttribute();
};

class SourceFileAttribute : public AttributeHandler {
protected:
	unsigned short sourceFileIndex;
	
public:
	SourceFileAttribute(JavaStream *streamLoader, ConstPoolItem **iConstPool, unsigned long iLength, Java *iParent);
	virtual ~SourceFileAttribute();
};

struct line_number_info {
	unsigned short startPC;
	unsigned short lineNumber;
};

class LineNumberTableAttribute : public AttributeHandler {
protected:
	unsigned short lineNumberTableLength;
	line_number_info *lineNumberTable;
	
public:
	LineNumberTableAttribute(JavaStream *streamLoader, ConstPoolItem **iConstPool, unsigned long iLength, Java *iParent);
	virtual ~LineNumberTableAttribute();
};

struct local_variable_info {
	unsigned short startPC;
	unsigned short length;
	unsigned short nameIndex;
	unsigned short descriptorIndex;
	unsigned short index;
};

class LocalVariableTableAttribute : public AttributeHandler {
protected:
	unsigned short localVariableTableLength;
	local_variable_info *localVariableTable;
	
public:
	LocalVariableTableAttribute(JavaStream *streamLoader, ConstPoolItem **iConstPool, unsigned long iLength, Java *iParent);
	virtual ~LocalVariableTableAttribute();
};

class DeprecatedAttribute : public SyntheticAttribute {
public:
	DeprecatedAttribute(JavaStream *streamLoader, ConstPoolItem **iConstPool, unsigned long iLength, Java *iParent);
	virtual ~DeprecatedAttribute();
};

class AttributeInfo {
protected:
	int type;
	ConstPoolItem **constPool;
	unsigned short attributeNameIndex;
	unsigned long attributeLength;
	AttributeHandler *handler;
	Java *parent;
	
public:
	AttributeInfo(JavaStream *streamLoader, ConstPoolItem **iConstPool, Java *iParent);
	virtual ~AttributeInfo();
	
	virtual int isConstantValue();
	virtual int isCode();
	virtual int isExceptions();
	virtual int isInnerClasses();
	virtual int isSynthetic();
	virtual int isSourceFile();
	virtual int isLineNumberTable();
	virtual int isLocalVariableTable();
	virtual int isDeprecated();
	virtual int getType();
	
	virtual unsigned long getLength();
	
	virtual AttributeHandler *getAttribute();
	virtual CodeAttribute *getCodeAttribute();
	virtual ConstantValueAttribute *getConstantValueAttribute();
};

class ObjectInfo;
class ObjectField;

class FieldInfo {
protected:
	ConstPoolItem **constPool;
	unsigned short accessFlags;
	unsigned short nameIndex;
	unsigned short descriptorIndex;
	unsigned short attributesCount;
	AttributeInfo **attributes;
	Java *parent;
	int specifierID;
	
public:
	FieldInfo(JavaStream *streamLoader, ConstPoolItem **iConstPool, Java *iParent);
	virtual ~FieldInfo();
	
	virtual int isPublic();
	virtual int isPrivate();
	virtual int isProtected();
	virtual int isStatic();
	virtual int isFinal();
	virtual int isVolatile();
	virtual int isTransient();
	
	virtual char *getName();
	virtual char *getDescriptor();
	virtual unsigned short getNameIndex();
	virtual unsigned short getDescriptorIndex();
	
	virtual void registerName();
	
	virtual void addObjectField(ObjectInfo *objInstance);
};

class MethodInfo : public FieldInfo {
public:
	MethodInfo(JavaStream *streamLoader, ConstPoolItem **iConstPool, Java *iParent);
	virtual ~MethodInfo();
	
	virtual int isSynchronized();
	virtual int isNative();
	virtual int isAbstract();
	virtual int isStrict();
	
	virtual void registerName();
	
	virtual CodeAttribute *getCode();
	virtual unsigned long runMethod(Frame *callerFrame);
};

class Java {
protected:
	int status;
	
	unsigned long classHashRef;
	
	unsigned long magic;
	unsigned short minorVersion;
	unsigned short majorVersion;
	unsigned short constPoolCount;
	ConstPoolItem **constPool;
	unsigned short accessFlags;
	unsigned short thisClass;
	unsigned short superClass;
	unsigned short interfacesCount;
	unsigned short *interfaces;
	unsigned short fieldsCount;
	FieldInfo **fields;
	unsigned short methodsCount;
	MethodInfo **methods;
	unsigned short attributesCount;
	AttributeInfo **attributes;
	
	void initVars();
	
public:
	Java();
	Java(char *fileName);
	virtual ~Java();
	
	virtual void load();
	virtual void load(JavaStream *streamLoader);
	virtual void link();
	virtual void verify();
	virtual void initialize();
	virtual void initializeStaticFields(ObjectInfo *objInf);
	
	virtual void *sendMessage(int messageType, unsigned long hashRef, char *message, unsigned long size);
	virtual void *sendMessage(int messageType, unsigned long hashRef, char *message);
	
	virtual unsigned long runMethod(char *methodName, Frame *callerFrame);
	virtual unsigned long runMethod(int methodNum, Frame *callerFrame);
	
	virtual CodeAttribute *getMethod(char *methodName);
	
	virtual int getConstNameSize(int index);
	virtual void getConstName(int index, char *buffer);
	
	virtual unsigned long instantiate();
	virtual void addObjectFields(ObjectInfo *objInstance);
	virtual ObjectField *getStaticField(char *fieldName, char *fieldDescriptor);
	
	virtual char *getSuperClass();
	virtual char *getClassName();
	
	virtual unsigned long getClassObject();
	
	virtual int isSuperClass(char *className);
	virtual int checkCast(char *className);
	virtual int instanceOf(char *className);
	
	virtual unsigned long newException(char *className, Frame *exceptionFrame);
	
	virtual int isPublic();
	virtual int isFinal();
	virtual int isSuper();
	virtual int isInterface();
	virtual int isAbstract();
	
	virtual char *turnToCString(unsigned long hashRef);
	
	virtual void printClassInfo();
	virtual void printClassInfo(int disassemble);
	virtual void printConstPool();
	virtual void printFields();
	virtual void printMethods(int disassemble);
};

class PackageLoader {
public:
	PackageLoader();
	virtual ~PackageLoader();
	
	virtual int handleClass(char *className);
	virtual Java *loadClass(char *className);
};

extern int debug;

#endif