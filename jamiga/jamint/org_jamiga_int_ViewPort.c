/*
 * File:    gui/jamint/org_jamiga_int_ViewPort.c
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
 * This file contains the implementation of native methods of
 * the class org.jamiga.intuition.ViewPort
 */

#include "org_jamiga_int_ViewPort.h"
#include "jni.h"

#include <proto/graphics.h>

extern struct GfxBase *GfxBase;

/**
 * This method obtains a pen for a given rgb composition
 *
 * Class:   org_jamiga_int_Pen
 * Method:  nativeGetPen
 * Type:    (IIII)Lorg/jamiga/intuition/Pen;
 *
 * @param env (JNIEnv *) the environment
 * @param clazz (jclass) the ViewPort class
 * @param viewPortPtr (jint)
 * @param r (jint)
 * @param g (jint)
 * @param b (jint)
 * @return a new Pen object (jobject)
 */
JNIEXPORT jobject JNICALL Java_org_jamiga_intuition_ViewPort_nativeGetPen(JNIEnv *env, jclass clazz, jint viewPortPtr, jint r, jint g, jint b) {
    struct ViewPort *vp = (struct ViewPort *)viewPortPtr;
    jclass penCl = ((*env)->FindClass)(env, "org/jamiga/intuition/Pen");
    jmethodID method;
    jobject retVal = NULL;
    int penNumber = 0;


    if(vp && penCl) {
        method = (*env)->GetMethodID(env, penCl, "<init>", "(I)V");
        if(method) {
            r <<= 24;
            g <<= 24;
            b <<= 24;
            penNumber = FindColor(vp->ColorMap, r, g, b, -1);

            retVal = ((*env)->NewObject)(env, penCl, method, (jint)penNumber);
        }
    }

    return retVal;
}



