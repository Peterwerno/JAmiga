/*
 * File: others.cpp
 *
 * Implements all classes that the GNU classpath
 * REQUIRES native methods for.
 *
 * Version: 1.0
 * Author: Peter Werno
 */

#include "monitor.h"
#include "java_lang.h"
#include "native/java/lang/others.h"

#include <string.h>
#include <debug.h>
#include <clib/dos_protos.h>
#include <clib/exec_protos.h>

#ifdef DEBUG
#define D(x) x
#else
#define D(x)
#endif

/*
 * JJJJJ TTTTT H   H RRRR  EEEEE  AAA  DDDD
 *     J   T   H   H R   R E     A   A D   D
 *     J   T   HHHHH RRRR  EEE   AAAAA D   D
 * J   J   T   H   H R   R E     A   A D   D
 *  JJJ    T   H   H R   R EEEEE A   A DDDD
 */

JThread::JThread() {
	JavaStream *myStream = new JavaFileStream("java/lang/Thread.class");
	load(myStream);
	delete myStream;
}

JThread::JThread(int noLoad) {
	// This is to override the loading of the THREAD-Class!!!
}

JThread::~JThread() {
	// Do nothing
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
/*	if(!strcmp(methodName, "run()V")) {
		Forbid();
		printf("In RUN method (at least SHOULD be there)\n");
		Permit();
		return 0L;
	}*/

	if(!strcmp(methodName, "currentThread()Ljava/lang/Thread;")) return j_currentThread(callerFrame);
	if(!strcmp(methodName, "yield()V")) return j_yield(callerFrame);
	if(!strcmp(methodName, "sleep(JI)V")) return j_sleepJI(callerFrame);
	if(!strcmp(methodName, "start()V")) return j_start(callerFrame);
	if(!strcmp(methodName, "interrupted()Z")) return j_interrupted(callerFrame);
	if(!strcmp(methodName, "isInterrupted()Z")) return j_isInterrupted(callerFrame);
	if(!strcmp(methodName, "isAlive()Z")) return j_isAlive(callerFrame);
	if(!strcmp(methodName, "countStackFrames()I")) return j_countStackFrames(callerFrame);
	if(!strcmp(methodName, "holdsLock(Ljava/lang/Object;)Z")) return j_holdsLockL(callerFrame);
	if(!strcmp(methodName, "nativeInit(J)V")) return j_nativeInitJ(callerFrame);
	if(!strcmp(methodName, "nativeStop(Ljava/lang/Throwable;)V")) return j_nativeStopL(callerFrame);
	if(!strcmp(methodName, "nativeInterrupt()V")) return j_nativeInterrupt(callerFrame);
	if(!strcmp(methodName, "nativeSuspend()V")) return j_nativeSuspend(callerFrame);
	if(!strcmp(methodName, "nativeResume()V")) return j_nativeResume(callerFrame);
	if(!strcmp(methodName, "nativeSetPriority(I)V")) return j_nativeSetPriorityI(callerFrame);
	return Java::runMethod(methodName, callerFrame);
}

unsigned long JThread::j_currentThread(Frame *callerFrame) {
	callerFrame->push(callerFrame->getThreadHash());
	return 0L;
}

unsigned long JThread::j_yield(Frame *callerFrame) {
	// Do nothing !!!!
	return 0L;
}

unsigned long JThread::j_sleepJI(Frame *callerFrame) {
	// COME BACK !!!! to implement nanoseconds
	unsigned long nanos = callerFrame->pop();
	unsigned long loVal = callerFrame->pop();
	unsigned long hiVal = callerFrame->pop();
	ObjectInfo *thrObj = globalObjectStack->getObjectInfo(callerFrame->getThreadHash());
	if(!thrObj) return newException("java/lang/NullPointerException", callerFrame);
	ObjectField *field = thrObj->getField("<interrupted>");

	if(hiVal == 0L) {
		for(int i=0; i<(loVal/20L); i++) {
			if(field) if(field->getLong() != 0L) return newException("java/lang/InterruptedException", callerFrame);
			Delay(1);
		}
	}

	return 0L;
}

unsigned long JThread::j_start(Frame *callerFrame) {
	unsigned long me = callerFrame->pop();
	ObjectInfo *objInf = globalObjectStack->getObjectInfo(me);
	if(!objInf) return newException("java/lang/NullPointerException", callerFrame);
	Java *objCl = objInf->getClassHandler();
	if(!objCl) return newException("java/lang/NullPointerException", callerFrame);

	void *result = sendMessage(MESSAGE_TYPE_NEWTHREAD, me, NULL);
	return 0L;

//	callerFrame->push(me);	// COME BACK !!!!
//	return objCl->runMethod("run()V", callerFrame);
}

