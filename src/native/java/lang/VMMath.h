/*
 * File:    native/java/lang/VMMath.h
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
 * Declaration of native methods of java.lang.Math class
 */

#ifndef JAVA_LANG_MATH_H
#define JAVA_LANG_MATH_H

#include "Java.h"

class JMath : public Java {
protected:
    int ref_clinit;
    int ref_absD;
    int ref_absF;
    int ref_absI;
    int ref_absJ;
    int ref_acosD;
    int ref_asinD;
    int ref_atanD;
    int ref_atan2DD;
    int ref_ceilD;
    int ref_cosD;
    int ref_expD;
    int ref_floorD;
    int ref_IEEEremainderDD;
    int ref_logD;
    int ref_maxDD;
    int ref_maxFF;
    int ref_maxII;
    int ref_maxJJ;
    int ref_minDD;
    int ref_minFF;
    int ref_minII;
    int ref_minJJ;
    int ref_powDD;
    int ref_random;
    int ref_rintD;
    int ref_roundD;
    int ref_roundF;
    int ref_sinD;
    int ref_sqrtD;
    int ref_tanD;
    int ref_toDegreesD;
    int ref_toRadiansD;
    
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
    
    virtual unsigned long runMethod(int methodNum, Frame *callerFrame);
};

#endif
