/*
 * File: reflect.cpp
 *
 * Native implementations of methods/classes in
 * the java.lang.reflect - package.
 *
 * Version: 1.0
 * Author: Peter Werno
 */

#include "reflect.h"
#include "JavaStream.h"

#include <string.h>
#include <debug.h>
#include <clib/exec_protos.h>

#ifdef DEBUG
#define D(x) x
#else
#define D(x)
#endif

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
		D( kprintf("Running JArray::%s\n", methodName) );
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

/* j_createObjectArrayLI
 *
 * Required by GNU classpath.
 */

unsigned long JArray::j_createObjectArrayLI(Frame *callerFrame) {
	unsigned long dim = callerFrame->pop();
	unsigned long clRef = callerFrame->pop();
	ObjectInfo *clInf = globalObjectStack->getObjectInfo(clRef);
	if(!clInf) return newException("java/lang/NullPointerException", callerFrame);
	ObjectField *field = clInf->getField("<classname>");
	if(!field) return newException("java/lang/VirtualMachineError", callerFrame);

	unsigned long arrRef = aCreate(field->getGeneric(), dim);
	callerFrame->push(arrRef);
	return 0L;
}
//>
/*
 * JJJJJ PPPP  RRRR   OOO  X   X Y   Y
 *     J P   P R   R O   O  X X  Y   Y
 *     J PPPP  RRRR  O   O   X    YYY
 * J   J P     R   R O   O  X X    Y
 *  JJJ  P     R   R  OOO  X   X   Y
 */
//<

JProxy::JProxy() {
	JavaStream *myStream = new JavaFileStream("java/lang/reflect/Proxy.class");
	load(myStream);
	delete myStream;
}

JProxy::~JProxy() {
	// Do nothing
}

unsigned long JProxy::runMethod(char *methodName, Frame *callerFrame) {
	if(!(status & JAVA_STATUS_INITIALIZED)) initialize();
#ifdef JDEBUG
	if(debug) {
		D( kprintf("Running JProxy::%s\n", methodName) );
	}
#endif

	if(!strcmp(methodName, "getProxyClass0(Ljava/lang/ClassLoader;[Ljava/lang/Class;)Ljava/lang/Class;")) return j_getProxyClass0LAL(callerFrame);
	if(!strcmp(methodName, "getProxyData0(Ljava/lang/ClassLoader;[Ljava/lang/Class;)Ljava/lang/reflect/Proxy$ProxyData;")) return j_getProxyData0LAL(callerFrame);
	if(!strcmp(methodName, "generateProxyClass0(Ljava/lang/ClassLoader;Ljava/lang/reflect/Proxy$ProxyData;)Ljava/lang/Class;")) return j_generateProxyClass0LL(callerFrame);
	return Java::runMethod(methodName, callerFrame);
}

unsigned long JProxy::j_getProxyClass0LAL(Frame *callerFrame) {
	// COME BACK !!!!
	unsigned long arrRef = callerFrame->pop();
	unsigned long loader = callerFrame->pop();

	callerFrame->push(0xFF000000L);
	return 0L;
}

unsigned long JProxy::j_getProxyData0LAL(Frame *callerFrame) {
	// COME BACK !!!!
	unsigned long arrRef = callerFrame->pop();
	unsigned long loader = callerFrame->pop();

	callerFrame->push(0xFF000000L);
	return 0L;
}

unsigned long JProxy::j_generateProxyClass0LL(Frame *callerFrame) {
	// COME BACK !!!!
	unsigned long prxRef = callerFrame->pop();
	unsigned long loader = callerFrame->pop();

	callerFrame->push(0xFF000000L);
	return 0L;
}

//>
/*
 * JJJJJ  CCCC  OOO  N   N  SSSS TTTTT RRRR  U   U  CCCC TTTTT  OOO  RRRR
 *     J C     O   O NN  N S       T   R   R U   U C       T   O   O R   R
 *     J C     O   O N N N  SSS    T   RRRR  U   U C       T   O   O RRRR
 * J   J C     O   O N  NN     S   T   R   R U   U C       T   O   O R   R
 *  JJJ   CCCC  OOO  N   N SSSS    T   R   R  UUU   CCCC   T    OOO  R   R
 */
//<

JConstructor::JConstructor() {
	JavaStream *myStream = new JavaFileStream("java/lang/reflect/Constructor.class");
	load(myStream);
	delete myStream;
}

