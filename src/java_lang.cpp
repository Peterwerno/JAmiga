/*
 * java_lang.cpp
 *
 * This implements the native methods of the
 * Java-Package java.lang.*
 * Some of the more frequently used classes will
 * actually be COMPLETELY natively coded **
 *
 * Author: Peter Werno
 * Version: 1.0
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

#include <clib/exec_protos.h>
#include <clib/alib_protos.h>
#include <clib/dos_protos.h>
#include <dos/dostags.h>

#include "java_lang.h"
#include "java_util.h"
#include "JavaStream.h"
#include "monitor.h"

/*
 * JJJJJ  AAA  V   V  AAA      L      AAA  N   N  GGGG     L      OOO   AAA  DDDD  EEEEE RRRR
 *     J A   A V   V A   A     L     A   A NN  N G         L     O   O A   A D   D E     R   R
 *     J AAAAA V   V AAAAA     L     AAAAA N N N G  GG     L     O   O AAAAA D   D EEE   RRRR
 * J   J A   A  V V  A   A     L     A   A N  NN G   G     L     O   O A   A D   D E     R   R
 *  JJJ  A   A   V   A   A ___ LLLLL A   A N   N  GGGG ___ LLLLL  OOO  A   A DDDD  EEEEE R   R
 */
//<
/* Constructor for the Loader for java.lang - package
 */

JavaLangLoader::JavaLangLoader() {
	// Still don't do nothing!
}

/* Destructor
 */

JavaLangLoader::~JavaLangLoader() {
	// Also don't do nothing here !
}

/* handleClass
 *
 * checks which classes are handled by this
 * package-loader and returns 1 or 0
 */

int JavaLangLoader::handleClass(char *className) {
#ifdef JDEBUG
	if(debug) {
		Forbid();
		printf("Requesting class: %s\n", className);
		Permit();
	}
#endif
	if(!strcmp(className, "java/lang/Object")) return 1;
	if(!strcmp(className, "java/lang/String")) return 1;
	if(!strcmp(className, "java/lang/Class")) return 1;
	if(!strcmp(className, "java/lang/ClassLoader")) return 1;
	if(!strcmp(className, "java/lang/Compiler")) return 1;
	if(!strcmp(className, "java/lang/Math")) return 1;
	if(!strcmp(className, "java/lang/SecurityManager")) return 1;
	if(!strcmp(className, "java/lang/StrictMath")) return 1;
	if(!strcmp(className, "java/lang/StringBuffer")) return 1;
	if(!strcmp(className, "java/lang/Throwable")) return 1;
	if(!strcmp(className, "java/lang/Thread")) return 1;
	if(!strcmp(className, "java/lang/ThreadMain")) return 1;
	if(!strcmp(className, "java/lang/System")) return 1;
	if(!strcmp(className, "java/lang/JSystem_PrintStream")) return 1;
	if(!strcmp(className, "java/lang/JSystem_InputStream")) return 1;
	if(!strcmp(className, "java/lang/reflect/Array")) return 1;

	if(!strcmp(className, "java/lang/Boolean")) return 1;
	if(!strcmp(className, "java/lang/Byte")) return 1;
	if(!strcmp(className, "java/lang/Character")) return 1;
	if(!strcmp(className, "java/lang/Double")) return 1;
	if(!strcmp(className, "java/lang/Float")) return 1;
	if(!strcmp(className, "java/lang/Integer")) return 1;
	if(!strcmp(className, "java/lang/Long")) return 1;
	if(!strcmp(className, "java/lang/Short")) return 1;
	if(!strcmp(className, "java/lang/Void")) return 1;
	return PackageLoader::handleClass(className);
}

/* loadClass
 *
 * loads a given class from the package. Attention!
 * The handleClass - method should be called
 * FIRST, to see if a given class is handled by
 * this package-loader!
 */

Java *JavaLangLoader::loadClass(char *className) {
	if(!strcmp(className, "java/lang/Object")) return new JObject();
	if(!strcmp(className, "java/lang/String")) return new JString();
	if(!strcmp(className, "java/lang/Class")) return new JClass();
	if(!strcmp(className, "java/lang/ClassLoader")) return new JClassLoader();
	if(!strcmp(className, "java/lang/Compiler")) return new JCompiler();
	if(!strcmp(className, "java/lang/Math")) return new JMath();
	if(!strcmp(className, "java/lang/SecurityManager")) return new JSecurityManager();
	if(!strcmp(className, "java/lang/StrictMath")) return new JStrictMath();
	if(!strcmp(className, "java/lang/StringBuffer")) return new JStringBuffer();
	if(!strcmp(className, "java/lang/Throwable")) return new JThrowable();
	if(!strcmp(className, "java/lang/Thread")) return new JThread();
	if(!strcmp(className, "java/lang/ThreadMain")) return new JThreadMain();
	if(!strcmp(className, "java/lang/System")) return new JSystem();
	if(!strcmp(className, "java/lang/JSystem_PrintStream")) return new JSystem_PrintStream();
	if(!strcmp(className, "java/lang/JSystem_InputStream")) return new JSystem_InputStream();
	if(!strcmp(className, "java/lang/reflect/Array")) return new JArray();

	if(!strcmp(className, "java/lang/Boolean")) return new JBoolean();
	if(!strcmp(className, "java/lang/Byte")) return new JByte();
	if(!strcmp(className, "java/lang/Character")) return new JCharacter();
	if(!strcmp(className, "java/lang/Double")) return new JDouble();
	if(!strcmp(className, "java/lang/Float")) return new JFloat();
	if(!strcmp(className, "java/lang/Integer")) return new JInteger();
	if(!strcmp(className, "java/lang/Long")) return new JLong();
	if(!strcmp(className, "java/lang/Short")) return new JShort();
	if(!strcmp(className, "java/lang/Void")) return new JVoid();
	return NULL;
}
//>
/*
 * JJJJJ  OOO  BBBB  JJJJJ EEEEE  CCCC TTTTT
 *     J O   O B   B     J E     C       T
 *     J O   O BBBB      J EEE   C       T
 * J   J O   O B   B J   J E     C       T
 *  JJJ   OOO  BBBB   JJJ  EEEEE  CCCC   T
 */
//<
/* JObject
 *
 * Implementation of the most generic Class
 * java.lang.Object
 */

JObject::JObject() : Java() {
	JavaStream *myStream = new JavaFileStream("java/lang/Object.class");
	load(myStream);
	delete myStream;
}

/* Destructor
 *
 * Do nothing :-)
 */

JObject::~JObject() {
	// Hmmmm...
}

/* runMethod
 *
 * Find native implementations of certain methods
 */

unsigned long JObject::runMethod(char *methodName, Frame *callerFrame) {
	if(!(status & JAVA_STATUS_INITIALIZED)) initialize();
#ifdef JDEBUG
	if(debug) {
		Forbid();
		printf("Running JObject::%s\n", methodName);
		Permit();
	}
#endif
	if(!strcmp(methodName, "<clinit>()V")) return j_clinit(callerFrame);
	if(!strcmp(methodName, "<init>()V")) return j_init(callerFrame);
	if(!strcmp(methodName, "clone()V")) return j_clone(callerFrame);
	if(!strcmp(methodName, "equals(Ljava/lang/Object;)J")) return j_equalsL(callerFrame);
	if(!strcmp(methodName, "finalize()V")) return j_finalize(callerFrame);
	if(!strcmp(methodName, "getClass()Ljava/lang/Class;")) return j_getClass(callerFrame);
	if(!strcmp(methodName, "hashCode()I")) return j_hashCode(callerFrame);
	if(!strcmp(methodName, "notify()V")) return j_notify(callerFrame);
	if(!strcmp(methodName, "notifyAll()V")) return j_notifyAll(callerFrame);
	if(!strcmp(methodName, "toString()Ljava/lang/String;")) return j_toString(callerFrame);
	if(!strcmp(methodName, "wait(J)V")) return j_waitJ(callerFrame);
	if(!strcmp(methodName, "wait(JI)V")) return j_waitJI(callerFrame);
	return Java::runMethod(methodName, callerFrame);
}

/* j_clinit
 *
 * the Class-Initializer has been made native to
 * fully support everything in the VM!
 */

unsigned long JObject::j_clinit(Frame *callerFrame) {
	return 0L;
}

/* j_init
 *
 * The sole Object-Constructor. Does NOTHING !!
 */

unsigned long JObject::j_init(Frame *callerFrame) {
	unsigned long me = callerFrame->pop();
	return 0L;
}

/* j_clone
 *
 * Stays "unimplemented" for the object class.
 * Code should actually never really get here
 * (I think)
 */

unsigned long JObject::j_clone(Frame *callerFrame) {
	unsigned long me = callerFrame->pop();
	callerFrame->push(0xFF000000L); // Push NULL

	return 0L;
}

/* j_equalsL
 *
 * Returns "true", if me = other, or "false"
 * if not
 * This does a plain comparison if both
 * references are equal, it does not compare
 * any object-variabes!!
 */

unsigned long JObject::j_equalsL(Frame *callerFrame) {
	unsigned long other= callerFrame->pop();
	unsigned long me = callerFrame->pop();

	if(me == other)
		callerFrame->push(1L);
	else
		callerFrame->push(0L);

	return 0L;
}

/* j_finalize
 *
 * This is empty, only needed to be overwritten!
 */

unsigned long JObject::j_finalize(Frame *callerFrame) {
	callerFrame->pop();
	return 0L;
}

/* j_getClass
 *
 * Returns an Object-Reference to a Class-
 * Object that represents the Class!
 */

unsigned long JObject::j_getClass(Frame *callerFrame) {
	unsigned long me = callerFrame->pop();

	ObjectInfo *objInf = globalObjectStack->getObjectInfo(me);
	if(objInf) {
		Java * objCl = objInf->getClassHandler();
		if(objCl) {
			callerFrame->push(objCl->getClassObject());
		}
		else {
			return newException("java/lang/VirtualMachineError", callerFrame);
		}
	}
	else {
		return newException("java/lang/NullPointerException", callerFrame);
	}

	return 0L;
}

/* j_hashCode
 *
 * This method does NOTHING. it will return
 * the parameter that it received unchanged!
 * This is necessary, because Java makes a
 * difference between INTs and HASHes...
 */

unsigned long JObject::j_hashCode(Frame *callerFrame) {
	return 0L;
}

/* j_notify
 *
 * This is necessary for all the threading and
 * monitoring ... COME BACK !!!!
 */

unsigned long JObject::j_notify(Frame *callerFrame) {
	unsigned long me = callerFrame->pop();
	return 0L;
}

/* j_notifyAll
 *
 * Same as for j_notify
 */

unsigned long JObject::j_notifyAll(Frame *callerFrame) {
	unsigned long me = callerFrame->pop();
	return 0L;
}

/* j_toString
 *
 * returns the Class's NAME as a String (or so)
 */

unsigned long JObject::j_toString(Frame *callerFrame) {
	unsigned long me = callerFrame->pop();

	ObjectInfo *objInf = globalObjectStack->getObjectInfo(me);
	if(objInf) {
		Java *objCl = objInf->getClassHandler();
		if(objCl) {
			unsigned char *clName = (unsigned char *)objCl->getClassName();
			unsigned char *clHashName = new unsigned char[strlen((char *)clName)+20];
			Forbid();
			sprintf((char *)clHashName, "%s@%6x", (char *)clName, (int)(me & 0x00FFFFFFL));
			Permit();
			for(int i=strlen((char *)clHashName)-6; i<strlen((char *)clHashName); i++) {
				if(clHashName[i] == ' ') clHashName[i] = '0';
			}
			JString *strClass = (JString *)globalClassStack->getClass("java/lang/String");
			unsigned long retVal = strClass->instantiate();
			strClass->initStringFromCString(retVal, (char *)clHashName);
			callerFrame->push(retVal);
			delete[] clHashName;
		}
		else {
			return newException("java/lang/VirtualMachineError", callerFrame);
		}
	}
	else {
		return newException("java/lang/NullPointerException", callerFrame);
	}

	return 0L;
}

/* j_wait
 *
 * Causes current thread to wait until another
 * Thread invokes notify or notifyAll...
 * COME BACK !!!!
 */

unsigned long JObject::j_wait(Frame *callerFrame) {
	unsigned long me = callerFrame->pop();

	return 0L;
}

/* j_waitJ
 *
 * like j_wait but with a timeout-parameter
 */

unsigned long JObject::j_waitJ(Frame *callerFrame) {
	unsigned long timeoutLo = callerFrame->pop();
	unsigned long timeoutHi = callerFrame->pop();
	unsigned long me = callerFrame->pop();

	return 0L;
}

/* j_waitJI
 *
 * like j_waitJ but with a "nanos" Parameter
 * (Whatever that means)
 */

unsigned long JObject::j_waitJI(Frame *callerFrame) {
	unsigned long nanos = callerFrame->pop();
	unsigned long timeoutLo = callerFrame->pop();
	unsigned long timeoutHi = callerFrame->pop();
	unsigned long me = callerFrame->pop();

	return 0L;
}
//>
/*
 * JJJJJ  SSSS TTTTT RRRR  III N   N  GGGG
 *     J S       T   R   R  I  NN  N G
 *     J  SSS    T   RRRR   I  N N N G GGG
 * J   J     S   T   R   R  I  N  NN G   G
 *  JJJ  SSSS    T   R   R III N   N  GGGG
 */
//<
JString::JString() : Java() {
	JavaStream *myStream = new JavaFileStream("java/lang/String.class");
	load(myStream);
	delete myStream;
}

JString::~JString() {
	// Hmmmm...
}

unsigned long JString::runMethod(char *methodName, Frame *callerFrame) {
	if(!(status & JAVA_STATUS_INITIALIZED)) initialize();
#ifdef JDEBUG
	if(debug) {
		Forbid();
		printf("Running JString::%s\n", methodName);
		Permit();
	}
#endif
	if(!strcmp(methodName, "<clinit>()V")) return j_clinit(callerFrame);
	if(!strcmp(methodName, "<init>()V")) return j_init(callerFrame);
	if(!strcmp(methodName, "<init>([B)V")) return j_initAB(callerFrame);
	if(!strcmp(methodName, "<init>([BI)V")) return j_initABI(callerFrame);
	if(!strcmp(methodName, "<init>([BII)V")) return j_initABII(callerFrame);
	if(!strcmp(methodName, "<init>([BIII)V")) return j_initABIII(callerFrame);
	if(!strcmp(methodName, "<init>([BIILjava/lang/String;)V")) return j_initABIIL(callerFrame);
	if(!strcmp(methodName, "<init>([BILjava/lang/String;)V")) return j_initABL(callerFrame);
	if(!strcmp(methodName, "<init>([C)V")) return j_initAC(callerFrame);
	if(!strcmp(methodName, "<init>([CII)V")) return j_initACII(callerFrame);
	if(!strcmp(methodName, "<init>(Ljava/lang/String;)V")) return j_initL(callerFrame);
	if(!strcmp(methodName, "<init>(Ljava/lang/StringBuffer;)V")) return j_initL2(callerFrame);

	if(!strcmp(methodName, "charAt(I)C")) return j_charAtI(callerFrame);
	if(!strcmp(methodName, "compareTo(Ljava/lang/Object;)I")) return j_compareToL(callerFrame);
	if(!strcmp(methodName, "compareTo(Ljava/lang/String;)I")) return j_compareToL2(callerFrame);
	if(!strcmp(methodName, "compareToIgnoreCase(Ljava/lang/String;)I")) return j_compareToIgnoreCaseL(callerFrame);
	if(!strcmp(methodName, "concat(Ljava/lang/String;)Ljava/lang/String;")) return j_concatL(callerFrame);
	if(!strcmp(methodName, "copyValueOf([C)Ljava/lang/String;")) return j_copyValueOfAC(callerFrame);
	if(!strcmp(methodName, "copyValueOf([CII)Ljava/lang/String;")) return j_copyValueOfACII(callerFrame);
	if(!strcmp(methodName, "endsWith(Ljava/lang/String;)Z")) return j_endsWithL(callerFrame);
	if(!strcmp(methodName, "equals(Ljava/lang/Object;)Z")) return j_equalsL(callerFrame);
	if(!strcmp(methodName, "equalsIgnoreCase(Ljava/lang/String;)Z")) return j_equalsIgnoreCaseL(callerFrame);
	if(!strcmp(methodName, "getBytes()[B")) return j_getBytes(callerFrame);
	if(!strcmp(methodName, "getBytes(II[BI)V")) return j_getBytesIIABI(callerFrame);
	if(!strcmp(methodName, "getBytes(Ljava/lang/String;)[B")) return j_getBytesL(callerFrame);
	if(!strcmp(methodName, "getChars(II[CI)V")) return j_getCharsIIACI(callerFrame);
	if(!strcmp(methodName, "hashCode()I")) return j_hashCode(callerFrame);
	if(!strcmp(methodName, "indexOf(I)I")) return j_indexOfI(callerFrame);
	if(!strcmp(methodName, "indexOf(II)I")) return j_indexOfII(callerFrame);
	if(!strcmp(methodName, "indexOf(Ljava/lang/String;)I")) return j_indexOfL(callerFrame);
	if(!strcmp(methodName, "indexOf(Ljava/lang/String;I)I")) return j_indexOfLI(callerFrame);
	if(!strcmp(methodName, "intern()Ljava/lang/String;")) return j_intern(callerFrame);
	if(!strcmp(methodName, "lastIndexOf(I)I")) return j_lastIndexOfI(callerFrame);
	if(!strcmp(methodName, "lastIndexOf(II)I")) return j_lastIndexOfII(callerFrame);
	if(!strcmp(methodName, "lastIndexOf(Ljava/lang/String;)I")) return j_lastIndexOfL(callerFrame);
	if(!strcmp(methodName, "lastIndexOf(Ljava/lang/String;I)I")) return j_lastIndexOfLI(callerFrame);
	if(!strcmp(methodName, "length()I")) return j_length(callerFrame);
	if(!strcmp(methodName, "regionMatches(ZILjava/lang/String;II)Z")) return j_regionMatchesZILII(callerFrame);
	if(!strcmp(methodName, "regionMatches(ILjava/lang/String;II)Z")) return j_regionMatchesILII(callerFrame);
	if(!strcmp(methodName, "replace(CC)Ljava/lang/String;")) return j_replaceCC(callerFrame);
	if(!strcmp(methodName, "startsWith(Ljava/lang/String;)Z")) return j_startsWithL(callerFrame);
	if(!strcmp(methodName, "startsWith(Ljava/lang/String;I)Z")) return j_startsWithLI(callerFrame);
	if(!strcmp(methodName, "substring(I)Ljava/lang/String;")) return j_substringI(callerFrame);
	if(!strcmp(methodName, "substring(II)Ljava/lang/String;")) return j_substringII(callerFrame);
	if(!strcmp(methodName, "toCharArray()[C")) return j_toCharArray(callerFrame);
	if(!strcmp(methodName, "toLowerCase()Ljava/lang/String;")) return j_toLowerCase(callerFrame);
	if(!strcmp(methodName, "toLowerCase(Ljava/util/Locale;)Ljava/lang/String;")) return j_toLowerCaseL(callerFrame);
	if(!strcmp(methodName, "toString()Ljava/lang/String;")) return j_toString(callerFrame);
	if(!strcmp(methodName, "toUpperCase()Ljava/lang/String;")) return j_toUpperCase(callerFrame);
	if(!strcmp(methodName, "toUpperCase(Ljava/util/Locale;)Ljava/lang/String;")) return j_toUpperCaseL(callerFrame);
	if(!strcmp(methodName, "trim()Ljava/lang/String;")) return j_trim(callerFrame);
	if(!strcmp(methodName, "valueOf(Z)Ljava/lang/String;")) return j_valueOfZ(callerFrame);
	if(!strcmp(methodName, "valueOf(C)Ljava/lang/String;")) return j_valueOfC(callerFrame);
	if(!strcmp(methodName, "valueOf([C)Ljava/lang/String;")) return j_valueOfAC(callerFrame);
	if(!strcmp(methodName, "valueOf([CII)Ljava/lang/String;")) return j_valueOfACII(callerFrame);
	if(!strcmp(methodName, "valueOf(D)Ljava/lang/String;")) return j_valueOfD(callerFrame);
	if(!strcmp(methodName, "valueOf(F)Ljava/lang/String;")) return j_valueOfF(callerFrame);
	if(!strcmp(methodName, "valueOf(I)Ljava/lang/String;")) return j_valueOfI(callerFrame);
	if(!strcmp(methodName, "valueOf(J)Ljava/lang/String;")) return j_valueOfJ(callerFrame);
	if(!strcmp(methodName, "valueOf(Ljava/lang/Object;)Ljava/lang/String;")) return j_valueOfL(callerFrame);
	return Java::runMethod(methodName, callerFrame);
}

/* instantiate
 *
 * Instantiate an object and create all Fields
 */

unsigned long JString::instantiate() {
	unsigned long retVal = Java::instantiate();

	if(retVal != 0xFF000000L) {
		ObjectInfo *objInf = globalObjectStack->getObjectInfo(retVal);
		if(objInf) {
			objInf->addField("<length>", "G");
			ObjectField *field = objInf->getField("<length>");
			if(field) field->setLong(0L);
			objInf->addField("<content>", "G");
			field = objInf->getField("<content>");
			if(field) field->setGeneric(NULL);
		}
	}

	return retVal;
}

/* initStringFromConst
 *
 * This Method is called by the VM when ldc or thelike
 * is executed and fills the string initially
 */

void JString::initStringFromConst(unsigned long hashRef, ConstPoolItem *cpi) {
	if(cpi) {
		if(cpi->isUtf8()) {
			ObjectInfo *objInf = globalObjectStack->getObjectInfo(hashRef);
			if(objInf) {
				unsigned short *buf;
				unsigned long len = cpi->getUtf8Length();

				ObjectField *field = objInf->getField("<length>");
				if(field) field->setLong(len);

				buf = new unsigned short[len];
				cpi->getUtf8String(buf);
				field = objInf->getField("<content>");
				if(field) field->setGeneric((char *)buf);
			}
		}
	}
}

/* initStringFromCString
 *
 * This Method is called by other classes
 * (native ones only though) when the content
 * should be pre-set!
 */

void JString::initStringFromCString(unsigned long hashRef, char *content) {
	if(content) {
		ObjectInfo *objInf = globalObjectStack->getObjectInfo(hashRef);
		if(objInf) {
			unsigned short *buf = new unsigned short[strlen(content)];
			for(int i=0; i<strlen(content); i++) buf[i] = content[i];

			ObjectField *field = objInf->getField("<length>");
			if(field) field->setLong(strlen(content));

			field = objInf->getField("<content>");
			if(field) field->setGeneric((char *)buf);
		}
	}
}

/* j_clinit
 *
 * Necessary for the VM to run
 */

unsigned long JString::j_clinit(Frame *callerFrame) {
	// COME BACK !!!! This should create the
	// CASE_INSENSITIVE_ORDER field!!!
	return 0L;
}

/* j_init
 *
 * This implements a Construtor for the String-Class
 */

unsigned long JString::j_init(Frame *callerFrame) {
	unsigned long me = callerFrame->pop();
	return 0L;
}

/* j_initAB
 *
 * This implements a Construtor for the String-Class
 */

unsigned long JString::j_initAB(Frame *callerFrame) {
	unsigned long arrayRef = callerFrame->pop();
	unsigned long me = callerFrame->pop();

	// Get the appropriate ObjectInfo-Structures:

	ObjectInfo *arrayInf = globalObjectStack->getObjectInfo(arrayRef);
	ObjectInfo *objInf   = globalObjectStack->getObjectInfo(me);

	if(objInf && arrayInf) {
		unsigned long size = 0L;
		unsigned char *bytearray = NULL;
		ObjectField *field = arrayInf->getField("<size>");
		if(field) size = field->getLong();
		field = arrayInf->getField("<content>");
		if(field) bytearray = (unsigned char *)field->getGeneric();
		field = objInf->getField("<length>");
		unsigned short *content = new unsigned short[size];
		if(field) field->setLong(size);
		if(bytearray) {
			for(int pos=0; pos<size; pos++) content[pos] = bytearray[pos];
		}
		field = objInf->getField("<content>");
		if(field) field->setGeneric((char *)content);
	}
	else {
		return newException("java/lang/NullPointerException", callerFrame);
	}

	return 0L;
}

/* j_initABI
 *
 * This implements a Construtor for the String-Class
 */

unsigned long JString::j_initABI(Frame *callerFrame) {
	unsigned long hibyte = callerFrame->pop();
	unsigned long arrayRef = callerFrame->pop();
	unsigned long me = callerFrame->pop();

	// Get the appropriate ObjectInfo-Structures:

	ObjectInfo *arrayInf = globalObjectStack->getObjectInfo(arrayRef);
	ObjectInfo *objInf   = globalObjectStack->getObjectInfo(me);

	if(objInf && arrayInf) {
		hibyte = ((hibyte & 0xFF) << 8);
		unsigned long size = 0L;
		unsigned char *bytearray = NULL;
		ObjectField *field = arrayInf->getField("<size>");
		if(field) size = field->getLong();
		field = arrayInf->getField("<content>");
		if(field) bytearray = (unsigned char *)field->getGeneric();
		field = objInf->getField("<length>");
		unsigned short *content = new unsigned short[size];
		if(field) field->setLong(size);
		if(bytearray) {
			for(int pos=0; pos<size; pos++) content[pos] = bytearray[pos] | hibyte;
		}
		field = objInf->getField("<content>");
		if(field) field->setGeneric((char *)content);
	}
	else {
		return newException("java/lang/NullPointerException", callerFrame);
	}

	return 0L;
}

/* j_initABII
 *
 * This implements a Construtor for the String-Class
 */

unsigned long JString::j_initABII(Frame *callerFrame) {
	signed long count = callerFrame->pop();
	signed long offset = callerFrame->pop();
	unsigned long arrayRef = callerFrame->pop();
	unsigned long me = callerFrame->pop();

	// Get the appropriate ObjectInfo-Structures:

	ObjectInfo *arrayInf = globalObjectStack->getObjectInfo(arrayRef);
	ObjectInfo *objInf   = globalObjectStack->getObjectInfo(me);

	if(objInf && arrayInf) {
		unsigned long size = 0L;
		unsigned char *bytearray = NULL;
		ObjectField *field = arrayInf->getField("<size>");
		if(field) size = field->getLong();
		field = arrayInf->getField("<content>");
		if(field) bytearray = (unsigned char *)field->getGeneric();
		field = objInf->getField("<length>");
		if(offset >= size) count = 0;
		else if((offset+count) > size) count = size - offset;
		unsigned short *content = new unsigned short[count];
		if(field) field->setLong(count);
		if(bytearray) {
			for(int pos=0; pos<count; pos++) content[pos] = bytearray[pos+offset];
		}
		field = objInf->getField("<content>");
		if(field) field->setGeneric((char *)content);
	}
	else {
		return newException("java/lang/NullPointerException", callerFrame);
	}

	return 0L;
}

/* j_initABIII
 *
 * This implements a Construtor for the String-Class
 */

unsigned long JString::j_initABIII(Frame *callerFrame) {
	signed long count = callerFrame->pop();
	signed long offset = callerFrame->pop();
	unsigned long hibyte = callerFrame->pop();
	unsigned long arrayRef = callerFrame->pop();
	unsigned long me = callerFrame->pop();

	// Get the appropriate ObjectInfo-Structures:

	ObjectInfo *arrayInf = globalObjectStack->getObjectInfo(arrayRef);
	ObjectInfo *objInf   = globalObjectStack->getObjectInfo(me);

	if(objInf && arrayInf) {
		hibyte = ((hibyte & 0xFF) << 8);
		unsigned long size = 0L;
		unsigned char *bytearray = NULL;
		ObjectField *field = arrayInf->getField("<size>");
		if(field) size = field->getLong();
		field = arrayInf->getField("<content>");
		if(field) bytearray = (unsigned char *)field->getGeneric();
		field = objInf->getField("<length>");
		if(offset >= size) count = 0;
		else if((offset+count) > size) count = size - offset;
		unsigned short *content = new unsigned short[count];
		if(field) field->setLong(count);
		if(bytearray) {
			for(int pos=0; pos<count; pos++) content[pos] = bytearray[pos+offset] | hibyte;
		}
		field = objInf->getField("<content>");
		if(field) field->setGeneric((char *)content);
	}
	else {
		return newException("java/lang/NullPointerException", callerFrame);
	}

	return 0L;
}

/* j_initABIIL
 *
 * This implements a Construtor for the String-Class
 */

unsigned long JString::j_initABIIL(Frame *callerFrame) {
	unsigned long encoding = callerFrame->pop();
	signed long count = callerFrame->pop();
	signed long offset = callerFrame->pop();
	unsigned long arrayRef = callerFrame->pop();
	unsigned long me = callerFrame->pop();

	// COME BACK !!!! The Encoding is not being checked yet !!!!

	// Get the appropriate ObjectInfo-Structures:

	ObjectInfo *arrayInf = globalObjectStack->getObjectInfo(arrayRef);
	ObjectInfo *objInf   = globalObjectStack->getObjectInfo(me);

	if(objInf && arrayInf) {
		unsigned long size = 0L;
		unsigned char *bytearray = NULL;
		ObjectField *field = arrayInf->getField("<size>");
		if(field) size = field->getLong();
		field = arrayInf->getField("<content>");
		if(field) bytearray = (unsigned char *)field->getGeneric();
		field = objInf->getField("<length>");
		if(offset >= size) count = 0;
		else if((offset+count) > size) count = size - offset;
		unsigned short *content = new unsigned short[count];
		if(field) field->setLong(count);
		if(bytearray) {
			for(int pos=0; pos<count; pos++) content[pos] = bytearray[pos+offset];
		}
		field = objInf->getField("<content>");
		if(field) field->setGeneric((char *)content);
	}
	else {
		return newException("java/lang/NullPointerException", callerFrame);
	}

	return 0L;
}

/* j_initABL
 *
 * This implements a Construtor for the String-Class
 */

unsigned long JString::j_initABL(Frame *callerFrame) {
	unsigned long encoding = callerFrame->pop();
	unsigned long arrayRef = callerFrame->pop();
	unsigned long me = callerFrame->pop();

	// COME BACK !!!! The Encoding is not being used yet !

	// Get the appropriate ObjectInfo-Structures:

	ObjectInfo *arrayInf = globalObjectStack->getObjectInfo(arrayRef);
	ObjectInfo *objInf   = globalObjectStack->getObjectInfo(me);

	if(objInf && arrayInf) {
		unsigned long size = 0L;
		unsigned char *bytearray = NULL;
		ObjectField *field = arrayInf->getField("<size>");
		if(field) size = field->getLong();
		field = arrayInf->getField("<content>");
		if(field) bytearray = (unsigned char *)field->getGeneric();
		field = objInf->getField("<length>");
		unsigned short *content = new unsigned short[size];
		if(field) field->setLong(size);
		if(bytearray) {
			for(int pos=0; pos<size; pos++) content[pos] = bytearray[pos];
		}
		field = objInf->getField("<content>");
		if(field) field->setGeneric((char *)content);
	}
	else {
		return newException("java/lang/NullPointerException", callerFrame);
	}

	return 0L;
}

/* j_initAC
 *
 * This implements a Construtor for the String-Class
 */

unsigned long JString::j_initAC(Frame *callerFrame) {
	unsigned long arrayRef = callerFrame->pop();
	unsigned long me = callerFrame->pop();

	// Get the appropriate ObjectInfo-Structures:

	ObjectInfo *arrayInf = globalObjectStack->getObjectInfo(arrayRef);
	ObjectInfo *objInf   = globalObjectStack->getObjectInfo(me);

	if(objInf && arrayInf) {
		unsigned long size = 0L;
		unsigned short *bytearray = NULL;
		ObjectField *field = arrayInf->getField("<size>");
		if(field) size = field->getLong();
		field = arrayInf->getField("<content>");
		if(field) bytearray = (unsigned short *)field->getGeneric();
		field = objInf->getField("<length>");
		unsigned short *content = new unsigned short[size];
		if(field) field->setLong(size);
		if(bytearray) {
			for(int pos=0; pos<size; pos++) content[pos] = bytearray[pos];
		}
		field = objInf->getField("<content>");
		if(field) field->setGeneric((char *)content);
	}
	else {
		return newException("java/lang/NullPointerException", callerFrame);
	}

	return 0L;
}

/* j_initACII
 *
 * This implements a Construtor for the String-Class
 */

unsigned long JString::j_initACII(Frame *callerFrame) {
	signed long count = callerFrame->pop();
	signed long offset = callerFrame->pop();
	unsigned long arrayRef = callerFrame->pop();
	unsigned long me = callerFrame->pop();

	// Get the appropriate ObjectInfo-Structures:

	ObjectInfo *arrayInf = globalObjectStack->getObjectInfo(arrayRef);
	ObjectInfo *objInf   = globalObjectStack->getObjectInfo(me);

	if(objInf && arrayInf) {
		unsigned long size = 0L;
		unsigned short *bytearray = NULL;
		ObjectField *field = arrayInf->getField("<size>");
		if(field) size = field->getLong();
		field = arrayInf->getField("<content>");
		if(field) bytearray = (unsigned short *)field->getGeneric();
		field = objInf->getField("<length>");
		if(offset >= size) count = 0;
		else if((offset+count) > size) count = size - offset;
		unsigned short *content = new unsigned short[count];
		if(field) field->setLong(count);
		if(bytearray) {
			for(int pos=0; pos<count; pos++) content[pos] = bytearray[pos+offset];
		}
		field = objInf->getField("<content>");
		if(field) field->setGeneric((char *)content);
	}
	else {
		return newException("java/lang/NullPointerException", callerFrame);
	}

	return 0L;
}

/* j_initL
 *
 * This implements a Construtor for the String-Class
 */

unsigned long JString::j_initL(Frame *callerFrame) {
	unsigned long otherStr = callerFrame->pop();
	unsigned long me = callerFrame->pop();

	// Get the appropriate ObjectInfo-Structures:

	ObjectInfo *othInf = globalObjectStack->getObjectInfo(otherStr);
	ObjectInfo *objInf = globalObjectStack->getObjectInfo(me);

	if(objInf && othInf) {
		unsigned long size = 0L;
		unsigned short *bytearray = NULL;
		ObjectField *field = othInf->getField("<length>");
		if(field) size = field->getLong();
		field = othInf->getField("<content>");
		if(field) bytearray = (unsigned short *)field->getGeneric();
		field = objInf->getField("<length>");
		unsigned short *content = new unsigned short[size];
		if(field) field->setLong(size);
		if(bytearray) {
			for(int pos=0; pos<size; pos++) content[pos] = bytearray[pos];
		}
		field = objInf->getField("<content>");
		if(field) field->setGeneric((char *)content);
	}
	else {
		return newException("java/lang/NullPointerException", callerFrame);
	}

	return 0L;
}

/* j_initL2
 *
 * This implements a Construtor for the String-Class
 */

unsigned long JString::j_initL2(Frame *callerFrame) {
	unsigned long stringBuffer = callerFrame->pop();
	unsigned long me = callerFrame->pop();

	// First, call the toString - Method of the stringbuffer - class:

	callerFrame->push(stringBuffer);
	ObjectInfo *stbInf = globalObjectStack->getObjectInfo(stringBuffer);
	if(stbInf) {
		Java *stbCl = stbInf->getClassHandler();
		if(stbCl) {
			unsigned long retVal = stbCl->runMethod("toString()Ljava/lang/String;", callerFrame);
			if(retVal != 0L) return retVal;
		}
	}
	else {
		return newException("java/lang/NullPointerException", callerFrame);
	}

	unsigned long otherStr = callerFrame->pop();

	// Get the appropriate ObjectInfo-Structures:

	ObjectInfo *othInf = globalObjectStack->getObjectInfo(otherStr);
	ObjectInfo *objInf = globalObjectStack->getObjectInfo(me);

	if(objInf && othInf) {
		unsigned long size = 0L;
		unsigned short *bytearray = NULL;
		ObjectField *field = othInf->getField("<length>");
		if(field) size = field->getLong();
		field = othInf->getField("<content>");
		if(field) bytearray = (unsigned short *)field->getGeneric();
		field = objInf->getField("<length>");
		unsigned short *content = new unsigned short[size];
		if(field) field->setLong(size);
		if(bytearray) {
			for(int pos=0; pos<size; pos++) content[pos] = bytearray[pos];
		}
		field = objInf->getField("<content>");
		if(field) field->setGeneric((char *)content);
	}
	else {
		return newException("java/lang/NullPointerException", callerFrame);
	}

	return 0L;
}

/* j_charAtI
 *
 * Returns the character at the given position
 */

unsigned long JString::j_charAtI(Frame *callerFrame) {
	signed long index = callerFrame->pop();
	unsigned long me = callerFrame->pop();

	ObjectInfo *objInf = globalObjectStack->getObjectInfo(me);
	if(objInf) {
		signed long size = 0L;
		ObjectField *field = objInf->getField("<length>");
		if(field) size = field->getLong();

		if((index < 0) || (index >= size)) {
			return newException("java/lang/StringIndexOutOfBoundsException", callerFrame);
		}

		field = objInf->getField("<content>");
		if(field) {
			unsigned short *content = (unsigned short *)field->getGeneric();
			unsigned long help = content[index];
			callerFrame->push(help);
		}
	}
	else {
		return newException("java/lang/NullPointerException", callerFrame);
	}

	return 0L;
}

/* j_compareToL
 *
 * Compares a String with an Object. This will
 * actually only work for Strings though. It is
 * Required by the Interface though!
 */

unsigned long JString::j_compareToL(Frame *callerFrame) {
	unsigned long otherObj = callerFrame->pop();
	unsigned long me = callerFrame->pop();

	// Get the Object Info for both Objects

	ObjectInfo *othInf = globalObjectStack->getObjectInfo(otherObj);
	ObjectInfo *objInf = globalObjectStack->getObjectInfo(me);

	if(othInf && objInf) {
		Java *othCl = othInf->getClassHandler();

		if(othCl) {
			if(othCl->checkCast("java/lang/String")) {
				callerFrame->push(me);
				callerFrame->push(otherObj);

				return j_compareToL2(callerFrame);
			}
		}

		return newException("java/lang/ClassCastException", callerFrame);
	}
	else
		return newException("java/lang/NullPointerException", callerFrame);
}

/* j_compareToL2
 *
 * Compare String to another String!
 */

unsigned long JString::j_compareToL2(Frame *callerFrame) {
	unsigned long otherObj = callerFrame->pop();
	unsigned long me = callerFrame->pop();

	// Get the Object Info for both Objects

	ObjectInfo *othInf = globalObjectStack->getObjectInfo(otherObj);
	ObjectInfo *objInf = globalObjectStack->getObjectInfo(me);

	if(othInf && objInf) {
		signed long mySize = 0L;
		signed long othSize= 0L;
		unsigned short *myContent = NULL;
		unsigned short *othContent= NULL;
		ObjectField *field =othInf->getField("<length>");
		if(field) othSize = field->getLong();
		field = othInf->getField("<content>");
		if(field) othContent = (unsigned short *)field->getGeneric();
		field = objInf->getField("<length>");
		if(field) mySize = field->getLong();
		field = objInf->getField("<content>");
		if(field) myContent = (unsigned short *)field->getGeneric();

		signed long minSize = mySize<othSize?mySize:othSize;
		int found = 0;

		for(int i=0; i<minSize; i++) {
			if(myContent[i] < othContent[i]) {
				found = 1;
				callerFrame->push(-1L);
				break;
			}
			else if(myContent[i] > othContent[i]) {
				found = 1;
				callerFrame->push(1L);
				break;
			}
		}

		if(!found) {
			if(mySize > othSize)
				callerFrame->push(1L);
			else if(mySize < othSize)
				callerFrame->push(-1L);
			else
				callerFrame->push(0L);
		}
	}
	else {
		return newException("java/lang/NullPointerException", callerFrame);
	}

	return 0L;
}

/* j_compareToIgnoreCaseL
 *
 * Compares two strings but doesn't care for
 * Upper/Lower Case.
 */

unsigned long JString::j_compareToIgnoreCaseL(Frame *callerFrame) {
	// Okay, first turn both strings into UpperCase:

	unsigned long otherObj = callerFrame->pop();
	unsigned long me = callerFrame->pop();
	unsigned long exc = 0L;

	callerFrame->push(me);
	exc = j_toUpperCase(callerFrame);
	if(exc != 0L) return exc;

	callerFrame->push(otherObj);
	exc = j_toUpperCase(callerFrame);
	if(exc != 0L) return exc;

	// Now compare those two UpperCase - Strings

	return j_compareToL2(callerFrame);
}

/* j_concatL
 *
 * Concatenates another String to this String
 */

unsigned long JString::j_concatL(Frame *callerFrame) {
	unsigned long otherObj = callerFrame->pop();
	unsigned long me = callerFrame->pop();
	signed long mySize = 0L;
	signed long othSize= 0L;
	unsigned short *myContent = NULL;
	unsigned short *othContent= NULL;
	unsigned long newStr = 0L;

	// Get the Object Info for both Objects

	ObjectInfo *othInf = globalObjectStack->getObjectInfo(otherObj);
	ObjectInfo *objInf = globalObjectStack->getObjectInfo(me);

	if(othInf && objInf) {
		ObjectField *field =othInf->getField("<length>");
		if(field) othSize = field->getLong();
		field = othInf->getField("<content>");
		if(field) othContent = (unsigned short *)field->getGeneric();
		field = objInf->getField("<length>");
		if(field) mySize = field->getLong();
		field = objInf->getField("<content>");
		if(field) myContent = (unsigned short *)field->getGeneric();

		if(othSize == 0L)
			callerFrame->push(me);
		else {
			newStr = instantiate();
			ObjectInfo *newInf = globalObjectStack->getObjectInfo(newStr);
			if(newInf) {
				field = newInf->getField("<length>");
				if(field) field->setLong(mySize + othSize);
				unsigned short *ccStr = new unsigned short[mySize + othSize];
				field = newInf->getField("<content>");

				if(ccStr && myContent && othContent) {
					int i;
					for(i=0; i<mySize; i++)
						ccStr[i] = myContent[i];
					for(i=0; i<othSize; i++)
						ccStr[i+mySize] = othContent[i];
					if(field) field->setGeneric((char *)ccStr);
					callerFrame->push(newStr);
				}
				else {
					return newException("java/lang/OutOfMemoryError", callerFrame);
				}
			}
			else {
				return newException("java/lang/OutOfMemoryError", callerFrame);
			}
		}
	}
	else {
		return newException("java/lang/NullPointerException", callerFrame);
	}

	return 0L;
}

/* j_copyValueOfAC
 *
 * Static method that create a String off an
 * array of Chars ... is already coded with
 * constructor, so use that one!
 */

unsigned long JString::j_copyValueOfAC(Frame *callerFrame) {
	unsigned long arrayRef = callerFrame->pop();
	unsigned long newCl = instantiate();
	callerFrame->push(newCl);
	callerFrame->push(arrayRef);
	unsigned long exc = j_initAC(callerFrame);
	if(exc != 0L) return exc;

	callerFrame->push(newCl);
	return 0L;
}

/* j_copyValueOfACII
 *
 * Same as above, with additional Parameter
 * "offset" and "count"
 */

unsigned long JString::j_copyValueOfACII(Frame *callerFrame) {
	unsigned long count = callerFrame->pop();
	unsigned long offset= callerFrame->pop();
	unsigned long arrayRef=callerFrame->pop();
	unsigned long newCl = instantiate();
	callerFrame->push(newCl);
	callerFrame->push(arrayRef);
	callerFrame->push(offset);
	callerFrame->push(count);
	unsigned long exc = j_initACII(callerFrame);
	if(exc != 0L) return exc;

	callerFrame->push(newCl);
	return 0L;
}

/* j_endsWithL
 *
 * checks, if the String ends with a given String
 */

unsigned long JString::j_endsWithL(Frame *callerFrame) {
	unsigned long endStr = callerFrame->pop();
	unsigned long me = callerFrame->pop();

	// Get the Two ObjectInfo structures

	ObjectInfo *endInf = globalObjectStack->getObjectInfo(endStr);
	ObjectInfo *objInf = globalObjectStack->getObjectInfo(me);

	if(endInf && objInf) {
		signed long mySize = 0L;
		signed long endSize = 0L;
		unsigned short *myContent = NULL;
		unsigned short *endContent = NULL;

		ObjectField *field = objInf->getField("<length>");
		if(field) mySize = field->getLong();
		field = objInf->getField("<content>");
		if(field) myContent = (unsigned short *)field->getGeneric();
		field = endInf->getField("<length>");
		if(field) endSize = field->getLong();
		field = endInf->getField("<content>");
		if(field) endContent = (unsigned short *)field->getGeneric();

		if(myContent && endContent) {
			if(endSize > mySize) {
				// Cannot end with, as End String
				// is longer than "me"

				callerFrame->push(0L);
			}
			else {
				unsigned long retVal = 1L;
				for(int i=0; i<endSize; i++) {
					if(myContent[mySize-i-1] != endContent[endSize-i-1]) {
						retVal = 0L;
						break;
					}
				}
				callerFrame->push(retVal);
			}
		}
		else
			return newException("java/lang/NullPointerException", callerFrame);
	}
	else {
		return newException("java/lang/NullPointerException", callerFrame);
	}

	return 0L;
}

/* j_equalsL
 *
 * Checks if two Strings are equal
 */

unsigned long JString::j_equalsL(Frame* callerFrame) {
	unsigned long exc = j_compareToL(callerFrame);
	if(exc != 0L) return exc;
	callerFrame->push(callerFrame->pop()==0L?1L:0L);
	return 0L;
}

/* j_equalsIgnoreCaseL
 *
 * Checks if two Strings are equal without caring
 * for case
 */

unsigned long JString::j_equalsIgnoreCaseL(Frame *callerFrame) {
	unsigned long exc = j_compareToIgnoreCaseL(callerFrame);
	if(exc != 0L) return exc;
	callerFrame->push(callerFrame->pop()==0L?1L:0L);
	return 0L;
}

/* j_getBytes
 *
 * Returns an array of bytes representing the
 * String's content. Attention, this is only
 * using 1:1 - translation ...
 */

unsigned long JString::j_getBytes(Frame *callerFrame) {
	unsigned long me = callerFrame->pop();

	// Get My ObjectInfo

	ObjectInfo *objInf = globalObjectStack->getObjectInfo(me);
	if(objInf) {
		signed long size = 0L;
		unsigned short *myContent = NULL;
		ObjectField *field = objInf->getField("<length>");
		if(field) size = field->getLong();
		field = objInf->getField("<content>");
		if(field) myContent = (unsigned short *)field->getGeneric();

		JArray *arrCl = (JArray *)globalClassStack->getClass("java/lang/reflect/Array");
		unsigned long retVal = arrCl->create(JAVA_ARRAY_BYTE, size);

		ObjectInfo *arrInf = globalObjectStack->getObjectInfo(retVal);
		if(arrInf) {
			unsigned char *bytearray = NULL;
			field = arrInf->getField("<content>");
			if(field) bytearray = (unsigned char *)field->getGeneric();

			if(bytearray) {
				for(int i=0; i<size; i++)
					bytearray[i] = (unsigned char)myContent[i];
				callerFrame->push(retVal);
			}
			else {
				return newException("java/lang/OutOfMemoryError", callerFrame);
			}
		}
		else {
			return newException("java/lang/OutOfMemoryError", callerFrame);
		}
	}
	else {
		return newException("java/lang/NullPointerException", callerFrame);
	}

	return 0L;
}

/* j_getBytesIIABI
 *
 * another method that returns the string-content
 * as byte-array
 */

unsigned long JString::j_getBytesIIABI(Frame *callerFrame) {
	signed long dstBegin = callerFrame->pop();
	unsigned long arrRef = callerFrame->pop();
	signed long srcEnd   = callerFrame->pop();
	signed long srcBegin = callerFrame->pop();
	unsigned long me     = callerFrame->pop();

	// Get both ObjectInfos:

	ObjectInfo *objInf = globalObjectStack->getObjectInfo(me);
	ObjectInfo *arrInf = globalObjectStack->getObjectInfo(arrRef);

	if(arrInf && objInf) {
		unsigned long count = srcEnd - srcBegin + 1;
		if(count <= 0) return 0L;
		unsigned long mySize = 0L;
		unsigned long arrSize = 0L;
		unsigned short *myContent = NULL;
		unsigned char *arrContent = NULL;

		ObjectField *field = objInf->getField("<length>");
		if(field) mySize = field->getLong();
		field = objInf->getField("<content>");
		if(field) myContent = (unsigned short *)field->getGeneric();
		field = arrInf->getField("<size>");
		if(field) arrSize = field->getLong();
		field = arrInf->getField("<content>");
		if(field) arrContent = (unsigned char *)field->getGeneric();

		if((srcBegin < 0) || (srcBegin >= mySize) ||
		   (srcEnd < 0) || (srcEnd >= mySize) ||
		   (dstBegin < 0) || ((dstBegin+count) > arrSize)) {
			return newException("java/lang/IndexOutOfBoundsException", callerFrame);
		}
		else {
			for(int i=0; i<count; i++)
				arrContent[dstBegin + i] = (unsigned char)myContent[i+srcBegin];
		}
	}
	else {
		return newException("java/lang/NullPointerException", callerFrame);
	}

	return 0L;
}

/* j_getBytesL
 *
 * Returns the data as byte-array based on a given
 * Encoding.
 */

unsigned long JString::j_getBytesL(Frame *callerFrame) {
	unsigned long enc = callerFrame->pop();
	unsigned long me  = callerFrame->pop();

	// COME BACK !!!! The Encoding is not being used yet !!!!

	// Get My ObjectInfo

	ObjectInfo *objInf = globalObjectStack->getObjectInfo(me);
	if(objInf) {
		signed long size = 0L;
		unsigned short *myContent = NULL;
		ObjectField *field = objInf->getField("<length>");
		if(field) size = field->getLong();
		field = objInf->getField("<content>");
		if(field) myContent = (unsigned short *)field->getGeneric();

		JArray *arrCl = (JArray *)globalClassStack->getClass("java/lang/reflect/Array");
		unsigned long retVal = arrCl->create(JAVA_ARRAY_BYTE, size);

		ObjectInfo *arrInf = globalObjectStack->getObjectInfo(retVal);
		if(arrInf) {
			unsigned char *bytearray = NULL;
			field = arrInf->getField("<content>");
			if(field) bytearray = (unsigned char *)field->getGeneric();

			if(bytearray) {
				for(int i=0; i<size; i++)
					bytearray[i] = (unsigned char)myContent[i];
				callerFrame->push(retVal);
			}
			else {
				return newException("java/lang/OutOfMemoryError", callerFrame);
			}
		}
		else {
			return newException("java/lang/OutOfMemoryError", callerFrame);
		}
	}
	else {
		return newException("java/lang/NullPointerException", callerFrame);
	}

	return 0L;
}

/* j_getCharsIIACI
 *
 * Returns the contents of the String into an
 * Array of chars!
 */

unsigned long JString::j_getCharsIIACI(Frame *callerFrame) {
	signed long dstBegin = callerFrame->pop();
	unsigned long arrRef = callerFrame->pop();
	signed long srcEnd   = callerFrame->pop();
	signed long srcBegin = callerFrame->pop();
	unsigned long me     = callerFrame->pop();

	// Get both ObjectInfos:

	ObjectInfo *objInf = globalObjectStack->getObjectInfo(me);
	ObjectInfo *arrInf = globalObjectStack->getObjectInfo(arrRef);

	if(arrInf && objInf) {
		unsigned long count = srcEnd - srcBegin + 1;
		if(count <= 0) return 0L;
		unsigned long mySize = 0L;
		unsigned long arrSize = 0L;
		unsigned short *myContent = NULL;
		unsigned short *arrContent = NULL;

		ObjectField *field = objInf->getField("<length>");
		if(field) mySize = field->getLong();
		field = objInf->getField("<content>");
		if(field) myContent = (unsigned short *)field->getGeneric();
		field = arrInf->getField("<size>");
		if(field) arrSize = field->getLong();
		field = arrInf->getField("<content>");
		if(field) arrContent = (unsigned short *)field->getGeneric();

		if((srcBegin < 0) || (srcBegin >= mySize) ||
		   (srcEnd < 0) || (srcEnd >= mySize) ||
		   (dstBegin < 0) || ((dstBegin+count) > arrSize)) {
			return newException("java/lang/IndexOutOfBoundsException", callerFrame);
		}
		else {
			for(int i=0; i<count; i++)
				arrContent[dstBegin + i] = myContent[i+srcBegin];
		}
	}
	else {
		return newException("java/lang/NullPointerException", callerFrame);
	}

	return 0L;
}

/* j_hashCode
 *
 * This returns a special HashCode that applies
 * to Strings. (See JavaDOC for further details.
 * Attention, this is NOT the hashRef that the
 * Object is stored under!!!
 */

unsigned long JString::j_hashCode(Frame *callerFrame) {
	unsigned long me = callerFrame->pop();

	// Get My ObjectInfo

	ObjectInfo *objInf = globalObjectStack->getObjectInfo(me);
	if(objInf) {
		ObjectField *field = objInf->getField("<length>");
		signed long mySize = 0L;
		unsigned short *myContent = NULL;
		if(field) mySize = field->getLong();
		field = objInf->getField("<content>");
		if(field) myContent = (unsigned short *)field->getGeneric();

		unsigned long retVal = 0L;
		for(int i=0; i<mySize; i++) {
			retVal += (unsigned long)((unsigned long)myContent[i]) * pow(31, mySize-1-i);
		}
		callerFrame->push(retVal);
		return 0L;
	}
	else {
		return newException("java/lang/NullPointerException", callerFrame);
	}
}

/* j_indexOfI
 *
 * Returns the first position of the given character
 */

unsigned long JString::j_indexOfI(Frame *callerFrame) {
	signed long ch = callerFrame->pop();
	unsigned long me=callerFrame->pop();

	ObjectInfo *objInf = globalObjectStack->getObjectInfo(me);

	if(objInf) {
		unsigned long mySize = 0L;
		unsigned short *myContent = NULL;
		ObjectField *field = objInf->getField("<length>");
		if(field) mySize = field->getLong();
		field = objInf->getField("<content>");
		if(field) myContent = (unsigned short *)field->getGeneric();

		unsigned long pos = 0;
		while((pos < mySize) && (myContent[pos] != ch)) pos++;
		if(pos >= mySize)
			callerFrame->push(-1L);
		else
			callerFrame->push(pos);
	}
	else {
		return newException("java/lang/NullPointerException", callerFrame);
	}

	return 0L;
}

/* j_indexOfII
 *
 * Returns the position of a given character
 * in the String, but starts at the given
 * offset
 */

unsigned long JString::j_indexOfII(Frame *callerFrame) {
	signed long start = callerFrame->pop();
	signed long ch = callerFrame->pop();
	unsigned long me=callerFrame->pop();

	ObjectInfo *objInf = globalObjectStack->getObjectInfo(me);

	if(objInf) {
		unsigned long mySize = 0L;
		unsigned short *myContent = NULL;
		ObjectField *field = objInf->getField("<length>");
		if(field) mySize = field->getLong();
		field = objInf->getField("<content>");
		if(field) myContent = (unsigned short *)field->getGeneric();

		unsigned long pos = start;
		if(start < 0L) pos = 0L;
		while((pos < mySize) && (myContent[pos] != ch)) pos++;
		if(pos >= mySize)
			callerFrame->push(-1L);
		else
			callerFrame->push(pos);
	}
	else {
		return newException("java/lang/NullPointerException", callerFrame);
	}

	return 0L;
}

/* j_indexOfL
 *
 * Finds the offset of a given STRING in the
 * String.
 */

unsigned long JString::j_indexOfL(Frame *callerFrame) {
	unsigned long otherRef = callerFrame->pop();
	unsigned long me = callerFrame->pop();

	ObjectInfo *objInf = globalObjectStack->getObjectInfo(me);
	ObjectInfo *othInf = globalObjectStack->getObjectInfo(otherRef);

	if(objInf && othInf) {
		signed long mySize = 0L;
		signed long othSize = 0L;
		unsigned short *myContent = NULL;
		unsigned short *othContent = NULL;
		ObjectField *field = objInf->getField("<length>");
		if(field) mySize = field->getLong();
		field = objInf->getField("<content>");
		if(field) myContent = (unsigned short *)field->getGeneric();
		field = othInf->getField("<length>");
		if(field) othSize = field->getLong();
		field = othInf->getField("<content>");
		if(field) othContent = (unsigned short *)field->getGeneric();

		for(int i=0; i<mySize-othSize+1; i++) {
			unsigned int found = 1;
			for(int j=0; j<othSize; j++) {
				if(myContent[i+j] != othContent[j]) found = 0;
			}
			if(found) {
				callerFrame->push(i);
				return 0L;
			}
		}
		callerFrame->push(-1L);
		return 0L;
	}
	else
		return newException("java/lang/NullPointerException", callerFrame);
}

/* j_indexOfLI
 *
 * Searches a String-Position within the String
 * (as above), but starts at a given offset.
 */

unsigned long JString::j_indexOfLI(Frame *callerFrame) {
	signed long offset = callerFrame->pop();
	unsigned long otherRef = callerFrame->pop();
	unsigned long me = callerFrame->pop();

	ObjectInfo *objInf = globalObjectStack->getObjectInfo(me);
	ObjectInfo *othInf = globalObjectStack->getObjectInfo(otherRef);

	if(objInf && othInf) {
		signed long mySize = 0L;
		signed long othSize = 0L;
		unsigned short *myContent = NULL;
		unsigned short *othContent = NULL;
		ObjectField *field = objInf->getField("<length>");
		if(field) mySize = field->getLong();
		field = objInf->getField("<content>");
		if(field) myContent = (unsigned short *)field->getGeneric();
		field = othInf->getField("<length>");
		if(field) othSize = field->getLong();
		field = othInf->getField("<content>");
		if(field) othContent = (unsigned short *)field->getGeneric();
		if(offset < 0L) offset = 0L;

		for(int i=offset; i<mySize-othSize+1; i++) {
			unsigned int found = 1;
			for(int j=0; j<othSize; j++) {
				if(myContent[i+j] != othContent[j]) found = 0;
			}
			if(found) {
				callerFrame->push(i);
				return 0L;
			}
		}
		callerFrame->push(-1L);
		return 0L;
	}
	else
		return newException("java/lang/NullPointerException", callerFrame);
}

/* j_intern
 *
 * Get Class From Pool:
 * COME BACK !!!! Pool has not been implemented.
 * Therefore, this method returns "this"
 */

unsigned long JString::j_intern(Frame *callerFrame) {
	return 0L;
}

/* j_lastIndexOfI
 *
 * like indexOfI, but this starts searching at
 * the END of the string backwards!
 */

unsigned long JString::j_lastIndexOfI(Frame *callerFrame) {
	signed long ch = callerFrame->pop();
	unsigned long me=callerFrame->pop();

	ObjectInfo *objInf = globalObjectStack->getObjectInfo(me);

	if(objInf) {
		unsigned long mySize = 0L;
		unsigned short *myContent = NULL;
		ObjectField *field = objInf->getField("<length>");
		if(field) mySize = field->getLong();
		field = objInf->getField("<content>");
		if(field) myContent = (unsigned short *)field->getGeneric();

		signed long pos = mySize-1;
		while((pos >= 0L) && (myContent[pos] != ch)) pos--;
		if(pos < 0L)
			callerFrame->push(-1L);
		else
			callerFrame->push(pos);
	}
	else {
		return newException("java/lang/NullPointerException", callerFrame);
	}

	return 0L;
}

/* j_lastIndexOfII
 *
 * like indexOfII, but this starts searching
 * BACKWARDS from the given Position!
 */

unsigned long JString::j_lastIndexOfII(Frame *callerFrame) {
	signed long start = callerFrame->pop();
	signed long ch = callerFrame->pop();
	unsigned long me=callerFrame->pop();

	ObjectInfo *objInf = globalObjectStack->getObjectInfo(me);

	if(objInf) {
		unsigned long mySize = 0L;
		unsigned short *myContent = NULL;
		ObjectField *field = objInf->getField("<length>");
		if(field) mySize = field->getLong();
		field = objInf->getField("<content>");
		if(field) myContent = (unsigned short *)field->getGeneric();

		signed long pos = start;
		if(pos >= mySize) pos = mySize-1;
		while((pos >= 0L) && (myContent[pos] != ch)) pos--;
		if(pos < 0L)
			callerFrame->push(-1L);
		else
			callerFrame->push(pos);
	}
	else {
		return newException("java/lang/NullPointerException", callerFrame);
	}

	return 0L;
}

/* j_lastIndexOfL
 *
 * Like indexOfL, but this searches Backwards
 */

unsigned long JString::j_lastIndexOfL(Frame *callerFrame) {
	unsigned long otherRef = callerFrame->pop();
	unsigned long me = callerFrame->pop();

	ObjectInfo *objInf = globalObjectStack->getObjectInfo(me);
	ObjectInfo *othInf = globalObjectStack->getObjectInfo(otherRef);

	if(objInf && othInf) {
		signed long mySize = 0L;
		signed long othSize = 0L;
		unsigned short *myContent = NULL;
		unsigned short *othContent = NULL;
		ObjectField *field = objInf->getField("<length>");
		if(field) mySize = field->getLong();
		field = objInf->getField("<content>");
		if(field) myContent = (unsigned short *)field->getGeneric();
		field = othInf->getField("<length>");
		if(field) othSize = field->getLong();
		field = othInf->getField("<content>");
		if(field) othContent = (unsigned short *)field->getGeneric();

		for(signed long i=mySize-othSize; i>=0L; i--) {
			unsigned int found = 1;
			for(int j=0; j<othSize; j++) {
				if(myContent[i+j] != othContent[j]) found = 0;
			}
			if(found) {
				callerFrame->push(i);
				return 0L;
			}
		}
		callerFrame->push(-1L);
		return 0L;
	}
	else
		return newException("java/lang/NullPointerException", callerFrame);
}

/* j_lastIndexOfLI
 *
 * Like indexOfLI, but this searches Backwards
 */

unsigned long JString::j_lastIndexOfLI(Frame *callerFrame) {
	signed long offset = callerFrame->pop();
	unsigned long otherRef = callerFrame->pop();
	unsigned long me = callerFrame->pop();

	ObjectInfo *objInf = globalObjectStack->getObjectInfo(me);
	ObjectInfo *othInf = globalObjectStack->getObjectInfo(otherRef);

	if(objInf && othInf) {
		signed long mySize = 0L;
		signed long othSize = 0L;
		unsigned short *myContent = NULL;
		unsigned short *othContent = NULL;
		ObjectField *field = objInf->getField("<length>");
		if(field) mySize = field->getLong();
		field = objInf->getField("<content>");
		if(field) myContent = (unsigned short *)field->getGeneric();
		field = othInf->getField("<length>");
		if(field) othSize = field->getLong();
		field = othInf->getField("<content>");
		if(field) othContent = (unsigned short *)field->getGeneric();
		if(offset < 0L) offset = 0L;
		if(offset > mySize-othSize) offset = mySize-othSize;

		for(unsigned long i=offset; i>=0L; i--) {
			unsigned int found = 1;
			for(int j=0; j<othSize; j++) {
				if(myContent[i+j] != othContent[j]) found = 0;
			}
			if(found) {
				callerFrame->push(i);
				return 0L;
			}
		}
		callerFrame->push(-1L);
		return 0L;
	}
	else
		return newException("java/lang/NullPointerException", callerFrame);
}

/* j_length
 *
 * returns the Length of the String
 */

unsigned long JString::j_length(Frame *callerFrame) {
	unsigned long me = callerFrame->pop();

	ObjectInfo *objInf = globalObjectStack->getObjectInfo(me);
	if(objInf) {
		ObjectField *field = objInf->getField("<length>");
		if(field)
			callerFrame->push(field->getLong());
		else
			callerFrame->push(0L);
		return 0L;
	}
	else
		return newException("java/lang/NullPointerException", callerFrame);
}

/* j_regionMatchesZILII
 *
 * Checks, if two regions of two String match
 */

unsigned long JString::j_regionMatchesZILII(Frame *callerFrame) {
	signed long len = callerFrame->pop();
	signed long oOffset = callerFrame->pop();
	unsigned long otherRef = callerFrame->pop();
	signed long offset  = callerFrame->pop();
	signed long ignoreCase= callerFrame->pop();
	unsigned long me = callerFrame->pop();

	// Get the Substrings first:

	callerFrame->push(me);
	callerFrame->push(offset);
	callerFrame->push(offset + len - 1);
	unsigned long exc = j_substringII(callerFrame);
	if(exc != 0L) return exc;
	unsigned long meSub = callerFrame->pop();

	callerFrame->push(otherRef);
	callerFrame->push(oOffset);
	callerFrame->push(oOffset + len - 1);
	exc = j_substringII(callerFrame);
	if(exc != 0L) return exc;
	unsigned long otherSub = callerFrame->pop();

	callerFrame->push(meSub);
	callerFrame->push(otherSub);
	if(ignoreCase)
		exc = j_equalsIgnoreCaseL(callerFrame);
	else
		exc = j_equalsL(callerFrame);
	return exc;
}

/* j_regionMatchesILII
 *
 * Same as above, but without the possibility
 * to set "ignoreCase"
 */

unsigned long JString::j_regionMatchesILII(Frame *callerFrame) {
	signed long len = callerFrame->pop();
	signed long oOffset = callerFrame->pop();
	unsigned long otherRef = callerFrame->pop();
	signed long offset  = callerFrame->pop();
	unsigned long me = callerFrame->pop();

	// Get the Substrings first:

	callerFrame->push(me);
	callerFrame->push(offset);
	callerFrame->push(offset + len - 1);
	unsigned long exc = j_substringII(callerFrame);
	if(exc != 0L) return exc;
	unsigned long meSub = callerFrame->pop();

	callerFrame->push(otherRef);
	callerFrame->push(oOffset);
	callerFrame->push(oOffset + len - 1);
	exc = j_substringII(callerFrame);
	if(exc != 0L) return exc;
	unsigned long otherSub = callerFrame->pop();

	callerFrame->push(meSub);
	callerFrame->push(otherSub);
	return j_equalsL(callerFrame);
}

/* j_replaceCC
 *
 * Replaces a given character with another one
 */

unsigned long JString::j_replaceCC(Frame *callerFrame) {
	unsigned long newChar = callerFrame->pop();
	unsigned long oldChar = callerFrame->pop();
	unsigned long me = callerFrame->pop();

	unsigned long newStr = instantiate();

	ObjectInfo *objInf = globalObjectStack->getObjectInfo(me);
	ObjectInfo *newInf = globalObjectStack->getObjectInfo(newStr);

	if(objInf && newInf) {
		signed long mySize = 0L;
		unsigned short *myContent = NULL;
		ObjectField *field = objInf->getField("<length>");
		if(field) mySize = field->getLong();
		field = objInf->getField("<content>");
		if(field) myContent = (unsigned short *)field->getGeneric();
		field = newInf->getField("<length>");
		if(field) field->setLong(mySize);
		field = newInf->getField("<content>");

		unsigned short *newContent = new unsigned short[mySize];
		if(!newContent) return newException("java/lang/OutOfMemoryError", callerFrame);

		for(int i=0; i<mySize; i++) {
			newContent[i] = myContent[i]==oldChar?newChar:myContent[i];
		}
		if(field) field->setGeneric((char *) newContent);
		callerFrame->push(newStr);
		return 0L;
	}
	else {
		if(!newInf)
			return newException("java/lang/OutOfMemoryError", callerFrame);
		else
			return newException("java/lang/NullPointerException", callerFrame);
	}
}

/* j_startsWithL
 *
 * Checks, if the String begins with the same
 * content as another String
 */

unsigned long JString::j_startsWithL(Frame *callerFrame) {
	unsigned long otherStr = callerFrame->pop();
	unsigned long me = callerFrame->pop();

	callerFrame->push(me);
	callerFrame->push(otherStr);

	unsigned long exc = j_indexOfL(callerFrame);
	if(exc != 0L) return exc;

	unsigned long result = callerFrame->pop();
	callerFrame->push(result==0L?1L:0L);

	return 0L;
}

/* j_startsWithLI
 *
 * as above, but with an offset value
 */

unsigned long JString::j_startsWithLI(Frame *callerFrame) {
	signed long offset = callerFrame->pop();
	unsigned long otherStr = callerFrame->pop();
	unsigned long me = callerFrame->pop();

	callerFrame->push(me);
	callerFrame->push(otherStr);

	unsigned long exc = j_indexOfL(callerFrame);
	if(exc != 0L) return exc;

	unsigned long result = callerFrame->pop();
	callerFrame->push(result==offset?1L:0L);

	return 0L;
}

/* j_substringI
 *
 * Returns a Substring Starting at the given
 * offset
 */

unsigned long JString::j_substringI(Frame *callerFrame) {
	signed long offset = callerFrame->pop();
	unsigned long me = callerFrame->pop();
	unsigned long newStr = instantiate();

	ObjectInfo *objInf = globalObjectStack->getObjectInfo(me);
	ObjectInfo *newInf = globalObjectStack->getObjectInfo(me);

	if(objInf && newInf) {
		unsigned long mySize = 0L;
		unsigned short *myContent = NULL;
		ObjectField *field = objInf->getField("<length>");
		if(field) mySize = field->getLong();
		field = objInf->getField("<content>");
		if(field) myContent = (unsigned short *)field->getGeneric();
		field = newInf->getField("<length>");
		if(offset > mySize) offset = mySize;
		if(field) field->setLong(mySize - offset);
		unsigned short *newContent = new unsigned short[mySize - offset];

		if(!newContent) return newException("java/lang/OutOfMemoryError", callerFrame);

		for(int i=offset; i<mySize; i++) {
			newContent[i-offset] = myContent[i];
		}
		field = newInf->getField("<content>");
		if(field) field->setGeneric((char *)newContent);
		callerFrame->push(newStr);
		return 0L;
	}
	else {
		if(!newInf)
			return newException("java/lang/OutOfMemoryError", callerFrame);
		else
			return newException("java/lang/NullPointerException", callerFrame);
	}
}

/* j_substringII
 *
 * Returns a Substring as above, but with an
 * additional Parameter "EndIndex"
 */

unsigned long JString::j_substringII(Frame *callerFrame) {
	signed long endIndex = callerFrame->pop();
	signed long offset   = callerFrame->pop();
	unsigned long me     = callerFrame->pop();
	unsigned long newStr = instantiate();

	ObjectInfo *objInf = globalObjectStack->getObjectInfo(me);
	ObjectInfo *newInf = globalObjectStack->getObjectInfo(newStr);

	if(objInf && newInf) {
		unsigned long mySize = 0L;
		unsigned short *myContent = NULL;
		ObjectField *field = objInf->getField("<length>");
		if(field) mySize = field->getLong();
		field = objInf->getField("<content>");
		if(field) myContent = (unsigned short *)field->getGeneric();
		field = newInf->getField("<length>");
		if(offset > mySize) offset = mySize;
		if(endIndex >= mySize) endIndex = mySize-1;
		if(field) field->setLong(endIndex - offset + 1);
		unsigned short *newContent = new unsigned short[endIndex - offset + 1];

		if(!newContent) return newException("java/lang/OutOfMemoryError", callerFrame);

		for(int i=offset; i<=endIndex; i++) {
			newContent[i-offset] = myContent[i];
		}
		field = newInf->getField("<content>");
		if(field) field->setGeneric((char *)newContent);
		callerFrame->push(newStr);
		return 0L;
	}
	else {
		if(!newInf)
			return newException("java/lang/OutOfMemoryError", callerFrame);
		else
			return newException("java/lang/NullPointerException", callerFrame);
	}
}

/* j_toCharArray
 *
 * Returns the String's Content as an array of
 * Chars!
 */

unsigned long JString::j_toCharArray(Frame *callerFrame) {
	unsigned long me = callerFrame->pop();

	JArray *arrCl = (JArray *)globalClassStack->getClass("java/lang/reflect/Array");
	ObjectInfo *objInf = globalObjectStack->getObjectInfo(me);

	if(arrCl && objInf) {
		unsigned long mySize = 0L;
		unsigned short *myContent = NULL;
		ObjectField *field = objInf->getField("<length>");
		if(field) mySize = field->getLong();
		field = objInf->getField("<content>");
		if(field) myContent = (unsigned short *)field->getGeneric();

		unsigned long arrayRef = arrCl->create(JAVA_ARRAY_CHAR, mySize);
		ObjectInfo *arrInf = globalObjectStack->getObjectInfo(arrayRef);
		if(arrInf) {
			field = arrInf->getField("<content>");
			unsigned short *arrContent = (unsigned short *)field->getGeneric();
			if(arrContent) {
				for(int i=0; i<mySize; i++)
					arrContent[i] = myContent[i];
				callerFrame->push(arrayRef);
				return 0L;
			}
			else
				return newException("java/lang/OutOfMemoryError", callerFrame);
		}
		else
			return newException("java/lang/OutOfMemoryError", callerFrame);
	}
	else
		return newException("java/lang/InternalError", callerFrame);
}

/* j_toLowerCase
 *
 * Transforms a String into Lower Case
 */

unsigned long JString::j_toLowerCase(Frame* callerFrame) {
	unsigned long me = callerFrame->pop();
	unsigned long locale = 0L;
	int localeID = JAVA_LOCALE_US;	// The Default!

	// Get Default Locale ... COME BACK !!!!

/*	if(!globalClassStack->hasClass("java/util/Locale"))
		globalClassStack->loadClass("java/util/Locale");

	Java *locCl = globalClassStack->getClass("java/util/Locale");
	if(locCl) {
		unsigned long exc = locCl->runMethod("getDefault()Ljava/util/Locale", callerFrame);
		if(exc != 0L) return exc;

		locale = callerFrame->pop();
	}

	if(locale != 0L) {
		ObjectInfo *locInf = globalObjectStack->getObjectInfo(locale);
		if(locInf) {
			ObjectField *field = locInf->getField("<localeid>");
			if(field) localeID = field->getLong();
		}
	}*/

	unsigned long newStr = instantiate();

	ObjectInfo *objInf = globalObjectStack->getObjectInfo(me);
	ObjectInfo *newInf = globalObjectStack->getObjectInfo(newStr);

	if(objInf && newInf) {
		signed long size = 0L;
		unsigned short *myContent = NULL;
		unsigned short *newContent = NULL;

		ObjectField *field = objInf->getField("<length>");
		if(field) size = field->getLong();
		field = objInf->getField("<content>");
		if(field) myContent = (unsigned short *)field->getGeneric();
		newContent = new unsigned short[size];

		for(int i=0; i<size; i++) {
			unsigned short code = myContent[i];
			switch(localeID) {
				case JAVA_LOCALE_GERMAN:
				case JAVA_LOCALE_GERMANY:
					if((code >= 65) && (code <= 90)) code += 32;
					if(code == 142) code = 132;	// Ä
					if(code == 153) code = 148;	// Ö
					if(code == 154) code = 129;	// Ü
					break;

				default:  // Use US as default
					if((code >= 65) && (code <= 90)) code += 32;
					break;
			}
			newContent[i] = code;
		}
		field = newInf->getField("<length>");
		if(field) field->setLong(size);
		field = newInf->getField("<content>");
		if(field) field->setGeneric((char *)newContent);

		callerFrame->push(newStr);
	}
	else {
		if(!newInf)
			return newException("java/lang/OutOfMemoryError", callerFrame);
		else
			return newException("java/lang/NullPointerException", callerFrame);
	}

	return 0L;
}

/* j_toLowerCaseL
 *
 * Like toLowerCase, but with an additional
 * Parameter that defines the Locale!
 */

unsigned long JString::j_toLowerCaseL(Frame *callerFrame) {
	unsigned long locale = callerFrame->pop();
	unsigned long me = callerFrame->pop();
	int localeID = JAVA_LOCALE_US;	// The Default!

	// Get Locale information ...

	if(locale != 0L) {
		ObjectInfo *locInf = globalObjectStack->getObjectInfo(locale);
		if(locInf) {
			ObjectField *field = locInf->getField("<localeid>");
			if(field) localeID = field->getLong();
		}
	}

	unsigned long newStr = instantiate();

	ObjectInfo *objInf = globalObjectStack->getObjectInfo(me);
	ObjectInfo *newInf = globalObjectStack->getObjectInfo(newStr);

	if(objInf && newInf) {
		signed long size = 0L;
		unsigned short *myContent = NULL;
		unsigned short *newContent = NULL;

		ObjectField *field = objInf->getField("<length>");
		if(field) size = field->getLong();
		field = objInf->getField("<content>");
		if(field) myContent = (unsigned short *)field->getGeneric();
		newContent = new unsigned short[size];

		for(int i=0; i<size; i++) {
			unsigned short code = myContent[i];
			switch(localeID) {
				case JAVA_LOCALE_GERMAN:
				case JAVA_LOCALE_GERMANY:
					if((code >= 65) && (code <= 90)) code += 32;
					if(code == 142) code = 132;	// Ä
					if(code == 153) code = 148;	// Ö
					if(code == 154) code = 129;	// Ü
					break;

				default:  // Use US as default
					if((code >= 65) && (code <= 90)) code += 32;
					break;
			}
			newContent[i] = code;
		}
		field = newInf->getField("<length>");
		if(field) field->setLong(size);
		field = newInf->getField("<content>");
		if(field) field->setGeneric((char *)newContent);

		callerFrame->push(newStr);
	}
	else {
		if(!newInf)
			return newException("java/lang/OutOfMemoryError", callerFrame);
		else
			return newException("java/lang/NullPointerException", callerFrame);
	}

	return 0L;
}

/* j_toString
 *
 * This method returns "this"
 */

unsigned long JString::j_toString(Frame *callerFrame) {
	return 0L;
}

/* j_toUpperCase
 *
 * Transforms a String into Upper Case
 */

unsigned long JString::j_toUpperCase(Frame *callerFrame) {
	unsigned long me = callerFrame->pop();
	unsigned long locale = 0L;
	int localeID = JAVA_LOCALE_US;	// The Default!

	// Get Default Locale ... COME BACK !!!!

/*	if(!globalClassStack->hasClass("java/util/Locale"))
		globalClassStack->loadClass("java/util/Locale");

	Java *locCl = globalClassStack->getClass("java/util/Locale");
	if(locCl) {
		unsigned long exc = locCl->runMethod("getDefault()Ljava/util/Locale", callerFrame);
		if(exc != 0L) return exc;

		locale = callerFrame->pop();
	}

	if(locale != 0L) {
		ObjectInfo *locInf = globalObjectStack->getObjectInfo(locale);
		if(locInf) {
			ObjectField *field = locInf->getField("<localeid>");
			if(field) localeID = field->getLong();
		}
	}*/

	unsigned long newStr = instantiate();

	ObjectInfo *objInf = globalObjectStack->getObjectInfo(me);
	ObjectInfo *newInf = globalObjectStack->getObjectInfo(newStr);

	if(objInf && newInf) {
		signed long size = 0L;
		unsigned short *myContent = NULL;
		unsigned short *newContent = NULL;

		ObjectField *field = objInf->getField("<length>");
		if(field) size = field->getLong();
		field = objInf->getField("<content>");
		if(field) myContent = (unsigned short *)field->getGeneric();
		newContent = new unsigned short[size];

		for(int i=0; i<size; i++) {
			unsigned short code = myContent[i];
			switch(localeID) {
				case JAVA_LOCALE_GERMAN:
				case JAVA_LOCALE_GERMANY:
					if((code >= 97) && (code <= 123)) code -= 32;
					if(code == 132) code = 142;	// ä
					if(code == 148) code = 153;	// ö
					if(code == 129) code = 154;	// ü
					break;

				default:  // Use US as default
					if((code >= 97) && (code <= 123)) code -= 32;
					break;
			}
			newContent[i] = code;
		}
		field = newInf->getField("<length>");
		if(field) field->setLong(size);
		field = newInf->getField("<content>");
		if(field) field->setGeneric((char *)newContent);

		callerFrame->push(newStr);
	}
	else {
		if(!newInf)
			return newException("java/lang/OutOfMemoryError", callerFrame);
		else
			return newException("java/lang/NullPointerException", callerFrame);
	}

	return 0L;
}

/* j_toUpperCaseL
 *
 * As above, but with an additional parameter
 * defining the Locale
 */

unsigned long JString::j_toUpperCaseL(Frame *callerFrame) {
	unsigned long locale = callerFrame->pop();
	unsigned long me = callerFrame->pop();
	int localeID = JAVA_LOCALE_US;	// The Default!

	// Get Locale-Information ...

	if(locale != 0L) {
		ObjectInfo *locInf = globalObjectStack->getObjectInfo(locale);
		if(locInf) {
			ObjectField *field = locInf->getField("<localeid>");
			if(field) localeID = field->getLong();
		}
	}

	unsigned long newStr = instantiate();

	ObjectInfo *objInf = globalObjectStack->getObjectInfo(me);
	ObjectInfo *newInf = globalObjectStack->getObjectInfo(newStr);

	if(objInf && newInf) {
		signed long size = 0L;
		unsigned short *myContent = NULL;
		unsigned short *newContent = NULL;

		ObjectField *field = objInf->getField("<length>");
		if(field) size = field->getLong();
		field = objInf->getField("<content>");
		if(field) myContent = (unsigned short *)field->getGeneric();
		newContent = new unsigned short[size];

		for(int i=0; i<size; i++) {
			unsigned short code = myContent[i];
			switch(localeID) {
				case JAVA_LOCALE_GERMAN:
				case JAVA_LOCALE_GERMANY:
					if((code >= 97) && (code <= 123)) code -= 32;
					if(code == 132) code = 142;	// ä
					if(code == 148) code = 153;	// ö
					if(code == 129) code = 154;	// ü
					break;

				default:  // Use US as default
					if((code >= 97) && (code <= 123)) code -= 32;
					break;
			}
			newContent[i] = code;
		}
		field = newInf->getField("<length>");
		if(field) field->setLong(size);
		field = newInf->getField("<content>");
		if(field) field->setGeneric((char *)newContent);

		callerFrame->push(newStr);
	}
	else {
		if(!newInf)
			return newException("java/lang/OutOfMemoryError", callerFrame);
		else
			return newException("java/lang/NullPointerException", callerFrame);
	}

	return 0L;
}

unsigned long JString::j_trim(Frame *callerFrame) {
	unsigned long me = callerFrame->pop();
	unsigned long newStr = instantiate();

	ObjectInfo *objInf = globalObjectStack->getObjectInfo(me);
	ObjectInfo *newInf = globalObjectStack->getObjectInfo(newStr);

	if(objInf && newInf) {
		unsigned long mySize = 0L;
		unsigned short *myContent = NULL;
		ObjectField *field = objInf->getField("<length>");
		if(field) mySize = field->getLong();
		field = objInf->getField("<content>");
		if(field) myContent = (unsigned short *)field->getGeneric();
		field = newInf->getField("<length>");
		unsigned short *newContent = NULL;

		signed long start = 0L;
		while((start < mySize) && (myContent[start] < 33)) start++;
		signed long end = mySize-1;
		while((end >= 0L) && (myContent[end] < 33)) end--;

		if(start > end) {
			if(field) field->setLong(0L);
		}
		else {
			newContent = new unsigned short[end-start+1];
			if(field) field->setLong(end-start+1);
			field = newInf->getField("<content>");
			for(int i=start; i<=end; i++)
				newContent[i-start] = myContent[i];
			if(field) field->setGeneric((char *)newContent);
		}

		callerFrame->push(newStr);
		return 0L;
	}
	else {
		if(!newInf)
			return newException("java/lang/OutOfMemoryError", callerFrame);
		return newException("java/lang/NullPointerException", callerFrame);
	}
}

/* j_valueOfZ
 *
 * Turns a boolean into a String
 */

unsigned long JString::j_valueOfZ(Frame *callerFrame) {
	unsigned long boolVal = callerFrame->pop();
	unsigned long newStr = instantiate();

	if(boolVal)
		initStringFromCString(newStr, "true");
	else
		initStringFromCString(newStr, "false");

	callerFrame->push(newStr);
	return 0L;
}

/* j_valueOfC
 *
 * Turns a CHAR into a STRING
 */

unsigned long JString::j_valueOfC(Frame *callerFrame) {
	unsigned long charVal = callerFrame->pop();
	unsigned long newStr = instantiate();

	ObjectInfo *objInf = globalObjectStack->getObjectInfo(newStr);

	if(objInf) {
		ObjectField *field = objInf->getField("<length>");
		if(field) field->setLong(1L);
		field = objInf->getField("<content>");
		unsigned short *myContent = new unsigned short[1];

		if(myContent) {
			myContent[0] = charVal & 0xFFFFL;
			if(field) field->setGeneric((char *)myContent);
			callerFrame->push(newStr);
			return 0L;
		}
		else
			return newException("java/lang/OutOfMemoryError", callerFrame);
	}
	else
		return newException("java/lang/OutOfMemoryError", callerFrame);
}

/* j_valueOfAC
 *
 * Turns a char-array into a String
 */

unsigned long JString::j_valueOfAC(Frame *callerFrame) {
	unsigned long arrayRef = callerFrame->pop();
	unsigned long newRef = instantiate();

	callerFrame->push(newRef);
	callerFrame->push(arrayRef);

	unsigned long exc = j_initAC(callerFrame);
	if(exc != 0L) return exc;

	callerFrame->push(newRef);
	return 0L;
}

/* j_valueOfACII
 *
 * Turns a char-array into a String, but with
 * offset and length - info
 */

unsigned long JString::j_valueOfACII(Frame *callerFrame) {
	signed long count = callerFrame->pop();
	signed long offset = callerFrame->pop();
	unsigned long arrayRef = callerFrame->pop();
	unsigned long newRef = instantiate();

	callerFrame->push(newRef);
	callerFrame->push(arrayRef);
	callerFrame->push(offset);
	callerFrame->push(count);

	unsigned long exc = j_initACII(callerFrame);
	if(exc != 0L) return exc;

	callerFrame->push(newRef);
	return 0L;
}

/* j_valueOFD
 *
 * Turns a DOUBLE into a STRING
 */

unsigned long JString::j_valueOfD(Frame *callerFrame) {
	double dbVal = 0.0;
	unsigned long *dbPtr = (unsigned long *)&dbVal;

	dbPtr[1] = callerFrame->pop();
	dbPtr[0] = callerFrame->pop();

	unsigned char *dbStr = new unsigned char[128];

	if(dbStr) {
		Forbid();
		sprintf((char *)dbStr, "%f", (float)dbVal);
		Permit();

		unsigned long newStr = instantiate();
		initStringFromCString(newStr, (char *)dbStr);
		callerFrame->push(newStr);
		delete[] dbStr;
		return 0L;
	}
	else
		return newException("java/lang/OutOfMemoryError", callerFrame);
}

/* j_valueOfF
 *
 * Converts a FLOAT into a STRING
 */

unsigned long JString::j_valueOfF(Frame *callerFrame) {
	float flVal = 0.0;
	unsigned long *flPtr = (unsigned long *)&flVal;

	flPtr[0] = callerFrame->pop();

	unsigned char *flStr = new unsigned char[128];

	if(flStr) {
		Forbid();
		sprintf((char *)flStr, "%f", flVal);
		Permit();

		unsigned long newStr = instantiate();
		initStringFromCString(newStr, (char *)flStr);
		callerFrame->push(newStr);
		delete[] flStr;
		return 0L;
	}
	else
		return newException("java/lang/OutOfMemoryError", callerFrame);
}

/* j_valueOfI
 *
 * Converts an Integer into a String
 */

unsigned long JString::j_valueOfI(Frame *callerFrame) {
	unsigned long iValue = callerFrame->pop();

	unsigned char *iStr = new unsigned char[128];

	if(iStr) {
		Forbid();
		sprintf((char *)iStr, "%i", (int)iValue);
		Permit();

		unsigned long newStr = instantiate();
		initStringFromCString(newStr, (char *)iStr);
		callerFrame->push(newStr);
		delete[] iStr;
		return 0L;
	}
	else
		return newException("java/lang/OutOfMemoryError", callerFrame);
}

/* j_valueOfJ
 *
 * Converts a Double into a String
 */

unsigned long JString::j_valueOfJ(Frame *callerFrame) {
	unsigned long loVal = callerFrame->pop();
	unsigned long hiVal = callerFrame->pop();

	double hlp = hiVal;
	hlp *= 65536.0;
	hlp *= 65536.0;
	hlp += loVal;

	unsigned char *lStr = new unsigned char[128];

	if(lStr) {
		Forbid();
		sprintf((char *)lStr, "%f", (float)hlp);
		Permit();

		unsigned long newStr = instantiate();
		initStringFromCString(newStr, (char *)lStr);
		callerFrame->push(newStr);
		delete[] lStr;
		return 0L;
	}
	else
		return newException("java/lang/OutOfMemoryError", callerFrame);
}

/* j_valueOfL
 *
 * Converts an Object into a String
 */

unsigned long JString::j_valueOfL(Frame *callerFrame) {
	unsigned long objRef = callerFrame->pop();

	ObjectInfo *objInf = globalObjectStack->getObjectInfo(objRef);

	if(!objInf) {
		unsigned long newStr = instantiate();
		initStringFromCString(newStr, "null");
		callerFrame->push(newStr);
	}
	else {
		callerFrame->push(objRef);
		Java *clRef = objInf->getClassHandler();
		unsigned long exc = clRef->runMethod("toString()Ljava/lang/String;", callerFrame);
		if(exc != 0L) return exc;
	}
	return 0L;
}
//>
/*
 * JJJJJ  SSSS TTTTT RRRR  III N   N  GGGG BBBB  U   U FFFFF FFFFF EEEEE RRRR
 *     J S       T   R   R  I  NN  N G     B   B U   U F     F     E     R   R
 *     J  SSS    T   RRRR   I  N N N G GGG BBBB  U   U FFF   FFF   EEE   RRRR
 * J   J     S   T   R   R  I  N  NN G   G B   B U   U F     F     E     R   R
 *  JJJ  SSSS    T   R   R III N   N  GGGG BBBB   UUU  F     F     EEEEE R   R
 */
//<


//>
/*
 * JJJJJ  CCCC L      AAA   SSSS  SSSS
 *     J C     L     A   A S     S
 *     J C     L     AAAAA  SSS   SSS
 * J   J C     L     A   A     S     S
 *  JJJ   CCCC LLLLL A   A SSSS  SSSS
 */
//<
JClass::JClass() : Java() {
	JavaStream *myStream = new JavaFileStream("java/lang/Class.class");
	load(myStream);
	delete myStream;
}

JClass::~JClass() {
	// Do nothing (yet)
}

unsigned long JClass::runMethod(char *methodName, Frame *callerFrame) {
	if(!(status & JAVA_STATUS_INITIALIZED)) initialize();
#ifdef JDEBUG
	if(debug) {
		Forbid();
		printf("Running JClass::%s\n", methodName);
		Permit();
	}
#endif
	if(!strcmp(methodName, "<clinit>()V")) return j_clinit(callerFrame);
	if(!strcmp(methodName, "forName(Ljava/lang/String;)Ljava/lang/Class;")) return j_forNameL(callerFrame);
	if(!strcmp(methodName, "forName(Ljava/lang/String;ZLjava/lang/ClassLoader;)Ljava/lang/Class;")) return j_forNameLZL(callerFrame);
	if(!strcmp(methodName, "getClasses()[Ljava/lang/Class;")) return j_getClasses(callerFrame);
	if(!strcmp(methodName, "getClassLoader()Ljava/lang/ClassLoader;")) return j_getClassLoader(callerFrame);
	if(!strcmp(methodName, "getComponentType()Ljava/lang/Class;")) return j_getComponentType(callerFrame);
	if(!strcmp(methodName, "getConstructor([Ljava/lang/Class;)Ljava/lang/reflect/Constructor;")) return j_getConstructorAL(callerFrame);
	if(!strcmp(methodName, "getConstructors()[Ljava/lang/reflect/Constructor;")) return j_getConstructors(callerFrame);
	if(!strcmp(methodName, "getDeclaredClasses()[Ljava/lang/Class;")) return j_getDeclaredClasses(callerFrame);
	if(!strcmp(methodName, "getDeclaredConstructor([Ljava/lang/Class;)Ljava/lang/reflect/Constructor;")) return j_getDeclaredConstructorAL(callerFrame);
	if(!strcmp(methodName, "getDeclaredConstructors()[Ljava/lang/reflect/Constructor;")) return j_getDeclaredConstructors(callerFrame);
	if(!strcmp(methodName, "getDeclaredField(Ljava/lang/String;)Ljava/lang/reflect/Field;")) return j_getDeclaredFieldL(callerFrame);
	if(!strcmp(methodName, "getDeclaredFields()[Ljava/lang/reflect/Field;")) return j_getDeclaredFields(callerFrame);
	if(!strcmp(methodName, "getDeclaredMethod(Ljava/lang/String;[Ljava/lang/Class;)Ljava/lang/reflect/Method;")) return j_getDeclaredMethodLAL(callerFrame);
	if(!strcmp(methodName, "getDeclaredMethods()[Ljava/lang/reflect/Method;")) return j_getDeclaredMethods(callerFrame);
	if(!strcmp(methodName, "getDeclaringClass()Ljava/lang/Class;")) return j_getDeclaringClass(callerFrame);
	if(!strcmp(methodName, "getField(Ljava/lang/String;)Ljava/lang/reflect/Field;")) return j_getFieldL(callerFrame);
	if(!strcmp(methodName, "getFields()[Ljava/lang/reflect/Field;")) return j_getFields(callerFrame);
	if(!strcmp(methodName, "getInterfaces()[Ljava/lang/Class;")) return j_getInterfaces(callerFrame);
	if(!strcmp(methodName, "getMethod(Ljava/lang/String;[Ljava/lang/Class;)Ljava/lang/reflect/Method;")) return j_getMethodLAL(callerFrame);
	if(!strcmp(methodName, "getMethods()[Ljava/lang/reflect/Method;")) return j_getMethods(callerFrame);
	if(!strcmp(methodName, "getModifiers()I")) return j_getModifiers(callerFrame);
	if(!strcmp(methodName, "getName()Ljava/lang/String;")) return j_getName(callerFrame);
	if(!strcmp(methodName, "getPackage()Ljava/lang/Package;")) return j_getPackage(callerFrame);
	if(!strcmp(methodName, "getPrimitiveClass(Ljava/lang/String;)Ljava/lang/Class;")) return j_getPrimitiveClass(callerFrame);
	if(!strcmp(methodName, "getProtectionDomain()Ljava/security/ProtectionDomain;")) return j_getProtectionDomain(callerFrame);
	if(!strcmp(methodName, "getResource(Ljava/lang/String;)Ljava/net/URL;")) return j_getResourceL(callerFrame);
	if(!strcmp(methodName, "getResourceAsStream(Ljava/lanf/String;)Ljava/io/InputStream;")) return j_getResourceAsStreamL(callerFrame);
	if(!strcmp(methodName, "getSigners()[Ljava/lang/Object;")) return j_getSigners(callerFrame);
	if(!strcmp(methodName, "getSuperclass()Ljava/lang/Class;")) return j_getSuperclass(callerFrame);
	if(!strcmp(methodName, "isArray()Z")) return j_isArray(callerFrame);
	if(!strcmp(methodName, "isAssignableFrom(Ljava/lang/Class;)Z")) return j_isAssignableFromL(callerFrame);
	if(!strcmp(methodName, "isInstance(Ljava/lang/Object;)Z")) return j_isInstanceL(callerFrame);
	if(!strcmp(methodName, "isInterface()Z")) return j_isInterface(callerFrame);
	if(!strcmp(methodName, "isPrimitive()Z")) return j_isPrimitive(callerFrame);
	if(!strcmp(methodName, "newInstance()Ljava/lang/Object;")) return j_newInstance(callerFrame);
	if(!strcmp(methodName, "toString()Ljava/lang/String;")) return j_toString(callerFrame);
	return Java::runMethod(methodName, callerFrame);
}

/* j_clinit
 *
 * Necessary for the VM to run
 */

unsigned long JClass::j_clinit(Frame *callerFrame) {
	return 0L;
}

/* j_forNameL
 *
 * Loads a Class with the given name.
 */

unsigned long JClass::j_forNameL(Frame *callerFrame) {
	unsigned long clName = callerFrame->pop();

	// COME BACK !!!!

	callerFrame->push(0xFF000000L);
	return 0L;
}

/* j_forNameLZL
 *
 * Loads a class with given name, loader and
 * initialize-flag.
 */

unsigned long JClass::j_forNameLZL(Frame *callerFrame) {
	unsigned long loader = callerFrame->pop();
	unsigned long init   = callerFrame->pop();
	unsigned long clName = callerFrame->pop();

	// COME BACK !!!!

	callerFrame->push(0xFF000000L);
	return 0L;
}

/* j_getClasses
 *
 * Returns an array containing Class Objects
 * representing all the public classes and
 * interfaces that are members of the class
 * represented by this Class Object....
 */

unsigned long JClass::j_getClasses(Frame *callerFrame) {
	unsigned long me = callerFrame->pop();

	// COME BACK !!!!

	callerFrame->push(0xFF000000L);
	return 0L;
}

/* j_getClassLoader
 *
 * Returns the Class-Loader
 */

unsigned long JClass::j_getClassLoader(Frame *callerFrame) {
	unsigned long me = callerFrame->pop();

	// COME BACK !!!! Also, the Java.cpp must
	// be changed to store the REF in
	// <classloader> instead of a String !!!

	callerFrame->push(0xFF000000L);
	return 0L;
}

/* j_getComponentType
 *
 * Returns the Class representing the component
 * type of an array.
 */

unsigned long JClass::j_getComponentType(Frame *callerFrame) {
	unsigned long me = callerFrame->pop();

	// COME BACK !!!!

	callerFrame->push(0xFF000000L);
	return 0L;
}

/* j_getConstructorAL
 *
 * Returns a Constructor that reflects the
 * specified Constructor of the class.
 */

unsigned long JClass::j_getConstructorAL(Frame *callerFrame) {
	unsigned long paramTypes = callerFrame->pop();
	unsigned long me = callerFrame->pop();

	// COME BACK !!!!

	callerFrame->push(0xFF000000L);
	return 0L;
}

/* j_getConstructos
 *
 * Returns an array containing all public
 * Constructors
 */

unsigned long JClass::j_getConstructors(Frame *callerFrame) {
	unsigned long me = callerFrame->pop();

	// COME BACK !!!!

	callerFrame->push(0xFF000000L);
	return 0L;
}

/* j_getDeclaredClasses
 *
 * Returns an array of Class-Objects reflecting
 * all the clases and interfaces declared as
 * members of this class.
 */

unsigned long JClass::j_getDeclaredClasses(Frame *callerFrame) {
	unsigned long me = callerFrame->pop();

	// COME BACK !!!!

	callerFrame->push(0xFF000000L);
	return 0L;
}

/* j_getDeclaredConstructorAL
 *
 * Returns a Constructor that reflects the
 * specified constructor of this class.
 */

unsigned long JClass::j_getDeclaredConstructorAL(Frame *callerFrame) {
	unsigned long paramTypes = callerFrame->pop();
	unsigned long me = callerFrame->pop();

	// COME BACK !!!!

	callerFrame->push(0xFF000000L);
	return 0L;
}

/* j_getDeclaredConstructors
 *
 * Returns all Constructors of this class
 * in an array.
 */

unsigned long JClass::j_getDeclaredConstructors(Frame *callerFrame) {
	unsigned long me = callerFrame->pop();

	// COME BACK !!!!

	callerFrame->push(0xFF000000L);
	return 0L;
}

/* j_getDeclaredFieldL
 *
 * Returns a Field
 */

unsigned long JClass::j_getDeclaredFieldL(Frame *callerFrame) {
	unsigned long field = callerFrame->pop();
	unsigned long me = callerFrame->pop();

	// COME BACK !!!!

	callerFrame->push(0xFF000000L);
	return 0L;
}

/* j_getDeclaredFields
 *
 * Returns All Fields
 */

unsigned long JClass::j_getDeclaredFields(Frame *callerFrame) {
	unsigned long me = callerFrame->pop();

	// COME BACK !!!!

	callerFrame->push(0xFF000000L);
	return 0L;
}

/* j_getDeclaredMethodLAL
 *
 * Returns a Method
 */

unsigned long JClass::j_getDeclaredMethodLAL(Frame *callerFrame) {
	unsigned long paramTypes = callerFrame->pop();
	unsigned long name = callerFrame->pop();
	unsigned long me = callerFrame->pop();

	// COME BACK !!!!

	callerFrame->push(0xFF000000L);
	return 0L;
}

/* j_getDeclaredMethods
 *
 * Returns an array containing all Methods
 * of this class.
 */

unsigned long JClass::j_getDeclaredMethods(Frame *callerFrame) {
	unsigned long me = callerFrame->pop();

	// COME BACK !!!!

	callerFrame->push(0xFF000000L);
	return 0L;
}

/* j_getDeclaringClass
 *
 * This is used for nested classes
 */

unsigned long JClass::j_getDeclaringClass(Frame *callerFrame) {
	unsigned long me = callerFrame->pop();

	// COME BACK !!!!

	callerFrame->push(0xFF000000L);
	return 0L;
}

/* j_getFieldL
 *
 * Returns the public field with a given name
 */

unsigned long JClass::j_getFieldL(Frame *callerFrame) {
	unsigned long field = callerFrame->pop();
	unsigned long me = callerFrame->pop();

	// COME BACK !!!!

	callerFrame->push(0xFF000000L);
	return 0L;
}

/* j_getFields
 *
 * Returns an array containing all public
 * fields of this class.
 */

unsigned long JClass::j_getFields(Frame *callerFrame) {
	unsigned long me = callerFrame->pop();

	// COME BACK !!!!

	callerFrame->push(0xFF000000L);
	return 0L;
}

/* j_getInterfaces
 *
 * Returns an array containing all implemented
 * Interfaces of this Class.
 */

unsigned long JClass::j_getInterfaces(Frame *callerFrame) {
	unsigned long me = callerFrame->pop();

	// COME BACK !!!!

	callerFrame->push(0xFF000000L);
	return 0L;
}

/* j_getMethodLAL
 *
 * Returns a public Method with given name and
 * Parameters.
 */

unsigned long JClass::j_getMethodLAL(Frame *callerFrame) {
	unsigned long paramTypes = callerFrame->pop();
	unsigned long me = callerFrame->pop();

	// COME BACK !!!!

	callerFrame->push(0xFF000000L);
	return 0L;
}

/* j_getMethods
 *
 * Returns an array with all public methods.
 */

unsigned long JClass::j_getMethods(Frame *callerFrame) {
	unsigned long me = callerFrame->pop();

	// COME BACK !!!!

	callerFrame->push(0xFF000000L);
	return 0L;
}

/* j_getModifiers
 *
 * Returns the modifiers as an Integer
 */

unsigned long JClass::j_getModifiers(Frame *callerFrame) {
	unsigned long me = callerFrame->pop();

	// COME BACK !!!!

	callerFrame->push(0L);
	return 0L;
}

/* j_getName
 *
 * Returns the Class-Name
 */

unsigned long JClass::j_getName(Frame *callerFrame) {
	unsigned long me = callerFrame->pop();

	// COME BACK !!!!

	callerFrame->push(0xFF000000L);
	return 0L;
}

/* j_getPackage
 *
 * Returns the Package-Name
 */

unsigned long JClass::j_getPackage(Frame *callerFrame) {
	unsigned long me = callerFrame->pop();

	// COME BACK !!!!

	callerFrame->push(0xFF000000L);
	return 0L;
}

/* j_getPrimitiveClass
 *
 * Somehow this method exists without being
 * documented :-(
 * Fuck Sun !!!!
 */

unsigned long JClass::j_getPrimitiveClass(Frame *callerFrame) {
	unsigned long me = callerFrame->pop();

	// COME BACK !!!!

	callerFrame->push(0xFF000000L);
	return 0L;
}

/* j_getProtectionDomain
 *
 * Returns the Protection-Domain of this Class.
 */

unsigned long JClass::j_getProtectionDomain(Frame *callerFrame) {
	unsigned long me = callerFrame->pop();

	// COME BACK !!!!

	callerFrame->push(0xFF000000L);
	return 0L;
}

/* j_getResourceL
 *
 * Returns the URL of a Resource using the same
 * Loading-Mechanism as used for this class!
 */

unsigned long JClass::j_getResourceL(Frame *callerFrame) {
	unsigned long resName = callerFrame->pop();
	unsigned long me = callerFrame->pop();

	// COME BACK !!!!

	callerFrame->push(0xFF000000L);
	return 0L;
}

/* j_getResourceAsStreamL
 *
 * Returns the Resource as InputStream.
 */

unsigned long JClass::j_getResourceAsStreamL(Frame *callerFrame) {
	unsigned long resName = callerFrame->pop();
	unsigned long me = callerFrame->pop();

	// COME BACK !!!!

	callerFrame->push(0xFF000000L);
	return 0L;
}

/* j_getSigners
 *
 * Gets the Signers of this class . (???)
 */

unsigned long JClass::j_getSigners(Frame *callerFrame) {
	unsigned long me = callerFrame->pop();

	// COME BACK !!!!

	callerFrame->push(0xFF000000L);
	return 0L;
}

/* j_getSuperclass
 *
 * Returns the Class's superclass.
 */

unsigned long JClass::j_getSuperclass(Frame *callerFrame) {
	unsigned long me = callerFrame->pop();

	// COME BACK !!!!

	callerFrame->push(0xFF000000L);
	return 0L;
}

/* j_isArray
 *
 * Returns true, if the represented class is an
 * array.
 */

unsigned long JClass::j_isArray(Frame *callerFrame) {
	unsigned long me = callerFrame->pop();

	// COME BACK !!!!

	callerFrame->push(0L);
	return 0L;
}

/* j_isAssignableFromL
 *
 * Returns true, if the given (other) Class can
 * be casted into This Class.
 */

unsigned long JClass::j_isAssignableFromL(Frame *callerFrame) {
	unsigned long otherObj = callerFrame->pop();
	unsigned long me = callerFrame->pop();

	// COME BACK !!!!

	callerFrame->push(0L);
	return 0L;
}

/* j_isInstanceL
 *
 * Returns true, if the given Object is an
 * instance of this class.
 */

unsigned long JClass::j_isInstanceL(Frame *callerFrame) {
	unsigned long objRef = callerFrame->pop();
	unsigned long me = callerFrame->pop();

	// COME BACK !!!!

	callerFrame->push(0L);
	return 0L;
}

/* j_isInterface
 *
 * Returns true, if this class is an interface
 */

unsigned long JClass::j_isInterface(Frame *callerFrame) {
	unsigned long me = callerFrame->pop();

	// COME BACK !!!!

	callerFrame->push(0L);
	return 0L;
}

/* j_isPrimitive
 *
 * Returns true, if this "Class" is a primitive
 * Data Type.
 */

unsigned long JClass::j_isPrimitive(Frame *callerFrame) {
	unsigned long me = callerFrame->pop();

	// COME BACK !!!!

	callerFrame->push(0L);
	return 0L;
}

/* j_newInstance
 *
 * Creates a new Instance of the Class
 */

unsigned long JClass::j_newInstance(Frame *callerFrame) {
	unsigned long me = callerFrame->pop();

	// COME BACK !!!!

	callerFrame->push(0xFF000000L);
	return 0L;
}

/* j_toString
 *
 * Converts the Object to a String
 */

unsigned long JClass::j_toString(Frame *callerFrame) {
	unsigned long me = callerFrame->pop();

	// COME BACK !!!!

	callerFrame->push(0xFF000000L);
	return 0L;
}
//>
/*
 * JJJJJ  CCCC  OOO  M   M PPPP  III L     EEEEE RRRR
 *     J C     O   O MM MM P   P  I  L     E     R   R
 *     J C     O   O M M M PPPP   I  L     EEE   RRRR
 * J   J C     O   O M   M P      I  L     E     R   R
 *  JJJ   CCCC  OOO  M   M P     III LLLLL EEEEE R   R
 */
//<

JCompiler::JCompiler() {
	JavaStream *myStream = new JavaFileStream("java/lang/Compiler.class");
	load(myStream);
	delete myStream;
}

JCompiler::~JCompiler() {
	// Do nothing
}

unsigned long JCompiler::runMethod(char *methodName, Frame *callerFrame) {
	if(!(status & JAVA_STATUS_INITIALIZED)) initialize();
#ifdef JDEBUG
	if(debug) {
		Forbid();
		printf("Running JCompiler::%s\n", methodName);
		Permit();
	}
#endif
	if(!strcmp(methodName, "<clinit>()V")) return j_clinit(callerFrame);
	if(!strcmp(methodName, "command(Ljava/lang/Object;)Ljava/lang/Object;")) return j_commandL(callerFrame);
	if(!strcmp(methodName, "compileClass(Ljava/lang/Class;)Z")) return j_compileClassL(callerFrame);
	if(!strcmp(methodName, "compileClasses(Ljava/lang/String;)Z")) return j_compileClassesL(callerFrame);
	if(!strcmp(methodName, "disable()V")) return j_disable(callerFrame);
	if(!strcmp(methodName, "enable()V")) return j_enable(callerFrame);
	return Java::runMethod(methodName, callerFrame);
}

/* j_clinit
 *
 * Initializes the class
 */

unsigned long JCompiler::j_clinit(Frame *callerFrame) {
	return 0L;
}

/* j_commandL
 *
 * Examines the argument type and its fields and
 * perform some documented operation ...
 */

unsigned long JCompiler::j_commandL(Frame *callerFrame) {
	unsigned long obj = callerFrame->pop();
	// return NULL, if no compiler available!
	callerFrame->push(0xFF000000L);
	return 0L;
}

/* j_compileClassL
 *
 * Compile the specified class
 */

unsigned long JCompiler::j_compileClassL(Frame *callerFrame) {
	unsigned long cl = callerFrame->pop();
	// Return <false>, if no compiler available!
	callerFrame->push(0L);
	return 0L;
}

/* j_compileClassesL
 *
 * Compiles all classes whose name matches the
 * specified String
 */

unsigned long JCompiler::j_compileClassesL(Frame *callerFrame) {
	unsigned long str = callerFrame->pop();
	// Return <false>, if no compiler available!
	callerFrame->push(0L);
	return 0L;
}

/* j_disable
 *
 * Cause compiler the cease operation
 */

unsigned long JCompiler::j_disable(Frame *callerFrame) {
	// Do nothing ...
	return 0L;
}

/* j_enable
 *
 * Causes the compiler to resume operation
 */

unsigned long JCompiler::j_enable(Frame *callerFrame) {
	// Do nothing ...
	return 0L;
}

//>
/*
 * JJJJJ M   M  AAA  TTTTT H   H
 *     J MM MM A   A   T   H   H
 *     J M M M AAAAA   T   HHHHH
 * J   J M   M A   A   T   H   H
 *  JJJ  M   M A   A   T   H   H
 */
//<
JMath::JMath() {
#ifdef JDEBUG
	if(debug) {
		Forbid();
		printf("In the MATH-Constructor !!!!\n");
		Permit();
	}
#endif
	JavaStream *myStream = new JavaFileStream("java/lang/Math.class");
	load(myStream);
	delete myStream;
}

JMath::JMath(int noLoad) : Java() {
	// Do nothing!!
}


JMath::~JMath() {
	// Do nothing (yet)
}

unsigned long JMath::runMethod(char *methodName, Frame *callerFrame) {
	if(!(status & JAVA_STATUS_INITIALIZED)) initialize();
#ifdef JDEBUG
	if(debug) {
		Forbid();
		printf("Running JMath::%s\n", methodName);
		Permit();
	}
#endif
	if(!strcmp(methodName, "<clinit>()V")) return j_clinit(callerFrame);
	if(!strcmp(methodName, "abs(D)D")) return j_absD(callerFrame);
	if(!strcmp(methodName, "abs(F)F")) return j_absF(callerFrame);
	if(!strcmp(methodName, "abs(I)I")) return j_absI(callerFrame);
	if(!strcmp(methodName, "abs(J)J")) return j_absJ(callerFrame);
	if(!strcmp(methodName, "acos(D)D")) return j_acosD(callerFrame);
	if(!strcmp(methodName, "asin(D)D")) return j_asinD(callerFrame);
	if(!strcmp(methodName, "atan(D)D")) return j_atanD(callerFrame);
	if(!strcmp(methodName, "atan2(DD)D")) return j_atan2DD(callerFrame);
	if(!strcmp(methodName, "ceil(D)D")) return j_ceilD(callerFrame);
	if(!strcmp(methodName, "cos(D)D")) return j_cosD(callerFrame);
	if(!strcmp(methodName, "exp(D)D")) return j_expD(callerFrame);
	if(!strcmp(methodName, "floor(D)D")) return j_floorD(callerFrame);
	if(!strcmp(methodName, "IEEEremainder(DD)D")) return j_IEEEremainderDD(callerFrame);
	if(!strcmp(methodName, "log(D)D")) return j_logD(callerFrame);
	if(!strcmp(methodName, "max(DD)D")) return j_maxDD(callerFrame);
	if(!strcmp(methodName, "max(FF)F")) return j_maxFF(callerFrame);
	if(!strcmp(methodName, "max(II)I")) return j_maxII(callerFrame);
	if(!strcmp(methodName, "max(JJ)J")) return j_maxJJ(callerFrame);
	if(!strcmp(methodName, "min(DD)D")) return j_minDD(callerFrame);
	if(!strcmp(methodName, "min(FF)F")) return j_minFF(callerFrame);
	if(!strcmp(methodName, "min(II)I")) return j_minII(callerFrame);
	if(!strcmp(methodName, "min(JJ)J")) return j_minJJ(callerFrame);
	if(!strcmp(methodName, "pow(DD)D")) return j_powDD(callerFrame);
	if(!strcmp(methodName, "random()D")) return j_random(callerFrame);
	if(!strcmp(methodName, "rint(D)D")) return j_rintD(callerFrame);
	if(!strcmp(methodName, "round(D)J")) return j_roundD(callerFrame);
	if(!strcmp(methodName, "round(F)I")) return j_roundF(callerFrame);
	if(!strcmp(methodName, "sin(D)D")) return j_sinD(callerFrame);
	if(!strcmp(methodName, "sqrt(D)D")) return j_sqrtD(callerFrame);
	if(!strcmp(methodName, "tan(D)D")) return j_tanD(callerFrame);
	if(!strcmp(methodName, "toDegrees(D)D")) return j_toDegreesD(callerFrame);
	if(!strcmp(methodName, "toRadians(D)D")) return j_toRadiansD(callerFrame);
	return Java::runMethod(methodName, callerFrame);
}

/* clinit
 *
 * initializes the class
 */

unsigned long JMath::j_clinit(Frame *callerFrame) {
	ObjectInfo *objInf = globalObjectStack->getObjectInfo(classHashRef);
	if(objInf) {
		double dbVal = 2.71828182844;
		unsigned long *dbPtr = (unsigned long *)&dbVal;
		ObjectField *field = objInf->getField("E");
		if(field) field->setQWord(dbPtr[0], dbPtr[1]);
		dbVal = PI;
		field = objInf->getField("PI");
		if(field) field->setQWord(dbPtr[0], dbPtr[1]);
		return 0L;
	}
	else
		return newException("java/lang/ExceptionInInitializerError", callerFrame);
}

/* j_absD
 *
 * Calculates Absolute value of a double
 */

unsigned long JMath::j_absD(Frame *callerFrame) {
	double dbVal = 0.0;
	unsigned long *dbPtr = (unsigned long *)&dbVal;

	dbPtr[1] = callerFrame->pop();
	dbPtr[0] = callerFrame->pop();

	dbVal = fabs(dbVal);

	callerFrame->push(dbPtr[0]);
	callerFrame->push(dbPtr[1]);
	return 0L;
}

/* j_absF
 *
 * Calculates Absolute value of a float
 */

unsigned long JMath::j_absF(Frame *callerFrame) {
	float flVal = 0.0;
	unsigned long *flPtr = (unsigned long *)&flVal;

	flPtr[0] = callerFrame->pop();

	flVal = fabs(flVal);

	callerFrame->push(flPtr[0]);
	return 0L;
}

/* j_absI
 *
 * Calculates Absolute value of an Integer
 */

unsigned long JMath::j_absI(Frame *callerFrame) {
	signed long intVal = callerFrame->pop();
	callerFrame->push(abs(intVal));
	return 0L;
}

/* j_absJ
 *
 * Calculates Absolute value of a Long
 */

unsigned long JMath::j_absJ(Frame *callerFrame) {
	unsigned long loVal = callerFrame->pop();
	unsigned long hiVal = callerFrame->pop();

	if(hiVal & 0x80000000L) {
		loVal ^= 0xFFFFFFFFL;
		hiVal ^= 0xFFFFFFFFL;
		loVal++;
		if(loVal == 0L) hiVal++;
	}

	callerFrame->push(hiVal);
	callerFrame->push(loVal);
	return 0L;
}

/* j_acosD
 *
 * Calculates arc cosinus of a double
 */

unsigned long JMath::j_acosD(Frame *callerFrame) {
	double dbVal = 0.0;
	unsigned long *dbPtr = (unsigned long *)&dbVal;

	dbPtr[1] = callerFrame->pop();
	dbPtr[0] = callerFrame->pop();

	dbVal = acos(dbVal);

	callerFrame->push(dbPtr[0]);
	callerFrame->push(dbPtr[1]);
	return 0L;
}

/* j_asinD
 *
 * Calculates arc sinus of a double
 */

unsigned long JMath::j_asinD(Frame *callerFrame) {
	double dbVal = 0.0;
	unsigned long *dbPtr = (unsigned long *)&dbVal;

	dbPtr[1] = callerFrame->pop();
	dbPtr[0] = callerFrame->pop();

	dbVal = asin(dbVal);

	callerFrame->push(dbPtr[0]);
	callerFrame->push(dbPtr[1]);
	return 0L;
}

/* j_atanD
 *
 * Calculates arc tangens of a double
 */

unsigned long JMath::j_atanD(Frame *callerFrame) {
	double dbVal = 0.0;
	unsigned long *dbPtr = (unsigned long *)&dbVal;

	dbPtr[1] = callerFrame->pop();
	dbPtr[0] = callerFrame->pop();

	dbVal = atan(dbVal);

	callerFrame->push(dbPtr[0]);
	callerFrame->push(dbPtr[1]);
	return 0L;
}

/* j_atan2DD
 *
 * Converts rectangular coordinates to polar (r, theta)
 */

unsigned long JMath::j_atan2DD(Frame *callerFrame) {
	double dbVal1 = 0.0;
	double dbVal2 = 0.0;
	unsigned long *dbPtr1 = (unsigned long *)&dbVal1;
	unsigned long *dbPtr2 = (unsigned long *)&dbVal2;

	dbPtr2[1] = callerFrame->pop();
	dbPtr2[0] = callerFrame->pop();
	dbPtr1[1] = callerFrame->pop();
	dbPtr1[0] = callerFrame->pop();

	dbVal1 = atan(dbVal1 / dbVal2);

	callerFrame->push(dbPtr1[0]);
	callerFrame->push(dbPtr1[1]);
	return 0L;
}

/* j_ceilD
 *
 * Returns the ceil of a double
 */

unsigned long JMath::j_ceilD(Frame *callerFrame) {
	double dbVal = 0.0;
	unsigned long *dbPtr = (unsigned long *)&dbVal;

	dbPtr[1] = callerFrame->pop();
	dbPtr[0] = callerFrame->pop();

	dbVal = ceil(dbVal);

	callerFrame->push(dbPtr[0]);
	callerFrame->push(dbPtr[1]);
	return 0L;
}

/* j_cosD
 *
 * Returns the cosinus of a double
 */

unsigned long JMath::j_cosD(Frame *callerFrame) {
	double dbVal = 0.0;
	unsigned long *dbPtr = (unsigned long *)&dbVal;

	dbPtr[1] = callerFrame->pop();
	dbPtr[0] = callerFrame->pop();

	dbVal = cos(dbVal);

	callerFrame->push(dbPtr[0]);
	callerFrame->push(dbPtr[1]);
	return 0L;
}

/* j_expD
 *
 * Returns the exp (e ^ x) of a double
 */

unsigned long JMath::j_expD(Frame *callerFrame) {
	double dbVal = 0.0;
	unsigned long *dbPtr = (unsigned long *)&dbVal;

	dbPtr[1] = callerFrame->pop();
	dbPtr[0] = callerFrame->pop();

	dbVal = exp(dbVal);

	callerFrame->push(dbPtr[0]);
	callerFrame->push(dbPtr[1]);
	return 0L;
}

/* j_floorD
 *
 * Returns the floor of a double
 */

unsigned long JMath::j_floorD(Frame *callerFrame) {
	double dbVal = 0.0;
	unsigned long *dbPtr = (unsigned long *)&dbVal;

	dbPtr[1] = callerFrame->pop();
	dbPtr[0] = callerFrame->pop();

	dbVal = floor(dbVal);

	callerFrame->push(dbPtr[0]);
	callerFrame->push(dbPtr[1]);
	return 0L;
}

/* j_IEEEremainderDD
 *
 * Returns the IEEE-compliant remainder of two
 * doubles
 */

unsigned long JMath::j_IEEEremainderDD(Frame *callerFrame) {
	double dbVal1 = 0.0;
	double dbVal2 = 0.0;
	unsigned long *dbPtr1 = (unsigned long *)&dbVal1;
	unsigned long *dbPtr2 = (unsigned long *)&dbVal2;

	dbPtr2[1] = callerFrame->pop();
	dbPtr2[0] = callerFrame->pop();
	dbPtr1[1] = callerFrame->pop();
	dbPtr1[0] = callerFrame->pop();

	dbVal1 = fmod(dbVal1, dbVal2);

	callerFrame->push(dbPtr1[0]);
	callerFrame->push(dbPtr1[1]);
	return 0L;
}

/* j_logD
 *
 * Calculates the natural log of a double
 */

unsigned long JMath::j_logD(Frame *callerFrame) {
	double dbVal = 0.0;
	unsigned long *dbPtr = (unsigned long *)&dbVal;

	dbPtr[1] = callerFrame->pop();
	dbPtr[0] = callerFrame->pop();

	dbVal = log(dbVal);

	callerFrame->push(dbPtr[0]);
	callerFrame->push(dbPtr[1]);
	return 0L;
}

/* j_maxDD
 *
 * returns the max of two doubles
 */

unsigned long JMath::j_maxDD(Frame *callerFrame) {
	double dbVal1 = 0.0;
	double dbVal2 = 0.0;
	unsigned long *dbPtr1 = (unsigned long *)&dbVal1;
	unsigned long *dbPtr2 = (unsigned long *)&dbVal2;

	dbPtr2[1] = callerFrame->pop();
	dbPtr2[0] = callerFrame->pop();
	dbPtr1[1] = callerFrame->pop();
	dbPtr1[0] = callerFrame->pop();

	if(dbVal2 > dbVal1) dbVal1 = dbVal2;

	callerFrame->push(dbPtr1[0]);
	callerFrame->push(dbPtr1[1]);
	return 0L;
}

/* j_maxFF
 *
 * returns the max of two floats
 */

unsigned long JMath::j_maxFF(Frame *callerFrame) {
	float flVal1 = 0.0;
	float flVal2 = 0.0;
	unsigned long *flPtr1 = (unsigned long *)&flVal1;
	unsigned long *flPtr2 = (unsigned long *)&flVal2;

	flPtr2[0] = callerFrame->pop();
	flPtr1[0] = callerFrame->pop();

	if(flVal2 > flVal1) flVal1 = flVal2;

	callerFrame->push(flPtr1[0]);
	return 0L;
}

/* j_maxII
 *
 * returns the max of two ints
 */

unsigned long JMath::j_maxII(Frame *callerFrame) {
	signed long intVal1 = callerFrame->pop();
	signed long intVal2 = callerFrame->pop();
	if(intVal2 > intVal1)
		callerFrame->push(intVal2);
	else
		callerFrame->push(intVal1);
	return 0L;
}

/* j_maxJJ
 *
 * returns the max of two longs
 */

unsigned long JMath::j_maxJJ(Frame *callerFrame) {
	signed long val2Lo = callerFrame->pop();
	signed long val2Hi = callerFrame->pop();
	signed long val1Lo = callerFrame->pop();
	signed long val1Hi = callerFrame->pop();

	if(val2Hi > val1Hi) {
		callerFrame->push(val2Hi);
		callerFrame->push(val2Lo);
	}
	else if(val2Hi < val1Hi) {
		callerFrame->push(val1Hi);
		callerFrame->push(val1Lo);
	}
	else {
		callerFrame->push(val2Hi);
		if(val2Lo > val1Lo)
			callerFrame->push(val2Lo);
		else
			callerFrame->push(val1Lo);
	}
	return 0L;
}

/* j_minDD
 *
 * returns the min of two doubles
 */

unsigned long JMath::j_minDD(Frame *callerFrame) {
	double dbVal1 = 0.0;
	double dbVal2 = 0.0;
	unsigned long *dbPtr1 = (unsigned long *)&dbVal1;
	unsigned long *dbPtr2 = (unsigned long *)&dbVal2;

	dbPtr2[1] = callerFrame->pop();
	dbPtr2[0] = callerFrame->pop();
	dbPtr1[1] = callerFrame->pop();
	dbPtr1[0] = callerFrame->pop();

	if(dbVal2 < dbVal1) dbVal1 = dbVal2;

	callerFrame->push(dbPtr1[0]);
	callerFrame->push(dbPtr1[1]);
	return 0L;
}

/* j_minFF
 *
 * returns the min of two floats
 */

unsigned long JMath::j_minFF(Frame *callerFrame) {
	float flVal1 = 0.0;
	float flVal2 = 0.0;
	unsigned long *flPtr1 = (unsigned long *)&flVal1;
	unsigned long *flPtr2 = (unsigned long *)&flVal2;

	flPtr2[0] = callerFrame->pop();
	flPtr1[0] = callerFrame->pop();

	if(flVal2 < flVal1) flVal1 = flVal2;

	callerFrame->push(flPtr1[0]);
	return 0L;
}

/* j_minII
 *
 * returns the min of two ints
 */

unsigned long JMath::j_minII(Frame *callerFrame) {
	signed long intVal1 = callerFrame->pop();
	signed long intVal2 = callerFrame->pop();

	callerFrame->push(intVal1<intVal2?intVal1:intVal2);
	return 0L;
}

/* j_minJJ
 *
 * returns the min of two longs
 */

unsigned long JMath::j_minJJ(Frame *callerFrame) {
	signed long val2Lo = callerFrame->pop();
	signed long val2Hi = callerFrame->pop();
	signed long val1Lo = callerFrame->pop();
	signed long val1Hi = callerFrame->pop();

	if(val2Hi < val1Hi) {
		callerFrame->push(val2Hi);
		callerFrame->push(val2Lo);
	}
	else if(val2Hi > val1Hi) {
		callerFrame->push(val1Hi);
		callerFrame->push(val1Lo);
	}
	else {
		callerFrame->push(val2Hi);
		if(val2Lo < val1Lo)
			callerFrame->push(val2Lo);
		else
			callerFrame->push(val1Lo);
	}
	return 0L;
}

/* j_powDD
 *
 * returns the first double by the power of
 * the second double
 */

unsigned long JMath::j_powDD(Frame *callerFrame) {
	double dbVal1 = 0.0;
	double dbVal2 = 0.0;
	unsigned long *dbPtr1 = (unsigned long *)&dbVal1;
	unsigned long *dbPtr2 = (unsigned long *)&dbVal2;

	dbPtr2[1] = callerFrame->pop();
	dbPtr2[0] = callerFrame->pop();
	dbPtr1[1] = callerFrame->pop();
	dbPtr1[0] = callerFrame->pop();

	dbVal1 = pow(dbVal1, dbVal2);

	callerFrame->push(dbPtr1[0]);
	callerFrame->push(dbPtr1[1]);
	return 0L;
}

/* j_random
 *
 * returns a random number
 */

unsigned long JMath::j_random(Frame *callerFrame) {
	double dbVal = rand() / 32768.0;
	unsigned long *dbPtr = (unsigned long *)&dbVal;

	callerFrame->push(dbPtr[0]);
	callerFrame->push(dbPtr[1]);
	return 0L;
}

/* j_rintD
 *
 * returns the double value that is closest to
 * the value and is equal to a math integer
 */

unsigned long JMath::j_rintD(Frame *callerFrame) {
	double dbVal = 0.0;
	unsigned long *dbPtr = (unsigned long *)&dbVal;

	dbPtr[1] = callerFrame->pop();
	dbPtr[0] = callerFrame->pop();

	dbVal = (int)(dbVal + 0.5);

	callerFrame->push(dbPtr[0]);
	callerFrame->push(dbPtr[1]);
	return 0L;
}

/* j_roundD
 *
 * same as above
 */

unsigned long JMath::j_roundD(Frame *callerFrame) {
	double dbVal = 0.0;
	unsigned long *dbPtr = (unsigned long *)&dbVal;

	dbPtr[1] = callerFrame->pop();
	dbPtr[0] = callerFrame->pop();

	dbVal = (int)(dbVal + 0.5);

	int negative = 0;
	if(dbVal < 0.0) {
		negative = 1;
		dbVal = -dbVal;
	}

	double dbHigh = dbVal;
	dbHigh /= 65536.0;
	dbHigh /= 65536.0;

	unsigned long hiVal = (unsigned long)dbHigh;
	dbHigh = hiVal;
	dbHigh *= 65536.0;
	dbHigh *= 65536.0;

	dbVal -= dbHigh;
	unsigned long loVal = (unsigned long)dbVal;

	if(negative) {
		loVal ^= 0xFFFFFFFFL;
		hiVal ^= 0xFFFFFFFFL;
		loVal++;
		if(loVal == 0L) hiVal++;
	}

	callerFrame->push(hiVal);
	callerFrame->push(loVal);
	return 0L;
}

/* j_roundF
 *
 * rounds a flaot
 */

unsigned long JMath::j_roundF(Frame *callerFrame) {
	float flVal = 0.0;
	unsigned long *flPtr = (unsigned long *)&flVal;

	flPtr[0] = callerFrame->pop();

	unsigned long retVal = (int)(flVal + 0.5);

	callerFrame->push(retVal);
	return 0L;
}

/* j_sinD
 *
 * returns the sinus of a double
 */

unsigned long JMath::j_sinD(Frame *callerFrame) {
	double dbVal = 0.0;
	unsigned long *dbPtr = (unsigned long *)&dbVal;

	dbPtr[1] = callerFrame->pop();
	dbPtr[0] = callerFrame->pop();

	dbVal = sin(dbVal);

	callerFrame->push(dbPtr[0]);
	callerFrame->push(dbPtr[1]);
	return 0L;
}

/* j_sqrtD
 *
 * returns the square root of a double
 */

unsigned long JMath::j_sqrtD(Frame *callerFrame) {
	double dbVal = 0.0;
	unsigned long *dbPtr = (unsigned long *)&dbVal;

	dbPtr[1] = callerFrame->pop();
	dbPtr[0] = callerFrame->pop();

	dbVal = sqrt(dbVal);

	callerFrame->push(dbPtr[0]);
	callerFrame->push(dbPtr[1]);
	return 0L;
}

/* j_tanD
 *
 * returns the tangens of a double
 */

unsigned long JMath::j_tanD(Frame *callerFrame) {
	double dbVal = 0.0;
	unsigned long *dbPtr = (unsigned long *)&dbVal;

	dbPtr[1] = callerFrame->pop();
	dbPtr[0] = callerFrame->pop();

	dbVal = tan(dbVal);

	callerFrame->push(dbPtr[0]);
	callerFrame->push(dbPtr[1]);
	return 0L;
}

/* j_toDegreesD
 *
 * transfers an angle in radians to degrees
 */

unsigned long JMath::j_toDegreesD(Frame *callerFrame) {
	double dbVal = 0.0;
	unsigned long *dbPtr = (unsigned long *)&dbVal;

	dbPtr[1] = callerFrame->pop();
	dbPtr[0] = callerFrame->pop();

	dbVal = dbVal * 180.0 / PI;

	callerFrame->push(dbPtr[0]);
	callerFrame->push(dbPtr[1]);
	return 0L;
}

/* j_toRadiansD
 *
 * transfers an angle in degrees to radians
 */

unsigned long JMath::j_toRadiansD(Frame *callerFrame) {
	double dbVal = 0.0;
	unsigned long *dbPtr = (unsigned long *)&dbVal;

	dbPtr[1] = callerFrame->pop();
	dbPtr[0] = callerFrame->pop();

	dbVal = dbVal * PI / 180.0;

	callerFrame->push(dbPtr[0]);
	callerFrame->push(dbPtr[1]);
	return 0L;
}

//>
/*
 * JJJJJ  SSSS EEEEE  CCCC U   U RRRR  III TTTTT Y   Y M   M  AAA  N   N  AAA   GGGG EEEEE RRRR
 *     J S     E     C     U   U R   R  I    T   Y   Y MM MM A   A NN  N A   A G     E     R   R
 *     J  SSS  EEE   C     U   U RRRR   I    T    YYY  M M M AAAAA N N N AAAAA G GGG EEE   RRRR
 * J   J     S E     C     U   U R   R  I    T     Y   M   M A   A N  NN A   A G   G E     R   R
 *  JJJ  SSSS  EEEEE  CCCC  UUU  R   R III   T     Y   M   M A   A N   N A   A  GGGG EEEEE R   R
 */
//<

JSecurityManager::JSecurityManager() {
#ifdef JDEBUG
	if(debug) {
		Forbid();
		printf("In the JSecurityManager-Constructor !!!!\n");
		Permit();
	}
#endif
	JavaStream *myStream = new JavaFileStream("java/lang/SecurityManager.class");
	load(myStream);
	delete myStream;
}

JSecurityManager::~JSecurityManager() {
	// DO nothing
}

unsigned long JSecurityManager::runMethod(char *methodName, Frame *callerFrame) {
	if(!strcmp(methodName, "<clinit>()V")) return j_clinit(callerFrame);
	if(!strcmp(methodName, "<init>()V")) return j_init(callerFrame);

	if(!strcmp(methodName, "checkAccept(Ljava/lang/String;I)V")) return j_check2P(callerFrame);
	if(!strcmp(methodName, "checkAccess(Ljava/lang/Thread;)V")) return j_check1P(callerFrame);
	if(!strcmp(methodName, "checkAccess(Ljava/lang/ThreadGroup;)V")) return j_check1P(callerFrame);
	if(!strcmp(methodName, "checkAwtEventQueueAccess()V")) return j_check0P(callerFrame);
	if(!strcmp(methodName, "checkConnect(Ljava/lang/String;I)")) return j_check2P(callerFrame);
	if(!strcmp(methodName, "checkConnect(Ljava/lang/String;ILjava/lang/Object;)V")) return j_check3P(callerFrame);
	if(!strcmp(methodName, "checkCreateClassLoader()V")) return j_check0P(callerFrame);
	if(!strcmp(methodName, "checkDelete(Ljava/lang/String;)V")) return j_check1P(callerFrame);
	if(!strcmp(methodName, "checkExec(Ljava/lang/String;)V")) return j_check1P(callerFrame);
	if(!strcmp(methodName, "checkExit(I)V")) return j_check1P(callerFrame);
	if(!strcmp(methodName, "checkLink(Ljava/lang/String;)V")) return j_check1P(callerFrame);
	if(!strcmp(methodName, "checkListen(I)V")) return j_check1P(callerFrame);
	if(!strcmp(methodName, "checkMemberAccess(Ljava/lang/Class;I)V")) return j_check2P(callerFrame);
	if(!strcmp(methodName, "checkMulticast(Ljava/net/InetAddress;)V")) return j_check1P(callerFrame);
	if(!strcmp(methodName, "checkMulticast(Ljava/net/InetAddress;B)V")) return j_check2P(callerFrame);
	if(!strcmp(methodName, "checkPackageAccess(Ljava/lang/String;)V")) return j_check1P(callerFrame);
	if(!strcmp(methodName, "checkPackageDefinition(Ljava/lang/String;)V")) return j_check1P(callerFrame);
	if(!strcmp(methodName, "checkPermission(Ljava/security/Permission;)V")) return j_check1P(callerFrame);
	if(!strcmp(methodName, "checkPermission(Ljava/security/Permission;Ljava/lang/Object;)V")) return j_check2P(callerFrame);
	if(!strcmp(methodName, "checkPrintJobAccess()V")) return j_check0P(callerFrame);
	if(!strcmp(methodName, "checkPropertiesAccess()V")) return j_check0P(callerFrame);
	if(!strcmp(methodName, "checkPropertyAccess(Ljava/lang/String;)V")) return j_check1P(callerFrame);
	if(!strcmp(methodName, "checkRead(Ljava/io/FileDescriptor;)V")) return j_check1P(callerFrame);
	if(!strcmp(methodName, "checkRead(Ljava/lang/String;)V")) return j_check1P(callerFrame);
	if(!strcmp(methodName, "checkRead(Ljava/lang/String;Ljava/lang/Object;)V")) return j_check2P(callerFrame);
	if(!strcmp(methodName, "checkSecurityAccess(Ljava/lang/String;)V")) return j_check1P(callerFrame);
	if(!strcmp(methodName, "checkSetFactory()V")) return j_check0P(callerFrame);
	if(!strcmp(methodName, "checkSystemClipboardAccess()V")) return j_check0P(callerFrame);
	if(!strcmp(methodName, "checkTopLevelWindow(Ljava/lang/Object;)V")) return j_check1P(callerFrame);
	if(!strcmp(methodName, "checkWrite(java/io/FileDescriptor;)V")) return j_check1P(callerFrame);
	if(!strcmp(methodName, "checkWrite(java/lang/String;)V")) return j_check1P(callerFrame);

	if(!strcmp(methodName, "classDepth(Ljava/lang/String;)I")) return j_classDepthL(callerFrame);
	if(!strcmp(methodName, "classLoaderDepth()I")) return j_classLoaderDepth(callerFrame);
	if(!strcmp(methodName, "currentClassLoader()Ljava/lang/ClassLoader;")) return j_currentClassLoader(callerFrame);
	if(!strcmp(methodName, "currentLoadedClass()Ljava/lang/Class;")) return j_currentLoadedClass(callerFrame);
	if(!strcmp(methodName, "getClassContext()[Ljava/lang/Class;")) return j_getClassContext(callerFrame);
	if(!strcmp(methodName, "getInCheck()Z")) return j_getInCheck(callerFrame);
	if(!strcmp(methodName, "getSecurityContext()Ljava/lang/Object;")) return j_getSecurityContext(callerFrame);
	if(!strcmp(methodName, "getThreadGroup()Ljava/lang/ThreadGroup;")) return j_getThreadGroup(callerFrame);
	if(!strcmp(methodName, "inClass(Ljava/lang/String;)Z")) return j_inClassL(callerFrame);
	if(!strcmp(methodName, "inClassLoader()Z")) return j_inClassLoader(callerFrame);
	return Java::runMethod(methodName, callerFrame);
}

/* j_clinit
 *
 * Initialize class
 */

unsigned long JSecurityManager::j_clinit(Frame *callerFrame) {
	return 0L;
}

/* j_init
 *
 * initialize class
 */

unsigned long JSecurityManager::j_init(Frame *callerFrame) {
	unsigned long me = callerFrame->pop();
	ObjectInfo *objInf = globalObjectStack->getObjectInfo(me);
	if(objInf) {
		ObjectField *field = objInf->getField("inCheck");
		if(field) field->setLong(0L);
	}
	return 0L;
}

/* j_check0P
 *
 * This is a generic Checker that does nothing and replacec
 * checkers with NO parameter!
 */

unsigned long JSecurityManager::j_check0P(Frame *callerFrame) {
	unsigned long me = callerFrame->pop();
	return 0L;
}

/* j_check1P
 *
 * This is a generic Checker that does nothing and replacec
 * checkers with 1 parameter!
 */

unsigned long JSecurityManager::j_check1P(Frame *callerFrame) {
	unsigned long p1 = callerFrame->pop();
	unsigned long me = callerFrame->pop();
	return 0L;
}

/* j_check2P
 *
 * This is a generic Checker that does nothing and replacec
 * checkers with 2 parameters!
 */

unsigned long JSecurityManager::j_check2P(Frame *callerFrame) {
	unsigned long p2 = callerFrame->pop();
	unsigned long p1 = callerFrame->pop();
	unsigned long me = callerFrame->pop();
	return 0L;
}

/* j_check3P
 *
 * This is a generic Checker that does nothing and replacec
 * checkers with 3 parameters!
 */

unsigned long JSecurityManager::j_check3P(Frame *callerFrame) {
	unsigned long p3 = callerFrame->pop();
	unsigned long p2 = callerFrame->pop();
	unsigned long p1 = callerFrame->pop();
	unsigned long me = callerFrame->pop();
	return 0L;
}

/* j_classDepthL
 *
 * No idea ... return -1
 */

unsigned long JSecurityManager::j_classDepthL(Frame *callerFrame) {
	unsigned long strRef = callerFrame->pop();
	unsigned long me = callerFrame->pop();
	callerFrame->push(-1L);
	return 0L;
}

/* j_classLoaderDepth
 *
 * No idea ... return -1
 */

unsigned long JSecurityManager::j_classLoaderDepth(Frame *callerFrame) {
	unsigned long me = callerFrame->pop();
	callerFrame->push(-1L);
	return 0L;
}

/* j_currentClassLoader
 *
 * No idea ... return system classloader
 */

unsigned long JSecurityManager::j_currentClassLoader(Frame *callerFrame) {
	unsigned long me = callerFrame->pop();
	callerFrame->push(0xFF000000L);
	return 0L;
}

/* j_currentLoadedClass
 *
 * No idea ... return null
 */

unsigned long JSecurityManager::j_currentLoadedClass(Frame *callerFrame) {
	unsigned long me = callerFrame->pop();
	callerFrame->push(0xFF000000L);
	return 0L;
}

/* j_getClassContext
 *
 * No idea ... return null (and COME BACK !!!!)
 */

unsigned long JSecurityManager::j_getClassContext(Frame *callerFrame) {
	unsigned long me = callerFrame->pop();
	callerFrame->push(0xFF000000L);
	return 0L;
}

/* j_getInCheck
 *
 * Returns the content of the InCheck-Flag
 */

unsigned long JSecurityManager::j_getInCheck(Frame *callerFrame) {
	unsigned long me = callerFrame->pop();
	ObjectInfo *objInf = globalObjectStack->getObjectInfo(me);
	if(objInf) {
		ObjectField *field = objInf->getField("inCheck");
		if(field)
			callerFrame->push(field->getLong());
		else
			callerFrame->push(0L);
		return 0L;
	}
	else
		return newException("java/lang/NullPointerException", callerFrame);
}

/* j_getSecurityContext
 *
 * No idea, return null
 */

unsigned long JSecurityManager::j_getSecurityContext(Frame *callerFrame) {
	unsigned long me = callerFrame->pop();
	callerFrame->push(0xFF000000L);
	return 0L;
}

/* j_getThreadGroup
 *
 * No idea, return null (and COME BACK !!!!)
 */

unsigned long JSecurityManager::j_getThreadGroup(Frame *callerFrame) {
	unsigned long me = callerFrame->pop();
	callerFrame->push(0xFF000000L);
	return 0L;
}

/* j_inClassL
 *
 * No idea ... deprecated ... return FALSE
 */

unsigned long JSecurityManager::j_inClassL(Frame *callerFrame) {
	unsigned long strRef = callerFrame->pop();
	unsigned long me = callerFrame->pop();
	callerFrame->push(0L);
	return 0L;
}

/* j_inClassLoader
 *
 * No idea ... deprecated ... return FALSE
 */

unsigned long JSecurityManager::j_inClassLoader(Frame *callerFrame) {
	unsigned long me = callerFrame->pop();
	callerFrame->push(0L);
	return 0L;
}

//>
/*
 * JJJJJ  SSSS TTTTT RRRR  III  CCCC TTTTT M   M  AAA  TTTTT H   H
 *     J S       T   R   R  I  C       T   MM MM A   A   T   H   H
 *     J  SSS    T   RRRR   I  C       T   M M M AAAAA   T   HHHHH
 * J   J     S   T   R   R  I  C       T   M   M A   A   T   H   H
 *  JJJ  SSSS    T   R   R III  CCCC   T   M   M A   A   T   H   H
 */
//<

// This class should otherwise behave exatly like
// JMath, as I couldn't find any REAL differences
// between the two!

JStrictMath::JStrictMath() : JMath(1) {
	JavaStream *myStream = new JavaFileStream("java/lang/StrictMath.class");
	load(myStream);
	delete myStream;
}

JStrictMath::~JStrictMath() {
	// Do Nothing
}
//>
/*
 * JJJJJ  SSSS TTTTT RRRR  III N   N  GGGG BBBB  U   U FFFFF FFFFF EEEEE RRRR
 *     J S       T   R   R  I  NN  N G     B   B U   U F     F     E     R   R
 *     J  SSS    T   RRRR   I  N N N G GGG BBBB  U   U FFF   FFF   EEE   RRRR
 * J   J     S   T   R   R  I  N  NN G   G B   B U   U F     F     E     R   R
 *  JJJ  SSSS    T   R   R III N   N  GGGG BBBB   UUU  F     F     EEEEE R   R
 */
//<

JStringBuffer::JStringBuffer() {
	JavaStream *myStream = new JavaFileStream("java/lang/StringBuffer.class");
	load(myStream);
	delete myStream;
}

JStringBuffer::~JStringBuffer() {
	// Do nothing
}

unsigned long JStringBuffer::runMethod(char *methodName, Frame *callerFrame) {
	if(!(status & JAVA_STATUS_INITIALIZED)) initialize();
#ifdef JDEBUG
	if(debug) {
		Forbid();
		printf("Running JStringBuffer::%s\n", methodName);
		Permit();
	}
#endif
	if(!strcmp(methodName, "<clinit>()V")) return j_clinit(callerFrame);
	if(!strcmp(methodName, "<init>()V")) return j_init(callerFrame);
	if(!strcmp(methodName, "<init>(I)V")) return j_initI(callerFrame);
	if(!strcmp(methodName, "<init>(Ljava/lang/String;)V")) return j_initL(callerFrame);

	if(!strcmp(methodName, "append(Z)Ljava/lang/StringBuffer;")) return j_appendZ(callerFrame);
	if(!strcmp(methodName, "append(C)Ljava/lang/StringBuffer;")) return j_appendC(callerFrame);
	if(!strcmp(methodName, "append([C)Ljava/lang/StringBuffer;")) return j_appendAC(callerFrame);
	if(!strcmp(methodName, "append([CII)Ljava/lang/StringBuffer;")) return j_appendACII(callerFrame);
	if(!strcmp(methodName, "append(D)Ljava/lang/StringBuffer;")) return j_appendD(callerFrame);
	if(!strcmp(methodName, "append(F)Ljava/lang/StringBuffer;")) return j_appendF(callerFrame);
	if(!strcmp(methodName, "append(I)Ljava/lang/StringBuffer;")) return j_appendI(callerFrame);
	if(!strcmp(methodName, "append(J)Ljava/lang/StringBuffer;")) return j_appendJ(callerFrame);
	if(!strcmp(methodName, "append(Ljava/lang/Object;)Ljava/lang/StringBuffer;")) return j_appendL(callerFrame);
	if(!strcmp(methodName, "append(Ljava/lang/String;)Ljava/lang/StringBuffer;")) return j_appendL2(callerFrame);
	if(!strcmp(methodName, "capacity()I")) return j_capacity(callerFrame);
	if(!strcmp(methodName, "charAt(I)C")) return j_charAtI(callerFrame);
	if(!strcmp(methodName, "delete(II)Ljava/lang/StringBuffer;")) return j_deleteII(callerFrame);
	if(!strcmp(methodName, "deleteCharAt(I)Ljava/lang/StringBuffer;")) return j_deleteCharAtI(callerFrame);
	if(!strcmp(methodName, "ensureCapacity(I)V")) return j_ensureCapacityI(callerFrame);
	if(!strcmp(methodName, "getChars(II[CI)V")) return j_getCharsIIACI(callerFrame);
	if(!strcmp(methodName, "insert(IZ)Ljava/lang/StringBuffer;")) return j_insertIZ(callerFrame);
	if(!strcmp(methodName, "insert(IC)Ljava/lang/StringBuffer;")) return j_insertIC(callerFrame);
	if(!strcmp(methodName, "insert(I[C)Ljava/lang/StringBuffer;")) return j_insertIAC(callerFrame);
	if(!strcmp(methodName, "insert(I[CII)Ljava/lang/StringBuffer;")) return j_insertIACII(callerFrame);
	if(!strcmp(methodName, "insert(ID)Ljava/lang/StringBuffer;")) return j_insertID(callerFrame);
	if(!strcmp(methodName, "insert(IF)Ljava/lang/StringBuffer;")) return j_insertIF(callerFrame);
	if(!strcmp(methodName, "insert(II)Ljava/lang/StringBuffer;")) return j_insertII(callerFrame);
	if(!strcmp(methodName, "insert(IJ)Ljava/lang/StringBuffer;")) return j_insertIJ(callerFrame);
	if(!strcmp(methodName, "insert(ILjava/lang/Object;)Ljava/lang/StringBuffer;")) return j_insertIL(callerFrame);
	if(!strcmp(methodName, "insert(ILjava/lang/String;)Ljava/lang/StringBuffer;")) return j_insertIL2(callerFrame);
	if(!strcmp(methodName, "length()I")) return j_length(callerFrame);
	if(!strcmp(methodName, "replace(IILjava/lang/String;)Ljava/lang/StringBuffer;")) return j_replaceIIL(callerFrame);
	if(!strcmp(methodName, "reverse()Ljava/lang/StringBuffer;")) return j_reverse(callerFrame);
	if(!strcmp(methodName, "setCharAt(IC)V")) return j_setCharAtIC(callerFrame);
	if(!strcmp(methodName, "setLength(I)V")) return j_setLengthI(callerFrame);
	if(!strcmp(methodName, "substring(I)Ljava/lang/String;")) return j_substringI(callerFrame);
	if(!strcmp(methodName, "substring(II)Ljava/lang/String;")) return j_substringII(callerFrame);
	if(!strcmp(methodName, "toString()Ljava/lang/String;")) return j_toString(callerFrame);
	if(methodName[0] != '<') return Java::runMethod(methodName, callerFrame);
	return newException("java/lang/NoSuchMethodError", callerFrame);
}

/* j_clinit
 *
 * Initialize the class
 */

unsigned long JStringBuffer::j_clinit(Frame *callerFrame) {
	// Nothing to do !!!
	return 0L;
}

/* j_init
 *
 * Initialize an object with nothing
 */

unsigned long JStringBuffer::j_init(Frame *callerFrame) {
	unsigned long me = callerFrame->pop();
	ObjectInfo *objInf = globalObjectStack->getObjectInfo(me);
	if(objInf) {
		objInf->addField("<size>", "I");
		objInf->addField("<content>", "G");

		ObjectField *field = objInf->getField("<size>");
		if(field) field->setLong(0L);
		return 0L;
	}
	else
		return newException("java/lang/NullPointerException", callerFrame);
}

/* j_initI
 *
 * Initialize object with init-parameter
 */

unsigned long JStringBuffer::j_initI(Frame *callerFrame) {
	unsigned long initParam = callerFrame->pop(); // Ignore this !!!!
	unsigned long me = callerFrame->pop();
	ObjectInfo *objInf = globalObjectStack->getObjectInfo(me);
	if(objInf) {
		objInf->addField("<size>", "I");
		objInf->addField("<content>", "G");

		ObjectField *field = objInf->getField("<size>");
		if(field) field->setLong(0L);
		return 0L;
	}
	else
		return newException("java/lang/NullPointerException", callerFrame);
}

/* j_initL
 *
 * Initialize Object with init-String
 */

unsigned long JStringBuffer::j_initL(Frame *callerFrame) {
	unsigned long strRef = callerFrame->pop();
	unsigned long me = callerFrame->pop();
	ObjectInfo *strInf = globalObjectStack->getObjectInfo(strRef);
	ObjectInfo *objInf = globalObjectStack->getObjectInfo(me);
	if(strInf && objInf) {
		objInf->addField("<size>", "I");
		objInf->addField("<content>", "G");

		unsigned long length = 0L;
		unsigned short *strContent = NULL;
		unsigned short *myContent = NULL;
		ObjectField *field = strInf->getField("<length>");
		if(field) length = field->getLong();
		field = strInf->getField("<content>");
		if(field) strContent = (unsigned short *)field->getGeneric();

		myContent = new unsigned short[length];

		if(myContent) {
			for(int i=0; i<length; i++) myContent[i] = strContent[i];
			field = objInf->getField("<size>");
			if(field) field->setLong(length);
			field = objInf->getField("<content>");
			if(field) field->setGeneric((char *)myContent);
			return 0L;
		}
		else
			return newException("java/lang/OutOfMemoryError", callerFrame);
	}
	else
		return newException("java/lang/NullPointerException", callerFrame);
}

/* j_appendZ
 *
 * Add a Boolean to the StringBuffer Object
 */

unsigned long JStringBuffer::j_appendZ(Frame *callerFrame) {
	unsigned long param = callerFrame->pop();
	unsigned long me = callerFrame->pop();
	ObjectInfo *objInf = globalObjectStack->getObjectInfo(me);
	if(objInf) {
		unsigned long oldSize = 0L;
		unsigned long newSize = 0L;
		unsigned short *oldContent = NULL;
		unsigned short *newContent = NULL;
		int i=0;
		ObjectField *field = objInf->getField("<size>");
		if(field) oldSize = field->getLong();
		field = objInf->getField("<content>");
		if(field) oldContent = (unsigned short *)field->getGeneric();

		newSize = oldSize + (param?4:5);
		newContent = new unsigned short[newSize];
		if(!newContent) return newException("java/lang/OutOfMemoryError", callerFrame);

		// Copy old Content
		if(oldContent) {
			for(i=0; i<oldSize; i++) newContent[i] = oldContent[i];
			if(field)field->setGeneric((char *)newContent);
			delete[] oldContent;
		}
		else
			if(field) field->setGeneric((char *)newContent);

		// Add the new content
		if(param) {
			newContent[oldSize] = 't';
			newContent[oldSize+1] = 'r';
			newContent[oldSize+2] = 'u';
			newContent[oldSize+3] = 'e';
		}
		else {
			newContent[oldSize] = 'f';
			newContent[oldSize+1] = 'a';
			newContent[oldSize+2] = 'l';
			newContent[oldSize+3] = 's';
			newContent[oldSize+4] = 'e';
		}

		// Set new size
		field = objInf->getField("<size>");
		if(field) field->setLong(newSize);

		callerFrame->push(me);
		return 0L;
	}
	else
		return newException("java/lang/NullPointerException", callerFrame);
}

/* j_appendC
 *
 * Add a Char to the StringBuffer Object
 */

unsigned long JStringBuffer::j_appendC(Frame *callerFrame) {
	unsigned long param = callerFrame->pop();
	unsigned long me = callerFrame->pop();
	ObjectInfo *objInf = globalObjectStack->getObjectInfo(me);
	if(objInf) {
		unsigned long oldSize = 0L;
		unsigned long newSize = 0L;
		unsigned short *oldContent = NULL;
		unsigned short *newContent = NULL;
		int i=0;
		ObjectField *field = objInf->getField("<size>");
		if(field) oldSize = field->getLong();
		field = objInf->getField("<content>");
		if(field) oldContent = (unsigned short *)field->getGeneric();

		newSize = oldSize+1;
		newContent = new unsigned short[newSize];
		if(!newContent) return newException("java/lang/OutOfMemoryError", callerFrame);

		// Copy old Content
		if(oldContent) {
			for(i=0; i<oldSize; i++) newContent[i] = oldContent[i];
			if(field)field->setGeneric((char *)newContent);
			delete[] oldContent;
		}
		else
			if(field) field->setGeneric((char *)newContent);

		// Add the new content
		newContent[oldSize] = (unsigned short)param;

		// Set new size
		field = objInf->getField("<size>");
		if(field) field->setLong(newSize);

		callerFrame->push(me);
		return 0L;
	}
	else
		return newException("java/lang/NullPointerException", callerFrame);
}

/* j_appendAC
 *
 * Add an Array of Chars to the StringBuffer Object
 */

unsigned long JStringBuffer::j_appendAC(Frame *callerFrame) {
	unsigned long arrRef = callerFrame->pop();
	unsigned long me = callerFrame->pop();
	ObjectInfo *objInf = globalObjectStack->getObjectInfo(me);
	ObjectInfo *arrInf = globalObjectStack->getObjectInfo(arrRef);
	if(objInf && arrInf) {
		unsigned long oldSize = 0L;
		unsigned long arrSize = 0L;
		unsigned short *oldContent = NULL;
		unsigned short *newContent = NULL;
		unsigned short *arrContent = NULL;
		int i=0;
		ObjectField *field = objInf->getField("<size>");
		if(field) oldSize = field->getLong();
		field = objInf->getField("<content>");
		if(field) oldContent = (unsigned short *)field->getGeneric();
		field = arrInf->getField("<size>");
		if(field) arrSize = field->getLong();
		field = arrInf->getField("<content>");
		if(field) arrContent = (unsigned short *)field->getGeneric();

		newContent = new unsigned short[oldSize + arrSize];
		if(!newContent) return newException("java/lang/OutOfMemoryError", callerFrame);

		// Copy old content
		if(oldContent) {
			for(i=0; i<oldSize; i++) newContent[i] = oldContent[i];
			if(field) field->setGeneric((char *)newContent);
			delete[] oldContent;
		}
		else
			if(field) field->setGeneric((char *)newContent);

		// add new content
		for(i=0; i<arrSize; i++) newContent[oldSize+i] = arrContent[i];

		// Set new size
		field = objInf->getField("<size>");
		if(field) field->setLong(oldSize + arrSize);

		callerFrame->push(me);
		return 0L;
	}
	else
		return newException("java/lang/NullPointerException", callerFrame);
}

/* j_appendACII
 *
 * Add an Array of Chars to the StringBuffer Object
 */

unsigned long JStringBuffer::j_appendACII(Frame *callerFrame) {
	unsigned long length = callerFrame->pop();
	unsigned long offset = callerFrame->pop();
	unsigned long arrRef = callerFrame->pop();
	unsigned long me = callerFrame->pop();
	ObjectInfo *objInf = globalObjectStack->getObjectInfo(me);
	ObjectInfo *arrInf = globalObjectStack->getObjectInfo(arrRef);
	if(objInf && arrInf) {
		unsigned long oldSize = 0L;
		unsigned long arrSize = 0L;
		unsigned short *oldContent = NULL;
		unsigned short *newContent = NULL;
		unsigned short *arrContent = NULL;
		int i=0;
		ObjectField *field = objInf->getField("<size>");
		if(field) oldSize = field->getLong();
		field = objInf->getField("<content>");
		if(field) oldContent = (unsigned short *)field->getGeneric();
		field = arrInf->getField("<size>");
		if(field) arrSize = field->getLong();
		field = arrInf->getField("<content>");
		if(field) arrContent = (unsigned short *)field->getGeneric();

		if((offset >= arrSize) || ((offset + length) > arrSize)) return newException("java/lang/IndexOutOfBoundsException", callerFrame);

		newContent = new unsigned short[oldSize + length];
		if(!newContent) return newException("java/lang/OutOfMemoryError", callerFrame);

		// Copy old content
		if(oldContent) {
			for(i=0; i<oldSize; i++) newContent[i] = oldContent[i];
			if(field) field->setGeneric((char *)newContent);
			delete[] oldContent;
		}
		else
			if(field) field->setGeneric((char *)newContent);

		// add new content
		for(i=0; i<length; i++) newContent[oldSize+i] = arrContent[offset+i];

		// Set new size
		field = objInf->getField("<size>");
		if(field) field->setLong(oldSize + length);

		callerFrame->push(me);
		return 0L;
	}
	else
		return newException("java/lang/NullPointerException", callerFrame);
}

/* j_appendD
 *
 * Add a Double to the StringBuffer Object
 */

unsigned long JStringBuffer::j_appendD(Frame *callerFrame) {
	double dbVal = 0.0;
	unsigned long *dbPtr = (unsigned long *)&dbVal;
	dbPtr[1] = callerFrame->pop();
	dbPtr[0] = callerFrame->pop();
	unsigned long me = callerFrame->pop();
	ObjectInfo *objInf = globalObjectStack->getObjectInfo(me);
	if(objInf) {
		char *help = new char[256];
		if(!help) return newException("java/lang/OutOfMemoryError", callerFrame);
		unsigned long oldSize = 0L;
		unsigned short *oldContent = NULL;
		unsigned short *newContent = NULL;
		int i=0;
		ObjectField *field = objInf->getField("<size>");
		if(field) oldSize = field->getLong();
		field = objInf->getField("<content>");
		if(field) oldContent = (unsigned short *)field->getGeneric();

		// Generate string from Parameter
		Forbid();
		sprintf(help, "%f", (float)dbVal);
		Permit();

		newContent = new unsigned short[oldSize + strlen(help)];
		if(!newContent) { delete[] help; return newException("java/lang/OutOfMemoryError", callerFrame); }

		// Copy old content
		if(oldContent) {
			for(i=0; i<oldSize; i++) newContent[i] = oldContent[i];
			if(field) field->setGeneric((char *)newContent);
			delete[] oldContent;
		}
		else
			if(field) field->setGeneric((char *)newContent);

		// Copy new content
		for(i=0; i<strlen(help); i++) newContent[oldSize+i] = help[i];

		// Set new length
		field = objInf->getField("<size>");
		if(field) field->setLong(oldSize + strlen(help));

		delete[] help;

		callerFrame->push(me);
		return 0L;
	}
	else
		return newException("java/lang/NullPointerException", callerFrame);
}

/* j_appendF
 *
 * Add a Float to the StringBuffer Object
 */

unsigned long JStringBuffer::j_appendF(Frame *callerFrame) {
	float flVal = 0.0;
	unsigned long *flPtr = (unsigned long *)&flVal;
	*flPtr = callerFrame->pop();
	unsigned long me = callerFrame->pop();
	ObjectInfo *objInf = globalObjectStack->getObjectInfo(me);
	if(objInf) {
		char *help = new char[256];
		if(!help) return newException("java/lang/OutOfMemoryError", callerFrame);
		unsigned long oldSize = 0L;
		unsigned short *oldContent = NULL;
		unsigned short *newContent = NULL;
		int i=0;
		ObjectField *field = objInf->getField("<size>");
		if(field) oldSize = field->getLong();
		field = objInf->getField("<content>");
		if(field) oldContent = (unsigned short *)field->getGeneric();

		// Generate string from Parameter
		Forbid();
		sprintf(help, "%f", flVal);
		Permit();

		newContent = new unsigned short[oldSize + strlen(help)];
		if(!newContent) { delete[] help; return newException("java/lang/OutOfMemoryError", callerFrame); }

		// Copy old content
		if(oldContent) {
			for(i=0; i<oldSize; i++) newContent[i] = oldContent[i];
			if(field) field->setGeneric((char *)newContent);
			delete[] oldContent;
		}
		else
			if(field) field->setGeneric((char *)newContent);

		// Copy new content
		for(i=0; i<strlen(help); i++) newContent[oldSize+i] = help[i];

		// Set new length
		field = objInf->getField("<size>");
		if(field) field->setLong(oldSize + strlen(help));

		delete[] help;

		callerFrame->push(me);
		return 0L;
	}
	else
		return newException("java/lang/NullPointerException", callerFrame);
}

/* j_appendI
 *
 * Add an Integer to the StringBuffer Object
 */

unsigned long JStringBuffer::j_appendI(Frame *callerFrame) {
	unsigned long param = callerFrame->pop();
	unsigned long me = callerFrame->pop();
	ObjectInfo *objInf = globalObjectStack->getObjectInfo(me);
	if(objInf) {
		char *help = new char[256];
		if(!help) return newException("java/lang/OutOfMemoryError", callerFrame);
		unsigned long oldSize = 0L;
		unsigned short *oldContent = NULL;
		unsigned short *newContent = NULL;
		int i=0;
		ObjectField *field = objInf->getField("<size>");
		if(field) oldSize = field->getLong();
		field = objInf->getField("<content>");
		if(field) oldContent = (unsigned short *)field->getGeneric();

		// Generate string from Parameter
		Forbid();
		sprintf(help, "%i", (int)param);
		Permit();

		newContent = new unsigned short[oldSize + strlen(help)];
		if(!newContent) { delete[] help; return newException("java/lang/OutOfMemoryError", callerFrame); }

		// Copy old content
		if(oldContent) {
			for(i=0; i<oldSize; i++) newContent[i] = oldContent[i];
			if(field) field->setGeneric((char *)newContent);
			delete[] oldContent;
		}
		else
			if(field) field->setGeneric((char *)newContent);

		// Copy new content
		for(i=0; i<strlen(help); i++) newContent[oldSize+i] = help[i];

		// Set new length
		field = objInf->getField("<size>");
		if(field) field->setLong(oldSize + strlen(help));

		delete[] help;

		callerFrame->push(me);
		return 0L;
	}
	else
		return newException("java/lang/NullPointerException", callerFrame);
}

/* j_appendJ
 *
 * Add a Long to the StringBuffer Object
 */

unsigned long JStringBuffer::j_appendJ(Frame *callerFrame) {
	unsigned long loVal = callerFrame->pop();
	unsigned long hiVal = callerFrame->pop();
	unsigned long me = callerFrame->pop();
	int negative = 0;

	if((hiVal & 0x80000000L) == 0x80000000L) {
		negative = 1;
		loVal ^= 0xFFFFFFFFL;
		hiVal ^= 0xFFFFFFFFL;
		loVal++;
		if(loVal == 0L) hiVal++;
	}

	double dbVal = (double)hiVal;
	dbVal *= 65536.0;
	dbVal *= 65536.0;
	dbVal += (double)loVal;
	if(negative) dbVal = -dbVal;

	ObjectInfo *objInf = globalObjectStack->getObjectInfo(me);
	if(objInf) {
		char *help = new char[256];
		if(!help) return newException("java/lang/OutOfMemoryError", callerFrame);
		unsigned long oldSize = 0L;
		unsigned short *oldContent = NULL;
		unsigned short *newContent = NULL;
		int i=0;
		ObjectField *field = objInf->getField("<size>");
		if(field) oldSize = field->getLong();
		field = objInf->getField("<content>");
		if(field) oldContent = (unsigned short *)field->getGeneric();

		// Generate string from Parameter
		Forbid();
		sprintf(help, "%f", (float)dbVal);
		Permit();

		newContent = new unsigned short[oldSize + strlen(help)];
		if(!newContent) { delete[] help; return newException("java/lang/OutOfMemoryError", callerFrame); }

		// Copy old content
		if(oldContent) {
			for(i=0; i<oldSize; i++) newContent[i] = oldContent[i];
			if(field) field->setGeneric((char *)newContent);
			delete[] oldContent;
		}
		else
			if(field) field->setGeneric((char *)newContent);

		// Copy new content
		for(i=0; i<strlen(help); i++) newContent[oldSize+i] = help[i];

		// Set new length
		field = objInf->getField("<size>");
		if(field) field->setLong(oldSize + strlen(help));

		delete[] help;

		callerFrame->push(me);
		return 0L;
	}
	else
		return newException("java/lang/NullPointerException", callerFrame);
}

/* j_appendL
 *
 * Add an Object to the StringBuffer Object
 */

unsigned long JStringBuffer::j_appendL(Frame *callerFrame) {
	unsigned long objRef = callerFrame->pop();
	unsigned long me = callerFrame->pop();
	ObjectInfo *objInf = globalObjectStack->getObjectInfo(me);
	ObjectInfo *othInf = globalObjectStack->getObjectInfo(objRef);
	if(objInf && othInf) {
		Java *othCl = othInf->getClassHandler();
		if(othCl) {
			callerFrame->push(objRef);
			unsigned long exc = othCl->runMethod("toString()Ljava/lang/String;", callerFrame);
			if(exc != 0L) return exc;

			objRef = callerFrame->pop();

			callerFrame->push(me);
			callerFrame->push(objRef);
			return j_appendL2(callerFrame);
		}
		else
			return newException("java/lang/NullPointerException", callerFrame);
	}
	else
		return newException("java/lang/NullPointerException", callerFrame);
}

/* j_appendL2
 *
 * Add a String to the StringBuffer Object
 */

unsigned long JStringBuffer::j_appendL2(Frame *callerFrame) {
	unsigned long strRef = callerFrame->pop();
	unsigned long me = callerFrame->pop();
	ObjectInfo *objInf = globalObjectStack->getObjectInfo(me);
	ObjectInfo *strInf = globalObjectStack->getObjectInfo(strRef);
	if(objInf) {
		unsigned long oldSize = 0L;
		unsigned long strSize = 0L;
		unsigned short *oldContent = NULL;
		unsigned short *newContent = NULL;
		unsigned short *strContent = NULL;
		int i=0;
		ObjectField *field = objInf->getField("<size>");
		if(field) oldSize = field->getLong();
		field = strInf->getField("<length>");
		if(field) strSize = field->getLong();
		field = strInf->getField("<content>");
		if(field) strContent = (unsigned short *)field->getGeneric();
		field = objInf->getField("<content>");
		if(field) oldContent = (unsigned short *)field->getGeneric();

		newContent = new unsigned short[oldSize + strSize];
		if(!newContent) return newException("java/lang/OutOfMemoryError", callerFrame);

		// Copy old content
		if(oldContent) {
			for(i=0; i<oldSize; i++) newContent[i] = oldContent[i];
			if(field) field->setGeneric((char *)newContent);
			delete[] oldContent;
		}
		else
			if(field) field->setGeneric((char *)newContent);

		// Copy new content
		for(i=0; i<strSize; i++) newContent[oldSize+i] = strContent[i];

		// Set new length
		field = objInf->getField("<size>");
		if(field) field->setLong(oldSize + strSize);

		callerFrame->push(me);
		return 0L;
	}
	else
		return newException("java/lang/NullPointerException", callerFrame);
}

/* j_capacity
 *
 * Returns the Capacity of the StringBuffer...
 * Will return some arbitrary number, because
 * This VM implements StringBuffer differently
 */

unsigned long JStringBuffer::j_capacity(Frame *callerFrame) {
	unsigned long me = callerFrame->pop();
	ObjectInfo *objInf = globalObjectStack->getObjectInfo(me);
	if(objInf) {
		ObjectField *field = objInf->getField("<size>");
		if(field)
			callerFrame->push(field->getLong()+256L);
		else
			callerFrame->push(0L);
		return 0L;
	}
	else
		return newException("java/lang/NullPointerException", callerFrame);
}

/* j_charAtI
 *
 * Returns the character-content at a given
 * Position
 */

unsigned long JStringBuffer::j_charAtI(Frame *callerFrame) {
	unsigned long pos = callerFrame->pop();
	unsigned long me = callerFrame->pop();
	ObjectInfo *objInf = globalObjectStack->getObjectInfo(me);
	if(objInf) {
		unsigned long length = 0L;
		ObjectField *field = objInf->getField("<size>");
		if(field) length = field->getLong();
		if(pos >= length) return newException("java/lang/IndexOutOfBoundsException", callerFrame);
		unsigned short *content = NULL;
		field = objInf->getField("<content>");
		if(field) content = (unsigned short *)field->getGeneric();
		if(content)
			callerFrame->push(content[pos]);
		else
			return newException("java/lang/NullPointerException", callerFrame);
		return 0L;
	}
	else
		return newException("java/lang/NullPointerException", callerFrame);
}

/* j_deleteII
 *
 * Removes some content between two positions
 */

unsigned long JStringBuffer::j_deleteII(Frame *callerFrame) {
	unsigned long pEnd = callerFrame->pop();
	unsigned long pStart = callerFrame->pop();
	unsigned long me = callerFrame->pop();
	ObjectInfo *objInf = globalObjectStack->getObjectInfo(me);
	if(objInf) {
		unsigned long oldSize = 0L;
		unsigned short *oldContent = NULL;
		ObjectField *field = objInf->getField("<size>");
		if(field) oldSize = field->getLong();
		field = objInf->getField("<content>");
		if(field) oldContent = (unsigned short *)field->getGeneric();

		if((pStart >= oldSize) || (pEnd >= oldSize) || (pStart > pEnd)) return newException("java/lang/IndexOutOfBoundsException", callerFrame);

		if(oldContent)
			for(int i=0; i<oldSize - pEnd; i++) oldContent[pStart + i] = oldContent[pEnd + i];

		// Set new size
		field = objInf->getField("<size>");
		if(field) field->setLong(oldSize - (pEnd - pStart));

		callerFrame->push(me);
		return 0L;
	}
	else
		return newException("java/lang/NullPointerException", callerFrame);
}

/* j_deleteCharAtI
 *
 * Removes 1 character at a given position
 */

unsigned long JStringBuffer::j_deleteCharAtI(Frame *callerFrame) {
	unsigned long pos = callerFrame->pop();
	unsigned long me = callerFrame->pop();
	ObjectInfo *objInf = globalObjectStack->getObjectInfo(me);
	if(objInf) {
		unsigned long oldSize = 0L;
		unsigned short *oldContent = NULL;
		ObjectField *field = objInf->getField("<content>");
		if(field) oldContent = (unsigned short *)field->getGeneric();
		field = objInf->getField("<size>");
		if(field) oldSize = field->getLong();

		if(pos >= oldSize) return newException("java/lang/IndexOutOfBoundsException", callerFrame);

		for(int i=pos; i<oldSize-1; i++) oldContent[i] = oldContent[i+1];

		if(field) field->setLong(oldSize-1);

		callerFrame->push(me);
		return 0L;
	}
	else
		return newException("java/lang/NullPointerException", callerFrame);
}

/* j_ensureCapacityI
 *
 * Make sure that a minimum capacity is there
 * Does nothing, as this VM is using a slightly
 * different approach for StringBuffer
 */

unsigned long JStringBuffer::j_ensureCapacityI(Frame *callerFrame) {
	unsigned long param = callerFrame->pop();
	unsigned long me = callerFrame->pop();
	return 0L;
}

/* j_getCharsIIACI
 *
 * Get Characters into a char-array
 */

unsigned long JStringBuffer::j_getCharsIIACI(Frame *callerFrame) {
	unsigned long dstStart = callerFrame->pop();
	unsigned long dstRef   = callerFrame->pop();
	unsigned long srcEnd   = callerFrame->pop();
	unsigned long srcStart = callerFrame->pop();
	unsigned long me       = callerFrame->pop();
	ObjectInfo *objInf = globalObjectStack->getObjectInfo(me);
	ObjectInfo *arrInf = globalObjectStack->getObjectInfo(dstRef);
	if(objInf && arrInf) {
		unsigned long mySize = 0L;
		unsigned long arrSize = 0L;
		unsigned short *myContent = NULL;
		unsigned short *arrContent = NULL;
		ObjectField *field = objInf->getField("<size>");
		if(field) mySize = field->getLong();
		field = objInf->getField("<content>");
		if(field) myContent = (unsigned short *)field->getGeneric();
		field = arrInf->getField("<size>");
		if(field) arrSize = field->getLong();
		field = arrInf->getField("<content>");
		if(field) arrContent = (unsigned short *)field->getGeneric();

		if((srcStart > srcEnd) || (srcEnd > mySize) || (dstStart >= arrSize) || ((dstStart + srcEnd - srcStart) > arrSize)) return newException("java/lang/IndexOutOfBoundsException", callerFrame);

		if(arrContent && myContent) {
			for(int i=srcStart; i<srcEnd; i++)
				arrContent[dstStart + i - srcStart] = myContent[i];

			return 0L;
		}
		else
			return newException("java/lang/NullPointerException", callerFrame);
	}
	else
		return newException("java/lang/NullPointerException", callerFrame);
}

/* j_insertIZ
 *
 * Insert a Boolean at a given Position
 */

unsigned long JStringBuffer::j_insertIZ(Frame *callerFrame) {
	unsigned long param = callerFrame->pop();
	unsigned long pos = callerFrame->pop();
	unsigned long me = callerFrame->pop();

	// Get a SubString starting at the position
	callerFrame->push(me);
	callerFrame->push(pos);
	unsigned long exc = j_substringI(callerFrame);
	if(exc != 0L) return exc;
	unsigned long strRef = callerFrame->pop();

	// Truncate the remainder that we now have as a String
	callerFrame->push(me);
	callerFrame->push(pos);
	exc = j_setLengthI(callerFrame);
	if(exc != 0L) return exc;

	// Now append the parameter
	callerFrame->push(me);
	callerFrame->push(param);
	exc = j_appendZ(callerFrame);
	if(exc != 0L) return exc;

	// Finally, append remainder String
	callerFrame->push(me);
	callerFrame->push(strRef);
	exc = j_appendL2(callerFrame);
	if(exc != 0L) return exc;

	callerFrame->push(me);
	return 0L;
}

/* j_insertIC
 *
 * Insert a Char at a given Position
 */

unsigned long JStringBuffer::j_insertIC(Frame *callerFrame) {
	unsigned long param = callerFrame->pop();
	unsigned long pos = callerFrame->pop();
	unsigned long me = callerFrame->pop();

	// Get a SubString starting at the position
	callerFrame->push(me);
	callerFrame->push(pos);
	unsigned long exc = j_substringI(callerFrame);
	if(exc != 0L) return exc;
	unsigned long strRef = callerFrame->pop();

	// Truncate the remainder that we now have as a String
	callerFrame->push(me);
	callerFrame->push(pos);
	exc = j_setLengthI(callerFrame);
	if(exc != 0L) return exc;

	// Now append the parameter
	callerFrame->push(me);
	callerFrame->push(param);
	exc = j_appendC(callerFrame);
	if(exc != 0L) return exc;

	// Finally, append remainder String
	callerFrame->push(me);
	callerFrame->push(strRef);
	exc = j_appendL2(callerFrame);
	if(exc != 0L) return exc;

	callerFrame->push(me);
	return 0L;
}

/* j_insertIAC
 *
 * Insert an Array of Chars at a given Position
 */

unsigned long JStringBuffer::j_insertIAC(Frame *callerFrame) {
	unsigned long arrRef = callerFrame->pop();
	unsigned long pos = callerFrame->pop();
	unsigned long me = callerFrame->pop();

	// Get a SubString starting at the position
	callerFrame->push(me);
	callerFrame->push(pos);
	unsigned long exc = j_substringI(callerFrame);
	if(exc != 0L) return exc;
	unsigned long strRef = callerFrame->pop();

	// Truncate the remainder that we now have as a String
	callerFrame->push(me);
	callerFrame->push(pos);
	exc = j_setLengthI(callerFrame);
	if(exc != 0L) return exc;

	// Now append the parameter
	callerFrame->push(me);
	callerFrame->push(arrRef);
	exc = j_appendAC(callerFrame);
	if(exc != 0L) return exc;

	// Finally, append remainder String
	callerFrame->push(me);
	callerFrame->push(strRef);
	exc = j_appendL2(callerFrame);
	if(exc != 0L) return exc;

	callerFrame->push(me);
	return 0L;
}

/* j_insertIACII
 *
 * Insert an Array of Chars at a given Position
 */

unsigned long JStringBuffer::j_insertIACII(Frame *callerFrame) {
	unsigned long length = callerFrame->pop();
	unsigned long offset = callerFrame->pop();
	unsigned long arrRef = callerFrame->pop();
	unsigned long pos = callerFrame->pop();
	unsigned long me = callerFrame->pop();

	// Get a SubString starting at the position
	callerFrame->push(me);
	callerFrame->push(pos);
	unsigned long exc = j_substringI(callerFrame);
	if(exc != 0L) return exc;
	unsigned long strRef = callerFrame->pop();

	// Truncate the remainder that we now have as a String
	callerFrame->push(me);
	callerFrame->push(pos);
	exc = j_setLengthI(callerFrame);
	if(exc != 0L) return exc;

	// Now append the parameter
	callerFrame->push(me);
	callerFrame->push(arrRef);
	callerFrame->push(offset);
	callerFrame->push(length);
	exc = j_appendACII(callerFrame);
	if(exc != 0L) return exc;

	// Finally, append remainder String
	callerFrame->push(me);
	callerFrame->push(strRef);
	exc = j_appendL2(callerFrame);
	if(exc != 0L) return exc;

	callerFrame->push(me);
	return 0L;
}

/* j_insertID
 *
 * Insert a Double at a given Position
 */

unsigned long JStringBuffer::j_insertID(Frame *callerFrame) {
	unsigned long loVal = callerFrame->pop();
	unsigned long hiVal = callerFrame->pop();
	unsigned long pos = callerFrame->pop();
	unsigned long me = callerFrame->pop();

	// Get a SubString starting at the position
	callerFrame->push(me);
	callerFrame->push(pos);
	unsigned long exc = j_substringI(callerFrame);
	if(exc != 0L) return exc;
	unsigned long strRef = callerFrame->pop();

	// Truncate the remainder that we now have as a String
	callerFrame->push(me);
	callerFrame->push(pos);
	exc = j_setLengthI(callerFrame);
	if(exc != 0L) return exc;

	// Now append the parameter
	callerFrame->push(me);
	callerFrame->push(hiVal);
	callerFrame->push(loVal);
	exc = j_appendD(callerFrame);
	if(exc != 0L) return exc;

	// Finally, append remainder String
	callerFrame->push(me);
	callerFrame->push(strRef);
	exc = j_appendL2(callerFrame);
	if(exc != 0L) return exc;

	callerFrame->push(me);
	return 0L;
}

/* j_insertIF
 *
 * Insert a Float at a given Position
 */

unsigned long JStringBuffer::j_insertIF(Frame *callerFrame) {
	unsigned long flVal = callerFrame->pop();
	unsigned long pos = callerFrame->pop();
	unsigned long me = callerFrame->pop();

	// Get a SubString starting at the position
	callerFrame->push(me);
	callerFrame->push(pos);
	unsigned long exc = j_substringI(callerFrame);
	if(exc != 0L) return exc;
	unsigned long strRef = callerFrame->pop();

	// Truncate the remainder that we now have as a String
	callerFrame->push(me);
	callerFrame->push(pos);
	exc = j_setLengthI(callerFrame);
	if(exc != 0L) return exc;

	// Now append the parameter
	callerFrame->push(me);
	callerFrame->push(flVal);
	exc = j_appendF(callerFrame);
	if(exc != 0L) return exc;

	// Finally, append remainder String
	callerFrame->push(me);
	callerFrame->push(strRef);
	exc = j_appendL2(callerFrame);
	if(exc != 0L) return exc;

	callerFrame->push(me);
	return 0L;
}

/* j_insertII
 *
 * Insert an Integer at a given Position
 */

unsigned long JStringBuffer::j_insertII(Frame *callerFrame) {
	unsigned long param = callerFrame->pop();
	unsigned long pos = callerFrame->pop();
	unsigned long me = callerFrame->pop();

	// Get a SubString starting at the position
	callerFrame->push(me);
	callerFrame->push(pos);
	unsigned long exc = j_substringI(callerFrame);
	if(exc != 0L) return exc;
	unsigned long strRef = callerFrame->pop();

	// Truncate the remainder that we now have as a String
	callerFrame->push(me);
	callerFrame->push(pos);
	exc = j_setLengthI(callerFrame);
	if(exc != 0L) return exc;

	// Now append the parameter
	callerFrame->push(me);
	callerFrame->push(param);
	exc = j_appendI(callerFrame);
	if(exc != 0L) return exc;

	// Finally, append remainder String
	callerFrame->push(me);
	callerFrame->push(strRef);
	exc = j_appendL2(callerFrame);
	if(exc != 0L) return exc;

	callerFrame->push(me);
	return 0L;
}

/* j_insertIJ
 *
 * Insert a Long at a given Position
 */

unsigned long JStringBuffer::j_insertIJ(Frame *callerFrame) {
	unsigned long loVal = callerFrame->pop();
	unsigned long hiVal = callerFrame->pop();
	unsigned long pos = callerFrame->pop();
	unsigned long me = callerFrame->pop();

	// Get a SubString starting at the position
	callerFrame->push(me);
	callerFrame->push(pos);
	unsigned long exc = j_substringI(callerFrame);
	if(exc != 0L) return exc;
	unsigned long strRef = callerFrame->pop();

	// Truncate the remainder that we now have as a String
	callerFrame->push(me);
	callerFrame->push(pos);
	exc = j_setLengthI(callerFrame);
	if(exc != 0L) return exc;

	// Now append the parameter
	callerFrame->push(me);
	callerFrame->push(hiVal);
	callerFrame->push(loVal);
	exc = j_appendJ(callerFrame);
	if(exc != 0L) return exc;

	// Finally, append remainder String
	callerFrame->push(me);
	callerFrame->push(strRef);
	exc = j_appendL2(callerFrame);
	if(exc != 0L) return exc;

	callerFrame->push(me);
	return 0L;
}

/* j_insertIL
 *
 * Insert an Object at a given Position
 */

unsigned long JStringBuffer::j_insertIL(Frame *callerFrame) {
	unsigned long objRef = callerFrame->pop();
	unsigned long pos = callerFrame->pop();
	unsigned long me = callerFrame->pop();

	// Get a SubString starting at the position
	callerFrame->push(me);
	callerFrame->push(pos);
	unsigned long exc = j_substringI(callerFrame);
	if(exc != 0L) return exc;
	unsigned long strRef = callerFrame->pop();

	// Truncate the remainder that we now have as a String
	callerFrame->push(me);
	callerFrame->push(pos);
	exc = j_setLengthI(callerFrame);
	if(exc != 0L) return exc;

	// Now append the parameter
	callerFrame->push(me);
	callerFrame->push(objRef);
	exc = j_appendL(callerFrame);
	if(exc != 0L) return exc;

	// Finally, append remainder String
	callerFrame->push(me);
	callerFrame->push(strRef);
	exc = j_appendL2(callerFrame);
	if(exc != 0L) return exc;

	callerFrame->push(me);
	return 0L;
}

/* j_insertIL2
 *
 * Insert a String at a given Position
 */

unsigned long JStringBuffer::j_insertIL2(Frame *callerFrame) {
	unsigned long strRef = callerFrame->pop();
	unsigned long pos = callerFrame->pop();
	unsigned long me = callerFrame->pop();

	// Get a SubString starting at the position
	callerFrame->push(me);
	callerFrame->push(pos);
	unsigned long exc = j_substringI(callerFrame);
	if(exc != 0L) return exc;
	unsigned long strRef2 = callerFrame->pop();

	// Truncate the remainder that we now have as a String
	callerFrame->push(me);
	callerFrame->push(pos);
	exc = j_setLengthI(callerFrame);
	if(exc != 0L) return exc;

	// Now append the parameter
	callerFrame->push(me);
	callerFrame->push(strRef);
	exc = j_appendL2(callerFrame);
	if(exc != 0L) return exc;

	// Finally, append remainder String
	callerFrame->push(me);
	callerFrame->push(strRef2);
	exc = j_appendL2(callerFrame);
	if(exc != 0L) return exc;

	callerFrame->push(me);
	return 0L;
}

/* j_length
 *
 * Returns the current length of the StringBuffer
 */

unsigned long JStringBuffer::j_length(Frame *callerFrame) {
	unsigned long me = callerFrame->pop();
	ObjectInfo *objInf = globalObjectStack->getObjectInfo(me);
	if(objInf) {
		ObjectField *field = objInf->getField("<size>");
		if(field)
			callerFrame->push(field->getLong());
		else
			callerFrame->push(0L);
		return 0L;
	}
	else
		return newException("java/lang/NullPointerException", callerFrame);
}

/* j_replaceIIL
 *
 * Replaces a substring with another String
 */

unsigned long JStringBuffer::j_replaceIIL(Frame *callerFrame) {
	unsigned long strRef = callerFrame->pop();
	unsigned long pEnd   = callerFrame->pop();
	unsigned long pStart = callerFrame->pop();
	unsigned long me = callerFrame->pop();

	// Get a SubString starting at the position
	callerFrame->push(me);
	callerFrame->push(pEnd);
	unsigned long exc = j_substringI(callerFrame);
	if(exc != 0L) return exc;
	unsigned long strRef2 = callerFrame->pop();

	// Truncate the remainder that we now have as a String
	callerFrame->push(me);
	callerFrame->push(pStart);
	exc = j_setLengthI(callerFrame);
	if(exc != 0L) return exc;

	// Now append the parameter
	callerFrame->push(me);
	callerFrame->push(strRef);
	exc = j_appendL2(callerFrame);
	if(exc != 0L) return exc;

	// Finally, append remainder String
	callerFrame->push(me);
	callerFrame->push(strRef2);
	exc = j_appendL2(callerFrame);
	if(exc != 0L) return exc;

	callerFrame->push(me);
	return 0L;
}

/* j_reverse
 *
 * Reverses the String
 */

unsigned long JStringBuffer::j_reverse(Frame *callerFrame) {
	unsigned long me = callerFrame->pop();
	ObjectInfo *objInf = globalObjectStack->getObjectInfo(me);
	if(objInf) {
		unsigned long mySize = 0L;
		unsigned short *myContent = NULL;
		ObjectField *field = objInf->getField("<size>");
		if(field) mySize = field->getLong();
		field = objInf->getField("<content>");
		if(field) myContent = (unsigned short *)field->getGeneric();

		for(int i=0; i<((mySize/2)+1); i++) {
			unsigned short help = myContent[i];
			myContent[i] = myContent[mySize-i-1];
			myContent[mySize-i-1] = help;
		}

		callerFrame->push(me);
		return 0L;
	}
	else
		return newException("java/lang/NullPointerException", callerFrame);
}

/* j_setCharAtIC
 *
 * Sets a certain character
 */

unsigned long JStringBuffer::j_setCharAtIC(Frame *callerFrame) {
	unsigned long ch  = callerFrame->pop();
	unsigned long pos = callerFrame->pop();
	unsigned long me  = callerFrame->pop();
	ObjectInfo *objInf = globalObjectStack->getObjectInfo(me);
	if(objInf) {
		unsigned long mySize = 0L;
		unsigned short *myContent = NULL;
		ObjectField *field = objInf->getField("<size>");
		if(field) mySize = field->getLong();
		field = objInf->getField("<content>");
		if(field) myContent = (unsigned short *)field->getGeneric();

		if(pos >= mySize) return newException("java/lang/IndexOutOfBoundsException", callerFrame);
		myContent[pos] = (unsigned short)ch;

		return 0L;
	}
}

/* j_setLengthI
 *
 * Sets a new length ?!?!?!
 */

unsigned long JStringBuffer::j_setLengthI(Frame *callerFrame) {
	unsigned long len = callerFrame->pop();
	unsigned long me  = callerFrame->pop();
	ObjectInfo *objInf = globalObjectStack->getObjectInfo(me);
	if(objInf) {
		unsigned long oldSize = 0L;
		unsigned short *oldContent = NULL;
		unsigned short *newContent = NULL;
		ObjectField *field = objInf->getField("<size>");
		if(field) oldSize = field->getLong();

		if(len <= oldSize) {
			if(field) field->setLong(len);
			return 0L;
		}
		else {
			field = objInf->getField("<content>");
			if(field) oldContent = (unsigned short *)field->getGeneric();
			newContent = new unsigned short[len];
			if(!newContent) return newException("java/lang/OutOfMemoryError", callerFrame);
			int i=0;
			if(oldContent) {
				for(i=0; i<oldSize; i++) newContent[i] = oldContent[i];
				for(i=oldSize; i<len; i++) newContent[i] = 0;
			}
			else
				for(i=0; i<len; newContent[i++] = 0);

			if(field) field->setGeneric((char *)newContent);
			if(oldContent)	delete[] oldContent;

			field = objInf->getField("<size>");
			if(field) field->setLong(len);

			return 0L;
		}
	}
	else
		return newException("java/lang/NullPointerException", callerFrame);
}

/* j_substringI
 *
 * Returns a Substring
 */

unsigned long JStringBuffer::j_substringI(Frame *callerFrame) {
	unsigned long pStart = callerFrame->pop();
	unsigned long me = callerFrame->pop();
	ObjectInfo *objInf = globalObjectStack->getObjectInfo(me);
	JString *strCl = (JString *)globalClassStack->getClass("java/lang/String");
	if(objInf) {
		unsigned long mySize = 0L;
		unsigned short *myContent = NULL;
		unsigned short *strContent = NULL;
		ObjectField *field = objInf->getField("<size>");
		if(field) mySize = field->getLong();
		field = objInf->getField("<content>");
		if(field) myContent = (unsigned short *)field->getGeneric();

		if(pStart > mySize) return newException("java/lang/StringIndexOutOfBoundsException", callerFrame);

		unsigned long strRef = strCl->instantiate();
		ObjectInfo *strInf = globalObjectStack->getObjectInfo(strRef);
		if(!strInf) return newException("java/lang/OutOfMemoryError", callerFrame);

		field = strInf->getField("<length>");
		if(field) field->setLong(mySize - pStart);
		strContent = new unsigned short[mySize - pStart];

		for(int i=0; i<mySize-pStart; i++) strContent[i] = myContent[pStart + i];

		field = strInf->getField("<content>");
		if(field) field->setGeneric((char *)strContent);

		callerFrame->push(strRef);
		return 0L;
	}
	else
		return newException("java/lang/NullPointerException", callerFrame);
}

/* j_substringII
 *
 * Returns a Substring
 */

unsigned long JStringBuffer::j_substringII(Frame *callerFrame) {
	unsigned long pEnd   = callerFrame->pop();
	unsigned long pStart = callerFrame->pop();
	unsigned long me = callerFrame->pop();
	ObjectInfo *objInf = globalObjectStack->getObjectInfo(me);
	JString *strCl = (JString *)globalClassStack->getClass("java/lang/String");
	if(objInf) {
		unsigned long mySize = 0L;
		unsigned short *myContent = NULL;
		unsigned short *strContent = NULL;
		ObjectField *field = objInf->getField("<size>");
		if(field) mySize = field->getLong();
		field = objInf->getField("<content>");
		if(field) myContent = (unsigned short *)field->getGeneric();

		if((pStart > pEnd) || (pEnd > mySize)) return newException("java/lang/StringIndexOutOfBoundsException", callerFrame);

		unsigned long strRef = strCl->instantiate();
		ObjectInfo *strInf = globalObjectStack->getObjectInfo(strRef);
		if(!strInf) return newException("java/lang/OutOfMemoryError", callerFrame);

		field = strInf->getField("<length>");
		if(field) field->setLong(pEnd - pStart);
		strContent = new unsigned short[pEnd - pStart];

		for(int i=0; i<pEnd-pStart; i++) strContent[i] = myContent[pStart + i];

		field = strInf->getField("<content>");
		if(field) field->setGeneric((char *)strContent);

		callerFrame->push(strRef);
		return 0L;
	}
	else
		return newException("java/lang/NullPointerException", callerFrame);
}

/* j_toString
 *
 * Returns the content as String
 */

unsigned long JStringBuffer::j_toString(Frame *callerFrame) {
	callerFrame->push(0L);
	return j_substringI(callerFrame);
}

//>
/*
 * JJJJJ TTTTT H   H RRRR   OOO  W   W  AAA  BBBB  L     EEEEE
 *     J   T   H   H R   R O   O W   W A   A B   B L     E
 *     J   T   HHHHH RRRR  O   O W W W AAAAA BBBB  L     EEE
 * J   J   T   H   H R   R O   O WW WW A   A B   B L     E
 *  JJJ    T   H   H R   R  OOO  W   W A   A BBBB  LLLLL EEEEE
 */
//<

JThrowable::JThrowable() {
	JavaStream *myStream = new JavaFileStream("java/lang/Throwable.class");
	load(myStream);
	delete myStream;
}

JThrowable::~JThrowable() {
	// Do nothing
}

unsigned long JThrowable::runMethod(char *methodName, Frame *callerFrame) {
	if(!(status & JAVA_STATUS_INITIALIZED)) initialize();
#ifdef JDEBUG
	if(debug) {
		Forbid();
		printf("Running JThrowable::%s\n", methodName);
		Permit();
	}
#endif
	if(!strcmp(methodName, "<clinit>()V")) return j_clinit(callerFrame);
	if(!strcmp(methodName, "<init>()V")) return j_init(callerFrame);
	if(!strcmp(methodName, "<init>(Ljava/lang/String;)V")) return j_initL(callerFrame);

	if(!strcmp(methodName, "fillInStackTrace()Ljava/lang/Throwable;")) return j_fillInStackTrace(callerFrame);
	if(!strcmp(methodName, "getLocalizedMessage()Ljava/lang/String;")) return j_getLocalizedMessage(callerFrame);
	if(!strcmp(methodName, "getMessage()Ljava/lang/String;")) return j_getMessage(callerFrame);
	if(!strcmp(methodName, "printStackTrace()V")) return j_printStackTrace(callerFrame);
	if(!strcmp(methodName, "printStackTrace(Ljava/io/PrintStream;)V")) return j_printStackTraceL(callerFrame);
	if(!strcmp(methodName, "printStackTrace(Ljava/io/PrintWriter;)V")) return j_printStackTraceL2(callerFrame);
	if(!strcmp(methodName, "toString()Ljava/lang/String;")) return j_toString(callerFrame);
	return Java::runMethod(methodName, callerFrame);
}

/* j_clinit
 *
 * Initialize the class
 */

unsigned long JThrowable::j_clinit(Frame *callerFrame) {
	return 0L;
}

/* j_init
 *
 * Initialize class
 */

unsigned long JThrowable::j_init(Frame *callerFrame) {
	unsigned long me = callerFrame->pop();
	ObjectInfo *objInf = globalObjectStack->getObjectInfo(me);
	if(objInf) {
		objInf->addField("<message>", "Ljava/lang/String;");
		ObjectField *field = objInf->getField("<message>");
		if(field) {
			JString *strCl = (JString *)globalClassStack->getClass("java/lang/String");
			unsigned long strRef = strCl->instantiate();
			strCl->initStringFromCString(strRef, "Exception");
			field->setLong(strRef);
		}
		return 0L;
	}
	else
		return newException("java/lang/NullPointerException", callerFrame);
}

/* j_initL
 *
 * Initialize Class with message
 */

unsigned long JThrowable::j_initL(Frame *callerFrame) {
	unsigned long strRef = callerFrame->pop();
	unsigned long me = callerFrame->pop();
	ObjectInfo *objInf = globalObjectStack->getObjectInfo(me);
	if(objInf) {
		objInf->addField("<message>", "Ljava/lang/String;");
		ObjectField *field = objInf->getField("<message>");
		if(field) field->setLong(strRef);
		return 0L;
	}
	else
		return newException("java/lang/NullPointerException", callerFrame);
}

/* j_fillInStackTrace
 *
 * Fills the stack trace .... hmmm
 */

unsigned long JThrowable::j_fillInStackTrace(Frame *callerFrame) {
	unsigned long me = callerFrame->pop();
	// COME BACK !!!!
	callerFrame->push(me);
	return 0;
}

/* j_getLocalizedMessage
 *
 * Returns the message localized
 */

unsigned long JThrowable::j_getLocalizedMessage(Frame *callerFrame) {
	// COME BACK !!!!
	return j_getMessage(callerFrame);
}

/* j_getMessage
 *
 * Returns the MEssage
 */

unsigned long JThrowable::j_getMessage(Frame *callerFrame) {
	unsigned long me = callerFrame->pop();
	ObjectInfo *objInf = globalObjectStack->getObjectInfo(me);
	if(objInf) {
		ObjectField *field = objInf->getField("<message>");
		if(field)
			callerFrame->push(field->getLong());
		else
			callerFrame->push(0xFF000000L);
		return 0L;
	}
	else
		return newException("java/lang/NullPointerException", callerFrame);
}

/* j_printStackTrace
 *
 * Prints Stack Trace !
 */

unsigned long JThrowable::j_printStackTrace(Frame *callerFrame) {
	unsigned long me = callerFrame->pop();
	// COME BACK !!!!
	return 0L;
}

/* j_printStackTraceL
 *
 * Prints Stack Trace to Stream !
 */

unsigned long JThrowable::j_printStackTraceL(Frame *callerFrame) {
	unsigned long streamRef = callerFrame->pop();
	unsigned long me = callerFrame->pop();
	// COME BACK !!!!
	return 0L;
}

/* j_printStackTraceL2
 *
 * Prints Stack Trace to printwriter !
 */

unsigned long JThrowable::j_printStackTraceL2(Frame *callerFrame) {
	unsigned long wrtRef = callerFrame->pop();
	unsigned long me = callerFrame->pop();
	// COME BACK !!!!
	return 0L;
}

/* j_toString
 *
 * Converts to String
 */

unsigned long JThrowable::j_toString(Frame *callerFrame) {
	return j_getMessage(callerFrame);
}

//>

/*
 * JJJJJ TTTTT H   H RRRR  EEEEE  AAA  DDDD
 *     J   T   H   H R   R E     A   A D   D
 *     J   T   HHHHH RRRR  EEE   AAAAA D   D
 * J   J   T   H   H R   R E     A   A D   D
 *  JJJ    T   H   H R   R EEEEE A   A DDDD
 */
//<
JThread::JThread() : Java() {
	JavaStream *myStream = new JavaFileStream("java/lang/Thread.class");
	load(myStream);
	delete myStream;
}

JThread::JThread(int noload) : Java() {
	// Do nothing !!!!
}

JThread::~JThread() {
	// Do Nothing (yet)
}

unsigned long JThread::runMethod(char *methodName, Frame *callerFrame) {
	if(!(status & JAVA_STATUS_INITIALIZED)) initialize();
#ifdef JDEBUG
	if(debug) {
		Forbid();
		printf("Running JThread::%s\n", methodName);
		Permit();
	}
#endif
	if(!strcmp(methodName, "<clinit>()V")) return j_clinit(callerFrame);
	if(!strcmp(methodName, "<init>()V")) return j_init(callerFrame);
	if(!strcmp(methodName, "<init>(Ljava/lang/Runnable;)V")) return j_initL(callerFrame);
	if(!strcmp(methodName, "<init>(Ljava/lang/Runnable;Ljava/lang/String;)V")) return j_initLL(callerFrame);
	if(!strcmp(methodName, "<init>(Ljava/lang/String;)V")) return j_initL2(callerFrame);
	if(!strcmp(methodName, "<init>(Ljava/lang/ThreadGroup;Ljava/lang/Runnable;)V")) return j_initLL2(callerFrame);
	if(!strcmp(methodName, "<init>(Ljava/lang/ThreadGroup;Ljava/lang/Runnable;Ljava/lang/String;)V")) return j_initLLL(callerFrame);
	if(!strcmp(methodName, "<init>(Ljava/lang/ThreadGroup;Ljava/lang/String;)V")) return j_initLL3(callerFrame);

	if(!strcmp(methodName, "activeCount()I")) return j_activeCount(callerFrame);
	if(!strcmp(methodName, "checkAccess()V")) return j_checkAccess(callerFrame);
	if(!strcmp(methodName, "countStackFrames()I")) return j_countStackFrames(callerFrame);
	if(!strcmp(methodName, "currentThread()Ljava/lang/Thread;")) return j_currentThread(callerFrame);
	if(!strcmp(methodName, "destroy()V")) return j_destroy(callerFrame);
	if(!strcmp(methodName, "dumpStack()V")) return j_dumpStack(callerFrame);
	if(!strcmp(methodName, "enumerate([Ljava/lang/Thread;)I")) return j_enumerateAL(callerFrame);
	if(!strcmp(methodName, "getContextClassLoader()Ljava/lang/ClassLoader;")) return j_getContextClassLoader(callerFrame);
	if(!strcmp(methodName, "getName()Ljava/lang/String;")) return j_getName(callerFrame);
	if(!strcmp(methodName, "getPriority()I")) return j_getPriority(callerFrame);
	if(!strcmp(methodName, "getThreadGroup()Ljava/lang/ThreadGroup;")) return j_getThreadGroup(callerFrame);
	if(!strcmp(methodName, "interrupt()V")) return j_interrupt(callerFrame);
	if(!strcmp(methodName, "interrupted()Z")) return j_interrupted(callerFrame);
	if(!strcmp(methodName, "isAlive()Z")) return j_isAlive(callerFrame);
	if(!strcmp(methodName, "isDaemon()Z")) return j_isDaemon(callerFrame);
	if(!strcmp(methodName, "isInterrupted()Z")) return j_isInterrupted(callerFrame);
	if(!strcmp(methodName, "join()V")) return j_join(callerFrame);
	if(!strcmp(methodName, "join(J)V")) return j_joinJ(callerFrame);
	if(!strcmp(methodName, "join(JI)V")) return j_joinJI(callerFrame);
	if(!strcmp(methodName, "resume()V")) return j_resume(callerFrame);
	if(!strcmp(methodName, "run()V")) return j_run(callerFrame);
	if(!strcmp(methodName, "setContextClassLoader(Ljava/lang/ClassLoader;)V")) return j_setContextClassLoaderL(callerFrame);
	if(!strcmp(methodName, "setDaemon(Z)V")) return j_setDaemonZ(callerFrame);
	if(!strcmp(methodName, "setName(Ljava/lang/String;)V")) return j_setNameL(callerFrame);
	if(!strcmp(methodName, "setPriority(I)V")) return j_setPriorityI(callerFrame);
	if(!strcmp(methodName, "sleep(J)V")) return j_sleepJ(callerFrame);
	if(!strcmp(methodName, "sleep(JI)V")) return j_sleepJI(callerFrame);
	if(!strcmp(methodName, "start()V")) return j_start(callerFrame);
	if(!strcmp(methodName, "stop()V")) return j_stop(callerFrame);
	if(!strcmp(methodName, "stop(Ljava/lang/Throwable;)V")) return j_stopL(callerFrame);
	if(!strcmp(methodName, "suspend()V")) return j_suspend(callerFrame);
	if(!strcmp(methodName, "toString()Ljava/lang/String;")) return j_toString(callerFrame);
	if(!strcmp(methodName, "yield()V")) return j_yield(callerFrame);

	return Java::runMethod(methodName, callerFrame);
}

void JThread::addObjectFields(ObjectInfo *objInstance) {
	if(objInstance) {
		objInstance->addField("<invokation>", "G");
		objInstance->addField("<name>", "G");
		objInstance->addField("<target>", "G");
		objInstance->addField("<group>", "G");
		objInstance->addField("<running>", "Z");
	}
}

/* j_clinit
 *
 * Necessary for the VM to run
 */

unsigned long JThread::j_clinit(Frame *callerFrame) {
	ObjectInfo *objInf = globalObjectStack->getObjectInfo(classHashRef);
	if(objInf) {
		ObjectField *field = objInf->getField("MAX_PRIORITY");
		if(field) field->setLong(10L);
		field = objInf->getField("MIN_PRIORITY");
		if(field) field->setLong(0L);
		field = objInf->getField("NORM_PRIORITY");
		if(field) field->setLong(5L);
	}
	else
		return newException("java/lang/NullPointerException", callerFrame);
	return 0L;
}

/* j_init
 *
 * Initialize the object
 */

unsigned long JThread::j_init(Frame *callerFrame) {
	unsigned long me = callerFrame->pop();	// ->this

	ObjectInfo *objInf = globalObjectStack->getObjectInfo(me);
	if(objInf) {
		ObjectField *field = objInf->getField("<invokation>");
		if(field) field->setLong(1L);	// 1 = invoke yourself !!!
	}

	return 0L;
}

unsigned long JThread::j_initL(Frame *callerFrame) {
	unsigned long target = callerFrame->pop();
	unsigned long me     = callerFrame->pop();

	ObjectInfo *objInf = globalObjectStack->getObjectInfo(me);
	if(objInf) {
		ObjectField *field = objInf->getField("<invokation>");
		if(field) field->setLong(2L);	// 2 = invoke target !!!
		field = objInf->getField("<target>");
		if(field) field->setLong(target);
	}

	return 0L;
}

unsigned long JThread::j_initLL(Frame *callerFrame) {
	unsigned long name   = callerFrame->pop();
	unsigned long target = callerFrame->pop();
	unsigned long me     = callerFrame->pop();

	ObjectInfo *objInf = globalObjectStack->getObjectInfo(me);
	if(objInf) {
		ObjectField *field = objInf->getField("<invokation>");
		if(field) field->setLong(2L);	// 2 = invoke target !!!
		field = objInf->getField("<target>");
		if(field) field->setLong(target);
		field = objInf->getField("<name>");
		if(field) field->setLong(name);
	}

	return 0L;
}

unsigned long JThread::j_initL2(Frame *callerFrame) {
	unsigned long name = callerFrame->pop();
	unsigned long me   = callerFrame->pop();

	ObjectInfo *objInf = globalObjectStack->getObjectInfo(me);
	if(objInf) {
		ObjectField *field = objInf->getField("<invokation>");
		if(field) field->setLong(1L);	// 1 = invoke yourself !!!
		field = objInf->getField("<name>");
		if(field) field->setLong(name);
	}

	return 0L;
}

unsigned long JThread::j_initLL2(Frame *callerFrame) {
	unsigned long target = callerFrame->pop();
	unsigned long group  = callerFrame->pop();
	unsigned long me     = callerFrame->pop();

	ObjectInfo *objInf = globalObjectStack->getObjectInfo(me);
	if(objInf) {
		ObjectField *field = objInf->getField("<invokation>");
		if(field) field->setLong(2L);	// 2 = invoke targtet !!!
		field = objInf->getField("<target>");
		if(field) field->setLong(target);
		field = objInf->getField("<group>");
		if(field) field->setLong(group);
	}

	return 0L;
}

unsigned long JThread::j_initLLL(Frame *callerFrame) {
	unsigned long name   = callerFrame->pop();
	unsigned long target = callerFrame->pop();
	unsigned long group  = callerFrame->pop();
	unsigned long me     = callerFrame->pop();

	ObjectInfo *objInf = globalObjectStack->getObjectInfo(me);
	if(objInf) {
		ObjectField *field = objInf->getField("<invokation>");
		if(field) field->setLong(2L);	// 2 = invoke target !!!
		field = objInf->getField("<name>");
		if(field) field->setLong(name);
		field = objInf->getField("<target>");
		if(field) field->setLong(target);
		field = objInf->getField("<group>");
		if(field) field->setLong(group);
	}

	return 0L;
}

unsigned long JThread::j_initLL3(Frame *callerFrame) {
	unsigned long name  = callerFrame->pop();
	unsigned long group = callerFrame->pop();
	unsigned long me    = callerFrame->pop();

	ObjectInfo *objInf = globalObjectStack->getObjectInfo(me);
	if(objInf) {
		ObjectField *field = objInf->getField("<invokation>");
		if(field) field->setLong(1L);	// 1 = invoke yourself !!!
		field = objInf->getField("<name>");
		if(field) field->setLong(name);
		field = objInf->getField("<group>");
		if(field) field->setLong(group);
	}

	return 0L;
}

/* j_activeCount
 *
 * Returns the current number of active Threads
 * in this thread|s thread group
 */

unsigned long JThread::j_activeCount(Frame *callerFrame) {
	unsigned long threadHash = callerFrame->getThreadHash();
	ObjectInfo *thrInf = globalObjectStack->getObjectInfo(threadHash);

	if(thrInf) {
		Java *thrCl = thrInf->getClassHandler();
		if(thrCl) {
			callerFrame->push(threadHash);
			unsigned long exc = thrCl->runMethod("getThreadGroup()Ljava/lang/ThreadGroup;", callerFrame);
			if(exc != 0L) return exc;
			exc = callerFrame->pop();
			if(exc == 0xFF000000L) {
				callerFrame->push(0L);
				return 0L;
			}
			else {
				ObjectInfo *thgInf = globalObjectStack->getObjectInfo(exc);
				if(thgInf) {
					Java *thgCl = thgInf->getClassHandler();
					if(thgCl) {
						callerFrame->push(exc);
						return thgCl->runMethod("activeCount()I", callerFrame);
					}
					else
						return newException("java/lang/NullPointerException", callerFrame);
				}
				else
					return newException("java/lang/NullPointerException", callerFrame);
			}
		}
		else
			return newException("java/lang/NullPointerException", callerFrame);
	}
	else
		return newException("java/lang/NullPointerException", callerFrame);
}

/* j_checkAccess
 *
 * Determines if the currently running Thread has
 * permission to modify this thread
 */

unsigned long JThread::j_checkAccess(Frame *callerFrame) {
	unsigned long me = callerFrame->pop();
	// COME BACK !!!! implement security mechanisms
	return 0L;
}

/* j_countStackFrames
 *
 * DEPRECATED
 */

unsigned long JThread::j_countStackFrames(Frame *callerFrame) {
	unsigned long me = callerFrame->pop();
	callerFrame->push(1L);	// This is incorrect !!!!
	return 0L;
}

/* j_currentThread
 *
 * Returns a reference to the currently executing
 * Thread object
 */

unsigned long JThread::j_currentThread(Frame *callerFrame) {
	callerFrame->push(callerFrame->getThreadHash());
	return 0L;
}

/* j_destroy
 *
 * Destroys this thread, without any cleanup
 */

unsigned long JThread::j_destroy(Frame *callerFrame) {
	unsigned long me = callerFrame->pop();
	// COME BACK !!!!
	return 0L;
}

/* j_dumpStack
 *
 * Prints a Stack Trace of the current Thread
 * not implemented !!!
 */

unsigned long JThread::j_dumpStack(Frame *callerFrame) {
	return 0L;
}

/* j_enumerateAL
 *
 * Copies into the array every active thread in
 * this thread's group and its subgroups
 */

unsigned long JThread::j_enumerateAL(Frame *callerFrame) {
	unsigned long arrayRef = callerFrame->pop();
	unsigned long threadHash = callerFrame->getThreadHash();
	ObjectInfo *thrInf = globalObjectStack->getObjectInfo(threadHash);

	if(thrInf) {
		Java *thrCl = thrInf->getClassHandler();
		if(thrCl) {
			callerFrame->push(threadHash);
			unsigned long exc = thrCl->runMethod("getThreadGroup()Ljava/lang/ThreadGroup;", callerFrame);
			if(exc != 0L) return exc;
			exc = callerFrame->pop();
			ObjectInfo *thgInf = globalObjectStack->getObjectInfo(exc);
			if(thgInf) {
				Java *thgCl = thgInf->getClassHandler();
				if(thgCl) {
					callerFrame->push(exc);
					callerFrame->push(arrayRef);
					return thgCl->runMethod("enumerate([Ljava/lang/Thread;)I", callerFrame);
				}
				else
					return newException("java/lang/NullPointerException", callerFrame);
			}
			else
				return newException("java/lang/NullPointerException", callerFrame);
		}
		else
			return newException("java/lang/NullPointerException", callerFrame);
	}
	else
		return newException("java/lang/NullPointerException", callerFrame);
}

/* j_getContextClassLoader
 *
 * Returns the Context Class Loader fot this
 * Thread
 */

unsigned long JThread::j_getContextClassLoader(Frame *callerFrame) {
	unsigned long me = callerFrame->pop();
	ObjectInfo *objInf = globalObjectStack->getObjectInfo(me);
	if(objInf) {
		ObjectField *field = objInf->getField("contextClassLoader");
		if(field)
			callerFrame->push(field->getLong());
		else
			callerFrame->push(0xFF000000L);
		return 0L;
	}
	else
		return newException("java/lang/NullPointerException", callerFrame);
}

/* j_getName
 *
 * Returns this Thread's name
 */

unsigned long JThread::j_getName(Frame *callerFrame) {
	unsigned long me = callerFrame->pop();
	ObjectInfo *objInf = globalObjectStack->getObjectInfo(me);
	if(objInf) {
		ObjectField *field = objInf->getField("name");
		if(field) {
			Java *strCl = globalClassStack->getClass("java/lang/String");
			unsigned long strRef = strCl->instantiate();
			callerFrame->push(strRef);
			callerFrame->push(field->getLong());
			unsigned long exc = strCl->runMethod("<init>([C)V", callerFrame);
			if(exc != 0L) return exc;
			callerFrame->push(strRef);
			return 0L;
		}
		else
			return newException("java/lang/NullPointerException", callerFrame);
	}
	else
		return newException("java/lang/NullPointerException", callerFrame);
}

/* j_getPriority
 *
 * Returns this thread's priority
 */

unsigned long JThread::j_getPriority(Frame *callerFrame) {
	unsigned long me = callerFrame->pop();
	ObjectInfo *objInf = globalObjectStack->getObjectInfo(me);
	if(objInf) {
		ObjectField *field = objInf->getField("priority");
		if(field) {
			callerFrame->push(field->getLong());
			return 0L;
		}
		else
			return newException("java/lang/NullPointerException", callerFrame);
	}
	else
		return newException("java/lang/NullPointerException", callerFrame);
}

/* j_getThreadGroup
 *
 * Returns the thread group to which this thread
 * belongs
 */

unsigned long JThread::j_getThreadGroup(Frame *callerFrame) {
	unsigned long me = callerFrame->pop();
	ObjectInfo *objInf = globalObjectStack->getObjectInfo(me);
	if(objInf) {
		ObjectField *field = objInf->getField("group");
		if(field)
			callerFrame->push(field->getLong());
		else
			return newException("java/lang/NullPointerException", callerFrame);
	}
	else
		return newException("java/lang/NullPointerException", callerFrame);
	return 0L;
}

/* j_interrupt
 *
 * Interrupt this thread
 */

unsigned long JThread::j_interrupt(Frame *callerFrame) {
	unsigned long me = callerFrame->pop();
	// COME BACK !!!!
	return 0L;
}

/* j_interrupted
 *
 * Tests wether the current thread has been
 * interruptes
 */

unsigned long JThread::j_interrupted(Frame *callerFrame) {
	// COME BACK !!!!
	callerFrame->push(0L);
	return 0L;
}

/* j_isAlive
 *
 * Tests if this thread is alive
 */

unsigned long JThread::j_isAlive(Frame *callerFrame) {
	unsigned long me = callerFrame->pop();
	// COME BACK !!!!
	callerFrame->push(1L);
	return 0L;
}

/* j_isDaemon
 *
 * Tests if this thread is a daemon thread
 */

unsigned long JThread::j_isDaemon(Frame *callerFrame) {
	unsigned long me = callerFrame->pop();
	ObjectInfo *objInf = globalObjectStack->getObjectInfo(me);
	if(objInf) {
		ObjectField *field = objInf->getField("daemon");
		if(field)
			callerFrame->push(field->getLong());
		else
			callerFrame->push(0L);
		return 0L;
	}
	else
		return newException("java/lang/NullPointerException", callerFrame);
}

/* j_isInterrupted
 *
 * Tests wether this Thread has been interrupted
 */

unsigned long JThread::j_isInterrupted(Frame *callerFrame) {
	unsigned long me = callerFrame->pop();
	// COME BACK !!!!
	callerFrame->push(0L);
	return 0L;
}

/* j_join
 *
 * Waits for this thread to die
 */

unsigned long JThread::j_join(Frame *callerFrame) {
	unsigned long me = callerFrame->pop();
	ObjectInfo *objInf = globalObjectStack->getObjectInfo(me);
	if(objInf) {
		ObjectField *field = objInf->getField("<running>");
		if(field) {
			while(field->getLong()) {
				Delay(5);	// Wait 1/10 of a second to save processor time!
			}
		}
	}
	else
		return newException("java/lang/NullPointerException", callerFrame);
}

/* j_joinJ
 *
 * Waits for at most a number of milliseconds
 * for this thread to die
 */

unsigned long JThread::j_joinJ(Frame *callerFrame) {
	unsigned long loVal = callerFrame->pop();
	unsigned long hiVal = callerFrame->pop();
	unsigned long me = callerFrame->pop();
	int forever = 0;
	if((loVal == 0L) && (hiVal == 0L)) {
		forever = 1;
		loVal = 1L;
	}
	ObjectInfo *objInf = globalObjectStack->getObjectInfo(me);
	if(objInf) {
		ObjectField *field = objInf->getField("<running>");
		if(field) {
			while(field->getLong() && loVal && hiVal) {
				Delay(5);	// Wait 1/10 of a second to save processor time!
				if(!forever) {
					for(int i=0; i<100; i++) {
						loVal--;
						if(loVal == 0xFFFFFFFFL) hiVal--;
					}
				}
			}
		}
	}
	else
		return newException("java/lang/NullPointerException", callerFrame);
}

/* j_joinJI
 *
 * Waits at most a number of millis and nanos
 * for this thread to die
 */

unsigned long JThread::j_joinJI(Frame *callerFrame) {
	unsigned long nanos = callerFrame->pop();
	unsigned long loVal = callerFrame->pop();
	unsigned long hiVal = callerFrame->pop();
	unsigned long me = callerFrame->pop();
	int forever = 0;
	if((loVal == 0L) && (hiVal == 0L)) {
		forever = 1;
		loVal = 1L;
	}
	ObjectInfo *objInf = globalObjectStack->getObjectInfo(me);
	if(objInf) {
		ObjectField *field = objInf->getField("<running>");
		if(field) {
			while(field->getLong() && loVal && hiVal) {
				Delay(5);	// Wait 1/10 of a second to save processor time!
				if(!forever) {
					for(int i=0; i<100; i++) {
						loVal--;
						if(loVal == 0xFFFFFFFFL) hiVal--;
					}
				}
			}
		}
	}
	else
		return newException("java/lang/NullPointerException", callerFrame);
}

/* j_resume
 *
 * DEPRECATED
 */

unsigned long JThread::j_resume(Frame *callerFrame) {
	unsigned long me = callerFrame->pop();
	// COME BACK !!!! ????
	return 0L;
}

/* j_run
 *
 * The "main" procedure of the thread!
 */

unsigned long JThread::j_run(Frame *callerFrame) {
	return 0L;
}

/* j_setContextClassLoaderL
 *
 * Sets the context class loader
 */

unsigned long JThread::j_setContextClassLoaderL(Frame *callerFrame) {
	unsigned long clRef = callerFrame->pop();
	unsigned long me = callerFrame->pop();
	ObjectInfo *objInf = globalObjectStack->getObjectInfo(me);
	if(objInf) {
		ObjectField *field = objInf->getField("contextClassLoader");
		if(field) field->setLong(clRef);
		return 0L;
	}
	else
		return newException("java/lang/NullPointerException", callerFrame);
}

/* setDaemonZ
 *
 * Turns this thread into a deamon
 */

unsigned long JThread::j_setDaemonZ(Frame *callerFrame) {
	unsigned long isDaemon = callerFrame->pop();
	unsigned long me = callerFrame->pop();
	ObjectInfo *objInf = globalObjectStack->getObjectInfo(me);
	if(objInf) {
		ObjectField *field = objInf->getField("daemon");
		if(field) field->setLong(isDaemon);
		return 0L;
	}
	else
		return newException("java/lang/NullPointerException", callerFrame);
}

/* j_setNameL
 *
 * Sets this thread's name
 */

unsigned long JThread::j_setNameL(Frame *callerFrame) {
	Java *strCl = globalClassStack->getClass("java/lang/String");
	strCl->runMethod("toCharArray()[C", callerFrame);
	unsigned long arrayRef = callerFrame->pop();
	unsigned long me = callerFrame->pop();
	ObjectInfo *objInf = globalObjectStack->getObjectInfo(me);
	if(objInf) {
		ObjectField *field = objInf->getField("name");
		if(field) field->setLong(arrayRef);
		return 0L;
	}
	else
		return newException("java/lang/NullPointerException", callerFrame);
}

/* setPriorityI
 *
 * Sets this Thread's Priority
 */

unsigned long JThread::j_setPriorityI(Frame *callerFrame) {
	unsigned long prio = callerFrame->pop();
	unsigned long me = callerFrame->pop();
	ObjectInfo *objInf = globalObjectStack->getObjectInfo(me);
	if(objInf) {
		ObjectField *field = objInf->getField("priority");
		if(field) field->setLong(prio);
		return 0L;
	}
	else
		return newException("java/lang/NullPointerException", callerFrame);
}

/* j_sleepJ
 *
 * Wait for a number of milliseconds
 */

unsigned long JThread::j_sleepJ(Frame *callerFrame) {
	// COME BACK !!!! to implement interruption
	unsigned long loVal = callerFrame->pop();
	unsigned long hiVal = callerFrame->pop();

	if(hiVal == 0L) {
		Delay((int)(loVal / 20L));
	}

	return 0L;
}

/* j_sleepJI
 *
 * Wait for a number of milliseconds
 */

unsigned long JThread::j_sleepJI(Frame *callerFrame) {
	// COME BACK !!!! to implement interruption
	unsigned long nanos = callerFrame->pop();
	unsigned long loVal = callerFrame->pop();
	unsigned long hiVal = callerFrame->pop();

	if(hiVal == 0L) {
		Delay((int)(loVal / 20L));
	}

	return 0L;
}

/* j_start
 *
 * Start the thread in a new Process
 */

unsigned long JThread::j_start(Frame *callerFrame) {
	unsigned long me = callerFrame->pop();

	ObjectInfo *objInf = globalObjectStack->getObjectInfo(me);
	if(objInf) {
		ObjectField *field = objInf->getField("<invokation>");
		if(field) {
			if(field->getLong() == 1L) {
				field = objInf->getField("<name>");
				if(field) {
					if(field->getGeneric() == NULL) {
						char *help = new char[128];
						sprintf(help, "JAMIGA_TH%i", (int)me);
						field->setGeneric(help);
					}

					struct MsgPort *mainport;
					struct MsgPort *replyport;
					struct Message *replyMsg;
					struct java_message *mainMsg = new java_message;
					ULONG mysignal;

					if(mainMsg) {
						mainMsg->amigaMessage.mn_Length = sizeof(struct java_message);
						mainMsg->messageType   = MESSAGE_TYPE_NEWTHREAD;
						mainMsg->hashRef       = me;
						mainMsg->message		 = NULL;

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

						delete mainMsg;
					}
				}
			}
		}
	}
	return 0L;
}

/* j_stop
 *
 * DEPRECATED
 */

unsigned long JThread::j_stop(Frame *callerFrame) {
	unsigned long me = callerFrame->pop();
	// COME BACK !!!! ????
	return 0L;
}

/* j_stopL
 *
 * DEPRECATED
 */

unsigned long JThread::j_stopL(Frame *callerFrame) {
	unsigned long excRef = callerFrame->pop();
	unsigned long me = callerFrame->pop();
	// COME BACK !!!! ????
	return 0L;
}

/* j_suspend
 *
 * DEPRECATED
 */

unsigned long JThread::j_suspend(Frame *callerFrame) {
	unsigned long me = callerFrame->pop();
	// COME BACK !!!! ????
	return 0L;
}

/* j_toString
 *
 * Returns a String representation of this thread,
 * including the thread's name, priority and
 * group ...
 */

unsigned long JThread::j_toString(Frame *callerFrame) {
	// COME BACK !!!!
	return j_getName(callerFrame);
}

/* j_yield
 *
 * causes the currently executing thread object
 * to temporarily pause and allow other threads
 * to execute
 */

unsigned long JThread::j_yield(Frame *callerFrame) {
	// COME BACK !!!! (or let the OS handle this ????)
	return 0L;
}

//>
/*
 * JJJJJ TTTTT H   H RRRR  EEEEE  AAA  DDDD  M   M  AAA  III N   N
 *     J   T   H   H R   R E     A   A D   D MM MM A   A  I  NN  N
 *     J   T   HHHHH RRRR  EEE   AAAAA D   D M M M AAAAA  I  N N N
 * J   J   T   H   H R   R E     A   A D   D M   M A   A  I  N  NN
 *  JJJ    T   H   H R   R EEEEE A   A DDDD  M   M A   A III N   N
 */
//<
JThreadMain::JThreadMain() : JThread(1) {
	JavaStream *myStream = new JavaFileStream("java/lang/Thread.class");
	load(myStream);
	delete myStream;
	mainClassName = NULL;
	mainClassArgC = 0;
	mainClassArgV = NULL;
}

JThreadMain::~JThreadMain() {
	if(mainClassName) delete[] mainClassName;
}

void JThreadMain::setMainClass(char *className, int argc, char* argv[]) {
	mainClassName = new char[strlen(className)+1];
	mainClassArgC = argc;
	mainClassArgV = argv;
	strcpy(mainClassName, className);
}

unsigned long JThreadMain::runMethod(char *methodName, Frame *callerFrame) {
	if(!(status & JAVA_STATUS_INITIALIZED)) initialize();
#ifdef JDEBUG
	if(debug) {
		Forbid();
		printf("Running JThreadMain::%s\n", methodName);
		Permit();
	}
#endif
	if(!strcmp(methodName, "<clinit>()V")) return j_clinit(callerFrame);
	if(!strcmp(methodName, "run()V")) return j_run(callerFrame);
	return JThread::runMethod(methodName, callerFrame);
}

/* j_clinit
 *
 * Necessary for the VM to run
 */

unsigned long JThreadMain::j_clinit(Frame *callerFrame) {
	return 0L;
}

unsigned long JThreadMain::j_run(Frame *callerFrame) {
	unsigned long me = callerFrame->pop();
	if(!globalClassStack->hasClass(mainClassName))
		globalClassStack->loadClass(mainClassName);
	Java *mainClass = globalClassStack->getClass(mainClassName);
	JArray *arrayClass = (JArray *)globalClassStack->getClass("java/lang/reflect/Array");
	JString *stringClass = (JString *)globalClassStack->getClass("java/lang/String");

	if(mainClass && arrayClass && stringClass) {
		Frame *initialFrame = globalFrameStack->getNewFrame(10,10,NULL, me);

		unsigned long paramArray = arrayClass->aCreate("Ljava/lang/String;", mainClassArgC-1);

		// Uploading Strings to Array:
		ObjectInfo *arrInf = globalObjectStack->getObjectInfo(paramArray);
		if(arrInf) {
			ObjectField *field = arrInf->getField("<content>");
			if(field) {
				unsigned long *strRefs = (unsigned long *)field->getGeneric();

				for(int i=1; i<mainClassArgC; i++) {
					strRefs[i-1] = stringClass->instantiate();
					stringClass->initStringFromCString(strRefs[i-1], mainClassArgV[i]);
				}
			}
		}

		initialFrame->push(paramArray);

		int result = mainClass->runMethod("main([Ljava/lang/String;)V", initialFrame);

		if(result != 0L) {
			Forbid();
			printf("An Exception occured and got thrown by the main method!\n");
			Permit();

			if(result == 0xFF000000L) {
				Forbid();
				printf(" Threw a NULL !!!!! \n");
				Permit();
			}

			ObjectInfo *objInf = globalObjectStack->getObjectInfo(result);
			if(objInf) {
Forbid();
printf("In here !!!\n");
Permit();
				Java *clInf = objInf->getClassHandler();
				Java *sysCl = globalClassStack->getClass("java/lang/System");
				if(clInf && sysCl) {
Forbid();
printf("In here !!!\n");
Permit();
					callerFrame->push(result);
					unsigned long exc = clInf->runMethod("toString()Ljava/lang/String;", callerFrame);
					if(exc != 0L) return result;
					unsigned long strRef = callerFrame->pop();
					ObjectField *field = sysCl->getStaticField("out", "Ljava/io/PrintWriter;");
					if(field) {
Forbid();
printf("In here !!!\n");
Permit();
						unsigned long pwRef = field->getLong();
						ObjectInfo *outInf = globalObjectStack->getObjectInfo(pwRef);
						if(outInf) {
Forbid();
printf("In here !!!\n");
Permit();
							Java *outCl = outInf->getClassHandler();
							if(outCl) {
Forbid();
printf("In here !!!\n");
Permit();
								callerFrame->push(pwRef);
								callerFrame->push(strRef);
								exc = outCl->runMethod("println(Ljava/lang/String;)V", callerFrame);
								if(exc != 0L) return result;
							}
						}
					}
				}
			}
			else {
				Forbid();
				printf("No Object Reference %i !\n", (int)result);
				Permit();
			}
		}

		globalFrameStack->removeFrame(initialFrame);
	}
	return 0L;
}
//>
/*
 * JJJJJ TTTTT H   H RRRR  EEEEE  AAA  DDDD   GGGG RRRR   OOO  U   U PPPP
 *     J   T   H   H R   R E     A   A D   D G     R   R O   O U   U P   P
 *     J   T   HHHHH RRRR  EEE   AAAAA D   D G GGG RRRR  O   O U   U PPPP
 * J   J   T   H   H R   R E     A   A D   D G   G R   R O   O U   U P
 *  JJJ    T   H   H R   R EEEEE A   A DDDD   GGGG R   R  OOO   UUU  P
 */
//<

JThreadGroup::JThreadGroup() : Java() {
	JavaStream *myStream = new JavaFileStream("java/lang/ThreadGroup");
	load(myStream);
	delete myStream;
}

JThreadGroup::~JThreadGroup() {
	// Do nothing !!!
}

unsigned long JThreadGroup::runMethod(char *methodName, Frame *callerFrame) {
	if(!(status & JAVA_STATUS_INITIALIZED)) initialize();
#ifdef JDEBUG
	if(debug) {
		Forbid();
		printf("Running JThreadGroup::%s\n", methodName);
		Permit();
	}
#endif
	if(!strcmp(methodName, "<clinit>()V")) return j_clinit(callerFrame);
	if(!strcmp(methodName, "<init>(Ljava/lang/String;)V")) return j_initL(callerFrame);
	if(!strcmp(methodName, "<init>(Ljava/lang/ThreadGroup;Ljava/lang/String;)V")) return j_initLL(callerFrame);

	if(!strcmp(methodName, "activeCount()I")) return j_activeCount(callerFrame);
	if(!strcmp(methodName, "activeGroupCount()I")) return j_activeGroupCount(callerFrame);
	if(!strcmp(methodName, "allowThreadSuspension(Z)Z")) return j_allowThreadSuspensionZ(callerFrame);
	if(!strcmp(methodName, "checkAccess()V")) return j_checkAccess(callerFrame);
	if(!strcmp(methodName, "destroy()V")) return j_destroy(callerFrame);
	if(!strcmp(methodName, "enumerate([Ljava/lang/Thread;)I")) return j_enumerateAL(callerFrame);
	if(!strcmp(methodName, "enumerate([Ljava/lang/Thread;Z)I")) return j_enumerateALZ(callerFrame);
	if(!strcmp(methodName, "enumerate([Ljava/lang/ThreadGroup;)I")) return j_enumerateAL2(callerFrame);
	if(!strcmp(methodName, "enumerate([Ljava/lang/ThreadGroup;Z)I")) return j_enumerateALZ2(callerFrame);
	if(!strcmp(methodName, "getMaxPriority()I")) return j_getMaxPriority(callerFrame);
	if(!strcmp(methodName, "getName()Ljava/lang/String;")) return j_getName(callerFrame);
	if(!strcmp(methodName, "getParent()Ljava/lang/ThreadGroup;")) return j_getParent(callerFrame);
	if(!strcmp(methodName, "interrupt()V")) return j_interrupt(callerFrame);
	if(!strcmp(methodName, "isDaemon()Z")) return j_isDaemon(callerFrame);
	if(!strcmp(methodName, "isDestroyed()Z")) return j_isDestroyed(callerFrame);
	if(!strcmp(methodName, "list()V")) return j_list(callerFrame);
	if(!strcmp(methodName, "parentOf(Ljava/lang/ThreadGroup;)Z")) return j_parentOfL(callerFrame);
	if(!strcmp(methodName, "resume()V")) return j_resume(callerFrame);
	if(!strcmp(methodName, "setDaemon(Z)V")) return j_setDaemonZ(callerFrame);
	if(!strcmp(methodName, "setMaxPriority(I)V")) return j_setMaxPriorityI(callerFrame);
	if(!strcmp(methodName, "stop()V")) return j_stop(callerFrame);
	if(!strcmp(methodName, "suspend()V")) return j_suspend(callerFrame);
	if(!strcmp(methodName, "toString()Ljava/lang/String;")) return j_toString(callerFrame);
	if(!strcmp(methodName, "uncaughtException(Ljava/lang/Thread;Ljava/lang/Throwable;)V")) return j_uncaughtExceptionLL(callerFrame);
	if(methodName[0] != '<') return Java::runMethod(methodName, callerFrame);
	return newException("java/lang/NoSuchMethodException", callerFrame);
}

/* j_clinit
 *
 * Initialize the class
 */

unsigned long JThreadGroup::j_clinit(Frame *callerFrame) {
	// Do nothing
	return 0L;
}

/* j_initL
 *
 * Initialize Object
 */

unsigned long JThreadGroup::j_initL(Frame *callerFrame) {
	unsigned long nameRef = callerFrame->pop();
	unsigned long me = callerFrame->pop();
	ObjectInfo *objInf = globalObjectStack->getObjectInfo(me);
	if(objInf) {
		ObjectField *field = objInf->getField("name");
		if(field) field->setLong(nameRef);
		return 0L;
	}
	else
		return newException("java/lang/NullPointerException", callerFrame);
}

/* j_initLL
 *
 * Initialize Object
 */

unsigned long JThreadGroup::j_initLL(Frame *callerFrame) {
	unsigned long nameRef = callerFrame->pop();
	unsigned long parentRef = callerFrame->pop();
	unsigned long me = callerFrame->pop();
	ObjectInfo *objInf = globalObjectStack->getObjectInfo(me);
	if(objInf) {
		ObjectField *field = objInf->getField("name");
		if(field) field->setLong(nameRef);
		field = objInf->getField("parent");
		if(field) field->setLong(parentRef);
		return 0L;
	}
	else
		return newException("java/lang/NullPointerException", callerFrame);
}

/* j_activeCount
 *
 * Returns an estimate of the number of active
 * Threads in this group
 */

unsigned long JThreadGroup::j_activeCount(Frame *callerFrame) {
	unsigned long me = callerFrame->pop();
	// Hmmm .... let's "Guesstimate" :-) (COME BACK !!!! ????)
	callerFrame->push(1L);
	return 0L;
}

/* j_activeGroupCount
 *
 * Returns an estimate ofthe number of active
 * groups in this thread group
 */

unsigned long JThreadGroup::j_activeGroupCount(Frame *callerFrame) {
	// COME BACK !!!!
	return j_activeCount(callerFrame);
}

/* j_allowThreadSuspensionZ
 *
 * Toggles the "allowThreadSuspension" flag
 */

unsigned long JThreadGroup::j_allowThreadSuspensionZ(Frame *callerFrame) {
	unsigned long flag = callerFrame->pop();
	unsigned long me = callerFrame->pop();
	ObjectInfo *objInf = globalObjectStack->getObjectInfo(me);
	if(objInf) {
		ObjectField *field = objInf->getField("vmAllowSuspension");
		if(field) field->setLong(flag);
		return 0L;
	}
	else
		return newException("java/lang/NullPointerException", callerFrame);
}

/* j_checkAccess
 *
 * Determines if the currently running thread
 * has permission to modify this thread group
 */

unsigned long JThreadGroup::j_checkAccess(Frame *callerFrame) {
	unsigned long me = callerFrame->pop();
	// COME BACK !!!!
	return 0L;
}

/* j_destroy
 *
 * Destroys this thread group and all of its
 * subgroups
 */

unsigned long JThreadGroup::j_destroy(Frame *callerFrame) {
	unsigned long me = callerFrame->pop();
	ObjectInfo *objInf = globalObjectStack->getObjectInfo(me);
	if(objInf) {
		ObjectField *field = objInf->getField("groups");
		if(field) {
			unsigned long subGroupRef = field->getLong();
			ObjectInfo *subInf = globalObjectStack->getObjectInfo(subGroupRef);
			if(subInf) {
				unsigned long numSubs = 0;
				unsigned long *refs = NULL;
				field = subInf->getField("<size>");
				if(field) numSubs = field->getLong();
				field = subInf->getField("<content>");
				if(field) refs = (unsigned long *)field->getGeneric();

				for(int i=0; i<numSubs; i++) {
					ObjectInfo *thgInf = globalObjectStack->getObjectInfo(refs[i]);
					if(thgInf) {
						Java *thgCl = thgInf->getClassHandler();
						if(thgCl) {
							callerFrame->push(refs[i]);
							unsigned long exc = thgCl->runMethod("destroy()V", callerFrame);
							if(exc != 0L) return exc;
						}
					}
				}
			}
		}
		// Okay, all subgroups have been destroyed
		// now destroy yourself (COME BACK !!!!)

		field = objInf->getField("destroyed");
		if(field) field->setLong(1L);

		return 0L;
	}
	else
		return newException("java/lang/NullPointerException", callerFrame);
}

/* j_enumerateAL
 *
 * Returns all Threads in this group
 */

unsigned long JThreadGroup::j_enumerateAL(Frame *callerFrame) {
	unsigned long arrRef = callerFrame->pop();
	unsigned long me = callerFrame->pop();
	// COME BACK !!!!
	callerFrame->push(0L);
	return 0L;
}

/* j_enumerateALZ
 *
 * Returns all Threads in this group
 */

unsigned long JThreadGroup::j_enumerateALZ(Frame *callerFrame) {
	unsigned long recurse = callerFrame->pop();
	unsigned long arrRef = callerFrame->pop();
	unsigned long me = callerFrame->pop();
	// COME BACK !!!!
	callerFrame->push(0L);
	return 0L;
}

/* j_enumerateAL2
 *
 * Returns all subgroups in this group
 */

unsigned long JThreadGroup::j_enumerateAL2(Frame *callerFrame) {
	unsigned long arrRef = callerFrame->pop();
	unsigned long me = callerFrame->pop();
	// COME BACK !!!!
	callerFrame->push(0L);
	return 0L;
}

/* j_enumerateALZ2
 *
 * Returns all subgroups in this group
 */

unsigned long JThreadGroup::j_enumerateALZ2(Frame *callerFrame) {
	unsigned long recurse = callerFrame->pop();
	unsigned long arrRef = callerFrame->pop();
	unsigned long me = callerFrame->pop();
	// COME BACK !!!!
	callerFrame->push(0L);
	return 0L;
}

/* j_getMaxPriority
 *
 * Returns the maximum priority of this thread
 * group
 */

unsigned long JThreadGroup::j_getMaxPriority(Frame *callerFrame) {
	unsigned long me = callerFrame->pop();
	ObjectInfo *objInf = globalObjectStack->getObjectInfo(me);
	if(objInf) {
		ObjectField *field = objInf->getField("maxPriority");
		if(field)
			callerFrame->push(field->getLong());
		else
			callerFrame->push(0L);
		return 0L;
	}
	else
		return newException("java/lang/NullPointerException", callerFrame);
}

/* j_getName
 *
 * Returns the name of this thread group
 */

unsigned long JThreadGroup::j_getName(Frame *callerFrame) {
	unsigned long me = callerFrame->pop();
	ObjectInfo *objInf = globalObjectStack->getObjectInfo(me);
	if(objInf) {
		ObjectField *field = objInf->getField("name");
		if(field)
			callerFrame->push(field->getLong());
		else
			callerFrame->push(0xFF000000L);
		return 0L;
	}
	else
		return newException("java/lang/NullPointerException", callerFrame);
}

/* j_getParent
 *
 * Returns the parent of this thread group
 */

unsigned long JThreadGroup::j_getParent(Frame *callerFrame) {
	unsigned long me = callerFrame->pop();
	ObjectInfo *objInf = globalObjectStack->getObjectInfo(me);
	if(objInf) {
		ObjectField *field = objInf->getField("parent");
		if(field)
			callerFrame->push(field->getLong());
		else
			callerFrame->push(0xFF000000L);
		return 0L;
	}
	else
		return newException("java/lang/NullPointerException", callerFrame);
}

/* j_interrupt
 *
 * Interrupts all Threads in this thread Group
 */

unsigned long JThreadGroup::j_interrupt(Frame *callerFrame) {
	unsigned long me = callerFrame->pop();
	ObjectInfo *objInf = globalObjectStack->getObjectInfo(me);
	if(objInf) {
		ObjectField *field = objInf->getField("threads");
		if(field) {
			ObjectInfo *thrList = globalObjectStack->getObjectInfo(field->getLong());
			if(thrList) {
				unsigned long size = 0L;
				unsigned long *refs = NULL;
				field = thrList->getField("<size>");
				if(field) size = field->getLong();
				field = thrList->getField("<content>");
				if(field) refs = (unsigned long *)field->getGeneric();

				for(int i=0; i<size; i++) {
					ObjectInfo *thrInf = globalObjectStack->getObjectInfo(refs[i]);
					if(thrInf) {
						Java *thrCl = thrInf->getClassHandler();
						if(thrCl) {
							callerFrame->push(refs[i]);
							unsigned long exc = thrCl->runMethod("interrupt()V", callerFrame);
							if(exc != 0L) return exc;
						}
					}
				}
			}
		}
		return 0L;
	}
	else
		return newException("java/lang/NullPointerException", callerFrame);
}

/* j_isDaemon
 *
 * Tests if this thread group is a deamon group
 */

unsigned long JThreadGroup::j_isDaemon(Frame *callerFrame) {
	unsigned long me = callerFrame->pop();
	ObjectInfo *objInf = globalObjectStack->getObjectInfo(me);
	if(objInf) {
		ObjectField *field = objInf->getField("daemon");
		if(field)
			callerFrame->push(field->getLong());
		else
			callerFrame->push(0L);
		return 0L;
	}
	else
		return newException("java/lang/NullPointerException", callerFrame);
}

/* j_isDestroyed
 *
 * Tests if this thread group has been destroyed
 */

unsigned long JThreadGroup::j_isDestroyed(Frame *callerFrame) {
	unsigned long me = callerFrame->pop();
	ObjectInfo *objInf = globalObjectStack->getObjectInfo(me);
	if(objInf) {
		ObjectField *field = objInf->getField("destroyed");
		if(field)
			callerFrame->push(field->getLong());
		else
			callerFrame->push(0L);
		return 0L;
	}
	else
		return newException("java/lang/NullPointerException", callerFrame);
}

/* j_list
 *
 * Prints information about this thread group
 * to the standard output
 */

unsigned long JThreadGroup::j_list(Frame *callerFrame) {
	unsigned long me = callerFrame->pop();
	// COME BACK !!!!
	return 0L;
}

/* j_parentOfL
 *
 * Tests if this thread group is either the
 * argument or its ancestors
 */

unsigned long JThreadGroup::j_parentOfL(Frame *callerFrame) {
	unsigned long thgRef = callerFrame->pop();
	unsigned long me = callerFrame->pop();

	if(me==thgRef)
		callerFrame->push(1L);
	else {
		ObjectInfo *objInf = globalObjectStack->getObjectInfo(me);
		if(objInf) {
			ObjectField *field = objInf->getField("groups");
			if(field) {
				ObjectInfo *arrInf= globalObjectStack->getObjectInfo(field->getLong());
				if(arrInf) {
					unsigned long size = 0L;
					unsigned long *refs = NULL;

					field = arrInf->getField("<size>");
					if(field) size = field->getLong();
					field = arrInf->getField("<content>");
					if(field) refs = (unsigned long *)field->getGeneric();

					for(int i=0; i<size; i++) {
						if(refs[i] == thgRef) {
							callerFrame->push(1L);
							return 0L;
						}
					}
				}
			}
			callerFrame->push(0L);
			return 0L;
		}
		else
			return newException("java/lang/NullPointerException", callerFrame);
	}
	return 0L;
}

/* j_resume
 *
 * DEPRECATED
 */

unsigned long JThreadGroup::j_resume(Frame *callerFrame) {
	unsigned long me = callerFrame->pop();
	// COME BACK !!!!
	return 0L;
}

/* j_setDaemonZ
 *
 * Changes the daemon status of this thread group
 */

unsigned long JThreadGroup::j_setDaemonZ(Frame *callerFrame) {
	unsigned long flag = callerFrame->pop();
	unsigned long me = callerFrame->pop();
	ObjectInfo *objInf = globalObjectStack->getObjectInfo(me);
	if(objInf) {
		ObjectField *field = objInf->getField("daemon");
		if(field) field->setLong(flag);
		return 0L;
	}
	else
		return newException("java/lang/NullPointerException", callerFrame);
}

/* j_setMaxPriorityI
 *
 * Sets the maximum priority for this group
 */

unsigned long JThreadGroup::j_setMaxPriorityI(Frame *callerFrame) {
	unsigned long flag = callerFrame->pop();
	unsigned long me = callerFrame->pop();
	ObjectInfo *objInf = globalObjectStack->getObjectInfo(me);
	if(objInf) {
		ObjectField *field = objInf->getField("maxPriority");
		if(field) field->setLong(flag);
		return 0L;
	}
	else
		return newException("java/lang/NullPointerException", callerFrame);
}

/* j_stop
 *
 * DEPRECATED
 */

unsigned long JThreadGroup::j_stop(Frame *callerFrame) {
	unsigned long me = callerFrame->pop();
	// COME BACK !!!!
	return 0L;
}

/* j_suspend
 *
 * DEPRECATED
 */

unsigned long JThreadGroup::j_suspend(Frame *callerFrame) {
	unsigned long me = callerFrame->pop();
	// COME BACK !!!!
	return 0L;
}

/* j_toString
 *
 * Returns a String representation of this group
 */

unsigned long JThreadGroup::j_toString(Frame *callerFrame) {
	return j_getName(callerFrame);
}

/* j_uncaughtExceptionLL
 *
 * Gets called by VM. However, just do nothing!
 */

unsigned long JThreadGroup::j_uncaughtExceptionLL(Frame *callerFrame) {
	unsigned long exc = callerFrame->pop();
	unsigned long thread = callerFrame->pop();
	unsigned long me = callerFrame->pop();

	return 0L;
}

//>
/*
 * JJJJJ TTTTT H   H RRRR  EEEEE  AAA  DDDD  L      OOO   CCCC  AAA  L
 *     J   T   H   H R   R E     A   A D   D L     O   O C     A   A L
 *     J   T   HHHHH RRRR  EEE   AAAAA D   D L     O   O C     AAAAA L
 * J   J   T   H   H R   R E     A   A D   D L     O   O C     A   A L
 *  JJJ    T   H   H R   R EEEEE A   A DDDD  LLLLL  OOO   CCCC A   A LLLLL
 */
//<

JThreadLocal::JThreadLocal() : Java() {
	JavaStream *myStream = new JavaFileStream("java/lang/ThreadLocal");
	load(myStream);
	delete myStream;
}

JThreadLocal::~JThreadLocal() {
	// Do nothing
}

unsigned long JThreadLocal::runMethod(char *methodName, Frame *callerFrame) {
	if(!(status & JAVA_STATUS_INITIALIZED)) initialize();
#ifdef JDEBUG
	if(debug) {
		Forbid();
		printf("Running JThreadLocal::%s\n", methodName);
		Permit();
	}
#endif
	if(!strcmp(methodName, "<clinit>()V")) return j_clinit(callerFrame);
	if(!strcmp(methodName, "<init>()V")) return j_init(callerFrame);
	if(!strcmp(methodName, "get()Ljava/lang/Object;")) return j_get(callerFrame);
	if(!strcmp(methodName, "initialValue()Ljava/lang/Object;")) return j_initialValue(callerFrame);
	if(!strcmp(methodName, "set(Ljava/lang/Object;)V")) return j_setL(callerFrame);
	if(methodName[0] != '<') return Java::runMethod(methodName, callerFrame);
	return newException("java/lang/NoSuchMethodException", callerFrame);
}

/* j_clinit
 *
 * Initialize class
 */

unsigned long JThreadLocal::j_clinit(Frame *callerFrame) {
	// Nothing to initialize!
	return 0L;
}

/* j_init
 *
 * Initialize Object
 */

unsigned long JThreadLocal::j_init(Frame *callerFrame) {
	unsigned long me = callerFrame->pop();
	// COME BACK !!!!
	return 0L;
}

/* j_get
 *
 * Returns the value
 */

unsigned long JThreadLocal::j_get(Frame *callerFrame) {
	unsigned long me = callerFrame->pop();

	ObjectInfo *objInf = globalObjectStack->getObjectInfo(me);
	if(objInf) {
		char *thrStr = new char[128];
		if(thrStr) {
			Forbid();
			sprintf(thrStr, "<%i>", (int)callerFrame->getThreadHash());
			Permit();
			ObjectField *field = objInf->getField(thrStr);
			if(field)
				callerFrame->push(field->getLong());
			else {
				Java *myCl = objInf->getClassHandler();
				if(myCl) {
					callerFrame->push(me);
					return myCl->runMethod("initialValue()Ljava/lang/Object;", callerFrame);
				}
				return newException("java/lang/NullPointerException", callerFrame);
			}
			delete[] thrStr;
		}
	}
	else
		return newException("java/lang/NullPointerException", callerFrame);
	return 0L;
}

/* j_initialValue
 *
 * Returns the initial value
 */

unsigned long JThreadLocal::j_initialValue(Frame *callerFrame) {
	unsigned long me = callerFrame->pop();
	callerFrame->push(0xFF000000L);
	return 0L;
}

/* j_setL
 *
 * Overwrites the value
 */

unsigned long JThreadLocal::j_setL(Frame *callerFrame) {
	unsigned long ref = callerFrame->pop();
	unsigned long me = callerFrame->pop();

	ObjectInfo *objInf = globalObjectStack->getObjectInfo(me);
	if(objInf) {
		char *thrStr = new char[128];
		if(thrStr) {
			Forbid();
			sprintf(thrStr, "<%i>", (int)callerFrame->getThreadHash());
			Permit();
			ObjectField *field = objInf->getField(thrStr);
			if(field) field->setLong(ref);
			else {
				objInf->addField(thrStr, "Ljava/lang/Object;");
				field = objInf->getField(thrStr);
				if(field) field->setLong(ref);
			}
			delete[] thrStr;
		}
	}
	else
		return newException("java/lang/NullPointerException", callerFrame);
	return 0L;
}

//>
/*
 * JJJJJ  SSSS Y   Y  SSSS TTTTT EEEEE M   M
 *     J S     Y   Y S       T   E     MM MM
 *     J  SSS   YYY   SSS    T   EEE   M M M
 * J   J     S   Y       S   T   E     M   M
 *  JJJ  SSSS    Y   SSSS    T   EEEEE M   M
 */
//<
JSystem::JSystem() : Java() {
	JavaStream *myStream = new JavaFileStream("java/lang/System.class");
	load(myStream);
	delete myStream;
}

JSystem::~JSystem() {
	// Do nothing !!!
}

unsigned long JSystem::runMethod(char *methodName, Frame *callerFrame) {
	if(!(status & JAVA_STATUS_INITIALIZED)) initialize();
#ifdef JDEBUG
	if(debug) {
		Forbid();
		printf("Running JSystem::%s\n", methodName);
		Permit();
	}
#endif
	if(!strcmp(methodName, "<clinit>()V")) return j_clinit(callerFrame);
	if(!strcmp(methodName, "arraycopy(Ljava/lang/Object;ILjava/lang/Object;II)V")) return j_arraycopyLILII(callerFrame);
	if(!strcmp(methodName, "currentTimeMillis()V")) return j_currentTimeMillis(callerFrame);
	if(!strcmp(methodName, "exit(I)V")) return j_exitI(callerFrame);
	if(!strcmp(methodName, "gc()V")) return j_gc(callerFrame);
	if(!strcmp(methodName, "getenv(Ljava/lang/String;)Ljava/lang/String;")) return j_getenvL(callerFrame);
	if(!strcmp(methodName, "getProperties()Ljava/util/Properties;")) return j_getProperties(callerFrame);
	if(!strcmp(methodName, "getProperty(Ljava/lang/String;)Ljava/lang/String;")) return j_getPropertyL(callerFrame);
	if(!strcmp(methodName, "getProperty(Ljava/lang/String;Ljava/lang/String;)Ljava/lang/String;")) return j_getPropertyLL(callerFrame);
	if(!strcmp(methodName, "getSecurityManager()Ljava/lang/SecurityManager;")) return j_getSecurityManager(callerFrame);
	if(!strcmp(methodName, "identityHashCode(Ljava/lang/Object;)I")) return j_identityHashCodeL(callerFrame);
	if(!strcmp(methodName, "load(Ljava/lang/String;)V")) return j_loadL(callerFrame);
	if(!strcmp(methodName, "loadLibrary(Ljava/lang/String;)V")) return j_loadLibraryL(callerFrame);
	if(!strcmp(methodName, "mapLibraryName(Ljava/lang/String;)Ljava/lang/String;")) return j_mapLibraryNameL(callerFrame);
	if(!strcmp(methodName, "runFinalization()V")) return j_runFinalization(callerFrame);
	if(!strcmp(methodName, "runFinalizersOnExit(Z)V")) return j_runFinalizersOnExitZ(callerFrame);
	if(!strcmp(methodName, "setErr(Ljava/io/PrintStream;)V")) return j_setErrL(callerFrame);
	if(!strcmp(methodName, "setIn(Ljava/io/InputStream;)V")) return j_setInL(callerFrame);
	if(!strcmp(methodName, "setOut(Ljava/io/PrintStream;)V")) return j_setOutL(callerFrame);
	if(!strcmp(methodName, "setProperties(Ljava/util/Properties;)V")) return j_setPropertiesL(callerFrame);
	if(!strcmp(methodName, "setProperty(Ljava/lang/String;Ljava/lang/String;)Ljava/lang/String;")) return j_setPropertyLL(callerFrame);
	if(!strcmp(methodName, "setSecurityManager(Ljava/lang/SecurityManager;)V")) return j_setSecurityManagerL(callerFrame);
	return Java::runMethod(methodName, callerFrame);
}

void JSystem::initializeStaticFields(ObjectInfo *obj) {
	Java::initializeStaticFields(obj);

	if(!globalClassStack->hasClass("java/lang/JSystem_PrintStream"))
		globalClassStack->loadClass("java/lang/JSystem_PrintStream");
	if(!globalClassStack->hasClass("java/lang/JSystem_InputStream"))
		globalClassStack->loadClass("java/lang/JSystem_InputStream");

	Java *inStream = globalClassStack->getClass("java/lang/JSystem_InputStream");
	Java *outStream= globalClassStack->getClass("java/lang/JSystem_PrintStream");

	if(obj && inStream && outStream) {
		unsigned long hash;

		obj->addField("err", "Ljava/io/PrintStream;");
		obj->addField("out", "Ljava/io/PrintStream;");
		obj->addField("in",  "Ljava/io/InputStream;");
		obj->addField("security", "Ljava/lang/SecurityManager;");

		// Set in-and out-streams

		hash = outStream->instantiate();
		ObjectField *field = obj->getField("out");
		if(field) field->setLong(hash);
		field = obj->getField("err");
		if(field) field->setLong(hash);

		hash = inStream->instantiate();

		field = obj->getField("in");
		if(field) field->setLong(hash);

		// Set security-manager!

		Java *secMan = globalClassStack->getClass("java/lang/SecurityManager");
		if(secMan) {
			hash = secMan->instantiate();
			field = obj->getField("security");
			if(field) field->setLong(hash);
		}
	}
}

unsigned long JSystem::addProperty(Frame *callerFrame, unsigned long propHash, char *key, char *val) {
	JString *strCl = (JString *)globalClassStack->getClass("java/lang/String");
	Java *propCl = globalClassStack->getClass("java/util/Properties");

	unsigned long keyRef;
	unsigned long valRef;

	keyRef = strCl->instantiate();
	valRef = strCl->instantiate();

	strCl->initStringFromCString(keyRef, key);
	strCl->initStringFromCString(valRef, val);

	callerFrame->push(propHash);
	callerFrame->push(keyRef);
	callerFrame->push(valRef);
	unsigned long retVal = propCl->runMethod("setProperty(Ljava/lang/String;Ljava/lang/String;)Ljava/lang/Object;", callerFrame);
	callerFrame->pop();	// Pop return value

	return retVal;
}

/* j_clinit
 *
 * Necessary for the VM to run
 */

unsigned long JSystem::j_clinit(Frame *callerFrame) {
	ObjectInfo *objInf = globalObjectStack->getObjectInfo(classHashRef);
	if(objInf) {
		// #1: add Properties

		objInf->addField("props", "Ljava/util/Properties;");
		ObjectField *field = objInf->getField("props");
		if(!globalClassStack->hasClass("java/util/Properties"));
			globalClassStack->loadClass("java/util/Properties");
		Java *propCl = globalClassStack->getClass("java/util/Properties");
		if(propCl && field) {
			unsigned long propRef = propCl->instantiate();
			field->setLong(propRef);
			callerFrame->push(propRef);
			unsigned long exc = propCl->runMethod("<init>()V", callerFrame);
			if(exc != 0L) return exc;

#ifdef JDEBUG
			int oldDebug = debug;
			debug = 0;
#endif

			addProperty(callerFrame, propRef, "java.runtime.name", "Java(TM) 2 Runtime Environment");
			addProperty(callerFrame, propRef, "java.vm.version", "1.3.1_01-prealpha");
			addProperty(callerFrame, propRef, "java.vm.vendor", "Peter Werno");
			addProperty(callerFrame, propRef, "path.separator", "/");
			addProperty(callerFrame, propRef, "java.vm.name", "JAmiga Client VM");
			addProperty(callerFrame, propRef, "user.country", "DE");	// COME BACK !!!!
			addProperty(callerFrame, propRef, "java.vm.specification.name", "Java Virtual Machine Specification");
			addProperty(callerFrame, propRef, "user.dir", "Work:"); // COME BACK !!!!
			addProperty(callerFrame, propRef, "java.runtime.version", "1.3.1_01-prealpha");
			addProperty(callerFrame, propRef, "java.awt.graphicsenv", "com.jamiga.awt.AmigaGraphicsEnvironment");	// COME BACK !!!!
// COME BACK !!!! Put in a define here for PPC
			addProperty(callerFrame, propRef, "os.arch", "Motorola 68040");
			addProperty(callerFrame, propRef, "line.separator", "\n");
			addProperty(callerFrame, propRef, "java.vm.specification.vendor", "Sun Microsystems Inc.");
			addProperty(callerFrame, propRef, "os.name", "Amiga OS 3.9");	// COME BACK !!!!
			addProperty(callerFrame, propRef, "java.specification.name", "Java Platform API Specification");
			addProperty(callerFrame, propRef, "java.class.version", "47.0");
			addProperty(callerFrame, propRef, "os.version", "3.9"); // COME BACK !!!!
			addProperty(callerFrame, propRef, "user.home", "Work:"); // COME BACK !!!!
			addProperty(callerFrame, propRef, "user.timezone", ""); // COME BACK !!!!
			addProperty(callerFrame, propRef, "file.encoding", "Cp1252");
			addProperty(callerFrame, propRef, "java.specification.version", "1.3.1");
			addProperty(callerFrame, propRef, "user.name", "");	// COME BACK !!!!
			addProperty(callerFrame, propRef, "java.class.path", ".");	// COME BACK !!!!
			addProperty(callerFrame, propRef, "java.vm.specification.version", "1.0");
			addProperty(callerFrame, propRef, "sun.arch.data.model", "32");
			addProperty(callerFrame, propRef, "java.home", ""); // COME BACK !!!!
			addProperty(callerFrame, propRef, "java.specification.vendor", "Sub Microsystems Inc.");
			addProperty(callerFrame, propRef, "user.language", "de");	// COME BACK !!!!
			addProperty(callerFrame, propRef, "awt.toolkit", "com.jamiga.awt.ToolKit");
			addProperty(callerFrame, propRef, "java.vm.info", "mixed mode");
			addProperty(callerFrame, propRef, "java.version", "1.3.1");
			addProperty(callerFrame, propRef, "java.vendor", "Sun Microsystems Inc.");
			addProperty(callerFrame, propRef, "sun.cpu.endian", "big");
			addProperty(callerFrame, propRef, "sun.io.unicode.encoding", "UnicodeLittle");
			addProperty(callerFrame, propRef, "sun.cpu.isalist", "68000 68K 68020 68030 68040 68060 PPC");
#ifdef JDEBUG
			debug = oldDebug;
#endif
		}
	}
	else
		return newException("java/lang/ExceptionInInitlizerError", callerFrame);
	return 0L;
}

unsigned long JSystem::j_arraycopyLILII(Frame *callerFrame) {
	signed long length = callerFrame->pop();
	signed long dst_offset = callerFrame->pop();
	unsigned long dstRef = callerFrame->pop();
	signed long src_offset = callerFrame->pop();
	unsigned long srcRef = callerFrame->pop();

	ObjectInfo *srcInf = globalObjectStack->getObjectInfo(srcRef);
	ObjectInfo *dstInf = globalObjectStack->getObjectInfo(dstRef);

	if(srcInf && dstInf) {
		Java *arrayClass = globalClassStack->getClass("java/lang/reflect/Array");

		// #1: Check, if both objects are arrays
		if((srcInf->getClassHandler() != arrayClass) ||
		   (dstInf->getClassHandler() != arrayClass))
			return newException("java/lang/ArrayStoreException", callerFrame);

		// #2: check, if both arrays are of the same type
		ObjectField *field = srcInf->getField("<type>");
		unsigned long srcType = -1L;
		unsigned long dstType = -1L;
		if(field) srcType = field->getLong();
		field = dstInf->getField("<type>");
		if(field) dstType = field->getLong();

		if(srcType != dstType)
			return newException("java/lang/ArrayStoreException", callerFrame);

		// #3: If Reference, then check if castable
		if(srcType == JAVA_ARRAY_REF) {
			// COME BACK !!!!
		}

		// #4: Check for array out of bounds:
		unsigned long srcSize = -1L;
		unsigned long dstSize = -1L;
		field = srcInf->getField("<size>");
		if(field) srcSize = field->getLong();
		field = dstInf->getField("<size>");
		if(field) dstSize = field->getLong();

		if((src_offset < 0) || (dst_offset < 0) ||
		   (src_offset + length > srcSize) ||
		   (dst_offset + length > dstSize))
			return newException("java/lang/IndexOutOfBoundsException", callerFrame);

		// #5: Copy ...

		switch(srcType) {
			case JAVA_ARRAY_BYTE:
				{
					unsigned char *srcContent = NULL;
					unsigned char *dstContent = NULL;

					field = srcInf->getField("<content>");
					if(field) srcContent = (unsigned char *)field->getGeneric();
					field = dstInf->getField("<content>");
					if(field) dstContent = (unsigned char *)field->getGeneric();

					if(srcContent && dstContent) {
						for(int i=0; i<length; i++)
							dstContent[i+dst_offset] = srcContent[i+src_offset];
					}
					else
						return newException("java/lang/NullPointerException", callerFrame);
				}
				break;

			case JAVA_ARRAY_CHAR:
			case JAVA_ARRAY_SHORT:
				{
					unsigned short *srcContent = NULL;
					unsigned short *dstContent = NULL;

					field = srcInf->getField("<content>");
					if(field) srcContent = (unsigned short *)field->getGeneric();
					field = dstInf->getField("<content>");
					if(field) dstContent = (unsigned short *)field->getGeneric();

					if(srcContent && dstContent) {
						for(int i=0; i<length; i++)
							dstContent[i+dst_offset] = srcContent[i+src_offset];
					}
					else
						return newException("java/lang/NullPointerException", callerFrame);
				}
				break;

			case JAVA_ARRAY_FLOAT:
			case JAVA_ARRAY_INT:
			case JAVA_ARRAY_REF:
				{
					unsigned long *srcContent = NULL;
					unsigned long *dstContent = NULL;

					field = srcInf->getField("<content>");
					if(field) srcContent = (unsigned long *)field->getGeneric();
					field = dstInf->getField("<content>");
					if(field) dstContent = (unsigned long *)field->getGeneric();

					if(srcContent && dstContent) {
						for(int i=0; i<length; i++)
							dstContent[i+dst_offset] = srcContent[i+src_offset];
					}
					else
						return newException("java/lang/NullPointerException", callerFrame);
				}
				break;

			case JAVA_ARRAY_DOUBLE:
			case JAVA_ARRAY_LONG:
				{
					unsigned long *srcContent = NULL;
					unsigned long *dstContent = NULL;

					field = srcInf->getField("<content>");
					if(field) srcContent = (unsigned long *)field->getGeneric();
					field = dstInf->getField("<content>");
					if(field) dstContent = (unsigned long *)field->getGeneric();

					dst_offset *= 2L;
					src_offset *= 2L;
					length *= 2L;
					if(srcContent && dstContent) {
						for(int i=0; i<length; i++)
							dstContent[i+dst_offset] = srcContent[i+src_offset];
					}
					else
						return newException("java/lang/NullPointerException", callerFrame);
				}
				break;


			default:
				return newException("java/lang/IllegalAccessError", callerFrame);
		}
		return 0L;
	}
	else
		return newException("java/lang/NullPointerException", callerFrame);
}

/* j_currentTimeMillis
 *
 * returns the milliseconds since the epoche
 */

unsigned long JSystem::j_currentTimeMillis(Frame *callerFrame) {
	// COME BACK !!!!
	callerFrame->push(0L);
	callerFrame->push(0L);
	return 0L;
}

/* j_exitI
 *
 * exit VM with status-code
 */

unsigned long JSystem::j_exitI(Frame *callerFrame) {
	// COME BACK !!!!
	// Should send a message to the monitor
	return 1L;
}

/* j_gc
 *
 * Run garbage-collector
 */

unsigned long JSystem::j_gc(Frame *callerFrame) {
	globalObjectStack->garbageCollect();
	return 0L;
}

/* j_getenvL
 *
 * Get an environment-variable with name L
 */

unsigned long JSystem::j_getenvL(Frame *callerFrame) {
	unsigned long strRef = callerFrame->pop();
	// deprecated !!!
	return newException("java/lang/Error", callerFrame);
}

/* j_getProperties
 *
 * Returns all properties
 */

unsigned long JSystem::j_getProperties(Frame *callerFrame) {
	ObjectInfo *objInf = globalObjectStack->getObjectInfo(classHashRef);
	if(objInf) {
		ObjectField *field = objInf->getField("props");
		if(field)
			callerFrame->push(field->getLong());
		else
			return newException("java/lang/NullPointerException", callerFrame);
	}
	else
		return newException("java/lang/NullPointerException", callerFrame);
	return 0;
}

/* j_getPropertyL
 *
 * Return a Property
 */

unsigned long JSystem::j_getPropertyL(Frame *callerFrame) {
	unsigned long strRef = callerFrame->pop();
	// COME BACK !!!! This should check the SecurityManager first!
	ObjectInfo *objInf = globalObjectStack->getObjectInfo(classHashRef);
	if(objInf) {
		unsigned long propRef = 0xFF000000L;
		ObjectField *field = objInf->getField("props");
		if(field) propRef = field->getLong();

		ObjectInfo *propInf = globalObjectStack->getObjectInfo(propRef);
		if(propInf) {
			Java *propCl = propInf->getClassHandler();

			callerFrame->push(propRef);
			callerFrame->push(strRef);

			return propCl->runMethod("getProperty(Ljava/lang/String;)Ljava/lang/String;", callerFrame);
		}
		else
			return newException("java/lang/NullPointerException", callerFrame);
	}
	else
		return newException("java/lang/NullPointerException", callerFrame);
}

/* j_getPropertyLL
 *
 * Returns a property by its name
 */

unsigned long JSystem::j_getPropertyLL(Frame *callerFrame) {
	unsigned long strDef = callerFrame->pop();
	unsigned long strRef = callerFrame->pop();
	// COME BACK !!!! This should check the SecurityManager first!
	ObjectInfo *objInf = globalObjectStack->getObjectInfo(classHashRef);
	if(objInf) {
		unsigned long propRef = 0xFF000000L;
		ObjectField *field = objInf->getField("props");
		if(field) propRef = field->getLong();

		ObjectInfo *propInf = globalObjectStack->getObjectInfo(propRef);
		if(propInf) {
			Java *propCl = propInf->getClassHandler();

			callerFrame->push(propRef);
			callerFrame->push(strRef);
			callerFrame->push(strDef);

			return propCl->runMethod("getProperty(Ljava/lang/String;Ljava/lang/String;)Ljava/lang/String;", callerFrame);
		}
		else
			return newException("java/lang/NullPointerException", callerFrame);
	}
	else
		return newException("java/lang/NullPointerException", callerFrame);
}

/* j_getSecurityManager
 *
 * Returns the current Security Manager
 */

unsigned long JSystem::j_getSecurityManager(Frame *callerFrame) {
	ObjectInfo *objInf = globalObjectStack->getObjectInfo(classHashRef);
	if(objInf) {
		unsigned long secMgr = 0xFF000000L;
		ObjectField *field = objInf->getField("security");
		if(field) secMgr = field->getLong();
		callerFrame->push(secMgr);
	}
	else
		return newException("java/lang/NullPointerException", callerFrame);
	return 0L;
}

/* j_identityHashCodeL
 *
 * Returns the hashCode of the object
 */

unsigned long JSystem::j_identityHashCodeL(Frame *callerFrame) {
	// Do nothing!
	return 0L;
}

/* j_loadL
 *
 * Loads a code ... COME BACK !!!!
 */

unsigned long JSystem::j_loadL(Frame *callerFrame) {
	unsigned long strRef = callerFrame->pop();
	return 0L;
}

/* j_loadLibraryL
 *
 * Loads a Library .... COME BACK !!!!
 */

unsigned long JSystem::j_loadLibraryL(Frame *callerFrame) {
	unsigned long libNameRef = callerFrame->pop();
	return 0L;
}

/* j_mapLibraryNameL
 *
 * Maps a library to a platform-specific name ...
 * HUH ???? COME BACK !!!!
 */

unsigned long JSystem::j_mapLibraryNameL(Frame *callerFrame) {
	return 0L;
}

/* j_runFinalization
 *
 * Runs the finalize-method on all Objects awaiting
 * to be cleaned! (See also gc)
 */

unsigned long JSystem::j_runFinalization(Frame *callerFrame) {
	// DO nothing, this is done in the
	// Garbage collector!
	return 0L;
}

/* j_runFinalizersOnExitZ
 *
 * Sets a flag to turn finalization on/off
 * This is IGNORED in this VM !!!
 */

unsigned long JSystem::j_runFinalizersOnExitZ(Frame *callerFrame) {
	unsigned long flag = callerFrame->pop();
	return 0L;
}

/* j_setErrL
 *
 * Sets a new Stream for the stderr
 */

unsigned long JSystem::j_setErrL(Frame *callerFrame) {
	unsigned long ioRef = callerFrame->pop();
	ObjectInfo *objInf = globalObjectStack->getObjectInfo(classHashRef);
	if(objInf) {
		ObjectField *field = objInf->getField("err");
		if(field) field->setLong(ioRef);
	}
	else
		return newException("java/lang/NullPointerException", callerFrame);
}

/* j_setInL
 *
 * Sets a new Stream for the stdin
 */

unsigned long JSystem::j_setInL(Frame *callerFrame) {
	unsigned long ioRef = callerFrame->pop();
	ObjectInfo *objInf = globalObjectStack->getObjectInfo(classHashRef);
	if(objInf) {
		ObjectField *field = objInf->getField("in");
		if(field) field->setLong(ioRef);
	}
	else
		return newException("java/lang/NullPointerException", callerFrame);
}

/* j_setOutL
 *
 * Sets a new Stream for the stderr
 */

unsigned long JSystem::j_setOutL(Frame *callerFrame) {
	unsigned long ioRef = callerFrame->pop();
	ObjectInfo *objInf = globalObjectStack->getObjectInfo(classHashRef);
	if(objInf) {
		ObjectField *field = objInf->getField("out");
		if(field) field->setLong(ioRef);
	}
	else
		return newException("java/lang/NullPointerException", callerFrame);
}

/* j_setPropertiesL
 *
 * Sets the properties
 */

unsigned long JSystem::j_setPropertiesL(Frame *callerFrame) {
	unsigned long propRef = callerFrame->pop();
	ObjectInfo *objInf = globalObjectStack->getObjectInfo(classHashRef);
	if(objInf) {
		ObjectField *field = objInf->getField("props");
		if(field) field->setLong(propRef);
	}
	else
		return newException("java/lang/NullPointerException", callerFrame);
}

/* j_setPropertyLL
 *
 * Sets an individual Property
 */

unsigned long JSystem::j_setPropertyLL(Frame *callerFrame) {
	unsigned long strDef = callerFrame->pop();
	unsigned long strRef = callerFrame->pop();
	// COME BACK !!!! This should check the SecurityManager first!
	ObjectInfo *objInf = globalObjectStack->getObjectInfo(classHashRef);
	if(objInf) {
		unsigned long propRef = 0xFF000000L;
		ObjectField *field = objInf->getField("props");
		if(field) propRef = field->getLong();

		ObjectInfo *propInf = globalObjectStack->getObjectInfo(propRef);
		if(propInf) {
			Java *propCl = propInf->getClassHandler();

			// Get return value:

			callerFrame->push(strRef);
			unsigned long retVal = j_getPropertyL(callerFrame);
			if(retVal != 0L) return retVal;

			unsigned long previous = callerFrame->pop();

			callerFrame->push(propRef);
			callerFrame->push(strRef);
			callerFrame->push(strDef);
			retVal = propCl->runMethod("setProperty(Ljava/lang/String;Ljava/lang/String;)Ljava/lang/Object;", callerFrame);
			if(retVal != 0L) return retVal;

			callerFrame->pop(); // Remove Object
			callerFrame->push(previous);
			return 0L;
		}
		else
			return newException("java/lang/NullPointerException", callerFrame);
	}
	else
		return newException("java/lang/NullPointerException", callerFrame);
}

/* j_setSecurityManagerL
 *
 * Sets a new SecurityManager
 */

unsigned long JSystem::j_setSecurityManagerL(Frame *callerFrame) {
	unsigned long smRef = callerFrame->pop();
	ObjectInfo *objInf = globalObjectStack->getObjectInfo(classHashRef);
	if(objInf) {
		ObjectField *field = objInf->getField("security");
		if(field) field->setLong(smRef);
	}
	else
		return newException("java/lang/NullPointerException", callerFrame);
}
//>
/*
 * JJJJJ  SSSS Y   Y  SSSS TTTTT EEEEE M   M       PPPP  RRRR  III N   N TTTTT  SSSS TTTTT RRRR  EEEEE  AAA  M   M
 *     J S     Y   Y S       T   E     MM MM       P   P R   R  I  NN  N   T   S       T   R   R E     A   A MM MM
 *     J  SSS   YYY   SSS    T   EEE   M M M       PPPP  RRRR   I  N N N   T    SSS    T   RRRR  EEE   AAAAA M M M
 * J   J     S   Y       S   T   E     M   M       P     R      I  N  NN   T       S   T   R   R E     A   A M   M
 *  JJJ  SSSS    Y   SSSS    T   EEEEE M   M _____ P     R     III N   N   T   SSSS    T   R   R EEEEE A   A M   M
 */
//<
JSystem_PrintStream::JSystem_PrintStream() : Java() {
	JavaStream *myStream = new JavaFileStream("java/io/PrintStream.class");
//	load(myStream);
	delete myStream;
}

JSystem_PrintStream::~JSystem_PrintStream() {
	// Do Nothing
}

unsigned long JSystem_PrintStream::runMethod(char *methodName, Frame *callerFrame) {
	if(!(status & JAVA_STATUS_INITIALIZED)) initialize();
#ifdef JDEBUG
	if(debug) {
		Forbid();
		printf("Running JSystem_PrintStream::%s\n", methodName);
		Permit();
	}
#endif
	if(!strcmp(methodName, "<init>(Ljava/io/OutputStream;)V")) return j_initL(callerFrame);
	if(!strcmp(methodName, "<init>(Ljava/io/OutputStream;Z)V")) return j_initLZ(callerFrame);
	if(!strcmp(methodName, "<clinit>()V")) return j_clinit(callerFrame);
	if(!strcmp(methodName, "checkError()Z")) return j_checkError(callerFrame);
	if(!strcmp(methodName, "close()V")) return j_close(callerFrame);
	if(!strcmp(methodName, "flush()V")) return j_flush(callerFrame);
	if(!strcmp(methodName, "print(Z)V")) return j_printZ(callerFrame);
	if(!strcmp(methodName, "print(C)V")) return j_printC(callerFrame);
	if(!strcmp(methodName, "print([C)V")) return j_printAC(callerFrame);
	if(!strcmp(methodName, "print(D)V")) return j_printD(callerFrame);
	if(!strcmp(methodName, "print(F)V")) return j_printF(callerFrame);
	if(!strcmp(methodName, "print(I)V")) return j_printI(callerFrame);
	if(!strcmp(methodName, "print(J)V")) return j_printJ(callerFrame);
	if(!strcmp(methodName, "print(Ljava/lang/Object;)V")) return j_printL(callerFrame);
	if(!strcmp(methodName, "print(Ljava/lang/String;)V")) return j_printL2(callerFrame);
	if(!strcmp(methodName, "println()V")) return j_println(callerFrame);
	if(!strcmp(methodName, "println(Z)V")) return j_printlnZ(callerFrame);
	if(!strcmp(methodName, "println(C)V")) return j_printlnC(callerFrame);
	if(!strcmp(methodName, "println([C)V")) return j_printlnAC(callerFrame);
	if(!strcmp(methodName, "println(D)V")) return j_printlnD(callerFrame);
	if(!strcmp(methodName, "println(F)V")) return j_printlnF(callerFrame);
	if(!strcmp(methodName, "println(I)V")) return j_printlnI(callerFrame);
	if(!strcmp(methodName, "println(J)V")) return j_printlnJ(callerFrame);
	if(!strcmp(methodName, "println(Ljava/lang/Object;)V")) return j_printlnL(callerFrame);
	if(!strcmp(methodName, "println(Ljava/lang/String;)V")) return j_printlnL2(callerFrame);
	if(!strcmp(methodName, "setError()V")) return j_setError(callerFrame);
	if(!strcmp(methodName, "write([BII)V")) return j_writeABII(callerFrame);
	if(!strcmp(methodName, "write([B)V")) return j_writeAB(callerFrame);
	if(!strcmp(methodName, "write(I)V")) return j_writeI(callerFrame);
	return Java::runMethod(methodName, callerFrame);
}

unsigned long JSystem_PrintStream::j_initL(Frame *callerFrame) {
	// Only remove things from stack!!
	callerFrame->pop();
	callerFrame->pop();
	return 0L;
}

unsigned long JSystem_PrintStream::j_initLZ(Frame *callerFrame) {
	// Only remove things from stack!!
	callerFrame->pop();
	callerFrame->pop();
	callerFrame->pop();
	return 0L;
}

unsigned long JSystem_PrintStream::j_clinit(Frame *callerFrame) {
	// Only remove things from stack!!
	// Hmmm. there shouldn't be anything on the stack!

	return 0L;
}

unsigned long JSystem_PrintStream::j_checkError(Frame *callerFrame) {
	callerFrame->pop();
	callerFrame->push(0L);
	return 0L;
}

unsigned long JSystem_PrintStream::j_close(Frame *callerFrame) {
	callerFrame->pop();
	return 0L;
}

unsigned long JSystem_PrintStream::j_flush(Frame *callerFrame) {
	callerFrame->pop();
	return 0L;
}

unsigned long JSystem_PrintStream::j_printZ(Frame *callerFrame) {
	unsigned long val=callerFrame->pop();
	callerFrame->pop();	// get "this"

	if(val)
		printString("true");
	else
		printString("false");

	return 0L;
}

unsigned long JSystem_PrintStream::j_printC(Frame *callerFrame) {
	char val = (char)callerFrame->pop();
	callerFrame->pop();
	char *message = new char[2];

	if(message) {
		message[0] = (char)val;
		message[1] = 0;

		printString(message);

		delete[] message;
	}
	return 0L;
}

unsigned long JSystem_PrintStream::j_printAC(Frame *callerFrame) {
	// COME BACK !!!!
	callerFrame->pop();
	callerFrame->pop();
	return 0L;
}

unsigned long JSystem_PrintStream::j_printD(Frame *callerFrame) {
	double dbVal = 0.0;
	unsigned long *dbPtrHi = (unsigned long *)&dbVal;
	unsigned long *dbPtrLo = ((unsigned long *)&dbVal) + sizeof(unsigned long);

	*dbPtrLo = callerFrame->pop();
	*dbPtrHi = callerFrame->pop();
	callerFrame->pop();

	char *message = new char[1024];
	if(message) {
		Forbid();
		sprintf(message, "%f", (float)dbVal);
		Permit();

		printString(message);

		delete[] message;
	}

	return 0L;
}

unsigned long JSystem_PrintStream::j_printF(Frame *callerFrame) {
	float flVal = 0.0;
	unsigned long *flPtr = (unsigned long *)&flVal;

	*flPtr = callerFrame->pop();
	callerFrame->pop();

	char *message = new char[1024];
	if(message) {
		Forbid();
		sprintf(message, "%f", flVal);
		Permit();

		printString(message);

		delete[] message;
	}

	return 0L;
}

unsigned long JSystem_PrintStream::j_printI(Frame *callerFrame) {
	unsigned long val = callerFrame->pop();
	callerFrame->pop();
	char *message = new char[256];

	if(message) {
		Forbid();
		sprintf(message, "%i", (int)val);
		Permit();

		printString(message);

		delete[] message;
	}

	return 0L;
}

unsigned long JSystem_PrintStream::j_printJ(Frame *callerFrame) {
	unsigned long loVal = callerFrame->pop();
	unsigned long hiVal = callerFrame->pop();
	unsigned long me = callerFrame->pop();
	int negative = 0;

	if((hiVal & 0x80000000L) == 0x80000000L) {
		negative = 1;
		hiVal ^= 0xFFFFFFFFL;
		loVal ^= 0xFFFFFFFFL;

		loVal++;
		if(loVal == 0L) hiVal++;
	}

	double dbVal = hiVal;
	dbVal *= 65536.0;
	dbVal *= 65536.0;
	dbVal += loVal;

	if(negative) dbVal = -dbVal;

	char *message = new char[256];

	if(message) {
		Forbid();
		sprintf(message, "%1.0f", (float)dbVal);
		Permit();

		printString(message);

		delete[] message;
	}


	return 0L;
}

unsigned long JSystem_PrintStream::j_printL(Frame *callerFrame) {
	// COME BACK !!!!
	callerFrame->pop();
	callerFrame->pop();
	return 0L;
}

unsigned long JSystem_PrintStream::j_printL2(Frame *callerFrame) {
	unsigned long hash = callerFrame->pop();
	callerFrame->pop();

	ObjectInfo *objInf = globalObjectStack->getObjectInfo(hash);

	if(objInf) {
		unsigned long len=0L;
		unsigned short *buffer=NULL;
		char *message;
		ObjectField *field = objInf->getField("<length>");
		if(field) len = field->getLong();
		field = objInf->getField("<content>");
		if(field) buffer = (unsigned short *)field->getGeneric();

		if(buffer) {
			message = new char[len+10];

			if(message) {
				for(int i=0; i<len; i++) {
					message[i] = (char)buffer[i];
				}
				message[len] = 0;

				printString(message);

				delete[] message;
			}
		}
	}
	return 0L;
}

void JSystem_PrintStream::printLnOnly() {
	printString("\n");
}

unsigned long JSystem_PrintStream::j_println(Frame *callerFrame) {
	callerFrame->pop();
	printLnOnly();
	return 0L;
}

unsigned long JSystem_PrintStream::j_printlnZ(Frame *callerFrame) {
	Forbid();
	j_printZ(callerFrame);
	printLnOnly();
	Permit();
	return 0L;
}

unsigned long JSystem_PrintStream::j_printlnC(Frame *callerFrame) {
	Forbid();
	j_printC(callerFrame);
	printLnOnly();
	Permit();
	return 0L;
}

unsigned long JSystem_PrintStream::j_printlnAC(Frame *callerFrame) {
	Forbid();
	j_printAC(callerFrame);
	printLnOnly();
	Permit();
	return 0L;
}

unsigned long JSystem_PrintStream::j_printlnD(Frame *callerFrame) {
	Forbid();
	j_printD(callerFrame);
	printLnOnly();
	Permit();
	return 0L;
}

unsigned long JSystem_PrintStream::j_printlnF(Frame *callerFrame) {
	Forbid();
	j_printF(callerFrame);
	printLnOnly();
	Permit();
	return 0L;
}

unsigned long JSystem_PrintStream::j_printlnI(Frame *callerFrame) {
	Forbid();
	j_printI(callerFrame);
	printLnOnly();
	Permit();
	return 0L;
}

unsigned long JSystem_PrintStream::j_printlnJ(Frame *callerFrame) {
	Forbid();
	j_printJ(callerFrame);
	printLnOnly();
	Permit();
	return 0L;
}

unsigned long JSystem_PrintStream::j_printlnL(Frame *callerFrame) {
	Forbid();
	j_printL(callerFrame);
	printLnOnly();
	Permit();
	return 0L;
}

unsigned long JSystem_PrintStream::j_printlnL2(Frame *callerFrame) {
	j_printL2(callerFrame);
	printLnOnly();
	return 0L;
}

extern int count;

void JSystem_PrintStream::printString(char *str) {
	Forbid();
	count++;
	Permit();

#ifdef JDEBUG2
	if(debug) {
		Forbid();
		printf("String to Print: %s\n", str);
		Permit();
	}
#endif

#ifndef USESTDOUT
	struct MsgPort *mainport;
	struct MsgPort *replyport;
	struct Message *replyMsg;
	struct java_message *mainMsg = new java_message;
	ULONG mysignal;

	if(mainMsg) {
		mainMsg->amigaMessage.mn_Length = sizeof(struct java_message);
		mainMsg->messageType = MESSAGE_TYPE_WRITESTDOUT;
		mainMsg->hashRef = 0xFF000000L;
		mainMsg->message = str;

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

		delete mainMsg;
	}
#else
	Forbid();
	printf(str);
	Permit();
#endif
}

unsigned long JSystem_PrintStream::j_setError(Frame *callerFrame) {
	// COME BACK !!!!
	callerFrame->pop();
	return 0;
}

unsigned long JSystem_PrintStream::j_writeAB(Frame *callerFrame) {
	unsigned long arrRef = callerFrame->pop();
	unsigned long me = callerFrame->pop();

	ObjectInfo *arrInf = globalObjectStack->getObjectInfo(arrRef);
	if(!arrInf) return newException("java/lang/NullPointerException", callerFrame);

	unsigned long arrSize = 0L;
	char *arrContent = NULL;

	ObjectField *field = arrInf->getField("<size>");
	if(field) arrSize = field->getLong();
	field = arrInf->getField("<content>");
	if(field) arrContent = (char *)field->getGeneric();

	if(!arrContent) return newException("java/lang/NullPointerException", callerFrame);

	char *myBuf = new char[arrSize+1];
	if(!myBuf) return newException("java/lang/OutOfMemoryError", callerFrame);
	for(int i=0; i<arrSize; i++) myBuf[i] = arrContent[i];
	myBuf[arrSize] = 0;
	printString(myBuf);
	delete[] myBuf;
	return 0;
}

unsigned long JSystem_PrintStream::j_writeABII(Frame *callerFrame) {
	unsigned long len = callerFrame->pop();
	unsigned long ofs = callerFrame->pop();
	unsigned long arrRef = callerFrame->pop();
	unsigned long me = callerFrame->pop();

	ObjectInfo *arrInf = globalObjectStack->getObjectInfo(arrRef);
	if(!arrInf) return newException("java/lang/NullPointerException", callerFrame);

	unsigned long arrSize = 0L;
	char *arrContent = NULL;

	ObjectField *field = arrInf->getField("<size>");
	if(field) arrSize = field->getLong();
	field = arrInf->getField("<content>");
	if(field) arrContent = (char *)field->getGeneric();

	if(!arrContent) return newException("java/lang/NullPointerException", callerFrame);
	if((ofs >= arrSize) || (ofs+len > arrSize)) return newException("java/lang/ArrayIndexOutOfBoundsException", callerFrame);

	char *myBuf = new char[len+1];
	if(!myBuf) return newException("java/lang/OutOfMemoryError", callerFrame);
	for(int i=0; i<len; i++) myBuf[i] = arrContent[ofs+i];
	myBuf[len] = 0;
	printString(myBuf);
	delete[] myBuf;
	return 0;
}

unsigned long JSystem_PrintStream::j_writeI(Frame *callerFrame) {
	unsigned long val = callerFrame->pop();
	callerFrame->pop();

	char *myBuf = new char[2];
	if(!myBuf) return newException("java/lang/OutOfMemoryError", callerFrame);
	myBuf[0] = (char)val;
	myBuf[1] = 0;
	printString(myBuf);
	delete[] myBuf;
	return 0;
}
//>
/*
 * JJJJJ  SSSS Y   Y  SSSS TTTTT EEEEE M   M       III N   N PPPP  U   U TTTTT  SSSS TTTTT RRRR  EEEEE  AAA  M   M
 *     J S     Y   Y S       T   E     MM MM        I  NN  N P   P U   U   T   S       T   R   R E     A   A MM MM
 *     J  SSS   YYY   SSS    T   EEE   M M M        I  N N N PPPP  U   U   T    SSS    T   RRRR  EEE   AAAAA M M M
 * J   J     S   Y       S   T   E     M   M        I  N  NN P     U   U   T       S   T   R   R E     A   A M   M
 *  JJJ  SSSS    Y   SSSS    T   EEEEE M   M _____ III N   N P      UUU    T   SSSS    T   R   R EEEEE A   A M   M
 */
//<
JSystem_InputStream::JSystem_InputStream() : Java() {
	JavaStream *myStream = new JavaFileStream("java/io/InputStream.class");
//	load(myStream);
	delete myStream;
}

JSystem_InputStream::~JSystem_InputStream() {
	// Do Nothing
}

unsigned long JSystem_InputStream::runMethod(char *methodName, Frame *callerFrame) {
	if(!(status & JAVA_STATUS_INITIALIZED)) initialize();
#ifdef JDEBUG
	if(debug) {
		Forbid();
		printf("Running JSystem_InputStream::%s\n", methodName);
		Permit();
	}
#endif
	if(!strcmp(methodName, "<clinit>()V")) return j_clinit(callerFrame);
	return Java::runMethod(methodName, callerFrame);
}

/* j_clinit
 *
 * Necessary for the VM to run
 */

unsigned long JSystem_InputStream::j_clinit(Frame *callerFrame) {
	return 0L;
}
//>
/*
 * JJJJJ  AAA  RRRR  RRRR   AAA  Y   Y
 *     J A   A R   R R   R A   A Y   Y
 *     J AAAAA RRRR  RRRR  AAAAA  YYY
 * J   J A   A R   R R   R A   A   Y
 *  JJJ  A   A R   R R   R A   A   Y
 */
//<
JArray::JArray() {
	JavaStream *myStream = new JavaFileStream("java/lang/reflect/Array.class");
	load(myStream);
	delete myStream;
}

JArray::~JArray() {

}

unsigned long JArray::runMethod(char *methodName, Frame *callerFrame) {
	if(!(status & JAVA_STATUS_INITIALIZED)) initialize();
#ifdef JDEBUG
	if(debug) {
		Forbid();
		printf("Running JArray::%s\n", methodName);
		Permit();
	}
#endif
	if(!strcmp(methodName, "<clinit>()V")) return j_clinit(callerFrame);
	return Java::runMethod(methodName, callerFrame);
}

unsigned long JArray::create(int type, unsigned long size) {
	unsigned long retVal = instantiate();

	if(retVal != 0xFF000000L) {
		ObjectInfo *objInf = globalObjectStack->getObjectInfo(retVal);
		if(objInf) {
			objInf->addField("<dim>", "G");
			objInf->addField("<size>", "G");
			objInf->addField("<type>", "G");
			objInf->addField("<content>", "G");

			ObjectField *field = objInf->getField("<type>");
			if(field) field->setLong(type);
			field = objInf->getField("<size>");
			if(field) field->setLong(size);
			field = objInf->getField("<dim>");
			if(field) field->setLong(1L);
			field = objInf->getField("<content>");

			unsigned char *myPtr = NULL;

			switch(type) {
				case JAVA_ARRAY_BOOLEAN:
				case JAVA_ARRAY_BYTE:
					myPtr = new unsigned char[size];
					if(myPtr) {
						for(unsigned long i=0; i<size; myPtr[i++]=0);
					}
					break;

				case JAVA_ARRAY_CHAR:
				case JAVA_ARRAY_SHORT:
					myPtr = new unsigned char[size*2L];
					if(myPtr) {
						for(unsigned long i=0; i<(size*2L); myPtr[i++]=0);
					}
					break;

				case JAVA_ARRAY_FLOAT:
				case JAVA_ARRAY_INT:
					myPtr = new unsigned char[size*4L];
					if(myPtr) {
						for(unsigned long i=0; i<(size*4L); myPtr[i++]=0);
					}
					break;

				case JAVA_ARRAY_REF:
					myPtr = new unsigned char[size*4L];
					if(myPtr) {
						for(unsigned long i=0; i<(size*4); i++) {
							if((i&3L)==0L)
								myPtr[i] = 0xFF;
							else
								myPtr[i] = 0;
						}
					}
					break;

				case JAVA_ARRAY_LONG:
				case JAVA_ARRAY_DOUBLE:
					myPtr = new unsigned char[size*8L];
					if(myPtr) {
						for(unsigned long i=0; i<(size*8L); myPtr[i++]=0);
					}
					break;
			}
			if(field) field->setGeneric((char *)myPtr);
		}
	}

	return retVal;
}

unsigned long JArray::aCreate(char *className, unsigned long size) {
	unsigned long retVal = create(JAVA_ARRAY_REF, size);
#ifdef JDEBUG
	if(debug) {
		Forbid();
		printf("Creating array of type %s, size %i\n", className, (int)size);
		Permit();
	}
#endif

	if(retVal != 0xFF000000L) {
		ObjectInfo *objInf = globalObjectStack->getObjectInfo(retVal);
		if(objInf) {
			objInf->addField("<class>", "G");
			ObjectField *field = objInf->getField("<class>");
			if(field) {
				char *clNameCopy = new char[strlen(className)+1];
				strcpy(clNameCopy, className);
				field->setGeneric(clNameCopy);
			}
		}
#ifdef JDEBUG
	if(debug) {
		Forbid();
		printf("All SHOULD be fine !!!\n");
		Permit();
	}
#endif
	}

	return retVal;
}

unsigned long JArray::multiCreate(char *className, unsigned long dimensions, Frame *dimensionsFrame) {
	unsigned long retVal;
	if(dimensions > 1) {
		retVal = instantiate();

		if(retVal != 0xFF000000L) {
			ObjectInfo *objInf = globalObjectStack->getObjectInfo(retVal);
			if(objInf) {
				signed long size = dimensionsFrame->peek(dimensions-1);
				objInf->addField("<dim>", "G");
				objInf->addField("<size>", "G");
				objInf->addField("<type>", "G");
				objInf->addField("<content>", "G");

				ObjectField *field = objInf->getField("<type>");
				if(field) field->setLong(JAVA_ARRAY_REF);
				field = objInf->getField("<size>");
				if(field) field->setLong(size);
				field = objInf->getField("<dim>");
				if(field) field->setLong(dimensions);
				field = objInf->getField("<type>");
				if(field) field->setLong(JAVA_ARRAY_REF);
				field = objInf->getField("<content>");

				unsigned long *myPtr = new unsigned long[size];
				if(myPtr) {
					field->setGeneric((char *)myPtr);

					// Recursively Fill Array ...
					for(unsigned long i=0; i<size; i++) {
						myPtr[i] = multiCreate(className+1, dimensions-1, dimensionsFrame);
					}
				}
				else return 0xFF000000L;
			}
			return retVal;
		}
	}
	else {
		// Create a final 1-dimensional array
		switch(className[1]) {
			case 'B':
				return create(JAVA_ARRAY_BYTE, dimensionsFrame->peek(0));
			case 'C':
				return create(JAVA_ARRAY_CHAR, dimensionsFrame->peek(0));
			case 'F':
				return create(JAVA_ARRAY_FLOAT, dimensionsFrame->peek(0));
			case 'D':
				return create(JAVA_ARRAY_DOUBLE, dimensionsFrame->peek(0));
			case 'I':
				return create(JAVA_ARRAY_INT, dimensionsFrame->peek(0));
			case 'Z':
				return create(JAVA_ARRAY_BOOLEAN, dimensionsFrame->peek(0));
			case 'S':
				return create(JAVA_ARRAY_SHORT, dimensionsFrame->peek(0));
			case 'J':
				return create(JAVA_ARRAY_LONG, dimensionsFrame->peek(0));
			case 'L':
				return aCreate(className+1, dimensionsFrame->peek(0));
		}
	}

	return 0xFF000000L;
}

/* j_clinit
 *
 * Necessary for the VM to run
 */

unsigned long JArray::j_clinit(Frame *callerFrame) {
	return 0L;
}

//>
/*
 * JJJJJ BBBB   OOO   OOO  L     EEEEE  AAA  N   N
 *     J B   B O   O O   O L     E     A   A NN  N
 *     J BBBB  O   O O   O L     EEE   AAAAA N N N
 * J   J B   B O   O O   O L     E     A   A N  NN
 *  JJJ  BBBB   OOO   OOO  LLLLL EEEEE A   A N   N
 */
//<
JBoolean::JBoolean() {
	JavaStream *myStream = new JavaFileStream("java/lang/Boolean.class");
	load(myStream);
	delete myStream;
}

JBoolean::~JBoolean() {
	// Do nothing (yet)
}

unsigned long JBoolean::instantiate() {
	unsigned long newBool = Java::instantiate();

	ObjectInfo *objInf = globalObjectStack->getObjectInfo(newBool);

	if(objInf) {
		objInf->addField("<booleanValue>", "Z");
	}

	return newBool;
}

unsigned long JBoolean::runMethod(char *methodName, Frame *callerFrame) {
	if(!(status & JAVA_STATUS_INITIALIZED)) initialize();
#ifdef JDEBUG
	if(debug) {
		Forbid();
		printf("Running JBoolean::%s\n", methodName);
		Permit();
	}
#endif
	if(!strcmp(methodName, "<clinit>()V")) return j_clinit(callerFrame);
	if(!strcmp(methodName, "<init>(Z)V")) return j_initZ(callerFrame);
	if(!strcmp(methodName, "<init>(Ljava/lang/String;)V")) return j_initL(callerFrame);
	if(!strcmp(methodName, "booleanValue()Z")) return j_booleanValue(callerFrame);
	if(!strcmp(methodName, "equals(Ljava/lang/Object;)Z")) return j_equalsL(callerFrame);
	if(!strcmp(methodName, "getBoolean(Ljava/lang/String;)Z")) return j_getBooleanL(callerFrame);
	if(!strcmp(methodName, "hashCode()I")) return j_hashCode(callerFrame);
	if(!strcmp(methodName, "toString()Ljava/lang/String;")) return j_toString(callerFrame);
	if(!strcmp(methodName, "valueOf(Ljava/lang/String;)Ljava/lang/Boolean;")) return j_valueOfL(callerFrame);
	return Java::runMethod(methodName, callerFrame);
}

/* j_clinit
 *
 * The class-initializer. This should populate
 * the static fields.
 */

unsigned long JBoolean::j_clinit(Frame *callerFrame) {
	ObjectInfo *objInf = globalObjectStack->getObjectInfo(classHashRef);
	if(objInf) {
		ObjectField *field = objInf->getField("FALSE");
		if(field) {
			unsigned long newBool = instantiate();
			callerFrame->push(newBool);
			callerFrame->push(0L);
			j_initZ(callerFrame);
			field->setLong(newBool);
		}
		field = objInf->getField("TRUE");
		if(field) {
			unsigned long newBool = instantiate();
			callerFrame->push(newBool);
			callerFrame->push(1L);
			j_initZ(callerFrame);
			field->setLong(newBool);
		}

		// COME BACK !!!! Replace with Primitive type here!
		field = objInf->getField("TYPE");
		if(field) field->setLong(0xFF000000L);

		return 0L;
	}
	else
		return newException("java/lang/ExceptionInInitializerError", callerFrame);
}

/* j_initZ
 *
 * Initialize from given boolean value
 */

unsigned long JBoolean::j_initZ(Frame *callerFrame) {
	unsigned long boolVal = callerFrame->pop();
	unsigned long me = callerFrame->pop();

	ObjectInfo *objInf = globalObjectStack->getObjectInfo(me);

	if(objInf) {
		ObjectField *field = objInf->getField("<booleanValue>");
		if(field) field->setLong(boolVal);
		return 0L;
	}
	else
		return newException("java/lang/NullPointerException", callerFrame);
}

/* j_initL
 *
 * Initializes with the given String (must be
 * either "true" or "false"
 */

unsigned long JBoolean::j_initL(Frame *callerFrame) {
	unsigned long strRef = callerFrame->pop();
	unsigned long me = callerFrame->pop();

	ObjectInfo *objInf = globalObjectStack->getObjectInfo(me);
	ObjectInfo *strInf = globalObjectStack->getObjectInfo(strRef);

	if(objInf && strInf) {
		unsigned long myContent = 0L;
		unsigned long strSize = 0L;
		unsigned short *strContent = NULL;
		ObjectField *field = strInf->getField("<length>");
		if(field) strSize = field->getLong();
		field = strInf->getField("<content>");
		if(field) strContent = (unsigned short *)field->getGeneric();

		if(strContent) {
			if(strSize == 4) {
				if(((strContent[0] == 't') || (strContent[0] == 'T')) &&
				   ((strContent[1] == 'r') || (strContent[1] == 'R')) &&
				   ((strContent[2] == 'u') || (strContent[2] == 'U')) &&
				   ((strContent[3] == 'e') || (strContent[3] == 'E')))
					myContent = 1L;
			}
		}

		field = objInf->getField("<booleanValue>");
		if(field) field->setLong(myContent);

		return 0L;
	}
	else
		return newException("java/lang/NullPointerException", callerFrame);
}

/* j_booleanValue
 *
 * returns the boolean value that this object
 * represents
 */

unsigned long JBoolean::j_booleanValue(Frame *callerFrame) {
	unsigned long me = callerFrame->pop();

	ObjectInfo *objInf = globalObjectStack->getObjectInfo(me);

	if(objInf) {
		ObjectField *field = objInf->getField("<booleanValue>");
		if(field)
			callerFrame->push(field->getLong());
		else
			callerFrame->push(0L);
		return 0L;
	}
	else
		return newException("java/lang/NullPointerException", callerFrame);
}

/* j_equalsL
 *
 * Returns true, if other Object is also of type
 * Boolean and represents the same value.
 */

unsigned long JBoolean::j_equalsL(Frame *callerFrame) {
	unsigned long othObj = callerFrame->pop();
	unsigned long me = callerFrame->pop();

	ObjectInfo *objInf = globalObjectStack->getObjectInfo(me);
	ObjectInfo *othInf = globalObjectStack->getObjectInfo(othObj);

	if(objInf && othInf) {
		Java *othCl = othInf->getClassHandler();
		if(othCl->instanceOf("java/lang/Boolean")) {
			unsigned long othContent = 0L;
			unsigned long myContent = 0L;
			ObjectField *field = othInf->getField("<booleanValue>");
			if(field) othContent = field->getLong();
			field = objInf->getField("<booleanValue>");
			if(field) myContent = field->getLong();

			if(myContent == othContent)
				callerFrame->push(1L);
			else
				callerFrame->push(0L);
			return 0L;
		}
		else
			return newException("java/lang/ClassCastException", callerFrame);
	}
	else
		return newException("java/lang/NullPointerException", callerFrame);
}

/* j_getBooleanL
 *
 * Returns true, if the String is equal (ignoring
 * case) to "true"
 */

unsigned long JBoolean::j_getBooleanL(Frame *callerFrame) {
	unsigned long strRef = callerFrame->pop();

	ObjectInfo *strInf = globalObjectStack->getObjectInfo(strRef);

	if(strInf) {
		unsigned long myContent = 0L;
		unsigned long strSize = 0L;
		unsigned short *strContent = NULL;
		ObjectField *field = strInf->getField("<length>");
		if(field) strSize = field->getLong();
		field = strInf->getField("<content>");
		if(field) strContent = (unsigned short *)field->getGeneric();

		if(strContent) {
			if(strSize == 4) {
				if(((strContent[0] == 't') || (strContent[0] == 'T')) &&
				   ((strContent[1] == 'r') || (strContent[1] == 'R')) &&
				   ((strContent[2] == 'u') || (strContent[2] == 'U')) &&
				   ((strContent[3] == 'e') || (strContent[3] == 'E')))
					myContent = 1L;
			}
		}
		callerFrame->push(myContent);
		return 0L;
	}
	else
		return newException("java/lang/NullPointerException", callerFrame);
}

/* j_hashCode
 *
 * returns the (predefined) hash code
 */

unsigned long JBoolean::j_hashCode(Frame *callerFrame) {
	unsigned long exc = j_booleanValue(callerFrame);
	if(exc != 0L) return exc;

	unsigned long bVal = callerFrame->pop();
	if(bVal == 0L)
		callerFrame->push(1237L);
	else
		callerFrame->push(1231L);
	return 0L;
}

/* j_toString
 *
 * Turns the boolean content of this object
 * into the string "true" or "false"
 */

unsigned long JBoolean::j_toString(Frame *callerFrame) {
	unsigned long exc = j_booleanValue(callerFrame);
	if(exc != 0L) return exc;

	JString *strCl = (JString *)globalClassStack->getClass("java/lang/String");

	unsigned long bVal = callerFrame->pop();
	unsigned long newStr = strCl->instantiate();

	if(bVal == 0L)
		strCl->initStringFromCString(newStr, "false");
	else
		strCl->initStringFromCString(newStr, "true");

	callerFrame->push(newStr);
	return 0L;
}

/* j_valueOfL
 *
 * Turns a String into a Boolean Class
 */

unsigned long JBoolean::j_valueOfL(Frame *callerFrame) {
	unsigned long str = callerFrame->pop();
	unsigned long newBool = instantiate();

	callerFrame->push(newBool);
	callerFrame->push(str);

	unsigned long exc = j_initL(callerFrame);
	if(exc != 0L) return exc;

	callerFrame->push(newBool);
	return 0L;
}
//>
/*
 * JJJJJ BBBB  Y   Y TTTTT EEEEE
 *     J B   B Y   Y   T   E
 *     J BBBB   YYY    T   EEE
 * J   J B   B   Y     T   E
 *  JJJ  BBBB    Y     T   EEEEE
 */
//<
JByte::JByte() {
	JavaStream *myStream = new JavaFileStream("java/lang/Byte.class");
	load(myStream);
	delete myStream;
}

JByte::~JByte() {
	// Do nothing (yet)
}

unsigned long JByte::instantiate() {
	unsigned long retVal = Java::instantiate();
	ObjectInfo *objInf = globalObjectStack->getObjectInfo(retVal);
	if(objInf) {
		objInf->addField("<byteValue>", "B");
	}
	return retVal;
}

unsigned long JByte::runMethod(char *methodName, Frame *callerFrame) {
	if(!(status & JAVA_STATUS_INITIALIZED)) initialize();
#ifdef JDEBUG
	if(debug) {
		Forbid();
		printf("Running JByte::%s\n", methodName);
		Permit();
	}
#endif
	if(!strcmp(methodName, "<clinit>()V")) return j_clinit(callerFrame);
	if(!strcmp(methodName, "<init>(B)V")) return j_initB(callerFrame);
	if(!strcmp(methodName, "<init>(Ljava/lang/String;)V")) return j_initL(callerFrame);
	if(!strcmp(methodName, "byteValue()B")) return j_byteValue(callerFrame);
	if(!strcmp(methodName, "compareTo(Ljava/lang/Byte;)I")) return j_compareToL(callerFrame);
	if(!strcmp(methodName, "compareTo(Ljava/lang/Object;)I")) return j_compareToL2(callerFrame);
	if(!strcmp(methodName, "decode(Ljava/lang/String;)Ljava/lang/Byte;")) return j_decodeL(callerFrame);
	if(!strcmp(methodName, "doubleValue()D")) return j_doubleValue(callerFrame);
	if(!strcmp(methodName, "equals(Ljava/lang/Object;)Z")) return j_equalsL(callerFrame);
	if(!strcmp(methodName, "floatValue()F")) return j_floatValue(callerFrame);
	if(!strcmp(methodName, "hashCode()I")) return j_hashCode(callerFrame);
	if(!strcmp(methodName, "intValue()I")) return j_intValue(callerFrame);
	if(!strcmp(methodName, "longValue()J")) return j_longValue(callerFrame);
	if(!strcmp(methodName, "parseByte(Ljava/lang/String;)B")) return j_parseByteL(callerFrame);
	if(!strcmp(methodName, "parseByte(Ljava/lang/String;I)B")) return j_parseByteLI(callerFrame);
	if(!strcmp(methodName, "shortValue()S")) return j_shortValue(callerFrame);
	if(!strcmp(methodName, "toString()Ljava/lang/String;")) return j_toString(callerFrame);
	if(!strcmp(methodName, "toString(B)Ljava/lang/String;")) return j_toStringB(callerFrame);
	if(!strcmp(methodName, "valueOf(Ljava/lang/String;)Ljava/lang/Byte;")) return j_valueOfL(callerFrame);
	if(!strcmp(methodName, "valueOf(Ljava/lang/String;I)Ljava/lang/Byte;")) return j_valueOfLI(callerFrame);
	return Java::runMethod(methodName, callerFrame);
}

/* j_clinit
 *
 * Class-Initialisation
 */

unsigned long JByte::j_clinit(Frame *callerFrame) {
	ObjectInfo *objInf = globalObjectStack->getObjectInfo(classHashRef);
	if(objInf) {
		ObjectField *field = objInf->getField("MAX_VALUE");
		if(field) field->setLong(0x0000007FL);
		field = objInf->getField("MIN_VALUE");
		if(field) field->setLong(0x00000080L);
		field = objInf->getField("TYPE");
		// COME BACK !!!! (once the Class-class is done
		if(field) field->setLong(0xFF000000L);
		return 0L;
	}
	else
		return newException("java/lang/ExceptionInInitializerException", callerFrame);
}

/* j_initB
 *
 * Constructs the Class with byte-argument
 */

unsigned long JByte::j_initB(Frame *callerFrame) {
	unsigned long byteVal = callerFrame->pop();
	unsigned long me = callerFrame->pop();

	ObjectInfo *objInf = globalObjectStack->getObjectInfo(me);
	if(objInf) {
		ObjectField *field = objInf->getField("<byteValue>");
		if(field) field->setLong(byteVal);
		return 0L;
	}
	else
		return newException("java/lang/NullPointerException", callerFrame);
}

/* j_initL
 *
 * Constructs the Class with String-argument
 */

unsigned long JByte::j_initL(Frame *callerFrame) {
	unsigned long str = callerFrame->pop();
	unsigned long me  = callerFrame->pop();

	callerFrame->push(str);
	unsigned long exc = j_parseByteL(callerFrame);
	if(exc != 0L) return exc;

	str = callerFrame->pop();
	callerFrame->push(me);
	callerFrame->push(str);
	return j_initB(callerFrame);
}

/* j_byteValue
 *
 * returns the current byte-value
 */

unsigned long JByte::j_byteValue(Frame *callerFrame) {
	unsigned long me = callerFrame->pop();
	ObjectInfo *objInf = globalObjectStack->getObjectInfo(me);
	if(objInf) {
		ObjectField *field = objInf->getField("<byteValue>");
		if(field)
			callerFrame->push(field->getLong());
		else
			callerFrame->push(0L);
		return 0L;
	}
	else
		return newException("java/lang/NullPointerException", callerFrame);
}

/* j_compareToL
 *
 * Compares this Byte to another Byte class
 */

unsigned long JByte::j_compareToL(Frame *callerFrame) {
	unsigned long exc = j_intValue(callerFrame);
	if(exc != 0L) return exc;
	signed long oth = callerFrame->pop();
	exc = j_intValue(callerFrame);
	if(exc != 0L) return exc;
	signed long me  = callerFrame->pop();

	me -= oth;

	callerFrame->push(me);

	return 0L;
}

/* j_compareToL2
 *
 * Compare this Byte to another Object.
 */

unsigned long JByte::j_compareToL2(Frame *callerFrame) {
	unsigned long oth = callerFrame->pop();
	unsigned long me = callerFrame->pop();

	ObjectInfo *othInf = globalObjectStack->getObjectInfo(oth);
	if(othInf) {
		Java *othCl = othInf->getClassHandler();
		if(othCl) {
			if(othCl->instanceOf("java/lang/Byte")) {
				callerFrame->push(me);
				callerFrame->push(oth);
				return j_compareToL(callerFrame);
			}
			else
				return newException("java/lang/ClassCastException", callerFrame);
		}
		else
			return newException("java/lang/NullPointerException", callerFrame);
	}
	else
		return newException("java/lang/NullPointerException", callerFrame);
}

/* j_decodeL
 *
 * Decodes a String into a Byte
 */

unsigned long JByte::j_decodeL(Frame *callerFrame) {
	unsigned long str = callerFrame->pop();

	ObjectInfo *strInf = globalObjectStack->getObjectInfo(str);

	if(strInf) {
		Java *strCl = strInf->getClassHandler();
		if(strCl) {
			int negative = 0;
			int basis    = 10;
			unsigned long pos = 0L;
			callerFrame->push(str);
			callerFrame->push(pos++);
			unsigned long exc = strCl->runMethod("charAt(I)C", callerFrame);
			if(exc != 0L) return exc;
			unsigned long chr = callerFrame->pop();

			if(chr == '-') {
				negative = 1;
				callerFrame->push(str);
				callerFrame->push(pos++);
				exc = strCl->runMethod("charAt(I)C", callerFrame);
				if(exc != 0L) return exc;
				chr = callerFrame->pop();
			}

			if(chr == '0') {
				basis = 8;
				callerFrame->push(str);
				callerFrame->push(pos);
				exc = strCl->runMethod("charAt(I)C", callerFrame);
				if(exc != 0L) return exc;
				chr = callerFrame->pop();
				if((chr == 'x') || (chr == 'X')) {
					basis = 16;
					pos++;
				}
			}
			else if(chr == '#') {
				basis = 16;
			}
			else pos--;

			callerFrame->push(str);
			callerFrame->push(pos);

			exc = strCl->runMethod("substring(II)Ljava/lang/String;", callerFrame);
			if(exc != 0L) return exc;
			callerFrame->push(basis);

			exc = j_parseByteLI(callerFrame);
			if(exc != 0L) return exc;

			unsigned long byteVal = callerFrame->pop();
			if(negative) byteVal = ((signed long)((signed char)(byteVal & 0x000000FFL)));

			callerFrame->push(instantiate());
			callerFrame->push(byteVal);
			return j_initB(callerFrame);
		}
		else
			return newException("java/lang/NullPointerException", callerFrame);
	}
	else
		return newException("java/lang/NullPointerException", callerFrame);
}

/* j_doubleValue
 *
 * returns the content as double-value
 */

unsigned long JByte::j_doubleValue(Frame *callerFrame) {
	unsigned long me = callerFrame->pop();
	ObjectInfo *objInf = globalObjectStack->getObjectInfo(me);
	if(objInf) {
		unsigned long byteVal = 0L;
		ObjectField *field = objInf->getField("<byteValue>");
		if(field) byteVal = field->getLong();

		double dbVal = (double)((signed char)(byteVal & 0x000000FFL));
		unsigned long *dbPtr = (unsigned long *)&dbVal;

		callerFrame->push(dbPtr[0]);
		callerFrame->push(dbPtr[1]);
		return 0L;
	}
	else
		return newException("java/lang/NullPointerException", callerFrame);
}

/* j_equalsL
 *
 * Returns true, if another Object equals this Byte
 */

unsigned long JByte::j_equalsL(Frame *callerFrame) {
	unsigned long exc = j_compareToL2(callerFrame);
	if(exc != 0L) return exc;
	unsigned long cmpRes = callerFrame->pop();
	if(cmpRes == 0L)
		callerFrame->push(1L);
	else
		callerFrame->push(0L);
	return 0L;
}

/* j_floatValue
 *
 * returns the Byte-content as a float value
 */

unsigned long JByte::j_floatValue(Frame *callerFrame) {
	unsigned long me = callerFrame->pop();
	ObjectInfo *objInf = globalObjectStack->getObjectInfo(me);
	if(objInf) {
		unsigned long byteVal = 0L;
		ObjectField *field = objInf->getField("<byteValue>");
		if(field) byteVal = field->getLong();

		float flVal = (float)((signed char)(byteVal & 0x000000FFL));
		unsigned long *flPtr = (unsigned long *)&flVal;

		callerFrame->push(flPtr[0]);
		return 0L;
	}
	else
		return newException("java/lang/NullPointerException", callerFrame);
}

/* j_hashCode
 *
 * returns the hashCode for this Byte ...
 */

unsigned long JByte::j_hashCode(Frame *callerFrame) {
	return 0L;
}

/* j_intValue
 *
 * Returns the byte-content as an integer
 */

unsigned long JByte::j_intValue(Frame *callerFrame) {
	unsigned long me = callerFrame->pop();
	ObjectInfo *objInf = globalObjectStack->getObjectInfo(me);
	if(objInf) {
		unsigned long byteVal = 0L;
		ObjectField *field = objInf->getField("<byteValue>");
		if(field) byteVal = field->getLong();
		callerFrame->push((signed long)((signed char)(byteVal & 0x000000FFL)));
		return 0L;
	}
	else
		return newException("java/lang/NullPointerException", callerFrame);
}

/* j_longValue
 *
 * Returns the byte-content as a long
 */

unsigned long JByte::j_longValue(Frame *callerFrame) {
	unsigned long me = callerFrame->pop();
	ObjectInfo *objInf = globalObjectStack->getObjectInfo(me);
	if(objInf) {
		unsigned long byteVal = 0L;
		ObjectField *field = objInf->getField("<byteValue>");
		if(field) byteVal = (signed long)((signed char)(field->getLong() & 0x000000FFL));
		if((byteVal & 0x80000000L) != 0)
			callerFrame->push(0xFFFFFFFFL);
		else
			callerFrame->push(0L);
		callerFrame->push(byteVal);
		return 0L;
	}
	else
		return newException("java/lang/NullPointerException", callerFrame);
}

/* j_parseByteL
 *
 * This static function parses a String into a
 * byte-value (not Class !!!!)
 */

unsigned long JByte::j_parseByteL(Frame *callerFrame) {
	unsigned long str = callerFrame->pop();
	ObjectInfo *objInf = globalObjectStack->getObjectInfo(str);
	if(objInf) {
		Java *strCl = objInf->getClassHandler();
		if(strCl) {
			int negative = 0;
			unsigned long byteVal = 0L;
			unsigned long strLen = 0L;

			callerFrame->push(str);
			unsigned long exc = strCl->runMethod("length()I", callerFrame);
			if(exc != 0L) return exc;

			strLen = callerFrame->pop();

			for(int i=0; i<strLen; i++) {
				callerFrame->push(str);
				callerFrame->push(i);
				exc = strCl->runMethod("charAt(I)C", callerFrame);
				if(exc != 0L) return exc;
				unsigned long currVal = callerFrame->pop();

				if((currVal == '-') && (i==0))
					negative = 1;
				else {
					if((currVal >= '0') && (currVal <= '9')) {
						byteVal *= 10L;
						byteVal += (currVal - 48);
					}
					else
						return newException("java/lang/NumberFormatException", callerFrame);
				}
			}

			if(negative) byteVal = -((signed long)byteVal);
			callerFrame->push(byteVal & 0x000000FFL);
			return 0L;
		}
		else
			return newException("java/lang/NullPointerException", callerFrame);
	}
	else
		return newException("java/lang/NullPointerException", callerFrame);
}

/* j_parseByteLI
 *
 * same as above with additional basis-parameter
 */

unsigned long JByte::j_parseByteLI(Frame *callerFrame) {
	unsigned basis = callerFrame->pop();
	unsigned str = callerFrame->pop();
	ObjectInfo *objInf = globalObjectStack->getObjectInfo(str);
	if(objInf) {
		Java *strCl = objInf->getClassHandler();
		if(strCl) {
			int negative = 0;
			unsigned long byteVal = 0L;
			unsigned long strLen = 0L;

			callerFrame->push(str);
			unsigned long exc = strCl->runMethod("length()I", callerFrame);
			if(exc != 0L) return exc;

			strLen = callerFrame->pop();

			for(int i=0; i<strLen; i++) {
				callerFrame->push(str);
				callerFrame->push(i);
				exc = strCl->runMethod("charAt(I)C", callerFrame);
				if(exc != 0L) return exc;
				unsigned long currVal = callerFrame->pop();

				if((currVal == '-') && (i==0))
					negative = 1;
				else {
					if((currVal >= '0') && (currVal <= '9')) {
						currVal -= 48;
						if(currVal >= basis) return newException("java/lang/NumberFormatException", callerFrame);
						byteVal *= basis;
						byteVal += currVal;
					}
					else if((currVal >= 'a') && (currVal <= 'z')) {
						currVal -= 87;
						if(currVal >= basis) return newException("java/lang/NumberFormatException", callerFrame);
						byteVal *= basis;
						byteVal += currVal;
					}
					else if((currVal >= 'A') && (currVal <= 'Z')) {
						currVal -= 55;
						if(currVal >= basis) return newException("java/lang/NumberFormatException", callerFrame);
						byteVal *= basis;
						byteVal += currVal;
					}
					else
						return newException("java/lang/NumberFormatException", callerFrame);
				}
			}

			if(negative) byteVal = -((signed long)byteVal);
			callerFrame->push(byteVal & 0x000000FFL);
			return 0L;
		}
		else
			return newException("java/lang/NullPointerException", callerFrame);
	}
	else
		return newException("java/lang/NullPointerException", callerFrame);
}

/* j_shortValue
 *
 * Returns the byte-content of this class as
 * as short-value
 */

unsigned long JByte::j_shortValue(Frame *callerFrame) {
	unsigned long me = callerFrame->pop();
	ObjectInfo *objInf = globalObjectStack->getObjectInfo(me);
	if(objInf) {
		unsigned long byteVal = 0L;
		ObjectField *field = objInf->getField("<byteValue>");
		if(field) byteVal = field->getLong();
		callerFrame->push((signed short)((signed char)(byteVal & 0x000000FFL)));
		return 0L;
	}
	else
		return newException("java/lang/NullPointerException", callerFrame);
}

/* j_toString
 *
 * Transforms the Byte into a String
 */

unsigned long JByte::j_toString(Frame *callerFrame) {
	unsigned long exc = j_intValue(callerFrame);
	if(exc != 0L) return exc;

	unsigned long intValue = callerFrame->pop();
	char *strHelp = new char[256];

	if(strHelp) {
		JString *strCl = (JString *)globalClassStack->getClass("java/lang/String");

		Forbid();
		sprintf(strHelp, "%i", (int)intValue);
		Permit();

		unsigned long newStr = strCl->instantiate();
		strCl->initStringFromCString(newStr, strHelp);

		delete[] strHelp;

		callerFrame->push(newStr);
		return 0L;
	}
	else
		return newException("java/lang/OutOfMemoryError", callerFrame);
}

/* j_toStringB
 *
 * This static method transforms a byte into a
 * String
 */

unsigned long JByte::j_toStringB(Frame *callerFrame) {
	unsigned long byteVal = callerFrame->pop();
	unsigned long newByte = instantiate();

	callerFrame->push(newByte);
	callerFrame->push(byteVal);
	unsigned long exc = j_initB(callerFrame);
	if(exc != 0L) return exc;

	return j_toString(callerFrame);
}

/* j_valueOfL
 *
 * This static method transforms a String into a
 * Byte Class
 */

unsigned long JByte::j_valueOfL(Frame *callerFrame) {
	unsigned long str = callerFrame->pop();
	unsigned long newByte = instantiate();

	callerFrame->push(newByte);
	callerFrame->push(str);

	return j_initL(callerFrame);
}

/* j_valueOfLI
 *
 * Same as above, but with additional Parameter
 * for basis
 */

unsigned long JByte::j_valueOfLI(Frame *callerFrame) {
	unsigned long exc = j_parseByteLI(callerFrame);
	if(exc != 0L) return exc;
	unsigned long byteValue = callerFrame->pop();

	callerFrame->push(instantiate());
	callerFrame->push(byteValue);

	return j_initB(callerFrame);
}
//>
/*
 * JJJJJ  CCCC H   H  AAA  RRRR   AAA   CCCC TTTTT EEEEE RRRR
 *     J C     H   H A   A R   R A   A C       T   E     R   R
 *     J C     HHHHH AAAAA RRRR  AAAAA C       T   EEE   RRRR
 * J   J C     H   H A   A R   R A   A C       T   E     R   R
 *  JJJ   CCCC H   H A   A R   R A   A  CCCC   T   EEEEE R   R
 */
//<
JCharacter::JCharacter() {
	JavaStream *myStream = new JavaFileStream("java/lang/Character.class");
	load(myStream);
	delete myStream;
}

JCharacter::~JCharacter() {
	// Do nothing
}

unsigned long JCharacter::instantiate() {
	unsigned long retVal = Java::instantiate();
	ObjectInfo *objInf = globalObjectStack->getObjectInfo(retVal);
	if(objInf) {
		objInf->addField("<charValue>", "C");
	}
	return retVal;
}

unsigned long JCharacter::runMethod(char *methodName, Frame *callerFrame) {
	if(!(status & JAVA_STATUS_INITIALIZED)) initialize();
#ifdef JDEBUG
	if(debug) {
		Forbid();
		printf("Running JCharacter::%s\n", methodName);
		Permit();
	}
#endif
	if(!strcmp(methodName, "<clinit>()V")) return j_clinit(callerFrame);
	if(!strcmp(methodName, "<init>(C)V")) return j_initC(callerFrame);
	if(!strcmp(methodName, "charValue()C")) return j_charValue(callerFrame);
	if(!strcmp(methodName, "compareTo(Ljava/lang/Character;)I")) return j_compareToL(callerFrame);
	if(!strcmp(methodName, "compareTo(Ljava/lang/Object;)I")) return j_compareToL2(callerFrame);
	if(!strcmp(methodName, "digit(CI)I")) return j_digitCI(callerFrame);
	if(!strcmp(methodName, "equals(Ljava/lang/Object;)Z")) return j_equalsL(callerFrame);
	if(!strcmp(methodName, "forDigit(II)C")) return j_forDigitII(callerFrame);
	if(!strcmp(methodName, "getNumericValue(C)I")) return j_getNumericValueC(callerFrame);
	if(!strcmp(methodName, "getType(C)I")) return j_getTypeC(callerFrame);
	if(!strcmp(methodName, "hashCode()I")) return j_hashCode(callerFrame);
	if(!strcmp(methodName, "isDefined(C)Z")) return j_isDefinedC(callerFrame);
	if(!strcmp(methodName, "isDigit(C)Z")) return j_isDigitC(callerFrame);
	if(!strcmp(methodName, "isIdentifierIgnorable(C)Z")) return j_isIdentifierIgnorableC(callerFrame);
	if(!strcmp(methodName, "isISOControl(C)Z")) return j_isISOControlC(callerFrame);
	if(!strcmp(methodName, "isJavaIdentifierPart(C)Z")) return j_isJavaIdentifierPartC(callerFrame);
	if(!strcmp(methodName, "isJavaIdentifierStart(C)Z")) return j_isJavaIdentifierStartC(callerFrame);
	if(!strcmp(methodName, "isJavaLetter(C)Z")) return j_isJavaLetterC(callerFrame);
	if(!strcmp(methodName, "isJavaLetterOrDigit(C)Z")) return j_isJavaLetterOrDigitC(callerFrame);
	if(!strcmp(methodName, "isLetter(C)Z")) return j_isLetterC(callerFrame);
	if(!strcmp(methodName, "isLetterOrDigit(C)Z")) return j_isLetterOrDigitC(callerFrame);
	if(!strcmp(methodName, "isLowerCase(C)Z")) return j_isLowerCaseC(callerFrame);
	if(!strcmp(methodName, "isSpace(C)Z")) return j_isSpaceC(callerFrame);
	if(!strcmp(methodName, "isSpaceChar(C)Z")) return j_isSpaceCharC(callerFrame);
	if(!strcmp(methodName, "isTitleCase(C)Z")) return j_isTitleCaseC(callerFrame);
	if(!strcmp(methodName, "isUnicodeIdentifierPart(C)Z")) return j_isUnicodeIdentifierPartC(callerFrame);
	if(!strcmp(methodName, "isUnicodeIdentifierStart(C)Z")) return j_isUnicodeIdentifierStartC(callerFrame);
	if(!strcmp(methodName, "isUpperCase(C)Z")) return j_isUpperCaseC(callerFrame);
	if(!strcmp(methodName, "isWhitespace(C)Z")) return j_isWhitespaceC(callerFrame);
	if(!strcmp(methodName, "toLowerCase(C)C")) return j_toLowerCaseC(callerFrame);
	if(!strcmp(methodName, "toString()Ljava/lang/String;")) return j_toString(callerFrame);
	if(!strcmp(methodName, "toTitleCase(C)C")) return j_toTitleCaseC(callerFrame);
	if(!strcmp(methodName, "toUpperCase(C)C")) return j_toUpperCaseC(callerFrame);
	return Java::runMethod(methodName, callerFrame);
}

/* j_clinit
 *
 * Initialize the Class
 */

unsigned long JCharacter::j_clinit(Frame *callerFrame) {
	ObjectInfo *objInf = globalObjectStack->getObjectInfo(classHashRef);
	if(objInf) {
		ObjectField *field = objInf->getField("COMBINING_SPACING_MARK");
		if(field) field->setLong(8L);
		field = objInf->getField("CONNECTOR_PUNCTUATION");
		if(field) field->setLong(23L);
		field = objInf->getField("CONTROL");
		if(field) field->setLong(15L);
		field = objInf->getField("CURRENCY_SYMBOL");
		if(field) field->setLong(26L);
		field = objInf->getField("DASH_PUNCTUATION");
		if(field) field->setLong(20L);
		field = objInf->getField("DECIMAL_DIGIT_NUMBER");
		if(field) field->setLong(9L);
		field = objInf->getField("ENCLOSING_MARK");
		if(field) field->setLong(7L);
		field = objInf->getField("END_PUNCTUATION");
		if(field) field->setLong(22L);
		field = objInf->getField("FORMAT");
		if(field) field->setLong(16L);
		field = objInf->getField("LETTER_NUMBER");
		if(field) field->setLong(10L);
		field = objInf->getField("LINE_SEPARATOR");
		if(field) field->setLong(13L);
		field = objInf->getField("LOWERCASE_LETTER");
		if(field) field->setLong(2L);
		field = objInf->getField("MATH_SYMBOL");
		if(field) field->setLong(25L);
		field = objInf->getField("MAX_RADIX");
		if(field) field->setLong(36L);
		field = objInf->getField("MAX_VALUE");
		if(field) field->setLong(65535L);
		field = objInf->getField("MIN_RADIX");
		if(field) field->setLong(2L);
		field = objInf->getField("MIN_VALUE");
		if(field) field->setLong(0L);
		field = objInf->getField("MODIFIER_LETTER");
		if(field) field->setLong(4L);
		field = objInf->getField("MODIFIER_SYMBOL");
		if(field) field->setLong(27L);
		field = objInf->getField("NON_SPACING_MARK");
		if(field) field->setLong(6L);
		field = objInf->getField("OTHER_LETTER");
		if(field) field->setLong(5L);
		field = objInf->getField("OTHER_NUMBER");
		if(field) field->setLong(11L);
		field = objInf->getField("OTHER_PUNCTUATION");
		if(field) field->setLong(24L);
		field = objInf->getField("OTHER_SYMBOL");
		if(field) field->setLong(28L);
		field = objInf->getField("PARAGRAPH_SEPARATOR");
		if(field) field->setLong(14L);
		field = objInf->getField("PRIVATE_USE");
		if(field) field->setLong(18L);
		field = objInf->getField("SPACE_SEPARATOR");
		if(field) field->setLong(12L);
		field = objInf->getField("START_PUNCTUATION");
		if(field) field->setLong(21L);
		field = objInf->getField("SURROGATE");
		if(field) field->setLong(19L);
		field = objInf->getField("TITLECASE_LETTER");
		if(field) field->setLong(3L);
		field = objInf->getField("UNASSIGNED");
		if(field) field->setLong(0L);
		field = objInf->getField("UPPERCASE_LETTER");
		if(field) field->setLong(1L);
		field = objInf->getField("TYPE");
		// COME BACK !!!! Once the Class-Class is finished
		if(field) field->setLong(0xFF000000L);
		return 0L;
	}
	else
		return newException("java/lang/ExceptionInInitializerError", callerFrame);
}

/* j_initC
 *
 * Constructor for Character Class
 */

unsigned long JCharacter::j_initC(Frame *callerFrame) {
	unsigned long charVal = callerFrame->pop();
	unsigned long me = callerFrame->pop();

	ObjectInfo *objInf = globalObjectStack->getObjectInfo(me);
	if(objInf) {
		ObjectField *field = objInf->getField("<charValue>");
		if(field) field->setLong(charVal);
		return 0L;
	}
	else
		return newException("java/lang/NullPointerException", callerFrame);
}

/* j_charValue
 *
 * returns the char-Value that the Class
 * represents
 */

unsigned long JCharacter::j_charValue(Frame *callerFrame) {
	unsigned long me = callerFrame->pop();
	ObjectInfo *objInf = globalObjectStack->getObjectInfo(me);
	if(objInf) {
		ObjectField *field = objInf->getField("<charValue>");
		if(field)
			callerFrame->push(field->getLong());
		else
			callerFrame->push(0L);
		return 0L;
	}
	else
		return newException("java/lang/NullPointerException", callerFrame);
}

/* j_compareToL
 *
 * Compares this Char to another Character
 * Object
 */

unsigned long JCharacter::j_compareToL(Frame *callerFrame) {
	unsigned long oth = callerFrame->pop();
	unsigned long me  = callerFrame->pop();

	callerFrame->push(oth);
	unsigned long exc = j_charValue(callerFrame);
	if(exc != 0L) return exc;
	oth = callerFrame->pop();

	callerFrame->push(me);
	exc = j_charValue(callerFrame);
	if(exc != 0L) return exc;
	me = callerFrame->pop();

	me -= oth;

	callerFrame->push(me);
	return 0L;
}

/* j_compareToL2
 *
 * Compares this Char to another Object
 */

unsigned long JCharacter::j_compareToL2(Frame *callerFrame) {
	unsigned long oth = callerFrame->pop();
	unsigned long me = callerFrame->pop();

	ObjectInfo *othInf = globalObjectStack->getObjectInfo(oth);

	if(othInf) {
		Java *othCl = othInf->getClassHandler();
		if(othCl) {
			if(othCl->instanceOf("java/lang/Character")) {
				callerFrame->push(me);
				callerFrame->push(oth);
				return j_compareToL(callerFrame);
			}
			else
				return newException("java/lang/ClassCastException", callerFrame);
		}
		else
			return newException("java/lang/NullPointerException", callerFrame);
	}
	else
		return newException("java/lang/NullPointerException", callerFrame);
}

/* j_digitCI
 *
 * Retuns the numeric value of the character in
 * the specified radix
 */

unsigned long JCharacter::j_digitCI(Frame *callerFrame) {
	unsigned long radix = callerFrame->pop();
	unsigned long chVal = callerFrame->pop();

	if((chVal >= '0') && (chVal <= '9'))
		chVal -= '0';
	else if((chVal >= 'A') && (chVal <= 'Z'))
		chVal -= ('A'-10);
	else if((chVal >= 'a') && (chVal <= 'z'))
		chVal -= ('a'-10);
	else {
		callerFrame->push(-1L);
		return 0;
	}

	if((radix < 2) || (radix > 36) || (chVal >= radix))
		callerFrame->push(-1L);
	else
		callerFrame->push(chVal);
	return 0L;
}

/* j_equalsL
 *
 * Returns true, if this Character Object is equal
 * to another Object
 */

unsigned long JCharacter::j_equalsL(Frame *callerFrame) {
	unsigned long exc = j_compareToL2(callerFrame);
	if(exc != 0L) return exc;

	unsigned long result = callerFrame->pop();
	if(result == 0L)
		callerFrame->push(1L);
	else
		callerFrame->push(0L);
	return 0L;
}

/* j_forDigitII
 *
 * Returns the character that is required to
 * represent a value for a given radix
 */

unsigned long JCharacter::j_forDigitII(Frame *callerFrame) {
	unsigned long radix = callerFrame->pop();
	unsigned long digit = callerFrame->pop();

	if((radix < 2) || (radix > 36) || (digit >= radix)) {
		callerFrame->push(0L);
		return 0L;
	}

	if(digit < 10)
		callerFrame->push(digit + '0');
	else
		callerFrame->push(digit + 'a' - 10);
	return 0;
}

/* j_getNumericValueC
 *
 * returns the Unicode numeric value of the
 * character as a nonnegative integer
 */

unsigned long JCharacter::j_getNumericValueC(Frame *callerFrame) {
	// Do nothing, leave value on stack !
	return 0L;
}

/* j_getTypeC
 *
 * Returns a value indicating a character category
 */


unsigned long JCharacter::j_getTypeC(Frame *callerFrame) {
	unsigned long charVal = callerFrame->pop();

	// COME BACK !!!! I have NO idea, what this should do !!!!

	callerFrame->push(0L);
	return 0L;
}

/* j_hashCode
 *
 * Returns the character-Hash-Code
 */

unsigned long JCharacter::j_hashCode(Frame *callerFrame) {
	// Do nothing, return the object ref
	return 0L;
}

/* j_isDefinedC
 *
 * Returns true, if the character is defined ...
 */

unsigned long JCharacter::j_isDefinedC(Frame *callerFrame) {
	unsigned long charVal = callerFrame->pop();

	// COME BACK !!!! Find out what to do first though !

	callerFrame->push(1L);	// Mark everything as defined
	return 0L;
}

/* j_isDigitC
 *
 * Returns true, if the character is a digit
 */

unsigned long JCharacter::j_isDigitC(Frame *callerFrame) {
	unsigned long charVal = callerFrame->pop();

	if(((charVal >= 0x0030) && (charVal <= 0x0039)) ||
	   ((charVal >= 0x0660) && (charVal <= 0x0669)) ||
	   ((charVal >= 0x06F0) && (charVal <= 0x06F9)) ||
	   ((charVal >= 0x0966) && (charVal <= 0x096F)) ||
	   ((charVal >= 0x09E6) && (charVal <= 0x09EF)) ||
	   ((charVal >= 0x0A66) && (charVal <= 0x0A6F)) ||
	   ((charVal >= 0x0AE6) && (charVal <= 0x0AEF)) ||
	   ((charVal >= 0x0B66) && (charVal <= 0x0B6F)) ||
	   ((charVal >= 0x0BE7) && (charVal <= 0x0BEF)) ||
	   ((charVal >= 0x0C66) && (charVal <= 0x0C6F)) ||
	   ((charVal >= 0x0CE6) && (charVal <= 0x0CEF)) ||
	   ((charVal >= 0x0D66) && (charVal <= 0x0D6F)) ||
	   ((charVal >= 0x0E50) && (charVal <= 0x0E59)) ||
	   ((charVal >= 0x0ED0) && (charVal <= 0x0ED9)) ||
	   ((charVal >= 0x0F20) && (charVal <= 0x0F29)) ||
	   ((charVal >= 0xFF10) && (charVal <= 0xFF19)))
		callerFrame->push(1L);
	else
		callerFrame->push(0L);
	return 0L;
}

/* j_isIdentifierIgnorableC
 *
 * Determines, if the specified character should
 * be regarded as an ignorable character in a
 * Java identifier or a Unicode identifier
 */

unsigned long JCharacter::j_isIdentifierIgnorableC(Frame *callerFrame) {
	unsigned long charVal = callerFrame->pop();

	if(((charVal >= 0x0000) && (charVal <= 0x0008)) ||
	   ((charVal >= 0x000E) && (charVal <= 0x001B)) ||
	   ((charVal >= 0x007F) && (charVal <= 0x009F)) ||
	   ((charVal >= 0x200A) && (charVal <= 0x200F)) ||
	   ((charVal >= 0x206A) && (charVal <= 0x206F)) ||
	   (charVal == 0xFEFF))
		callerFrame->push(1L);
	else
		callerFrame->push(0L);
	return 0L;
}

/* j_isISOControlC
 *
 * Determines if the specified character is an
 * ISO control character
 */

unsigned long JCharacter::j_isISOControlC(Frame *callerFrame) {
	unsigned long charVal = callerFrame->pop();

	if(((charVal >= 0x0000) && (charVal <= 0x001F)) ||
	   ((charVal >= 0x007F) && (charVal <= 0x009F)))
		callerFrame->push(1L);
	else
		callerFrame->push(0L);
	return 0L;
}

/* j_isJavaIdentifierPartC
 *
 * Determines, if the character nay be part of a
 * Java Identifier as other than first character.
 */

unsigned long JCharacter::j_isJavaIdentifierPartC(Frame *callerFrame) {
	unsigned long charVal = callerFrame->pop();

	// Letters are allowed
	callerFrame->push(charVal);
	unsigned long exc = j_isLetterC(callerFrame);
	if(exc != 0L) return exc;
	exc = callerFrame->pop();
	if(exc == 1L) {
		callerFrame->push(1L);
		return 0L;
	}

	// Digits are allowed
	callerFrame->push(charVal);
	exc = j_isDigitC(callerFrame);
	if(exc != 0L) return exc;
	exc = callerFrame->pop();
	if(exc == 1L) {
		callerFrame->push(1L);
		return 0L;
	}

	// Ignorables are allowed
	callerFrame->push(charVal);
	exc = j_isIdentifierIgnorableC(callerFrame);
	if(exc != 0L) return exc;
	exc = callerFrame->pop();
	if(exc == 1L) {
		callerFrame->push(1L);
		return 0L;
	}

	// Other allowed ones:

	if((charVal == '$') || (charVal == '_')) {
		callerFrame->push(1L);
		return 0L;
	}


	// Otherwise not allowed:
	callerFrame->push(0L);
	return 0L;
}

/* j_isJavaIdentifierStartC
 *
 * Determines, if the specified character is
 * permissible as the first character in a Java
 * identifier.
 */

unsigned long JCharacter::j_isJavaIdentifierStartC(Frame *callerFrame) {
	unsigned long charVal = callerFrame->pop();

	// Only letters are allowed

	callerFrame->push(charVal);
	unsigned long exc = j_isLetterC(callerFrame);
	if(exc != 0L) return exc;
	exc = callerFrame->pop();
	if(exc == 1L) {
		callerFrame->push(1L);
		return 0L;
	}

	// Otherwise, only currency symbols and connecting puntuation is allowed

	if((charVal == '$') || (charVal == '_')) {
		callerFrame->push(1L);
		return 0L;
	}

	// Anything else is not allowed

	callerFrame->push(0L);
	return 0L;
}

/* j_isJavaLetterC
 *
 * Same as isJavaIdentifierStart
 */

unsigned long JCharacter::j_isJavaLetterC(Frame *callerFrame) {
	return j_isJavaIdentifierStartC(callerFrame);
}

/* j_isJavaLetterOrDigitC
 *
 * Same as isJavaIdentifierPart
 */

unsigned long JCharacter::j_isJavaLetterOrDigitC(Frame *callerFrame) {
	return j_isJavaIdentifierPartC(callerFrame);
}

/* j_isLetterC
 *
 * Returns, if the specified character is a letter
 * ATTENTION, this is only implemented for the
 * first 256 characters in the charset!!
 */

unsigned long JCharacter::j_isLetterC(Frame *callerFrame) {
	unsigned long charVal = callerFrame->pop();

	if(((charVal >=    65) && (charVal <=    90)) ||
	   ((charVal >=    97) && (charVal <=   122)) ||
	    (charVal ==   170) || (charVal ==   181)  ||
	    (charVal ==   186) ||
	   ((charVal >=   192) && (charVal <=   214)) ||
	   ((charVal >=   216) && (charVal <=   246)) ||
	   ((charVal >=   248) && (charVal <=   543)))
		callerFrame->push(1L);
	else
		callerFrame->push(0L);
	return 0L;
}

/* j_isLetterOrDigitC
 *
 * Returns, if the character is a letter or a digit
 */

unsigned long JCharacter::j_isLetterOrDigitC(Frame *callerFrame) {
	unsigned long charVal = callerFrame->pop();

	callerFrame->push(charVal);
	unsigned long exc = j_isLetterC(callerFrame);
	if(exc != 0L) return exc;
	exc = callerFrame->pop();
	if(exc == 1L) {
		callerFrame->push(1L);
		return 0L;
	}

	callerFrame->push(charVal);
	return j_isDigitC(callerFrame);
}

/* j_isLowerCaseC
 *
 * Returns, if the character is in lower case.
 * ATTENTION, this is only implemented for the
 * first 256 entries in the charset!
 * because of this: COME BACK !!!!
 */

unsigned long JCharacter::j_isLowerCaseC(Frame *callerFrame) {
	unsigned long charVal = callerFrame->pop();

	if(((charVal >=  97) && (charVal <= 122)) ||
	    (charVal == 170) || (charVal == 181) ||
	    (charVal == 186) ||
	   ((charVal >= 223) && (charVal <= 246)) ||
	   ((charVal >= 248) && (charVal <= 255)))
		callerFrame->push(1L);
	else
		callerFrame->push(0L);
	return 0L;
}

/* j_isSpaceC
 *
 * Deprecated, replaced by isWhiteSpace
 */

unsigned long JCharacter::j_isSpaceC(Frame *callerFrame) {
	unsigned long charVal = callerFrame->pop();

	if((charVal == 0x0009) || (charVal == 0x000A) ||
	   (charVal == 0x000C) || (charVal == 0x000D) ||
	   (charVal == 0x0020))
		callerFrame->push(1L);
	else
		callerFrame->push(0L);
	return 0L;
}

/* j_isSpaceCharC
 *
 * Determines, if the character is a unicode
 * space-character
 */

unsigned long JCharacter::j_isSpaceCharC(Frame *callerFrame) {
	unsigned long charVal = callerFrame->pop();

	if(((charVal >= 8192) && (charVal <= 8203)) ||
	    (charVal ==   32) || (charVal ==  160) ||
	    (charVal == 5760) || (charVal == 8239) ||
	   ((charVal >= 8232) && (charVal <= 8233)) ||
	    (charVal ==12288))
		callerFrame->push(1L);
	else
		callerFrame->push(0L);
	return 0L;
}

/* j_isTitleCaseC
 *
 * Determines, if the specified character is a
 * titlecase character
 */

unsigned long JCharacter::j_isTitleCaseC(Frame *callerFrame) {
	unsigned long charVal = callerFrame->pop();

	if( (charVal ==  453) || (charVal ==  456) ||
	    (charVal ==  459) || (charVal ==  498) ||
	   ((charVal >= 8072) && (charVal <= 8079)) ||
	   ((charVal >= 8088) && (charVal <= 8095)) ||
	   ((charVal >= 8104) && (charVal <= 8111)) ||
	    (charVal == 8124) || (charVal == 8140) ||
	    (charVal == 8184))
		callerFrame->push(1L);
	else
		callerFrame->push(0L);
	return 0L;
}

/* j_isUnicodeIfentifierPartC
 *
 * Determines, if the specified char may be part
 * of a Unicode identifier as other than the
 * first character
 */

unsigned long JCharacter::j_isUnicodeIdentifierPartC(Frame *callerFrame) {
	// COME BACK !!!!
	return j_isJavaIdentifierPartC(callerFrame);
}

/* j_isUnicodeIdentifierStartC
 *
 * As above for first character
 */

unsigned long JCharacter::j_isUnicodeIdentifierStartC(Frame *callerFrame) {
	// COME BACK !!!!
	return j_isJavaIdentifierStartC(callerFrame);
}

/* j_isUpperCaseC
 *
 * Determines, if the given character is uppercase.
 * ATTENTION, this is only implemented for the
 * first 256 entries in the charset.
 * Therefore: COME BACK !!!!
 */

unsigned long JCharacter::j_isUpperCaseC(Frame *callerFrame) {
	unsigned long charVal = callerFrame->pop();

	if(((charVal >=  65) && (charVal <=  90)) ||
	   ((charVal >= 192) && (charVal <= 214)) ||
	   ((charVal >= 216) && (charVal <= 222)))
		callerFrame->push(1L);
	else
		callerFrame->push(0L);
	return 0L;
}

/* j_isWhitespaceC
 *
 * Determines, if the specified char is a
 * whitespace.
 */

unsigned long JCharacter::j_isWhitespaceC(Frame *callerFrame) {
	unsigned long charVal = callerFrame->pop();

	if(((charVal >=     9) && (charVal <=    13)) ||
	   ((charVal >=    28) && (charVal <=    32)) |
	    (charVal ==  5760) ||
	   ((charVal >=  8192) && (charVal <=  8198)) ||
	   ((charVal >=  8200) && (charVal <=  8203)) ||
	   ((charVal >=  8232) && (charVal <=  8233)) ||
	    (charVal == 12288))
		callerFrame->push(1L);
	else
		callerFrame->push(0L);
	return 0L;
}

/* j_toLowerCaseC
 *
 * Transfers a character into lowercase.
 * Attention, only implemented for the first
 * 128 entries in the charset,
 * therefore: COME BACK !!!!
 */

unsigned long JCharacter::j_toLowerCaseC(Frame *callerFrame) {
	unsigned long charVal = callerFrame->pop();

	if((charVal >= 65) && (charVal <= 90))
		callerFrame->push(charVal + 32);
	else
		callerFrame->push(charVal);

	return 0L;
}

/* j_toString
 *
 * Returns the Char-Object content as String
 */

unsigned long JCharacter::j_toString(Frame *callerFrame) {
	unsigned long me = callerFrame->pop();
	ObjectInfo *objInf = globalObjectStack->getObjectInfo(me);
	if(objInf) {
		Java *strCl = globalClassStack->getClass("java/lang/String");

		unsigned long newStr = strCl->instantiate();

		ObjectInfo *strInf = globalObjectStack->getObjectInfo(newStr);
		if(strInf) {
			unsigned long charVal = 0L;
			ObjectField *field = strInf->getField("<length>");
			if(field) field->setLong(1L);
			field = objInf->getField("<charValue>");
			if(field) charVal = field->getLong();
			unsigned short *newContent = new unsigned short[1];

			if(newContent) {
				newContent[0] = (unsigned short)(charVal & 0x0000FFFFL);
				field = strInf->getField("<content>");
				if(field) field->setGeneric((char *)newContent);

				callerFrame->push(newStr);
				return 0L;
			}
			else
				return newException("java/lang/OutOfMemoryError", callerFrame);
		}
		else
			return newException("java/lang/OutOfMemoryError", callerFrame);
	}
	else
		return newException("java/lang/NullPointerException", callerFrame);
}

/* j_toTitleCaseC
 *
 * Converts the character to titlecase
 */

unsigned long JCharacter::j_toTitleCaseC(Frame *callerFrame) {
	// COME BACK !!!!
	return 0L;
}

/* j_toUpperCaseC
 *
 * Converts a character to Uppercase.
 * ATTENTION, only the first 128 entries
 * of the charset are implemented yet.
 * Therefore: COME BACK !!!!
 */

unsigned long JCharacter::j_toUpperCaseC(Frame *callerFrame) {
	unsigned long charVal = callerFrame->pop();

	if((charVal >= 97) && (charVal <= 123))
		callerFrame->push(charVal - 32);
	else
		callerFrame->push(charVal);
	return 0L;
}
//>
/*
 * JJJJJ DDDD   OOO  U   U BBBB  L     EEEEE
 *     J D   D O   O U   U B   B L     E
 *     J D   D O   O U   U BBBB  L     EEE
 * J   J D   D O   O U   U B   B L     E
 *  JJJ  DDDD   OOO   UUU  BBBB  LLLLL EEEEE
 */
//<
JDouble::JDouble() {
	JavaStream *myStream = new JavaFileStream("java/lang/Double.class");
	load(myStream);
	delete myStream;
}

JDouble::~JDouble() {
	// Do nothing
}

unsigned long JDouble::instantiate() {
	unsigned long retVal = Java::instantiate();
	ObjectInfo *objInf = globalObjectStack->getObjectInfo(retVal);
	if(objInf) {
		objInf->addField("<doubleValue>", "D");
	}
	return retVal;
}

unsigned long JDouble::runMethod(char *methodName, Frame *callerFrame) {
	if(!(status & JAVA_STATUS_INITIALIZED)) initialize();
#ifdef JDEBUG
	if(debug) {
		Forbid();
		printf("Running JDouble::%s\n", methodName);
		Permit();
	}
#endif
	if(!strcmp(methodName, "<clinit>()V")) return j_clinit(callerFrame);
	if(!strcmp(methodName, "<init>(D)V")) return j_initD(callerFrame);
	if(!strcmp(methodName, "<init>(Ljava/lang/String;)V")) return j_initL(callerFrame);
	if(!strcmp(methodName, "byteValue()B")) return j_byteValue(callerFrame);
	if(!strcmp(methodName, "compareTo(Ljava/lang/Double;)I")) return j_compareToL(callerFrame);
	if(!strcmp(methodName, "compareTo(Ljava/lang/Object;)I")) return j_compareToL2(callerFrame);
	if(!strcmp(methodName, "doubleToLongBits(D)J")) return j_doubleToLongBitsD(callerFrame);
	if(!strcmp(methodName, "doubleToRawLongBits(D)J")) return j_doubleToRawLongBitsD(callerFrame);
	if(!strcmp(methodName, "doubleValue()D")) return j_doubleValue(callerFrame);
	if(!strcmp(methodName, "equals(Ljava/lang/Object;)Z")) return j_equalsL(callerFrame);
	if(!strcmp(methodName, "floatValue()F")) return j_floatValue(callerFrame);
	if(!strcmp(methodName, "hashCode()I")) return j_hashCode(callerFrame);
	if(!strcmp(methodName, "intValue()I")) return j_intValue(callerFrame);
	if(!strcmp(methodName, "isInfinite()Z")) return j_isInfinite(callerFrame);
	if(!strcmp(methodName, "isInfinite(D)Z")) return j_isInfiniteD(callerFrame);
	if(!strcmp(methodName, "isNaN()Z")) return j_isNaN(callerFrame);
	if(!strcmp(methodName, "isNaN(D)Z")) return j_isNaND(callerFrame);
	if(!strcmp(methodName, "longBitsToDouble(J)D")) return j_longBitsToDoubleJ(callerFrame);
	if(!strcmp(methodName, "longValue()J")) return j_longValue(callerFrame);
	if(!strcmp(methodName, "parseDouble(Ljava/lang/String;)D")) return j_parseDoubleL(callerFrame);
	if(!strcmp(methodName, "shortValue()S")) return j_shortValue(callerFrame);
	if(!strcmp(methodName, "toString()Ljava/lang/String;")) return j_toString(callerFrame);
	if(!strcmp(methodName, "toString(D)Ljava/lang/String;")) return j_toString(callerFrame);
	if(!strcmp(methodName, "valueOf(Ljava/lang/String;)Ljava/lang/Double;")) return j_valueOfL(callerFrame);
	return Java::runMethod(methodName, callerFrame);
}

/* j_clinit
 *
 * Initializes the class
 */

unsigned long JDouble::j_clinit(Frame *callerFrame) {
	ObjectInfo *objInf = globalObjectStack->getObjectInfo(classHashRef);
	if(objInf) {
		double dbVal = 0.0;
		unsigned long *dbPtr = (unsigned long *)&dbVal;
		ObjectField *field = objInf->getField("MAX_VALUE");
		if(field) field->setQWord(0x7FEFFFFFL, 0xFFFFFFFFL);
		field = objInf->getField("MIN_VALUE");
		if(field) field->setQWord(0L, 1L);
		field = objInf->getField("NaN");
		if(field) field->setQWord(0x7FF80000L, 0L);
		field = objInf->getField("NEGATIVE_INFINITY");
		if(field) field->setQWord(0xFFF00000L, 0L);
		field = objInf->getField("POSITIVE_INFINITY");
		if(field) field->setQWord(0x7FF00000L, 0L);
		field = objInf->getField("TYPE");
		// COME BACK !!!!
		if(field) field->setLong(0xFF000000L);
		return 0L;
	}
	else
		return newException("java/lang/ExceptionInInitializerError", callerFrame);
}

/* j_initD
 *
 * Construct the object with double-initializer
 */

unsigned long JDouble::j_initD(Frame *callerFrame) {
	unsigned long dbLo = callerFrame->pop();
	unsigned long dbHi = callerFrame->pop();
	unsigned long me   = callerFrame->pop();
	ObjectInfo *objInf = globalObjectStack->getObjectInfo(me);
	if(objInf) {
		ObjectField *field = objInf->getField("<doubleValue>");
		if(field) field->setQWord(dbHi, dbLo);
		return 0L;
	}
	else
		return newException("java/lang/NullPointerException", callerFrame);
}

/* j_initL
 *
 * Constructs the object with String-initializer
 */

unsigned long JDouble::j_initL(Frame *callerFrame) {
	unsigned long str = callerFrame->pop();
	unsigned long me = callerFrame->pop();
	callerFrame->push(str);
	unsigned long exc = j_parseDoubleL(callerFrame);
	if(exc != 0L) return exc;

	exc = callerFrame->pop();
	unsigned long hi = callerFrame->pop();
	callerFrame->push(me);
	callerFrame->push(hi);
	callerFrame->push(exc);
	return j_initD(callerFrame);
}

/* j_byteValue
 *
 * returns the double-content transferred into
 * a byte
 */

unsigned long JDouble::j_byteValue(Frame *callerFrame) {
	unsigned long me = callerFrame->pop();
	ObjectInfo *objInf = globalObjectStack->getObjectInfo(me);
	if(objInf) {
		double *dbPtr = NULL;
		ObjectField *field = objInf->getField("<doubleValue>");
		if(field) dbPtr = (double *)field->getQWord();
		if(dbPtr) {
			signed char byteVal = (signed char)*dbPtr;
			callerFrame->push(((unsigned char)byteVal));
			return 0L;
		}
		else
			return newException("java/lang/NullPointerException", callerFrame);
	}
	else
		return newException("java/lang/NullPointerException", callerFrame);
}

/* j_compareToL
 *
 * Compares this Double Object to another Double
 * Object.
 */

unsigned long JDouble::j_compareToL(Frame *callerFrame) {
	unsigned long oth = callerFrame->pop();
	unsigned long me  = callerFrame->pop();

	ObjectInfo *othInf = globalObjectStack->getObjectInfo(oth);
	ObjectInfo *objInf = globalObjectStack->getObjectInfo(me);

	if(othInf && objInf) {
		double *dbVal1 = NULL;
		double *dbVal2 = NULL;

		ObjectField *field = objInf->getField("<doubleValue>");
		if(field) dbVal1 = (double *)field->getQWord();
		field = othInf->getField("<doubleValue>");
		if(field) dbVal2 = (double *)field->getQWord();

		if(dbVal1 && dbVal2) {
			if(*dbVal1 > *dbVal2)
				callerFrame->push(1L);
			else if(*dbVal1 < *dbVal2)
				callerFrame->push(-1L);
			else
				callerFrame->push(0L);
			return 0L;
		}
		else
			return newException("java/lang/NullPointerException", callerFrame);
	}
	else
		return newException("java/lang/NullPointerException", callerFrame);
}

/* j_compareToL2
 *
 * Compare this Double Object to another
 * Object
 */

unsigned long JDouble::j_compareToL2(Frame *callerFrame) {
	unsigned long oth = callerFrame->pop();
	unsigned long me = callerFrame->pop();

	ObjectInfo *othInf = globalObjectStack->getObjectInfo(oth);

	if(othInf) {
		Java *othCl = othInf->getClassHandler();
		if(othCl) {
			if(othCl->instanceOf("java/lang/Double")) {
				callerFrame->push(me);
				callerFrame->push(oth);
				return j_compareToL(callerFrame);
			}
			else
				return newException("java/lang/ClassCastException", callerFrame);
		}
		else
			return newException("java/lang/NullPointerException", callerFrame);
	}
	else
		return newException("java/lang/NullPointerException", callerFrame);
}

/* j_doubleToLongBitsD
 *
 * Converts a double-value into a long value
 * (bitwise)
 */

unsigned long JDouble::j_doubleToLongBitsD(Frame *callerFrame) {
	// This is all we need to do :-)
	return 0L;
}

/* j_doubleToRawLongBitsD
 *
 * same as above. I didn't find ANY difference
 * in the docs...
 */

unsigned long JDouble::j_doubleToRawLongBitsD(Frame *callerFrame) {
	// This is all we need to do :-)
	return 0L;
}

/* j_doubleValue
 *
 * Return the contained double-value
 */

unsigned long JDouble::j_doubleValue(Frame *callerFrame) {
	unsigned long me = callerFrame->pop();
	ObjectInfo *objInf = globalObjectStack->getObjectInfo(me);
	if(objInf) {
		unsigned long *dbPtr = NULL;
		ObjectField *field = objInf->getField("<doubleValue>");
		if(field) dbPtr = (unsigned long *)field->getQWord();
		if(dbPtr) {
			callerFrame->push(dbPtr[0]);
			callerFrame->push(dbPtr[1]);
			return 0L;
		}
		else
			return newException("java/lang/NullPointerException", callerFrame);
	}
	else
		return newException("java/lang/NullPointerException", callerFrame);
}

/* j_equalsL
 *
 * Checks, if this Object equals another one.
 */

unsigned long JDouble::j_equalsL(Frame *callerFrame) {
	unsigned long exc = j_compareToL2(callerFrame);
	if(exc != 0L) return exc;

	exc = callerFrame->pop();
	if(exc == 0L)
		callerFrame->push(1L);
	else
		callerFrame->push(0L);

	return 0L;
}

/* j_floatValue
 *
 * Returns the contained double-value transposed
 * as a float.
 */

unsigned long JDouble::j_floatValue(Frame *callerFrame) {
	unsigned long me = callerFrame->pop();
	ObjectInfo *objInf = globalObjectStack->getObjectInfo(me);
	if(objInf) {
		double *dbPtr = NULL;
		ObjectField *field = objInf->getField("<doubleValue>");
		if(field) dbPtr = (double *)field->getQWord();
		if(dbPtr) {
			float floatVal = (float)*dbPtr;
			unsigned long *flPtr = (unsigned long *)&floatVal;
			callerFrame->push(*flPtr);
			return 0L;
		}
		else
			return newException("java/lang/NullPointerException", callerFrame);
	}
	else
		return newException("java/lang/NullPointerException", callerFrame);
}

/* j_hashCode
 *
 * returns the hashCode
 */

unsigned long JDouble::j_hashCode(Frame *callerFrame) {
	// COME BACK !!!!
	// the real formula is (int)(v hoch (v>>>32))
	// where v = doubleToLongBits :-)
	return 0L;
}

/* j_intValue
 *
 * Returns the contained double transposed into
 * an integer.
 */

unsigned long JDouble::j_intValue(Frame *callerFrame) {
	unsigned long me = callerFrame->pop();
	ObjectInfo *objInf = globalObjectStack->getObjectInfo(me);
	if(objInf) {
		double *dbPtr = NULL;
		ObjectField *field = objInf->getField("<doubleValue>");
		if(field) dbPtr = (double *)field->getQWord();
		if(dbPtr) {
			signed long intVal = (signed long)*dbPtr;
			callerFrame->push(intVal);
			return 0L;
		}
		else
			return newException("java/lang/NullPointerException", callerFrame);
	}
	else
		return newException("java/lang/NullPointerException", callerFrame);
}

/* j_isInfinite
 *
 * Determines, if this object's is infinitive
 */

unsigned long JDouble::j_isInfinite(Frame *callerFrame) {
	unsigned long me = callerFrame->pop();
	ObjectInfo *objInf = globalObjectStack->getObjectInfo(me);
	if(objInf) {
		unsigned long *dbPtr = NULL;
		ObjectField *field = objInf->getField("<doubleValue>");
		if(field) dbPtr = (unsigned long *)field->getQWord();
		if(dbPtr) {
			if(((dbPtr[0] == 0x7FF00000L) && (dbPtr[1] == 0L)) ||
			   ((dbPtr[0] == 0xFFF00000L) && (dbPtr[1] == 0L)))
				callerFrame->push(1L);
			else
				callerFrame->push(0L);
			return 0L;
		}
		else
			return newException("java/lang/NullPointerException", callerFrame);
	}
	else
		return newException("java/lang/NullPointerException", callerFrame);
}

/* j_isInfiniteD
 *
 * Determines, it the parameter double is
 * infinite.
 */

unsigned long JDouble::j_isInfiniteD(Frame *callerFrame) {
	unsigned long dbLo = callerFrame->pop();
	unsigned long dbHi = callerFrame->pop();

	if(((dbHi == 0x7FF00000L) && (dbLo == 0L)) ||
	   ((dbHi == 0xFFF00000L) && (dbLo == 0L)))
		callerFrame->push(1L);
	else
		callerFrame->push(0L);
	return 0L;
}

/* j_isNaN
 *
 * Determines if this Object's double is a NaN
 */

unsigned long JDouble::j_isNaN(Frame *callerFrame) {
	unsigned long me = callerFrame->pop();
	ObjectInfo *objInf = globalObjectStack->getObjectInfo(me);
	if(objInf) {
		unsigned long *dbPtr = NULL;
		ObjectField *field = objInf->getField("<doubleValue>");
		if(field) dbPtr = (unsigned long *)field->getQWord();
		if(dbPtr) {
			if((dbPtr[0] == 0x7FF80000L) && (dbPtr[1] == 0L))
				callerFrame->push(1L);
			else
				callerFrame->push(0L);
			return 0L;
		}
		else
			return newException("java/lang/NullPointerException", callerFrame);
	}
	else
		return newException("java/lang/NullPointerException", callerFrame);
}

/* j_isNaND
 *
 * Determines, if the parameter-double is a NaN
 */

unsigned long JDouble::j_isNaND(Frame *callerFrame) {
	unsigned long dbLo = callerFrame->pop();
	unsigned long dbHi = callerFrame->pop();

	if((dbHi == 0x7FF80000L) && (dbLo == 0L))
		callerFrame->push(1L);
	else
		callerFrame->push(0L);
	return 0L;
}

/* j_longBitsToDoubleJ
 *
 * Transforms the long bitwise to a double
 */

unsigned long JDouble::j_longBitsToDoubleJ(Frame *callerFrame) {
	// Don't need to do anything  :-)
	return 0L;
}

/* j_longValue
 *
 * Returns the contents of this double trans-
 * posed to a long.
 */

unsigned long JDouble::j_longValue(Frame *callerFrame) {
	unsigned long me = callerFrame->pop();
	ObjectInfo *objInf = globalObjectStack->getObjectInfo(me);
	if(objInf) {
		double *dbPtr = NULL;
		ObjectField *field = objInf->getField("<doubleValue>");
		if(field) dbPtr = (double *)field->getQWord();
		if(dbPtr) {
			unsigned long dbHi = 0L;
			unsigned long dbLo = 0L;

			double helper = *dbPtr;
			int negative = 0;
			if(helper < 0.0) {
				helper = -helper;
				negative = 1;
			}

			helper /= 65536.0;
			helper /= 65536.0;

			dbHi = (unsigned long)helper;

			helper = dbHi;
			helper *= 65536.0;
			helper *= 65536.0;

			helper = *dbPtr - helper;

			dbLo = (unsigned long)helper;

			if(negative) {
				dbHi ^= 0xFFFFFFFFL;
				dbLo ^= 0xFFFFFFFFL;

				dbLo++;
				if(dbLo == 0L) dbHi++;
			}

			callerFrame->push(dbHi);
			callerFrame->push(dbLo);

			return 0L;
		}
		else
			return newException("java/lang/NullPointerException", callerFrame);
	}
	else
		return newException("java/lang/NullPointerException", callerFrame);
}

/* j_parseDoubleL
 *
 * transforms a String into a double value
 */

unsigned long JDouble::j_parseDoubleL(Frame *callerFrame) {
	unsigned long str = callerFrame->pop();
	ObjectInfo *objInf = globalObjectStack->getObjectInfo(str);
	if(objInf) {
		Java *strCl = objInf->getClassHandler();
		if(strCl) {
			int negative = 0;
			int dot = 0;
			double dbVal = 0.0;
			double dotVal = 1.0;
			unsigned long strLen = 0L;

			callerFrame->push(str);
			unsigned long exc = strCl->runMethod("length()I", callerFrame);
			if(exc != 0L) return exc;

			strLen = callerFrame->pop();

			for(int i=0; i<strLen; i++) {
				callerFrame->push(str);
				callerFrame->push(i);
				exc = strCl->runMethod("charAt(I)C", callerFrame);
				if(exc != 0L) return exc;
				unsigned long currVal = callerFrame->pop();

				if((currVal == '-') && (i==0))
					negative = 1;
				else if(currVal == '.') {
					if(dot) return newException("java/lang/NumberFormatException", callerFrame);
					dot = 1;
				}
				else {
					if((currVal >= '0') && (currVal <= '9')) {
						if(dot) dotVal *= 10.0;
						dbVal *= 10.0;
						dbVal += (currVal - 48);
					}
					else
						return newException("java/lang/NumberFormatException", callerFrame);
				}
			}

			if(negative) dbVal = -dbVal;
			if(dot) dbVal /= dotVal;

			unsigned long *dbPtr = (unsigned long *)&dbVal;

			callerFrame->push(dbPtr[0]);
			callerFrame->push(dbPtr[1]);
			return 0L;
		}
		else
			return newException("java/lang/NullPointerException", callerFrame);
	}
	else
		return newException("java/lang/NullPointerException", callerFrame);
}

/* j_shortValue
 *
 * returns the data transformed to a short
 */

unsigned long JDouble::j_shortValue(Frame *callerFrame) {
	unsigned long me = callerFrame->pop();
	ObjectInfo *objInf = globalObjectStack->getObjectInfo(me);
	if(objInf) {
		double *dbPtr = NULL;
		ObjectField *field = objInf->getField("<doubleValue>");
		if(field) dbPtr = (double *)field->getQWord();
		if(dbPtr) {
			signed short intVal = (signed short)*dbPtr;
			callerFrame->push(((unsigned short)intVal));
			return 0L;
		}
		else
			return newException("java/lang/NullPointerException", callerFrame);
	}
	else
		return newException("java/lang/NullPointerException", callerFrame);
}

/* j_toString
 *
 * Transforms the contained double into a String
 */

unsigned long JDouble::j_toString(Frame *callerFrame) {
	unsigned long me = callerFrame->pop();
	ObjectInfo *objInf = globalObjectStack->getObjectInfo(me);
	if(objInf) {
		double *dbPtr = NULL;
		ObjectField *field = objInf->getField("<doubleValue>");
		if(field) dbPtr = (double *)field->getQWord();
		if(dbPtr) {
			JString *strCl = (JString *)globalClassStack->getClass("java/lang/String");
			unsigned long newStr = strCl->instantiate();
			unsigned char *helper = new unsigned char[256];
			if(helper) {
				Forbid();
				sprintf((char *)helper, "%f", (float)*dbPtr);
				Permit();
				strCl->initStringFromCString(newStr, (char *)helper);
				delete[] helper;
				callerFrame->push(newStr);
				return 0L;
			}
			else
				return newException("java/lang/OutOfMemoryError", callerFrame);
		}
		else
			return newException("java/lang/NullPointerException", callerFrame);
	}
	else
		return newException("java/lang/NullPointerException", callerFrame);
}

/* j_toStringD
 *
 * Transforms the parameter-double to a String
 */

unsigned long JDouble::j_toStringD(Frame *callerFrame) {
	double dbVal = 0.0;
	unsigned long *dbPtr = (unsigned long *)&dbVal;

	dbPtr[1] = callerFrame->pop();
	dbPtr[0] = callerFrame->pop();

	JString *strCl = (JString *)globalClassStack->getClass("java/lang/String");
	unsigned long newStr = strCl->instantiate();
	unsigned char *helper = new unsigned char[256];
	if(helper) {
		Forbid();
		sprintf((char *)helper, "%f", (float)dbVal);
		Permit();
		strCl->initStringFromCString(newStr, (char *)helper);
		delete[] helper;
		callerFrame->push(newStr);
		return 0L;
	}
	else
		return newException("java/lang/OutOfMemoryError", callerFrame);
}

/* j_valueOfL
 *
 * Constructs a new Double-Object taking the
 * String-Parameter as initializer
 */

unsigned long JDouble::j_valueOfL(Frame *callerFrame) {
	unsigned long str = callerFrame->pop();
	unsigned long retVal = instantiate();

	callerFrame->push(retVal);
	callerFrame->push(str);
	unsigned long exc = j_initL(callerFrame);
	if(exc != 0L) return exc;

	callerFrame->push(retVal);
	return 0L;
}
//>
/*
 * JJJJJ FFFFF L      OOO   AAA  TTTTT
 *     J F     L     O   O A   A   T
 *     J FFF   L     O   O AAAAA   T
 * J   J F     L     O   O A   A   T
 *  JJJ  F     LLLLL  OOO  A   A   T
 */
//<
JFloat::JFloat() {
	JavaStream *myStream = new JavaFileStream("java/lang/Float.class");
	load(myStream);
	delete myStream;
}

JFloat::~JFloat() {
	// Do nothing
}

unsigned long JFloat::instantiate() {
	unsigned long retVal = Java::instantiate();
	ObjectInfo *objInf = globalObjectStack->getObjectInfo(retVal);
	if(objInf) {
		objInf->addField("<floatValue>", "F");
	}
	return retVal;
}

unsigned long JFloat::runMethod(char *methodName, Frame *callerFrame) {
	if(!(status & JAVA_STATUS_INITIALIZED)) initialize();
#ifdef JDEBUG
	if(debug) {
		Forbid();
		printf("Running JFloat::%s\n", methodName);
		Permit();
	}
#endif
	if(!strcmp(methodName, "<clinit>()V")) return j_clinit(callerFrame);
	if(!strcmp(methodName, "<init>(D)V")) return j_initD(callerFrame);
	if(!strcmp(methodName, "<init>(F)V")) return j_initF(callerFrame);
	if(!strcmp(methodName, "<init>(Ljava/lang/String;)V")) return j_initL(callerFrame);
	if(!strcmp(methodName, "byteValue()B")) return j_byteValue(callerFrame);
	if(!strcmp(methodName, "compareTo(Ljava/lang/Float;)I")) return j_compareToL(callerFrame);
	if(!strcmp(methodName, "compareTo(Ljava/lang/Object;)I")) return j_compareToL2(callerFrame);
	if(!strcmp(methodName, "doubleValue()D")) return j_doubleValue(callerFrame);
	if(!strcmp(methodName, "equals(Ljava/lang/Object;)Z")) return j_equalsL(callerFrame);
	if(!strcmp(methodName, "floatToIntBits(F)I")) return j_floatToIntBitsF(callerFrame);
	if(!strcmp(methodName, "floatToRawIntBits(F)I")) return j_floatToRawIntBitsF(callerFrame);
	if(!strcmp(methodName, "floatValue()F")) return j_floatValue(callerFrame);
	if(!strcmp(methodName, "hashCode()I")) return j_hashCode(callerFrame);
	if(!strcmp(methodName, "intBitsToFloat(I)F")) return j_intBitsToFloatI(callerFrame);
	if(!strcmp(methodName, "intValue()I")) return j_intValue(callerFrame);
	if(!strcmp(methodName, "isInfinite()Z")) return j_isInfinite(callerFrame);
	if(!strcmp(methodName, "isInfinite(F)Z")) return j_isInfiniteF(callerFrame);
	if(!strcmp(methodName, "isNaN()Z")) return j_isNaN(callerFrame);
	if(!strcmp(methodName, "isNaN(F)Z")) return j_isNaNF(callerFrame);
	if(!strcmp(methodName, "longValue()J")) return j_longValue(callerFrame);
	if(!strcmp(methodName, "parseFloat(Ljava/lang/String;)F")) return j_parseFloatL(callerFrame);
	if(!strcmp(methodName, "shortValue()S")) return j_shortValue(callerFrame);
	if(!strcmp(methodName, "toString()Ljava/lang/String;")) return j_toString(callerFrame);
	if(!strcmp(methodName, "toString(F)Ljava/lang/String;")) return j_toString(callerFrame);
	if(!strcmp(methodName, "valueOf(Ljava/lang/String;)Ljava/lang/Float;")) return j_valueOfL(callerFrame);
	return Java::runMethod(methodName, callerFrame);
}

/* j_clinit
 *
 * Initializes the class
 */

unsigned long JFloat::j_clinit(Frame *callerFrame) {
	ObjectInfo *objInf = globalObjectStack->getObjectInfo(classHashRef);
	if(objInf) {
		ObjectField *field = objInf->getField("MAX_VALUE");
		if(field) field->setLong(0x7F7FFFFFL);
		field = objInf->getField("MIN_VALUE");
		if(field) field->setLong(1L);
		field = objInf->getField("NaN");
		if(field) field->setLong(0x7FC00000L);
		field = objInf->getField("NEGATIVE_INFINITY");
		if(field) field->setLong(0xFF800000L);
		field = objInf->getField("POSITIVE_INFINITY");
		if(field) field->setLong(0x7F800000L);
		field = objInf->getField("TYPE");
		// COME BACK !!!!
		if(field) field->setLong(0xFF000000L);
		return 0L;
	}
	else
		return newException("java/lang/ExceptionInInitializerError", callerFrame);
}

/* j_initD
 *
 * Construct the object with double-initializer
 */

unsigned long JFloat::j_initD(Frame *callerFrame) {
	double dbVal = 0.0;
	unsigned long *dbPtr = (unsigned long *)&dbVal;
	float flVal = 0.0;
	unsigned long *flPtr = (unsigned long *)&flVal;

	dbPtr[1] = callerFrame->pop();
	dbPtr[0] = callerFrame->pop();
	flVal = dbVal;

	unsigned long me   = callerFrame->pop();
	ObjectInfo *objInf = globalObjectStack->getObjectInfo(me);
	if(objInf) {
		ObjectField *field = objInf->getField("<floatValue>");
		if(field) field->setLong(*flPtr);
		return 0L;
	}
	else
		return newException("java/lang/NullPointerException", callerFrame);
}

/* j_initF
 *
 * Constructs the object with Float-Initializer
 */

unsigned long JFloat::j_initF(Frame *callerFrame) {
	unsigned long flVal = callerFrame->pop();
	unsigned long me   = callerFrame->pop();
	ObjectInfo *objInf = globalObjectStack->getObjectInfo(me);
	if(objInf) {
		ObjectField *field = objInf->getField("<floatValue>");
		if(field) field->setLong(flVal);
		return 0L;
	}
	else
		return newException("java/lang/NullPointerException", callerFrame);
}


/* j_initL
 *
 * Constructs the object with String-initializer
 */

unsigned long JFloat::j_initL(Frame *callerFrame) {
	unsigned long str = callerFrame->pop();
	unsigned long me = callerFrame->pop();
	callerFrame->push(str);
	unsigned long exc = j_parseFloatL(callerFrame);
	if(exc != 0L) return exc;

	exc = callerFrame->pop();
	callerFrame->push(me);
	callerFrame->push(exc);
	return j_initF(callerFrame);
}

/* j_byteValue
 *
 * returns the float-content transferred into
 * a byte
 */

unsigned long JFloat::j_byteValue(Frame *callerFrame) {
	unsigned long me = callerFrame->pop();
	ObjectInfo *objInf = globalObjectStack->getObjectInfo(me);
	if(objInf) {
		float flVal = 0.0;
		unsigned long *flPtr = (unsigned long *)&flVal;
		ObjectField *field = objInf->getField("<floatValue>");
		if(field) *flPtr = field->getLong();

		signed char byteVal = (signed char)flVal;
		callerFrame->push(((unsigned char)byteVal));
		return 0L;
	}
	else
		return newException("java/lang/NullPointerException", callerFrame);
}

/* j_compareToL
 *
 * Compares this Float Object to another Float
 * Object.
 */

unsigned long JFloat::j_compareToL(Frame *callerFrame) {
	unsigned long oth = callerFrame->pop();
	unsigned long me  = callerFrame->pop();

	ObjectInfo *othInf = globalObjectStack->getObjectInfo(oth);
	ObjectInfo *objInf = globalObjectStack->getObjectInfo(me);

	if(othInf && objInf) {
		float flVal1 = 0.0;
		float flVal2 = 0.0;
		unsigned long *flPtr1 = (unsigned long *)&flVal1;
		unsigned long *flPtr2 = (unsigned long *)&flVal2;

		ObjectField *field = objInf->getField("<floatValue>");
		if(field) *flPtr1 = field->getLong();
		field = othInf->getField("<floatValue>");
		if(field) *flPtr2 = field->getLong();

		if(flVal1 > flVal2)
			callerFrame->push(1L);
		else if(flVal1 < flVal2)
			callerFrame->push(-1L);
		else
			callerFrame->push(0L);
		return 0L;
	}
	else
		return newException("java/lang/NullPointerException", callerFrame);
}

/* j_compareToL2
 *
 * Compare this Float Object to another
 * Object
 */

unsigned long JFloat::j_compareToL2(Frame *callerFrame) {
	unsigned long oth = callerFrame->pop();
	unsigned long me = callerFrame->pop();

	ObjectInfo *othInf = globalObjectStack->getObjectInfo(oth);

	if(othInf) {
		Java *othCl = othInf->getClassHandler();
		if(othCl) {
			if(othCl->instanceOf("java/lang/Float")) {
				callerFrame->push(me);
				callerFrame->push(oth);
				return j_compareToL(callerFrame);
			}
			else
				return newException("java/lang/ClassCastException", callerFrame);
		}
		else
			return newException("java/lang/NullPointerException", callerFrame);
	}
	else
		return newException("java/lang/NullPointerException", callerFrame);
}

/* j_doubleValue
 *
 * Return the contained float-value transferred
 * into a double
 */

unsigned long JFloat::j_doubleValue(Frame *callerFrame) {
	unsigned long me = callerFrame->pop();
	ObjectInfo *objInf = globalObjectStack->getObjectInfo(me);
	if(objInf) {
		double dbVal = 0.0;
		float flVal = 0.0;
		unsigned long *dbPtr = (unsigned long *)&dbVal;
		unsigned long *flPtr = (unsigned long *)&flVal;
		ObjectField *field = objInf->getField("<floatValue>");
		if(field) *flPtr = field->getLong();
		dbVal = flVal;
		callerFrame->push(dbPtr[0]);
		callerFrame->push(dbPtr[1]);
		return 0L;
	}
	else
		return newException("java/lang/NullPointerException", callerFrame);
}

/* j_equalsL
 *
 * Checks, if this Object equals another one.
 */

unsigned long JFloat::j_equalsL(Frame *callerFrame) {
	unsigned long exc = j_compareToL2(callerFrame);
	if(exc != 0L) return exc;

	exc = callerFrame->pop();
	if(exc == 0L)
		callerFrame->push(1L);
	else
		callerFrame->push(0L);

	return 0L;
}

/* j_floatToIntBitsF
 *
 * Converts a float-value into an int value
 * (bitwise)
 */

unsigned long JFloat::j_floatToIntBitsF(Frame *callerFrame) {
	// This is all we need to do :-)
	return 0L;
}

/* j_floatToRawIntBitsF
 *
 * same as above. I didn't find ANY difference
 * in the docs...
 */

unsigned long JFloat::j_floatToRawIntBitsF(Frame *callerFrame) {
	// This is all we need to do :-)
	return 0L;
}

/* j_floatValue
 *
 * Returns the contained float-value
 */

unsigned long JFloat::j_floatValue(Frame *callerFrame) {
	unsigned long me = callerFrame->pop();
	ObjectInfo *objInf = globalObjectStack->getObjectInfo(me);
	if(objInf) {
		unsigned long flPtr = 0L;
		ObjectField *field = objInf->getField("<floatValue>");
		if(field) flPtr = field->getLong();
		callerFrame->push(flPtr);
		return 0L;
	}
	else
		return newException("java/lang/NullPointerException", callerFrame);
}

/* j_hashCode
 *
 * returns the hashCode
 */

unsigned long JFloat::j_hashCode(Frame *callerFrame) {
	return j_floatValue(callerFrame);
}

/* j_intBitsToFloatI
 *
 * Transforms the int bitwise to a float
 */

unsigned long JFloat::j_intBitsToFloatI(Frame *callerFrame) {
	// Don't need to do anything  :-)
	return 0L;
}

/* j_intValue
 *
 * Returns the contained double transposed into
 * an integer.
 */

unsigned long JFloat::j_intValue(Frame *callerFrame) {
	unsigned long me = callerFrame->pop();
	ObjectInfo *objInf = globalObjectStack->getObjectInfo(me);
	if(objInf) {
		float flVal = 0.0;
		unsigned long *flPtr = (unsigned long *)&flVal;
		ObjectField *field = objInf->getField("<floatValue>");
		if(field) *flPtr = field->getLong();
		signed long intVal = (signed long)flVal;
		callerFrame->push(intVal);
		return 0L;
	}
	else
		return newException("java/lang/NullPointerException", callerFrame);
}

/* j_isInfinite
 *
 * Determines, if this object's is infinitive
 */

unsigned long JFloat::j_isInfinite(Frame *callerFrame) {
	unsigned long me = callerFrame->pop();
	ObjectInfo *objInf = globalObjectStack->getObjectInfo(me);
	if(objInf) {
		unsigned long flVal = 0L;
		ObjectField *field = objInf->getField("<floatValue>");
		if(field) flVal = field->getLong();
		if((flVal == 0x7F800000L) || (flVal == 0xFF800000L))
			callerFrame->push(1L);
		else
			callerFrame->push(0L);
		return 0L;
	}
	else
		return newException("java/lang/NullPointerException", callerFrame);
}

/* j_isInfiniteF
 *
 * Determines, it the parameter float is
 * infinite.
 */

unsigned long JFloat::j_isInfiniteF(Frame *callerFrame) {
	unsigned long flVal = callerFrame->pop();

	if((flVal == 0x7F800000L) || (flVal == 0xFF800000L))
		callerFrame->push(1L);
	else
		callerFrame->push(0L);
	return 0L;
}

/* j_isNaN
 *
 * Determines if this Object's float is a NaN
 */

unsigned long JFloat::j_isNaN(Frame *callerFrame) {
	unsigned long me = callerFrame->pop();
	ObjectInfo *objInf = globalObjectStack->getObjectInfo(me);
	if(objInf) {
		unsigned long flVal = 0L;
		ObjectField *field = objInf->getField("<floatValue>");
		if(field) flVal = field->getLong();
		if(flVal == 0x7FC00000L)
			callerFrame->push(1L);
		else
			callerFrame->push(0L);
		return 0L;
	}
	else
		return newException("java/lang/NullPointerException", callerFrame);
}

/* j_isNaNF
 *
 * Determines, if the parameter-float is a NaN
 */

unsigned long JFloat::j_isNaNF(Frame *callerFrame) {
	unsigned long flVal = callerFrame->pop();

	if(flVal == 0x7FC00000L)
		callerFrame->push(1L);
	else
		callerFrame->push(0L);
	return 0L;
}

/* j_longValue
 *
 * Returns the contents of this float trans-
 * posed to a long.
 */

unsigned long JFloat::j_longValue(Frame *callerFrame) {
	unsigned long me = callerFrame->pop();
	ObjectInfo *objInf = globalObjectStack->getObjectInfo(me);
	if(objInf) {
		float flVal = 0.0;
		unsigned long *flPtr = (unsigned long *)&flVal;
		ObjectField *field = objInf->getField("<floatValue>");
		if(field) *flPtr = field->getLong();

		unsigned long dbHi = 0L;
		unsigned long dbLo = 0L;

		float helper = flVal;
		int negative = 0;
		if(helper < 0.0) {
			helper = -helper;
			negative = 1;
		}

		helper /= 65536.0;
		helper /= 65536.0;

		dbHi = (unsigned long)helper;

		helper = dbHi;
		helper *= 65536.0;
		helper *= 65536.0;

		helper = flVal - helper;

		dbLo = (unsigned long)helper;

		if(negative) {
			dbHi ^= 0xFFFFFFFFL;
			dbLo ^= 0xFFFFFFFFL;

			dbLo++;
			if(dbLo == 0L) dbHi++;
		}

		callerFrame->push(dbHi);
		callerFrame->push(dbLo);

		return 0L;
	}
	else
		return newException("java/lang/NullPointerException", callerFrame);
}

/* j_parseFloatL
 *
 * transforms a String into a float value
 */

unsigned long JFloat::j_parseFloatL(Frame *callerFrame) {
	unsigned long str = callerFrame->pop();
	ObjectInfo *objInf = globalObjectStack->getObjectInfo(str);
	if(objInf) {
		Java *strCl = objInf->getClassHandler();
		if(strCl) {
			int negative = 0;
			int dot = 0;
			float dbVal = 0.0;
			float dotVal = 1.0;
			unsigned long strLen = 0L;

			callerFrame->push(str);
			unsigned long exc = strCl->runMethod("length()I", callerFrame);
			if(exc != 0L) return exc;

			strLen = callerFrame->pop();

			for(int i=0; i<strLen; i++) {
				callerFrame->push(str);
				callerFrame->push(i);
				exc = strCl->runMethod("charAt(I)C", callerFrame);
				if(exc != 0L) return exc;
				unsigned long currVal = callerFrame->pop();

				if((currVal == '-') && (i==0))
					negative = 1;
				else if(currVal == '.') {
					if(dot) return newException("java/lang/NumberFormatException", callerFrame);
					dot = 1;
				}
				else {
					if((currVal >= '0') && (currVal <= '9')) {
						if(dot) dotVal *= 10.0;
						dbVal *= 10.0;
						dbVal += (currVal - 48);
					}
					else
						return newException("java/lang/NumberFormatException", callerFrame);
				}
			}

			if(negative) dbVal = -dbVal;
			if(dot) dbVal /= dotVal;

			unsigned long *dbPtr = (unsigned long *)&dbVal;

			callerFrame->push(*dbPtr);
			return 0L;
		}
		else
			return newException("java/lang/NullPointerException", callerFrame);
	}
	else
		return newException("java/lang/NullPointerException", callerFrame);
}

/* j_shortValue
 *
 * returns the data transformed to a short
 */

unsigned long JFloat::j_shortValue(Frame *callerFrame) {
	unsigned long me = callerFrame->pop();
	ObjectInfo *objInf = globalObjectStack->getObjectInfo(me);
	if(objInf) {
		float flVal = 0.0;
		unsigned long *flPtr = (unsigned long *)&flVal;
		ObjectField *field = objInf->getField("<floatValue>");
		if(field) *flPtr = field->getLong();
		signed short intVal = (signed short)flVal;
		callerFrame->push(((unsigned short)intVal));
		return 0L;
	}
	else
		return newException("java/lang/NullPointerException", callerFrame);
}

/* j_toString
 *
 * Transforms the contained float into a String
 */

unsigned long JFloat::j_toString(Frame *callerFrame) {
	unsigned long me = callerFrame->pop();
	ObjectInfo *objInf = globalObjectStack->getObjectInfo(me);
	if(objInf) {
		float flVal = 0.0;
		unsigned long *flPtr = (unsigned long *)&flVal;
		ObjectField *field = objInf->getField("<floatValue>");
		if(field) *flPtr = field->getLong();

		JString *strCl = (JString *)globalClassStack->getClass("java/lang/String");
		unsigned long newStr = strCl->instantiate();
		unsigned char *helper = new unsigned char[256];
		if(helper) {
			Forbid();
			sprintf((char *)helper, "%f", flVal);
			Permit();
			strCl->initStringFromCString(newStr, (char *)helper);
			delete[] helper;
			callerFrame->push(newStr);
			return 0L;
		}
		else
			return newException("java/lang/OutOfMemoryError", callerFrame);
	}
	else
		return newException("java/lang/NullPointerException", callerFrame);
}

/* j_toStringF
 *
 * Transforms the parameter-float to a String
 */

unsigned long JFloat::j_toStringF(Frame *callerFrame) {
	float flVal = 0.0;
	unsigned long *flPtr = (unsigned long *)&flVal;

	*flPtr = callerFrame->pop();

	JString *strCl = (JString *)globalClassStack->getClass("java/lang/String");
	unsigned long newStr = strCl->instantiate();
	unsigned char *helper = new unsigned char[256];
	if(helper) {
		Forbid();
		sprintf((char *)helper, "%f", flVal);
		Permit();
		strCl->initStringFromCString(newStr, (char *)helper);
		delete[] helper;
		callerFrame->push(newStr);
		return 0L;
	}
	else
		return newException("java/lang/OutOfMemoryError", callerFrame);
}

/* j_valueOfL
 *
 * Constructs a new Float-Object taking the
 * String-Parameter as initializer
 */

unsigned long JFloat::j_valueOfL(Frame *callerFrame) {
	unsigned long str = callerFrame->pop();
	unsigned long retVal = instantiate();

	callerFrame->push(retVal);
	callerFrame->push(str);
	unsigned long exc = j_initL(callerFrame);
	if(exc != 0L) return exc;

	callerFrame->push(retVal);
	return 0L;
}
//>
/*
 * JJJJJ III N   N TTTTT EEEEE  GGGG EEEEE RRRR
 *     J  I  NN  N   T   E     G     E     R   R
 *     J  I  N N N   T   EEE   G GGG EEE   RRRR
 * J   J  I  N  NN   T   E     G   G E     R   R
 *  JJJ  III N   N   T   EEEEE  GGGG EEEEE R   R
 */
//<
JInteger::JInteger() {
	JavaStream *myStream = new JavaFileStream("java/lang/Integer.class");
	load(myStream);
	delete myStream;
}

JInteger::~JInteger() {
	// Do nothing
}

unsigned long JInteger::instantiate() {
	unsigned long retVal = Java::instantiate();
	ObjectInfo *objInf = globalObjectStack->getObjectInfo(retVal);
	if(objInf) {
		objInf->addField("<intValue>", "F");
	}
	return retVal;
}

unsigned long JInteger::runMethod(char *methodName, Frame *callerFrame) {
	if(!(status & JAVA_STATUS_INITIALIZED)) initialize();
#ifdef JDEBUG
	if(debug) {
		Forbid();
		printf("Running JInteger::%s\n", methodName);
		Permit();
	}
#endif
	if(!strcmp(methodName, "<clinit>()V")) return j_clinit(callerFrame);
	if(!strcmp(methodName, "<init>(I)V")) return j_initI(callerFrame);
	if(!strcmp(methodName, "<init>(Ljava/lang/String;)V")) return j_initL(callerFrame);
	if(!strcmp(methodName, "byteValue()B")) return j_byteValue(callerFrame);
	if(!strcmp(methodName, "compareTo(Ljava/lang/Integer;)I")) return j_compareToL(callerFrame);
	if(!strcmp(methodName, "compareTo(Ljava/lang/Object;)I")) return j_compareToL2(callerFrame);
	if(!strcmp(methodName, "decode(Ljava/lang/String;)Ljava/lang/Integer;")) return j_decodeL(callerFrame);
	if(!strcmp(methodName, "doubleValue()D")) return j_doubleValue(callerFrame);
	if(!strcmp(methodName, "equals(Ljava/lang/Object;)Z")) return j_equalsL(callerFrame);
	if(!strcmp(methodName, "floatValue()F")) return j_floatValue(callerFrame);
	if(!strcmp(methodName, "getInteger(Ljava/lang/String;)Ljava/lang/Integer;")) return j_getIntegerL(callerFrame);
	if(!strcmp(methodName, "getInteger(Ljava/lang/String;I)Ljava/lang/Integer;")) return j_getIntegerLI(callerFrame);
	if(!strcmp(methodName, "getInteger(Ljava/lang/String;Ljava/lang/Integer;)Ljava/lang/Integer;")) return j_getIntegerLL(callerFrame);
	if(!strcmp(methodName, "hashCode()I")) return j_hashCode(callerFrame);
	if(!strcmp(methodName, "intValue()I")) return j_intValue(callerFrame);
	if(!strcmp(methodName, "longValue()J")) return j_longValue(callerFrame);
	if(!strcmp(methodName, "parseInt(Ljava/lang/String;)I")) return j_parseIntL(callerFrame);
	if(!strcmp(methodName, "parseInt(Ljava/lang/String;I)I")) return j_parseIntLI(callerFrame);
	if(!strcmp(methodName, "shortValue()S")) return j_shortValue(callerFrame);
	if(!strcmp(methodName, "toBinaryString(I)Ljava/lang/String;")) return j_toBinaryStringI(callerFrame);
	if(!strcmp(methodName, "toHexString(I)Ljava/lang/String;")) return j_toHexStringI(callerFrame);
	if(!strcmp(methodName, "toOctalString(I)Ljava/lang/String;")) return j_toOctalStringI(callerFrame);
	if(!strcmp(methodName, "toString()Ljava/lang/String;")) return j_toString(callerFrame);
	if(!strcmp(methodName, "toString(I)Ljava/lang/String;")) return j_toStringI(callerFrame);
	if(!strcmp(methodName, "toString(II)Ljava/lang/String;")) return j_toStringII(callerFrame);
	if(!strcmp(methodName, "valueOf(Ljava/lang/String;)Ljava/lang/Integer;")) return j_valueOfL(callerFrame);
	if(!strcmp(methodName, "valueOf(Ljava/lang/String;I)Ljava/lang/Integer;")) return j_valueOfLI(callerFrame);
	return Java::runMethod(methodName, callerFrame);
}

/* j_clinit
 *
 * Class-Initialisation
 */

unsigned long JInteger::j_clinit(Frame *callerFrame) {
	ObjectInfo *objInf = globalObjectStack->getObjectInfo(classHashRef);
	if(objInf) {
		ObjectField *field = objInf->getField("MAX_VALUE");
		if(field) field->setLong(0x7FFFFFFFL);
		field = objInf->getField("MIN_VALUE");
		if(field) field->setLong(0x80000000L);
		field = objInf->getField("TYPE");
		// COME BACK !!!! (once the Class-class is done
		if(field) field->setLong(0xFF000000L);
		return 0L;
	}
	else
		return newException("java/lang/ExceptionInInitializerException", callerFrame);
}

/* j_initI
 *
 * Constructs the Class with byte-argument
 */

unsigned long JInteger::j_initI(Frame *callerFrame) {
	unsigned long intVal = callerFrame->pop();
	unsigned long me = callerFrame->pop();

	ObjectInfo *objInf = globalObjectStack->getObjectInfo(me);
	if(objInf) {
		ObjectField *field = objInf->getField("<intValue>");
		if(field) field->setLong(intVal);
		return 0L;
	}
	else
		return newException("java/lang/NullPointerException", callerFrame);
}

/* j_initL
 *
 * Constructs the Class with String-argument
 */

unsigned long JInteger::j_initL(Frame *callerFrame) {
	unsigned long str = callerFrame->pop();
	unsigned long me  = callerFrame->pop();

	callerFrame->push(str);
	unsigned long exc = j_parseIntL(callerFrame);
	if(exc != 0L) return exc;

	str = callerFrame->pop();
	callerFrame->push(me);
	callerFrame->push(str);
	return j_initI(callerFrame);
}

/* j_byteValue
 *
 * returns the current byte-value
 */

unsigned long JInteger::j_byteValue(Frame *callerFrame) {
	unsigned long me = callerFrame->pop();
	ObjectInfo *objInf = globalObjectStack->getObjectInfo(me);
	if(objInf) {
		ObjectField *field = objInf->getField("<intValue>");
		if(field)
			callerFrame->push(field->getLong() & 0x000000FFL);
		else
			callerFrame->push(0L);
		return 0L;
	}
	else
		return newException("java/lang/NullPointerException", callerFrame);
}

/* j_compareToL
 *
 * Compares this Byte to another Byte class
 */

unsigned long JInteger::j_compareToL(Frame *callerFrame) {
	unsigned long exc = j_intValue(callerFrame);
	if(exc != 0L) return exc;
	signed long oth = callerFrame->pop();
	exc = j_intValue(callerFrame);
	if(exc != 0L) return exc;
	signed long me  = callerFrame->pop();

	me -= oth;

	callerFrame->push(me);

	return 0L;
}

/* j_compareToL2
 *
 * Compare this Byte to another Object.
 */

unsigned long JInteger::j_compareToL2(Frame *callerFrame) {
	unsigned long oth = callerFrame->pop();
	unsigned long me = callerFrame->pop();

	ObjectInfo *othInf = globalObjectStack->getObjectInfo(oth);
	if(othInf) {
		Java *othCl = othInf->getClassHandler();
		if(othCl) {
			if(othCl->instanceOf("java/lang/Integer")) {
				callerFrame->push(me);
				callerFrame->push(oth);
				return j_compareToL(callerFrame);
			}
			else
				return newException("java/lang/ClassCastException", callerFrame);
		}
		else
			return newException("java/lang/NullPointerException", callerFrame);
	}
	else
		return newException("java/lang/NullPointerException", callerFrame);
}

/* j_decodeL
 *
 * Decodes a String into an Integer
 */

unsigned long JInteger::j_decodeL(Frame *callerFrame) {
	unsigned long str = callerFrame->pop();

	ObjectInfo *strInf = globalObjectStack->getObjectInfo(str);

	if(strInf) {
		Java *strCl = strInf->getClassHandler();
		if(strCl) {
			int negative = 0;
			int basis    = 10;
			unsigned long pos = 0L;
			callerFrame->push(str);
			callerFrame->push(pos++);
			unsigned long exc = strCl->runMethod("charAt(I)C", callerFrame);
			if(exc != 0L) return exc;
			unsigned long chr = callerFrame->pop();

			if(chr == '-') {
				negative = 1;
				callerFrame->push(str);
				callerFrame->push(pos++);
				exc = strCl->runMethod("charAt(I)C", callerFrame);
				if(exc != 0L) return exc;
				chr = callerFrame->pop();
			}

			if(chr == '0') {
				basis = 8;
				callerFrame->push(str);
				callerFrame->push(pos);
				exc = strCl->runMethod("charAt(I)C", callerFrame);
				if(exc != 0L) return exc;
				chr = callerFrame->pop();
				if((chr == 'x') || (chr == 'X')) {
					basis = 16;
					pos++;
				}
			}
			else if(chr == '#') {
				basis = 16;
			}
			else pos--;

			callerFrame->push(str);
			callerFrame->push(pos);

			exc = strCl->runMethod("substring(II)Ljava/lang/String;", callerFrame);
			if(exc != 0L) return exc;
			callerFrame->push(basis);

			exc = j_parseIntLI(callerFrame);
			if(exc != 0L) return exc;

			unsigned long intVal = callerFrame->pop();
			if(negative) intVal = ((signed long)-intVal & 0x000000FFL);

			callerFrame->push(instantiate());
			callerFrame->push(intVal);
			return j_initI(callerFrame);
		}
		else
			return newException("java/lang/NullPointerException", callerFrame);
	}
	else
		return newException("java/lang/NullPointerException", callerFrame);
}

/* j_doubleValue
 *
 * returns the content as double-value
 */

unsigned long JInteger::j_doubleValue(Frame *callerFrame) {
	unsigned long me = callerFrame->pop();
	ObjectInfo *objInf = globalObjectStack->getObjectInfo(me);
	if(objInf) {
		signed long intVal = 0L;
		ObjectField *field = objInf->getField("<intValue>");
		if(field) intVal = field->getLong();

		double dbVal = (double)intVal;
		unsigned long *dbPtr = (unsigned long *)&dbVal;

		callerFrame->push(dbPtr[0]);
		callerFrame->push(dbPtr[1]);
		return 0L;
	}
	else
		return newException("java/lang/NullPointerException", callerFrame);
}

/* j_equalsL
 *
 * Returns true, if another Object equals this Byte
 */

unsigned long JInteger::j_equalsL(Frame *callerFrame) {
	unsigned long exc = j_compareToL2(callerFrame);
	if(exc != 0L) return exc;
	unsigned long cmpRes = callerFrame->pop();
	if(cmpRes == 0L)
		callerFrame->push(1L);
	else
		callerFrame->push(0L);
	return 0L;
}

/* j_floatValue
 *
 * returns the Byte-content as a float value
 */

unsigned long JInteger::j_floatValue(Frame *callerFrame) {
	unsigned long me = callerFrame->pop();
	ObjectInfo *objInf = globalObjectStack->getObjectInfo(me);
	if(objInf) {
		signed long intVal = 0L;
		ObjectField *field = objInf->getField("<intValue>");
		if(field) intVal = field->getLong();

		float flVal = (float)intVal;
		unsigned long *flPtr = (unsigned long *)&flVal;

		callerFrame->push(flPtr[0]);
		return 0L;
	}
	else
		return newException("java/lang/NullPointerException", callerFrame);
}

/* j_getIntegerL
 *
 * Returns the System-property with the given Name
 */

unsigned long JInteger::j_getIntegerL(Frame *callerFrame) {
	unsigned long str = callerFrame->pop();

	// COME BACK !!!!

	callerFrame->push(0xFF000000L);
	return 0L;
}

/* j_getIntegerLI
 *
 * AS above
 */

unsigned long JInteger::j_getIntegerLI(Frame *callerFrame) {
	unsigned long intVal = callerFrame->pop();
	unsigned long str = callerFrame->pop();

	// COME BACK !!!!

	callerFrame->push(0xFF000000L);
	return 0L;
}

/* j_getIntegerLL
 *
 * As Above
 */

unsigned long JInteger::j_getIntegerLL(Frame *callerFrame) {
	unsigned long intRef = callerFrame->pop();
	unsigned long str = callerFrame->pop();

	// COME BACK !!!!

	callerFrame->push(0xFF000000L);
	return 0L;
}

/* j_hashCode
 *
 * returns the hashCode for this Byte ...
 */

unsigned long JInteger::j_hashCode(Frame *callerFrame) {
	return 0L;
}

/* j_intValue
 *
 * Returns the byte-content as an integer
 */

unsigned long JInteger::j_intValue(Frame *callerFrame) {
	unsigned long me = callerFrame->pop();
	ObjectInfo *objInf = globalObjectStack->getObjectInfo(me);
	if(objInf) {
		signed long intVal = 0L;
		ObjectField *field = objInf->getField("<intValue>");
		if(field) intVal = field->getLong();
		callerFrame->push(intVal);
		return 0L;
	}
	else
		return newException("java/lang/NullPointerException", callerFrame);
}

/* j_longValue
 *
 * Returns the byte-content as a long
 */

unsigned long JInteger::j_longValue(Frame *callerFrame) {
	unsigned long me = callerFrame->pop();
	ObjectInfo *objInf = globalObjectStack->getObjectInfo(me);
	if(objInf) {
		unsigned long intVal = 0L;
		ObjectField *field = objInf->getField("<intValue>");
		if(field) intVal = intVal = field->getLong();
		if((intVal & 0x80000000L) != 0)
			callerFrame->push(0xFFFFFFFFL);
		else
			callerFrame->push(0L);
		callerFrame->push(intVal);
		return 0L;
	}
	else
		return newException("java/lang/NullPointerException", callerFrame);
}

/* j_parseByteL
 *
 * This static function parses a String into a
 * byte-value (not Class !!!!)
 */

unsigned long JInteger::j_parseIntL(Frame *callerFrame) {
	unsigned long str = callerFrame->pop();
	ObjectInfo *objInf = globalObjectStack->getObjectInfo(str);
	if(objInf) {
		Java *strCl = objInf->getClassHandler();
		if(strCl) {
			int negative = 0;
			signed long intVal = 0L;
			unsigned long strLen = 0L;

			callerFrame->push(str);
			unsigned long exc = strCl->runMethod("length()I", callerFrame);
			if(exc != 0L) return exc;

			strLen = callerFrame->pop();

			for(int i=0; i<strLen; i++) {
				callerFrame->push(str);
				callerFrame->push(i);
				exc = strCl->runMethod("charAt(I)C", callerFrame);
				if(exc != 0L) return exc;
				unsigned long currVal = callerFrame->pop();

				if((currVal == '-') && (i==0))
					negative = 1;
				else {
					if((currVal >= '0') && (currVal <= '9')) {
						intVal *= 10L;
						intVal += (currVal - 48);
					}
					else
						return newException("java/lang/NumberFormatException", callerFrame);
				}
			}

			if(negative) intVal = -intVal;
			callerFrame->push(intVal);
			return 0L;
		}
		else
			return newException("java/lang/NullPointerException", callerFrame);
	}
	else
		return newException("java/lang/NullPointerException", callerFrame);
}

/* j_parseIntLI
 *
 * same as above with additional basis-parameter
 */

unsigned long JInteger::j_parseIntLI(Frame *callerFrame) {
	unsigned basis = callerFrame->pop();
	unsigned str = callerFrame->pop();
	ObjectInfo *objInf = globalObjectStack->getObjectInfo(str);
	if(objInf) {
		Java *strCl = objInf->getClassHandler();
		if(strCl) {
			int negative = 0;
			signed long intVal = 0L;
			unsigned long strLen = 0L;

			callerFrame->push(str);
			unsigned long exc = strCl->runMethod("length()I", callerFrame);
			if(exc != 0L) return exc;

			strLen = callerFrame->pop();

			for(int i=0; i<strLen; i++) {
				callerFrame->push(str);
				callerFrame->push(i);
				exc = strCl->runMethod("charAt(I)C", callerFrame);
				if(exc != 0L) return exc;
				unsigned long currVal = callerFrame->pop();

				if((currVal == '-') && (i==0))
					negative = 1;
				else {
					if((currVal >= '0') && (currVal <= '9')) {
						currVal -= 48;
						if(currVal >= basis) return newException("java/lang/NumberFormatException", callerFrame);
						intVal *= basis;
						intVal += currVal;
					}
					else if((currVal >= 'a') && (currVal <= 'z')) {
						currVal -= 87;
						if(currVal >= basis) return newException("java/lang/NumberFormatException", callerFrame);
						intVal *= basis;
						intVal += currVal;
					}
					else if((currVal >= 'A') && (currVal <= 'Z')) {
						currVal -= 55;
						if(currVal >= basis) return newException("java/lang/NumberFormatException", callerFrame);
						intVal *= basis;
						intVal += currVal;
					}
					else
						return newException("java/lang/NumberFormatException", callerFrame);
				}
			}

			if(negative) intVal = -intVal;
			callerFrame->push(intVal);
			return 0L;
		}
		else
			return newException("java/lang/NullPointerException", callerFrame);
	}
	else
		return newException("java/lang/NullPointerException", callerFrame);
}

/* j_shortValue
 *
 * Returns the byte-content of this class as
 * as short-value
 */

unsigned long JInteger::j_shortValue(Frame *callerFrame) {
	unsigned long me = callerFrame->pop();
	ObjectInfo *objInf = globalObjectStack->getObjectInfo(me);
	if(objInf) {
		unsigned long intVal = 0L;
		ObjectField *field = objInf->getField("<intValue>");
		if(field) intVal = field->getLong();
		callerFrame->push((signed short)((signed char)(intVal)));
		return 0L;
	}
	else
		return newException("java/lang/NullPointerException", callerFrame);
}

/* j_toBinaryStringI
 *
 * Returns the Integer as String in
 * Binary Format
 */

unsigned long JInteger::j_toBinaryStringI(Frame *callerFrame) {
	unsigned long intValue = callerFrame->pop();
	char *strHelp = new char[256];

	if(strHelp) {
		int i=0;
		int startPos = 0;
		int start = 0;

		JString *strCl = (JString *)globalClassStack->getClass("java/lang/String");

		for(i=0; i<33; strHelp[i++] = 0);

		for(i=31; i>= 0; i--) {
			if(start) {
				if(intValue & (1L << i))
					strHelp[startPos++] = '1';
				else
					strHelp[startPos++] = '0';
			}
			else if(intValue & (1L << i)) {
				start = 1;
				strHelp[startPos++] = '1';
			}
		}

		unsigned long newStr = strCl->instantiate();
		strCl->initStringFromCString(newStr, strHelp);

		delete[] strHelp;

		callerFrame->push(newStr);
		return 0L;
	}
	else
		return newException("java/lang/OutOfMemoryError", callerFrame);
}

/* j_toHexStringI
 *
 * Converts the integer into a String (hex format)
 */

unsigned long JInteger::j_toHexStringI(Frame *callerFrame) {
	unsigned long intValue = callerFrame->pop();
	char *strHelp = new char[256];

	if(strHelp) {
		JString *strCl = (JString *)globalClassStack->getClass("java/lang/String");

		Forbid();
		sprintf(strHelp, "%x", (int)intValue);
		Permit();

		unsigned long newStr = strCl->instantiate();
		strCl->initStringFromCString(newStr, strHelp);

		delete[] strHelp;

		callerFrame->push(newStr);
		return 0L;
	}
	else
		return newException("java/lang/OutOfMemoryError", callerFrame);
}

/* j_toOctalStringI
 *
 * Converts the integer into a String (octal format)
 */

unsigned long JInteger::j_toOctalStringI(Frame *callerFrame) {
	unsigned long intValue = callerFrame->pop();
	char *strHelp = new char[256];

	if(strHelp) {
		int i=0;
		int startPos = 0;
		int start = 0;

		JString *strCl = (JString *)globalClassStack->getClass("java/lang/String");

		for(i=0; i<33; strHelp[i++] = 0);

		strHelp[10] = '0' + ((intValue & 0xC0000000L) >>30);
		strHelp[9] = '0' + ((intValue & 0x38000000L) >>27);
		strHelp[8] = '0' + ((intValue & 0x07000000L) >>24);
		strHelp[7] = '0' + ((intValue & 0x00E00000L) >>21);
		strHelp[6] = '0' + ((intValue & 0x001C0000L) >>18);
		strHelp[5] = '0' + ((intValue & 0x00038000L) >>15);
		strHelp[4] = '0' + ((intValue & 0x00007000L) >>12);
		strHelp[3] = '0' + ((intValue & 0x00000E00L) >> 9);
		strHelp[2] = '0' + ((intValue & 0x000001C0L) >> 6);
		strHelp[1] = '0' + ((intValue & 0x00000038L) >> 3);
		strHelp[0] = '0' + ((intValue & 0x00000007L) >> 0);

		unsigned long newStr = strCl->instantiate();
		strCl->initStringFromCString(newStr, strHelp);

		delete[] strHelp;

		callerFrame->push(newStr);
		return 0L;
	}
	else
		return newException("java/lang/OutOfMemoryError", callerFrame);
}

/* j_toString
 *
 * Transforms the Byte into a String
 */

unsigned long JInteger::j_toString(Frame *callerFrame) {
	unsigned long exc = j_intValue(callerFrame);
	if(exc != 0L) return exc;

	unsigned long intValue = callerFrame->pop();
	char *strHelp = new char[256];

	if(strHelp) {
		JString *strCl = (JString *)globalClassStack->getClass("java/lang/String");

		Forbid();
		sprintf(strHelp, "%i", (int)intValue);
		Permit();

		unsigned long newStr = strCl->instantiate();
		strCl->initStringFromCString(newStr, strHelp);

		delete[] strHelp;

		callerFrame->push(newStr);
		return 0L;
	}
	else
		return newException("java/lang/OutOfMemoryError", callerFrame);
}

/* j_toStringI
 *
 * This static method transforms a byte into a
 * String
 */

unsigned long JInteger::j_toStringI(Frame *callerFrame) {
	unsigned long intVal = callerFrame->pop();
	unsigned long newInt = instantiate();

	callerFrame->push(newInt);
	callerFrame->push(intVal);
	unsigned long exc = j_initI(callerFrame);
	if(exc != 0L) return exc;

	return j_toString(callerFrame);
}

/* j_toStringII
 *
 * This static method transforms a byte into a
 * String
 */

unsigned long JInteger::j_toStringII(Frame *callerFrame) {
	// COME BACK !!!! Ignoring Basis here !!!!
	unsigned long basis = callerFrame->pop();
	unsigned long intVal = callerFrame->pop();
	unsigned long newInt = instantiate();

	callerFrame->push(newInt);
	callerFrame->push(intVal);
	unsigned long exc = j_initI(callerFrame);
	if(exc != 0L) return exc;

	return j_toString(callerFrame);
}

/* j_valueOfL
 *
 * This static method transforms a String into a
 * Byte Class
 */

unsigned long JInteger::j_valueOfL(Frame *callerFrame) {
	unsigned long str = callerFrame->pop();
	unsigned long newInt = instantiate();

	callerFrame->push(newInt);
	callerFrame->push(str);

	return j_initL(callerFrame);
}

/* j_valueOfLI
 *
 * Same as above, but with additional Parameter
 * for basis
 */

unsigned long JInteger::j_valueOfLI(Frame *callerFrame) {
	unsigned long exc = j_parseIntLI(callerFrame);
	if(exc != 0L) return exc;
	unsigned long intValue = callerFrame->pop();

	callerFrame->push(instantiate());
	callerFrame->push(intValue);

	return j_initI(callerFrame);
}
//>
/*
 * JJJJJ L      OOO  N   N  GGGG
 *     J L     O   O NN  N G
 *     J L     O   O N N N G GGG
 * J   J L     O   O N  NN G   G
 *  JJJ  LLLLL  OOO  N   N  GGGG
 */
//<
JLong::JLong() {
	JavaStream *myStream = new JavaFileStream("java/lang/Long.class");
	load(myStream);
	delete myStream;
}

JLong::~JLong() {
	// Do nothing
}

unsigned long JLong::instantiate() {
	unsigned long retVal = Java::instantiate();
	ObjectInfo *objInf = globalObjectStack->getObjectInfo(retVal);
	if(objInf) {
		objInf->addField("<longValue>", "J");
	}
	return retVal;
}

unsigned long JLong::runMethod(char *methodName, Frame *callerFrame) {
	if(!(status & JAVA_STATUS_INITIALIZED)) initialize();
#ifdef JDEBUG
	if(debug) {
		Forbid();
		printf("Running JLong::%s\n", methodName);
		Permit();
	}
#endif
	if(!strcmp(methodName, "<clinit>()V")) return j_clinit(callerFrame);
	if(!strcmp(methodName, "<init>(J)V")) return j_initJ(callerFrame);
	if(!strcmp(methodName, "<init>(Ljava/lang/String;)V")) return j_initL(callerFrame);
	if(!strcmp(methodName, "byteValue()B")) return j_byteValue(callerFrame);
	if(!strcmp(methodName, "compareTo(Ljava/lang/Long;)I")) return j_compareToL(callerFrame);
	if(!strcmp(methodName, "compareTo(Ljava/lang/Object;)I")) return j_compareToL2(callerFrame);
	if(!strcmp(methodName, "decode(Ljava/lang/String;)Ljava/lang/Long;")) return j_decodeL(callerFrame);
	if(!strcmp(methodName, "doubleValue()D")) return j_doubleValue(callerFrame);
	if(!strcmp(methodName, "equals(Ljava/lang/Object;)Z")) return j_equalsL(callerFrame);
	if(!strcmp(methodName, "floatValue()F")) return j_floatValue(callerFrame);
	if(!strcmp(methodName, "getLong(Ljava/lang/String;)Ljava/lang/Long;")) return j_getLongL(callerFrame);
	if(!strcmp(methodName, "getLong(Ljava/lang/String;I)Ljava/lang/Long;")) return j_getLongLI(callerFrame);
	if(!strcmp(methodName, "getLong(Ljava/lang/String;Ljava/lang/Long;)Ljava/lang/Long;")) return j_getLongLL(callerFrame);
	if(!strcmp(methodName, "hashCode()I")) return j_hashCode(callerFrame);
	if(!strcmp(methodName, "intValue()I")) return j_intValue(callerFrame);
	if(!strcmp(methodName, "longValue()J")) return j_longValue(callerFrame);
	if(!strcmp(methodName, "parseLong(Ljava/lang/String;)J")) return j_parseLongL(callerFrame);
	if(!strcmp(methodName, "parseLong(Ljava/lang/String;I)J")) return j_parseLongLI(callerFrame);
	if(!strcmp(methodName, "shortValue()S")) return j_shortValue(callerFrame);
	if(!strcmp(methodName, "toBinaryString(J)Ljava/lang/String;")) return j_toBinaryStringJ(callerFrame);
	if(!strcmp(methodName, "toHexString(J)Ljava/lang/String;")) return j_toHexStringJ(callerFrame);
	if(!strcmp(methodName, "toOctalString(J)Ljava/lang/String;")) return j_toOctalStringJ(callerFrame);
	if(!strcmp(methodName, "toString()Ljava/lang/String;")) return j_toString(callerFrame);
	if(!strcmp(methodName, "toString(J)Ljava/lang/String;")) return j_toStringJ(callerFrame);
	if(!strcmp(methodName, "toString(JI)Ljava/lang/String;")) return j_toStringJI(callerFrame);
	if(!strcmp(methodName, "valueOf(Ljava/lang/String;)Ljava/lang/Long;")) return j_valueOfL(callerFrame);
	if(!strcmp(methodName, "valueOf(Ljava/lang/String;I)Ljava/lang/Long;")) return j_valueOfLI(callerFrame);
	return Java::runMethod(methodName, callerFrame);
}

/* j_clinit
 *
 * Class-Initialisation
 */

unsigned long JLong::j_clinit(Frame *callerFrame) {
	ObjectInfo *objInf = globalObjectStack->getObjectInfo(classHashRef);
	if(objInf) {
		ObjectField *field = objInf->getField("MAX_VALUE");
		if(field) field->setQWord(0x7FFFFFFFL, 0xFFFFFFFFL);
		field = objInf->getField("MIN_VALUE");
		if(field) field->setQWord(0x80000000L, 0x00000000L);
		field = objInf->getField("TYPE");
		// COME BACK !!!! (once the Class-class is done
		if(field) field->setLong(0xFF000000L);
		return 0L;
	}
	else
		return newException("java/lang/ExceptionInInitializerException", callerFrame);
}

/* j_initJ
 *
 * Constructs the Class with byte-argument
 */

unsigned long JLong::j_initJ(Frame *callerFrame) {
	unsigned long loVal = callerFrame->pop();
	unsigned long hiVal = callerFrame->pop();
	unsigned long me = callerFrame->pop();

	ObjectInfo *objInf = globalObjectStack->getObjectInfo(me);
	if(objInf) {
		ObjectField *field = objInf->getField("<longValue>");
		if(field) field->setQWord(hiVal, loVal);
		return 0L;
	}
	else
		return newException("java/lang/NullPointerException", callerFrame);
}

/* j_initL
 *
 * Constructs the Class with String-argument
 */

unsigned long JLong::j_initL(Frame *callerFrame) {
	unsigned long str = callerFrame->pop();
	unsigned long me  = callerFrame->pop();

	callerFrame->push(str);
	unsigned long exc = j_parseLongL(callerFrame);
	if(exc != 0L) return exc;

	unsigned long lo = callerFrame->pop();
	str = callerFrame->pop();
	callerFrame->push(me);
	callerFrame->push(str);
	callerFrame->push(lo);
	return j_initJ(callerFrame);
}

/* j_byteValue
 *
 * returns the current byte-value
 */

unsigned long JLong::j_byteValue(Frame *callerFrame) {
	unsigned long me = callerFrame->pop();
	ObjectInfo *objInf = globalObjectStack->getObjectInfo(me);
	if(objInf) {
		ObjectField *field = objInf->getField("<intValue>");
		if(field)
			callerFrame->push(field->getQWord()[7]);
		else
			callerFrame->push(0L);
		return 0L;
	}
	else
		return newException("java/lang/NullPointerException", callerFrame);
}

/* j_compareToL
 *
 * Compares this Byte to another Byte class
 */

unsigned long JLong::j_compareToL(Frame *callerFrame) {
	unsigned long exc = j_longValue(callerFrame);
	if(exc != 0L) return exc;
	unsigned long othLo = callerFrame->pop();
	signed long othHi = callerFrame->pop();
	exc = j_intValue(callerFrame);
	if(exc != 0L) return exc;
	unsigned long meLo  = callerFrame->pop();
	signed long meHi  = callerFrame->pop();

	if(meHi > othHi)
		callerFrame->push(1L);
	else if(meHi < othHi)
		callerFrame->push(-1L);
	else {
		if(meLo > othLo)
			callerFrame->push(1L);
		else if(meLo < othLo)
			callerFrame->push(-1L);
		else
			callerFrame->push(0L);
	}

	return 0L;
}

/* j_compareToL2
 *
 * Compare this Byte to another Object.
 */

unsigned long JLong::j_compareToL2(Frame *callerFrame) {
	unsigned long oth = callerFrame->pop();
	unsigned long me = callerFrame->pop();

	ObjectInfo *othInf = globalObjectStack->getObjectInfo(oth);
	if(othInf) {
		Java *othCl = othInf->getClassHandler();
		if(othCl) {
			if(othCl->instanceOf("java/lang/Long")) {
				callerFrame->push(me);
				callerFrame->push(oth);
				return j_compareToL(callerFrame);
			}
			else
				return newException("java/lang/ClassCastException", callerFrame);
		}
		else
			return newException("java/lang/NullPointerException", callerFrame);
	}
	else
		return newException("java/lang/NullPointerException", callerFrame);
}

/* j_decodeL
 *
 * Decodes a String into an Integer
 */

unsigned long JLong::j_decodeL(Frame *callerFrame) {
	unsigned long str = callerFrame->pop();

	ObjectInfo *strInf = globalObjectStack->getObjectInfo(str);

	if(strInf) {
		Java *strCl = strInf->getClassHandler();
		if(strCl) {
			int negative = 0;
			int basis    = 10;
			unsigned long pos = 0L;
			callerFrame->push(str);
			callerFrame->push(pos++);
			unsigned long exc = strCl->runMethod("charAt(I)C", callerFrame);
			if(exc != 0L) return exc;
			unsigned long chr = callerFrame->pop();

			if(chr == '-') {
				negative = 1;
				callerFrame->push(str);
				callerFrame->push(pos++);
				exc = strCl->runMethod("charAt(I)C", callerFrame);
				if(exc != 0L) return exc;
				chr = callerFrame->pop();
			}

			if(chr == '0') {
				basis = 8;
				callerFrame->push(str);
				callerFrame->push(pos);
				exc = strCl->runMethod("charAt(I)C", callerFrame);
				if(exc != 0L) return exc;
				chr = callerFrame->pop();
				if((chr == 'x') || (chr == 'X')) {
					basis = 16;
					pos++;
				}
			}
			else if(chr == '#') {
				basis = 16;
			}
			else pos--;

			callerFrame->push(str);
			callerFrame->push(pos);

			exc = strCl->runMethod("substring(II)Ljava/lang/String;", callerFrame);
			if(exc != 0L) return exc;
			callerFrame->push(basis);

			exc = j_parseLongLI(callerFrame);
			if(exc != 0L) return exc;

			unsigned long loVal = callerFrame->pop();
			unsigned long hiVal = callerFrame->pop();
			if(negative) {
				loVal ^= 0xFFFFFFFFL;
				hiVal ^= 0xFFFFFFFFL;
				loVal++;
				if(loVal == 0L) hiVal++;
			}
			callerFrame->push(instantiate());
			callerFrame->push(hiVal);
			callerFrame->push(loVal);
			return j_initJ(callerFrame);
		}
		else
			return newException("java/lang/NullPointerException", callerFrame);
	}
	else
		return newException("java/lang/NullPointerException", callerFrame);
}

/* j_doubleValue
 *
 * returns the content as double-value
 */

unsigned long JLong::j_doubleValue(Frame *callerFrame) {
	unsigned long me = callerFrame->pop();
	ObjectInfo *objInf = globalObjectStack->getObjectInfo(me);
	if(objInf) {
		unsigned char *content;
		ObjectField *field = objInf->getField("<longValue>");
		if(field) content = (unsigned char *)field->getQWord();

		unsigned long hiVal = (((unsigned long)content[0]) << 24) + (((unsigned long)content[1]) << 16) + (((unsigned long)content[2]) << 8) + ((unsigned long)content[3]);
		unsigned long loVal = (((unsigned long)content[4]) << 24) + (((unsigned long)content[5]) << 16) + (((unsigned long)content[6]) << 8) + ((unsigned long)content[7]);
		int negative = 0;

		if(hiVal & 0x80000000L) {
			negative = 1;
			hiVal ^= 0xFFFFFFFFL;
			loVal ^= 0xFFFFFFFFL;
			loVal++;
			if(loVal == 0L) hiVal++;
		}

		double dbVal = (double)hiVal;
		unsigned long *dbPtr = (unsigned long *)&dbVal;

		dbVal *= 65536.0;
		dbVal *= 65536.0;
		dbVal += (double)loVal;

		if(negative) dbVal = -dbVal;

		callerFrame->push(dbPtr[0]);
		callerFrame->push(dbPtr[1]);
		return 0L;
	}
	else
		return newException("java/lang/NullPointerException", callerFrame);
}

/* j_equalsL
 *
 * Returns true, if another Object equals this Byte
 */

unsigned long JLong::j_equalsL(Frame *callerFrame) {
	unsigned long exc = j_compareToL2(callerFrame);
	if(exc != 0L) return exc;
	unsigned long cmpRes = callerFrame->pop();
	if(cmpRes == 0L)
		callerFrame->push(1L);
	else
		callerFrame->push(0L);
	return 0L;
}

/* j_floatValue
 *
 * returns the Byte-content as a float value
 */

unsigned long JLong::j_floatValue(Frame *callerFrame) {
	unsigned long me = callerFrame->pop();
	ObjectInfo *objInf = globalObjectStack->getObjectInfo(me);
	if(objInf) {
		unsigned char *content;
		ObjectField *field = objInf->getField("<longValue>");
		if(field) content = (unsigned char *)field->getQWord();

		unsigned long hiVal = (((unsigned long)content[0]) << 24) + (((unsigned long)content[1]) << 16) + (((unsigned long)content[2]) << 8) + ((unsigned long)content[3]);
		unsigned long loVal = (((unsigned long)content[4]) << 24) + (((unsigned long)content[5]) << 16) + (((unsigned long)content[6]) << 8) + ((unsigned long)content[7]);
		int negative = 0;

		if(hiVal & 0x80000000L) {
			negative = 1;
			hiVal ^= 0xFFFFFFFFL;
			loVal ^= 0xFFFFFFFFL;
			loVal++;
			if(loVal == 0L) hiVal++;
		}

		float flVal = (float)hiVal;
		unsigned long *flPtr = (unsigned long *)&flVal;

		flVal *= 65536.0;
		flVal *= 65536.0;
		flVal += (float)loVal;

		if(negative) flVal = -flVal;

		callerFrame->push(flPtr[0]);
		return 0L;
	}
	else
		return newException("java/lang/NullPointerException", callerFrame);
}

/* j_getLongL
 *
 * Returns the System-property with the given Name
 */

unsigned long JLong::j_getLongL(Frame *callerFrame) {
	unsigned long str = callerFrame->pop();

	// COME BACK !!!!

	callerFrame->push(0xFF000000L);
	return 0L;
}

/* j_getLongLI
 *
 * AS above
 */

unsigned long JLong::j_getLongLI(Frame *callerFrame) {
	unsigned long intVal = callerFrame->pop();
	unsigned long str = callerFrame->pop();

	// COME BACK !!!!

	callerFrame->push(0xFF000000L);
	return 0L;
}

/* j_getLongLL
 *
 * As Above
 */

unsigned long JLong::j_getLongLL(Frame *callerFrame) {
	unsigned long intRef = callerFrame->pop();
	unsigned long str = callerFrame->pop();

	// COME BACK !!!!

	callerFrame->push(0xFF000000L);
	return 0L;
}

/* j_hashCode
 *
 * returns the hashCode for this Byte ...
 */

unsigned long JLong::j_hashCode(Frame *callerFrame) {
	return 0L;
}

/* j_intValue
 *
 * Returns the byte-content as an integer
 */

unsigned long JLong::j_intValue(Frame *callerFrame) {
	unsigned long me = callerFrame->pop();
	ObjectInfo *objInf = globalObjectStack->getObjectInfo(me);
	if(objInf) {
		unsigned char *content=NULL;
		ObjectField *field = objInf->getField("<longValue>");
		if(field) content = (unsigned char *)field->getQWord();
		callerFrame->push((((unsigned long)content[4])<<24) + (((unsigned long)content[5])<<16) + (((unsigned long)content[6])<<8) + ((unsigned long)content[7]));
		return 0L;
	}
	else
		return newException("java/lang/NullPointerException", callerFrame);
}

/* j_longValue
 *
 * Returns the byte-content as a long
 */

unsigned long JLong::j_longValue(Frame *callerFrame) {
	unsigned long me = callerFrame->pop();
	ObjectInfo *objInf = globalObjectStack->getObjectInfo(me);
	if(objInf) {
		unsigned char *content = NULL;
		ObjectField *field = objInf->getField("<longValue>");
		if(field) content = (unsigned char *)field->getQWord();

		callerFrame->push((((unsigned long)content[0])<<24) + (((unsigned long)content[1])<<16) + (((unsigned long)content[2])<<8) + ((unsigned long)content[3]));
		callerFrame->push((((unsigned long)content[4])<<24) + (((unsigned long)content[5])<<16) + (((unsigned long)content[6])<<8) + ((unsigned long)content[7]));

		return 0L;
	}
	else
		return newException("java/lang/NullPointerException", callerFrame);
}

/* j_parseLongL
 *
 * This static function parses a String into a
 * byte-value (not Class !!!!)
 */

unsigned long JLong::j_parseLongL(Frame *callerFrame) {
	// COME BACK !!!! currently only parses LOW portion!!!!
	unsigned long str = callerFrame->pop();
	ObjectInfo *objInf = globalObjectStack->getObjectInfo(str);
	if(objInf) {
		Java *strCl = objInf->getClassHandler();
		if(strCl) {
			int negative = 0;
			signed long intVal = 0L;
			unsigned long strLen = 0L;

			callerFrame->push(str);
			unsigned long exc = strCl->runMethod("length()I", callerFrame);
			if(exc != 0L) return exc;

			strLen = callerFrame->pop();

			for(int i=0; i<strLen; i++) {
				callerFrame->push(str);
				callerFrame->push(i);
				exc = strCl->runMethod("charAt(I)C", callerFrame);
				if(exc != 0L) return exc;
				unsigned long currVal = callerFrame->pop();

				if((currVal == '-') && (i==0))
					negative = 1;
				else {
					if((currVal >= '0') && (currVal <= '9')) {
						intVal *= 10L;
						intVal += (currVal - 48);
					}
					else
						return newException("java/lang/NumberFormatException", callerFrame);
				}
			}

			if(negative) intVal = -intVal;
			if(negative)
				callerFrame->push(0xFFFFFFFFL);
			else
				callerFrame->push(0L);
			callerFrame->push(intVal);
			return 0L;
		}
		else
			return newException("java/lang/NullPointerException", callerFrame);
	}
	else
		return newException("java/lang/NullPointerException", callerFrame);
}

/* j_parseLongLI
 *
 * same as above with additional basis-parameter
 */

unsigned long JLong::j_parseLongLI(Frame *callerFrame) {
	// COME BACK !!!! Currently only Parses LOW portion!!!!
	unsigned basis = callerFrame->pop();
	unsigned str = callerFrame->pop();
	ObjectInfo *objInf = globalObjectStack->getObjectInfo(str);
	if(objInf) {
		Java *strCl = objInf->getClassHandler();
		if(strCl) {
			int negative = 0;
			signed long intVal = 0L;
			unsigned long strLen = 0L;

			callerFrame->push(str);
			unsigned long exc = strCl->runMethod("length()I", callerFrame);
			if(exc != 0L) return exc;

			strLen = callerFrame->pop();

			for(int i=0; i<strLen; i++) {
				callerFrame->push(str);
				callerFrame->push(i);
				exc = strCl->runMethod("charAt(I)C", callerFrame);
				if(exc != 0L) return exc;
				unsigned long currVal = callerFrame->pop();

				if((currVal == '-') && (i==0))
					negative = 1;
				else {
					if((currVal >= '0') && (currVal <= '9')) {
						currVal -= 48;
						if(currVal >= basis) return newException("java/lang/NumberFormatException", callerFrame);
						intVal *= basis;
						intVal += currVal;
					}
					else if((currVal >= 'a') && (currVal <= 'z')) {
						currVal -= 87;
						if(currVal >= basis) return newException("java/lang/NumberFormatException", callerFrame);
						intVal *= basis;
						intVal += currVal;
					}
					else if((currVal >= 'A') && (currVal <= 'Z')) {
						currVal -= 55;
						if(currVal >= basis) return newException("java/lang/NumberFormatException", callerFrame);
						intVal *= basis;
						intVal += currVal;
					}
					else
						return newException("java/lang/NumberFormatException", callerFrame);
				}
			}

			if(negative) intVal = -intVal;
			if(negative)
				callerFrame->push(0xFFFFFFFFL);
			else
				callerFrame->push(0L);
			callerFrame->push(intVal);
			return 0L;
		}
		else
			return newException("java/lang/NullPointerException", callerFrame);
	}
	else
		return newException("java/lang/NullPointerException", callerFrame);
}

/* j_shortValue
 *
 * Returns the byte-content of this class as
 * as short-value
 */

unsigned long JLong::j_shortValue(Frame *callerFrame) {
	unsigned long me = callerFrame->pop();
	ObjectInfo *objInf = globalObjectStack->getObjectInfo(me);
	if(objInf) {
		unsigned char *content = NULL;
		ObjectField *field = objInf->getField("<longValue>");
		if(field) content = (unsigned char *)field->getQWord();
		callerFrame->push((((unsigned long)content[6])<<8) + ((unsigned long)content[7]));
		return 0L;
	}
	else
		return newException("java/lang/NullPointerException", callerFrame);
}

/* j_toBinaryStringI
 *
 * Returns the long as String in
 * Binary Format
 */

unsigned long JLong::j_toBinaryStringJ(Frame *callerFrame) {
	// COME BACK !!!!
	unsigned long loVal = callerFrame->pop();
	unsigned long hiVal = callerFrame->pop();
	callerFrame->push(0xFF000000L);
	return 0L;
}

/* j_toHexStringI
 *
 * Converts the long into a String (hex format)
 */

unsigned long JLong::j_toHexStringJ(Frame *callerFrame) {
	// COME BACK !!!!
	unsigned long loVal = callerFrame->pop();
	unsigned long hiVal = callerFrame->pop();
	callerFrame->push(0xFF000000L);
	return 0L;
}

/* j_toOctalStringI
 *
 * Converts the long into a String (octal format)
 */

unsigned long JLong::j_toOctalStringJ(Frame *callerFrame) {
	// COME BACK !!!!
	unsigned long loVal = callerFrame->pop();
	unsigned long hiVal = callerFrame->pop();
	callerFrame->push(0xFF000000L);
	return 0L;
}

/* j_toString
 *
 * Transforms the Byte into a String
 */

unsigned long JLong::j_toString(Frame *callerFrame) {
	// COME BACK !!!! CURRENTLY ONLY converts LOW portion!!!!
	unsigned long exc = j_intValue(callerFrame);
	if(exc != 0L) return exc;

	unsigned long intValue = callerFrame->pop();
	char *strHelp = new char[256];

	if(strHelp) {
		JString *strCl = (JString *)globalClassStack->getClass("java/lang/String");

		Forbid();
		sprintf(strHelp, "%i", (int)intValue);
		Permit();

		unsigned long newStr = strCl->instantiate();
		strCl->initStringFromCString(newStr, strHelp);

		delete[] strHelp;

		callerFrame->push(newStr);
		return 0L;
	}
	else
		return newException("java/lang/OutOfMemoryError", callerFrame);
}

/* j_toStringJ
 *
 * This static method transforms a byte into a
 * String
 */

unsigned long JLong::j_toStringJ(Frame *callerFrame) {
	unsigned long loVal = callerFrame->pop();
	unsigned long hiVal = callerFrame->pop();
	unsigned long newInt = instantiate();

	callerFrame->push(newInt);
	callerFrame->push(hiVal);
	callerFrame->push(loVal);
	unsigned long exc = j_initJ(callerFrame);
	if(exc != 0L) return exc;

	return j_toString(callerFrame);
}

/* j_toStringJI
 *
 * This static method transforms a byte into a
 * String
 */

unsigned long JLong::j_toStringJI(Frame *callerFrame) {
	// COME BACK !!!! Ignoring Basis here !!!!
	unsigned long basis = callerFrame->pop();
	unsigned long loVal = callerFrame->pop();
	unsigned long hiVal = callerFrame->pop();
	unsigned long newInt = instantiate();

	callerFrame->push(newInt);
	callerFrame->push(hiVal);
	callerFrame->push(loVal);
	unsigned long exc = j_initJ(callerFrame);
	if(exc != 0L) return exc;

	return j_toString(callerFrame);
}

/* j_valueOfL
 *
 * This static method transforms a String into a
 * Byte Class
 */

unsigned long JLong::j_valueOfL(Frame *callerFrame) {
	unsigned long str = callerFrame->pop();
	unsigned long newLong = instantiate();

	callerFrame->push(newLong);
	callerFrame->push(str);

	return j_initL(callerFrame);
}

/* j_valueOfLI
 *
 * Same as above, but with additional Parameter
 * for basis
 */

unsigned long JLong::j_valueOfLI(Frame *callerFrame) {
	unsigned long exc = j_parseLongLI(callerFrame);
	if(exc != 0L) return exc;
	unsigned long loVal = callerFrame->pop();
	unsigned long hiVal = callerFrame->pop();

	callerFrame->push(instantiate());
	callerFrame->push(hiVal);
	callerFrame->push(loVal);

	return j_initJ(callerFrame);
}
//>
/*
 * JJJJJ  SSSS H   H  OOO  RRRR  TTTTT
 *     J S     H   H O   O R   R   T
 *     J  SSS  HHHHH O   O RRRR    T
 * J   J     S H   H O   O R   R   T
 *  JJJ  SSSS  H   H  OOO  R   R   T
 */
//<
JShort::JShort() {
	JavaStream *myStream = new JavaFileStream("java/lang/Short.class");
	load(myStream);
	delete myStream;
}

JShort::~JShort() {
	// Do nothing
}

unsigned long JShort::instantiate() {
	unsigned long retVal = Java::instantiate();
	ObjectInfo *objInf = globalObjectStack->getObjectInfo(retVal);
	if(objInf) {
		objInf->addField("<shortValue>", "F");
	}
	return retVal;
}

unsigned long JShort::runMethod(char *methodName, Frame *callerFrame) {
	if(!(status & JAVA_STATUS_INITIALIZED)) initialize();
#ifdef JDEBUG
	if(debug) {
		Forbid();
		printf("Running JShort::%s\n", methodName);
		Permit();
	}
#endif
	if(!strcmp(methodName, "<clinit>()V")) return j_clinit(callerFrame);
	if(!strcmp(methodName, "<init>(S)V")) return j_initS(callerFrame);
	if(!strcmp(methodName, "<init>(Ljava/lang/String;)V")) return j_initL(callerFrame);
	if(!strcmp(methodName, "byteValue()B")) return j_byteValue(callerFrame);
	if(!strcmp(methodName, "compareTo(Ljava/lang/Short;)I")) return j_compareToL(callerFrame);
	if(!strcmp(methodName, "compareTo(Ljava/lang/Object;)I")) return j_compareToL2(callerFrame);
	if(!strcmp(methodName, "decode(Ljava/lang/String;)Ljava/lang/Short;")) return j_decodeL(callerFrame);
	if(!strcmp(methodName, "doubleValue()D")) return j_doubleValue(callerFrame);
	if(!strcmp(methodName, "equals(Ljava/lang/Object;)Z")) return j_equalsL(callerFrame);
	if(!strcmp(methodName, "floatValue()F")) return j_floatValue(callerFrame);
	if(!strcmp(methodName, "hashCode()I")) return j_hashCode(callerFrame);
	if(!strcmp(methodName, "intValue()I")) return j_intValue(callerFrame);
	if(!strcmp(methodName, "longValue()J")) return j_longValue(callerFrame);
	if(!strcmp(methodName, "parseShort(Ljava/lang/String;)S")) return j_parseShortL(callerFrame);
	if(!strcmp(methodName, "parseShort(Ljava/lang/String;I)S")) return j_parseShortLI(callerFrame);
	if(!strcmp(methodName, "shortValue()S")) return j_shortValue(callerFrame);
	if(!strcmp(methodName, "toString()Ljava/lang/String;")) return j_toString(callerFrame);
	if(!strcmp(methodName, "toString(S)Ljava/lang/String;")) return j_toStringS(callerFrame);
	if(!strcmp(methodName, "valueOf(Ljava/lang/String;)Ljava/lang/Short;")) return j_valueOfL(callerFrame);
	if(!strcmp(methodName, "valueOf(Ljava/lang/String;I)Ljava/lang/Short;")) return j_valueOfLI(callerFrame);
	return Java::runMethod(methodName, callerFrame);
}

/* j_clinit
 *
 * Class-Initialisation
 */

unsigned long JShort::j_clinit(Frame *callerFrame) {
	ObjectInfo *objInf = globalObjectStack->getObjectInfo(classHashRef);
	if(objInf) {
		ObjectField *field = objInf->getField("MAX_VALUE");
		if(field) field->setLong(0x00007FFFL);
		field = objInf->getField("MIN_VALUE");
		if(field) field->setLong(0x00008000L);
		field = objInf->getField("TYPE");
		// COME BACK !!!! (once the Class-class is done
		if(field) field->setLong(0xFF000000L);
		return 0L;
	}
	else
		return newException("java/lang/ExceptionInInitializerException", callerFrame);
}

/* j_initI
 *
 * Constructs the Class with byte-argument
 */

unsigned long JShort::j_initS(Frame *callerFrame) {
	unsigned long shortVal = callerFrame->pop();
	unsigned long me = callerFrame->pop();

	ObjectInfo *objInf = globalObjectStack->getObjectInfo(me);
	if(objInf) {
		ObjectField *field = objInf->getField("<shortValue>");
		if(field) field->setLong(shortVal);
		return 0L;
	}
	else
		return newException("java/lang/NullPointerException", callerFrame);
}

/* j_initL
 *
 * Constructs the Class with String-argument
 */

unsigned long JShort::j_initL(Frame *callerFrame) {
	unsigned long str = callerFrame->pop();
	unsigned long me  = callerFrame->pop();

	callerFrame->push(str);
	unsigned long exc = j_parseShortL(callerFrame);
	if(exc != 0L) return exc;

	str = callerFrame->pop();
	callerFrame->push(me);
	callerFrame->push(str);
	return j_initS(callerFrame);
}

/* j_byteValue
 *
 * returns the current byte-value
 */

unsigned long JShort::j_byteValue(Frame *callerFrame) {
	unsigned long me = callerFrame->pop();
	ObjectInfo *objInf = globalObjectStack->getObjectInfo(me);
	if(objInf) {
		ObjectField *field = objInf->getField("<shortValue>");
		if(field)
			callerFrame->push(field->getLong() & 0x000000FFL);
		else
			callerFrame->push(0L);
		return 0L;
	}
	else
		return newException("java/lang/NullPointerException", callerFrame);
}

/* j_compareToL
 *
 * Compares this Byte to another Byte class
 */

unsigned long JShort::j_compareToL(Frame *callerFrame) {
	unsigned long exc = j_intValue(callerFrame);
	if(exc != 0L) return exc;
	signed long oth = callerFrame->pop();
	exc = j_intValue(callerFrame);
	if(exc != 0L) return exc;
	signed long me  = callerFrame->pop();

	me -= oth;

	callerFrame->push(me);

	return 0L;
}

/* j_compareToL2
 *
 * Compare this Byte to another Object.
 */

unsigned long JShort::j_compareToL2(Frame *callerFrame) {
	unsigned long oth = callerFrame->pop();
	unsigned long me = callerFrame->pop();

	ObjectInfo *othInf = globalObjectStack->getObjectInfo(oth);
	if(othInf) {
		Java *othCl = othInf->getClassHandler();
		if(othCl) {
			if(othCl->instanceOf("java/lang/Short")) {
				callerFrame->push(me);
				callerFrame->push(oth);
				return j_compareToL(callerFrame);
			}
			else
				return newException("java/lang/ClassCastException", callerFrame);
		}
		else
			return newException("java/lang/NullPointerException", callerFrame);
	}
	else
		return newException("java/lang/NullPointerException", callerFrame);
}

/* j_decodeL
 *
 * Decodes a String into an Integer
 */

unsigned long JShort::j_decodeL(Frame *callerFrame) {
	unsigned long str = callerFrame->pop();

	ObjectInfo *strInf = globalObjectStack->getObjectInfo(str);

	if(strInf) {
		Java *strCl = strInf->getClassHandler();
		if(strCl) {
			int negative = 0;
			int basis    = 10;
			unsigned long pos = 0L;
			callerFrame->push(str);
			callerFrame->push(pos++);
			unsigned long exc = strCl->runMethod("charAt(I)C", callerFrame);
			if(exc != 0L) return exc;
			unsigned long chr = callerFrame->pop();

			if(chr == '-') {
				negative = 1;
				callerFrame->push(str);
				callerFrame->push(pos++);
				exc = strCl->runMethod("charAt(I)C", callerFrame);
				if(exc != 0L) return exc;
				chr = callerFrame->pop();
			}

			if(chr == '0') {
				basis = 8;
				callerFrame->push(str);
				callerFrame->push(pos);
				exc = strCl->runMethod("charAt(I)C", callerFrame);
				if(exc != 0L) return exc;
				chr = callerFrame->pop();
				if((chr == 'x') || (chr == 'X')) {
					basis = 16;
					pos++;
				}
			}
			else if(chr == '#') {
				basis = 16;
			}
			else pos--;

			callerFrame->push(str);
			callerFrame->push(pos);

			exc = strCl->runMethod("substring(II)Ljava/lang/String;", callerFrame);
			if(exc != 0L) return exc;
			callerFrame->push(basis);

			exc = j_parseShortLI(callerFrame);
			if(exc != 0L) return exc;

			unsigned long intVal = callerFrame->pop();
			if(negative) intVal = ((signed long)-intVal & 0x000000FFL);

			callerFrame->push(instantiate());
			callerFrame->push(intVal);
			return j_initS(callerFrame);
		}
		else
			return newException("java/lang/NullPointerException", callerFrame);
	}
	else
		return newException("java/lang/NullPointerException", callerFrame);
}

/* j_doubleValue
 *
 * returns the content as double-value
 */

unsigned long JShort::j_doubleValue(Frame *callerFrame) {
	unsigned long me = callerFrame->pop();
	ObjectInfo *objInf = globalObjectStack->getObjectInfo(me);
	if(objInf) {
		signed short shortVal = 0;
		ObjectField *field = objInf->getField("<shortValue>");
		if(field) shortVal = field->getLong();

		double dbVal = (double)shortVal;
		unsigned long *dbPtr = (unsigned long *)&dbVal;

		callerFrame->push(dbPtr[0]);
		callerFrame->push(dbPtr[1]);
		return 0L;
	}
	else
		return newException("java/lang/NullPointerException", callerFrame);
}

/* j_equalsL
 *
 * Returns true, if another Object equals this Byte
 */

unsigned long JShort::j_equalsL(Frame *callerFrame) {
	unsigned long exc = j_compareToL2(callerFrame);
	if(exc != 0L) return exc;
	unsigned long cmpRes = callerFrame->pop();
	if(cmpRes == 0L)
		callerFrame->push(1L);
	else
		callerFrame->push(0L);
	return 0L;
}

/* j_floatValue
 *
 * returns the Byte-content as a float value
 */

unsigned long JShort::j_floatValue(Frame *callerFrame) {
	unsigned long me = callerFrame->pop();
	ObjectInfo *objInf = globalObjectStack->getObjectInfo(me);
	if(objInf) {
		signed short shortVal = 0;
		ObjectField *field = objInf->getField("<shortValue>");
		if(field) shortVal = field->getLong();

		float flVal = (float)shortVal;
		unsigned long *flPtr = (unsigned long *)&flVal;

		callerFrame->push(flPtr[0]);
		return 0L;
	}
	else
		return newException("java/lang/NullPointerException", callerFrame);
}

/* j_hashCode
 *
 * returns the hashCode for this Byte ...
 */

unsigned long JShort::j_hashCode(Frame *callerFrame) {
	return 0L;
}

/* j_intValue
 *
 * Returns the byte-content as an integer
 */

unsigned long JShort::j_intValue(Frame *callerFrame) {
	unsigned long me = callerFrame->pop();
	ObjectInfo *objInf = globalObjectStack->getObjectInfo(me);
	if(objInf) {
		signed short shortVal = 0;
		ObjectField *field = objInf->getField("<shortValue>");
		if(field) shortVal = field->getLong();
		callerFrame->push((signed long)shortVal);
		return 0L;
	}
	else
		return newException("java/lang/NullPointerException", callerFrame);
}

/* j_longValue
 *
 * Returns the byte-content as a long
 */

unsigned long JShort::j_longValue(Frame *callerFrame) {
	unsigned long me = callerFrame->pop();
	ObjectInfo *objInf = globalObjectStack->getObjectInfo(me);
	if(objInf) {
		unsigned short shortVal = 0L;
		ObjectField *field = objInf->getField("<shortValue>");
		if(field) shortVal = field->getLong();
		if((shortVal & 0x8000L) != 0)
			callerFrame->push(0xFFFFFFFFL);
		else
			callerFrame->push(0L);
		callerFrame->push((signed long)shortVal);
		return 0L;
	}
	else
		return newException("java/lang/NullPointerException", callerFrame);
}

/* j_parseShortL
 *
 * This static function parses a String into a
 * byte-value (not Class !!!!)
 */

unsigned long JShort::j_parseShortL(Frame *callerFrame) {
	unsigned long str = callerFrame->pop();
	ObjectInfo *objInf = globalObjectStack->getObjectInfo(str);
	if(objInf) {
		Java *strCl = objInf->getClassHandler();
		if(strCl) {
			int negative = 0;
			signed short shortVal = 0;
			unsigned long strLen = 0L;

			callerFrame->push(str);
			unsigned long exc = strCl->runMethod("length()I", callerFrame);
			if(exc != 0L) return exc;

			strLen = callerFrame->pop();

			for(int i=0; i<strLen; i++) {
				callerFrame->push(str);
				callerFrame->push(i);
				exc = strCl->runMethod("charAt(I)C", callerFrame);
				if(exc != 0L) return exc;
				unsigned long currVal = callerFrame->pop();

				if((currVal == '-') && (i==0))
					negative = 1;
				else {
					if((currVal >= '0') && (currVal <= '9')) {
						shortVal *= 10L;
						shortVal += (currVal - 48);
					}
					else
						return newException("java/lang/NumberFormatException", callerFrame);
				}
			}

			if(negative) shortVal = -shortVal;
			callerFrame->push((unsigned long)shortVal);
			return 0L;
		}
		else
			return newException("java/lang/NullPointerException", callerFrame);
	}
	else
		return newException("java/lang/NullPointerException", callerFrame);
}

/* j_parseShortLI
 *
 * same as above with additional basis-parameter
 */

unsigned long JShort::j_parseShortLI(Frame *callerFrame) {
	unsigned basis = callerFrame->pop();
	unsigned str = callerFrame->pop();
	ObjectInfo *objInf = globalObjectStack->getObjectInfo(str);
	if(objInf) {
		Java *strCl = objInf->getClassHandler();
		if(strCl) {
			int negative = 0;
			signed short shortVal = 0;
			unsigned long strLen = 0L;

			callerFrame->push(str);
			unsigned long exc = strCl->runMethod("length()I", callerFrame);
			if(exc != 0L) return exc;

			strLen = callerFrame->pop();

			for(int i=0; i<strLen; i++) {
				callerFrame->push(str);
				callerFrame->push(i);
				exc = strCl->runMethod("charAt(I)C", callerFrame);
				if(exc != 0L) return exc;
				unsigned long currVal = callerFrame->pop();

				if((currVal == '-') && (i==0))
					negative = 1;
				else {
					if((currVal >= '0') && (currVal <= '9')) {
						currVal -= 48;
						if(currVal >= basis) return newException("java/lang/NumberFormatException", callerFrame);
						shortVal *= basis;
						shortVal += currVal;
					}
					else if((currVal >= 'a') && (currVal <= 'z')) {
						currVal -= 87;
						if(currVal >= basis) return newException("java/lang/NumberFormatException", callerFrame);
						shortVal *= basis;
						shortVal += currVal;
					}
					else if((currVal >= 'A') && (currVal <= 'Z')) {
						currVal -= 55;
						if(currVal >= basis) return newException("java/lang/NumberFormatException", callerFrame);
						shortVal *= basis;
						shortVal += currVal;
					}
					else
						return newException("java/lang/NumberFormatException", callerFrame);
				}
			}

			if(negative) shortVal = -shortVal;
			callerFrame->push((unsigned long)shortVal);
			return 0L;
		}
		else
			return newException("java/lang/NullPointerException", callerFrame);
	}
	else
		return newException("java/lang/NullPointerException", callerFrame);
}

/* j_shortValue
 *
 * Returns the byte-content of this class as
 * as short-value
 */

unsigned long JShort::j_shortValue(Frame *callerFrame) {
	unsigned long me = callerFrame->pop();
	ObjectInfo *objInf = globalObjectStack->getObjectInfo(me);
	if(objInf) {
		unsigned long shortVal = 0L;
		ObjectField *field = objInf->getField("<shortValue>");
		if(field) shortVal = field->getLong();
		callerFrame->push(shortVal&0x0000FFFFL);
		return 0L;
	}
	else
		return newException("java/lang/NullPointerException", callerFrame);
}

/* j_toString
 *
 * Transforms the Byte into a String
 */

unsigned long JShort::j_toString(Frame *callerFrame) {
	unsigned long exc = j_intValue(callerFrame);
	if(exc != 0L) return exc;

	unsigned long intValue = callerFrame->pop();
	char *strHelp = new char[256];

	if(strHelp) {
		JString *strCl = (JString *)globalClassStack->getClass("java/lang/String");

		Forbid();
		sprintf(strHelp, "%i", (int)intValue);
		Permit();

		unsigned long newStr = strCl->instantiate();
		strCl->initStringFromCString(newStr, strHelp);

		delete[] strHelp;

		callerFrame->push(newStr);
		return 0L;
	}
	else
		return newException("java/lang/OutOfMemoryError", callerFrame);
}

/* j_toStringS
 *
 * This static method transforms a byte into a
 * String
 */

unsigned long JShort::j_toStringS(Frame *callerFrame) {
	unsigned long shortVal = callerFrame->pop();
	unsigned long newInt = instantiate();

	callerFrame->push(newInt);
	callerFrame->push(shortVal);
	unsigned long exc = j_initS(callerFrame);
	if(exc != 0L) return exc;

	return j_toString(callerFrame);
}

/* j_valueOfL
 *
 * This static method transforms a String into a
 * Byte Class
 */

unsigned long JShort::j_valueOfL(Frame *callerFrame) {
	unsigned long str = callerFrame->pop();
	unsigned long newShort = instantiate();

	callerFrame->push(newShort);
	callerFrame->push(str);

	return j_initL(callerFrame);
}

/* j_valueOfLI
 *
 * Same as above, but with additional Parameter
 * for basis
 */

unsigned long JShort::j_valueOfLI(Frame *callerFrame) {
	unsigned long exc = j_parseShortLI(callerFrame);
	if(exc != 0L) return exc;
	unsigned long shortValue = callerFrame->pop();

	callerFrame->push(instantiate());
	callerFrame->push(shortValue);

	return j_initS(callerFrame);
}

//>
/*
 * JJJJJ V   V  OOO  III DDDD
 *     J V   V O   O  I  D   D
 *     J V   V O   O  I  D   D
 * J   J  V V  O   O  I  D   D
 *  JJJ    V    OOO  III DDDD
 */
//<
JVoid::JVoid() {
	JavaStream *myStream = new JavaFileStream("java/lang/Void.class");
	load(myStream);
	delete myStream;
}

JVoid::~JVoid() {
	// Do nothing
}

unsigned long JVoid::instantiate() {
	unsigned long retVal = Java::instantiate();
	ObjectInfo *objInf = globalObjectStack->getObjectInfo(retVal);
	if(objInf) {
//		objInf->addField("<floatValue>", "F");
	}
	return retVal;
}

unsigned long JVoid::runMethod(char *methodName, Frame *callerFrame) {
	if(!(status & JAVA_STATUS_INITIALIZED)) initialize();
#ifdef JDEBUG
	if(debug) {
		Forbid();
		printf("Running JVoid::%s\n", methodName);
		Permit();
	}
#endif
	if(!strcmp(methodName, "<clinit>()V")) return j_clinit(callerFrame);
	return Java::runMethod(methodName, callerFrame);
}

/* j_clinit
 *
 * Initializes the class
 */

unsigned long JVoid::j_clinit(Frame *callerFrame) {
	ObjectInfo *objInf = globalObjectStack->getObjectInfo(classHashRef);
	if(objInf) {
		ObjectField *field = objInf->getField("TYPE");
		if(field) field->setLong(0xFF000000L);
		return 0L;
	}
	else
		return newException("java/lang/ExceptionInInitializerError", callerFrame);
}

//>

