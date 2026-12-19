/*
 * File:    jamiga/jamint/org_jamiga_int_RastPort.c
 * Project: JAmiga
 *
 * Copyright (C) 2003-2004 Peter Werno
 *
 * This library is free software; you can redistribute it and/or
 * modify it under the terms of the GNU Lesser General Public
 * License as published by the Free Software Foundation; either
 * version 2.1 of the License, or (at your option) any later version.
 *
 * This library is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 * Lesser General Public License for more details.
 *
 * You should have received a copy of the GNU Lesser General Public
 * License along with this library; if not, see
 * <https://www.gnu.org/licenses/>.
 *
 * Peter Werno <pwerno@gmx.de>
 *
 */

/*
 * This file contains the implementation of native methods of
 * the class org.jamiga.intuition.RastPort
 */


#include <proto/intuition.h>
#include <proto/graphics.h>
#include <proto/exec.h>

#include "jni.h"
#include "org_jamiga_int_RastPort.h"

extern struct SysBase *SysBase;
extern struct IntuitionBase *IntuitionBase;
extern struct GfxBase *GfxBase;

/**
 * This method sets the drawing color in the rastport
 *
 * Class:   org_jamiga_int_RastPort
 * Method:  nativeSetColor
 * Type:    (II)V
 *
 * @param env (JNIEnv *) the environment
 * @param clazz (jclass) the RastPort class
 * @param rastPortPtr (jint) a pointer to the rastport
 * @param penNumber (jint)
 */
JNIEXPORT void JNICALL Java_org_jamiga_intuition_RastPort_nativeSetColor(JNIEnv *env, jclass clazz, jint rastPortPtr, jint penNumber) {
    struct RastPort *rp = (struct RastPort *)rastPortPtr;

    if(!rp) return;
    SetAPen(rp, penNumber);
}

/**
 * This method moves the rastport to certain coordinates
 *
 * Class:   org_jamiga_int_RastPort
 * Method:  nativeMove
 * Type:    (III)V
 *
 * @param env (JNIEnv *) the environment
 * @param clazz (jclass) the RastPort class
 * @param rastPortPtr (jint) a pointer to the rastport
 * @param x (jint)
 * @param y (jint)
 */
JNIEXPORT void JNICALL Java_org_jamiga_intuition_RastPort_nativeMove(JNIEnv *env, jclass clazz, jint rastPortPtr, jint x, jint y) {
    struct RastPort *rp = (struct RastPort *)rastPortPtr;

    if(!rp) return;
    Move(rp, x, y);
}

/**
 * This method draws a line
 *
 * Class:   org_jamiga_int_RastPort
 * Method:  nativeDraw
 * Type:    (III)V
 *
 * @param env (JNIEnv *) the environment
 * @param clazz (jclass) the RastPort class
 * @param rastPortPtr (jint) a pointer to the rastport
 * @param x (jint)
 * @param y (jint)
 */
JNIEXPORT void JNICALL Java_org_jamiga_intuition_RastPort_nativeDraw(JNIEnv *env, jclass clazz, jint rastPortPtr, jint x, jint y) {
    struct RastPort *rp = (struct RastPort *)rastPortPtr;

    if(!rp) return;
    Draw(rp, x, y);
}

/**
 * This method draws connected lines from the current pen position through
 * a list of points (one call instead of one Draw per point)
 *
 * Class:   org_jamiga_int_RastPort
 * Method:  nativePolyDraw
 * Type:    (I[II)V
 *
 * @param env (JNIEnv *) the environment
 * @param clazz (jclass) the RastPort class
 * @param rastPortPtr (jint) a pointer to the rastport
 * @param xy (jintArray) x0, y0, x1, y1, ...
 * @param nPoints (jint) the number of points
 */
JNIEXPORT void JNICALL Java_org_jamiga_intuition_RastPort_nativePolyDraw(JNIEnv *env, jclass clazz, jint rastPortPtr, jintArray xy, jint nPoints) {
    struct RastPort *rp = (struct RastPort *)rastPortPtr;
    jint buf[64];
    WORD words[64];
    int done, n, i;

    if(!rp || !xy) return;
    for(done = 0; done < nPoints; done += n) {
        n = nPoints - done;
        if(n > 32) n = 32;
        (*env)->GetIntArrayRegion(env, xy, done * 2, n * 2, buf);
        if((*env)->ExceptionOccurred(env)) return;
        for(i = 0; i < n * 2; i++) words[i] = (WORD)buf[i];
        PolyDraw(rp, n, words);
    }
}

/**
 * This method erases a rectangle
 *
 * Class:   org_jamiga_int_RastPort
 * Method:  nativeMove
 * Type:    (IIIII)V
 *
 * @param env (JNIEnv *) the environment
 * @param clazz (jclass) the RastPort class
 * @param rastPortPtr (jint) a pointer to the rastport
 * @param xmin (jint)
 * @param ymin (jint)
 * @param xmax (jint)
 * @param ymax (jint)
 */