JConstructor::~JConstructor() {
	// Do nothing
}

unsigned long JConstructor::runMethod(char *methodName, Frame *callerFrame) {
	if(!(status & JAVA_STATUS_INITIALIZED)) initialize();
#ifdef JDEBUG
	if(debug) {
		D( kprintf("Running JConstructor::%s\n", methodName) );
	}
#endif

	if(!strcmp(methodName, "getModifiers()I")) return j_getModifiers(callerFrame);
	if(!strcmp(methodName, "constructNative([Ljava/lang/Object;Ljava/lang/Class;I)Ljava/lang/Object;")) return j_constructNativeALLI(callerFrame);
	return Java::runMethod(methodName, callerFrame);
}

unsigned long JConstructor::j_getModifiers(Frame *callerFrame) {
	// COME BACK !!!!
	unsigned long me = callerFrame->pop();

	callerFrame->push(0L);
	return 0L;
}

unsigned long JConstructor::j_constructNativeALLI(Frame *callerFrame) {
	unsigned long slot  = callerFrame->pop();
	unsigned long clRef = callerFrame->pop();
	unsigned long arrRef= callerFrame->pop();
	unsigned long me    = callerFrame->pop();

	//COME BACK !!!!
	callerFrame->push(0xFF000000L);
	return 0L;
}
//>
/*
 * JJJJJ FFFFF III EEEEE L     DDDD
 *     J F      I  E     L     D   D
 *     J FFF    I  EEE   L     D   D
 * J   J F      I  E     L     D   D
 *  JJJ  F     III EEEEE LLLLL DDDD
 */
//<

JField::JField() {
	JavaStream *myStream = new JavaFileStream("java/lang/reflect/Field.class");
	load(myStream);
	delete myStream;
}

JField::~JField() {
	// Do nothing !!!!
}

unsigned long JField::runMethod(char *methodName, Frame *callerFrame) {
	if(!(status & JAVA_STATUS_INITIALIZED)) initialize();
#ifdef JDEBUG
	if(debug) {
		D( kprintf("Running JConstructor::%s\n", methodName) );
	}
#endif

	if(!strcmp(methodName, "getModifiers()I")) return j_getModifiers(callerFrame);
	if(!strcmp(methodName, "getType()Ljava/lang/Class;")) return j_getType(callerFrame);
	if(!strcmp(methodName, "get(Ljava/lang/Object;)Ljava/lang/Object;")) return j_getL(callerFrame);
	if(!strcmp(methodName, "getBoolean(Ljava/lang/Object;)Z")) return j_getBooleanL(callerFrame);
	if(!strcmp(methodName, "getByte(Ljava/lang/Object;)B")) return j_getByteL(callerFrame);
	if(!strcmp(methodName, "getChar(Ljava/lang/Object;)C")) return j_getCharL(callerFrame);
	if(!strcmp(methodName, "getShort(Ljava/lang/Object;)S")) return j_getShortL(callerFrame);
	if(!strcmp(methodName, "getInt(Ljava/lang/Object;)I")) return j_getIntL(callerFrame);
	if(!strcmp(methodName, "getLong(Ljava/lang/Object;)J")) return j_getLongL(callerFrame);
	if(!strcmp(methodName, "getFloat(Ljava/lang/Object;)F")) return j_getFloatL(callerFrame);
	if(!strcmp(methodName, "getDouble(Ljava/lang/Object;)D")) return j_getDoubleL(callerFrame);
	if(!strcmp(methodName, "set(Ljava/lang/Object;Ljava/lang/Object;)V")) return j_setLL(callerFrame);
	if(!strcmp(methodName, "setBoolean(Ljava/lang/Object;Z)V")) return j_setBooleanLZ(callerFrame);
	if(!strcmp(methodName, "setByte(Ljava/lang/Object;B)V")) return j_setByteLB(callerFrame);
	if(!strcmp(methodName, "setChar(Ljava/lang/Object;C)V")) return j_setCharLC(callerFrame);
	if(!strcmp(methodName, "setShort(Ljava/lang/Object;S)V")) return j_setShortLS(callerFrame);
	if(!strcmp(methodName, "setInt(Ljava/lang/Object;I)V")) return j_setIntLI(callerFrame);
	if(!strcmp(methodName, "setLong(Ljava/lang/Object;J)V")) return j_setLongLJ(callerFrame);
	if(!strcmp(methodName, "setFloat(Ljava/lang/Object;F)V")) return j_setFloatLF(callerFrame);
	if(!strcmp(methodName, "setDouble(Ljava/lang/Object;D)V")) return j_setDoubleLD(callerFrame);
	return Java::runMethod(methodName, callerFrame);
}

