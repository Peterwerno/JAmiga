/*
 *  reflect.cpp
 *  JAmiga
 *
 *  Created by Peter Werno on Sat Nov 01 2003.
 *  Copyright (c) 2003 __MyCompanyName__. All rights reserved.
 *
 */

#include "reflect.h"
#include "JavaStream.h"
#include "StringRepository.h"

#include <string.h>
#ifdef __AMIGA__
//#include <debug.h>
#include <proto/exec.h>
//#include <clib/exec_protos.h>

#ifdef DEBUG
#define D(x) x
#else
#define D(x)
#endif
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

        ref_clinit = globalStringRepository->addString("<clinit>()V");

        refDim = globalStringRepository->addString("<dim>");
        refSize = globalStringRepository->addString("<size>");
        refType = globalStringRepository->addString("<type>");
        refContent = globalStringRepository->addString("<content>");

        status |= JAVA_STATUS_INITIALIZED;
}

JArray::~JArray() {

}

unsigned long JArray::runMethod(int methodNum, Frame *callerFrame) {
    if(!(status & JAVA_STATUS_INITIALIZED)) initialize();
#ifdef JDEBUG
    if(debug) {
        D( kprintf("Running JArray::%s\n", methodName) );
    }
#endif
    if(methodNum == ref_clinit) return j_clinit(callerFrame);
    return Java::runMethod(methodNum, callerFrame);
}

