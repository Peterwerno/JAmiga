/*
 * Java.cpp
 *
 * This file codes the Java Class and the
 * PackageLoader-Class. Both are the generic base-
 * Classes for different subclasses that implement
 * Java-Native-Classes (class Java) and their
 * respective Loaders (class PackageLoader) **
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <debug.h>
#include <clib/exec_protos.h>
#include <clib/dos_protos.h>
#include <clib/alib_protos.h>

#include "Java.h"
#include "JavaStream.h"
#include "native/java/lang/reflect.h"
#include "java_lang.h"
#include "monitor.h"
#include "Mnemonics.h"
#include "JIT.h"

#ifdef DEBUG
#define D(x) x
#else
#define D(x)
#endif

int debug = 0;

/*
 * JJJJJ  AAA  V   V  AAA
 *     J A   A V   V A   A
 *     J AAAAA V   V AAAAA
 * J   J A   A  V V  A   A
 *  JJJ  A   A   V   A   A
 */
//<

Java::Java() {
	initVars();
}

Java::Java(char *fileName) {
	initVars();
	JavaStream *loadStream = new JavaFileStream(fileName);
	load(loadStream);
	delete loadStream;
}

Java::~Java() {
	int i;
	if(constPool) {
		for(i=0; i<constPoolCount; i++) {
			if(constPool[i]) delete constPool[i];
		}

		delete[] constPool;
	}

	if(interfaces) delete[] interfaces;

	if(fields) {
		for(i=0; i<fieldsCount; i++) {
			delete fields[i];
		}
		delete[] fields;
	}

	if(methods) {
		for(i=0; i<methodsCount; i++) {
			delete methods[i];
		}
		delete[] methods;
	}

	if(attributes) {
		for(i=0; i<attributesCount; i++) {
			delete attributes[i];
		}

		delete[] attributes;
	}
}

void Java::initVars() {
	status			= 0x00;
	classHashRef	= 0xFF000000L;

	magic				= 0L;
	minorVersion	= 0;
	majorVersion	= 0;
	constPoolCount	= 0;
	constPool		= NULL;
	accessFlags		= 0;
	thisClass		= 0;
	superClass		= 0;
	interfacesCount= 0;
	interfaces		= NULL;
	fieldsCount		= 0;
	fields			= NULL;
	methodsCount	= 0;
	methods			= NULL;
	attributesCount= 0;
	attributes		= NULL;
}

void Java::load() {
	if(status & JAVA_STATUS_LOADED) return;
	status |= JAVA_STATUS_LOADED | JAVA_STATUS_ERROR;

	// This may be overwritten later to support classloaders!!
}

void Java::load(JavaStream *streamLoader) {
	int i;

	if(status & JAVA_STATUS_LOADED) return;
	status |= JAVA_STATUS_LOADED;

	initVars();

	if(streamLoader) {
		magic = streamLoader->readLong();
		if(magic != 0xCAFEBABE) {
			status |= JAVA_STATUS_ERROR;
			return;
		}

		minorVersion   = streamLoader->readWord();
		majorVersion   = streamLoader->readWord();
		constPoolCount = streamLoader->readWord();
		if(constPoolCount > 0) {
			constPool = new ConstPoolItem *[constPoolCount];
			constPool[0] = NULL;
			for(i=1; i<constPoolCount; i++) {
				constPool[i] = new ConstPoolItem(streamLoader);
				if(constPool[i]->isLong() || constPool[i]->isDouble()) {
					constPool[++i] = NULL;
				}
			}
		}
		accessFlags		= streamLoader->readWord();
		thisClass		= streamLoader->readWord();
		superClass		= streamLoader->readWord();
		interfacesCount= streamLoader->readWord();
		if(interfacesCount > 0) {
			interfaces = new unsigned short[interfacesCount];
			for(i=0; i<interfacesCount; i++) {
				interfaces[i] = streamLoader->readWord();
			}
		}

		fieldsCount		= streamLoader->readWord();
		if(fieldsCount > 0) {
			fields = new FieldInfo *[fieldsCount];
			for(i=0; i<fieldsCount; i++) {
				fields[i] = new FieldInfo(streamLoader, constPool, this);
				fields[i]->registerName();
			}
		}

		methodsCount	= streamLoader->readWord();
		if(methodsCount > 0) {
			methods = new MethodInfo *[methodsCount];
			for(i=0; i<methodsCount; i++) {
				methods[i] = new MethodInfo(streamLoader, constPool, this);
				methods[i]->registerName();
			}
		}

		attributesCount= streamLoader->readWord();
		if(attributesCount > 0) {
			attributes = new AttributeInfo *[attributesCount];
			for(i=0; i<attributesCount; i++) {
				attributes[i] = new AttributeInfo(streamLoader, constPool, this);
			}
		}
	}
	else
		status |= JAVA_STATUS_ERROR;
}

void Java::verify() {
	if(status & JAVA_STATUS_VERIFIED) return;
	status |= JAVA_STATUS_VERIFIED;
	if(!(status & JAVA_STATUS_LOADED)) load();

	// Do the verification here!

}

void Java::link() {
	if(status & JAVA_STATUS_LINKED) return;
	status |= JAVA_STATUS_LINKED;
	if(!(status & JAVA_STATUS_VERIFIED)) verify();

	// Link superclass:

	if(superClass) {
		char *supClName = new char[getConstNameSize(superClass)+1];
		getConstName(superClass, supClName);
		if(!globalClassStack->hasClass(supClName))
			globalClassStack->loadClass(supClName);
		delete[] supClName;
	}

	// Link Interfaces:

	for(int i=0; i<interfacesCount; i++) {
		char *interfaceName = new char[getConstNameSize(interfaces[i])+1];
		getConstName(interfaces[i], interfaceName);
		if(!globalClassStack->hasClass(interfaceName));
			globalClassStack->loadClass(interfaceName);
		delete[] interfaceName;
	}

	// If static linking, then code this here!
}

void Java::initialize() {
	if((status & JAVA_STATUS_INITIALIZED) != 0) return;
	status |= JAVA_STATUS_INITIALIZED;
	if(!(status & JAVA_STATUS_LINKED)) link();

	if(classHashRef == 0xFF000000L) {
		// If no class-Object exists, create one!

		Java *classClass = globalClassStack->getClass("java/lang/Class");

		if(classClass) {
			classHashRef = globalObjectStack->getNewInstance(classClass);
		}
	}

	if(superClass) {
		Java *superCl = globalClassStack->getClass(getSuperClass());
		if(superCl) {
			superCl->initialize();
		}
	}

	for(int interf=0; interf<interfacesCount; interf++) {
		if(constPool[interfaces[interf]]->isClass()) {
			unsigned short helps = constPool[interfaces[interf]]->getWord();
			Java *interfClass = globalClassStack->getClass(constPool[helps]->getCString());
			if(interfClass)
				interfClass->initialize();
		}
	}


	ObjectInfo *objInf = globalObjectStack->getObjectInfo(classHashRef);

	if(objInf) {
		char *className = new char[getConstNameSize(thisClass)+1];
		getConstName(thisClass, className);

		objInf->addField("<classname>", "G");
		ObjectField *theField = objInf->getField("<classname>");
		if(theField) theField->setGeneric(className);
		objInf->addField("<classloader>", "G");
		theField = objInf->getField("<classloader>");
		className = new char[22];
		strcpy(className, "java/lang/ClassLoader");
		if(theField) theField->setGeneric(className);

		initializeStaticFields(objInf);

		Frame *myFrame = globalFrameStack->getNewFrame(100,100,NULL,0L);
		runMethod("<clinit>()V", myFrame);
		globalFrameStack->removeFrame(myFrame);
	}
}

void Java::initializeStaticFields(ObjectInfo *objInf) {
	if(!(status & JAVA_STATUS_INITIALIZED)) initialize();

	if(superClass) {
		char *supClName = new char[getConstNameSize(superClass)+1];
		getConstName(superClass, supClName);

		Java *superClassClass = globalClassStack->getClass(supClName);

		if(superClassClass)
			superClassClass->initializeStaticFields(objInf);

		delete[] supClName;
	}

	if(objInf) {
		for(int i=0; i<fieldsCount; i++) {
			if(fields[i]->isStatic()) {
				fields[i]->addObjectField(objInf);
			}
		}
	}
}

void *Java::sendMessage(int messageType, unsigned long hashRef, char *message) {
	return sendMessage(messageType, hashRef, message, 0L);
}

void *Java::sendMessage(int messageType, unsigned long hashRef, char *message, unsigned long size) {
	struct MsgPort *mainport;
	struct MsgPort *replyport;
	struct Message *replyMsg;
	struct java_message *mainMsg = new java_message;
	ULONG mysignal;

	void *retVal = NULL;

	if(mainMsg) {
		mainMsg->amigaMessage.mn_Length = sizeof(struct java_message);
		mainMsg->messageType   = messageType;
		mainMsg->hashRef       = hashRef;
		mainMsg->sizeRef		  = size;
		mainMsg->message		  = message;

		if(replyport = CreatePort(NULL,0)) {
			mysignal = 1L << replyport->mp_SigBit;
			if(mainport = getGlobalPort()) {
				mainMsg->amigaMessage.mn_Node.ln_Name = NULL;
				mainMsg->amigaMessage.mn_ReplyPort = replyport;

				// Send message to syncer
				PutMsg(mainport, (Message *)mainMsg);

				// Now wait for reply
				WaitPort(replyport);

				while(replyMsg = GetMsg(replyport));
			}
			DeletePort(replyport);
		}

		retVal = (void *)mainMsg->message;

		delete mainMsg;
	}

	return retVal;
}

int inInit = 0;

unsigned long Java::runMethod(char *methodName, Frame *callerFrame) {
	if(!(status & JAVA_STATUS_INITIALIZED)) initialize();

#ifdef JDEBUG
	if(debug) {
		if(!strcmp(methodName, "<clinit>()")) inInit++;
		if(!inInit) D( kprintf("Running JAVA (%s) %s\n", getClassName(), methodName) );
	}
#endif

	for(int i=0; i<methodsCount; i++) {
		char *fullName;
		int size = strlen(methods[i]->getName()) + strlen(methods[i]->getDescriptor()) + 1;

		fullName = new char[size];

		strcpy(fullName, methods[i]->getName());
		strcat(fullName, methods[i]->getDescriptor());

		if(!strcmp(fullName, methodName)) {
			delete[] fullName;
			int retVal = runMethod(i, callerFrame);
#ifdef JDEBUG
			if(debug) if(!strcmp(methodName, "<clinit>()")) inInit--;
#endif
			return retVal;
		}

		delete[] fullName;
	}

	if(superClass && (methodName[0] != '<')) {
		Java *supCl = globalClassStack->getClass(getSuperClass());
		if(supCl) {
			int retVal = supCl->runMethod(methodName, callerFrame);
#ifdef JDEBUG
			if(debug) if(!strcmp(methodName, "<clinit>()")) inInit--;
#endif
			return retVal;
		}
	}

	if(strcmp("<clinit>()V", methodName))
		return newException("java/lang/NoSuchMethodError", callerFrame);
	else {
#ifdef JDEBUG
		if(debug) inInit--;
#endif
		return 0L;
	}
}

unsigned long Java::runMethod(int methodNum, Frame *callerFrame) {
	if(!(status & JAVA_STATUS_INITIALIZED)) initialize();

	if((methodNum >= 0) && (methodNum < methodsCount)) {
		return methods[methodNum]->runMethod(callerFrame);
	}

	return 0L;
}

CodeAttribute *Java::getMethod(char *methodName) {
	for(int i=0; i<methodsCount; i++) {
		char *fullName;
		int size = strlen(methods[i]->getName()) + strlen(methods[i]->getDescriptor()) + 1;

		fullName = new char[size];

		strcpy(fullName, methods[i]->getName());
		strcat(fullName, methods[i]->getDescriptor());

		if(!strcmp(fullName, methodName)) return methods[i]->getCode();

		delete[] fullName;
	}

	return NULL;
}

unsigned long Java::instantiate() {
	if(!(status & JAVA_STATUS_INITIALIZED)) initialize();
	unsigned long retVal = globalObjectStack->getNewInstance(this);

	if((retVal & 0xFF000000L) == 0xFE000000L) {
		ObjectInfo *help = globalObjectStack->getObjectInfo(retVal);
		if(help) addObjectFields(help);
	}

	return retVal;
}

void Java::addObjectFields(ObjectInfo *objInstance) {
	// First add and initialize the superclass's fields
	if(superClass) {
		char *supClName = new char[getConstNameSize(superClass)+2];
		getConstName(superClass, supClName);
		Java *supCl = globalClassStack->getClass(supClName);
		delete[] supClName;

		if(supCl) {
			supCl->addObjectFields(objInstance);
		}
	}

	// then add any new fields (only non-static ones):
	if(fieldsCount && fields) {
		for(int i=0; i<fieldsCount; i++) {
			if(!fields[i]->isStatic()) {
				fields[i]->addObjectField(objInstance);
			}
		}
	}
}

/* getStaticField
 *
 * This Method finds a given static field and
 * returns its ObjectField
 */

ObjectField *Java::getStaticField(char *fieldName, char *fieldDescriptor) {
	if(!(status & JAVA_STATUS_INITIALIZED)) initialize();
	ObjectInfo *objInf = globalObjectStack->getObjectInfo(classHashRef);
	if(objInf) {
		return objInf->getField(fieldName);
	}
	return NULL;
}

/* getClassName
 *
 * returns a pointer to the class-Name
 * Do NOT delete this pointer from memory !!!
 */

char *Java::getClassName() {
	if(thisClass) {
		unsigned short help = constPool[thisClass]->getWord();
		if(constPool[help]->isUtf8()) return constPool[help]->getCString();
	}
	return NULL;
}

/* getSuperClass
 *
 * returns a pointer to the superclass-Name
 * Do NOT delete this pointer from memory !!!
 */

char *Java::getSuperClass() {
	if(superClass) {
		if(constPool[superClass]->isClass()) {
			unsigned short help = constPool[superClass]->getWord();
			if(constPool[help]->isUtf8()) return constPool[help]->getCString();
		}
	}
	return NULL;
}

/* getClassObject
 *
 * returns the object-reference representing
 * the java/lang/Class - class|s object that
 * represents the class! (wow this is weird!)
 */

unsigned long Java::getClassObject() {
	if(!(status & JAVA_STATUS_INITIALIZED)) initialize();

	return classHashRef;
}

/* isSuperClass
 *
 * returns true, if the given name is a superclass
 * of the current class.
 * This Method is required by invokespecial ...
 */

int Java::isSuperClass(char *className) {
	if(!strcmp(getClassName(), className)) return 0;
	return checkCast(className);
}

/* checkCast
 *
 * checks, if the current class can be cast
 * into the named other class. Returns 1 or 0
 */

int Java::checkCast(char *className) {
#ifdef JDEBUG
	if(debug) {
		Forbid();
		printf("Checking cast into %s\n", className);
		printf("This class: %s, superclass: %s\n", getClassName(), getSuperClass());
		Permit();
	}
#endif
	// Check direct class or superclass
	if(!strcmp(getClassName(), className)) return 1;
	if(superClass) if(!strcmp(getSuperClass(), className)) return 1;

	// Recursively Check Superclass(es)
	if(superClass) {
		Java *clObj = globalClassStack->getClass(getSuperClass());
		if(clObj) {
			if(clObj->checkCast(className)) return 1;
		}
	}

	// Finally Check Interface(s)
	for(int i=0; i<interfacesCount; i++) {
		if(constPool[interfaces[i]]->isClass()) {
			unsigned short nameIndex = constPool[interfaces[i]]->getWord();
			if(constPool[nameIndex]->isUtf8()) {
				if(!strcmp(constPool[nameIndex]->getCString(), className)) return 1;

				// Recursively Check Interface(s)

				Java *clObj = globalClassStack->getClass(constPool[nameIndex]->getCString());
				if(clObj) {
					if(clObj->checkCast(className)) return 1;
				}
			}
		}
	}

	// Okay, no match found, so no cast possible!
	return 0;
}

/* instanceOf
 *
 * returns, wether the current class is an
 * instance of the given class-name
 */

int Java::instanceOf(char *className) {
	// I do not see a difference here ... walk into the light, Alice :-)
	return checkCast(className);
}

int Java::getConstNameSize(int index) {
	if((index > 0) && (index <=constPoolCount)) {
		switch(constPool[index]->getPoolType()) {
			case JAVA_CONST_CLASS:
			case JAVA_CONST_STRING:
				return getConstNameSize(constPool[index]->getWord());

			case JAVA_CONST_FIELDREF:
			case JAVA_CONST_METHODREF:
			case JAVA_CONST_INTERFACEMETHODREF:
			case JAVA_CONST_NAMEANDTYPE:
				return
					getConstNameSize(constPool[index]->getWord()) + 1 +
					getConstNameSize(constPool[index]->getWord2());

			case JAVA_CONST_INTEGER:
			case JAVA_CONST_FLOAT:
				return 32;

			case JAVA_CONST_LONG:
			case JAVA_CONST_DOUBLE:
				return 64;
			case JAVA_CONST_UTF8:
				return strlen(constPool[index]->getCString());
		}
	}
	return 0;
}

/* newException
 *
 * Makes throwing Exceptions a littlebit easier
 */

unsigned long Java::newException(char *className, Frame *exceptionFrame) {
	if(!globalClassStack->hasClass(className))
		globalClassStack->loadClass(className);

	Java *exc = globalClassStack->getClass(className);

	if(exc) {
		unsigned long excRef = exc->instantiate();
		exceptionFrame->push(excRef);
		exc->runMethod("<init>()V", exceptionFrame);
		return excRef;
	}
	else
		return 0xFF000000L;
//		return newException("java/lang/VirtualMachineError", exceptionFrame);
}

void Java::getConstName(int index, char *buffer) {
	if((index > 0) && (index <= constPoolCount)) {
		switch(constPool[index]->getPoolType()) {
			case JAVA_CONST_CLASS:
			case JAVA_CONST_STRING:
				getConstName(constPool[index]->getWord(), buffer);
				break;

			case JAVA_CONST_FIELDREF:
			case JAVA_CONST_METHODREF:
			case JAVA_CONST_INTERFACEMETHODREF:
			case JAVA_CONST_NAMEANDTYPE:
				getConstName(constPool[index]->getWord(), buffer);
				strcat(buffer, ".");
				getConstName(constPool[index]->getWord2(), &(buffer[strlen(buffer)]));
				break;

			case JAVA_CONST_INTEGER:
				sprintf(buffer, "%i", (int)constPool[index]->getLong());
				break;

			case JAVA_CONST_FLOAT:
			case JAVA_CONST_DOUBLE:
				strcpy(buffer, "0.0 - not coded");
				break;

			case JAVA_CONST_LONG:
				strcpy(buffer, "0 - not coded");
				break;

			case JAVA_CONST_UTF8:
				strcpy(buffer, constPool[index]->getCString());
				break;
		}
	}
}

int Java::isPublic() {
	if(accessFlags && JAVA_FLAG_PUBLIC) return 1;
	return 0;
}

int Java::isFinal() {
	if(accessFlags && JAVA_FLAG_FINAL) return 1;
	return 0;
}

int Java::isSuper() {
	if(accessFlags && JAVA_FLAG_SUPER) return 1;
	return 0;
}

int Java::isInterface() {
	if(accessFlags && JAVA_FLAG_INTERFACE) return 1;
	return 0;
}

int Java::isAbstract() {
	if(accessFlags && JAVA_FLAG_ABSTRACT) return 1;
	return 0;
}

void Java::printClassInfo() {
	printClassInfo(1);
}

void Java::printClassInfo(int disassemble) {
	Forbid();
	char *buffer = NULL;

	printf("================================\n");
	buffer = new char[getConstNameSize(thisClass)+2];
	if(buffer) {
		strcpy(buffer, "");
		getConstName(thisClass, buffer);
		printf("Classfile: (%i) %s\n", (int)thisClass, buffer);
		delete[] buffer;
		buffer = NULL;
	}

	if(superClass) {
		buffer = new char[getConstNameSize(superClass)+2];
		if(buffer) {
			strcpy(buffer, "");
			getConstName(superClass, buffer);
			printf("Superclass: (%i) %s\n", (int)superClass, buffer);
		}
	}
	printf("Classfile-Version: %i.%i\n", (int)majorVersion, (int)minorVersion);
	printf("Access-Flags: %i\n", (int)accessFlags);
	printf("--------------------------------\n");
	printConstPool();
	printf("--------------------------------\n");
	printFields();
	printf("--------------------------------\n");
	printMethods(disassemble);

	Permit();
}

void Java::printConstPool() {
	Forbid();
	printf("There are %i constant Pool Entries\n", (int)constPoolCount);
	for(int i=1; i<constPoolCount; i++) {
		if(constPool[i]) {
			char *buffer;
			int len = getConstNameSize(i);
			if(len) {
				buffer = new char[len];
				strcpy(buffer, "");
				getConstName(i, buffer);
				printf("CP Item #%i: %s\n", i, buffer);
				delete[] buffer;
			}
		}
	}
	Permit();
}

void Java::printFields() {
	Forbid();
	printf("There are %i Fields\n", (int)fieldsCount);
	for(int i=0; i<fieldsCount; i++) {
		printf("Field #%i: %s\n", (int)i, fields[i]->getName());
		printf("  Access-Flags: ");
		if(fields[i]->isPublic()) printf("public ");
		if(fields[i]->isPrivate()) printf("private ");
		if(fields[i]->isProtected()) printf("protected ");
		if(fields[i]->isStatic()) printf("static ");
		if(fields[i]->isFinal()) printf("final ");
		if(fields[i]->isVolatile()) printf("volatile ");
		if(fields[i]->isTransient()) printf("transient ");
		printf("\n");
		printf("  Descriptor (%i): %s\n", (int)fields[i]->getDescriptorIndex(), fields[i]->getDescriptor());
	}
	Permit();
}

void Java::printMethods(int disassemble) {
	Forbid();
	printf("There are %i Methods\n", (int)methodsCount);
	for(int i=0; i<methodsCount; i++) {
		printf("Method #%i: %s%s\n", (int)i, methods[i]->getName(), methods[i]->getDescriptor());
		printf("  Access-Flags: ");
		if(methods[i]->isPublic()) printf("public ");
		if(methods[i]->isPrivate()) printf("private ");
		if(methods[i]->isProtected()) printf("protected ");
		if(methods[i]->isStatic()) printf("static ");
		if(methods[i]->isFinal()) printf("final ");
		if(methods[i]->isSynchronized()) printf("synchronized ");
		if(methods[i]->isNative()) printf("native ");
		if(methods[i]->isAbstract()) printf("abstract ");
		if(methods[i]->isStrict()) printf("strict ");
		printf("\n");
		if(disassemble) {
			// Disassemble code
			CodeAttribute *help = methods[i]->getCode();
			if(help) {
				printf("    DISASSEMBLING:\n");
				help->disassembleCode();
			}
		}
	}
	Permit();
}
//>
/*
 * PPPP   AAA   CCCC K   K  AAA   GGGG EEEEE L      OOO   AAA  DDDD  EEEEE RRRR
 * P   P A   A C     K  K  A   A G     E     L     O   O A   A D   D E     R   R
 * PPPP  AAAAA C     KKK   AAAAA G  GG EEE   L     O   O AAAAA D   D EEE   RRRR
 * P     A   A C     K  K  A   A G   G E     L     O   O A   A D   D E     R   R
 * P     A   A  CCCC K   K A   A  GGGG EEEEE LLLLL  OOO  A   A DDDD  EEEEE R   R
 */

PackageLoader::PackageLoader() {
	// Do Nothing
}

PackageLoader::~PackageLoader() {
	// Do Nothing
}

int PackageLoader::handleClass(char *className) {
	return 0;
}

Java *PackageLoader::loadClass(char *className) {
	return NULL;
}

/*
 *  CCCC  OOO  N   N  SSSS TTTTT PPPP   OOO   OOO  L     III TTTTT EEEEE M   M
 * C     O   O NN  N S       T   P   P O   O O   O L      I    T   E     MM MM
 * C     O   O N N N  SSS    T   PPPP  O   O O   O L      I    T   EEE   M M M
 * C     O   O N  NN     S   T   P     O   O O   O L      I    T   E     M   M
 *  CCCC  OOO  N   N SSSS    T   P      OOO   OOO  LLLLL III   T   EEEEE M   M
 */

/* ConstPoolItem
 *
 * This is the Constructor. It will load a constant-
 * Pool Item from the Stream.
 */

ConstPoolItem::ConstPoolItem(JavaStream *streamLoader) {
	int i;

	type = JAVA_CONST_NONE;
	wordValue = 0;
	longValue = 0L;
	strValue = NULL;
	for(i=0; i<8; qWordValue[i++] = 0x00);

	if(streamLoader) {
		type = streamLoader->readByte();

		switch(type) {
			case JAVA_CONST_CLASS:
			case JAVA_CONST_STRING:
				wordValue = streamLoader->readWord();
				break;
			case JAVA_CONST_FIELDREF:
			case JAVA_CONST_METHODREF:
			case JAVA_CONST_INTERFACEMETHODREF:
			case JAVA_CONST_NAMEANDTYPE:
				wordValue = streamLoader->readWord();
				wordValue2= streamLoader->readWord();
				break;
			case JAVA_CONST_INTEGER:
			case JAVA_CONST_FLOAT:
				longValue = streamLoader->readLong();
				break;
			case JAVA_CONST_LONG:
			case JAVA_CONST_DOUBLE:
				for(i=0; i<8; qWordValue[i++]=streamLoader->readByte());
				break;
			case JAVA_CONST_UTF8:
				wordValue = streamLoader->readWord();
				strValue = new unsigned char[wordValue+1];
				for(i=0; i<wordValue; strValue[i++]=streamLoader->readByte());
				// For this being C, add a "null termination"
				strValue[wordValue] = 0x00;
				break;
		}
	}
}

/* Destructor ConstPoolItem
 *
 * The Destructor needs to free up memory, if the
 * Const Pool Item was a UTF8-String!
 */

ConstPoolItem::~ConstPoolItem() {
	if(strValue) delete[] strValue;
}