unsigned long JField::j_getModifiers(Frame *callerFrame) {
	unsigned long me = callerFrame->pop();

	callerFrame->push(0L);	// COME BACK !!!!
	return 0L;
}

unsigned long JField::j_getType(Frame *callerFrame) {
	unsigned long me = callerFrame->pop();

	callerFrame->push(0xFF000000L);	// COME BACK !!!!
	return 0L;
}

unsigned long JField::j_getL(Frame *callerFrame) {
	unsigned long objRef = callerFrame->pop();
	unsigned long me = callerFrame->pop();

	callerFrame->push(0xFF000000L);	// COME BACK !!!!
	return 0L;
}

unsigned long JField::j_getBooleanL(Frame *callerFrame) {
	unsigned long objRef = callerFrame->pop();
	unsigned long me = callerFrame->pop();

	callerFrame->push(0L);	// COME BACK !!!!
	return 0L;
}

unsigned long JField::j_getByteL(Frame *callerFrame) {
	unsigned long objRef = callerFrame->pop();
	unsigned long me = callerFrame->pop();

	callerFrame->push(0L);	// COME BACK !!!!
	return 0L;
}

unsigned long JField::j_getCharL(Frame *callerFrame) {
	unsigned long objRef = callerFrame->pop();
	unsigned long me = callerFrame->pop();

	callerFrame->push(0L);	// COME BACK !!!!
	return 0L;
}

unsigned long JField::j_getShortL(Frame *callerFrame) {
	unsigned long objRef = callerFrame->pop();
	unsigned long me = callerFrame->pop();

	callerFrame->push(0L);	// COME BACK !!!!
	return 0L;
}

unsigned long JField::j_getIntL(Frame *callerFrame) {
	unsigned long objRef = callerFrame->pop();
	unsigned long me = callerFrame->pop();

	callerFrame->push(0L);	// COME BACK !!!!
	return 0L;
}

unsigned long JField::j_getLongL(Frame *callerFrame) {
	unsigned long objRef = callerFrame->pop();
	unsigned long me = callerFrame->pop();

	callerFrame->push(0L);	// COME BACK !!!!
	callerFrame->push(0L);
	return 0L;
}

unsigned long JField::j_getFloatL(Frame *callerFrame) {
	unsigned long objRef = callerFrame->pop();
	unsigned long me = callerFrame->pop();

	callerFrame->push(0L);	// COME BACK !!!!
	return 0L;
}

unsigned long JField::j_getDoubleL(Frame *callerFrame) {
	unsigned long objRef = callerFrame->pop();
	unsigned long me = callerFrame->pop();

	callerFrame->push(0L);	// COME BACK !!!!
	callerFrame->push(0L);
	return 0L;
}

unsigned long JField::j_setLL(Frame *callerFrame) {
	unsigned long value  = callerFrame->pop();
	unsigned long objRef = callerFrame->pop();
	unsigned long me = callerFrame->pop();
	// COME BACK !!!!
	return 0L;
}

unsigned long JField::j_setBooleanLZ(Frame *callerFrame) {
	unsigned long value  = callerFrame->pop();
	unsigned long objRef = callerFrame->pop();
	unsigned long me = callerFrame->pop();
	// COME BACK !!!!
	return 0L;
}

unsigned long JField::j_setByteLB(Frame *callerFrame) {
	unsigned long value  = callerFrame->pop();
	unsigned long objRef = callerFrame->pop();
	unsigned long me = callerFrame->pop();
	// COME BACK !!!!
	return 0L;
}

unsigned long JField::j_setCharLC(Frame *callerFrame) {
	unsigned long value  = callerFrame->pop();
	unsigned long objRef = callerFrame->pop();
	unsigned long me = callerFrame->pop();
	// COME BACK !!!!
	return 0L;
}