unsigned long JArray::create(int type, unsigned long size) {
    unsigned long retVal = instantiate();

    if(retVal != JAVA_NULL) {
        ObjectInfo *objInf = globalObjectStack->getObjectInfo(retVal);
        if(objInf) {
            objInf->addField(refDim, "G");
            objInf->addField(refSize, "G");
            objInf->addField(refType, "G");
            objInf->addField(refContent, "G");

            ObjectField *field = objInf->getField(refType);
            if(field) field->setLong(type);
            field = objInf->getField(refSize);
            if(field) field->setLong(size);
            field = objInf->getField(refDim);
            if(field) field->setLong(1L);
            field = objInf->getField(refContent);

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
            if(field)
                field->setGeneric((char *)myPtr);
            else if(myPtr)
                delete[] myPtr;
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

    if(retVal != JAVA_NULL) {
        ObjectInfo *objInf = globalObjectStack->getObjectInfo(retVal);
        if(objInf) {
            ObjectField *field = objInf->addField(globalStringRepository->addString("<class>"), "G");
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

        if(retVal != JAVA_NULL) {
            ObjectInfo *objInf = globalObjectStack->getObjectInfo(retVal);
            if(objInf) {
                signed long size = dimensionsFrame->peek(dimensions-1);
                objInf->addField(refDim, "G");
                objInf->addField(refSize, "G");
                objInf->addField(refType, "G");
                objInf->addField(refContent, "G");

                ObjectField *field = objInf->getField(refType);
                if(field) field->setLong(JAVA_ARRAY_REF);
                field = objInf->getField(refSize);
                if(field) field->setLong(size);
                field = objInf->getField(refDim);
                if(field) field->setLong(dimensions);
                field = objInf->getField(refType);
                if(field) field->setLong(JAVA_ARRAY_REF);
                field = objInf->getField(refContent);

                unsigned long *myPtr = new unsigned long[size];
                if(myPtr) {
                    if(field) {
                        field->setGeneric((char *)myPtr);

                        // Recursively Fill Array ...
                        for(signed long i=0; i<size; i++) {
                            myPtr[i] = multiCreate(className+1, dimensions-1, dimensionsFrame);
                        }
                    }
                    else
                        delete[] myPtr;
                }
                else return JAVA_NULL;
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

    return JAVA_NULL;
}

/* checkCast
 *
 * Overwrites the checkCast method of general Java classes, as
 * Arrays are different!
 */

int JArray::checkCast(char *className) {
    // COME BACK !!!!
    return 1;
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
    ObjectField *field = clInf->getField(globalStringRepository->addString("<classname>"));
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

    ref_getProxyClass0LAL = globalStringRepository->addString("getProxyClass0(Ljava/lang/ClassLoader;[Ljava/lang/Class;)Ljava/lang/Class;");
    ref_getProxyData0LAL = globalStringRepository->addString("getProxyData0(Ljava/lang/ClassLoader;[Ljava/lang/Class;)Ljava/lang/reflect/Proxy$ProxyData;");
    ref_generateProxyClass0LL = globalStringRepository->addString("generateProxyClass0(Ljava/lang/ClassLoader;Ljava/lang/reflect/Proxy$ProxyData;)Ljava/lang/Class;");
}

JProxy::~JProxy() {
    // Do nothing
}

unsigned long JProxy::runMethod(int methodNum, Frame *callerFrame) {
    if(!(status & JAVA_STATUS_INITIALIZED)) initialize();
#ifdef JDEBUG
    if(debug) {
        D( kprintf("Running JProxy::%s\n", methodName) );
    }
#endif

    if(methodNum == ref_getProxyClass0LAL) return j_getProxyClass0LAL(callerFrame);
    if(methodNum == ref_getProxyData0LAL) return j_getProxyData0LAL(callerFrame);
    if(methodNum == ref_generateProxyClass0LL) return j_generateProxyClass0LL(callerFrame);
    return Java::runMethod(methodNum, callerFrame);
}

unsigned long JProxy::j_getProxyClass0LAL(Frame *callerFrame) {
    // COME BACK !!!!
    /*unsigned long arrRef =*/ callerFrame->pop();
    /*unsigned long loader =*/ callerFrame->pop();

    callerFrame->push(JAVA_NULL);
    return 0L;
}

unsigned long JProxy::j_getProxyData0LAL(Frame *callerFrame) {
    // COME BACK !!!!
    /*unsigned long arrRef =*/ callerFrame->pop();
    /*unsigned long loader =*/ callerFrame->pop();

    callerFrame->push(JAVA_NULL);
    return 0L;
}

unsigned long JProxy::j_generateProxyClass0LL(Frame *callerFrame) {
    // COME BACK !!!!
    /*unsigned long prxRef =*/ callerFrame->pop();
    /*unsigned long loader =*/ callerFrame->pop();

    callerFrame->push(JAVA_NULL);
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

    ref_getModifiers = globalStringRepository->addString("getModifiers()I");
    ref_getType = globalStringRepository->addString("getType()Ljava/lang/Class;");
    ref_getL = globalStringRepository->addString("get(Ljava/lang/Object;)Ljava/lang/Object;");
    ref_getBooleanL = globalStringRepository->addString("getBoolean(Ljava/lang/Object;)Z");
    ref_getByteL = globalStringRepository->addString("getByte(Ljava/lang/Object;)B");
    ref_getCharL = globalStringRepository->addString("getChar(Ljava/lang/Object;)C");
    ref_getShortL = globalStringRepository->addString("getShort(Ljava/lang/Object;)S");
    ref_getIntL = globalStringRepository->addString("getInt(Ljava/lang/Object;)I");
    ref_getLongL = globalStringRepository->addString("getLong(Ljava/lang/Object;)J");
    ref_getFloatL = globalStringRepository->addString("getFloat(Ljava/lang/Object;)F");
    ref_getDoubleL = globalStringRepository->addString("getDouble(Ljava/lang/Object;)D");
    ref_setLL = globalStringRepository->addString("set(Ljava/lang/Object;Ljava/lang/Object;)V");
    ref_setBooleanLZ = globalStringRepository->addString("setBoolean(Ljava/lang/Object;Z)V");
    ref_setByteLB = globalStringRepository->addString("setByte(Ljava/lang/Object;B)V");
    ref_setCharLC = globalStringRepository->addString("setChar(Ljava/lang/Object;C)V");
    ref_setShortLS = globalStringRepository->addString("setShort(Ljava/lang/Object;S)V");
    ref_setIntLI = globalStringRepository->addString("setInt(Ljava/lang/Object;I)V");
    ref_setLongLJ = globalStringRepository->addString("setLong(Ljava/lang/Object;J)V");
    ref_setFloatLF = globalStringRepository->addString("setFloat(Ljava/lang/Object;F)V");
    ref_setDoubleLD = globalStringRepository->addString("setDouble(Ljava/lang/Object;D)V");
}

JField::~JField() {
    // Do nothing !!!!
}

unsigned long JField::runMethod(int methodNum, Frame *callerFrame) {
    if(!(status & JAVA_STATUS_INITIALIZED)) initialize();
#ifdef JDEBUG
    if(debug) {
        D( kprintf("Running JConstructor::%s\n", methodName) );
    }
#endif

    if(methodNum == ref_getModifiers) return j_getModifiers(callerFrame);
    if(methodNum == ref_getType) return j_getType(callerFrame);
    if(methodNum == ref_getL) return j_getL(callerFrame);
    if(methodNum == ref_getBooleanL) return j_getBooleanL(callerFrame);
    if(methodNum == ref_getByteL) return j_getByteL(callerFrame);
    if(methodNum == ref_getCharL) return j_getCharL(callerFrame);
    if(methodNum == ref_getShortL) return j_getShortL(callerFrame);
    if(methodNum == ref_getIntL) return j_getIntL(callerFrame);
    if(methodNum == ref_getLongL) return j_getLongL(callerFrame);
    if(methodNum == ref_getFloatL) return j_getFloatL(callerFrame);
    if(methodNum == ref_getDoubleL) return j_getDoubleL(callerFrame);
    if(methodNum == ref_setLL) return j_setLL(callerFrame);
    if(methodNum == ref_setBooleanLZ) return j_setBooleanLZ(callerFrame);
    if(methodNum == ref_setByteLB) return j_setByteLB(callerFrame);
    if(methodNum == ref_setCharLC) return j_setCharLC(callerFrame);
    if(methodNum == ref_setShortLS) return j_setShortLS(callerFrame);
    if(methodNum == ref_setIntLI) return j_setIntLI(callerFrame);
    if(methodNum == ref_setLongLJ) return j_setLongLJ(callerFrame);
    if(methodNum == ref_setFloatLF) return j_setFloatLF(callerFrame);
    if(methodNum == ref_setDoubleLD) return j_setDoubleLD(callerFrame);
    return Java::runMethod(methodNum, callerFrame);
}

unsigned long JField::j_getModifiers(Frame *callerFrame) {
    /*unsigned long me =*/ callerFrame->pop();

    callerFrame->push(0L);    // COME BACK !!!!
    return 0L;
}

unsigned long JField::j_getType(Frame *callerFrame) {
    /*unsigned long me =*/ callerFrame->pop();

    callerFrame->push(JAVA_NULL);    // COME BACK !!!!
    return 0L;
}

unsigned long JField::j_getL(Frame *callerFrame) {
    /*unsigned long objRef =*/ callerFrame->pop();
    /*unsigned long me =*/ callerFrame->pop();

    callerFrame->push(JAVA_NULL);    // COME BACK !!!!
    return 0L;
}

unsigned long JField::j_getBooleanL(Frame *callerFrame) {
    /*unsigned long objRef =*/ callerFrame->pop();
    /*unsigned long me =*/ callerFrame->pop();

    callerFrame->push(0L);    // COME BACK !!!!
    return 0L;
}

unsigned long JField::j_getByteL(Frame *callerFrame) {
    /*unsigned long objRef =*/ callerFrame->pop();
    /*unsigned long me =*/ callerFrame->pop();

    callerFrame->push(0L);    // COME BACK !!!!
    return 0L;
}

unsigned long JField::j_getCharL(Frame *callerFrame) {
    /*unsigned long objRef =*/ callerFrame->pop();
    /*unsigned long me =*/ callerFrame->pop();

    callerFrame->push(0L);    // COME BACK !!!!
    return 0L;
}

unsigned long JField::j_getShortL(Frame *callerFrame) {
    /*unsigned long objRef =*/ callerFrame->pop();
    /*unsigned long me =*/ callerFrame->pop();

    callerFrame->push(0L);    // COME BACK !!!!
    return 0L;
}

unsigned long JField::j_getIntL(Frame *callerFrame) {
    /*unsigned long objRef =*/ callerFrame->pop();
    /*unsigned long me =*/ callerFrame->pop();

    callerFrame->push(0L);    // COME BACK !!!!
    return 0L;
}

unsigned long JField::j_getLongL(Frame *callerFrame) {
    /*unsigned long objRef =*/ callerFrame->pop();
    /*unsigned long me =*/ callerFrame->pop();

    callerFrame->push(0L);    // COME BACK !!!!
    callerFrame->push(0L);
    return 0L;
}

unsigned long JField::j_getFloatL(Frame *callerFrame) {
    /*unsigned long objRef =*/ callerFrame->pop();
    /*unsigned long me =*/ callerFrame->pop();

    callerFrame->push(0L);    // COME BACK !!!!
    return 0L;
}

unsigned long JField::j_getDoubleL(Frame *callerFrame) {
    /*unsigned long objRef =*/ callerFrame->pop();
    /*unsigned long me =*/ callerFrame->pop();

    callerFrame->push(0L);    // COME BACK !!!!
    callerFrame->push(0L);
    return 0L;
}

unsigned long JField::j_setLL(Frame *callerFrame) {
    /*unsigned long value  =*/ callerFrame->pop();
    /*unsigned long objRef =*/ callerFrame->pop();
    /*unsigned long me =*/ callerFrame->pop();
    // COME BACK !!!!
    return 0L;
}

unsigned long JField::j_setBooleanLZ(Frame *callerFrame) {
    /*unsigned long value  =*/ callerFrame->pop();
    /*unsigned long objRef =*/ callerFrame->pop();
    /*unsigned long me =*/ callerFrame->pop();
    // COME BACK !!!!
    return 0L;
}

unsigned long JField::j_setByteLB(Frame *callerFrame) {
    /*unsigned long value  =*/ callerFrame->pop();
    /*unsigned long objRef =*/ callerFrame->pop();
    /*unsigned long me =*/ callerFrame->pop();
    // COME BACK !!!!
    return 0L;
}

unsigned long JField::j_setCharLC(Frame *callerFrame) {
    /*unsigned long value  =*/ callerFrame->pop();
    /*unsigned long objRef =*/ callerFrame->pop();
    /*unsigned long me =*/ callerFrame->pop();
    // COME BACK !!!!
    return 0L;
}

unsigned long JField::j_setShortLS(Frame *callerFrame) {
    /*unsigned long value  =*/ callerFrame->pop();
    /*unsigned long objRef =*/ callerFrame->pop();
    /*unsigned long me =*/ callerFrame->pop();
    // COME BACK !!!!
    return 0L;
}

unsigned long JField::j_setIntLI(Frame *callerFrame) {
    /*unsigned long value  =*/ callerFrame->pop();
    /*unsigned long objRef =*/ callerFrame->pop();
    /*unsigned long me =*/ callerFrame->pop();
    // COME BACK !!!!
    return 0L;
}

unsigned long JField::j_setLongLJ(Frame *callerFrame) {
    /*unsigned long valLo  =*/ callerFrame->pop();
    /*unsigned long valHi  =*/ callerFrame->pop();
    /*unsigned long objRef =*/ callerFrame->pop();
    /*unsigned long me =*/ callerFrame->pop();
    // COME BACK !!!!
    return 0L;
}

unsigned long JField::j_setFloatLF(Frame *callerFrame) {
    /*unsigned long value  =*/ callerFrame->pop();
    /*unsigned long objRef =*/ callerFrame->pop();
    /*unsigned long me =*/ callerFrame->pop();
    // COME BACK !!!!
    return 0L;
}

unsigned long JField::j_setDoubleLD(Frame *callerFrame) {
    /*unsigned long valLo  =*/ callerFrame->pop();
    /*unsigned long valHi  =*/ callerFrame->pop();
    /*unsigned long objRef =*/ callerFrame->pop();
    /*unsigned long me =*/ callerFrame->pop();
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

    ref_getModifiers = globalStringRepository->addString("getModifiers()I");
    ref_getReturnType = globalStringRepository->addString("getReturnType()Ljava/lang/Class;");
    ref_getParameterTypes = globalStringRepository->addString("getParameterTypes()[Ljava/lang/Class;");
    ref_getExceptionTypes = globalStringRepository->addString("getExceptionTypes()[Ljava/lang/Class;");
    ref_invokeNativeLALLI = globalStringRepository->addString("invokeNative(Ljava/lang/Object;[Ljava/lang/Object;Ljava/lang/Class;I)Ljava/lang/Object;");
}

JMethod::~JMethod() {
    // Do nothing !!!!
}

unsigned long JMethod::runMethod(int methodNum, Frame *callerFrame) {
    if(!(status & JAVA_STATUS_INITIALIZED)) initialize();
#ifdef JDEBUG
    if(debug) {
        D( kprintf("Running JConstructor::%s\n", methodName) );
    }
#endif

    if(methodNum == ref_getModifiers) return j_getModifiers(callerFrame);
    if(methodNum == ref_getReturnType) return j_getReturnType(callerFrame);
    if(methodNum == ref_getParameterTypes) return j_getParameterTypes(callerFrame);
    if(methodNum == ref_getExceptionTypes) return j_getExceptionTypes(callerFrame);
    if(methodNum == ref_invokeNativeLALLI) return j_invokeNativeLALLI(callerFrame);
    return Java::runMethod(methodNum, callerFrame);
}

unsigned long JMethod::j_getModifiers(Frame *callerFrame) {
    /*unsigned long me =*/ callerFrame->pop();

    callerFrame->push(0L);    // COME BACK !!!!
    return 0L;
}

unsigned long JMethod::j_getReturnType(Frame *callerFrame) {
    /*unsigned long me =*/ callerFrame->pop();

    callerFrame->push(JAVA_NULL);    // COME BACK !!!!
    return 0L;
}

unsigned long JMethod::j_getParameterTypes(Frame *callerFrame) {
    /*unsigned long me =*/ callerFrame->pop();

    callerFrame->push(JAVA_NULL);    // COME BACK !!!!
    return 0L;
}

unsigned long JMethod::j_getExceptionTypes(Frame *callerFrame) {
    /*unsigned long me =*/ callerFrame->pop();

    callerFrame->push(JAVA_NULL);    // COME BACK !!!!
    return 0L;
}

unsigned long JMethod::j_invokeNativeLALLI(Frame *callerFrame) {
    /*unsigned long slot   =*/ callerFrame->pop();
    /*unsigned long decRef =*/ callerFrame->pop();
    /*unsigned long argArr =*/ callerFrame->pop();
    /*unsigned long objRef =*/ callerFrame->pop();
    /*unsigned long me     =*/ callerFrame->pop();

    callerFrame->push(JAVA_NULL);    // COME BACK !!!!

    return 0L;
}

//>