/* getPoolType
 *
 * This method returns the pool-item type
 */

int ConstPoolItem::getPoolType() {
	return type;
}

/* isClass
 *
 * This Method returns 1, if the pool-item is of
 * type "CLASS"
 */

int ConstPoolItem::isClass() {
	return type == JAVA_CONST_CLASS;
}

/* isFieldRef
 *
 * This Method returns 1, if the pool-item is of
 * type "FieldRef"
 */

int ConstPoolItem::isFieldRef() {
	return type == JAVA_CONST_FIELDREF;
}

/* isMethodRef
 *
 * This Method returns 1, if the pool-item is of
 * type "MethodRef"
 */

int ConstPoolItem::isMethodRef() {
	return type == JAVA_CONST_METHODREF;
}

/* isInterfaceMethodRef
 *
 * This Method returns 1, if the pool-item is of
 * type "InterfaceMethodRef"
 */

int ConstPoolItem::isInterfaceMethodRef() {
	return type == JAVA_CONST_INTERFACEMETHODREF;
}

/* isString
 *
 * This Method returns 1, if the pool-item is of
 * type "String"
 */

int ConstPoolItem::isString() {
	return type == JAVA_CONST_STRING;
}

/* isInteger
 *
 * This Method returns 1, if the pool-item is of
 * type "Integer"
 */

int ConstPoolItem::isInteger() {
	return type == JAVA_CONST_INTEGER;
}

/* isFloat
 *
 * This Method returns 1, if the Pool-item is of
 * type "Float"
 */

int ConstPoolItem::isFloat() {
	return type == JAVA_CONST_FLOAT;
}

/* isLong
 *
 * This Method returns 1, if the Pool-Item is of
 * type "Long"
 */

int ConstPoolItem::isLong() {
	return type == JAVA_CONST_LONG;
}

/* isDouble
 *
 * This Method returns 1, if the Pool-Item is of
 * type "Double"
 */

int ConstPoolItem::isDouble() {
	return type == JAVA_CONST_DOUBLE;
}

/* isNameAndType
 *
 * This Method returns 1, if the Pool-Item is of
 * type "Name and type"
 */

int ConstPoolItem::isNameAndType() {
	return type == JAVA_CONST_NAMEANDTYPE;
}

/* isUtf8
 *
 * This Method returns 1, if the Pool-Item is of
 * type "Utf8"
 */

int ConstPoolItem::isUtf8() {
	return type == JAVA_CONST_UTF8;
}

/* getUtf8Length
 *
 * This Method returns the number of WORDS that
 * a Utf8-encoded String would require
 */

int ConstPoolItem::getUtf8Length() {
	int retVal = 0;
	if(isUtf8() && strValue) {
		unsigned char *strIterator = strValue;
		while(*strIterator) {
			retVal++;
			if((*strIterator & 0xE0) == 0xC0) {
				// Special 2-byte code
				strIterator++;
			}
			else if((*strIterator & 0xF0) == 0xE0) {
				// Special 3-byte code
				strIterator++;
				if(*strIterator) strIterator++;
			}
			if(*strIterator) strIterator++;
		}
	}
	return retVal;
}

/* getUtf8String
 *
 * This Method fills the Buffer-parameter with the
 * DECODED String (i.e. in Unicode 16Bit-Style)
 */

void ConstPoolItem::getUtf8String(unsigned short *buffer) {
	int pos=0;
	unsigned short help;

	if(isUtf8() && strValue) {
		unsigned char *strIterator = strValue;
		while(*strIterator) {
			if((*strIterator & 0xF0) == 0xE0) {
				help = ((((unsigned short)*strIterator) & 0x1F) << 6);
				strIterator++;
				help +=((((unsigned short)*strIterator) & 0x3F));

				buffer[pos++] = help;
			}
			else if((*strIterator & 0xE0) == 0xC0) {
				help = ((((unsigned short)*strIterator) & 0x0F) << 12);
				strIterator++;
				help +=((((unsigned short)*strIterator) & 0x3F) << 6);
				if(*strIterator) strIterator++;
				help +=((((unsigned short)*strIterator) & 0x3F));

				buffer[pos++] = help;
			}
			else {
				buffer[pos++] = (unsigned short)*strIterator;
			}
			if(*strIterator) strIterator++;
		}
	}
}

/* getCString
 *
 * This Method returns the pointer to the internal
 * C-String in Utf8-Format.
 */

char *ConstPoolItem::getCString() {
	return (char *)strValue;
}

/* getWord
 *
 * returns the "first Word" variable
 */

unsigned short ConstPoolItem::getWord() {
	return wordValue;
}

/* getWord2
 *
 * returns the "second Word" value
 */

unsigned short ConstPoolItem::getWord2() {
	return wordValue2;
}

/* getLong
 *
 * Returns the 4-byte value
 */

unsigned long ConstPoolItem::getLong() {
	return longValue;
}

/* getQWord
 *
 * Returns the 8-byte value
 */

unsigned char *ConstPoolItem::getQWord() {
	return &(qWordValue[0]);
}

/*
 *  AAA  TTTTT TTTTT RRRR  III BBBB  U   U TTTTT EEEEE H   H  AAA  N   N DDDD  L     EEEEE RRRR
 * A   A   T     T   R   R  I  B   B U   U   T   E     H   H A   A NN  N D   D L     E     R   R
 * AAAAA   T     T   RRRR   I  BBBB  U   U   T   EEE   HHHHH AAAAA N N N D   D L     EEE   RRRR
 * A   A   T     T   R   R  I  B   B U   U   T   E     H   H A   A N  NN D   D L     E     R   R
 * A   A   T     T   R   R III BBBB   UUU    T   EEEEE H   H A   A N   N DDDD  LLLLL EEEEE R   R
 */

AttributeHandler::AttributeHandler(JavaStream *streamLoader, ConstPoolItem **iConstPool, unsigned long iLength, Java *iParent) {
	constPool = iConstPool;
	length    = iLength;
	parent    = iParent;
	dummyData = NULL;

	if(length) {
		dummyData = new unsigned char[length];

		for(unsigned long i=0; i<length; dummyData[i++] = streamLoader->readByte());
	}
}

AttributeHandler::~AttributeHandler() {
	if(dummyData && (length > 0)) delete[] dummyData;
}

/*
 *  CCCC  OOO  N   N  SSSS TTTTT  AAA  N   N TTTTT V   V  AAA  L     U   U EEEEE  AAA  TTTTT TTTTT RRRR  III BBBB  U   U TTTTT EEEEE
 * C     O   O NN  N S       T   A   A NN  N   T   V   V A   A L     U   U E     A   A   T     T   R   R  I  B   B U   U   T   E
 * C     O   O N N N  SSS    T   AAAAA N N N   T   V   V AAAAA L     U   U EEE   AAAAA   T     T   RRRR   I  BBBB  U   U   T   EEE
 * C     O   O N  NN     S   T   A   A N  NN   T    V V  A   A L     U   U E     A   A   T     T   R   R  I  B   B U   U   T   E
 *  CCCC  OOO  N   N SSSS    T   A   A N   N   T     V   A   A LLLLL  UUU  EEEEE A   A   T     T   R   R III BBBB   UUU    T   EEEEE
 */

ConstantValueAttribute::ConstantValueAttribute(JavaStream *streamLoader, ConstPoolItem **iConstPool, unsigned long iLength, Java *iParent) : AttributeHandler(streamLoader, iConstPool, 0L, iParent) {
	if(iLength == 2)
		constantValueIndex = streamLoader->readWord();
	else {
		constantValueIndex = 0;
		for(unsigned long i=0; i<iLength; i++) streamLoader->readByte();
	}
}

ConstantValueAttribute::~ConstantValueAttribute() {
	// Hmmm ... DUNNO !!
}

unsigned short ConstantValueAttribute::getConstPoolIndex() {
	return constantValueIndex;
}

/*
 *  CCCC  OOO  DDDD  EEEEE  AAA  TTTTT TTTTT RRRR  III BBBB  U   U TTTTT EEEEE
 * C     O   O D   D E     A   A   T     T   R   R  I  B   B U   U   T   E
 * C     O   O D   D EEE   AAAAA   T     T   RRRR   I  BBBB  U   U   T   EEE
 * C     O   O D   D E     A   A   T     T   R   R  I  B   B U   U   T   E
 *  CCCC  OOO  DDDD  EEEEE A   A   T     T   R   R III BBBB   UUU    T   EEEEE
 */

CodeAttribute::CodeAttribute(JavaStream *streamLoader, ConstPoolItem **iConstPool, unsigned long iLength, Java *iParent) : AttributeHandler(streamLoader, iConstPool, 0L, iParent) {
	unsigned long lLength = iLength;
	unsigned long count;
	int i;

	if(lLength >= 8L) {
		maxStack		= streamLoader->readWord();
		maxLocals	= streamLoader->readWord();
		codeLength	= streamLoader->readLong();
		lLength -= 8L;
	}

	if(lLength >= codeLength) {
		code = new unsigned char[codeLength];
		for(count=0; count<codeLength; code[count++] = streamLoader->readByte());
		lLength -= codeLength;
	}

	if(lLength >= 2L) {
		exceptionTableLength = streamLoader->readWord();
		lLength -= 2L;
	}

	if(lLength >= (sizeof(struct exception_table) * exceptionTableLength)) {
		exceptionTable = new exception_table[exceptionTableLength];
		for(i=0; i<exceptionTableLength; i++) {
			exceptionTable[i].startPC	= streamLoader->readWord();
			exceptionTable[i].endPC		= streamLoader->readWord();
			exceptionTable[i].handlerPC= streamLoader->readWord();
			exceptionTable[i].catchType= streamLoader->readWord();
		}
		lLength -= (unsigned long)sizeof(struct exception_table) * (unsigned long)exceptionTableLength;
	}

	if(lLength >= 2L) {
		attributesCount = streamLoader->readWord();
		lLength -= 2L;
	}

	if(lLength > 0L) {
		attributes = new AttributeInfo *[attributesCount];
		for(i=0; i<attributesCount; i++) {
			attributes[i] = new AttributeInfo(streamLoader, constPool, parent);
			lLength -= 6L;
			lLength -= attributes[i]->getLength();
		}
	}

	if(lLength > 0L) {
		// Empty out all extra bytes!
		for(count=0; count <lLength; count++) streamLoader->readByte();
	}
}

/* Destructor CodeAttribute
 *
 * Remove all memory that was extra needed
 */

CodeAttribute::~CodeAttribute() {
	if(code && (codeLength > 0L)) delete[] code;
	if(exceptionTable && (exceptionTableLength > 0)) delete[] exceptionTable;
	if(attributes && (attributesCount > 0)) {
		for(int i=0; i<attributesCount; delete attributes[i++]);
		delete[] attributes;
	}
}

/* getMaxStack
 *
 * returns the maxStack-Entry of this Code-
 * Attribute
 */

unsigned short CodeAttribute::getMaxStack() {
	return maxStack;
}

/* getMaxLocals
 *
 * returns the maxLocals-Entry of this Code-
 * Attribute
 */

unsigned short CodeAttribute::getMaxLocals() {
	return maxLocals;
}

/* run
 *
 * this Method will interpret the Java Bytecode
 */

