/*
 * File: java_lang.h
 *
 * Defines for the file java_lang.cpp
 */

#ifndef JAVA_LANG_H
#define JAVA_LANG_H

#define JAVA_ARRAY_REF		3
#define JAVA_ARRAY_BOOLEAN	4
#define JAVA_ARRAY_CHAR		5
#define JAVA_ARRAY_FLOAT	6
#define JAVA_ARRAY_DOUBLE	7
#define JAVA_ARRAY_BYTE		8
#define JAVA_ARRAY_SHORT	9
#define JAVA_ARRAY_INT		10
#define JAVA_ARRAY_LONG		11

#include "Java.h"
#include "Stack.h"

class JObject : public Java {
protected:
	virtual unsigned long j_clinit(Frame *callerFrame);
	virtual unsigned long j_init(Frame *callerFrame);
	virtual unsigned long j_clone(Frame *callerFrame);
	virtual unsigned long j_equalsL(Frame *callerFrame);
	virtual unsigned long j_finalize(Frame *callerFrame);
	virtual unsigned long j_getClass(Frame *callerFrame);
	virtual unsigned long j_hashCode(Frame *callerFrame);
	virtual unsigned long j_notify(Frame *callerFrame);
	virtual unsigned long j_notifyAll(Frame *callerFrame);
	virtual unsigned long j_toString(Frame *callerFrame);
	virtual unsigned long j_wait(Frame *callerFrame);
	virtual unsigned long j_waitJ(Frame *callerFrame);
	virtual unsigned long j_waitJI(Frame *callerFrame);
	
public:
	JObject();
	virtual ~JObject();
	
	virtual unsigned long runMethod(char *methodName, Frame *callerFrame);
};

class JString : public Java {
protected:
	virtual unsigned long j_clinit(Frame *callerFrame);
	virtual unsigned long j_init(Frame *callerFrame);
	virtual unsigned long j_initAB(Frame *callerFrame);
	virtual unsigned long j_initABI(Frame *callerFrame);
	virtual unsigned long j_initABII(Frame *callerFrame);
	virtual unsigned long j_initABIII(Frame *callerFrame);
	virtual unsigned long j_initABIIL(Frame *callerFrame);
	virtual unsigned long j_initABL(Frame *callerFrame);
	virtual unsigned long j_initAC(Frame *callerFrame);
	virtual unsigned long j_initACII(Frame *callerFrame);
	virtual unsigned long j_initL(Frame *callerFrame);
	virtual unsigned long j_initL2(Frame *callerFrame);
	
	virtual unsigned long j_charAtI(Frame *callerFrame);
	virtual unsigned long j_compareToL(Frame *callerFrame);
	virtual unsigned long j_compareToL2(Frame *callerFrame);
	virtual unsigned long j_compareToIgnoreCaseL(Frame *callerFrame);
	virtual unsigned long j_concatL(Frame *callerFrame);
	virtual unsigned long j_copyValueOfAC(Frame *callerFrame);
	virtual unsigned long j_copyValueOfACII(Frame *callerFrame);
	virtual unsigned long j_endsWithL(Frame *callerFrame);
	virtual unsigned long j_equalsL(Frame *callerFrame);
	virtual unsigned long j_equalsIgnoreCaseL(Frame *callerFrame);
	virtual unsigned long j_getBytes(Frame *callerFrame);
	virtual unsigned long j_getBytesIIABI(Frame *callerFrame);
	virtual unsigned long j_getBytesL(Frame *callerFrame);
	virtual unsigned long j_getCharsIIACI(Frame *callerFrame);
	virtual unsigned long j_hashCode(Frame *callerFrame);
	virtual unsigned long j_indexOfI(Frame *callerFrame);
	virtual unsigned long j_indexOfII(Frame *callerFrame);
	virtual unsigned long j_indexOfL(Frame *callerFrame);
	virtual unsigned long j_indexOfLI(Frame *callerFrame);
	virtual unsigned long j_intern(Frame *callerFrame);
	virtual unsigned long j_lastIndexOfI(Frame *callerFrame);
	virtual unsigned long j_lastIndexOfII(Frame *callerFrame);
	virtual unsigned long j_lastIndexOfL(Frame *callerFrame);
	virtual unsigned long j_lastIndexOfLI(Frame *callerFrame);
	virtual unsigned long j_length(Frame *callerFrame);
	virtual unsigned long j_regionMatchesZILII(Frame *callerFrame);
	virtual unsigned long j_regionMatchesILII(Frame *callerFrame);
	virtual unsigned long j_replaceCC(Frame *callerFrame);
	virtual unsigned long j_startsWithL(Frame *callerFrame);
	virtual unsigned long j_startsWithLI(Frame *callerFrame);
	virtual unsigned long j_substringI(Frame *callerFrame);
	virtual unsigned long j_substringII(Frame *callerFrame);
	virtual unsigned long j_toCharArray(Frame *callerFrame); 
	virtual unsigned long j_toLowerCase(Frame *callerFrame); 
	virtual unsigned long j_toLowerCaseL(Frame *callerFrame);
	virtual unsigned long j_toString(Frame *callerFrame);
	virtual unsigned long j_toUpperCase(Frame *callerFrame);
	virtual unsigned long j_toUpperCaseL(Frame *callerFrame);
	virtual unsigned long j_trim(Frame *callerFrame);
	virtual unsigned long j_valueOfZ(Frame *callerFrame);
	virtual unsigned long j_valueOfC(Frame *callerFrame);
	virtual unsigned long j_valueOfAC(Frame *callerFrame);
	virtual unsigned long j_valueOfACII(Frame *callerFrame);
	virtual unsigned long j_valueOfD(Frame *callerFrame);
	virtual unsigned long j_valueOfF(Frame *callerFrame);
	virtual unsigned long j_valueOfI(Frame *callerFrame);
	virtual unsigned long j_valueOfJ(Frame *callerFrame);
	virtual unsigned long j_valueOfL(Frame *callerFrame);
	
public:
	JString();
	virtual ~JString();
	
