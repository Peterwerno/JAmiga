/*
 * File: numbers.cpp
 *
 * Native implementation of number-representation-
 * classes. These are solely implemented
 * natively for performance reasons
 *
 * Version: 1.0
 * Author: Peter Werno
 */

#include "native/java/lang/numbers.h"

#include <string.h>
#include <clib/exec_protos.h>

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
	if(!strcmp(methodName, "toString(Z)Ljava/lang/String;")) return j_toStringZ(callerFrame);
	if(!strcmp(methodName, "valueOf(Ljava/lang/String;)Ljava/lang/Boolean;")) return j_valueOfL(callerFrame);
	if(!strcmp(methodName, "valueOf(Z)Ljava/lang/Boolean;")) return j_valueOfZ(callerFrame);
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

/* j_toStringZ
 *
 * Since 1.4: turn a boolean into a String
 */

unsigned long JBoolean::j_toStringZ(Frame *callerFrame) {
	unsigned long boolVal = callerFrame->pop();
	JString *strCl = (JString *)globalClassStack->getClass("java/lang/String");

	unsigned long newStr = strCl->instantiate();

	if(boolVal == 0L)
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

/* j_valueOfZ
 *
 * since 1.4: Turns a boolean into a Boolean...
 */

unsigned long JBoolean::j_valueOfZ(Frame *callerFrame) {
	unsigned long boolVal = callerFrame->pop();
	unsigned long hashRef = instantiate();
	ObjectInfo *hashInf = globalObjectStack->getObjectInfo(hashRef);
	if(!hashInf) return newException("java/lang/OutOfMemoryError", callerFrame);
	callerFrame->push(hashRef);
	callerFrame->push(boolVal);
	unsigned long err = j_initZ(callerFrame);
	if(err != 0L) return err;
	callerFrame->push(hashRef);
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
	if(!strcmp(methodName, "getDirectionality(C)B")) return j_getDirectionalityC(callerFrame);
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
	if(!strcmp(methodName, "isMirrored(C)Z")) return j_isMirroredC(callerFrame);
	if(!strcmp(methodName, "isSpace(C)Z")) return j_isSpaceC(callerFrame);
	if(!strcmp(methodName, "isSpaceChar(C)Z")) return j_isSpaceCharC(callerFrame);
	if(!strcmp(methodName, "isTitleCase(C)Z")) return j_isTitleCaseC(callerFrame);
	if(!strcmp(methodName, "isUnicodeIdentifierPart(C)Z")) return j_isUnicodeIdentifierPartC(callerFrame);
	if(!strcmp(methodName, "isUnicodeIdentifierStart(C)Z")) return j_isUnicodeIdentifierStartC(callerFrame);
	if(!strcmp(methodName, "isUpperCase(C)Z")) return j_isUpperCaseC(callerFrame);
	if(!strcmp(methodName, "isWhitespace(C)Z")) return j_isWhitespaceC(callerFrame);
	if(!strcmp(methodName, "toLowerCase(C)C")) return j_toLowerCaseC(callerFrame);
	if(!strcmp(methodName, "toString()Ljava/lang/String;")) return j_toString(callerFrame);
	if(!strcmp(methodName, "toString(C)Ljava/lang/String;")) return j_toStringC(callerFrame);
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
		field = objInf->getField("INITIAL_QUOTE_PUNCTUATION");
		if(field) field->setLong(29L);	// COME BACK !!!!
		field = objInf->getField("FINAL_QUOTE_PUNCTUATION");
		if(field) field->setLong(30L);	// COME BACK !!!!
		field = objInf->getField("DIRECTIONALITY_UNDEFINED");
		if(field) field->setLong(-1L);	// COME BACK !!!!
		field = objInf->getField("DIRECTIONALITY_LEFT_TO_RIGHT");
		if(field) field->setLong(0L);	// COME BACK !!!!
		field = objInf->getField("DIRECTIONALITY_RIGHT_TO_LEFT");
		if(field) field->setLong(1L);	// COME BACK !!!!
		field = objInf->getField("DIRECTIONALITY_RIGHT_TO_LEFT_ARABIC");
		if(field) field->setLong(2L);	// COME BACK !!!!
		field = objInf->getField("DIRECTIONALITY_EUROPEAN_NUMBER");
		if(field) field->setLong(3L);	// COME BACK !!!!
		field = objInf->getField("DIRECTIONALITY_EUROPEAN_NUMBER_SEPARATOR");
		if(field) field->setLong(4L);	// COME BACK !!!!
		field = objInf->getField("DIRECTIONALITY_EUROPEAN_NUMBER_TERMINATOR");
		if(field) field->setLong(5L);	// COME BACK !!!!
		field = objInf->getField("DIRECTIONALITY_ARABIC_NUMBER");
		if(field) field->setLong(6L);	// COME BACK !!!!
		field = objInf->getField("DIRECTIONALITY_COMMON_NUMBER_SEPARATOR");
		if(field) field->setLong(7L);	// COME BACK !!!!
		field = objInf->getField("DIRECTIONALITY_NONSPACING_MARK");
		if(field) field->setLong(8L);	// COME BACK !!!!
		field = objInf->getField("DIRECTIONALITY_BOUNDARY_NEUTRAL");
		if(field) field->setLong(9L);	// COME BACK !!!!
		field = objInf->getField("DIRECTIONALITY_PARAGRAPH_SEPARATOR");
		if(field) field->setLong(10L);	// COME BACK !!!!
		field = objInf->getField("DIRECTIONALITY_SEGMENT_SEPARATOR");
		if(field) field->setLong(11L);	// COME BACK !!!!
		field = objInf->getField("DIRECTIONALITY_WHITESPACE");
		if(field) field->setLong(12L);	// COME BACK !!!!
		field = objInf->getField("DIRECTIONALITY_OTHER_NEUTRALS");
		if(field) field->setLong(13L);	// COME BACK !!!!
		field = objInf->getField("DIRECTIONALITY_LEFT_TO_RIGHT_EMBEDDING");
		if(field) field->setLong(14L);	// COME BACK !!!!
		field = objInf->getField("DIRECTIONALITY_LEFT_TO_RIGHT_OVERRIDE");
		if(field) field->setLong(15L);	// COME BACK !!!!
		field = objInf->getField("DIRECTIONALITY_RIGHT_TO_LEFT_EMBEDDING");
		if(field) field->setLong(16L);	// COME BACK !!!!
		field = objInf->getField("DIRECTIONALITY_RIGHT_TO_LEFT_OVERRIDE");
		if(field) field->setLong(17L);	// COME BACK !!!!
		field = objInf->getField("DIRECTIONALITY_POP_DIRECTIONAL_FORMAT");
		if(field) field->setLong(18L);	// COME BACK !!!!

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

/* j_getDirectionalityC
 *
 * Since 1.4: Returns directionality
 */

unsigned long JCharacter::j_getDirectionalityC(Frame *callerFrame) {
	callerFrame->pop();
	callerFrame->push(-1L);	// COME BACK !!!!
	return 0L;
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

/* j_isMirroredC
 *
 * Since 1.4: Returns true, if char is mirrored
 */

unsigned long JCharacter::j_isMirroredC(Frame *callerFrame) {
	callerFrame->pop();
	callerFrame->push(0L);	// COME BACK !!!!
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

/* j_toStringC
 *
 * Since: 1.4: converts a char into a String
 */

unsigned long JCharacter::j_toStringC(Frame *callerFrame) {
	unsigned long chVal = callerFrame->pop();
	unsigned long ownRef = instantiate();
	callerFrame->push(ownRef);
	callerFrame->push(chVal);
	unsigned long err = j_initC(callerFrame);
	if(err != 0L) return err;
	callerFrame->push(ownRef);
	return j_toString(callerFrame);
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
	if(!strcmp(methodName, "compare(DD)I")) return j_compareDD(callerFrame);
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

/* j_compareDD
 *
 * static compares two doubles.
 */

unsigned long JDouble::j_compareDD(Frame *callerFrame) {
	double dbVal2 = 0.0;
	double dbVal1 = 0.0;
	unsigned long *dbPtr = (unsigned long *)&dbVal2;

	dbPtr[1] = callerFrame->pop();
	dbPtr[0] = callerFrame->pop();

	dbPtr = (unsigned long *)&dbVal1;

	dbPtr[1] = callerFrame->pop();
	dbPtr[0] = callerFrame->pop();

	if(dbVal1 < dbVal2)
		callerFrame->push(-1L);
	else if(dbVal1 > dbVal2)
		callerFrame->push(1L);
	else
		callerFrame->push(0L);

	return 0L;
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
	if(!strcmp(methodName, "compare(FF)I")) return j_compareFF(callerFrame);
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

/* j_compareFF
 *
 * Since 1.4: Compares two float-values
 */

unsigned long JFloat::j_compareFF(Frame *callerFrame) {
	float flVal2 = 0.0;
	float flVal1 = 0.0;
	unsigned long *flPtr = (unsigned long *)&flVal2;
	*flPtr = callerFrame->pop();
	flPtr = (unsigned long *)&flVal1;
	*flPtr = callerFrame->pop();

	if(flVal1 < flVal2)
		callerFrame->push(-1L);
	else if(flVal1 > flVal2)
		callerFrame->push(1L);
	else
		callerFrame->push(0L);
	return 0L;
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