unsigned long CodeAttribute::run(Frame *methodFrame) {
	int stop=0;
	int wide=0;
	unsigned long pc = 0L;
	unsigned short helps = 0;
	unsigned long  helpl = 0L;
	unsigned long exception = 0L;

	if(codeLength <= 0L) {
		D( kprintf("Native method called (%s) !!!\n", parent->getClassName()) );
		return 0xFF000000L; //newException("java/lang/NoSuchMethorError", callerFrame);
	}

	while(!stop) {
		if(exception) {
			ObjectInfo *excInf = globalObjectStack->getObjectInfo(exception);
			if(excInf) {
#ifdef JDEBUG
				if(debug) {
					Forbid();
					printf("EXCEPTION THROWN!\n");
					Permit();
				}
#endif
				Java *excCl = excInf->getClassHandler();
				if(excCl) {
					for(int i=0; i<exceptionTableLength; i++) {
						if((pc >= exceptionTable[i].startPC) && (pc <= exceptionTable[i].endPC)) {
							// Exception found, so check if we need to catch it!
							if(exceptionTable[i].catchType) {
								if(constPool[exceptionTable[i].catchType]->isClass()) {
									unsigned short clName = constPool[exceptionTable[i].catchType]->getWord();
									if(excCl->checkCast(constPool[clName]->getCString())) {
										methodFrame->push(exception);
										exception = 0L;
										pc = exceptionTable[i].handlerPC;
										break;
									}
								}
							}
							else {
								methodFrame->push(exception);
								exception = 0L;
								pc = exceptionTable[i].handlerPC;
								break;
							}
						}
					}
				}
			}
			if(exception) return exception;
		}
#ifdef JDEBUG
		if(debug) {
			Forbid();
			printf("Pos: %5i, Code: %3i (%s) CL: %s\n", (int)pc, (int)code[pc], mnemonics[((int)code[pc]) & 0xff], parent->getClassName());
			Permit();
			if(debug > 1) Delay(25);
		}
#endif
		switch(code[pc]) {
			case 0x00:	// nop
				pc++;
				break;
			case 0x01:	// aconst_null
				methodFrame->push(0xFF000000L);
				pc++;
				break;
			case 0x02:	// iconst_m1
				methodFrame->push(-1L);
				pc++;
				break;
			case 0x03:	// iconst_0
				methodFrame->push(0L);
				pc++;
				break;
			case 0x04:	// iconst_1
				methodFrame->push(1L);
				pc++;
				break;
			case 0x05:	// iconst_2
				methodFrame->push(2L);
				pc++;
				break;
			case 0x06:	// iconst_3
				methodFrame->push(3L);
				pc++;
				break;
			case 0x07:	// iconst_4
				methodFrame->push(4L);
				pc++;
				break;
			case 0x08:	// iconst_5
				methodFrame->push(5L);
				pc++;
				break;
			case 0x09:	// lconst_0
				methodFrame->push(0L);
				methodFrame->push(0L);
				pc++;
				break;
			case 0x0A:	// lconst_1
				methodFrame->push(0L);
				methodFrame->push(1L);
				pc++;
				break;
			case 0x0B:	// fconst_0
				{
					float flVal = 0.0;
					unsigned long *flPtr = (unsigned long *)&flVal;

					methodFrame->push(*flPtr);
				}
				pc++;
				break;
			case 0x0C:	// fconst_1
				{
					float flVal = 1.0;
					unsigned long *flPtr = (unsigned long *)&flVal;

					methodFrame->push(*flPtr);
				}
				pc++;
				break;
			case 0x0D:	// fconst_2
				{
					float flVal = 2.0;
					unsigned long *flPtr = (unsigned long *)&flVal;

					methodFrame->push(*flPtr);
				}
				pc++;
				break;
			case 0x0E:	// dconst_0
				{
					double dbVal = 0.0;
					unsigned long *dbPtr = (unsigned long *)&dbVal;

					methodFrame->push(dbPtr[0]);
					methodFrame->push(dbPtr[1]);
				}
				pc++;
				break;
			case 0x0F:	// dconst_1
				{
					double dbVal = 1.0;
					unsigned long *dbPtr = (unsigned long *)&dbVal;

					methodFrame->push(dbPtr[0]);
					methodFrame->push(dbPtr[1]);
				}
				pc++;
				break;
			case 0x10:	// bipush
				methodFrame->push((int)((signed char)(code[pc+1])));
				pc+=2;
				break;
			case 0x11:	// sipush
				methodFrame->push((int)((signed short)((((unsigned short)code[pc+1])<<8) + ((unsigned short)code[pc+2]))));
				pc+=3;
				break;
			case 0x12:	// ldc
			case 0x13:	// ldc_w
			case 0x14:	// ldc2_w
				if(code[pc] == 0x12)
					helps = ((unsigned short)code[pc+1]);
				else
					helps = (((unsigned short)code[pc+1])<<8) + ((unsigned short)code[pc+2]);

				if(code[pc] == 0x14) {
					// ldc2_w
					if(constPool[helps]->isLong() || constPool[helps]->isDouble()) {
						unsigned char *qwd = constPool[helps]->getQWord();

						methodFrame->push((((unsigned long)qwd[0])<<24) + (((unsigned long)qwd[1])<<16) + (((unsigned long)qwd[2])<<8) + ((unsigned long)qwd[3]));
						methodFrame->push((((unsigned long)qwd[4])<<24) + (((unsigned long)qwd[5])<<16) + (((unsigned long)qwd[6])<<8) + ((unsigned long)qwd[7]));
					}
					else {
						if(!globalClassStack->hasClass("java/lang/LinkageError"))
							globalClassStack->loadClass("java/lang/LinkageError");
						Java *exc = globalClassStack->getClass("java/lang/LinkageError");
						if(exc) {
							exception = exc->instantiate();
							methodFrame->push(exception);
							exc->runMethod("<init>()V", methodFrame);
						}
					}
				}
				else {
					// ldc_w or ldc
					if(constPool[helps]->isInteger() || constPool[helps]->isFloat()) {
						methodFrame->push(constPool[helps]->getLong());
					}
					else if(constPool[helps]->isString()) {
						helps = constPool[helps]->getWord();
						if(constPool[helps]->isUtf8()) {
#ifdef JDEBUG2
							if(debug) {
								Forbid();
								printf("Pushing String %s\n", constPool[helps]->getCString());
								Permit();
							}
#endif
							JString *sClass = (JString *)globalClassStack->getClass("java/lang/String");
							helpl = sClass->instantiate();
							sClass->initStringFromConst(helpl, constPool[helps]);
							methodFrame->push(helpl);
						}
					}
					else {
						if(!globalClassStack->hasClass("java/lang/LinkageError"))
							globalClassStack->loadClass("java/lang/LinkageError");
						Java *exc = globalClassStack->getClass("java/lang/LinkageError");
						if(exc) {
							exception = exc->instantiate();
							methodFrame->push(exception);
							exc->runMethod("<init>()V", methodFrame);
						}
					}
				}

				if(code[pc] == 0x12)
					pc+=2;
				else
					pc+=3;
				break;
			case 0x15:	// iload
			case 0x17:	// fload
			case 0x19:	// aload
				if(wide)
					helps = (((unsigned short)code[pc+1])<<8) + ((unsigned short)code[pc+2]);
				else
					helps = ((unsigned short)code[pc+1]);

				methodFrame->push(methodFrame->get(helps));
				pc+=2+(wide?1:0);
				break;
			case 0x16:	// lload
			case 0x18:	// dload
				if(wide)
					helps = (((unsigned short)code[pc+1])<<8) + ((unsigned short)code[pc+2]);
				else
					helps = ((unsigned short)code[pc+1]);

				methodFrame->push(methodFrame->get(helps));
				methodFrame->push(methodFrame->get(helps+1));
				pc+=2+(wide?1:0);
				break;
			case 0x1A:	// iload_0
			case 0x22:	// fload_0
			case 0x2A:	// aload_0
				methodFrame->push(methodFrame->get(0));
				pc++;
				break;
			case 0x1B:	// iload_1
			case 0x23:	// fload_1
			case 0x2B:	// aload_1
				methodFrame->push(methodFrame->get(1));
				pc++;
				break;
			case 0x1C:	// iload_2
			case 0x24:	// fload_2
			case 0x2C:	// aload_2
				methodFrame->push(methodFrame->get(2));
				pc++;
				break;
			case 0x1D:	// iload_3
			case 0x25:	// fload_3
			case 0x2D:	// aload_3
				methodFrame->push(methodFrame->get(3));
				pc++;
				break;
			case 0x1E:	// lload_0
			case 0x26:	// dload_0
				methodFrame->push(methodFrame->get(0));
				methodFrame->push(methodFrame->get(1));
				pc++;
				break;
			case 0x1F:	// lload_1
			case 0x27:	// dload_1
				methodFrame->push(methodFrame->get(1));
				methodFrame->push(methodFrame->get(2));
				pc++;
				break;
			case 0x20:	// iload_2
			case 0x28:	// dload_2
				methodFrame->push(methodFrame->get(2));
				methodFrame->push(methodFrame->get(3));
				pc++;
				break;
			case 0x21:	// iload_3
			case 0x29:	// dload_3
				methodFrame->push(methodFrame->get(3));
				methodFrame->push(methodFrame->get(4));
				pc++;
				break;
			case 0x2E:	// iaload
				{
					unsigned long index = methodFrame->pop();
					unsigned long array = methodFrame->pop();

					ObjectInfo *objInf = globalObjectStack->getObjectInfo(array);
					if(objInf) {
						ObjectField *field = objInf->getField("<size>");
						if(field) {
							if(field->getLong() > index) {
								field = objInf->getField("<type>");
								if(field) {
									if(field->getLong() == JAVA_ARRAY_INT) {
										field = objInf->getField("<content>");
										if(field) {
											unsigned long *help = (unsigned long *)field->getGeneric();
											if(help) {
												methodFrame->push(help[index]);
											}
											else {
												if(!globalClassStack->hasClass("java/lang/NullPointerException"))
													globalClassStack->loadClass("java/lang/NullPointerException");
												Java *exc = globalClassStack->getClass("java/lang/NullPointerException");
												if(exc) {
													exception = exc->instantiate();
													methodFrame->push(exception);
													exc->runMethod("<init>()V", methodFrame);
												}
											}
										}
									}
									else {
										// ClassCastException
										if(!globalClassStack->hasClass("java/lang/ClassCastException"))
											globalClassStack->loadClass("java/lang/ClassCastException");
										Java *exc = globalClassStack->getClass("java/lang/ClassCastException");
										if(exc) {
											exception = exc->instantiate();
											methodFrame->push(exception);
											exc->runMethod("<init>()V", methodFrame);
										}
									}
								}
							}
							else {
								// Throw ArrayIndexOutOfBounds Exception
								if(!globalClassStack->hasClass("java/lang/ArrayIndexOutOfBoundsException"))
									globalClassStack->loadClass("java/lang/ArrayIndexOutOfBoundsException");
								Java *exc = globalClassStack->getClass("java/lang/ArrayIndexOutOfBoundsException");
								if(exc) {
									exception = exc->instantiate();
									methodFrame->push(exception);
									exc->runMethod("<init>()V", methodFrame);
								}
							}
						}
					}
				}
				pc++;
				break;
			case 0x2F:	// laload
				{
					unsigned long index = methodFrame->pop();
					unsigned long array = methodFrame->pop();

					ObjectInfo *objInf = globalObjectStack->getObjectInfo(array);
					if(objInf) {
						ObjectField *field = objInf->getField("<size>");
						if(field) {
							if(field->getLong() > index) {
								field = objInf->getField("<type>");
								if(field) {
									if(field->getLong() == JAVA_ARRAY_LONG) {
										field = objInf->getField("<content>");
										if(field) {
											unsigned long *help = (unsigned long *)field->getGeneric();
											if(help) {
												methodFrame->push(help[index*2]);
												methodFrame->push(help[index*2+1]);
											}
											else {
												if(!globalClassStack->hasClass("java/lang/NullPointerException"))
													globalClassStack->loadClass("java/lang/NullPointerException");
												Java *exc = globalClassStack->getClass("java/lang/NullPointerException");
												if(exc) {
													exception = exc->instantiate();
													methodFrame->push(exception);
													exc->runMethod("<init>()V", methodFrame);
												}
											}
										}
									}
									else {
										// ClassCastException
										if(!globalClassStack->hasClass("java/lang/ClassCastException"))
											globalClassStack->loadClass("java/lang/ClassCastException");
										Java *exc = globalClassStack->getClass("java/lang/ClassCastException");
										if(exc) {
											exception = exc->instantiate();
											methodFrame->push(exception);
											exc->runMethod("<init>()V", methodFrame);
										}
									}
								}
							}
							else {
								// Throw ArrayIndexOutOfBounds Exception
								if(!globalClassStack->hasClass("java/lang/ArrayIndexOutOfBoundsException"))
									globalClassStack->loadClass("java/lang/ArrayIndexOutOfBoundsException");
								Java *exc = globalClassStack->getClass("java/lang/ArrayIndexOutOfBoundsException");
								if(exc) {
									exception = exc->instantiate();
									methodFrame->push(exception);
									exc->runMethod("<init>()V", methodFrame);
								}
							}
						}
					}
				}
				pc++;
				break;
			case 0x30:	// faload
				{
					unsigned long index = methodFrame->pop();
					unsigned long array = methodFrame->pop();

					ObjectInfo *objInf = globalObjectStack->getObjectInfo(array);
					if(objInf) {
						ObjectField *field = objInf->getField("<size>");
						if(field) {
							if(field->getLong() > index) {
								field = objInf->getField("<type>");
								if(field) {
									if(field->getLong() == JAVA_ARRAY_FLOAT) {
										field = objInf->getField("<content>");
										if(field) {
											unsigned long *help = (unsigned long *)field->getGeneric();
											if(help) {
												methodFrame->push(help[index]);
											}
											else {
												if(!globalClassStack->hasClass("java/lang/NullPointerException"))
													globalClassStack->loadClass("java/lang/NullPointerException");
												Java *exc = globalClassStack->getClass("java/lang/NullPointerException");
												if(exc) {
													exception = exc->instantiate();
													methodFrame->push(exception);
													exc->runMethod("<init>()V", methodFrame);
												}
											}
										}
									}
									else {
										// ClassCastException
										if(!globalClassStack->hasClass("java/lang/ClassCastException"))
											globalClassStack->loadClass("java/lang/ClassCastException");
										Java *exc = globalClassStack->getClass("java/lang/ClassCastException");
										if(exc) {
											exception = exc->instantiate();
											methodFrame->push(exception);
											exc->runMethod("<init>()V", methodFrame);
										}
									}
								}
							}
							else {
								// Throw ArrayIndexOutOfBounds Exception
								if(!globalClassStack->hasClass("java/lang/ArrayIndexOutOfBoundsException"))
									globalClassStack->loadClass("java/lang/ArrayIndexOutOfBoundsException");
								Java *exc = globalClassStack->getClass("java/lang/ArrayIndexOutOfBoundsException");
								if(exc) {
									exception = exc->instantiate();
									methodFrame->push(exception);
									exc->runMethod("<init>()V", methodFrame);
								}
							}
						}
					}
				}
				pc++;
				break;
			case 0x31:	// daload
				{
					unsigned long index = methodFrame->pop();
					unsigned long array = methodFrame->pop();

					ObjectInfo *objInf = globalObjectStack->getObjectInfo(array);
					if(objInf) {
						ObjectField *field = objInf->getField("<size>");
						if(field) {
							if(field->getLong() > index) {
								field = objInf->getField("<type>");
								if(field) {
									if((field->getLong() == JAVA_ARRAY_BOOLEAN) || (field->getLong() == JAVA_ARRAY_DOUBLE)) {
										field = objInf->getField("<content>");
										if(field) {
											unsigned long *help = (unsigned long *)field->getGeneric();
											if(help) {
												methodFrame->push(help[index*2]);
												methodFrame->push(help[index*2+1]);
											}
											else {
												if(!globalClassStack->hasClass("java/lang/NullPointerException"))
													globalClassStack->loadClass("java/lang/NullPointerException");
												Java *exc = globalClassStack->getClass("java/lang/NullPointerException");
												if(exc) {
													exception = exc->instantiate();
													methodFrame->push(exception);
													exc->runMethod("<init>()V", methodFrame);
												}
											}
										}
									}
									else {
										// ClassCastException
										if(!globalClassStack->hasClass("java/lang/ClassCastException"))
											globalClassStack->loadClass("java/lang/ClassCastException");
										Java *exc = globalClassStack->getClass("java/lang/ClassCastException");
										if(exc) {
											exception = exc->instantiate();
											methodFrame->push(exception);
											exc->runMethod("<init>()V", methodFrame);
										}
									}
								}
							}
							else {
								// Throw ArrayIndexOutOfBounds Exception
								if(!globalClassStack->hasClass("java/lang/ArrayIndexOutOfBoundsException"))
									globalClassStack->loadClass("java/lang/ArrayIndexOutOfBoundsException");
								Java *exc = globalClassStack->getClass("java/lang/ArrayIndexOutOfBoundsException");
								if(exc) {
									exception = exc->instantiate();
									methodFrame->push(exception);
									exc->runMethod("<init>()V", methodFrame);
								}
							}
						}
					}
				}
				pc++;
				break;
			case 0x32:	// aaload
				{
					unsigned long index = methodFrame->pop();
					unsigned long array = methodFrame->pop();

					ObjectInfo *objInf = globalObjectStack->getObjectInfo(array);
					if(objInf) {
						ObjectField *field = objInf->getField("<size>");
						if(field) {
							if(field->getLong() > index) {
								field = objInf->getField("<type>");
								if(field) {
									if(field->getLong() == JAVA_ARRAY_REF) {
										field = objInf->getField("<content>");
										if(field) {
											unsigned long *help = (unsigned long *)field->getGeneric();
											if(help) {
												methodFrame->push(help[index]);
											}
											else {
												if(!globalClassStack->hasClass("java/lang/NullPointerException"))
													globalClassStack->loadClass("java/lang/NullPointerException");
												Java *exc = globalClassStack->getClass("java/lang/NullPointerException");
												if(exc) {
													exception = exc->instantiate();
													methodFrame->push(exception);
													exc->runMethod("<init>()V", methodFrame);
												}
											}
										}
									}
									else {
										// ClassCastException
										if(!globalClassStack->hasClass("java/lang/ClassCastException"))
											globalClassStack->loadClass("java/lang/ClassCastException");
										Java *exc = globalClassStack->getClass("java/lang/ClassCastException");
										if(exc) {
											exception = exc->instantiate();
											methodFrame->push(exception);
											exc->runMethod("<init>()V", methodFrame);
										}
									}
								}
							}
							else {
								// Throw ArrayIndexOutOfBounds Exception
								if(!globalClassStack->hasClass("java/lang/ArrayIndexOutOfBoundsException"))
									globalClassStack->loadClass("java/lang/ArrayIndexOutOfBoundsException");
								Java *exc = globalClassStack->getClass("java/lang/ArrayIndexOutOfBoundsException");
								if(exc) {
									exception = exc->instantiate();
									methodFrame->push(exception);
									exc->runMethod("<init>()V", methodFrame);
								}
							}
						}
					}
				}
				pc++;
				break;
			case 0x33:	// baload
				{
					unsigned long index = methodFrame->pop();
					unsigned long array = methodFrame->pop();

					ObjectInfo *objInf = globalObjectStack->getObjectInfo(array);
					if(objInf) {
						ObjectField *field = objInf->getField("<size>");
						if(field) {
							if(field->getLong() > index) {
								field = objInf->getField("<type>");
								if(field) {
									if((field->getLong() == JAVA_ARRAY_BOOLEAN) || (field->getLong() == JAVA_ARRAY_BYTE)) {
										field = objInf->getField("<content>");
										if(field) {
											signed char *help = (signed char *)field->getGeneric();
											if(help) {
												methodFrame->push(help[index]);
											}
											else {
												if(!globalClassStack->hasClass("java/lang/NullPointerException"))
													globalClassStack->loadClass("java/lang/NullPointerException");
												Java *exc = globalClassStack->getClass("java/lang/NullPointerException");
												if(exc) {
													exception = exc->instantiate();
													methodFrame->push(exception);
													exc->runMethod("<init>()V", methodFrame);
												}
											}
										}
									}
									else {
										// ClassCastException
										if(!globalClassStack->hasClass("java/lang/ClassCastException"))
											globalClassStack->loadClass("java/lang/ClassCastException");
										Java *exc = globalClassStack->getClass("java/lang/ClassCastException");
										if(exc) {
											exception = exc->instantiate();
											methodFrame->push(exception);
											exc->runMethod("<init>()V", methodFrame);
										}
									}
								}
							}
							else {
								// Throw ArrayIndexOutOfBounds Exception
								if(!globalClassStack->hasClass("java/lang/ArrayIndexOutOfBoundsException"))
									globalClassStack->loadClass("java/lang/ArrayIndexOutOfBoundsException");
								Java *exc = globalClassStack->getClass("java/lang/ArrayIndexOutOfBoundsException");
								if(exc) {
									exception = exc->instantiate();
									methodFrame->push(exception);
									exc->runMethod("<init>()V", methodFrame);
								}
							}
						}
					}
				}
				pc++;
				break;
			case 0x34:	// caload
				{
					unsigned long index = methodFrame->pop();
					unsigned long array = methodFrame->pop();

					ObjectInfo *objInf = globalObjectStack->getObjectInfo(array);
					if(objInf) {
						ObjectField *field = objInf->getField("<size>");
						if(field) {
							if(field->getLong() > index) {
								field = objInf->getField("<type>");
								if(field) {
									if((field->getLong() == JAVA_ARRAY_BOOLEAN) || (field->getLong() == JAVA_ARRAY_CHAR)) {
										field = objInf->getField("<content>");
										if(field) {
											unsigned short *help = (unsigned short *)field->getGeneric();
											if(help) {
												methodFrame->push(help[index]);
											}
											else {
												if(!globalClassStack->hasClass("java/lang/NullPointerException"))
													globalClassStack->loadClass("java/lang/NullPointerException");
												Java *exc = globalClassStack->getClass("java/lang/NullPointerException");
												if(exc) {
													exception = exc->instantiate();
													methodFrame->push(exception);
													exc->runMethod("<init>()V", methodFrame);
												}
											}
										}
									}
									else {
										// ClassCastException
										if(!globalClassStack->hasClass("java/lang/ClassCastException"))
											globalClassStack->loadClass("java/lang/ClassCastException");
										Java *exc = globalClassStack->getClass("java/lang/ClassCastException");
										if(exc) {
											exception = exc->instantiate();
											methodFrame->push(exception);
											exc->runMethod("<init>()V", methodFrame);
										}
									}
								}
							}
							else {
								// Throw ArrayIndexOutOfBounds Exception
								if(!globalClassStack->hasClass("java/lang/ArrayIndexOutOfBoundsException"))
									globalClassStack->loadClass("java/lang/ArrayIndexOutOfBoundsException");
								Java *exc = globalClassStack->getClass("java/lang/ArrayIndexOutOfBoundsException");
								if(exc) {
									exception = exc->instantiate();
									methodFrame->push(exception);
									exc->runMethod("<init>()V", methodFrame);
								}
							}
						}
					}
				}
				pc++;
				break;
			case 0x35:	// saload
				{
					unsigned long index = methodFrame->pop();
					unsigned long array = methodFrame->pop();

					ObjectInfo *objInf = globalObjectStack->getObjectInfo(array);
					if(objInf) {
						ObjectField *field = objInf->getField("<size>");
						if(field) {
							if(field->getLong() > index) {
								field = objInf->getField("<type>");
								if(field) {
									if((field->getLong() == JAVA_ARRAY_BOOLEAN) || (field->getLong() == JAVA_ARRAY_SHORT)) {
										field = objInf->getField("<content>");
										if(field) {
											signed short *help = (signed short *)field->getGeneric();
											if(help) {
												methodFrame->push(help[index]);
											}
											else {
												if(!globalClassStack->hasClass("java/lang/NullPointerException"))
													globalClassStack->loadClass("java/lang/NullPointerException");
												Java *exc = globalClassStack->getClass("java/lang/NullPointerException");
												if(exc) {
													exception = exc->instantiate();
													methodFrame->push(exception);
													exc->runMethod("<init>()V", methodFrame);
												}
											}
										}
									}
									else {
										// ClassCastException
										if(!globalClassStack->hasClass("java/lang/ClassCastException"))
											globalClassStack->loadClass("java/lang/ClassCastException");
										Java *exc = globalClassStack->getClass("java/lang/ClassCastException");
										if(exc) {
											exception = exc->instantiate();
											methodFrame->push(exception);
											exc->runMethod("<init>()V", methodFrame);
										}
									}
								}
							}
							else {
								// Throw ArrayIndexOutOfBounds Exception
								if(!globalClassStack->hasClass("java/lang/ArrayIndexOutOfBoundsException"))
									globalClassStack->loadClass("java/lang/ArrayIndexOutOfBoundsException");
								Java *exc = globalClassStack->getClass("java/lang/ArrayIndexOutOfBoundsException");
								if(exc) {
									exception = exc->instantiate();
									methodFrame->push(exception);
									exc->runMethod("<init>()V", methodFrame);
								}
							}
						}
					}
				}
				pc++;
				break;
			case 0x36:	// istore
			case 0x38:	// fstore
			case 0x3A:	// astore
				if(wide)
					helps = (((unsigned short)code[pc+1])<<8) + ((unsigned short)code[pc+2]);
				else
					helps = ((unsigned short)code[pc+1]);

				methodFrame->set(helps, methodFrame->pop());
				pc+=2+(wide?1:0);
				break;
			case 0x37:	// lstore
			case 0x39:	// dstore
				if(wide)
					helps = (((unsigned short)code[pc+1])<<8) + ((unsigned short)code[pc+2]);
				else
					helps = ((unsigned short)code[pc+1]);

				methodFrame->set(helps+1, methodFrame->pop());
				methodFrame->set(helps,   methodFrame->pop());
				pc+=2+(wide?1:0);
				break;
			case 0x3B:	// istore_0
			case 0x43:	// fstore_0
			case 0x4B:	// astore_0
				methodFrame->set(0, methodFrame->pop());
				pc++;
				break;
			case 0x3C:	// istore_1
			case 0x44:	// fstore_1
			case 0x4C:	// astore_1
				methodFrame->set(1, methodFrame->pop());
				pc++;
				break;
			case 0x3D:	// istore_2
			case 0x45:	// fstore_2
			case 0x4D:	// astore_2
				methodFrame->set(2, methodFrame->pop());
				pc++;
				break;
			case 0x3E:	// istore_3
			case 0x46:	// fstore_3
			case 0x4E:	// astore_3
				methodFrame->set(3, methodFrame->pop());
				pc++;
				break;
			case 0x3F:	// lstore_0
			case 0x47:	// dstore_0
				methodFrame->set(1, methodFrame->pop());
				methodFrame->set(0, methodFrame->pop());
				pc++;
				break;
			case 0x40:	// lstore_1
			case 0x48:	// dstore_1
				methodFrame->set(2, methodFrame->pop());
				methodFrame->set(1, methodFrame->pop());
				pc++;
				break;
			case 0x41:	// lstore_2
			case 0x49:	// dstore_2
				methodFrame->set(3, methodFrame->pop());
				methodFrame->set(2, methodFrame->pop());
				pc++;
				break;
			case 0x42:	// lstore_3
			case 0x4A:	// dstore_3
				methodFrame->set(4, methodFrame->pop());
				methodFrame->set(3, methodFrame->pop());
				pc++;
				break;
			case 0x4F:	// iastore
				{
					unsigned long value = methodFrame->pop();
					unsigned long index = methodFrame->pop();
					unsigned long array = methodFrame->pop();

					ObjectInfo *objInf = globalObjectStack->getObjectInfo(array);
					if(objInf) {
						ObjectField *field = objInf->getField("<size>");
						if(field) {
							if(field->getLong() > index) {
								field = objInf->getField("<type>");
								if(field) {
									if(field->getLong() == JAVA_ARRAY_INT) {
										field = objInf->getField("<content>");
										if(field) {
											unsigned long *help = (unsigned long *)field->getGeneric();
											if(help) {
												help[index] = value;
											}
											else {
												if(!globalClassStack->hasClass("java/lang/NullPointerException"))
													globalClassStack->loadClass("java/lang/NullPointerException");
												Java *exc = globalClassStack->getClass("java/lang/NullPointerException");
												if(exc) {
													exception = exc->instantiate();
													methodFrame->push(exception);
													exc->runMethod("<init>()V", methodFrame);
												}
											}
										}
									}
									else {
										// ClassCastException
										if(!globalClassStack->hasClass("java/lang/ClassCastException"))
											globalClassStack->loadClass("java/lang/ClassCastException");
										Java *exc = globalClassStack->getClass("java/lang/ClassCastException");
										if(exc) {
											exception = exc->instantiate();
											methodFrame->push(exception);
											exc->runMethod("<init>()V", methodFrame);
										}
									}
								}
							}
							else {
								// Throw ArrayIndexOutOfBounds Exception
								if(!globalClassStack->hasClass("java/lang/ArrayIndexOutOfBoundsException"))
									globalClassStack->loadClass("java/lang/ArrayIndexOutOfBoundsException");
								Java *exc = globalClassStack->getClass("java/lang/ArrayIndexOutOfBoundsException");
								if(exc) {
									exception = exc->instantiate();
									methodFrame->push(exception);
									exc->runMethod("<init>()V", methodFrame);
								}
							}
						}
					}
				}
				pc++;
				break;
			case 0x50:	// lastore
				{
					unsigned long valuelo = methodFrame->pop();
					unsigned long valuehi = methodFrame->pop();
					unsigned long index = methodFrame->pop();
					unsigned long array = methodFrame->pop();

					ObjectInfo *objInf = globalObjectStack->getObjectInfo(array);
					if(objInf) {
						ObjectField *field = objInf->getField("<size>");
						if(field) {
							if(field->getLong() > index) {
								field = objInf->getField("<type>");
								if(field) {
									if(field->getLong() == JAVA_ARRAY_LONG) {
										field = objInf->getField("<content>");
										if(field) {
											unsigned long *help = (unsigned long *)field->getGeneric();
											if(help) {
												help[index*2] = valuehi;
												help[index*2+1]=valuelo;
											}
											else {
												if(!globalClassStack->hasClass("java/lang/NullPointerException"))
													globalClassStack->loadClass("java/lang/NullPointerException");
												Java *exc = globalClassStack->getClass("java/lang/NullPointerException");
												if(exc) {
													exception = exc->instantiate();
													methodFrame->push(exception);
													exc->runMethod("<init>()V", methodFrame);
												}
											}
										}
									}
									else {
										// ClassCastException
										if(!globalClassStack->hasClass("java/lang/ClassCastException"))
											globalClassStack->loadClass("java/lang/ClassCastException");
										Java *exc = globalClassStack->getClass("java/lang/ClassCastException");
										if(exc) {
											exception = exc->instantiate();
											methodFrame->push(exception);
											exc->runMethod("<init>()V", methodFrame);
										}
									}
								}
							}
							else {
								// Throw ArrayIndexOutOfBounds Exception
								if(!globalClassStack->hasClass("java/lang/ArrayIndexOutOfBoundsException"))
									globalClassStack->loadClass("java/lang/ArrayIndexOutOfBoundsException");
								Java *exc = globalClassStack->getClass("java/lang/ArrayIndexOutOfBoundsException");
								if(exc) {
									exception = exc->instantiate();
									methodFrame->push(exception);
									exc->runMethod("<init>()V", methodFrame);
								}
							}
						}
					}
				}
				pc++;
				break;
			case 0x51:	// fastore
				{
					unsigned long value = methodFrame->pop();
					unsigned long index = methodFrame->pop();
					unsigned long array = methodFrame->pop();

					ObjectInfo *objInf = globalObjectStack->getObjectInfo(array);
					if(objInf) {
						ObjectField *field = objInf->getField("<size>");
						if(field) {
							if(field->getLong() > index) {
								field = objInf->getField("<type>");
								if(field) {
									if(field->getLong() == JAVA_ARRAY_FLOAT) {
										field = objInf->getField("<content>");
										if(field) {
											unsigned long *help = (unsigned long *)field->getGeneric();
											if(help) {
												help[index] = value;
											}
											else {
												if(!globalClassStack->hasClass("java/lang/NullPointerException"))
													globalClassStack->loadClass("java/lang/NullPointerException");
												Java *exc = globalClassStack->getClass("java/lang/NullPointerException");
												if(exc) {
													exception = exc->instantiate();
													methodFrame->push(exception);
													exc->runMethod("<init>()V", methodFrame);
												}
											}
										}
									}
									else {
										// ClassCastException
										if(!globalClassStack->hasClass("java/lang/ClassCastException"))
											globalClassStack->loadClass("java/lang/ClassCastException");
										Java *exc = globalClassStack->getClass("java/lang/ClassCastException");
										if(exc) {
											exception = exc->instantiate();
											methodFrame->push(exception);
											exc->runMethod("<init>()V", methodFrame);
										}
									}
								}
							}
							else {
								// Throw ArrayIndexOutOfBounds Exception
								if(!globalClassStack->hasClass("java/lang/ArrayIndexOutOfBoundsException"))
									globalClassStack->loadClass("java/lang/ArrayIndexOutOfBoundsException");
								Java *exc = globalClassStack->getClass("java/lang/ArrayIndexOutOfBoundsException");
								if(exc) {
									exception = exc->instantiate();
									methodFrame->push(exception);
									exc->runMethod("<init>()V", methodFrame);
								}
							}
						}
					}
				}
				pc++;
				break;
			case 0x52:	// dastore
				{
					unsigned long valuelo = methodFrame->pop();
					unsigned long valuehi = methodFrame->pop();
					unsigned long index = methodFrame->pop();
					unsigned long array = methodFrame->pop();

					ObjectInfo *objInf = globalObjectStack->getObjectInfo(array);
					if(objInf) {
						ObjectField *field = objInf->getField("<size>");
						if(field) {
							if(field->getLong() > index) {
								field = objInf->getField("<type>");
								if(field) {
									if(field->getLong() == JAVA_ARRAY_DOUBLE) {
										field = objInf->getField("<content>");
										if(field) {
											unsigned long *help = (unsigned long *)field->getGeneric();
											if(help) {
												help[index*2] = valuehi;
												help[index*2+1]=valuelo;
											}
											else {
												if(!globalClassStack->hasClass("java/lang/NullPointerException"))
													globalClassStack->loadClass("java/lang/NullPointerException");
												Java *exc = globalClassStack->getClass("java/lang/NullPointerException");
												if(exc) {
													exception = exc->instantiate();
													methodFrame->push(exception);
													exc->runMethod("<init>()V", methodFrame);
												}
											}
										}
									}
									else {
										// ClassCastException
										if(!globalClassStack->hasClass("java/lang/ClassCastException"))
											globalClassStack->loadClass("java/lang/ClassCastException");
										Java *exc = globalClassStack->getClass("java/lang/ClassCastException");
										if(exc) {
											exception = exc->instantiate();
											methodFrame->push(exception);
											exc->runMethod("<init>()V", methodFrame);
										}
									}
								}
							}
							else {
								// Throw ArrayIndexOutOfBounds Exception
								if(!globalClassStack->hasClass("java/lang/ArrayIndexOutOfBoundsException"))
									globalClassStack->loadClass("java/lang/ArrayIndexOutOfBoundsException");
								Java *exc = globalClassStack->getClass("java/lang/ArrayIndexOutOfBoundsException");
								if(exc) {
									exception = exc->instantiate();
									methodFrame->push(exception);
									exc->runMethod("<init>()V", methodFrame);
								}
							}
						}
					}
				}
				pc++;
				break;
			case 0x53:	// aastore
				{
					unsigned long value = methodFrame->pop();
					unsigned long index = methodFrame->pop();
					unsigned long array = methodFrame->pop();

					ObjectInfo *objInf = globalObjectStack->getObjectInfo(array);
					if(objInf) {
						ObjectField *field = objInf->getField("<size>");
						if(field) {
							if(field->getLong() > index) {
								field = objInf->getField("<type>");
								if(field) {
									if(field->getLong() == JAVA_ARRAY_REF) {
										field = objInf->getField("<content>");
										if(field) {
											unsigned long *help = (unsigned long *)field->getGeneric();
											if(help) {
												help[index] = value;
											}
											else {
												if(!globalClassStack->hasClass("java/lang/NullPointerException"))
													globalClassStack->loadClass("java/lang/NullPointerException");
												Java *exc = globalClassStack->getClass("java/lang/NullPointerException");
												if(exc) {
													exception = exc->instantiate();
													methodFrame->push(exception);
													exc->runMethod("<init>()V", methodFrame);
												}
											}
										}
									}
									else {
										// ClassCastException
										if(!globalClassStack->hasClass("java/lang/ClassCastException"))
											globalClassStack->loadClass("java/lang/ClassCastException");
										Java *exc = globalClassStack->getClass("java/lang/ClassCastException");
										if(exc) {
											exception = exc->instantiate();
											methodFrame->push(exception);
											exc->runMethod("<init>()V", methodFrame);
										}
									}
								}
							}
							else {
								// Throw ArrayIndexOutOfBounds Exception
								if(!globalClassStack->hasClass("java/lang/ArrayIndexOutOfBoundsException"))
									globalClassStack->loadClass("java/lang/ArrayIndexOutOfBoundsException");
								Java *exc = globalClassStack->getClass("java/lang/ArrayIndexOutOfBoundsException");
								if(exc) {
									exception = exc->instantiate();
									methodFrame->push(exception);
									exc->runMethod("<init>()V", methodFrame);
								}
							}
						}
					}
				}
				pc++;
				break;
			case 0x54:	// bastore
				{
					unsigned long value = methodFrame->pop();
					unsigned long index = methodFrame->pop();
					unsigned long array = methodFrame->pop();

					ObjectInfo *objInf = globalObjectStack->getObjectInfo(array);
					if(objInf) {
						ObjectField *field = objInf->getField("<size>");
						if(field) {
							if(field->getLong() > index) {
								field = objInf->getField("<type>");
								if(field) {
									if((field->getLong() == JAVA_ARRAY_BOOLEAN) || (field->getLong() == JAVA_ARRAY_BYTE)) {
										field = objInf->getField("<content>");
										if(field) {
											signed char *help = (signed char *)field->getGeneric();
											if(help) {
												help[index] = value & 0xFFL;
											}
											else {
												if(!globalClassStack->hasClass("java/lang/NullPointerException"))
													globalClassStack->loadClass("java/lang/NullPointerException");
												Java *exc = globalClassStack->getClass("java/lang/NullPointerException");
												if(exc) {
													exception = exc->instantiate();
													methodFrame->push(exception);
													exc->runMethod("<init>()V", methodFrame);
												}
											}
										}
									}
									else {
										// ClassCastException
										if(!globalClassStack->hasClass("java/lang/ClassCastException"))
											globalClassStack->loadClass("java/lang/ClassCastException");
										Java *exc = globalClassStack->getClass("java/lang/ClassCastException");
										if(exc) {
											exception = exc->instantiate();
											methodFrame->push(exception);
											exc->runMethod("<init>()V", methodFrame);
										}
									}
								}
							}
							else {
								// Throw ArrayIndexOutOfBounds Exception
								if(!globalClassStack->hasClass("java/lang/ArrayIndexOutOfBoundsException"))
									globalClassStack->loadClass("java/lang/ArrayIndexOutOfBoundsException");
								Java *exc = globalClassStack->getClass("java/lang/ArrayIndexOutOfBoundsException");
								if(exc) {
									exception = exc->instantiate();
									methodFrame->push(exception);
									exc->runMethod("<init>()V", methodFrame);
								}
							}
						}
					}
				}
				pc++;
				break;
			case 0x55:	// castore
				{
					unsigned long value = methodFrame->pop();
					unsigned long index = methodFrame->pop();
					unsigned long array = methodFrame->pop();

					ObjectInfo *objInf = globalObjectStack->getObjectInfo(array);
					if(objInf) {
						ObjectField *field = objInf->getField("<size>");
						if(field) {
							if(field->getLong() > index) {
								field = objInf->getField("<type>");
								if(field) {
									if(field->getLong() == JAVA_ARRAY_CHAR) {
										field = objInf->getField("<content>");
										if(field) {
											unsigned short *help = (unsigned short *)field->getGeneric();
											if(help) {
												help[index] = value & 0xFFFFL;
											}
											else {
												if(!globalClassStack->hasClass("java/lang/NullPointerException"))
													globalClassStack->loadClass("java/lang/NullPointerException");
												Java *exc = globalClassStack->getClass("java/lang/NullPointerException");
												if(exc) {
													exception = exc->instantiate();
													methodFrame->push(exception);
													exc->runMethod("<init>()V", methodFrame);
												}
											}
										}
									}
									else {
										// ClassCastException
										if(!globalClassStack->hasClass("java/lang/ClassCastException"))
											globalClassStack->loadClass("java/lang/ClassCastException");
										Java *exc = globalClassStack->getClass("java/lang/ClassCastException");
										if(exc) {
											exception = exc->instantiate();
											methodFrame->push(exception);
											exc->runMethod("<init>()V", methodFrame);
										}
									}
								}
							}
							else {
								// Throw ArrayIndexOutOfBounds Exception
								if(!globalClassStack->hasClass("java/lang/ArrayIndexOutOfBoundsException"))
									globalClassStack->loadClass("java/lang/ArrayIndexOutOfBoundsException");
								Java *exc = globalClassStack->getClass("java/lang/ArrayIndexOutOfBoundsException");
								if(exc) {
									exception = exc->instantiate();
									methodFrame->push(exception);
									exc->runMethod("<init>()V", methodFrame);
								}
							}
						}
					}
				}
				pc++;
				break;
			case 0x56:	// sastore
				{
					unsigned long value = methodFrame->pop();
					unsigned long index = methodFrame->pop();
					unsigned long array = methodFrame->pop();

					ObjectInfo *objInf = globalObjectStack->getObjectInfo(array);
					if(objInf) {
						ObjectField *field = objInf->getField("<size>");
						if(field) {
							if(field->getLong() > index) {
								field = objInf->getField("<type>");
								if(field) {
									if(field->getLong() == JAVA_ARRAY_SHORT) {
										field = objInf->getField("<content>");
										if(field) {
											signed short *help = (signed short *)field->getGeneric();
											if(help) {
												help[index] = value & 0xFFFFL;
											}
											else {
												if(!globalClassStack->hasClass("java/lang/NullPointerException"))
													globalClassStack->loadClass("java/lang/NullPointerException");
												Java *exc = globalClassStack->getClass("java/lang/NullPointerException");
												if(exc) {
													exception = exc->instantiate();
													methodFrame->push(exception);
													exc->runMethod("<init>()V", methodFrame);
												}
											}
										}
									}
									else {
										// ClassCastException
										if(!globalClassStack->hasClass("java/lang/ClassCastException"))
											globalClassStack->loadClass("java/lang/ClassCastException");
										Java *exc = globalClassStack->getClass("java/lang/ClassCastException");
										if(exc) {
											exception = exc->instantiate();
											methodFrame->push(exception);
											exc->runMethod("<init>()V", methodFrame);
										}
									}
								}
							}
							else {
								// Throw ArrayIndexOutOfBounds Exception
								if(!globalClassStack->hasClass("java/lang/ArrayIndexOutOfBoundsException"))
									globalClassStack->loadClass("java/lang/ArrayIndexOutOfBoundsException");
								Java *exc = globalClassStack->getClass("java/lang/ArrayIndexOutOfBoundsException");
								if(exc) {
									exception = exc->instantiate();
									methodFrame->push(exception);
									exc->runMethod("<init>()V", methodFrame);
								}
							}
						}
					}
				}
				pc++;
				break;
			case 0x57:	// pop
				methodFrame->pop();
				pc++;
				break;
			case 0x58:	// pop2
				methodFrame->pop();
				methodFrame->pop();
				pc++;
				break;
			case 0x59:	// dup
				methodFrame->push(methodFrame->peek(0));
				pc++;
				break;
			case 0x5A:	// dup_x1
				{
					unsigned long st1 = methodFrame->pop();
					unsigned long st2 = methodFrame->pop();
					methodFrame->push(st1);
					methodFrame->push(st2);
					methodFrame->push(st1);
				}
				pc++;
				break;
			case 0x5B:	// dup_x2
				{
					unsigned long st1 = methodFrame->pop();
					unsigned long st2 = methodFrame->pop();
					unsigned long st3 = methodFrame->pop();
					methodFrame->push(st1);
					methodFrame->push(st3);
					methodFrame->push(st2);
					methodFrame->push(st1);
				}
				pc++;
				break;
			case 0x5C:	// dup2
				methodFrame->push(methodFrame->peek(1));
				methodFrame->push(methodFrame->peek(1));
				pc++;
				break;
			case 0x5D:	// dup2_x1
				{
					unsigned long st1 = methodFrame->pop();
					unsigned long st2 = methodFrame->pop();
					unsigned long st3 = methodFrame->pop();
					methodFrame->push(st2);
					methodFrame->push(st1);
					methodFrame->push(st3);
					methodFrame->push(st2);
					methodFrame->push(st1);
				}
				pc++;
				break;
			case 0x5E:	// dup2_x2
				{
					unsigned long st1 = methodFrame->pop();
					unsigned long st2 = methodFrame->pop();
					unsigned long st3 = methodFrame->pop();
					unsigned long st4 = methodFrame->pop();
					methodFrame->push(st2);
					methodFrame->push(st1);
					methodFrame->push(st4);
					methodFrame->push(st3);
					methodFrame->push(st2);
					methodFrame->push(st1);
				}
				pc++;
				break;
			case 0x5F:	// swap
				{
					unsigned long st1 = methodFrame->pop();
					unsigned long st2 = methodFrame->pop();
					methodFrame->push(st1);
					methodFrame->push(st2);
				}
				pc++;
				break;
			case 0x60:	// iadd
				{
					signed long st1 = methodFrame->pop();
					signed long st2 = methodFrame->pop();
					methodFrame->push(st1+st2);
				}
				pc++;
				break;
			case 0x61:	// ladd
				{
					unsigned long st1 = methodFrame->pop();
					unsigned long st2 = methodFrame->pop();
					unsigned char val1[8];
					unsigned char val2[8];
					unsigned char result[8];
					val1[0] = (st2>>24) & 0xFF;
					val1[1] = (st2>>16) & 0xFF;
					val1[2] = (st2>>8)  & 0xFF;
					val1[3] = (st2 & 0xFF);
					val1[4] = (st1>>24) & 0xFF;
					val1[5] = (st1>>16) & 0xFF;
					val1[6] = (st1>>8)  & 0xFF;
					val1[7] = (st1 & 0xFF);

					st1 = methodFrame->pop();
					st2 = methodFrame->pop();

					val2[0] = (st2>>24) & 0xFF;
					val2[1] = (st2>>16) & 0xFF;
					val2[2] = (st2>>8)  & 0xFF;
					val2[3] = (st2 & 0xFF);
					val2[4] = (st1>>24) & 0xFF;
					val2[5] = (st1>>16) & 0xFF;
					val2[6] = (st1>>8)  & 0xFF;
					val2[7] = (st1 & 0xFF);

					// now ADD:

					unsigned short carry = 0;

					for(helps = 7; ((signed short)helps) >= 0; helps--) {
						unsigned short res = ((unsigned short)val1[helps]) + ((unsigned short)val2[helps]) + carry;
						result[helps] = res & 0xFF;
						carry = res >> 8;
					}

					// Now Push back:

					methodFrame->push((((unsigned long)result[0])<<24) + (((unsigned long)result[1])<<16) + (((unsigned long)result[2])<<8) + ((unsigned long)result[3]));
					methodFrame->push((((unsigned long)result[4])<<24) + (((unsigned long)result[5])<<16) + (((unsigned long)result[6])<<8) + ((unsigned long)result[7]));
				}
				pc++;
				break;
			case 0x62:	// fadd
				{
					float flVal1=0.0, flVal2=0.0;
					unsigned long *flPtr1 = (unsigned long *)&flVal1;
					unsigned long *flPtr2 = (unsigned long *)&flVal2;

					*flPtr2 = methodFrame->pop();
					*flPtr1 = methodFrame->pop();

					flVal1 += flVal2;

					methodFrame->push(*flPtr1);
				}
				pc++;
				break;
			case 0x63:	// dadd
				{
					double dbVal1 = 0.0, dbVal2=0.0;
					unsigned long *dbPtr1 = (unsigned long *)&dbVal1;
					unsigned long *dbPtr2 = (unsigned long *)&dbVal2;

					dbPtr2[1] = methodFrame->pop();
					dbPtr2[0] = methodFrame->pop();
					dbPtr1[1] = methodFrame->pop();
					dbPtr1[0] = methodFrame->pop();

					dbVal1 += dbVal2;

					methodFrame->push(dbPtr1[0]);
					methodFrame->push(dbPtr1[1]);
				}
				pc++;
				break;
			case 0x64:	// isub
				{
					signed long st1 = methodFrame->pop();
					signed long st2 = methodFrame->pop();
					methodFrame->push(st2-st1);
				}
				pc++;
				break;
			case 0x65:	// lsub
				{
					unsigned long val2lo = methodFrame->pop();
					unsigned long val2hi = methodFrame->pop();
					unsigned long val1lo = methodFrame->pop();
					unsigned long val1hi = methodFrame->pop();
					val2lo ^= 0xFFFFFFFFL;
					val2hi ^= 0xFFFFFFFFL;
					val2lo++;
					if(val2lo==0L) val2hi++;

					unsigned char val1[8];
					unsigned char val2[8];
					unsigned char result[8];

					val1[0] = (val1hi>>24) & 0xFF;
					val1[1] = (val1hi>>16) & 0xFF;
					val1[2] = (val1hi>>8)  & 0xFF;
					val1[3] = (val1hi & 0xFF);
					val1[4] = (val1lo>>24) & 0xFF;
					val1[5] = (val1lo>>16) & 0xFF;
					val1[6] = (val1lo>>8)  & 0xFF;
					val1[7] = (val1lo & 0xFF);

					val2[0] = (val2hi>>24) & 0xFF;
					val2[1] = (val2hi>>16) & 0xFF;
					val2[2] = (val2hi>>8)  & 0xFF;
					val2[3] = (val2hi & 0xFF);
					val2[4] = (val2lo>>24) & 0xFF;
					val2[5] = (val2lo>>16) & 0xFF;
					val2[6] = (val2lo>>8)  & 0xFF;
					val2[7] = (val2lo & 0xFF);

					// now ADD:

					unsigned short carry = 0;

					for(helps = 7; ((signed short)helps) >= 0; helps--) {
						unsigned short res = ((unsigned short)val1[helps]) + ((unsigned short)val2[helps]) + carry;
						result[helps] = res & 0xFF;
						carry = res >> 8;
					}

					// Now Push back:

					methodFrame->push((((unsigned long)result[0])<<24) + (((unsigned long)result[1])<<16) + (((unsigned long)result[2])<<8) + ((unsigned long)result[3]));
					methodFrame->push((((unsigned long)result[4])<<24) + (((unsigned long)result[5])<<16) + (((unsigned long)result[6])<<8) + ((unsigned long)result[7]));
				}
				pc++;
				break;
			case 0x66:	// fsub
				{
					float flVal1=0.0, flVal2=0.0;
					unsigned long *flPtr1 = (unsigned long *)&flVal1;
					unsigned long *flPtr2 = (unsigned long *)&flVal2;

					*flPtr2 = methodFrame->pop();
					*flPtr1 = methodFrame->pop();

					flVal1 -= flVal2;

					methodFrame->push(*flPtr1);
				}
				pc++;
				break;
			case 0x67:	// dsub
				{
					double dbVal1 = 0.0, dbVal2=0.0;
					unsigned long *dbPtr1 = (unsigned long *)&dbVal1;
					unsigned long *dbPtr2 = (unsigned long *)&dbVal2;

					dbPtr2[1] = methodFrame->pop();
					dbPtr2[0] = methodFrame->pop();
					dbPtr1[1] = methodFrame->pop();
					dbPtr1[0] = methodFrame->pop();

					dbVal1 -= dbVal2;

					methodFrame->push(dbPtr1[0]);
					methodFrame->push(dbPtr1[1]);
				}
				pc++;
				break;
			case 0x68:	// imul
				{
					signed long st1 = methodFrame->pop();
					signed long st2 = methodFrame->pop();
					methodFrame->push(st1*st2);
				}
				pc++;
				break;
			case 0x69:	// lmul	COME BACK !!!!
				{
					// For now, this will actually transform
					// LONGS into DOUBLES and multiplies them
					// This is DEFINITLY INCORRECT, so COME BACK !!!

					unsigned long val2lo = methodFrame->pop();
					unsigned long val2hi = methodFrame->pop();
					unsigned long val1lo = methodFrame->pop();
					unsigned long val1hi = methodFrame->pop();

					helps = 0;

					if((val2hi & 0x80000000L) != 0) {
						helps ^= 1;
						val2hi ^= 0xFFFFFFFFL;
						val2lo ^= 0xFFFFFFFFL;
						val2lo++;
						if(val2lo == 0L) val2hi++;
					}

					if((val1hi & 0x80000000L) != 0) {
						helps ^= 1;
						val1hi ^= 0xFFFFFFFFL;
						val1lo ^= 0xFFFFFFFFL;
						val1lo++;
						if(val1lo == 0L) val1hi++;
					}

					double dbVal1 = val1hi;
					dbVal1 *= 65536.0;
					dbVal1 *= 65536.0;
					dbVal1 += val1lo;

					double dbVal2 = val2hi;
					dbVal2 *= 65536.0;
					dbVal2 *= 65536.0;
					dbVal2 += val2lo;

					dbVal1 *= dbVal2;

					dbVal2 = dbVal1;
					dbVal2 /= 65536.0;
					dbVal2 /= 65536.0;
					val1hi = (unsigned long)dbVal2;
					dbVal2 = val1hi;
					dbVal2 *= 65536.0;
					dbVal2 *= 65536.0;
					dbVal1 -= dbVal2;
					val1lo = (unsigned long)dbVal1;

					if(helps) {
						val1lo ^= 0xFFFFFFFFL;
						val1hi ^= 0xFFFFFFFFL;
						val1lo++;
						if(val1lo == 0L) val1hi++;
					}

					methodFrame->push(val1hi);
					methodFrame->push(val1lo);
				}
				pc++;
				break;
			case 0x6A:	// fmul
				{
					float flVal1=0.0, flVal2=0.0;
					unsigned long *flPtr1 = (unsigned long *)&flVal1;
					unsigned long *flPtr2 = (unsigned long *)&flVal2;

					*flPtr2 = methodFrame->pop();
					*flPtr1 = methodFrame->pop();

					flVal1 *= flVal2;

					methodFrame->push(*flPtr1);
				}
				pc++;
				break;
			case 0x6B:	// dmul
				{
					double dbVal1 = 0.0, dbVal2=0.0;
					unsigned long *dbPtr1 = (unsigned long *)&dbVal1;
					unsigned long *dbPtr2 = (unsigned long *)&dbVal2;

					dbPtr2[1] = methodFrame->pop();
					dbPtr2[0] = methodFrame->pop();
					dbPtr1[1] = methodFrame->pop();
					dbPtr1[0] = methodFrame->pop();

					dbVal1 *= dbVal2;

					methodFrame->push(dbPtr1[0]);
					methodFrame->push(dbPtr1[1]);
				}
				pc++;
				break;
			case 0x6C:	//	idiv
				{
					signed long st1 = methodFrame->pop();
					signed long st2 = methodFrame->pop();
					if(st1 == 0L) {
						Java *exc = globalClassStack->getClass("java/lang/ArithmeticException");
						if(exc) {
							exception = exc->instantiate();
							methodFrame->push(exception);
							exc->runMethod("<init>()V", methodFrame);
						}
					}
					else
						methodFrame->push(st2/st1);
				}
				pc++;
				break;
			case 0x6D:	// ldiv	COME BACK !!!!
				{
					// For now, this will actually transform
					// LONGS into DOUBLES and divides them
					// This is DEFINITLY INCORRECT, so COME BACK !!!

					unsigned long val2lo = methodFrame->pop();
					unsigned long val2hi = methodFrame->pop();
					unsigned long val1lo = methodFrame->pop();
					unsigned long val1hi = methodFrame->pop();

					helps = 0;

					if((val2hi & 0x80000000L) != 0) {
						helps ^= 1;
						val2hi ^= 0xFFFFFFFFL;
						val2lo ^= 0xFFFFFFFFL;
						val2lo++;
						if(val2lo == 0L) val2hi++;
					}

					if((val1hi & 0x80000000L) != 0) {
						helps ^= 1;
						val1hi ^= 0xFFFFFFFFL;
						val1lo ^= 0xFFFFFFFFL;
						val1lo++;
						if(val1lo == 0L) val1hi++;
					}

					double dbVal1 = val1hi;
					dbVal1 *= 65536.0;
					dbVal1 *= 65536.0;
					dbVal1 += val1lo;

					double dbVal2 = val2hi;
					dbVal2 *= 65536.0;
					dbVal2 *= 65536.0;
					dbVal2 += val2lo;

					if(dbVal2 == 0.0) {
						Java *exc = globalClassStack->getClass("java/lang/ArithmeticException");
						if(exc) {
							exception = exc->instantiate();
							methodFrame->push(exception);
							exc->runMethod("<init>()V", methodFrame);
						}
					}
					else {
						dbVal1 /= dbVal2;

						dbVal2 = dbVal1;
						dbVal2 /= 65536.0;
						dbVal2 /= 65536.0;
						val1hi = (unsigned long)dbVal2;
						dbVal2 = val1hi;
						dbVal2 *= 65536.0;
						dbVal2 *= 65536.0;
						dbVal1 -= dbVal2;
						val1lo = (unsigned long)dbVal1;

						if(helps) {
							val1lo ^= 0xFFFFFFFFL;
							val1hi ^= 0xFFFFFFFFL;
							val1lo++;
							if(val1lo == 0L) val1hi++;
						}

						methodFrame->push(val1hi);
						methodFrame->push(val1lo);
					}
				}
				pc++;
				break;
			case 0x6E:	// fdiv
				{
					float flVal1=0.0, flVal2=0.0;
					unsigned long *flPtr1 = (unsigned long *)&flVal1;
					unsigned long *flPtr2 = (unsigned long *)&flVal2;

					*flPtr2 = methodFrame->pop();
					*flPtr1 = methodFrame->pop();

					if(flVal2 == 0.0) {
						Java *exc = globalClassStack->getClass("java/lang/ArithmeticException");
						if(exc) {
							exception = exc->instantiate();
							methodFrame->push(exception);
							exc->runMethod("<init>()V", methodFrame);
						}
					}
					else {
						flVal1 /= flVal2;
						methodFrame->push(*flPtr1);
					}
				}
				pc++;
				break;
			case 0x6F:	// ddiv
				{
					double dbVal1 = 0.0, dbVal2=0.0;
					unsigned long *dbPtr1 = (unsigned long *)&dbVal1;
					unsigned long *dbPtr2 = (unsigned long *)&dbVal2;

					dbPtr2[1] = methodFrame->pop();
					dbPtr2[0] = methodFrame->pop();
					dbPtr1[1] = methodFrame->pop();
					dbPtr1[0] = methodFrame->pop();

					if(dbVal2 == 0.0) {
						Java *exc = globalClassStack->getClass("java/lang/ArithmeticException");
						if(exc) {
							exception = exc->instantiate();
							methodFrame->push(exception);
							exc->runMethod("<init>()V", methodFrame);
						}
					}
					else {
						dbVal1 /= dbVal2;
						methodFrame->push(dbPtr1[0]);
						methodFrame->push(dbPtr1[1]);
					}
				}
				pc++;
				break;
			case 0x70:	// irem
				{
					signed long st1 = methodFrame->pop();
					signed long st2 = methodFrame->pop();
					if(st1 == 0L) {
						Java *exc = globalClassStack->getClass("java/lang/ArithmeticException");
						if(exc) {
							exception = exc->instantiate();
							methodFrame->push(exception);
							exc->runMethod("<init>()V", methodFrame);
						}
					}
					else
						methodFrame->push(st2%st1);
				}
				pc++;
				break;
			case 0x71:	// lrem	COME BACK !!!!
				{
					// For now, this will actually transform
					// LONGS into DOUBLES and divides them
					// This is DEFINITLY INCORRECT, so COME BACK !!!

					unsigned long val2lo = methodFrame->pop();
					unsigned long val2hi = methodFrame->pop();
					unsigned long val1lo = methodFrame->pop();
					unsigned long val1hi = methodFrame->pop();

					helps = 0;

					if((val2hi & 0x80000000L) != 0) {
						helps ^= 1;
						val2hi ^= 0xFFFFFFFFL;
						val2lo ^= 0xFFFFFFFFL;
						val2lo++;
						if(val2lo == 0L) val2hi++;
					}

					if((val1hi & 0x80000000L) != 0) {
						helps ^= 1;
						val1hi ^= 0xFFFFFFFFL;
						val1lo ^= 0xFFFFFFFFL;
						val1lo++;
						if(val1lo == 0L) val1hi++;
					}

					double dbVal1 = val1hi;
					dbVal1 *= 65536.0;
					dbVal1 *= 65536.0;
					dbVal1 += val1lo;

					double dbVal2 = val2hi;
					dbVal2 *= 65536.0;
					dbVal2 *= 65536.0;
					dbVal2 += val2lo;

					if(dbVal2 == 0.0) {
						Java *exc = globalClassStack->getClass("java/lang/ArithmeticException");
						if(exc) {
							exception = exc->instantiate();
							methodFrame->push(exception);
							exc->runMethod("<init>()V", methodFrame);
						}
					}
					else {
						dbVal1 = fmod(dbVal1, dbVal2);

						dbVal2 = dbVal1;
						dbVal2 /= 65536.0;
						dbVal2 /= 65536.0;
						val1hi = (unsigned long)dbVal2;
						dbVal2 = val1hi;
						dbVal2 *= 65536.0;
						dbVal2 *= 65536.0;
						dbVal1 -= dbVal2;
						val1lo = (unsigned long)dbVal1;

						if(helps) {
							val1lo ^= 0xFFFFFFFFL;
							val1hi ^= 0xFFFFFFFFL;
							val1lo++;
							if(val1lo == 0L) val1hi++;
						}

						methodFrame->push(val1hi);
						methodFrame->push(val1lo);
					}
				}
				pc++;
				break;
			case 0x72:	// frem
				{
					float flVal1=0.0, flVal2=0.0;
					unsigned long *flPtr1 = (unsigned long *)&flVal1;
					unsigned long *flPtr2 = (unsigned long *)&flVal2;

					*flPtr2 = methodFrame->pop();
					*flPtr1 = methodFrame->pop();

					if(flVal2 == 0.0) {
						Java *exc = globalClassStack->getClass("java/lang/ArithmeticException");
						if(exc) {
							exception = exc->instantiate();
							methodFrame->push(exception);
							exc->runMethod("<init>()V", methodFrame);
						}
					}
					else {
						flVal1 = fmod(flVal1, flVal2);
						methodFrame->push(*flPtr1);
					}
				}
				pc++;
				break;
			case 0x73:	// drem
				{
					double dbVal1 = 0.0, dbVal2=0.0;
					unsigned long *dbPtr1 = (unsigned long *)&dbVal1;
					unsigned long *dbPtr2 = (unsigned long *)&dbVal2;

					dbPtr2[1] = methodFrame->pop();
					dbPtr2[0] = methodFrame->pop();
					dbPtr1[1] = methodFrame->pop();
					dbPtr1[0] = methodFrame->pop();

					if(dbVal2 == 0.0) {
						Java *exc = globalClassStack->getClass("java/lang/ArithmeticException");
						if(exc) {
							exception = exc->instantiate();
							methodFrame->push(exception);
							exc->runMethod("<init>()V", methodFrame);
						}
					}
					else {
						dbVal1 = fmod(dbVal1, dbVal2);

						methodFrame->push(dbPtr1[0]);
						methodFrame->push(dbPtr1[1]);
					}
				}
				pc++;
				break;
			case 0x74:	// ineg
				methodFrame->push(-((signed long)methodFrame->pop()));
				pc++;
				break;
			case 0x75:	// lneg
				{
					unsigned long vallo = methodFrame->pop();
					unsigned long valhi = methodFrame->pop();

					vallo ^= 0xFFFFFFFFL;
					valhi ^= 0xFFFFFFFFL;
					vallo++;
					if(vallo==0L) valhi++;

					methodFrame->push(valhi);
					methodFrame->push(vallo);
				}
				pc++;
				break;
			case 0x76:	// fneg
				{
					float flVal=0.0;
					unsigned long *flPtr = (unsigned long *)&flVal;

					*flPtr = methodFrame->pop();

					flVal = -flVal;

					methodFrame->push(*flPtr);
				}
				pc++;
				break;
			case 0x77:	// dneg
				{
					double dbVal=0.0;
					unsigned long *dbPtr = (unsigned long *)&dbVal;

					dbPtr[1] = methodFrame->pop();
					dbPtr[0] = methodFrame->pop();

					dbVal = -dbVal;

					methodFrame->push(dbPtr[0]);
					methodFrame->push(dbPtr[1]);
				}
				pc++;
				break;
			case 0x78:	// ishl
				{
					unsigned long shift = methodFrame->pop() & 0x1FL;
					unsigned long value = methodFrame->pop();

					methodFrame->push(value << shift);
				}
				pc++;
				break;
			case 0x79:	// lshl
				{
					unsigned long shift = methodFrame->pop() & 0x3FL;
					unsigned long vallo = methodFrame->pop();
					unsigned long valhi = methodFrame->pop();

					for(unsigned long shifter=0; shifter < shift; shifter++) {
						valhi <<=1L;
						if((vallo & 0x80000000L) != 0L) valhi++;
						vallo <<=1L;
					}

					methodFrame->push(valhi);
					methodFrame->push(vallo);
				}
				pc++;
				break;
			case 0x7A:	// ishr
				{
					unsigned long shift = methodFrame->pop() & 0x1FL;
					unsigned long value = methodFrame->pop();

					if(value & 0x80000000L) {
						for(helpl = 0L; helpl<shift; helpl++) {
							value >>=1;
							value |= 0x80000000L;
						}
						methodFrame->push(value);
					}
					else
						methodFrame->push(value >> shift);
				}
				pc++;
				break;
			case 0x7B:	// lshr
				{
					unsigned long shift = methodFrame->pop() & 0x3FL;
					unsigned long vallo = methodFrame->pop();
					unsigned long valhi = methodFrame->pop();

					for(unsigned long shifter=0; shifter < shift; shifter++) {
						vallo >>= 1L;
						if((valhi & 0x1L) != 0) vallo |= 0x80000000L;
						valhi >>= 1L;
						if((valhi & 0x40000000L) != 0) valhi |= 0x80000000L;
					}

					methodFrame->push(valhi);
					methodFrame->push(vallo);
				}
				pc++;
				break;
			case 0x7C:	// iushr
				{
					unsigned long shift = methodFrame->pop() & 0x1FL;
					unsigned long value = methodFrame->pop();

					methodFrame->push(value >> shift);
				}
				pc++;
				break;
			case 0x7D:	// lushr
				{
					unsigned long shift = methodFrame->pop() & 0x3FL;
					unsigned long vallo = methodFrame->pop();
					unsigned long valhi = methodFrame->pop();

					for(unsigned long shifter=0; shifter < shift; shifter++) {
						vallo >>= 1L;
						if((valhi & 0x1L) != 0) vallo |= 0x80000000L;
						valhi >>= 1L;
					}

					methodFrame->push(valhi);
					methodFrame->push(vallo);
				}
				pc++;
				break;
			case 0x7E:	// iand
				{
					unsigned long st1 = methodFrame->pop();
					unsigned long st2 = methodFrame->pop();
					methodFrame->push(st1 & st2);
				}
				pc++;
				break;
			case 0x7F:	// land
				{
					unsigned long st1 = methodFrame->pop();
					unsigned long st2 = methodFrame->pop();
					unsigned long st3 = methodFrame->pop();
					unsigned long st4 = methodFrame->pop();
					methodFrame->push(st4 & st2);
					methodFrame->push(st3 & st1);
				}
				pc++;
				break;
			case 0x80:	// ior
				{
					unsigned long st1 = methodFrame->pop();
					unsigned long st2 = methodFrame->pop();
					methodFrame->push(st1 | st2);
				}
				pc++;
				break;
			case 0x81:	// lor
				{
					unsigned long st1 = methodFrame->pop();
					unsigned long st2 = methodFrame->pop();
					unsigned long st3 = methodFrame->pop();
					unsigned long st4 = methodFrame->pop();
					methodFrame->push(st4 | st2);
					methodFrame->push(st3 | st1);
				}
				pc++;
				break;
			case 0x82:	// ixor
				{
					unsigned long st1 = methodFrame->pop();
					unsigned long st2 = methodFrame->pop();
					methodFrame->push(st1 ^ st2);
				}
				pc++;
				break;
			case 0x83:	// lxor
				{
					unsigned long st1 = methodFrame->pop();
					unsigned long st2 = methodFrame->pop();
					unsigned long st3 = methodFrame->pop();
					unsigned long st4 = methodFrame->pop();
					methodFrame->push(st4 ^ st2);
					methodFrame->push(st3 ^ st1);
				}
				pc++;
				break;
			case 0x84:	// iinc
				{
					signed long increment;
					unsigned short index;
					if(wide) {
						index     = (((unsigned short)code[pc+1])<<8) + ((unsigned short)code[pc+2]);
						increment = ((signed short)(((unsigned short)code[pc+3])<<8) + ((unsigned short)code[pc+4]));
					}
					else {
						index     = ((unsigned short)code[pc+1]);
						increment = ((signed char)code[pc+2]);
					}

					methodFrame->set(index, methodFrame->get(index) + increment);
				}
				pc+=3+(wide?2:0);
				break;
			case 0x85:	// i2l
				helpl = methodFrame->pop();
				if(helpl & 0x80000000L)
					methodFrame->push(0xFFFFFFFFL);
				else
					methodFrame->push(0L);
				methodFrame->push(helpl);
				pc++;
				break;
			case 0x86:	// i2f
				{
					float flVal=0.0;
					unsigned long *flPtr = (unsigned long *)&flVal;

					helpl = methodFrame->pop();
					flVal = (signed long)helpl;

					methodFrame->push(*flPtr);
				}
				pc++;
				break;
			case 0x87:	// i2d
				{
					double dbVal=0.0;
					unsigned long *dbPtr = (unsigned long *)&dbVal;

					helpl = methodFrame->pop();
					dbVal = (signed long)helpl;

					methodFrame->push(dbPtr[0]);
					methodFrame->push(dbPtr[1]);
				}
				pc++;
				break;
			case 0x88:	// l2i
				helpl = methodFrame->pop();
				methodFrame->pop();
				methodFrame->push(helpl);
				pc++;
				break;
			case 0x89:	// l2f
				{
					unsigned long vallo = methodFrame->pop();
					unsigned long valhi = methodFrame->pop();
					helps = 0;

					// Turn into positive number first
					if((valhi & 0x80000000L) != 0L) {
						helps = 1;
						vallo ^= 0xFFFFFFFFL;
						valhi ^= 0xFFFFFFFFL;
						vallo++;
						if(vallo == 0L) valhi++;
					}

					float flVal = valhi;
					unsigned long *flPtr = (unsigned long *)&flVal;
					flVal *= 65536.0;
					flVal *= 65536.0;
					flVal += vallo;
					if(helps) flVal *= -1.0;
					methodFrame->push(*flPtr);
				}
				pc++;
				break;
			case 0x8A:	// l2d
				{
					unsigned long vallo = methodFrame->pop();
					unsigned long valhi = methodFrame->pop();
					helps = 0;

					// Turn into positive number first
					if((valhi & 0x80000000L) != 0L) {
						helps = 1;
						vallo ^= 0xFFFFFFFFL;
						valhi ^= 0xFFFFFFFFL;
						vallo++;
						if(vallo == 0L) valhi++;
					}

					double dbVal = valhi;
					unsigned long *dbPtr = (unsigned long *)&dbVal;
					dbVal *= 65536.0;
					dbVal *= 65536.0;
					dbVal += vallo;
					if(helps) dbVal *= -1.0;
					methodFrame->push(dbPtr[0]);
					methodFrame->push(dbPtr[1]);
				}
				pc++;
				break;
			case 0x8B:	//	f2i
				{
					float flVal=0.0;
					unsigned long *flPtr = (unsigned long *)&flVal;

					*flPtr = methodFrame->pop();
					helpl = (unsigned long)((signed long)flVal);

					methodFrame->push(helpl);
				}
				pc++;
				break;
			case 0x8C:	// f2l
				{
					float flVal = 0.0;
					unsigned long *flPtr = (unsigned long *)&flVal;

					*flPtr = methodFrame->pop();

					unsigned long valhi;
					unsigned long vallo;
					helps = 0;
					if(flVal < 0.0) {
						helps = 1;
						flVal = -flVal;
					}

					float hlVal = flVal / 65536.0;
					hlVal /= 65536.0;

					valhi = (unsigned long)hlVal;
					hlVal = valhi;
					hlVal *= 65536.0;
					hlVal *= 65536.0;
					flVal -= hlVal;
					vallo = (unsigned long)flVal;

					if(helps) {
						vallo ^= 0xFFFFFFFFL;
						valhi ^= 0xFFFFFFFFL;
						vallo++;
						if(vallo == 0L) valhi++;
					}

					methodFrame->push(valhi);
					methodFrame->push(vallo);
				}
				pc++;
				break;
			case 0x8D:	// f2d
				{
					float  flVal=0.0;
					double dbVal=0.0;
					unsigned long *dbPtr = (unsigned long *)&dbVal;
					unsigned long *flPtr = (unsigned long *)&flVal;

					*flPtr = methodFrame->pop();

					dbVal = flVal;

					methodFrame->push(dbPtr[0]);
					methodFrame->push(dbPtr[1]);
				}
				pc++;
				break;
			case 0x8E:	// d2i
				{
					double dbVal=0.0;
					unsigned long *dbPtr = (unsigned long *)&dbVal;

					dbPtr[1] = methodFrame->pop();
					dbPtr[0] = methodFrame->pop();
					helpl = (unsigned long)((signed long)dbVal);

					methodFrame->push(helpl);
				}
				pc++;
				break;
			case 0x8F:	// d2l
				{
					double dbVal = 0.0;
					unsigned long *dbPtr = (unsigned long *)&dbVal;

					dbPtr[1] = methodFrame->pop();
					dbPtr[0] = methodFrame->pop();

					unsigned long valhi;
					unsigned long vallo;
					helps = 0;
					if(dbVal < 0.0) {
						helps = 1;
						dbVal = -dbVal;
					}

					double hlVal = dbVal / 65536.0;
					hlVal /= 65536.0;

					valhi = (unsigned long)hlVal;
					hlVal = valhi;
					hlVal *= 65536.0;
					hlVal *= 65536.0;
					dbVal -= hlVal;
					vallo = (unsigned long)dbVal;

					if(helps) {
						vallo ^= 0xFFFFFFFFL;
						valhi ^= 0xFFFFFFFFL;
						vallo++;
						if(vallo == 0L) valhi++;
					}

					methodFrame->push(valhi);
					methodFrame->push(vallo);
				}
				pc++;
				break;
			case 0x90:	// d2f
				{
					float  flVal=0.0;
					double dbVal=0.0;
					unsigned long *dbPtr = (unsigned long *)&dbVal;
					unsigned long *flPtr = (unsigned long *)&flVal;

					dbPtr[1] = methodFrame->pop();
					dbPtr[0] = methodFrame->pop();

					flVal = dbVal;

					methodFrame->push(*flPtr);
				}
				pc++;
				break;
			case 0x91:	// i2b
				helpl = methodFrame->pop();
				helpl = (signed long)((signed char)(helpl & 0xFFL));
				methodFrame->push(helpl);
				pc++;
				break;
			case 0x92:	// i2c
				methodFrame->push(methodFrame->pop() & 0x0000FFFFL);
				pc++;
				break;
			case 0x93:	// i2s
				helpl = methodFrame->pop() & 0x0000FFFFL;
				helpl = (signed long)((signed short)helpl);
				methodFrame->push(helpl);
				pc++;
				break;
			case 0x94:	// lcmp
				{
					unsigned long st1 = methodFrame->pop();
					signed long   st2 = methodFrame->pop();
					unsigned long st3 = methodFrame->pop();
					signed long   st4 = methodFrame->pop();

					if(st2 == st4) {
						if(st1 == st3) {
							methodFrame->push(0L);
						}
						else if(st1 < st3) {
							methodFrame->push(1L);
						}
						else {
							methodFrame->push(-1L);
						}
					}
					else if(st2 < st4) {
						methodFrame->push(1L);
					}
					else {
						methodFrame->push(-1L);
					}
				}
				pc++;
				break;
			case 0x95:	// fcmpl
				{
					float flVal1=0.0, flVal2=0.0;
					unsigned long *flPtr1 = (unsigned long *)&flVal1;
					unsigned long *flPtr2 = (unsigned long *)&flVal2;

					*flPtr2 = methodFrame->pop();
					*flPtr1 = methodFrame->pop();

					if(flVal1 > flVal2)
						methodFrame->push(1L);
					else if(flVal1 == flVal2)
						methodFrame->push(0L);
					else
						methodFrame->push(-1L);
				}
				pc++;
				break;
			case 0x96:	// fcmpg
				{
					float flVal1=0.0, flVal2=0.0;
					unsigned long *flPtr1 = (unsigned long *)&flVal1;
					unsigned long *flPtr2 = (unsigned long *)&flVal2;

					*flPtr2 = methodFrame->pop();
					*flPtr1 = methodFrame->pop();

					if(flVal1 > flVal2)
						methodFrame->push(1L);
					else if(flVal1 == flVal2)
						methodFrame->push(0L);
					else
						methodFrame->push(-1L);
				}
				pc++;
				break;
			case 0x97:	// dcmpl
				{
					double dbVal1 = 0.0, dbVal2=0.0;
					unsigned long *dbPtr1 = (unsigned long *)&dbVal1;
					unsigned long *dbPtr2 = (unsigned long *)&dbVal2;

					dbPtr2[1] = methodFrame->pop();
					dbPtr2[0] = methodFrame->pop();
					dbPtr1[1] = methodFrame->pop();
					dbPtr1[0] = methodFrame->pop();

					if(dbVal1 > dbVal2)
						methodFrame->push(1L);
					else if(dbVal1 == dbVal2)
						methodFrame->push(0L);
					else
						methodFrame->push(-1L);
				}
				pc++;
				break;
			case 0x98:	// dcmpg
				{
					double dbVal1 = 0.0, dbVal2=0.0;
					unsigned long *dbPtr1 = (unsigned long *)&dbVal1;
					unsigned long *dbPtr2 = (unsigned long *)&dbVal2;

					dbPtr2[1] = methodFrame->pop();
					dbPtr2[0] = methodFrame->pop();
					dbPtr1[1] = methodFrame->pop();
					dbPtr1[0] = methodFrame->pop();

					if(dbVal1 > dbVal2)
						methodFrame->push(1L);
					else if(dbVal1 == dbVal2)
						methodFrame->push(0L);
					else
						methodFrame->push(-1L);
				}
				pc++;
				break;
			case 0x99:	// ifeq
				helps = (((unsigned short)code[pc+1])<<8) + ((unsigned short)code[pc+2]);
				helpl = methodFrame->pop();

				if(helpl == 0L)
					pc += ((signed short)helps);
				else
					pc += 3L;
				break;
			case 0x9A:	// ifne
				helps = (((unsigned short)code[pc+1])<<8) + ((unsigned short)code[pc+2]);
				helpl = methodFrame->pop();

				if(helpl != 0L)
					pc += ((signed short)helps);
				else
					pc += 3L;
				break;
			case 0x9B:	// iflt
				helps = (((unsigned short)code[pc+1])<<8) + ((unsigned short)code[pc+2]);
				helpl = methodFrame->pop();

				if(((signed long)helpl) < 0L)
					pc += ((signed short)helps);
				else
					pc += 3L;
				break;
			case 0x9C:	// ifge
				helps = (((unsigned short)code[pc+1])<<8) + ((unsigned short)code[pc+2]);
				helpl = methodFrame->pop();

				if(((signed long)helpl) >= 0L)
					pc += ((signed short)helps);
				else
					pc += 3L;
				break;
			case 0x9D:	// ifgt
				helps = (((unsigned short)code[pc+1])<<8) + ((unsigned short)code[pc+2]);
				helpl = methodFrame->pop();

				if(((signed long)helpl) > 0L)
					pc += ((signed short)helps);
				else
					pc += 3L;
				break;
			case 0x9E:	// ifle
				helps = (((unsigned short)code[pc+1])<<8) + ((unsigned short)code[pc+2]);
				helpl = methodFrame->pop();

				if(((signed long)helpl) <= 0L)
					pc += ((signed short)helps);
				else
					pc += 3L;
				break;
			case 0x9F:	// if_icmpeq
			case 0xA5:	// if_acmpeq
				helps = (((unsigned short)code[pc+1])<<8) + ((unsigned short)code[pc+2]);
				{
					signed long val2 = methodFrame->pop();
					signed long val1 = methodFrame->pop();

					if(val1 == val2)
						pc += ((signed short)helps);
					else
						pc += 3L;
				}
				break;
			case 0xA0:	// if_icmpne
			case 0xA6:	// if_acmpne
				helps = (((unsigned short)code[pc+1])<<8) + ((unsigned short)code[pc+2]);
				{
					signed long val2 = methodFrame->pop();
					signed long val1 = methodFrame->pop();

					if(val1 != val2)
						pc += ((signed short)helps);
					else
						pc += 3L;
				}
				break;
			case 0xA1:	// if_icmplt
				helps = (((unsigned short)code[pc+1])<<8) + ((unsigned short)code[pc+2]);
				{
					signed long val2 = methodFrame->pop();
					signed long val1 = methodFrame->pop();

					if(val1 < val2)
						pc += ((signed short)helps);
					else
						pc += 3L;
				}
				break;
			case 0xA2:	// if_icmpge
				helps = (((unsigned short)code[pc+1])<<8) + ((unsigned short)code[pc+2]);
				{
					signed long val2 = methodFrame->pop();
					signed long val1 = methodFrame->pop();

					if(val1 >= val2)
						pc += ((signed short)helps);
					else
						pc += 3L;
				}
				break;
			case 0xA3:	// if_icmpgt
				helps = (((unsigned short)code[pc+1])<<8) + ((unsigned short)code[pc+2]);
				{
					signed long val2 = methodFrame->pop();
					signed long val1 = methodFrame->pop();

					if(val1 > val2)
						pc += ((signed short)helps);
					else
						pc += 3L;
				}
				break;
			case 0xA4:	// if_icmple
				helps = (((unsigned short)code[pc+1])<<8) + ((unsigned short)code[pc+2]);
				{
					signed long val2 = methodFrame->pop();
					signed long val1 = methodFrame->pop();

					if(val1 <= val2)
						pc += ((signed short)helps);
					else
						pc += 3L;
				}
				break;
			case 0xA7:	// goto
				helps = (((unsigned short)code[pc+1])<<8) + ((unsigned short)code[pc+2]);
				pc += ((signed short)helps);
				break;
			case 0xA8:	// jsr
				helps = (((unsigned short)code[pc+1])<<8) + ((unsigned short)code[pc+2]);
				methodFrame->push(pc + 3L);
				pc += ((signed short)helps);
				break;
			case 0xA9:	// ret
				helps = ((unsigned short)code[pc+1]);
				pc = methodFrame->get(helps);
				break;
			case 0xAA:	// tableswitch
				{
					signed long index = methodFrame->pop();
					unsigned long pos = ((pc) & 0xFFFFFFFCL) + 4L;
					signed long def = (((unsigned long)code[pos  ])<<24) + (((unsigned long)code[pos+1])<<16) + (((unsigned long)code[pos+ 2])<<8) + ((unsigned long)code[pos+ 3]);
					signed long low = (((unsigned long)code[pos+4])<<24) + (((unsigned long)code[pos+5])<<16) + (((unsigned long)code[pos+ 6])<<8) + ((unsigned long)code[pos+ 7]);
					signed long high= (((unsigned long)code[pos+8])<<24) + (((unsigned long)code[pos+9])<<16) + (((unsigned long)code[pos+10])<<8) + ((unsigned long)code[pos+11]);

					if((index >= low) && (index <= high)) {
						pos+=12L;
						pos+=4L * (index - low);
						signed long offset = (((unsigned long)code[pos])<<24) + (((unsigned long)code[pos+1])<<16) + (((unsigned long)code[pos+2])<<8) + ((unsigned long)code[pos+3]);
						pc += offset;
					}
					else
						pc += def;
				}
				break;
			case 0xAB:	// lookupswitch
				{
					signed long key = methodFrame->pop();
					unsigned long pos = ((pc) & 0xFFFFFFFCL) + 4L;
					signed long def   = (((unsigned long)code[pos  ])<<24) + (((unsigned long)code[pos+1])<<16) + (((unsigned long)code[pos+2])<<8) + ((unsigned long)code[pos+3]);
					unsigned long pairs=(((unsigned long)code[pos+4])<<24) + (((unsigned long)code[pos+5])<<16) + (((unsigned long)code[pos+6])<<8) + ((unsigned long)code[pos+7]);
					signed long match = 0L;
					signed long offset = 0L;
					do {
						pos += 8L;
						match = (((unsigned long)code[pos  ])<<24) + (((unsigned long)code[pos+1])<<16) + (((unsigned long)code[pos+2])<<8) + ((unsigned long)code[pos+3]);
						offset= (((unsigned long)code[pos+4])<<24) + (((unsigned long)code[pos+5])<<16) + (((unsigned long)code[pos+6])<<8) + ((unsigned long)code[pos+7]);
						pairs--;
					}
					while((pairs > 0L) && (match < key));

					if(match == key)
						pc += offset;
					else
						pc +=def;
				}
				break;
			case 0xAC:	// ireturn
			case 0xAE:	// freturn
			case 0xB0:	// areturn
				{
					stop = 1;
					Frame *callerFrame = methodFrame->getParent();
					if(callerFrame) {
						callerFrame->push(methodFrame->pop());
					}
				}
				break;
			case 0xAD:	// lreturn
			case 0xAF:	// dreturn
				{
					stop = 1;
					Frame *callerFrame = methodFrame->getParent();
					if(callerFrame) {
						callerFrame->push(methodFrame->peek(1));
						callerFrame->push(methodFrame->pop());
					}
				}
				break;
			case 0xB1:	// return
				stop = 1;
				break;
			case 0xB2:	// getstatic
				helps = (((unsigned short)code[pc+1])<<8) + ((unsigned short)code[pc+2]);
				if(constPool[helps]->isFieldRef()) {
					unsigned short classRef = constPool[helps]->getWord();
					unsigned short nameType = constPool[helps]->getWord2();
					unsigned short className= constPool[classRef]->getWord();
					unsigned short fieldName= constPool[nameType]->getWord();
					unsigned short fieldType= constPool[nameType]->getWord2();
					char *fieldTypeS = constPool[fieldType]->getCString();

					if(!globalClassStack->hasClass(constPool[className]->getCString()))
						globalClassStack->loadClass(constPool[className]->getCString());

					Java *theClass = globalClassStack->getClass(constPool[className]->getCString());

					if(theClass) {
						ObjectField *objField = theClass->getStaticField(constPool[fieldName]->getCString(), NULL);
						if(objField) {
							if((fieldTypeS[0] == 'D') || (fieldTypeS[0] == 'J')) {
								// Field is 64 Bit
								unsigned char *qwd = objField->getQWord();

								methodFrame->push((((unsigned long)qwd[0])<<24) + (((unsigned long)qwd[1])<<16) + (((unsigned long)qwd[2])<<8) + ((unsigned long)qwd[3]));
								methodFrame->push((((unsigned long)qwd[4])<<24) + (((unsigned long)qwd[5])<<16) + (((unsigned long)qwd[6])<<8) + ((unsigned long)qwd[7]));
							}
							else {
								// Field is 32 Bit
								methodFrame->push(objField->getLong());
							}
						}
					}
				}
				pc+=3L;
				break;
			case 0xB3:	// putstatic
				helps = (((unsigned short)code[pc+1])<<8) + ((unsigned short)code[pc+2]);
				if(constPool[helps]->isFieldRef()) {
					unsigned short classRef = constPool[helps]->getWord();
					unsigned short nameType = constPool[helps]->getWord2();
					unsigned short className= constPool[classRef]->getWord();
					unsigned short fieldName= constPool[nameType]->getWord();
					unsigned short fieldType= constPool[nameType]->getWord2();
					char *fieldTypeS = constPool[fieldType]->getCString();

					if(!globalClassStack->hasClass(constPool[className]->getCString()))
						globalClassStack->loadClass(constPool[className]->getCString());

					Java *theClass = globalClassStack->getClass(constPool[className]->getCString());

					if(theClass) {
						ObjectField *objField = theClass->getStaticField(constPool[fieldName]->getCString(), NULL);
						if(objField) {
							if((fieldTypeS[0] == 'D') || (fieldTypeS[0] == 'J')) {
								// Field is 64 Bit
								unsigned char *qwd = objField->getQWord();
								if(!qwd) qwd = new unsigned char[8];
								helpl = methodFrame->pop();
								qwd[4] = (helpl >> 24) & 0xFFL;
								qwd[5] = (helpl >> 16) & 0xFFL;
								qwd[6] = (helpl >> 8)  & 0xFFL;
								qwd[7] = (helpl & 0xFFL);
								helpl = methodFrame->pop();
								qwd[0] = (helpl >> 24) & 0xFFL;
								qwd[1] = (helpl >> 16) & 0xFFL;
								qwd[2] = (helpl >> 8)  & 0xFFL;
								qwd[3] = (helpl & 0xFFL);
								objField->setQWord(qwd);
							}
							else {
								// Field is 32 Bit
								objField->setLong(methodFrame->pop());
							}
						}
					}
				}
				pc+=3L;
				break;
			case 0xB4:	// getfield
				{
					helps = (((unsigned short)code[pc+1])<<8) + ((unsigned short)code[pc+2]);
					helpl = methodFrame->pop();
					if(constPool[helps]->isFieldRef()) {
						helps = constPool[helps]->getWord2();
						if(constPool[helps]->isNameAndType()) {
							unsigned short typeInfo = constPool[helps]->getWord2();
							helps = constPool[helps]->getWord();
							if(constPool[helps]->isUtf8()) {
								ObjectInfo *objInf = globalObjectStack->getObjectInfo(helpl);
								if(objInf) {
									ObjectField *field = objInf->getField(constPool[helps]->getCString());
									if(field) {
										char *fieldType = constPool[typeInfo]->getCString();
										if((fieldType[0] == 'D') || (fieldType[0] == 'J')) {
											// 64 Bit Value
											unsigned char *qwd = field->getQWord();
											methodFrame->push((((unsigned long)qwd[0])<<24) + (((unsigned long)qwd[1])<<16) + (((unsigned long)qwd[2])<<8) + ((unsigned long)qwd[3]));
											methodFrame->push((((unsigned long)qwd[4])<<24) + (((unsigned long)qwd[5])<<16) + (((unsigned long)qwd[6])<<8) + ((unsigned long)qwd[7]));
										}
										else {
											// 32 Bit Value
											methodFrame->push(field->getLong());
										}
									}
								}
							}
						}
					}
				}
				pc+=3L;
				break;
			case 0xB5:	// putfield
				{
					helps = (((unsigned short)code[pc+1])<<8) + ((unsigned short)code[pc+2]);
					if(constPool[helps]->isFieldRef()) {
						helps = constPool[helps]->getWord2();
						if(constPool[helps]->isNameAndType()) {
							unsigned short typeInfo = constPool[helps]->getWord2();
							helps = constPool[helps]->getWord();
							if(constPool[helps]->isUtf8()) {
								char typec = constPool[typeInfo]->getCString()[0];
								unsigned long valHi = 0L;
								unsigned long valLo = 0L;
								if((typec == 'D') || (typec == 'J')) valLo = methodFrame->pop();
								valHi = methodFrame->pop();
								helpl = methodFrame->pop();

								ObjectInfo *objInf = globalObjectStack->getObjectInfo(helpl);
								if(objInf) {
									ObjectField *field = objInf->getField(constPool[helps]->getCString());
									if(field) {
										char *fieldType = constPool[typeInfo]->getCString();
										if((typec == 'D') || (typec == 'J')) {
											// 64 Bit Value
											unsigned char *qwd = field->getQWord();
											if(!qwd) qwd = new unsigned char[8];
											qwd[4] = (valLo>>24) & 0xFFL;
											qwd[5] = (valLo>>16) & 0xFFL;
											qwd[6] = (valLo>>8)  & 0xFFL;
											qwd[7] = (valLo & 0xFFL);
											helpl = methodFrame->pop();
											qwd[0] = (valHi>>24) & 0xFFL;
											qwd[1] = (valHi>>16) & 0xFFL;
											qwd[2] = (valHi>>8)  & 0xFFL;
											qwd[3] = (valHi & 0xFFL);
											field->setQWord(qwd);
										}
										else {
											// 32 Bit Value
											field->setLong(valHi);
										}
									}
								}
							}
						}
					}
				}
				pc+=3L;
				break;
			case 0xB6:	// invokevirtual
				helps = (((unsigned short)code[pc+1])<<8) + ((unsigned short)code[pc+2]);

				if(constPool[helps]->isMethodRef()) {
					unsigned short nameType = constPool[helps]->getWord2();
					unsigned short methName = constPool[nameType]->getWord();
					unsigned short methType = constPool[nameType]->getWord2();
					char *fullMethodName;

					fullMethodName = new char[strlen(constPool[methName]->getCString()) + strlen(constPool[methType]->getCString()) + 1];
					strcpy(fullMethodName, constPool[methName]->getCString());
					strcat(fullMethodName, constPool[methType]->getCString());
#ifdef JDEBUG2
					if(debug) {
						Forbid();
						printf("INVOKEVIRTUAL (B6) %s\n", fullMethodName);
						Permit();
					}
#endif

					// First, find how many Parameters to find hashRef!

					int params = 0;
					char *methTypeS = constPool[methType]->getCString();
					while(*methTypeS && (*methTypeS != ')')) {
						switch(*methTypeS) {
							case 'B':
							case 'C':
							case 'F':
							case 'I':
							case 'S':
							case 'Z':
								params++;
								break;
							case 'D':
							case 'J':
								params+=2;
								break;
							case 'L':
								params++;
								while(*methTypeS && (*methTypeS != ';')) methTypeS++;
								break;
							case '[':
								params++;
								while(*methTypeS == '[') methTypeS++;
								switch(*methTypeS) {
									case 'L':
										while(*methTypeS && (*methTypeS != ';')) methTypeS++;
										break;
								}
								break;
						}
						if(*methTypeS) methTypeS++;
					}

					ObjectInfo *objInf = globalObjectStack->getObjectInfo(methodFrame->peek(params));
					if(objInf) {
						Java *classHandler = objInf->getClassHandler();
						if(classHandler) {
							exception = classHandler->runMethod(fullMethodName, methodFrame);
						}
						else {
							Java *exc = globalClassStack->getClass("java/lang/NullPointerException");
							if(exc) {
								exception = exc->instantiate();
								methodFrame->push(exception);
								exc->runMethod("<init>()V", methodFrame);
							}
						}
					}
					else {
						Java *exc = globalClassStack->getClass("java/lang/NullPointerException");
						if(exc) {
							exception = exc->instantiate();
							methodFrame->push(exception);
							exc->runMethod("<init>()V", methodFrame);
						}
					}

					delete[] fullMethodName;
				}
				else {
					Java *exc = globalClassStack->getClass("java/lang/NullPointerException");
					if(exc) {
						exception = exc->instantiate();
						methodFrame->push(exception);
						exc->runMethod("<init>()V", methodFrame);
					}
				}

				pc+=3L;
				break;
			case 0xB7:	// invokespecial
				helps = (((unsigned short)code[pc+1])<<8) + ((unsigned short)code[pc+2]);

				if(constPool[helps]->isMethodRef()) {
					unsigned short clsName	= constPool[helps]->getWord();
					unsigned short nameType = constPool[helps]->getWord2();
					unsigned short methName = constPool[nameType]->getWord();
					unsigned short methType = constPool[nameType]->getWord2();
					if(constPool[clsName]->isClass()) clsName = constPool[clsName]->getWord();
					char *fullMethodName;

					fullMethodName = new char[strlen(constPool[methName]->getCString()) + strlen(constPool[methType]->getCString()) + 1];
					strcpy(fullMethodName, constPool[methName]->getCString());
					strcat(fullMethodName, constPool[methType]->getCString());

					// First, find how many Parameters to find hashRef!

					int params = 0;
					char *methTypeS = constPool[methType]->getCString();
					while(*methTypeS && (*methTypeS != ')')) {
						switch(*methTypeS) {
							case 'B':
							case 'C':
							case 'F':
							case 'I':
							case 'S':
							case 'Z':
								params++;
								break;
							case 'D':
							case 'J':
								params+=2;
								break;
							case 'L':
								params++;
								while(*methTypeS && (*methTypeS != ';')) methTypeS++;
								break;
							case '[':
								params++;
								while(*methTypeS == '[') methTypeS++;
								switch(*methTypeS) {
									case 'L':
										while(*methTypeS && (*methTypeS != ';')) methTypeS++;
										break;
								}
								break;
						}
						if(*methTypeS) methTypeS++;
					}

					ObjectInfo *objInf = globalObjectStack->getObjectInfo(methodFrame->peek(params));
					if(objInf) {
						if(parent->isSuper() && (fullMethodName[0] != '<') && parent->isSuperClass(constPool[clsName]->getCString())) {
							// Special
#ifdef JDEBUG
	if(debug) {
		Forbid();
		printf("USING SUPERCLASS !!!\n");
		Permit();
	}
#endif
							Java *clObj = globalClassStack->getClass(parent->getSuperClass());
							if(clObj) {
								clObj->runMethod(fullMethodName, methodFrame);
							}
							else {
								// COME BACK !!!! Throw Exception !!!!
							}
						}
						else {
							// Like "Static" call
							Java *clObj = globalClassStack->getClass(constPool[clsName]->getCString());
							if(clObj) {
								clObj->runMethod(fullMethodName, methodFrame);
							}
							else {
								// COME BACK !!!! Throw Exception !!!!
							}
						}


/*						Java *classHandler = objInf->getClassHandler();
						if(classHandler) {
							CodeAttribute *meth = classHandler->getMethod(fullMethodName);
							if(meth == this) {
								char *supCl = classHandler->getSuperClass();
								if(!globalClassStack->hasClass(supCl))
									globalClassStack->loadClass(supCl);
								classHandler = globalClassStack->getClass(supCl);
								if(classHandler) {
									classHandler->runMethod(fullMethodName, methodFrame);
								}
							}
							else {
								exception = classHandler->runMethod(fullMethodName, methodFrame);
							}
						} */
					}

					delete[] fullMethodName;
				}

				pc+=3L;
				break;
			case 0xB8:	// invokestatic
				helps = (((unsigned short)code[pc+1])<<8) + ((unsigned short)code[pc+2]);
				if(constPool[helps]->isMethodRef()) {
					unsigned short clsName	= constPool[helps]->getWord();
					unsigned short nameType = constPool[helps]->getWord2();
					unsigned short methName = constPool[nameType]->getWord();
					unsigned short methType = constPool[nameType]->getWord2();
					char *fullMethodName;

					if(constPool[clsName]->isClass()) clsName = constPool[clsName]->getWord();

					fullMethodName = new char[strlen(constPool[methName]->getCString()) + strlen(constPool[methType]->getCString()) + 1];
					strcpy(fullMethodName, constPool[methName]->getCString());
					strcat(fullMethodName, constPool[methType]->getCString());
#ifdef JDEBUG
	if(debug) {
		Forbid();
		printf("Method name for static call: %s\n", fullMethodName);
		Permit();
	}
#endif

					// First, find how many Parameters to find hashRef!

					int params = 0;
					char *methTypeS = constPool[methType]->getCString();
					while(*methTypeS && (*methTypeS != ')')) {
						switch(*methTypeS) {
							case 'B':
							case 'C':
							case 'F':
							case 'I':
							case 'S':
							case 'Z':
								params++;
								break;
							case 'D':
							case 'J':
								params+=2;
								break;
							case 'L':
								params++;
								while(*methTypeS && (*methTypeS != ';')) methTypeS++;
								break;
							case '[':
								params++;
								while(*methTypeS == '[') methTypeS++;
								switch(*methTypeS) {
									case 'L':
										while(*methTypeS && (*methTypeS != ';')) methTypeS++;
										break;
								}
								break;
						}
						if(*methTypeS) methTypeS++;
					}

					char *supCl = constPool[clsName]->getCString();
#ifdef JDEBUG
	if(debug) {
		Forbid();
		printf("Class for static call: %s\n", supCl);
		Permit();
	}
#endif
					Java *classHandler = globalClassStack->getClass(supCl);
					if(classHandler) {
#ifdef JDEBUG
	if(debug > 1) {
		Forbid();
		printf("SOME Method IS being run !!!\n");
		Permit();
	}
#endif
						exception = classHandler->runMethod(fullMethodName, methodFrame);
					}

					delete[] fullMethodName;
				}
				pc+=3L;
				break;
			case 0xB9:	// invokeinterface	COME BACK !!!!
				// This is currently IDENTICAL to
				// invokevirtual !!!!
				helps = (((unsigned short)code[pc+1])<<8) + ((unsigned short)code[pc+2]);
				if(constPool[helps]->isInterfaceMethodRef()) {
					unsigned short nameType = constPool[helps]->getWord2();
					unsigned short methName = constPool[nameType]->getWord();
					unsigned short methType = constPool[nameType]->getWord2();
					char *fullMethodName;

					fullMethodName = new char[strlen(constPool[methName]->getCString()) + strlen(constPool[methType]->getCString()) + 1];
					strcpy(fullMethodName, constPool[methName]->getCString());
					strcat(fullMethodName, constPool[methType]->getCString());

#ifdef JDEBUG
					if(debug) {
						Forbid();
						printf("INVOKEINTERFACE (B9) %s\n", fullMethodName);
						Permit();
					}
#endif

					// First, find how many Parameters to find hashRef!

					int params = 0;
					char *methTypeS = constPool[methType]->getCString();
					while(*methTypeS && (*methTypeS != ')')) {
						switch(*methTypeS) {
							case 'B':
							case 'C':
							case 'F':
							case 'I':
							case 'S':
							case 'Z':
								params++;
								break;
							case 'D':
							case 'J':
								params+=2;
								break;
							case 'L':
								params++;
								while(*methTypeS && (*methTypeS != ';')) methTypeS++;
								break;
							case '[':
								params++;
								while(*methTypeS == '[') methTypeS++;
								switch(*methTypeS) {
									case 'L':
										while(*methTypeS && (*methTypeS != ';')) methTypeS++;
										break;
								}
								break;
						}
						if(*methTypeS) methTypeS++;
					}
#ifdef JDEBUG
if(debug) {
	Forbid();
	printf("There are %i parameters\n", (int)params);
	Permit();
}
#endif

					ObjectInfo *objInf = globalObjectStack->getObjectInfo(methodFrame->peek(params));
					if(objInf) {
						Java *classHandler = objInf->getClassHandler();
						if(classHandler) {
#ifdef JDEBUG
	if(debug) {
		Forbid();
		printf("Running INTERFACE method %s in class %s\n", fullMethodName, classHandler->getClassName());
		Permit();
	}
#endif
							exception = classHandler->runMethod(fullMethodName, methodFrame);
						}
						else {
							Java *exc = globalClassStack->getClass("java/lang/NullPointerException");
							if(exc) {
								exception = exc->instantiate();
								methodFrame->push(exception);
								exc->runMethod("<init>()V", methodFrame);
							}
						}
					}
					else {
						Java *exc = globalClassStack->getClass("java/lang/NullPointerException");
						if(exc) {
							exception = exc->instantiate();
							methodFrame->push(exception);
							exc->runMethod("<init>()V", methodFrame);
						}
					}

					delete[] fullMethodName;
				}
				else {
					Java *exc = globalClassStack->getClass("java/lang/NullPointerException");
					if(exc) {
						exception = exc->instantiate();
						methodFrame->push(exception);
						exc->runMethod("<init>()V", methodFrame);
					}
				}

				pc+=5L;
				break;
			case 0xBA:	// UNUSED
				pc++;
				break;
			case 0xBB:	// new
				helps = (((unsigned short)code[pc+1])<<8) + ((unsigned short)code[pc+2]);
				if(constPool[helps]->isClass()) {
					helps = constPool[helps]->getWord();
					if(constPool[helps]->isUtf8()) {
						if(!globalClassStack->hasClass(constPool[helps]->getCString()))
							globalClassStack->loadClass(constPool[helps]->getCString());

						Java *clPtr = globalClassStack->getClass(constPool[helps]->getCString());
						if(clPtr) {
							helpl = clPtr->instantiate();
							methodFrame->push(helpl);
						}
					}
				}
				pc+=3L;
				break;
			case 0xBC:	// newarray
				helps = (unsigned short)code[pc+1];
				helpl = methodFrame->pop();
				{
					JArray *aCls = (JArray *)globalClassStack->getClass("java/lang/reflect/Array");
					if(aCls) {
						unsigned long arrayRef = aCls->create(helps, helpl);
#ifdef JDEBUG
	if(debug) {
		Forbid();
		printf("Array Reference: %i\n", (int)arrayRef);
		if(arrayRef == 0xFF000000L) printf("NULL !!!!\n");
		Permit();
	}
#endif
						methodFrame->push(arrayRef);
					}
				}
				pc+=2L;
				break;
			case 0xBD:	// anewarray
				helps = (((unsigned short)code[pc+1])<<8) + ((unsigned short)code[pc+2]);
				helpl = methodFrame->pop();
				{
					if(constPool[helps]->isClass()) {
						helps = constPool[helps]->getWord();
						if(constPool[helps]->isUtf8()) {
							JArray *aCls = (JArray *)globalClassStack->getClass("java/lang/reflect/Array");
							if(aCls) {
								methodFrame->push(aCls->aCreate(constPool[helps]->getCString(), helpl));
							}
						}
					}
				}
				pc+=3L;
				break;
			case 0xBE:	// arraylength
				helpl = methodFrame->pop();
				{
					ObjectInfo *objInf = globalObjectStack->getObjectInfo(helpl);
					helpl = 0L;
					if(objInf) {
						ObjectField *field = objInf->getField("<size>");
						if(field)
							helpl = field->getLong();
						methodFrame->push(helpl);
					}
					else {
						Java *exc = globalClassStack->getClass("java/lang/NullPointerException");
						if(exc) {
							exception = exc->instantiate();
							methodFrame->push(exception);
							exc->runMethod("<init>()V", methodFrame);
						}
					}
				}
				pc++;
				break;
			case 0xBF:	// athrow
				exception = methodFrame->pop();
				if(exception == 0xFF000000L) {
					if(!globalClassStack->hasClass("java/lang/NullPointerException"))
						globalClassStack->loadClass("java/lang/NullPointerException");
					Java *exc = globalClassStack->getClass("java/lang/NullPointerException");
					exception = exc->instantiate();
					methodFrame->push(exception);
					exc->runMethod("<init>()V", methodFrame);
				}
				pc++;
				break;
			case 0xC0:	// checkcast
				helpl = methodFrame->peek(0);
				helps = (((unsigned short)code[pc+1])<<8) + ((unsigned short)code[pc+2]);

				if(helpl != 0xFF000000L) {
					// If object is not null, then check for classcast:

					ObjectInfo *objInf = globalObjectStack->getObjectInfo(helpl);
					if(objInf) {
						Java *clObj = objInf->getClassHandler();
						if(clObj) {
							if(constPool[helps]->isClass()) {
								helps = constPool[helps]->getWord();
								if(constPool[helps]->isUtf8()) {
									if(!clObj->checkCast(constPool[helps]->getCString())) {
										// Throw a ClassCastException
										if(!globalClassStack->hasClass("java/lang/ClassCastException"))
											globalClassStack->loadClass("java/lang/ClassCastException");
										Java *exc = globalClassStack->getClass("java/lang/ClassCastException");
										exception = exc->instantiate();
										methodFrame->push(exception);
										exc->runMethod("<init>()V", methodFrame);
									}
								}
							}
						}
					}
				}
				pc+=3L;
				break;
			case 0xC1:	// instanceof
				helpl = methodFrame->pop();
				helps = (((unsigned short)code[pc+1])<<8) + ((unsigned short)code[pc+2]);

				if(helpl != 0xFF000000L) {
					ObjectInfo *objInf = globalObjectStack->getObjectInfo(helpl);
					if(objInf) {
						Java *clObj = objInf->getClassHandler();
						if(clObj) {
							if(constPool[helps]->isClass()) {
								helps = constPool[helps]->getWord();
								if(constPool[helps]->isUtf8()) {
									if(clObj->instanceOf(constPool[helps]->getCString()))
										methodFrame->push(1L);
									else
										methodFrame->push(0L);
								}
							}
						}
					}
				}
				else
					methodFrame->push(0L);

				pc+=3L;
				break;
			case 0xC2:	// monitorenter	COME BACK !!!!
				methodFrame->pop();
				Forbid();	// UNHAPPY !!!!
				pc++;
				break;
			case 0xC3:	// monitorexit	COME BACK !!!!
				methodFrame->pop();
				Permit();	// UNHAPPY !!!!
				pc++;
				break;
			case 0xC4:	// wide
				wide = 2;
				pc++;
				break;
			case 0xC5:	// multianewarray
				helps = (((unsigned short)code[pc+1])<<8) + ((unsigned short)code[pc+2]);
				helpl = ((unsigned long)code[pc+3]);

				{
					if(constPool[helps]->isClass()) {
						helps = constPool[helps]->getWord();
						if(constPool[helps]->isUtf8()) {
							JArray *aCls = (JArray *)globalClassStack->getClass("java/lang/reflect/Array");
							if(aCls) {
								unsigned long arrRef = aCls->multiCreate(constPool[helps]->getCString(), helpl, methodFrame);

								// Remove size(s) from stack
								for(unsigned long dimC=0; dimC<helpl; dimC++)
									methodFrame->pop();

								// Push result to stack
								methodFrame->push(arrRef);
							}
						}
					}
				}

				pc+=4L;
				break;
			case 0xC6:	// ifnull
				helps = (((unsigned short)code[pc+1])<<8) + ((unsigned short)code[pc+2]);
				helpl = methodFrame->pop();
				if(helpl == 0xFF000000L)
					pc += ((signed short)helps);
				else
					pc += 3L;
				break;
			case 0xC7:	// ifnonnull
				helps = (((unsigned short)code[pc+1])<<8) + ((unsigned short)code[pc+2]);
				helpl = methodFrame->pop();
				if(helpl != 0xFF000000L)
					pc += ((signed short)helps);
				else
					pc += 3L;
				break;
			case 0xC8:	// goto_w
				helpl = (((unsigned long)code[pc+1])<<24) + (((unsigned long)code[pc+2])<<16) + (((unsigned long)code[pc+3])<<8) + ((unsigned long)code[pc+4]);
				pc += ((signed long)helps);
				break;
			case 0xC9:	// jsr_w
				helpl = (((unsigned long)code[pc+1])<<24) + (((unsigned long)code[pc+2])<<16) + (((unsigned long)code[pc+3])<<8) + ((unsigned long)code[pc+4]);
				methodFrame->push(pc + 5L);
				pc += ((signed short)helps);
				break;
			case 0xCA:	// breakpoint
				pc++;
				break;
			case 0xFE:	// impdep1
				pc++;
				break;
			case 0xFF:	// impdep2
				pc++;
				break;
			default:
				{
					if(!globalClassStack->hasClass("java/lang/VirtualMachineError"))
						globalClassStack->loadClass("java/lang/VirtualMachineError");
					Java *exc = globalClassStack->getClass("java/lang/VirtualMachineError");
					if(exc) {
						exception = exc->instantiate();
						methodFrame->push(exception);
						exc->runMethod("<init>()V", methodFrame);
					}
				}
				break;
		}
	}

	return 0L;
}