unsigned long JThread::j_interrupted(Frame *callerFrame) {
	ObjectInfo *objInf = globalObjectStack->getObjectInfo(callerFrame->getThreadHash());
	if(!objInf) return newException("java/lang/NullPointerException", callerFrame);
	ObjectField *field = objInf->getField("<interrupted>");
	if(field)
		callerFrame->push(field->getLong());
	else
		callerFrame->push(0L);
	return 0L;
}

unsigned long JThread::j_isInterrupted(Frame *callerFrame) {
	unsigned long me = callerFrame->pop();
	ObjectInfo *objInf = globalObjectStack->getObjectInfo(me);
	if(!objInf) return newException("java/lang/NullPointerException", callerFrame);
	ObjectField *field = objInf->getField("<interrupted>");
	if(field)
		callerFrame->push(field->getLong());
	else
		callerFrame->push(0L);
	return 0L;
}

unsigned long JThread::j_isAlive(Frame *callerFrame) {
	unsigned long me = callerFrame->pop();
	ObjectInfo *objInf = globalObjectStack->getObjectInfo(me);
	if(!objInf) return newException("java/lang/NullPointerException", callerFrame);
	ObjectField *field = objInf->getField("<alive>");
	if(field)
		callerFrame->push(field->getLong());
	else
		callerFrame->push(0L);
	return 0L;
}

unsigned long JThread::j_countStackFrames(Frame *callerFrame) {
	unsigned long me = callerFrame->pop();
	callerFrame->push(1L);	// COME BACK !!!!
	return 0L;
}

unsigned long JThread::j_holdsLockL(Frame *callerFrame) {
	unsigned long objRef = callerFrame->pop();
	callerFrame->push(0L);	// COME BACK !!!!
	return 0L;
}

unsigned long JThread::j_nativeInitJ(Frame *callerFrame) {
	unsigned long sizeLo = callerFrame->pop();
	unsigned long sizeHi = callerFrame->pop();
	unsigned long me = callerFrame->pop();
	ObjectInfo *objInf = globalObjectStack->getObjectInfo(me);
	if(!objInf) return newException("java/lang/NullPointerException", callerFrame);
	objInf->addField("<alive>", "Z");
	objInf->addField("<interrupted>", "Z");
	return 0L;
}

unsigned long JThread::j_nativeStopL(Frame *callerFrame) {
	unsigned long excRef = callerFrame->pop();
	unsigned long me = callerFrame->pop();
	return 0L;	// COME BACK !!!!
}

unsigned long JThread::j_nativeInterrupt(Frame *callerFrame) {
	unsigned long me = callerFrame->pop();
	ObjectInfo *objInf = globalObjectStack->getObjectInfo(me);
	if(!objInf) return newException("java/lang/NullPointerException", callerFrame);
	ObjectField *field = objInf->getField("<interrupted>");
	if(!field) return newException("java/lang/NullPointerException", callerFrame);
	field->setLong(1L);
	return 0L;
}

unsigned long JThread::j_nativeSuspend(Frame *callerFrame) {
	unsigned long me = callerFrame->pop();
	return 0L;	// COME BACK !!!!
}

unsigned long JThread::j_nativeResume(Frame *callerFrame) {
	unsigned long me = callerFrame->pop();
	return 0L;	// COME BACK !!!!
}

unsigned long JThread::j_nativeSetPriorityI(Frame *callerFrame) {
	unsigned long pri = callerFrame->pop();
	unsigned long me  = callerFrame->pop();
	return 0L;	// COME BACK !!!!
}


/*
 * JJJJJ  CCCC L     L      AAA   SSSS  SSSS L      OOO   AAA  DDDD  EEEEE RRRR
 *     J C     L     L     A   A S     S     L     O   O A   A D   D E     R   R
 *     J C     L     L     AAAAA  SSS   SSS  L     O   O AAAAA D   D EEE   RRRR
 * J   J C     L     L     A   A     S     S L     O   O A   A D   D E     R   R
 *  JJJ   CCCC LLLLL LLLLL A   A SSSS  SSSS  LLLLL  OOO  A   A DDDD  EEEEE R   R
 */

JClassLoader::JClassLoader() {
	JavaStream *myStream = new JavaFileStream("java/lang/ClassLoader.class");
	load(myStream);
	delete myStream;
}

JClassLoader::~JClassLoader() {
	// Do nothing
}