	virtual unsigned long instantiate();
	virtual unsigned long runMethod(char *methodName, Frame *callerFrame);
	
	virtual void initStringFromConst(unsigned long hashRef, ConstPoolItem *cpi);
	virtual void initStringFromCString(unsigned long hashRef, char *content);
};

class JClass : public Java {
	virtual unsigned long j_clinit(Frame *callerFrame);
	virtual unsigned long j_forNameL(Frame *callerFrame);
	virtual unsigned long j_forNameLZL(Frame *callerFrame);
	virtual unsigned long j_getClasses(Frame *callerFrame);
	virtual unsigned long j_getClassLoader(Frame *callerFrame);
	virtual unsigned long j_getComponentType(Frame *callerFrame);
	virtual unsigned long j_getConstructorAL(Frame *callerFrame);
	virtual unsigned long j_getConstructors(Frame *callerFrame);
	virtual unsigned long j_getDeclaredClasses(Frame *callerFrame);
	virtual unsigned long j_getDeclaredConstructorAL(Frame *callerFrame);
	virtual unsigned long j_getDeclaredConstructors(Frame *callerFrame);
	virtual unsigned long j_getDeclaredFieldL(Frame *callerFrame);
	virtual unsigned long j_getDeclaredFields(Frame *callerFrame);
	virtual unsigned long j_getDeclaredMethodLAL(Frame *callerFrame);
	virtual unsigned long j_getDeclaredMethods(Frame *callerFrame);
	virtual unsigned long j_getDeclaringClass(Frame *callerFrame);
	virtual unsigned long j_getFieldL(Frame *callerFrame);
	virtual unsigned long j_getFields(Frame *callerFrame);
	virtual unsigned long j_getInterfaces(Frame *callerFrame);
	virtual unsigned long j_getMethodLAL(Frame *callerFrame);
	virtual unsigned long j_getMethods(Frame *callerFrame);
	virtual unsigned long j_getModifiers(Frame *callerFrame);
	virtual unsigned long j_getName(Frame *callerFrame);
	virtual unsigned long j_getPackage(Frame *callerFrame);
	virtual unsigned long j_getPrimitiveClass(Frame *callerFrame);
	virtual unsigned long j_getProtectionDomain(Frame *callerFrame);
	virtual unsigned long j_getResourceL(Frame *callerFrame);
	virtual unsigned long j_getResourceAsStreamL(Frame *callerFrame);
	virtual unsigned long j_getSigners(Frame *callerFrame);
	virtual unsigned long j_getSuperclass(Frame *callerFrame);
	virtual unsigned long j_isArray(Frame *callerFrame);
	virtual unsigned long j_isAssignableFromL(Frame *callerFrame);
	virtual unsigned long j_isInstanceL(Frame *callerFrame);
	virtual unsigned long j_isInterface(Frame *callerFrame);
	virtual unsigned long j_isPrimitive(Frame *callerFrame);
	virtual unsigned long j_newInstance(Frame *callerFrame);
	virtual unsigned long j_toString(Frame *callerFrame);
	
public:
	JClass();
	virtual ~JClass();
	
	virtual unsigned long runMethod(char *methodName, Frame *callerFrame);
};

class JClassLoader : public Java {
	
};

class JCompiler : public Java {
protected:
	virtual unsigned long j_clinit(Frame *callerFrame);
	virtual unsigned long j_commandL(Frame *callerFrame);
	virtual unsigned long j_compileClassL(Frame *callerFrame);
	virtual unsigned long j_compileClassesL(Frame *callerFrame);
	virtual unsigned long j_disable(Frame *callerFrame);
	virtual unsigned long j_enable(Frame *callerFrame);
	
public:
	JCompiler();
	virtual ~JCompiler();
	
	virtual unsigned long runMethod(char *methodName, Frame *callerFrame);
};

class JMath : public Java {
protected:
	virtual unsigned long j_clinit(Frame *callerFrame);
	virtual unsigned long j_absD(Frame *callerFrame);
	virtual unsigned long j_absF(Frame *callerFrame);
	virtual unsigned long j_absI(Frame *callerFrame);
	virtual unsigned long j_absJ(Frame *callerFrame);
	virtual unsigned long j_acosD(Frame *callerFrame);
	virtual unsigned long j_asinD(Frame *callerFrame);
	virtual unsigned long j_atanD(Frame *callerFrame);
	virtual unsigned long j_atan2DD(Frame *callerFrame);
	virtual unsigned long j_ceilD(Frame *callerFrame);
	virtual unsigned long j_cosD(Frame *callerFrame);
	virtual unsigned long j_expD(Frame *callerFrame);
	virtual unsigned long j_floorD(Frame *callerFrame);
	virtual unsigned long j_IEEEremainderDD(Frame *callerFrame);
	virtual unsigned long j_logD(Frame *callerFrame);
	virtual unsigned long j_maxDD(Frame *callerFrame);
	virtual unsigned long j_maxFF(Frame *callerFrame);
	virtual unsigned long j_maxII(Frame *callerFrame);
	virtual unsigned long j_maxJJ(Frame *callerFrame);
	virtual unsigned long j_minDD(Frame *callerFrame);
	virtual unsigned long j_minFF(Frame *callerFrame);
	virtual unsigned long j_minII(Frame *callerFrame);
	virtual unsigned long j_minJJ(Frame *callerFrame);
	virtual unsigned long j_powDD(Frame *callerFrame);
	virtual unsigned long j_random(Frame *callerFrame);
	virtual unsigned long j_rintD(Frame *callerFrame);
	virtual unsigned long j_roundD(Frame *callerFrame);
	virtual unsigned long j_roundF(Frame *callerFrame);
	virtual unsigned long j_sinD(Frame *callerFrame);
	virtual unsigned long j_sqrtD(Frame *callerFrame);
	virtual unsigned long j_tanD(Frame *callerFrame);
	virtual unsigned long j_toDegreesD(Frame *callerFrame);
	virtual unsigned long j_toRadiansD(Frame *callerFrame);
	
public:
	JMath();
	JMath(int noLoad);
	virtual ~JMath();
	