/* disassembleCode
 *
 * This Method prints out the disassembled JAVA-
 * Machine-Code (to stdout)
 */

void CodeAttribute::disassembleCode() {
	Forbid();
	unsigned long pc = 0L;
	int wide = 0;
	unsigned short help = 0;
	unsigned short help2 = 0;

	while(pc < codeLength) {
		switch(code[pc]) {
			case 0x00:	// nop
				printf("\t%6i\tnop\n", (int)pc);
				break;
			case 0x01:	// aconst_null
				printf("\t%6i\taconst_null\n", (int)pc);
				break;
			case 0x02:	// iconst_m1
				printf("\t%6i\ticonst_m1\n", (int)pc);
				break;
			case 0x03:	// iconst_0
				printf("\t%6i\ticonst_0\n", (int)pc);
				break;
			case 0x04:	// iconst_1
				printf("\t%6i\ticonst_1\n", (int)pc);
				break;
			case 0x05:	// iconst_2
				printf("\t%6i\ticonst_2\n", (int)pc);
				break;
			case 0x06:	// iconst_3
				printf("\t%6i\ticonst_3\n", (int)pc);
				break;
			case 0x07:	// iconst_4
				printf("\t%6i\ticonst_4\n", (int)pc);
				break;
			case 0x08:	// iconst_5
				printf("\t%6i\ticonst_5\n", (int)pc);
				break;
			case 0x09:	// lconst_0
				printf("\t%6i\tlconst_0\n", (int)pc);
				break;
			case 0x0A:	// lconst_1
				printf("\t%6i\tlconst_1\n", (int)pc);
				break;
			case 0x0B:	// fconst_0
				printf("\t%6i\tfconst_0\n", (int)pc);
				break;
			case 0x0C:	// fconst_1
				printf("\t%6i\tfconst_1\n", (int)pc);
				break;
			case 0x0D:	// fconst_2
				printf("\t%6i\tfconst_2\n", (int)pc);
				break;
			case 0x0E:	// dconst_0
				printf("\t%6i\tdconst_0\n", (int)pc);
				break;
			case 0x0F:	// dconst_1
				printf("\t%6i\tdconst_1\n", (int)pc);
				break;
			case 0x10:	// bipush (byte)
				printf("\t%6i\tbipush %i\n", (int)pc, (int)code[pc+1]);
				pc++;
				break;
			case 0x11:	// sipush (word)
				help = (((unsigned short)code[pc+1])<<8) + ((unsigned short)code[pc+2]);
				printf("\t%6i\tsipush %i\n", (int)pc, (int)help);
				pc+=2;
				break;
			case 0x12:	// ldc (index)
				printf("\t%6i\tldc %i\n", (int)pc, (int)code[pc+1]);
				pc++;
				break;
			case 0x13:	// ldc_w (index)
				help = (((unsigned short)code[pc+1])<<8) + ((unsigned short)code[pc+2]);
				printf("\t%6i\tldc_w %i\n", (int)pc, (int)help);
				pc+=2;
				break;
			case 0x14:	// ldc2_w (index)
				help = (((unsigned short)code[pc+1])<<8) + ((unsigned short)code[pc+2]);
				printf("\t%6i\tldc2_w %i\n", (int)pc, (int)help);
				pc+=2;
				break;
			case 0x15:	// iload
				if(wide) {
					help = (((unsigned short)code[pc+1])<<8) + ((unsigned short)code[pc+2]);
					pc++;
				}
				else
					help = ((unsigned short)code[pc+1]);
				printf("\t%6i\tiload %i\n", (int)pc, (int)help);
				pc++;
				break;
			case 0x16:	// lload (index)
				if(wide) {
					help = (((unsigned short)code[pc+1])<<8) + ((unsigned short)code[pc+2]);
					pc++;
				}
				else
					help = ((unsigned short)code[pc+1]);
				printf("\t%6i\tlload %i\n", (int)pc, (int)help);
				pc++;
				break;
			case 0x17:	// fload (index)
				if(wide) {
					help = (((unsigned short)code[pc+1])<<8) + ((unsigned short)code[pc+2]);
					pc++;
				}
				else
					help = ((unsigned short)code[pc+1]);
				printf("\t%6i\tfload %i\n", (int)pc, (int)help);
				pc++;
				break;
			case 0x18:	// dload (index)
				if(wide) {
					help = (((unsigned short)code[pc+1])<<8) + ((unsigned short)code[pc+2]);
					pc++;
				}
				else
					help = ((unsigned short)code[pc+1]);
				printf("\t%6i\tdload %i\n", (int)pc, (int)help);
				pc++;
				break;
			case 0x19:	// aload (index)
				if(wide) {
					help = (((unsigned short)code[pc+1])<<8) + ((unsigned short)code[pc+2]);
					pc++;
				}
				else
					help = ((unsigned short)code[pc+1]);
				printf("\t%6i\taload %i\n", (int)pc, (int)help);
				pc++;
				break;
			case 0x1A:	// iload_0
				printf("\t%6i\tiload_0\n", (int)pc);
				break;
			case 0x1B:	// iload_1
				printf("\t%6i\tiload_1\n", (int)pc);
				break;
			case 0x1C:	// iload_2
				printf("\t%6i\tiload_2\n", (int)pc);
				break;
			case 0x1D:	// iload_3
				printf("\t%6i\tiload_3\n", (int)pc);
				break;
			case 0x1E:	// lload_0
				printf("\t%6i\tlload_0\n", (int)pc);
				break;
			case 0x1F:	// lload_1
				printf("\t%6i\tlload_1\n", (int)pc);
				break;
			case 0x20:	// lload_2
				printf("\t%6i\tlload_2\n", (int)pc);
				break;
			case 0x21:	// lload_3
				printf("\t%6i\tlload_3\n", (int)pc);
				break;
			case 0x22:	// fload_0
				printf("\t%6i\tfload_0\n", (int)pc);
				break;
			case 0x23:	// fload_1
				printf("\t%6i\tfload_1\n", (int)pc);
				break;
			case 0x24:	// fload_2
				printf("\t%6i\tfload_2\n", (int)pc);
				break;
			case 0x25:	// fload_3
				printf("\t%6i\tfload_3\n", (int)pc);
				break;
			case 0x26:	// dload_0
				printf("\t%6i\tdload_0\n", (int)pc);
				break;
			case 0x27:	// dload_1
				printf("\t%6i\tdload_1\n", (int)pc);
				break;
			case 0x28:	// dload_2
				printf("\t%6i\tdload_2\n", (int)pc);
				break;
			case 0x29:	// dload_3
				printf("\t%6i\tdload_3\n", (int)pc);
				break;
			case 0x2A:	// aload_0
				printf("\t%6i\taload_0\n", (int)pc);
				break;
			case 0x2B:	// aload_1
				printf("\t%6i\taload_1\n", (int)pc);
				break;
			case 0x2C:	// aload_2
				printf("\t%6i\taload_2\n", (int)pc);
				break;
			case 0x2D:	// aload_3
				printf("\t%6i\taload_3\n", (int)pc);
				break;
			case 0x2E:	// iaload
				printf("\t%6i\tiaload\n", (int)pc);
				break;
			case 0x2F:	// laload
				printf("\t%6i\tlaload\n", (int)pc);
				break;
			case 0x30:	// faload
				printf("\t%6i\tfaload\n", (int)pc);
				break;
			case 0x31:	// daload
				printf("\t%6i\tdaload\n", (int)pc);
				break;
			case 0x32:	// aaload
				printf("\t%6i\taaload\n", (int)pc);
				break;
			case 0x33:	// baload
				printf("\t%6i\tbaload\n", (int)pc);
				break;
			case 0x34:	// caload
				printf("\t%6i\tcaload\n", (int)pc);
				break;
			case 0x35:	// saload
				printf("\t%6i\tsaload\n", (int)pc);
				break;
			case 0x36:	// istore (index)
				if(wide) {
					help = (((unsigned short)code[pc+1])<<8) + ((unsigned short)code[pc+2]);
					pc++;
				}
				else
					help = ((unsigned short)code[pc+1]);
				printf("\t%6i\tistore %i\n", (int)pc, (int)help);
				pc++;
				break;
			case 0x37:	// lstore (index)
				if(wide) {
					help = (((unsigned short)code[pc+1])<<8) + ((unsigned short)code[pc+2]);
					pc++;
				}
				else
					help = ((unsigned short)code[pc+1]);
				printf("\t%6i\tlstore %i\n", (int)pc, (int)help);
				pc++;
				break;
			case 0x38:	// fstore (index)
				if(wide) {
					help = (((unsigned short)code[pc+1])<<8) + ((unsigned short)code[pc+2]);
					pc++;
				}
				else
					help = ((unsigned short)code[pc+1]);
				printf("\t%6i\tfstore %i\n", (int)pc, (int)help);
				pc++;
				break;
			case 0x39:	// dstore (index)
				if(wide) {
					help = (((unsigned short)code[pc+1])<<8) + ((unsigned short)code[pc+2]);
					pc++;
				}
				else
					help = ((unsigned short)code[pc+1]);
				printf("\t%6i\tdstore %i\n", (int)pc, (int)help);
				pc++;
				break;
			case 0x3A:	// astore
				if(wide) {
					help = (((unsigned short)code[pc+1])<<8) + ((unsigned short)code[pc+2]);
					pc++;
				}
				else
					help = ((unsigned short)code[pc+1]);
				printf("\t%6i\tastore %i\n", (int)pc, (int)help);
				pc++;
				break;
			case 0x3B:	// istore_0
				printf("\t%6i\tistore_0\n", (int)pc);
				break;
			case 0x3C:	// istore_1
				printf("\t%6i\tistore_1\n", (int)pc);
				break;
			case 0x3D:	// istore_2
				printf("\t%6i\tistore_2\n", (int)pc);
				break;
			case 0x3E:	// istore_3
				printf("\t%6i\tistore_3\n", (int)pc);
				break;
			case 0x3F:	// lstore_0
				printf("\t%6i\tlstore_0\n", (int)pc);
				break;
			case 0x40:	// lstore_1
				printf("\t%6i\tlstore_1\n", (int)pc);
				break;
			case 0x41:	// lstore_2
				printf("\t%6i\tlstore_2\n", (int)pc);
				break;
			case 0x42:	// lstore_3
				printf("\t%6i\tlstore_3\n", (int)pc);
				break;
			case 0x43:	// fstore_0
				printf("\t%6i\tfstore_0\n", (int)pc);
				break;
			case 0x44:	// fstore_1
				printf("\t%6i\tfstore_1\n", (int)pc);
				break;
			case 0x45:	// fstore_2
				printf("\t%6i\tfstore_2\n", (int)pc);
				break;
			case 0x46:	// fstore_3
				printf("\t%6i\tfstore_3\n", (int)pc);
				break;
			case 0x47:	// dstore_0
				printf("\t%6i\tdstore_0\n", (int)pc);
				break;
			case 0x48:	// dstore_1
				printf("\t%6i\tdstore_1\n", (int)pc);
				break;
			case 0x49:	// dstore_2
				printf("\t%6i\tdstore_2\n", (int)pc);
				break;
			case 0x4A:	// dstore_3
				printf("\t%6i\tdstore_3\n", (int)pc);
				break;
			case 0x4B:	// astore_0
				printf("\t%6i\tastore_0\n", (int)pc);
				break;
			case 0x4C:	// astore_1
				printf("\t%6i\tastore_1\n", (int)pc);
				break;
			case 0x4D:	// astore_2
				printf("\t%6i\tastore_2\n", (int)pc);
				break;
			case 0x4E:	// astore_3
				printf("\t%6i\tastore_3\n", (int)pc);
				break;
			case 0x4F:	// iastore
				printf("\t%6i\tiastore\n", (int)pc);
				break;
			case 0x50:	// lastore
				printf("\t%6i\tlastore\n", (int)pc);
				break;
			case 0x51:	// fastore
				printf("\t%6i\tfastore\n", (int)pc);
				break;
			case 0x52:	// dastore
				printf("\t%6i\tdastore\n", (int)pc);
				break;
			case 0x53:	// aastore
				printf("\t%6i\taastore\n", (int)pc);
				break;
			case 0x54:	// bastore
				printf("\t%6i\tbastore\n", (int)pc);
				break;
			case 0x55:	// castore
				printf("\t%6i\tcastore\n", (int)pc);
				break;
			case 0x56:	// sastore
				printf("\t%6i\tsastore\n", (int)pc);
				break;
			case 0x57:	// pop
				printf("\t%6i\tpop\n", (int)pc);
				break;
			case 0x58:	// pop2
				printf("\t%6i\tpop2\n", (int)pc);
				break;
			case 0x59:	// dup
				printf("\t%6i\tdup\n", (int)pc);
				break;
			case 0x5A:	// dup_x1
				printf("\t%6i\tdup_x1\n", (int)pc);
				break;
			case 0x5B:	// dup_x2
				printf("\t%6i\tdup_x2\n", (int)pc);
				break;
			case 0x5C:	// dup2
				printf("\t%6i\tdup2\n", (int)pc);
				break;
			case 0x5D:	// dup2_x1
				printf("\t%6i\tdup2_x1\n", (int)pc);
				break;
			case 0x5E:	// dup2_x2
				printf("\t%6i\tdup2_x2\n", (int)pc);
				break;
			case 0x5F:	// swap
				printf("\t%6i\tswap\n", (int)pc);
				break;
			case 0x60:	// iadd
				printf("\t%6i\tiadd\n", (int)pc);
				break;
			case 0x61:	// ladd
				printf("\t%6i\tladd\n", (int)pc);
				break;
			case 0x62:	// fadd
				printf("\t%6i\tfadd\n", (int)pc);
				break;
			case 0x63:	// dadd
				printf("\t%6i\tdadd\n", (int)pc);
				break;
			case 0x64:	// isub
				printf("\t%6i\tisub\n", (int)pc);
				break;
			case 0x65:	// lsub
				printf("\t%6i\tlsub\n", (int)pc);
				break;
			case 0x66:	// fsub
				printf("\t%6i\tfsub\n", (int)pc);
				break;
			case 0x67:	// dsub
				printf("\t%6i\tdsub\n", (int)pc);
				break;
			case 0x68:	// imul
				printf("\t%6i\timul\n", (int)pc);
				break;
			case 0x69:	// lmul
				printf("\t%6i\tlmul\n", (int)pc);
				break;
			case 0x6A:	// fmul
				printf("\t%6i\tfmul\n", (int)pc);
				break;
			case 0x6B:	// dmul
				printf("\t%6i\tdmul\n", (int)pc);
				break;
			case 0x6C:	// idiv
				printf("\t%6i\tidiv\n", (int)pc);
				break;
			case 0x6D:	// ldiv
				printf("\t%6i\tldiv\n", (int)pc);
				break;
			case 0x6E:	// fdiv
				printf("\t%6i\tfdiv\n", (int)pc);
				break;
			case 0x6F:	// ddiv
				printf("\t%6i\tddiv\n", (int)pc);
				break;
			case 0x70:	// irem
				printf("\t%6i\tirem\n", (int)pc);
				break;
			case 0x71:	// lrem
				printf("\t%6i\tlrem\n", (int)pc);
				break;
			case 0x72:	// frem
				printf("\t%6i\tfrem\n", (int)pc);
				break;
			case 0x73:	// drem
				printf("\t%6i\tdrem\n", (int)pc);
				break;
			case 0x74:	// ineg
				printf("\t%6i\tineg\n", (int)pc);
				break;
			case 0x75:	// lneg
				printf("\t%6i\tlneg\n", (int)pc);
				break;
			case 0x76:	// fneg
				printf("\t%6i\tfneg\n", (int)pc);
				break;
			case 0x77:	// dneg
				printf("\t%6i\tdneg\n", (int)pc);
				break;
			case 0x78:	// ishl
				printf("\t%6i\tishl\n", (int)pc);
				break;
			case 0x79:	// lshl
				printf("\t%6i\tlshl\n", (int)pc);
				break;
			case 0x7A:	// ishr
				printf("\t%6i\tishr\n", (int)pc);
				break;
			case 0x7B:	// lshr
				printf("\t%6i\tlshr\n", (int)pc);
				break;
			case 0x7C:	// iushr
				printf("\t%6i\tiushr\n", (int)pc);
				break;
			case 0x7D:	// lushr
				printf("\t%6i\tlushr\n", (int)pc);
				break;
			case 0x7E:	// iand
				printf("\t%6i\tiand\n", (int)pc);
				break;
			case 0x7F:	// land
				printf("\t%6i\tland\n", (int)pc);
				break;
			case 0x80:	// ior
				printf("\t%6i\tior\n", (int)pc);
				break;
			case 0x81:	// lor
				printf("\t%6i\tlor\n", (int)pc);
				break;
			case 0x82:	// ixor
				printf("\t%6i\tixor\n", (int)pc);
				break;
			case 0x83:	// lxor
				printf("\t%6i\tlxor\n", (int)pc);
				break;
			case 0x84:	// iinc
				if(wide) {
					help = (((unsigned short)code[pc+1])<<8) + ((unsigned short)code[pc+2]);
					help2= (((unsigned short)code[pc+3])<<8) + ((unsigned short)code[pc+4]);
					pc+=2;
				}
				else {
					help = ((unsigned short)code[pc+1]);
					help2= ((unsigned short)code[pc+2]);
				}
				printf("\t%6i\tiinc %i, %i\n", (int)pc, (int)help, (int)help2);
				pc+=2;
				break;
			case 0x85:	// i2l
				printf("\t%6i\ti2l\n", (int)pc);
				break;
			case 0x86:	// i2f
				printf("\t%6i\ti2f\n", (int)pc);
				break;
			case 0x87:	// i2d
				printf("\t%6i\ti2d\n", (int)pc);
				break;
			case 0x88:	// l2i
				printf("\t%6i\tl2i\n", (int)pc);
				break;
			case 0x89:	// l2f
				printf("\t%6i\tl2f\n", (int)pc);
				break;
			case 0x8A:	// l2d
				printf("\t%6i\tl2d\n", (int)pc);
				break;
			case 0x8B:	// f2i
				printf("\t%6i\tf2i\n", (int)pc);
				break;
			case 0x8C:	// f2l
				printf("\t%6i\tf2l\n", (int)pc);
				break;
			case 0x8D:	// f2d
				printf("\t%6i\tf2d\n", (int)pc);
				break;
			case 0x8E:	// d2i
				printf("\t%6i\td2i\n", (int)pc);
				break;
			case 0x8F:	// d2l
				printf("\t%6i\td2l\n", (int)pc);
				break;
			case 0x90:	// d2f
				printf("\t%6i\td2f\n", (int)pc);
				break;
			case 0x91:	// i2b
				printf("\t%6i\ti2b\n", (int)pc);
				break;
			case 0x92:	// i2c
				printf("\t%6i\ti2c\n", (int)pc);
				break;
			case 0x93:	// i2s
				printf("\t%6i\ti2s\n", (int)pc);
				break;
			case 0x94:	// lcmp
				printf("\t%6i\tlcmp\n", (int)pc);
				break;
			case 0x95:	// fcmpl
				printf("\t%6i\tfcmpl\n", (int)pc);
				break;
			case 0x96:	// fcmpg
				printf("\t%6i\tfcmpg\n", (int)pc);
				break;
			case 0x97:	// dcmpl
				printf("\t%6i\tdcmpl\n", (int)pc);
				break;
			case 0x98:	// dcmpg
				printf("\t%6i\tdcmpg\n", (int)pc);
				break;
			case 0x99:	// ifeq
				help = (((unsigned short)code[pc+1])<<8) + ((unsigned short)code[pc+2]);
				printf("\t%6i\tifeq %i\n", (int)pc, (int)help);
				pc+=2;
				break;
			case 0x9A:	//	ifne
				help = (((unsigned short)code[pc+1])<<8) + ((unsigned short)code[pc+2]);
				printf("\t%6i\tifne %i\n", (int)pc, (int)help);
				pc+=2;
				break;
			case 0x9B:	// iflt
				help = (((unsigned short)code[pc+1])<<8) + ((unsigned short)code[pc+2]);
				printf("\t%6i\tiflt %i\n", (int)pc, (int)help);
				pc+=2;
				break;
			case 0x9C:	// ifge
				help = (((unsigned short)code[pc+1])<<8) + ((unsigned short)code[pc+2]);
				printf("\t%6i\tifge %i\n", (int)pc, (int)help);
				pc+=2;
				break;
			case 0x9D:	// ifgt
				help = (((unsigned short)code[pc+1])<<8) + ((unsigned short)code[pc+2]);
				printf("\t%6i\tifgt %i\n", (int)pc, (int)help);
				pc+=2;
				break;
			case 0x9E:	//	ifle
				help = (((unsigned short)code[pc+1])<<8) + ((unsigned short)code[pc+2]);
				printf("\t%6i\tifle %i\n", (int)pc, (int)help);
				pc+=2;
				break;
			case 0x9F:	// if_icmpeq
				help = (((unsigned short)code[pc+1])<<8) + ((unsigned short)code[pc+2]);
				printf("\t%6i\tif_icmpeq %i\n", (int)pc, (int)help);
				pc+=2;
				break;
			case 0xA0:	// if_icmpne
				help = (((unsigned short)code[pc+1])<<8) + ((unsigned short)code[pc+2]);
				printf("\t%6i\tif_icmpne %i\n", (int)pc, (int)help);
				pc+=2;
				break;
			case 0xA1:	// if_icmplt
				help = (((unsigned short)code[pc+1])<<8) + ((unsigned short)code[pc+2]);
				printf("\t%6i\tif_icmplt %i\n", (int)pc, (int)help);
				pc+=2;
				break;
			case 0xA2:	// if_icmpge
				help = (((unsigned short)code[pc+1])<<8) + ((unsigned short)code[pc+2]);
				printf("\t%6i\tif_icmpge %i\n", (int)pc, (int)help);
				pc+=2;
				break;
			case 0xA3:	// if_icmpgt
				help = (((unsigned short)code[pc+1])<<8) + ((unsigned short)code[pc+2]);
				printf("\t%6i\tif_icmpgt %i\n", (int)pc, (int)help);
				pc+=2;
				break;
			case 0xA4:	// if_icmple
				help = (((unsigned short)code[pc+1])<<8) + ((unsigned short)code[pc+2]);
				printf("\t%6i\tif_icmple %i\n", (int)pc, (int)help);
				pc+=2;
				break;
			case 0xA5:	// if_acmpeq
				help = (((unsigned short)code[pc+1])<<8) + ((unsigned short)code[pc+2]);
				printf("\t%6i\tif_acmpeq %i\n", (int)pc, (int)help);
				pc+=2;
				break;
			case 0xA6:	// if_acmpne
				help = (((unsigned short)code[pc+1])<<8) + ((unsigned short)code[pc+2]);
				printf("\t%6i\tif_acmpne %i\n", (int)pc, (int)help);
				pc+=2;
				break;
			case 0xA7:	// goto
				help = (((unsigned short)code[pc+1])<<8) + ((unsigned short)code[pc+2]);
				printf("\t%6i\tgoto %i\n", (int)pc, (int)help);
				pc+=2;
				break;
			case 0xA8:	// jsr
				help = (((unsigned short)code[pc+1])<<8) + ((unsigned short)code[pc+2]);
				printf("\t%6i\tjsr %i\n", (int)pc, (int)help);
				pc+=2;
				break;
			case 0xA9:	// ret
				if(wide) {
					help = (((unsigned short)code[pc+1])<<8) + ((unsigned short)code[pc+2]);
					pc++;
				}
				else
					help = ((unsigned short)code[pc+1]);
				printf("\t%6i\tret %i\n", (int)pc, (int)help);
				pc++;
				break;
			case 0xAA:	// tableswitch
				printf("\t%6i\ttableswitch ", (int)pc);
				pc++;
				while(pc%4)pc++;
				{
					unsigned long def = (((unsigned long)code[pc])<<24) + (((unsigned long)code[pc+1])<<16) + (((unsigned long)code[pc+2])<<8) + ((unsigned long)code[pc+3]);
					pc+=4L;
					unsigned long hlp1 = (((unsigned long)code[pc])<<24) + (((unsigned long)code[pc+1])<<16) + (((unsigned long)code[pc+2])<<8) + ((unsigned long)code[pc+3]);
					unsigned long hlp2 = (((unsigned long)code[pc+4])<<24)+(((unsigned long)code[pc+5])<<16) + (((unsigned long)code[pc+6])<<8) + ((unsigned long)code[pc+7]);
					pc+=((hlp2 - hlp1 + 1L) * 4L);
					printf("default: %i, from %i to %i\n", (int)def, (int)hlp1, (int)hlp2);
				}
				pc--;
				break;
			case 0xAB:	// lookupswitch
				printf("\t%6i\tlookupswitch\n", (int)pc);
				pc++;
				while(pc%4)pc++;
				pc+=4;
				{
					unsigned long hlp = (((unsigned long)code[pc])<<24) + (((unsigned long)code[pc+1])<<16) + (((unsigned long)code[pc+2])<<8) + ((unsigned long)code[pc+3]);
					pc+=4;
					pc+=8*hlp;
				}
				pc--;
				break;
			case 0xAC:	// ireturn
				printf("\t%6i\tireturn\n", (int)pc);
				break;
			case 0xAD:	// lreturn
				printf("\t%6i\tlreturn\n", (int)pc);
				break;
			case 0xAE:	// freturn
				printf("\t%6i\tfreturn\n", (int)pc);
				break;
			case 0xAF:	// dreturn
				printf("\t%6i\tdreturn\n", (int)pc);
				break;
			case 0xB0:	// areturn
				printf("\t%6i\tareturn\n", (int)pc);
				break;
			case 0xB1:	// return
				printf("\t%6i\treturn\n", (int)pc);
				break;
			case 0xB2:	// getstatic
				help = (((unsigned short)code[pc+1])<<8) + ((unsigned short)code[pc+2]);
				printf("\t%6i\tgetstatic %i\n", (int)pc, (int)help);
				pc+=2;
				break;
			case 0xB3:	// putstatic
				help = (((unsigned short)code[pc+1])<<8) + ((unsigned short)code[pc+2]);
				printf("\t%6i\tputstatic %i\n", (int)pc, (int)help);
				pc+=2;
				break;
			case 0xB4:	// getfield
				help = (((unsigned short)code[pc+1])<<8) + ((unsigned short)code[pc+2]);
				printf("\t%6i\tgetfield %i\n", (int)pc, (int)help);
				pc+=2;
				break;
			case 0xB5:	// putfield
				help = (((unsigned short)code[pc+1])<<8) + ((unsigned short)code[pc+2]);
				printf("\t%6i\tputfield %i\n", (int)pc, (int)help);
				pc+=2;
				break;
			case 0xB6:	// invokevirtual
				help = (((unsigned short)code[pc+1])<<8) + ((unsigned short)code[pc+2]);
				printf("\t%6i\tinvokevirtual %i\n", (int)pc, (int)help);
				pc+=2;
				break;
			case 0xB7:	// invokespecial
				help = (((unsigned short)code[pc+1])<<8) + ((unsigned short)code[pc+2]);
				printf("\t%6i\tinvokespecial %i\n", (int)pc, (int)help);
				pc+=2;
				break;
			case 0xB8:	// invokestatic
				help = (((unsigned short)code[pc+1])<<8) + ((unsigned short)code[pc+2]);
				printf("\t%6i\tinvokestatic %i\n", (int)pc, (int)help);
				pc+=2;
				break;
			case 0xB9:	// invokeinterface
				help = (((unsigned short)code[pc+1])<<8) + ((unsigned short)code[pc+2]);
				help2= ((unsigned short)code[pc+3]);
				printf("\t%6i\tinvokeinterface %i, %i\n", (int)pc, (int)help, (int)help2);
				pc+=4;
				break;
			case 0xBB:	// new
				help = (((unsigned short)code[pc+1])<<8) + ((unsigned short)code[pc+2]);
				printf("\t%6i\tnew %i\n", (int)pc, (int)help);
				pc+=2;
				break;
			case 0xBC:	// newarray
				printf("\t%6i\tnewarray %i\n", (int)pc, (int)code[pc+1]);
				pc++;
				break;
			case 0xBD:	// anewarray (index)
				help = (((unsigned short)code[pc+1])<<8) + ((unsigned short)code[pc+2]);
				printf("\t%6i\tanewarray %i\n", (int)pc, (int)help);
				pc+=2;
				break;
			case 0xBE:	// arraylength
				printf("\t%6i\tarraylength\n", (int)pc);
				break;
			case 0xBF:	// athrow
				printf("\t%6i\tathrow\n", (int)pc);
				break;
			case 0xC0:	// checkcast
				help = (((unsigned short)code[pc+1])<<8) + ((unsigned short)code[pc+2]);
				printf("\t%6i\tcheckcast %i\n", (int)pc, (int)help);
				pc+=2;
				break;
			case 0xC1:	// instanceof
				help = (((unsigned short)code[pc+1])<<8) + ((unsigned short)code[pc+2]);
				printf("\t%6i\tinstanceof %i\n", (int)pc, (int)help);
				pc+=2;
				break;
			case 0xC2:	// monitorenter
				printf("\t%6i\tmonitorenter\n", (int)pc);
				break;
			case 0xC3:	// monitorexit
				printf("\t%6i\tmonitorexit\n", (int)pc);
				break;
			case 0xC4:	// wide
				printf("\t%6i\twide ->\n", (int)pc);
				wide=2;
				break;
			case 0xC5:	// multianewarray
				help = (((unsigned short)code[pc+1])<<8) + ((unsigned short)code[pc+2]);
				help2= ((unsigned short)code[pc+3]);
				printf("\t%6i\tmultianewarray %i [%i]\n", (int)pc, (int)help, (int)help2);
				pc+=3;
				break;
			case 0xC6:	// ifnull
				help = (((unsigned short)code[pc+1])<<8) + ((unsigned short)code[pc+2]);
				printf("\t%6i\tifnull %i\n", (int)pc, (int)help);
				pc+=2;
				break;
			case 0xC7:	// ifnonnull
				help = (((unsigned short)code[pc+1])<<8) + ((unsigned short)code[pc+2]);
				printf("\t%6i\tifnonnull %i\n", (int)pc, (int)help);
				pc+=2;
				break;
			case 0xC8:	// goto_w
				printf("\t%6i\tgoto_w ...\n", (int)pc);
				pc+=4;
				break;
			case 0xC9:	// jsr_w
				printf("\t%6i\tjsr_w ...\n", (int)pc);
				pc+=4;
				break;
			case 0xCA:	// breakpoint
				printf("\t%6i\t**BREAKPOINT**\n", (int)pc);
				break;
			case 0xFE:	// impdep1
				printf("\t%6i\t**IMPDEP1**\n", (int)pc);
				break;
			case 0xFF:	// impdep2
				printf("\t%6i\t**IMPDEP2**\n", (int)pc);
				break;
		}
		pc++;
		if(wide)wide--;
	}

	Permit();
}