JNIEXPORT void JNICALL Java_org_jamiga_intuition_RastPort_nativeEraseRect(JNIEnv *env, jclass clazz, jint rastPortPtr, jint xmin, jint ymin, jint xmax, jint ymax) {
    struct RastPort *rp = (struct RastPort *)rastPortPtr;

    if(!rp) return;
    EraseRect(rp, xmin, ymin, xmax, ymax);
}

/**
 * This method floods
 *
 * Class:   org_jamiga_int_RastPort
 * Method:  nativeFlood
 * Type:    (IIII)V
 *
 * @param env (JNIEnv *) the environment
 * @param clazz (jclass) the RastPort class
 * @param rastPortPtr (jint) a pointer to the rastport
 * @param mode (jint)
 * @param x (jint)
 * @param y (jint)
 */
JNIEXPORT void JNICALL Java_org_jamiga_intuition_RastPort_nativeFlood(JNIEnv *env, jclass clazz, jint rastPortPtr, jint mode, jint x, jint y) {
    struct RastPort *rp = (struct RastPort *)rastPortPtr;

    if(!rp) return;
    Flood(rp, mode, x, y);
}

/**
 * This method fills a rectangle
 *
 * Class:   org_jamiga_int_RastPort
 * Method:  nativeRectFill
 * Type:    (IIIII)V
 *
 * @param env (JNIEnv *) the environment
 * @param clazz (jclass) the RastPort class
 * @param rastPortPtr (jint) a pointer to the rastport
 * @param xmin (jint)
 * @param ymin (jint)
 * @param xmax (jint)
 * @param ymax (jint)
 */
JNIEXPORT void JNICALL Java_org_jamiga_intuition_RastPort_nativeRectFill(JNIEnv *env, jclass clazz, jint rastPortPtr, jint xmin, jint ymin, jint xmax, jint ymax) {
    struct RastPort *rp = (struct RastPort *)rastPortPtr;

    if(!rp) return;
    RectFill(rp, xmin, ymin, xmax, ymax);
}

/**
 * This method draws an ellipse
 *
 * Class:   org_jamiga_int_RastPort
 * Method:  nativeMove
 * Type:    (IIIII)V
 *
 * @param env (JNIEnv *) the environment
 * @param clazz (jclass) the RastPort class
 * @param rastPortPtr (jint) a pointer to the rastport
 * @param cx (jint)
 * @param cy (jint)
 * @param radx (jint)
 * @param rady (jint)
 */
JNIEXPORT void JNICALL Java_org_jamiga_intuition_RastPort_nativeDrawEllipse(JNIEnv *env, jclass clazz, jint rastPortPtr, jint cx, jint cy, jint radx, jint rady) {
    struct RastPort *rp = (struct RastPort *)rastPortPtr;

    if(!rp) return;
    DrawEllipse(rp, cx, cy, radx, rady);
}

/**
 * This method draws a string
 *
 * Class:   org_jamiga_int_RastPort
 * Method:  nativeDrawString
 * Type:    (ILjava/lang/String;II)V
 *
 * @param env (JNIEnv *) the environment
 * @param clazz (jclass) the RastPort class
 * @param rastPortPtr (jint) a pointer to the rastport
 * @param Text (jstring)
 * @param x (jint)
 * @param y (jint)
 */
JNIEXPORT void JNICALL Java_org_jamiga_intuition_RastPort_nativeDrawString(JNIEnv *env, jclass clazz, jint rastPortPtr, jstring text, jint x, jint y) {
    struct RastPort *rp = (struct RastPort *)rastPortPtr;
    char *textContent;
    int length;

    if(!rp) return;

    length = (*env)->GetStringUTFLength(env, text);
    textContent = (char *)((*env)->GetStringUTFChars(env, text, NULL));

    Move(rp, x, y);
    Text(rp, (CONST_STRPTR)textContent, length);

    (*env)->ReleaseStringUTFChars(env, text, textContent);
}

/**
 * This method changes the font of the rastport
 *
 * Class:   org_jamiga_int_RastPort
 * Method:  nativeSetFont
 * Type:    (II)V
 *
 * @param env (JNIEnv *) the environment
 * @param clazz (jclass) the RastPort class
 * @param rastPortPtr (jint) a pointer to the rastport structure
 * @param textFontPtr (jint) a pointer to the textfont structure
 */
JNIEXPORT void JNICALL Java_org_jamiga_intuition_RastPort_nativeSetFont(JNIEnv *env, jclass clazz, jint rastPortPtr, jint textFontPtr) {
    SetFont((struct RastPort *)rastPortPtr, (struct TextFont *)textFontPtr);
}