	virtual unsigned long runMethod(char *methodName, Frame *callerFrame);
};

class JSecurityManager : public Java {
protected:
	virtual unsigned long j_check0P(Frame *callerFrame);
	virtual unsigned long j_check1P(Frame *callerFrame);
	virtual unsigned long j_check2P(Frame *callerFrame);
	virtual unsigned long j_check3P(Frame *callerFrame);
	
	virtual unsigned long j_clinit(Frame *callerFrame);
	virtual unsigned long j_init(Frame *callerFrame);
	
	virtual unsigned long j_classDepthL(Frame *callerFrame);
	virtual unsigned long j_classLoaderDepth(Frame *callerFrame);
	virtual unsigned long j_currentClassLoader(Frame *callerFrame);
	virtual unsigned long j_currentLoadedClass(Frame *callerFrame);
	virtual unsigned long j_getClassContext(Frame *callerFrame);
	virtual unsigned long j_getInCheck(Frame *callerFrame);
	virtual unsigned long j_getSecurityContext(Frame *callerFrame);
	virtual unsigned long j_getThreadGroup(Frame *callerFrame);
	virtual unsigned long j_inClassL(Frame *callerFrame);
	virtual unsigned long j_inClassLoader(Frame *callerFrame);
	
public:
	JSecurityManager();
	virtual ~JSecurityManager();
	
	virtual unsigned long runMethod(char *methodName, Frame *callerFrame);
};

class JStrictMath : public JMath {
public:
	JStrictMath();
	virtual ~JStrictMath();
};

class JStringBuffer : public Java {
protected:
	virtual unsigned long j_clinit(Frame *callerFrame);
	virtual unsigned long j_init(Frame *callerFrame);
	virtual unsigned long j_initI(Frame *callerFrame);
	virtual unsigned long j_initL(Frame *callerFrame);

	virtual unsigned long j_appendZ(Frame *callerFrame);
	virtual unsigned long j_appendC(Frame *callerFrame);
	virtual unsigned long j_appendAC(Frame *callerFrame);
	virtual unsigned long j_appendACII(Frame *callerFrame);
	virtual unsigned long j_appendD(Frame *callerFrame);
	virtual unsigned long j_appendF(Frame *callerFrame);
	virtual unsigned long j_appendI(Frame *callerFrame);
	virtual unsigned long j_appendJ(Frame *callerFrame);
	virtual unsigned long j_appendL(Frame *callerFrame);
	virtual unsigned long j_appendL2(Frame *callerFrame);
	virtual unsigned long j_capacity(Frame *callerFrame);
	virtual unsigned long j_charAtI(Frame *callerFrame);
	virtual unsigned long j_deleteII(Frame *callerFrame);
	virtual unsigned long j_deleteCharAtI(Frame *callerFrame);
	virtual unsigned long j_ensureCapacityI(Frame *callerFrame);
	virtual unsigned long j_getCharsIIACI(Frame *callerFrame);
	virtual unsigned long j_insertIZ(Frame *callerFrame);
	virtual unsigned long j_insertIC(Frame *callerFrame);
	virtual unsigned long j_insertIAC(Frame *callerFrame);
	virtual unsigned long j_insertIACII(Frame *callerFrame);
	virtual unsigned long j_insertID(Frame *callerFrame);
	virtual unsigned long j_insertIF(Frame *callerFrame);
	virtual unsigned long j_insertII(Frame *callerFrame);
	virtual unsigned long j_insertIJ(Frame *callerFrame);
	virtual unsigned long j_insertIL(Frame *callerFrame);
	virtual unsigned long j_insertIL2(Frame *callerFrame);
	virtual unsigned long j_length(Frame *callerFrame);
	virtual unsigned long j_replaceIIL(Frame *callerFrame);
	virtual unsigned long j_reverse(Frame *callerFrame);
	virtual unsigned long j_setCharAtIC(Frame *callerFrame);
	virtual unsigned long j_setLengthI(Frame *callerFrame);
	virtual unsigned long j_substringI(Frame *callerFrame);
	virtual unsigned long j_substringII(Frame *callerFrame);
	virtual unsigned long j_toString(Frame *callerFrame);
	
public:
	JStringBuffer();
	virtual ~JStringBuffer();
	
	virtual unsigned long runMethod(char *methodName, Frame *callerFrame);
};

