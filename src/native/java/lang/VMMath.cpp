/*
 * File:    native/java/lang/VMMath.cpp
 * Project: JAmiga
 *
 * Copyright (C) 2003-2004 Peter Werno
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program; if not, write to the Free Software
 * Foundation, Inc., 59 Temple Place, Suite 330, Boston, MA  02111-1307  USA
 *
 * Peter Werno
 * Alpenroderstr. 26
 * 65936 Frankfurt
 * Germany
 *
 * info -at- jamiga -dot- org
 */


/*
 * native implementation of the VMMath class
 */

#include <math.h>
#include <stdlib.h>
#include "VMMath.h"
#include "StringRepository.h"
#include "Stack.h"
#include "AmigaSpec.h"

#ifdef __AMIGA__
#ifndef PI
#define PI 3.1415
#endif
#endif

JMath::JMath() : Java(){
    load("java/lang/Math.class");

    ref_clinit = globalStringRepository->addString("<clinit>()V");
    ref_absD = globalStringRepository->addString("abs(D)D");
    ref_absF = globalStringRepository->addString("abs(F)F");
    ref_absI = globalStringRepository->addString("abs(I)I");
    ref_absJ = globalStringRepository->addString("abs(J)J");
    ref_acosD = globalStringRepository->addString("acos(D)D");
    ref_asinD = globalStringRepository->addString("asin(D)D");
    ref_atanD = globalStringRepository->addString("atan(D)D");
    ref_atan2DD = globalStringRepository->addString("atan2(DD)D");
    ref_ceilD = globalStringRepository->addString("ceil(D)D");
    ref_cosD = globalStringRepository->addString("cos(D)D");
    ref_expD = globalStringRepository->addString("exp(D)D");
    ref_floorD = globalStringRepository->addString("floor(D)D");
    ref_IEEEremainderDD = globalStringRepository->addString("IEEEremainder(DD)D");
    ref_logD = globalStringRepository->addString("log(D)D");
    ref_maxDD = globalStringRepository->addString("max(DD)D");
    ref_maxFF = globalStringRepository->addString("max(FF)F");
    ref_maxII = globalStringRepository->addString("max(II)I");
    ref_maxJJ = globalStringRepository->addString("max(JJ)J");
    ref_minDD = globalStringRepository->addString("min(DD)D");
    ref_minFF = globalStringRepository->addString("min(FF)F");
    ref_minII = globalStringRepository->addString("min(II)I");
    ref_minJJ = globalStringRepository->addString("min(JJ)J");
    ref_powDD = globalStringRepository->addString("pow(DD)D");
    ref_random = globalStringRepository->addString("random()D");
    ref_rintD = globalStringRepository->addString("rint(D)D");
    ref_roundD = globalStringRepository->addString("round(D)J");
    ref_roundF = globalStringRepository->addString("round(F)I");
    ref_sinD = globalStringRepository->addString("sin(D)D");
    ref_sqrtD = globalStringRepository->addString("sqrt(D)D");
    ref_tanD = globalStringRepository->addString("tan(D)D");
    ref_toDegreesD = globalStringRepository->addString("toDegrees(D)D");
    ref_toRadiansD = globalStringRepository->addString("toRadians(D)D");
}

JMath::JMath(int noLoad) : Java() {
    // Do nothing!!
}


JMath::~JMath() {
    // Do nothing (yet)
}

unsigned long JMath::runMethod(int methodNum, Frame *callerFrame) {
    if(!(status & JAVA_STATUS_INITIALIZED)) initialize();
#ifdef JDEBUG
    if(debug) {
        Forbid();
        printf("Running JMath::%s\n", methodName);
        Permit();
    }
#endif
    if(methodNum == ref_clinit) return j_clinit(callerFrame);
    if(methodNum == ref_absD) return j_absD(callerFrame);
    if(methodNum == ref_absF) return j_absF(callerFrame);
    if(methodNum == ref_absI) return j_absI(callerFrame);
    if(methodNum == ref_absJ) return j_absJ(callerFrame);
    if(methodNum == ref_acosD) return j_acosD(callerFrame);
    if(methodNum == ref_asinD) return j_asinD(callerFrame);
    if(methodNum == ref_atanD) return j_atanD(callerFrame);
    if(methodNum == ref_atan2DD) return j_atan2DD(callerFrame);
    if(methodNum == ref_ceilD) return j_ceilD(callerFrame);
    if(methodNum == ref_cosD) return j_cosD(callerFrame);
    if(methodNum == ref_expD) return j_expD(callerFrame);
    if(methodNum == ref_floorD) return j_floorD(callerFrame);
    if(methodNum == ref_IEEEremainderDD) return j_IEEEremainderDD(callerFrame);
    if(methodNum == ref_logD) return j_logD(callerFrame);
    if(methodNum == ref_maxDD) return j_maxDD(callerFrame);
    if(methodNum == ref_maxFF) return j_maxFF(callerFrame);
    if(methodNum == ref_maxII) return j_maxII(callerFrame);
    if(methodNum == ref_maxJJ) return j_maxJJ(callerFrame);
    if(methodNum == ref_minDD) return j_minDD(callerFrame);
    if(methodNum == ref_minFF) return j_minFF(callerFrame);
    if(methodNum == ref_minII) return j_minII(callerFrame);
    if(methodNum == ref_minJJ) return j_minJJ(callerFrame);
    if(methodNum == ref_powDD) return j_powDD(callerFrame);
    if(methodNum == ref_random) return j_random(callerFrame);
    if(methodNum == ref_rintD) return j_rintD(callerFrame);
    if(methodNum == ref_roundD) return j_roundD(callerFrame);
    if(methodNum == ref_roundF) return j_roundF(callerFrame);
    if(methodNum == ref_sinD) return j_sinD(callerFrame);
    if(methodNum == ref_sqrtD) return j_sqrtD(callerFrame);
    if(methodNum == ref_tanD) return j_tanD(callerFrame);
    if(methodNum == ref_toDegreesD) return j_toDegreesD(callerFrame);
    if(methodNum == ref_toRadiansD) return j_toRadiansD(callerFrame);
    return Java::runMethod(methodNum, callerFrame);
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
        ObjectField *field = objInf->getField(globalStringRepository->addString("E"));
        if(field) field->setQWord(dbPtr[0], dbPtr[1]);
#ifdef __AMIGA__
            dbVal = PI;
#else
            dbVal = 3.1415;
#endif
        field = objInf->getField(globalStringRepository->addString("PI"));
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
	 double dbVal = rand() / (32768.0 * 65536.0);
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

#ifdef __AMIGA__
    dbVal = dbVal * 180.0 / PI;
#else
    dbVal = dbVal * 180.0 / 3.1415;
#endif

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

#ifdef __AMIGA__
    dbVal = dbVal * PI / 180.0;
#else
    dbVal = dbVal * 3.1415 / 180.0;
#endif

    callerFrame->push(dbPtr[0]);
    callerFrame->push(dbPtr[1]);
    return 0L;
}