/*
 * EEEEE X   X  CCCC EEEEE PPPP  TTTTT III  OOO  N   N  SSSS  AAA  TTTTT TTTTT RRRR  III BBBB  U   U TTTTT EEEEE
 * E      X X  C     E     P   P   T    I  O   O NN  N S     A   A   T     T   R   R  I  B   B U   U   T   E
 * EEE     X   C     EEE   PPPP    T    I  O   O N N N  SSS  AAAAA   T     T   RRRR   I  BBBB  U   U   T   EEE
 * E      X X  C     E     P       T    I  O   O N  NN     S A   A   T     T   R   R  I  B   B U   U   T   E
 * EEEEE X   X  CCCC EEEEE P       T   III  OOO  N   N SSSS  A   A   T     T   R   R III BBBB   UUU    T   EEEEE
 */

ExceptionsAttribute::ExceptionsAttribute(JavaStream *streamLoader, ConstPoolItem **iConstPool, unsigned long iLength, Java *iParent) : AttributeHandler(streamLoader, iConstPool, 0L, iParent) {
	unsigned long len = iLength;
	numberOfExceptions = 0;
	exceptionIndexTable = NULL;

	if(len >= 2L) {
		numberOfExceptions = streamLoader->readWord();
		len -= 2L;
	}

	if(len >= (2L * (unsigned long)numberOfExceptions)) {
		exceptionIndexTable = new unsigned short[numberOfExceptions];
		for(int i=0; i<numberOfExceptions; i++) {
			exceptionIndexTable[i] = streamLoader->readWord();
			len -= 2L;
		}
	}

	if(len > 0L) {
		// Remove all other (extra) bytes!
		for(unsigned long i=0L; i<len; i++) streamLoader->readByte();
	}
}