class JThrowable : public Java {
protected:
	virtual unsigned long j_clinit(Frame *callerFrame);
	virtual unsigned long j_init(Frame *callerFrame);
	virtual unsigned long j_initL(Frame *callerFrame);

	virtual unsigned long j_fillInStackTrace(Frame *callerFrame);
	virtual unsigned long j_getLocalizedMessage(Frame *callerFrame);
	virtual unsigned long j_getMessage(Frame *callerFrame);
	virtual unsigned long j_printStackTrace(Frame *callerFrame);
	virtual unsigned long j_printStackTraceL(Frame *callerFrame);
	virtual unsigned long j_printStackTraceL2(Frame *callerFrame);
	virtual unsigned long j_toString(Frame *callerFrame);

public:
	JThrowable();
	virtual ~JThrowable();
	
	virtual unsigned long runMethod(char *methodName, Frame *callerFrame);
};

class JThread : public Java {
protected:
	virtual unsigned long j_clinit(Frame *callerFrame);
	virtual unsigned long j_init(Frame *callerFrame);
	virtual unsigned long j_initL(Frame *callerFrame);
	virtual unsigned long j_initLL(Frame *callerFrame);
	virtual unsigned long j_initL2(Frame *callerFrame);
	virtual unsigned long j_initLL2(Frame *callerFrame);
	virtual unsigned long j_initLLL(Frame *callerFrame);
	virtual unsigned long j_initLL3(Frame *callerFrame);
	
	virtual unsigned long j_activeCount(Frame *callerFrame);
	virtual unsigned long j_checkAccess(Frame *callerFrame);
	virtual unsigned long j_countStackFrames(Frame *callerFrame);
	virtual unsigned long j_currentThread(Frame *callerFrame);
	virtual unsigned long j_destroy(Frame *callerFrame);
	virtual unsigned long j_dumpStack(Frame *callerFrame);
	virtual unsigned long j_enumerateAL(Frame *callerFrame);
	virtual unsigned long j_getContextClassLoader(Frame *callerFrame);
	virtual unsigned long j_getName(Frame *callerFrame);
	virtual unsigned long j_getPriority(Frame *callerFrame);
	virtual unsigned long j_getThreadGroup(Frame *callerFrame);
	virtual unsigned long j_interrupt(Frame *callerFrame);
	virtual unsigned long j_interrupted(Frame *callerFrame);
	virtual unsigned long j_isAlive(Frame *callerFrame);
	virtual unsigned long j_isDaemon(Frame *callerFrame);
	virtual unsigned long j_isInterrupted(Frame *callerFrame);
	virtual unsigned long j_join(Frame *callerFrame);
	virtual unsigned long j_joinJ(Frame *callerFrame);
	virtual unsigned long j_joinJI(Frame *callerFrame);
	virtual unsigned long j_resume(Frame *callerFrame);
	virtual unsigned long j_run(Frame *callerFrame);
	virtual unsigned long j_setContextClassLoaderL(Frame *callerFrame);
	virtual unsigned long j_setDaemonZ(Frame *callerFrame);
	virtual unsigned long j_setNameL(Frame *callerFrame);
	virtual unsigned long j_setPriorityI(Frame *callerFrame);
	virtual unsigned long j_sleepJ(Frame *callerFrame);
	virtual unsigned long j_sleepJI(Frame *callerFrame);
	virtual unsigned long j_start(Frame *callerFrame);
	virtual unsigned long j_stop(Frame *callerFrame);
	virtual unsigned long j_stopL(Frame *callerFrame);
	virtual unsigned long j_suspend(Frame *callerFrame);
	virtual unsigned long j_toString(Frame *callerFrame);
	virtual unsigned long j_yield(Frame *callerFrame);
	
public:
	JThread();
	JThread(int noload);
	virtual ~JThread();
	
	virtual void addObjectFields(ObjectInfo *objInstance);
	
	virtual unsigned long runMethod(char *methodName, Frame *callerFrame);
};

class JThreadMain : public JThread {
protected:
	char *mainClassName;
	int mainClassArgC;
	char **mainClassArgV;
	
	virtual unsigned long j_clinit(Frame *callerFrame);
	virtual unsigned long j_run(Frame *callerFrame);
	
public:
	JThreadMain();
	virtual ~JThreadMain();
	
	virtual void setMainClass(char *className, int argc, char* argv[]);
	
	virtual unsigned long runMethod(char *methodName, Frame *callerFrame);
};

class JThreadGroup : public Java {
protected:
	virtual unsigned long j_clinit(Frame *callerFrame);
	virtual unsigned long j_initL(Frame *callerFrame);
	virtual unsigned long j_initLL(Frame *callerFrame);
	virtual unsigned long j_activeCount(Frame *callerFrame);
	virtual unsigned long j_activeGroupCount(Frame *callerFrame);
	virtual unsigned long j_allowThreadSuspensionZ(Frame *callerFrame);
	virtual unsigned long j_checkAccess(Frame *callerFrame);
	virtual unsigned long j_destroy(Frame *callerFrame);
	virtual unsigned long j_enumerateAL(Frame *callerFrame);
	virtual unsigned long j_enumerateALZ(Frame *callerFrame);
	virtual unsigned long j_enumerateAL2(Frame *callerFrame);
	virtual unsigned long j_enumerateALZ2(Frame *callerFrame);
	virtual unsigned long j_getMaxPriority(Frame *callerFrame);
	virtual unsigned long j_getName(Frame *callerFrame);
	virtual unsigned long j_getParent(Frame *callerFrame);
	virtual unsigned long j_interrupt(Frame *callerFrame);
	virtual unsigned long j_isDaemon(Frame *callerFrame);
	virtual unsigned long j_isDestroyed(Frame *callerFrame);
	virtual unsigned long j_list(Frame *callerFrame);
	virtual unsigned long j_parentOfL(Frame *callerFrame);
	virtual unsigned long j_resume(Frame *callerFrame);
	virtual unsigned long j_setDaemonZ(Frame *callerFrame);
	virtual unsigned long j_setMaxPriorityI(Frame *callerFrame);
	virtual unsigned long j_stop(Frame *callerFrame);
	virtual unsigned long j_suspend(Frame *callerFrame);
	virtual unsigned long j_toString(Frame *callerFrame);
	virtual unsigned long j_uncaughtExceptionLL(Frame *callerFrame);
	
public:
	JThreadGroup();
	virtual ~JThreadGroup();
	