/**
 * This method releases a previously allocated area buffer
 *
 * Class:   org_jamiga_int_RastPort
 * Method:  nativeReleaseAreaBuffer
 * Type:    (I)V
 * STATIC METHOD
 *
 * @param env (JNIEnv *) the environment
 * @param clazz (jclass) the RastPort class
 * @param areaBuffer (jint) a pointer to the buffer
 */
JNIEXPORT void JNICALL Java_org_jamiga_intuition_RastPort_nativeReleaseAreaBuffer(JNIEnv *env, jclass clazz, jint areaBuffer) {
//    if(areaBuffer) FreeVec((unsigned short *)areaBuffer);
}

/**
 * This method initializes the area info and allocates all required
 * memory.
 *
 * Class:   org_jamiga_int_RastPort
 * Method:  nativeAreaInit
 * Type:    (II)I
 *
 * @param env (JNIEnv *) the environment
 * @param clazz (jclass) the RastPort class
 * @param rastPortPtr (jint) a pointer to the rastport
 * @param size (jint) the size of the buffer
 * @return the buffer
 */
JNIEXPORT jint JNICALL Java_org_jamiga_intuition_RastPort_nativeAreaInit(JNIEnv *env, jclass clazz, int rastPortPtr, int size) {
    struct RastPort *rp = (struct RastPort *)rastPortPtr;
//    unsigned short *buffer = AllocVec(sizeof(short) * 5 * size, MEMF_PUBLIC);

//    if(!buffer) return 0;

    // Alloc memory first
/*    if(!rp->AreaInfo) {
        rp->AreaInfo = AllocVec(sizeof(struct AreaInfo), MEMF_PUBLIC);
        if(!rp->AreaInfo) {
            FreeVec(buffer);
            return 0;
        }
    }*/

    // Now initialize area structure
/*    InitArea(rp->AreaInfo, buffer, size);

    return (jint)buffer; */
    return 1;
}

/**
 * This method defines a new starting point in the area vector buffer
 *
 * Class:   org_jamiga_int_RastPort
 * Method:  nativeAreaMove
 * Type:    (III)V
 *
 * @param env (JNIEnv *) the environment
 * @param clazz (jclass) the RastPort class
 * @param rastPortPtr (jint) a pointer to the rastport
 * @param x (jint) the x coordinate
 * @param y (jint) the y coordinate
 */
JNIEXPORT void JNICALL Java_org_jamiga_intuition_RastPort_nativeAreaMove(JNIEnv *env, jclass clazz, jint rastPortPtr, jint x, jint y) {
    struct RastPort *rp = (struct RastPort *)rastPortPtr;

//    AreaMove(rp, x, y);
}

/**
 * This method draws a line in the area vector table
 *
 * Class:   org_jamiga_int_RastPort
 * Method:  nativeAreaDraw
 * Type:    (III)V
 *
 * @param env (JNIEnv *) the environment
 * @param clazz (jclass) the RastPort class
 * @param rastPortPtr (jint) a pointer to the rastport
 * @param x (jint) the x coordinate
 * @param y (jint) the y coordinate
 */
JNIEXPORT void JNICALL Java_org_jamiga_intuition_RastPort_nativeAreaDraw(JNIEnv *env, jclass clazz, jint rastPortPtr, jint x, jint y) {
    struct RastPort *rp = (struct RastPort *)rastPortPtr;

//    AreaDraw(rp, x, y);
}

/**
 * This method draws an ellipse in the area vector table
 *
 * Class:   org_jamiga_int_RastPort
 * Method:  nativeAreaEllipse
 * Type:    (IIIII)V
 *
 * @param env (JNIEnv *) the environment
 * @param clazz (jclass) the RastPort class
 * @param rastPortPtr (jint) a pointer to the rastport
 * @param x (jint) the x coordinate
 * @param y (jint) the y coordinate
 * @param radX (jint) the x radius
 * @param radY (jint) the y radius
 */
JNIEXPORT void JNICALL Java_org_jamiga_intuition_RastPort_nativeAreaEllipse(JNIEnv *env, jclass clazz, jint rastPortPtr, jint x, jint y, jint radX, jint radY) {
    struct RastPort *rp = (struct RastPort *)rastPortPtr;

//    AreaEllipse(rp, x, y, radX, radY);
}

/**
 * This method finalizes and renders the area
 *
 * Class:   org_jamiga_int_RastPort
 * Method:  nativeAreaEnd
 * Type:    (I)V
 *
 * @param env (JNIEnv *) the environment
 * @param clazz (jclass) the RastPort class
 * @param rastPortPtr (jint) a pointer to the rastport
 */
JNIEXPORT void JNICALL Java_org_jamiga_intuition_RastPort_nativeAreaEnd(JNIEnv *env, jclass clazz, jint rastPortPtr) {
    struct RastPort *rp = (struct RastPort *)rastPortPtr;

//    AreaEnd(rp);
}