unsigned long JClassLoader::runMethod(char *methodName, Frame *callerFrame) {
	if(!(status & JAVA_STATUS_INITIALIZED)) initialize();
#ifdef JDEBUG
	if(debug) {
		Forbid();
		printf("Running JClassLoader::%s\n", methodName);
		Permit();
	}
#endif
	if(!strcmp(methodName, "getSystemClassLoader()Ljava/lang/ClassLoader;")) return j_getSystemClassLoader(callerFrame);
	return Java::runMethod(methodName, callerFrame);
}

unsigned long JClassLoader::j_getSystemClassLoader(Frame *callerFrame) {
	callerFrame->push(0xFF000000L); // COME BACK !!!!
	return 0L;
}

/*
 * JJJJJ  CCCC L      AAA   SSSS  SSSS
 *     J C     L     A   A S     S
 *     J C     L     AAAAA  SSS   SSS
 * J   J C     L     A   A     S     S
 *  JJJ   CCCC LLLLL A   A SSSS  SSSS
 */

JClass::JClass() {
	JavaStream *myStream = new JavaFileStream("java/lang/ClassLoader.class");
	load(myStream);
	delete myStream;
}

JClass::~JClass() {
	// Do nothing
}


unsigned long JClass::runMethod(char *methodName, Frame *callerFrame) {
	if(!(status & JAVA_STATUS_INITIALIZED)) initialize();
#ifdef JDEBUG
//	if(debug) {
		D( kprintf("Running JClass::%s\n", methodName) );
//	}
#endif
	if(!strcmp(methodName, "forName(Ljava/lang/String;)Ljava/lang/Class;")) return j_forNameL(callerFrame);
	if(!strcmp(methodName, "isInstance(Ljava/lang/Object;)Z")) return j_isInstanceL(callerFrame);
	if(!strcmp(methodName, "isAssignableFrom(Ljava/lang/Class;)Z")) return j_isAssignableFromL(callerFrame);
	if(!strcmp(methodName, "isInterface()Z")) return j_isInterface(callerFrame);
	if(!strcmp(methodName, "isPrimitive()Z")) return j_isPrimitive(callerFrame);
	if(!strcmp(methodName, "getName()Ljava/lang/String;")) return j_getName(callerFrame);
	if(!strcmp(methodName, "getSuperclass()Ljava/lang/Class;")) return j_getSuperclass(callerFrame);
	if(!strcmp(methodName, "getInterfaces()[Ljava/lang/Class;")) return j_getInterfaces(callerFrame);
	if(!strcmp(methodName, "getModifierts()I")) return j_getModifiers(callerFrame);
	if(!strcmp(methodName, "getDeclaringClass()Ljava/lang/Class;")) return j_getDeclaringClass(callerFrame);
	if(!strcmp(methodName, "getClasses()[Ljava/lang/Class;")) return j_getClasses(callerFrame);
	if(!strcmp(methodName, "getFields()[Ljava/lang/reflect/Field;")) return j_getFields(callerFrame);
	if(!strcmp(methodName, "getMethods()[Ljava/lang/reflect/Method;")) return j_getMethods(callerFrame);
	if(!strcmp(methodName, "getConstructors()[Ljava/lang/reflect/Constructor;")) return j_getConstructors(callerFrame);
	if(!strcmp(methodName, "getField(Ljava/lang/String;)Ljava/lang/Field;")) return j_getFieldL(callerFrame);
	if(!strcmp(methodName, "getMethod(Ljava/lang/String;[Ljava/lang/Class;)Ljava/lang/Method;")) return j_getMethodLAL(callerFrame);
	if(!strcmp(methodName, "getConstructor([Ljava/lang/Class;)Ljava/lang/Constructor;")) return j_getConstructorAL(callerFrame);
	if(!strcmp(methodName, "getDeclaredClasses()[Ljava/lang/Class;")) return j_getDeclaredClasses(callerFrame);
	if(!strcmp(methodName, "getDeclaredFields()[Ljava/lang/reflect/Field;")) return j_getDeclaredFields(callerFrame);
	if(!strcmp(methodName, "getDeclaredMethods()[Ljava/lang/reflect/Method;")) return j_getDeclaredMethods(callerFrame);
	if(!strcmp(methodName, "getDeclaredConstructors()[Ljava/lang/reflect/Constructor;")) return j_getDeclaredConstructors(callerFrame);
	if(!strcmp(methodName, "getDeclaredField(Ljava/lang/String;)Ljava/lang/reflect/Field;")) return j_getDeclaredFieldL(callerFrame);
	if(!strcmp(methodName, "getDeclaredMethod(Ljava/lang/String;[Ljava/lang/Class;)Ljava/lang/reflect/Method;")) return j_getDeclaredMethodLAL(callerFrame);
	if(!strcmp(methodName, "getDeclaredConstructor([Ljava/lang/Class;)Ljava/lang/Constructor;")) return j_getDeclaredConstructorAL(callerFrame);
	if(!strcmp(methodName, "getClassLoader0()Ljava/lang/ClassLoader;")) return j_getClassLoader0(callerFrame);
	return Java::runMethod(methodName, callerFrame);
}