	virtual unsigned long runMethod(char *methodName, Frame *callerFrame);
};

class JThreadLocal : public Java {
protected:
	virtual unsigned long j_clinit(Frame *callerFrame);
	virtual unsigned long j_init(Frame *callerFrame);
	virtual unsigned long j_get(Frame *callerFrame);
	virtual unsigned long j_initialValue(Frame *callerFrame);
	virtual unsigned long j_setL(Frame *callerFrame);
	
public:
	JThreadLocal();
	virtual ~JThreadLocal();
	
	virtual unsigned long runMethod(char *methodName, Frame *callerFrame);
};

class JSystem : public Java {
protected:
	virtual unsigned long addProperty(Frame *callerFrame, unsigned long propHash, char *key, char *val);

	virtual unsigned long j_clinit(Frame *callerFrame);
	virtual unsigned long j_arraycopyLILII(Frame *callerFrame);
	virtual unsigned long j_currentTimeMillis(Frame *callerFrame);
	virtual unsigned long j_exitI(Frame *callerFrame);
	virtual unsigned long j_gc(Frame *callerFrame);
	virtual unsigned long j_getenvL(Frame *callerFrame);
	virtual unsigned long j_getProperties(Frame *callerFrame);
	virtual unsigned long j_getPropertyL(Frame *callerFrame);
	virtual unsigned long j_getPropertyLL(Frame *callerFrame);
	virtual unsigned long j_getSecurityManager(Frame *callerFrame);
	virtual unsigned long j_identityHashCodeL(Frame *callerFrame);
	virtual unsigned long j_loadL(Frame *callerFrame);
	virtual unsigned long j_loadLibraryL(Frame *callerFrame);
	virtual unsigned long j_mapLibraryNameL(Frame *callerFrame);
	virtual unsigned long j_runFinalization(Frame *callerFrame);
	virtual unsigned long j_runFinalizersOnExitZ(Frame *callerFrame);
	virtual unsigned long j_setErrL(Frame *callerFrame);
	virtual unsigned long j_setInL(Frame *callerFrame);
	virtual unsigned long j_setOutL(Frame *callerFrame);
	virtual unsigned long j_setPropertiesL(Frame *callerFrame);
	virtual unsigned long j_setPropertyLL(Frame *callerFrame);
	virtual unsigned long j_setSecurityManagerL(Frame *callerFrame);
	
public:
	JSystem();
	virtual ~JSystem();
	
	virtual void initializeStaticFields(ObjectInfo *obj);
	
	virtual unsigned long runMethod(char *methodName, Frame *callerFrame);
};

class JSystem_PrintStream : public Java {
protected:
	virtual unsigned long j_initL(Frame *callerFrame);
	virtual unsigned long j_initLZ(Frame *callerFrame);
	virtual unsigned long j_clinit(Frame *callerFrame);
	virtual unsigned long j_checkError(Frame *callerFrame);
	virtual unsigned long j_close(Frame *callerFrame);
	virtual unsigned long j_flush(Frame *callerFrame);
	virtual unsigned long j_printZ(Frame *callerFrame);
	virtual unsigned long j_printC(Frame *callerFrame);
	virtual unsigned long j_printAC(Frame *callerFrame);
	virtual unsigned long j_printD(Frame *callerFrame);
	virtual unsigned long j_printF(Frame *callerFrame);
	virtual unsigned long j_printI(Frame *callerFrame);
	virtual unsigned long j_printJ(Frame *callerFrame);
	virtual unsigned long j_printL(Frame *callerFrame);
	virtual unsigned long j_printL2(Frame *callerFrame);
	virtual unsigned long j_println(Frame *callerFrame);
	virtual unsigned long j_printlnZ(Frame *callerFrame);
	virtual unsigned long j_printlnC(Frame *callerFrame);
	virtual unsigned long j_printlnAC(Frame *callerFrame);
	virtual unsigned long j_printlnD(Frame *callerFrame);
	virtual unsigned long j_printlnF(Frame *callerFrame);
	virtual unsigned long j_printlnI(Frame *callerFrame);
	virtual unsigned long j_printlnJ(Frame *callerFrame);
	virtual unsigned long j_printlnL(Frame *callerFrame);
	virtual unsigned long j_printlnL2(Frame *callerFrame);
	virtual unsigned long j_setError(Frame *callerFrame);
	virtual unsigned long j_writeABII(Frame *callerFrame);
	virtual unsigned long j_writeAB(Frame *callerFrame);
	virtual unsigned long j_writeI(Frame *callerFrame);
	