/* Destructor ExceptionsAttribute
 *
 * Remove memory from Exception-Table
 */

ExceptionsAttribute::~ExceptionsAttribute() {
	if(exceptionIndexTable && (numberOfExceptions > 0)) {
		delete[] exceptionIndexTable;
	}
}

/*
 * III N   N N   N EEEEE RRRR   CCCC L      AAA   SSSS  SSSS EEEEE  SSSS  AAA  TTTTT TTTTT RRRR  III BBBB  U   U TTTTT EEEEE
 *  I  NN  N NN  N E     R   R C     L     A   A S     S     E     S     A   A   T     T   R   R  I  B   B U   U   T   E
 *  I  N N N N N N EEE   RRRR  C     L     AAAAA  SSS   SSS  EEE    SSS  AAAAA   T     T   RRRR   I  BBBB  U   U   T   EEE
 *  I  N  NN N  NN E     R   R C     L     A   A     S     S E         S A   A   T     T   R   R  I  B   B U   U   T   E
 * III N   N N   N EEEEE R   R  CCCC LLLLL A   A SSSS  SSSS  EEEEE SSSS  A   A   T     T   R   R III BBBB   UUU    T   EEEEE
 */

/* InnerClassesAttribute
 *
 * This is the Consutructor for this attribute-
 * handler.
 */