/* j_forNameL
 *
 * Loads a Class with the given name.
 */

unsigned long JClass::j_forNameL(Frame *callerFrame) {
	unsigned long clName = callerFrame->pop();
	ObjectInfo *objInf = globalObjectStack->getObjectInfo(clName);
	if(!objInf) return newException("java/lang/NullPointerException", callerFrame);
	ObjectField *field = objInf->getField("<length>");
	if(!field) return newException("java/lang/NullPointerException", callerFrame);
	unsigned long strLen = field->getLong();
	field = objInf->getField("<content>");
	unsigned short *content = (unsigned short *)field->getGeneric();

	// Transfer Class-name into C-String!
	char *buffer = new char[strLen+7];
	char *cString = NULL;

	for(int i=0; i<strLen; i++) {
		buffer[i] = content[i];
	}
	buffer[strLen] = 0;

	if(*buffer == '[') {
		cString = new char[strLen+7];
		char *count = buffer;
		char *dest = cString;
		while(*count && (*count == '[')) count++;
		if(*count == 'L') {
			count++;
			while(*count && (*count != ';')) *dest++ = *count++;
			*dest = 0;
		}
		// COME BACK !!!! Array of primititves


	}
	else {
		cString = buffer;
	}

	// Replace all .s with $
	char *help = cString;
	while(*help) {
		if(*help=='.') *help = '$';
		help++;
	}
	help=cString;
	strcat(cString, ".class");

	// Now try ...
	D( kprintf("Trying ... %s ...\n", cString) );
	JavaFileStream *myStream = new JavaFileStream(cString);
	while(!myStream->exists()) {
		delete myStream;
		myStream = NULL;

		if(help = strchr(help, '$')) *help = '/';
		else break;

		D( kprintf("Trying ... %s ...\n", cString) );
		myStream = new JavaFileStream(cString);
		if(!myStream) break;
	}
	if(myStream) {
		delete(myStream);
		cString[strlen(cString)-6] = '\0';
		Java *clInf = globalClassStack->getClass(cString);
		delete[] cString;
		callerFrame->push(clInf->getClassObject());
		return 0L;
	}
	else
		return newException("java/lang/NoClassDefFoundError", callerFrame);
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

	D( kprintf("NATIVE NOT CODED: JClass::getClasses\n") );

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

	D( kprintf("NATIVE NOT CODED: JClass::getConstructorAL\n") );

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

	D( kprintf("NATIVE NOT CODED: JClass::getConstructors\n") );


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

	D( kprintf("NATIVE NOT CODED: JClass::getDeclaredClasses\n") );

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

	D( kprintf("NATIVE NOT CODED: JClass::getDeclaredConstructorAL\n") );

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

	D( kprintf("NATIVE NOT CODED: JClass::getDeclaredConstructors\n") );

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

	D( kprintf("NATIVE NOT CODED: JClass::getDeclaredFieldL\n") );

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

	D( kprintf("NATIVE NOT CODED: JClass::getDeclaredFields\n") );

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
	ObjectInfo *objInf = globalObjectStack->getObjectInfo(me);
	if(!objInf) return newException("java/lang/NullPointerException", callerFrame);
	ObjectField *field = objInf->getField("<classname>");
	if(!field) return newException("java/lang/NullPointerException", callerFrame);

	JString *stringClass = (JString *)globalClassStack->getClass("java/lang/String");

	unsigned long strRef = stringClass->instantiate();
	stringClass->initStringFromCString(strRef, field->getGeneric());

	callerFrame->push(strRef);
	callerFrame->push('/');
	callerFrame->push('.');
	strRef =  stringClass->runMethod("replace(CC)Ljava/lang/String;", callerFrame);
	if(strRef != 0L) return strRef;

	callerFrame->push('$');
	callerFrame->push('.');
	return stringClass->runMethod("replace(CC)Ljava/lang/String;", callerFrame);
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

unsigned long JClass::j_getClassLoader0(Frame *callerFrame) {
	callerFrame->push(0xFF000000L);
	return 0L;
}

unsigned long JClass::j_isInstanceL(Frame *callerFrame) {
	callerFrame->push(0L);
	return 0L;
}