	virtual void printString(char *str);
	virtual void printLnOnly();
	
public:
	JSystem_PrintStream();
	virtual ~JSystem_PrintStream();
	
	virtual unsigned long runMethod(char *methodName, Frame *callerFrame);
};

class JSystem_InputStream : public Java {
protected:
	virtual unsigned long j_clinit(Frame *callerFrame);
	
public:
	JSystem_InputStream();
	virtual ~JSystem_InputStream();
	
	virtual unsigned long runMethod(char *methodName, Frame *callerFrame);
};

class JArray : public Java {
protected:
	virtual unsigned long j_clinit(Frame *callerFrame);
	
public:
	JArray();
	virtual ~JArray();
	
/*	virtual int getType();
	virtual void setType();
	virtual int getDimensions();
	virtual unsigned long getSize(int dimension);
	virtual unsigned long getSize();*/
	
	virtual unsigned long create(int type, unsigned long size);
	virtual unsigned long aCreate(char *className, unsigned long size);
	
	virtual unsigned long multiCreate(char *className, unsigned long dimensions, Frame *dimensionFrame);
	
	virtual unsigned long runMethod(char *methodName, Frame *callerFrame);
};

/* --------------------------------------------	*
 * The following classes are the less VM-			*
 * dependant classes that are only implemented	*
 * natively for speed reasons							*
 * --------------------------------------------	*/

class JBoolean : public Java {
protected:
	virtual unsigned long j_clinit(Frame *callerFrame);
	virtual unsigned long j_initZ(Frame *callerFrame);
	virtual unsigned long j_initL(Frame *callerFrame);
	virtual unsigned long j_booleanValue(Frame *callerFrame);
	virtual unsigned long j_equalsL(Frame *callerFrame);
	virtual unsigned long j_getBooleanL(Frame *callerFrame);
	virtual unsigned long j_hashCode(Frame *callerFrame);
	virtual unsigned long j_toString(Frame *callerFrame);
	virtual unsigned long j_valueOfL(Frame *callerFrame);

public:
	JBoolean();
	virtual ~JBoolean();
	
	virtual unsigned long instantiate();
	virtual unsigned long runMethod(char *methodName, Frame *callerFrame);
};

class JByte : public Java {
protected:
	virtual unsigned long j_clinit(Frame *callerFrame);
	virtual unsigned long j_initB(Frame *callerFrame);
	virtual unsigned long j_initL(Frame *callerFrame);
	virtual unsigned long j_byteValue(Frame *callerFrame);
	virtual unsigned long j_compareToL(Frame *callerFrame);
	virtual unsigned long j_compareToL2(Frame *callerFrame);
	virtual unsigned long j_decodeL(Frame *callerFrame);
	virtual unsigned long j_doubleValue(Frame *callerFrame);
	virtual unsigned long j_equalsL(Frame *callerFrame);
	virtual unsigned long j_floatValue(Frame *callerFrame);
	virtual unsigned long j_hashCode(Frame *callerFrame);
	virtual unsigned long j_intValue(Frame *callerFrame);
	virtual unsigned long j_longValue(Frame *callerFrame);
	virtual unsigned long j_parseByteL(Frame *callerFrame);
	virtual unsigned long j_parseByteLI(Frame *callerFrame);
	virtual unsigned long j_shortValue(Frame *callerFrame);
	virtual unsigned long j_toString(Frame *callerFrame);
	virtual unsigned long j_toStringB(Frame *callerFrame);
	virtual unsigned long j_valueOfL(Frame *callerFrame);
	virtual unsigned long j_valueOfLI(Frame *callerFrame);

public:
	JByte();
	virtual ~JByte();
	
	virtual unsigned long instantiate();
	virtual unsigned long runMethod(char *methodName, Frame *callerFrame);
};

class JCharacter : public Java {
protected:
	virtual unsigned long j_clinit(Frame *callerFrame);
	virtual unsigned long j_initC(Frame *callerFrame);
	virtual unsigned long j_charValue(Frame *callerFrame);
	virtual unsigned long j_compareToL(Frame *callerFrame);
	virtual unsigned long j_compareToL2(Frame *callerFrame);
	virtual unsigned long j_digitCI(Frame *callerFrame);
	virtual unsigned long j_equalsL(Frame *callerFrame);
	virtual unsigned long j_forDigitII(Frame *callerFrame);
	virtual unsigned long j_getNumericValueC(Frame *callerFrame);
	virtual unsigned long j_getTypeC(Frame *callerFrame);
	virtual unsigned long j_hashCode(Frame *callerFrame);
	virtual unsigned long j_isDefinedC(Frame *callerFrame);
	virtual unsigned long j_isDigitC(Frame *callerFrame);
	virtual unsigned long j_isIdentifierIgnorableC(Frame *callerFrame);
	virtual unsigned long j_isISOControlC(Frame *callerFrame);
	virtual unsigned long j_isJavaIdentifierPartC(Frame *callerFrame);
	virtual unsigned long j_isJavaIdentifierStartC(Frame *callerFrame);
	virtual unsigned long j_isJavaLetterC(Frame *callerFrame);
	virtual unsigned long j_isJavaLetterOrDigitC(Frame *callerFrame);
	virtual unsigned long j_isLetterC(Frame *callerFrame);
	virtual unsigned long j_isLetterOrDigitC(Frame *callerFrame);
	virtual unsigned long j_isLowerCaseC(Frame *callerFrame);
	virtual unsigned long j_isSpaceC(Frame *callerFrame);
	virtual unsigned long j_isSpaceCharC(Frame *callerFrame);
	virtual unsigned long j_isTitleCaseC(Frame *callerFrame);
	virtual unsigned long j_isUnicodeIdentifierPartC(Frame *callerFrame);
	virtual unsigned long j_isUnicodeIdentifierStartC(Frame *callerFrame);
	virtual unsigned long j_isUpperCaseC(Frame *callerFrame);
	virtual unsigned long j_isWhitespaceC(Frame *callerFrame);
	virtual unsigned long j_toLowerCaseC(Frame *callerFrame);
	virtual unsigned long j_toString(Frame *callerFrame);
	virtual unsigned long j_toTitleCaseC(Frame *callerFrame);
	virtual unsigned long j_toUpperCaseC(Frame *callerFrame);

public:
	JCharacter();
	virtual ~JCharacter();
	