InnerClassesAttribute::InnerClassesAttribute(JavaStream *streamLoader, ConstPoolItem **iConstPool, unsigned long iLength, Java *iParent) : AttributeHandler(streamLoader, iConstPool, 0L, iParent) {
	numberOfClasses = 0;
	classes = NULL;

	if(iLength >= 2L) {
		numberOfClasses = streamLoader->readWord();
		iLength -= 2L;
	}

	if(iLength >= (8L * (unsigned long)numberOfClasses)) {
		classes = new struct inner_class_info[numberOfClasses];
		for(int i=0; i<numberOfClasses; i++) {}
	}
}

/* Destructor InnerClassesAttribute
 *
 * Remove the memory requested by the "classes"
 */

InnerClassesAttribute::~InnerClassesAttribute() {
	if(classes && (numberOfClasses > 0)) {
		delete[] classes;
	}
}

/*
 *  SSSS Y   Y N   N TTTTT H   H EEEEE TTTTT III  CCCC  AAA  TTTTT TTTTT RRRR  III BBBB  U   U TTTTT EEEEE
 * S     Y   Y NN  N   T   H   H E       T    I  C     A   A   T     T   R   R  I  B   B U   U   T   E
 *  SSS   YYY  N N N   T   HHHHH EEE     T    I  C     AAAAA   T     T   RRRR   I  BBBB  U   U   T   EEE
 *     S   Y   N  NN   T   H   H E       T    I  C     A   A   T     T   R   R  I  B   B U   U   T   E
 * SSSS    Y   N   N   T   H   H EEEEE   T   III  CCCC A   A   T     T   R   R III BBBB   UUU    T   EEEEE
 */