unsigned long JField::j_setShortLS(Frame *callerFrame) {
	unsigned long value  = callerFrame->pop();
	unsigned long objRef = callerFrame->pop();
	unsigned long me = callerFrame->pop();
	// COME BACK !!!!
	return 0L;
}

unsigned long JField::j_setIntLI(Frame *callerFrame) {
	unsigned long value  = callerFrame->pop();
	unsigned long objRef = callerFrame->pop();
	unsigned long me = callerFrame->pop();
	// COME BACK !!!!
	return 0L;
}

unsigned long JField::j_setLongLJ(Frame *callerFrame) {
	unsigned long valLo  = callerFrame->pop();
	unsigned long valHi  = callerFrame->pop();
	unsigned long objRef = callerFrame->pop();
	unsigned long me = callerFrame->pop();
	// COME BACK !!!!
	return 0L;
}

unsigned long JField::j_setFloatLF(Frame *callerFrame) {
	unsigned long value  = callerFrame->pop();
	unsigned long objRef = callerFrame->pop();
	unsigned long me = callerFrame->pop();
	// COME BACK !!!!
	return 0L;
}

unsigned long JField::j_setDoubleLD(Frame *callerFrame) {
	unsigned long valLo  = callerFrame->pop();
	unsigned long valHi  = callerFrame->pop();
	unsigned long objRef = callerFrame->pop();
	unsigned long me = callerFrame->pop();
	// COME BACK !!!!
	return 0L;
}

//>
/*
 * JJJJJ M   M EEEEE TTTTT H   H  OOO  DDDD
 *     J MM MM E       T   H   H O   O D   D
 *     J M M M EEE     T   HHHHH O   O D   D
 * J   J M   M E       T   H   H O   O D   D
 *  JJJ  M   M EEEEE   T   H   H  OOO  DDDD
 */
//<

JMethod::JMethod() {
	JavaStream *myStream = new JavaFileStream("java/lang/reflect/Method.class");
	load(myStream);
	delete myStream;
}

JMethod::~JMethod() {
	// Do nothing !!!!
}

unsigned long JMethod::runMethod(char *methodName, Frame *callerFrame) {
	if(!(status & JAVA_STATUS_INITIALIZED)) initialize();
#ifdef JDEBUG
	if(debug) {
		D( kprintf("Running JConstructor::%s\n", methodName) );
	}
#endif

	if(!strcmp(methodName, "getModifiers()I")) return j_getModifiers(callerFrame);
	if(!strcmp(methodName, "getReturnType()Ljava/lang/Class;")) return j_getReturnType(callerFrame);
	if(!strcmp(methodName, "getParameterTypes()[Ljava/lang/Class;")) return j_getParameterTypes(callerFrame);
	if(!strcmp(methodName, "getExceptionTypes()[Ljava/lang/Class;")) return j_getExceptionTypes(callerFrame);
	if(!strcmp(methodName, "invokeNative(Ljava/lang/Object;[Ljava/lang/Object;Ljava/lang/Class;I)Ljava/lang/Object;")) return j_invokeNativeLALLI(callerFrame);
	return Java::runMethod(methodName, callerFrame);
}

unsigned long JMethod::j_getModifiers(Frame *callerFrame) {
	unsigned long me = callerFrame->pop();

	callerFrame->push(0L);	// COME BACK !!!!
	return 0L;
}

unsigned long JMethod::j_getReturnType(Frame *callerFrame) {
	unsigned long me = callerFrame->pop();

	callerFrame->push(0xFF000000L);	// COME BACK !!!!
	return 0L;
}

unsigned long JMethod::j_getParameterTypes(Frame *callerFrame) {
	unsigned long me = callerFrame->pop();

	callerFrame->push(0xFF000000L);	// COME BACK !!!!
	return 0L;
}

unsigned long JMethod::j_getExceptionTypes(Frame *callerFrame) {
	unsigned long me = callerFrame->pop();

	callerFrame->push(0xFF000000L);	// COME BACK !!!!
	return 0L;
}

unsigned long JMethod::j_invokeNativeLALLI(Frame *callerFrame) {
	unsigned long slot   = callerFrame->pop();
	unsigned long decRef = callerFrame->pop();
	unsigned long argArr = callerFrame->pop();
	unsigned long objRef = callerFrame->pop();
	unsigned long me     = callerFrame->pop();

	callerFrame->push(0xFF000000L);	// COME BACK !!!!

	return 0L;
}

//>