	virtual unsigned long instantiate();
	virtual unsigned long runMethod(char *methodName, Frame *callerFrame);
};

class JDouble : public Java {
protected:
	virtual unsigned long j_clinit(Frame *callerFrame);
	virtual unsigned long j_initD(Frame *callerFrame);
	virtual unsigned long j_initL(Frame *callerFrame);
	virtual unsigned long j_byteValue(Frame *callerFrame);
	virtual unsigned long j_compareToL(Frame *callerFrame);
	virtual unsigned long j_compareToL2(Frame *callerFrame);
	virtual unsigned long j_doubleToLongBitsD(Frame *callerFrame);
	virtual unsigned long j_doubleToRawLongBitsD(Frame *callerFrame);
	virtual unsigned long j_doubleValue(Frame *callerFrame);
	virtual unsigned long j_equalsL(Frame *callerFrame);
	virtual unsigned long j_floatValue(Frame *callerFrame);
	virtual unsigned long j_hashCode(Frame *callerFrame);
	virtual unsigned long j_intValue(Frame *callerFrame);
	virtual unsigned long j_isInfinite(Frame *callerFrame);
	virtual unsigned long j_isInfiniteD(Frame *callerFrame);
	virtual unsigned long j_isNaN(Frame *callerFrame);
	virtual unsigned long j_isNaND(Frame *callerFrame);
	virtual unsigned long j_longBitsToDoubleJ(Frame *callerFrame);
	virtual unsigned long j_longValue(Frame *callerFrame);
	virtual unsigned long j_parseDoubleL(Frame *callerFrame);
	virtual unsigned long j_shortValue(Frame *callerFrame);
	virtual unsigned long j_toString(Frame *callerFrame);
	virtual unsigned long j_toStringD(Frame *callerFrame);
	virtual unsigned long j_valueOfL(Frame *callerFrame);

public:
	JDouble();
	virtual ~JDouble();
	
	virtual unsigned long instantiate();
	virtual unsigned long runMethod(char *methodName, Frame *callerFrame);
};

class JFloat : public Java {
protected:
	virtual unsigned long j_clinit(Frame *callerFrame);
	virtual unsigned long j_initD(Frame *callerFrame);
	virtual unsigned long j_initF(Frame *callerFrame);
	virtual unsigned long j_initL(Frame *callerFrame);
	virtual unsigned long j_byteValue(Frame *callerFrame);
	virtual unsigned long j_compareToL(Frame *callerFrame);
	virtual unsigned long j_compareToL2(Frame *callerFrame);
	virtual unsigned long j_doubleValue(Frame *callerFrame);
	virtual unsigned long j_equalsL(Frame *callerFrame);
	virtual unsigned long j_floatToIntBitsF(Frame *callerFrame);
	virtual unsigned long j_floatToRawIntBitsF(Frame *callerFrame);
	virtual unsigned long j_floatValue(Frame *callerFrame);
	virtual unsigned long j_hashCode(Frame *callerFrame);
	virtual unsigned long j_intBitsToFloatI(Frame *callerFrame);
	virtual unsigned long j_intValue(Frame *callerFrame);
	virtual unsigned long j_isInfinite(Frame *callerFrame);
	virtual unsigned long j_isInfiniteF(Frame *callerFrame);
	virtual unsigned long j_isNaN(Frame *callerFrame);
	virtual unsigned long j_isNaNF(Frame *callerFrame);
	virtual unsigned long j_longValue(Frame *callerFrame);
	virtual unsigned long j_parseFloatL(Frame *callerFrame);
	virtual unsigned long j_shortValue(Frame *callerFrame);
	virtual unsigned long j_toString(Frame *callerFrame);
	virtual unsigned long j_toStringF(Frame *callerFrame);
	virtual unsigned long j_valueOfL(Frame *callerFrame);

public:
	JFloat();
	virtual ~JFloat();
	
	virtual unsigned long instantiate();
	virtual unsigned long runMethod(char *methodName, Frame *callerFrame);
};

