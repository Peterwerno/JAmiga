/*
 * File: numbers.h
 *
 * Contains definition for classes that are implemented
 * natively that deal with numbers, such as
 * java.lang.Double, etc.
 *
 * Version: 1.0
 * Author: Peter Werno
 */

#ifndef JAVA_LANG_NUMBERS_H
#define JAVA_LANG_NUMBERS_H

#include "Java.h"
#include "Stack.h"
#include "java_lang.h"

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
	virtual unsigned long j_toStringZ(Frame *callerFrame);
	virtual unsigned long j_valueOfL(Frame *callerFrame);
	virtual unsigned long j_valueOfZ(Frame *callerFrame);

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
	virtual unsigned long j_getDirectionalityC(Frame *callerFrame);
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
	virtual unsigned long j_isMirroredC(Frame *callerFrame);
	virtual unsigned long j_isSpaceC(Frame *callerFrame);
	virtual unsigned long j_isSpaceCharC(Frame *callerFrame);
	virtual unsigned long j_isTitleCaseC(Frame *callerFrame);
	virtual unsigned long j_isUnicodeIdentifierPartC(Frame *callerFrame);
	virtual unsigned long j_isUnicodeIdentifierStartC(Frame *callerFrame);
	virtual unsigned long j_isUpperCaseC(Frame *callerFrame);
	virtual unsigned long j_isWhitespaceC(Frame *callerFrame);
	virtual unsigned long j_toLowerCaseC(Frame *callerFrame);
	virtual unsigned long j_toString(Frame *callerFrame);
	virtual unsigned long j_toStringC(Frame *callerFrame);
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
	virtual unsigned long j_compareDD(Frame *callerFrame);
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
	virtual unsigned long j_compareFF(Frame *callerFrame);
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

#endif