SyntheticAttribute::SyntheticAttribute(JavaStream *streamLoader, ConstPoolItem **iConstPool, unsigned long iLength, Java *iParent) : AttributeHandler(streamLoader, iConstPool, 0L, iParent) {
	if(iLength) {
		for(unsigned long i=0; i<iLength; i++) streamLoader->readByte();
	}
}

SyntheticAttribute::~SyntheticAttribute() {
	// Do Nothing!
}

/*
 *  SSSS  OOO  U   U RRRR   CCCC EEEEE FFFFF III L     EEEEE  AAA  TTTTT TTTTT RRRR  III BBBB  U   U TTTTT EEEEE
 * S     O   O U   U R   R C     E     F      I  L     E     A   A   T     T   R   R  I  B   B U   U   T   E
 *  SSS  O   O U   U RRRR  C     EEE   FFF    I  L     EEE   AAAAA   T     T   RRRR   I  BBBB  U   U   T   EEE
 *     S O   O U   U R   R C     E     F      I  L     E     A   A   T     T   R   R  I  B   B U   U   T   E
 * SSSS   OOO   UUU  R   R  CCCC EEEEE F     III LLLLL EEEEE A   A   T     T   R   R III BBBB   UUU    T   EEEEE
 */

SourceFileAttribute::SourceFileAttribute(JavaStream *streamLoader, ConstPoolItem **iConstPool, unsigned long iLength, Java *iParent) : AttributeHandler(streamLoader, iConstPool, 0L, iParent) {
	sourceFileIndex = 0;

	if(iLength >= 2L) {
		sourceFileIndex = streamLoader->readWord();
		iLength -= 2L;
	}

	if(iLength >= 0L) {
		for(unsigned long i=0; i<iLength; i++) streamLoader->readByte();
	}
}

SourceFileAttribute::~SourceFileAttribute() {
	// Do nothing!!
}

/*
 * L     III N   N EEEEE N   N U   U M   M BBBB  EEEEE RRRR  TTTTT  AAA  BBBB  L     EEEEE  AAA  TTTTT TTTTT RRRR  III BBBB  U   U TTTTT EEEEE
 * L      I  NN  N E     NN  N U   U MM MM B   B E     R   R   T   A   A B   B L     E     A   A   T     T   R   R  I  B   B U   U   T   E
 * L      I  N N N EEE   N N N U   U M M M BBBB  EEE   RRRR    T   AAAAA BBBB  L     EEE   AAAAA   T     T   RRRR   I  BBBB  U   U   T   EEE
 * L      I  N  NN E     N  NN U   U M   M B   B E     R   R   T   A   A B   B L     E     A   A   T     T   R   R  I  B   B U   U   T   E
 * LLLLL III N   N EEEEE N   N  UUU  M   M BBBB  EEEEE R   R   T   A   A BBBB  LLLLL EEEEE A   A   T     T   R   R III BBBB   UUU    T   EEEEE
 */

LineNumberTableAttribute::LineNumberTableAttribute(JavaStream *streamLoader, ConstPoolItem **iConstPool, unsigned long iLength, Java *iParent) : AttributeHandler(streamLoader, iConstPool, 0L, iParent) {
	lineNumberTableLength	= 0;
	lineNumberTable			= NULL;

	if(iLength >= 2L) {
		lineNumberTableLength = streamLoader->readWord();
		iLength -= 2L;
	}
	if(iLength >= (4L * (unsigned long)lineNumberTableLength)) {
		lineNumberTable = new line_number_info[lineNumberTableLength];
		for(int i=0; i<lineNumberTableLength; i++) {
			lineNumberTable[i].startPC		= streamLoader->readWord();
			lineNumberTable[i].lineNumber	= streamLoader->readWord();
			iLength -= 4L;
		}
	}

	if(iLength > 0L) {
		for(unsigned long count=0; count<iLength; count++) streamLoader->readByte();
	}
}

LineNumberTableAttribute::~LineNumberTableAttribute() {
	if(lineNumberTable && (lineNumberTableLength > 0)) {
		delete[] lineNumberTable;
	}
}

/*
 * L      OOO   CCCC  AAA  L     V   V  AAA  RRRR  III  AAA  BBBB  L     EEEEE TTTTT  AAA  BBBB  L     EEEEE  AAA  TTTTT TTTTT RRRR  III BBBB  U   U TTTTT EEEEE
 * L     O   O C     A   A L     V   V A   A R   R  I  A   A B   B L     E       T   A   A B   B L     E     A   A   T     T   R   R  I  B   B U   U   T   E
 * L     O   O C     AAAAA L     V   V AAAAA RRRR   I  AAAAA BBBB  L     EEE     T   AAAAA BBBB  L     EEE   AAAAA   T     T   RRRR   I  BBBB  U   U   T   EEE
 * L     O   O C     A   A L      V V  A   A R   R  I  A   A B   B L     E       T   A   A B   B L     E     A   A   T     T   R   R  I  B   B U   U   T   E
 * LLLLL  OOO   CCCC A   A LLLLL   V   A   A R   R III A   A BBBB  LLLLL EEEEE   T   A   A BBBB  LLLLL EEEEE A   A   T     T   R   R III BBBB   UUU    T   EEEEE
 */

LocalVariableTableAttribute::LocalVariableTableAttribute(JavaStream *streamLoader, ConstPoolItem **iConstPool, unsigned long iLength, Java *iParent) : AttributeHandler(streamLoader, constPool, 0L, iParent) {
	localVariableTableLength	= 0;
	localVariableTable			= NULL;

	if(iLength >= 2L) {
		localVariableTableLength = streamLoader->readWord();
		iLength -= 2L;
	}

	if(iLength >= (10L * (unsigned long)localVariableTableLength)) {
		localVariableTable = new local_variable_info[localVariableTableLength];

		for(int i=0; i<localVariableTableLength; i++) {
			localVariableTable[i].startPC				= streamLoader->readWord();
			localVariableTable[i].length				= streamLoader->readWord();
			localVariableTable[i].nameIndex			= streamLoader->readWord();
			localVariableTable[i].descriptorIndex	= streamLoader->readWord();
			localVariableTable[i].index				= streamLoader->readWord();
			iLength -= 10L;
		}
	}

	if(iLength > 0L) {
		for(unsigned long count=0; count<iLength; count++) streamLoader->readByte();
	}
}

LocalVariableTableAttribute::~LocalVariableTableAttribute() {
	if(localVariableTable && (localVariableTableLength > 0)) {
		delete[] localVariableTable;
	}
}

/*
 * DDDD  EEEEE PPPP  RRRR  EEEEE  CCCC  AAA  TTTTT EEEEE DDDD   AAA  TTTTT TTTTT RRRR  III BBBB  U   U TTTTT EEEEE
 * D   D E     P   P R   R E     C     A   A   T   E     D   D A   A   T     T   R   R  I  B   B U   U   T   E
 * D   D EEE   PPPP  RRRR  EEE   C     AAAAA   T   EEE   D   D AAAAA   T     T   RRRR   I  BBBB  U   U   T   EEE
 * D   D E     P     R   R E     C     A   A   T   E     D   D A   A   T     T   R   R  I  B   B U   U   T   E
 * DDDD  EEEEE P     R   R EEEEE  CCCC A   A   T   EEEEE DDDD  A   A   T     T   R   R III BBBB   UUU    T   EEEEE
 */

DeprecatedAttribute::DeprecatedAttribute(JavaStream *streamLoader, ConstPoolItem **iConstPool, unsigned long iLength, Java *iParent) : SyntheticAttribute(streamLoader, iConstPool, iLength, iParent) {
	// Do Nothing!!!
}

DeprecatedAttribute::~DeprecatedAttribute() {
	// Do Nothing !!!
}

/*
 *  AAA  TTTTT TTTTT RRRR  III BBBB  U   U TTTTT EEEEE III N   N FFFFF  OOO
 * A   A   T     T   R   R  I  B   B U   U   T   E      I  NN  N F     O   O
 * AAAAA   T     T   RRRR   I  BBBB  U   U   T   EEE    I  N N N FFF   O   O
 * A   A   T     T   R   R  I  B   B U   U   T   E      I  N  NN F     O   O
 * A   A   T     T   R   R III BBBB   UUU    T   EEEEE III N   N F      OOO
 */

AttributeInfo::AttributeInfo(JavaStream *streamLoader, ConstPoolItem **iConstPool, Java *iParent) {
	constPool = iConstPool;
	parent    = iParent;
	attributeNameIndex	= streamLoader->readWord();
	attributeLength		= streamLoader->readLong();
	char *help = "";
	if(constPool[attributeNameIndex]->isUtf8()) {
		help = constPool[attributeNameIndex]->getCString();
	}

	if(!strcmp(help, "ConstantValue")) {
		handler = new ConstantValueAttribute(streamLoader, constPool, attributeLength, iParent);
		type = JAVA_ATTR_CONSTANTVALUE;
	}
	else if(!strcmp(help, "Code")) {
#ifdef USE_JIT
		handler = new JIT(streamLoader, constPool, attributeLength, iParent);
#else
		handler = new CodeAttribute(streamLoader, constPool, attributeLength, iParent);
#endif
		type = JAVA_ATTR_CODE;
	}
	else if(!strcmp(help, "Exceptions")) {
		handler = new ExceptionsAttribute(streamLoader, constPool, attributeLength, iParent);
		type = JAVA_ATTR_EXCEPTIONS;
	}
	else if(!strcmp(help, "InnerClasses")) {
		handler = new InnerClassesAttribute(streamLoader, constPool, attributeLength, iParent);
		type = JAVA_ATTR_INNERCLASSES;
	}
	else if(!strcmp(help, "Synthetic")) {
		handler = new SyntheticAttribute(streamLoader, constPool, attributeLength, iParent);
		type = JAVA_ATTR_SYNTHETIC;
	}
	else if(!strcmp(help, "SourceFile")) {
		handler = new SourceFileAttribute(streamLoader, constPool, attributeLength, iParent);
		type = JAVA_ATTR_SOURCEFILE;
	}
	else if(!strcmp(help, "LineNumberTable")) {
		handler = new LineNumberTableAttribute(streamLoader, constPool, attributeLength, iParent);
		type = JAVA_ATTR_LINENUMBERTABLE;
	}
	else if(!strcmp(help, "LocalVariableTable")) {
		handler = new LocalVariableTableAttribute(streamLoader, constPool, attributeLength, iParent);
		type = JAVA_ATTR_LOCALVARIABLETABLE;
	}
	else if(!strcmp(help, "Deprecated")) {
		handler = new DeprecatedAttribute(streamLoader, constPool, attributeLength, iParent);
		type = JAVA_ATTR_DEPRECATED;
	}
	else {
		handler = new AttributeHandler(streamLoader, constPool, attributeLength, iParent);
		type = JAVA_ATTR_UNDEFINED;
	}
}

/* Destructor AttributeInfo
 *
 * Remove the dynamic handler
 */

AttributeInfo::~AttributeInfo() {
	delete handler;
}

/* isConstantValue
 *
 * returns 1, if the Attribute is a "ConstantValue"
 */

int AttributeInfo::isConstantValue() {
	if(type == JAVA_ATTR_CONSTANTVALUE) return 1;
	return 0;
}

/* isCode
 *
 * returns 1, if the Attribute is a "Code"
 */

int AttributeInfo::isCode() {
	if(type == JAVA_ATTR_CODE) return 1;
	return 0;
}

/* isExceptions
 *
 * returns 1, if the Attribute is a "Exceptions"
 */

int AttributeInfo::isExceptions() {
	if(type == JAVA_ATTR_EXCEPTIONS) return 1;
	return 0;
}

/* isInnerClasses
 *
 * returns 1, if the Attribute is "InnerClasses"
 */

int AttributeInfo::isInnerClasses() {
	if(type == JAVA_ATTR_INNERCLASSES) return 1;
	return 0;
}

/* isSynthetic
 *
 * returns 1, if the Attribute is "Synthetic"
 */

int AttributeInfo::isSynthetic() {
	if(type == JAVA_ATTR_SYNTHETIC) return 1;
	return 0;
}

/* isSourceFile
 *
 * returns 1, if the Attribute is "SourceFile"
 */

int AttributeInfo::isSourceFile() {
	if(type == JAVA_ATTR_SOURCEFILE) return 1;
	return 0;
}

/* isLineNumberTable
 *
 * returns 1, if the Attribute is "LineNumberTable"
 */

int AttributeInfo::isLineNumberTable() {
	if(type == JAVA_ATTR_LINENUMBERTABLE) return 1;
	return 0;
}

/* isLocalVariableTable
 *
 * returns 1, if the Attribute is "LocalVariableTable"
 */

int AttributeInfo::isLocalVariableTable() {
	if(type == JAVA_ATTR_LOCALVARIABLETABLE) return 1;
	return 0;
}

/* isDeprecated
 *
 * returns 1, if the Attribute is "Deprecated"
 */

int AttributeInfo::isDeprecated() {
	if(type == JAVA_ATTR_DEPRECATED) return 1;
	return 0;
}

/* getType
 *
 * returns the Type of the Attribute. See the
 * JAVA_ATTR_xxx - defines
 */

int AttributeInfo::getType() {
	return type;
}

/* getLength
 *
 * returns the length of the Attribute (total
 * including the attribute-handler and any
 * sub-attributes therein)
 */

unsigned long AttributeInfo::getLength() {
	return attributeLength;
}

/* getAttribute
 *
 * returns the Attribute Handler
 */

AttributeHandler *AttributeInfo::getAttribute() {
	return handler;
}

/* getCodeAttribute
 *
 * if Attribute is of type "Code", this method
 * returns the Code-Attribute-Handler
 */

CodeAttribute *AttributeInfo::getCodeAttribute() {
	if(isCode()) return (CodeAttribute *)handler;
	return NULL;
}

/* getConstantValueAttribute
 *
 * if Attribute is of type "ConstantValue", this
 * method returns the Constant-Value-Attribute-
 * Handler
 */

ConstantValueAttribute *AttributeInfo::getConstantValueAttribute() {
	if(isConstantValue()) return (ConstantValueAttribute *)handler;
	return NULL;
}

/*
 * FFFFF III EEEEE L     DDDD  III N   N FFFFF  OOO
 * F      I  E     L     D   D  I  NN  N F     O   O
 * FFF    I  EEE   L     D   D  I  N N N FFF   O   O
 * F      I  E     L     D   D  I  N  NN F     O   O
 * F     III EEEEE LLLLL DDDD  III N   N F      OOO
 */

/* FieldInfo
 *
 * This is the constructor and reads all the field
 * data from the stream
 */

FieldInfo::FieldInfo(JavaStream *streamLoader, ConstPoolItem **iConstPool, Java *iParent) {
	constPool = iConstPool;
	parent    = iParent;
	accessFlags			= streamLoader->readWord();
	nameIndex			= streamLoader->readWord();
	descriptorIndex	= streamLoader->readWord();
	attributesCount	= streamLoader->readWord();
	attributes = new AttributeInfo *[attributesCount];

	for(int i=0; i<attributesCount; i++) {
		attributes[i] = new AttributeInfo(streamLoader, constPool, parent);
	}
}

/* Destructor FieldInfo
 *
 * Remove memory occupied by Attributes!
 */

FieldInfo::~FieldInfo() {
	if(attributesCount && attributes) {
		for(int i=0; i<attributesCount; i++)
			delete attributes[i];

		delete[] attributes;
	}
}

/* isPublic
 *
 * returns 1, if this field is flagged "public"
 */

int FieldInfo::isPublic() {
	if(accessFlags & JAVA_FLAG_PUBLIC) return 1;
	return 0;
}

/* isPrivate
 *
 * returns 1, if this field is flagged "private"
 */

int FieldInfo::isPrivate() {
	if(accessFlags & JAVA_FLAG_PRIVATE) return 1;
	return 0;
}

/* isProtected
 *
 * returns 1, if this field is flagged "protected"
 */

int FieldInfo::isProtected() {
	if(accessFlags & JAVA_FLAG_PROTECTED) return 1;
	return 0;
}

/* isStatic
 *
 * returns 1, if this field is flagged "static"
 */

int FieldInfo::isStatic() {
	if(accessFlags & JAVA_FLAG_STATIC) return 1;
	return 0;
}

/* isFinal
 *
 * returns 1, if this field is flagged "final"
 */

int FieldInfo::isFinal() {
	if(accessFlags & JAVA_FLAG_FINAL) return 1;
	return 0;
}

/* isVolatile
 *
 * returns 1, if this field is flagged "volatile"
 */

int FieldInfo::isVolatile() {
	if(accessFlags & JAVA_FLAG_VOLATILE) return 1;
	return 0;
}

/* isTransient
 *
 * returns 1, if this field is flaggd "transient"
 */

int FieldInfo::isTransient() {
	if(accessFlags & JAVA_FLAG_TRANSIENT) return 1;
	return 0;
}

/* registerName
 *
 * loads the specifierID from the FieldSpecifier-Table
 */

void FieldInfo::registerName() {
	char *name = constPool[nameIndex]->getCString();
	specifierID = -1;
	if(name) specifierID = globalFieldSpecStack->addSpecifier(name);
}

/* getName
 *
 * returns the name of the field
 */

char *FieldInfo::getName() {
	if(constPool[nameIndex]->isUtf8())
		return constPool[nameIndex]->getCString();
	return NULL;
}

/* getDescriptor
 *
 * returns the field-descriptor
 */

char *FieldInfo::getDescriptor() {
	if(constPool[descriptorIndex]->isUtf8())
		return constPool[descriptorIndex]->getCString();
	return NULL;
}

/* getNameIndex
 *
 * returns the index into the Constant Pool for
 * the Field-Name
 */

unsigned short FieldInfo::getNameIndex() {
	return nameIndex;
}

/* getDescriptorIndex
 *
 * returns the index into the Constant Pool for
 * the Field-Descriptor
 */

unsigned short FieldInfo::getDescriptorIndex() {
	return descriptorIndex;
}

/* addObjectField
 *
 * adds a field to an object and initializes it
 */

void FieldInfo::addObjectField(ObjectInfo *objInstance) {
	objInstance->addField(getName(), getDescriptor());
}

/*
 * M   M EEEEE TTTTT H   H  OOO  DDDD  III N   N FFFFF  OOO
 * MM MM E       T   H   H O   O D   D  I  NN  N F     O   O
 * M M M EEE     T   HHHHH O   O D   D  I  N N N FFF   O   O
 * M   M E       T   H   H O   O D   D  I  N  NN F     O   O
 * M   M EEEEE   T   H   H  OOO  DDDD  III N   N F      OOO
 */

/* MethodInfo
 *
 * Create a new Method Object and populate from
 * Stream
 */

MethodInfo::MethodInfo(JavaStream *streamLoader, ConstPoolItem **iConstPool, Java *iParent) : FieldInfo(streamLoader, iConstPool, iParent) {
	// Basically do nothing !!!
}

/* Destructor MethodInfo
 *
 * Release any requested Memory
 */

MethodInfo::~MethodInfo() {
	// Don't do nothing (yet) !!!
}

/* isSynchronized
 *
 * returns 1, if the Method is flagged "synchronized"
 */

int MethodInfo::isSynchronized() {
	if(accessFlags & JAVA_FLAG_SYNCHRONIZED) return 1;
	return 0;
}

/* isNative
 *
 * returns 1, if the Method is flagged "native"
 */

int MethodInfo::isNative() {
	if(accessFlags & JAVA_FLAG_NATIVE) return 1;
	return 0;
}

/* isAbstract
 *
 * returns 1, if the Method is flagged "abstract"
 */

int MethodInfo::isAbstract() {
	if(accessFlags & JAVA_FLAG_NATIVE) return 1;
	return 0;
}

/* isStrict
 *
 * returns 1, if the Method is flagged "strict"
 */

int MethodInfo::isStrict() {
	if(accessFlags & JAVA_FLAG_STRICT) return 1;
	return 0;
}

/* registerName
 *
 * registers the descriptor with the descriptor-table
 * and saves the registering-id
 */

void MethodInfo::registerName() {
	char *name = constPool[nameIndex]->getCString();
	char *desc = constPool[descriptorIndex]->getCString();

	specifierID = -1;

	char *help = new char[strlen(name) + strlen(desc) + 1];
	if(help) {
		strcpy(help, name);
		strcat(help, desc);
		specifierID = globalMethodSpecStack->addSpecifier(help);
		delete[] help;
	}
}

/* getCode
 *
 * returns the Attribute that contains the Code!
 */

CodeAttribute *MethodInfo::getCode() {
	for(int i=0; i<attributesCount; i++) {
		if(attributes[i]->isCode())
			return attributes[i]->getCodeAttribute();
	}
	return NULL;
}

/* runMethod
 *
 * runs the Method (should be non-native :-)
 */

unsigned long MethodInfo::runMethod(Frame *callerFrame) {
	if(isNative()) {
		D( kprintf("MethodInfo::runMethod -> NATIVE METHOD CALLED !!!\n") );
		if(!globalClassStack->hasClass("java/lang/IllegalAccessException"))
			globalClassStack->loadClass("java/lang/IllegalAccessException");
		Java *exc = globalClassStack->getClass("java/lang/IllegalAccessException");
		if(exc) {
			unsigned long exception = exc->instantiate();
			callerFrame->push(exception);
			exc->runMethod("<init>()V", callerFrame);
		}
	}
	else {
		CodeAttribute *myCode = getCode();
		unsigned long threadHash = 0L;
		if(callerFrame) threadHash = callerFrame->getThreadHash();

		if(myCode) {
			Frame *methodFrame = globalFrameStack->getNewFrame(myCode->getMaxLocals()+100, myCode->getMaxStack()+100, callerFrame, threadHash);
			int i;

			// Copy parameters from callerFrame to methodFrame:
			int paramCount = 0;
			char *descriptor = getDescriptor();

			if(!isStatic()) paramCount++;

			while(*descriptor) {
				switch(*descriptor) {
					case 'B':	// BYTE
					case 'C':	// CHAR
					case 'F':	// FLOAT
					case 'I':	// INT
					case 'S':	// SHORT
					case 'Z':	// BOOLEAN
						paramCount++;
						descriptor++;
						break;

					case 'D':	// DOUBLE
					case 'J':	// LONG
						paramCount +=2;
						descriptor++;
						break;

					case 'L':	// CLASS REFERENCE
						paramCount++;
						while(*descriptor && (*descriptor != ';')) descriptor++;
						if(*descriptor == ';') descriptor++;
						break;

					case '[':	// ARRAY
						paramCount++;
						while(*descriptor == '[') descriptor++;
						switch(*descriptor) {
							case 'B':
							case 'C':
							case 'D':
							case 'F':
							case 'I':
							case 'J':
							case 'S':
							case 'Z':
								descriptor++;
								break;

							case 'L':
								while(*descriptor && (*descriptor != ';')) descriptor++;
								if(*descriptor == ';') descriptor++;
						}
						break;

					case ')':	// End
						while(*descriptor) descriptor++;
						break;

					default:
						descriptor++;
						break;
				}
			}

			for(i=paramCount-1; i>=0; i--) {
				methodFrame->set(i, callerFrame->pop());
			}

			return myCode->run(methodFrame);
			globalFrameStack->removeFrame(methodFrame);
		}
	}
	return 0xFF000000;
}