class JInteger : public Java {
protected:
	virtual unsigned long j_clinit(Frame *callerFrame);
	virtual unsigned long j_initI(Frame *callerFrame);
	virtual unsigned long j_initL(Frame *callerFrame);
	virtual unsigned long j_byteValue(Frame *callerFrame);
	virtual unsigned long j_compareToL(Frame *callerFrame);
	virtual unsigned long j_compareToL2(Frame *callerFrame);
	virtual unsigned long j_decodeL(Frame *callerFrame);
	virtual unsigned long j_doubleValue(Frame *callerFrame);
	virtual unsigned long j_equalsL(Frame *callerFrame);
	virtual unsigned long j_floatValue(Frame *callerFrame);
	virtual unsigned long j_getIntegerL(Frame *callerFrame);
	virtual unsigned long j_getIntegerLI(Frame *callerFrame);
	virtual unsigned long j_getIntegerLL(Frame *callerFrame);
	virtual unsigned long j_hashCode(Frame *callerFrame);
	virtual unsigned long j_intValue(Frame *callerFrame);
	virtual unsigned long j_longValue(Frame *callerFrame);
	virtual unsigned long j_parseIntL(Frame *callerFrame);
	virtual unsigned long j_parseIntLI(Frame *callerFrame);
	virtual unsigned long j_shortValue(Frame *callerFrame);
	virtual unsigned long j_toBinaryStringI(Frame *callerFrame);
	virtual unsigned long j_toHexStringI(Frame *callerFrame);
	virtual unsigned long j_toOctalStringI(Frame *callerFrame);
	virtual unsigned long j_toString(Frame *callerFrame);
	virtual unsigned long j_toStringI(Frame *callerFrame);
	virtual unsigned long j_toStringII(Frame *callerFrame);
	virtual unsigned long j_valueOfL(Frame *callerFrame);
	virtual unsigned long j_valueOfLI(Frame *callerFrame);
	
public:
	JInteger();
	virtual ~JInteger();
	
	virtual unsigned long instantiate();
	virtual unsigned long runMethod(char *methodName, Frame *callerFrame);
};

class JLong : public Java {
protected:
	virtual unsigned long j_clinit(Frame *callerFrame);
	virtual unsigned long j_initJ(Frame *callerFrame);
	virtual unsigned long j_initL(Frame *callerFrame);
	virtual unsigned long j_byteValue(Frame *callerFrame);
	virtual unsigned long j_compareToL(Frame *callerFrame);
	virtual unsigned long j_compareToL2(Frame *callerFrame);
	virtual unsigned long j_decodeL(Frame *callerFrame);
	virtual unsigned long j_doubleValue(Frame *callerFrame);
	virtual unsigned long j_equalsL(Frame *callerFrame);
	virtual unsigned long j_floatValue(Frame *callerFrame);
	virtual unsigned long j_getLongL(Frame *callerFrame);
	virtual unsigned long j_getLongLI(Frame *callerFrame);
	virtual unsigned long j_getLongLL(Frame *callerFrame);
	virtual unsigned long j_hashCode(Frame *callerFrame);
	virtual unsigned long j_intValue(Frame *callerFrame);
	virtual unsigned long j_longValue(Frame *callerFrame);
	virtual unsigned long j_parseLongL(Frame *callerFrame);
	virtual unsigned long j_parseLongLI(Frame *callerFrame);
	virtual unsigned long j_shortValue(Frame *callerFrame);
	virtual unsigned long j_toBinaryStringJ(Frame *callerFrame);
	virtual unsigned long j_toHexStringJ(Frame *callerFrame);
	virtual unsigned long j_toOctalStringJ(Frame *callerFrame);
	virtual unsigned long j_toString(Frame *callerFrame);
	virtual unsigned long j_toStringJ(Frame *callerFrame);
	virtual unsigned long j_toStringJI(Frame *callerFrame);
	virtual unsigned long j_valueOfL(Frame *callerFrame);
	virtual unsigned long j_valueOfLI(Frame *callerFrame);
	
public:
	JLong();
	virtual ~JLong();
	
	virtual unsigned long instantiate();
	virtual unsigned long runMethod(char *methodName, Frame *callerFrame);
};

class JShort : public Java {
protected:
	virtual unsigned long j_clinit(Frame *callerFrame);
	virtual unsigned long j_initS(Frame *callerFrame);
	virtual unsigned long j_initL(Frame *callerFrame);
	virtual unsigned long j_byteValue(Frame *callerFrame);
	virtual unsigned long j_compareToL(Frame *callerFrame);
	virtual unsigned long j_compareToL2(Frame *callerFrame);
	virtual unsigned long j_decodeL(Frame *callerFrame);
	virtual unsigned long j_doubleValue(Frame *callerFrame);
	virtual unsigned long j_equalsL(Frame *callerFrame);
	virtual unsigned long j_floatValue(Frame *callerFrame);
	virtual unsigned long j_hashCode(Frame *callerFrame);
	virtual unsigned long j_intValue(Frame *callerFrame);
	virtual unsigned long j_longValue(Frame *callerFrame);
	virtual unsigned long j_parseShortL(Frame *callerFrame);
	virtual unsigned long j_parseShortLI(Frame *callerFrame);
	virtual unsigned long j_shortValue(Frame *callerFrame);
	virtual unsigned long j_toString(Frame *callerFrame);
	virtual unsigned long j_toStringS(Frame *callerFrame);
	virtual unsigned long j_valueOfL(Frame *callerFrame);
	virtual unsigned long j_valueOfLI(Frame *callerFrame);
	
public:
	JShort();
	virtual ~JShort();
	
	virtual unsigned long instantiate();
	virtual unsigned long runMethod(char *methodName, Frame *callerFrame);
};

class JVoid : public Java {
protected:
	virtual unsigned long j_clinit(Frame *callerFrame);
	
public:
	JVoid();
	virtual ~JVoid();
	
	virtual unsigned long instantiate();
	virtual unsigned long runMethod(char *methodName, Frame *callerFrame);
};

class JavaLangLoader : public PackageLoader {
public:
	JavaLangLoader();
	virtual ~JavaLangLoader();
	
	virtual int handleClass(char *className);
	virtual Java *loadClass(char *className);
};

#endif