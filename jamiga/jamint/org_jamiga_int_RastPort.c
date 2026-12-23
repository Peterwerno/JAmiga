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
#include <graphics/gfxmacros.h>
#include <graphics/rastport.h>
#include <graphics/layers.h>
#include <proto/layers.h>
#include <proto/exec.h>

#include "jni.h"
#include "org_jamiga_int_RastPort.h"

extern struct SysBase *SysBase;
extern struct IntuitionBase *IntuitionBase;
extern struct GfxBase *GfxBase;
extern struct Library *LayersBase;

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
    const jchar *chars;
    char buf[128];
    int length, done, n, i;

    if(!rp || !text) return;

    length = (*env)->GetStringLength(env, text);
    chars = (*env)->GetStringChars(env, text, NULL);
    if(!chars) return;

    // AWT draws only the letters, not a box behind them
    SetDrMd(rp, JAM1 | (rp->DrawMode & COMPLEMENT));
    Move(rp, x, y);
    // Text() takes the Amiga's character set (ISO 8859-1), not UTF-8
    for(done = 0; done < length; done += n) {
        n = length - done;
        if(n > sizeof(buf)) n = sizeof(buf);
        for(i = 0; i < n; i++) buf[i] = chars[done + i] < 256 ? (char)chars[done + i] : '?';
        Text(rp, (CONST_STRPTR)buf, n);
    }

    (*env)->ReleaseStringChars(env, text, chars);
}

/**
 * This method draws a string in another font and style
 *
 * Class:   org_jamiga_int_RastPort
 * Method:  nativeDrawStyled
 * Type:    (IIILjava/lang/String;II)V
 *
 * @param env (JNIEnv *) the environment
 * @param clazz (jclass) the RastPort class
 * @param rastPortPtr (jint) a pointer to the rastport
 * @param textFontPtr (jint) the font, 0: the one that the rastport has
 * @param style (jint) FSF_BOLD, FSF_ITALIC
 * @param text (jstring)
 * @param x (jint)
 * @param y (jint)
 */
JNIEXPORT void JNICALL Java_org_jamiga_intuition_RastPort_nativeDrawStyled(JNIEnv *env, jclass clazz, jint rastPortPtr, jint textFontPtr, jint style, jstring text, jint x, jint y) {
    struct RastPort *rp = (struct RastPort *)rastPortPtr;
    struct TextFont *old;

    if(!rp) return;
    old = rp->Font;
    if(textFontPtr) SetFont(rp, (struct TextFont *)textFontPtr);
    SetSoftStyle(rp, style, FSF_BOLD | FSF_ITALIC);
    Java_org_jamiga_intuition_RastPort_nativeDrawString(env, clazz, rastPortPtr, text, x, y);
    SetSoftStyle(rp, 0, FSF_BOLD | FSF_ITALIC);
    if(textFontPtr) SetFont(rp, old);
}

/**
 * This method changes to drawing that turns bits over, and back
 *
 * Class:   org_jamiga_int_RastPort
 * Method:  nativeSetXor
 * Type:    (II)V
 *
 * @param env (JNIEnv *) the environment
 * @param clazz (jclass) the RastPort class
 * @param rastPortPtr (jint) a pointer to the rastport
 * @param planes (jint) the planes to change, 0: normal drawing
 */
JNIEXPORT void JNICALL Java_org_jamiga_intuition_RastPort_nativeSetXor(JNIEnv *env, jclass clazz, jint rastPortPtr, jint planes) {
    struct RastPort *rp = (struct RastPort *)rastPortPtr;
    SetDrMd(rp, planes ? COMPLEMENT : JAM1);
    SetWriteMask(rp, planes ? planes : 0xFF);
}

/**
 * This method limits all drawing to a rectangle. The clip region belongs
 * to the window's layer, so it must be taken away again (xmax < xmin)
 * before anything else is drawn and before the window closes.
 *
 * Class:   org_jamiga_int_RastPort
 * Method:  nativeSetClip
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
JNIEXPORT void JNICALL Java_org_jamiga_intuition_RastPort_nativeSetClip(JNIEnv *env, jclass clazz, jint rastPortPtr, jint xmin, jint ymin, jint xmax, jint ymax) {
    struct RastPort *rp = (struct RastPort *)rastPortPtr;
    struct Region *region = NULL, *old;

    if(!rp || !rp->Layer || !LayersBase) return;
    if(xmax >= xmin && ymax >= ymin) {
        struct Rectangle rect;
        rect.MinX = xmin;
        rect.MinY = ymin;
        rect.MaxX = xmax;
        rect.MaxY = ymax;
        region = NewRegion();
        if(!region) return;
        if(!OrRectRegion(region, &rect)) {
            DisposeRegion(region);
            return;
        }
    }
    old = InstallClipRegion(rp->Layer, region);
    if(old) DisposeRegion(old);
}

/**
 * This method moves the content of a rectangle up or down; the part that
 * comes free is cleared
 *
 * Class:   org_jamiga_int_RastPort
 * Method:  nativeScroll
 * Type:    (IIIIIII)V
 *
 * @param env (JNIEnv *) the environment
 * @param clazz (jclass) the RastPort class
 * @param rastPortPtr (jint) a pointer to the rastport
 * @param dx (jint) by how many pixels, to the left when positive
 * @param dy (jint) by how many lines, up when positive
 * @param xmin (jint)
 * @param ymin (jint)
 * @param xmax (jint)
 * @param ymax (jint)
 */
JNIEXPORT void JNICALL Java_org_jamiga_intuition_RastPort_nativeScroll(JNIEnv *env, jclass clazz, jint rastPortPtr, jint dx, jint dy, jint xmin, jint ymin, jint xmax, jint ymax) {
    struct RastPort *rp = (struct RastPort *)rastPortPtr;

    if(!rp) return;
    ScrollRaster(rp, dx, dy, xmin, ymin, xmax, ymax);
}

/**
 * This method copies a rectangle to another place
 *
 * Class:   org_jamiga_int_RastPort
 * Method:  nativeCopy
 * Type:    (IIIIIII)V
 *
 * @param env (JNIEnv *) the environment
 * @param clazz (jclass) the RastPort class
 * @param rastPortPtr (jint) a pointer to the rastport
 * @param x (jint)
 * @param y (jint)
 * @param w (jint)
 * @param h (jint)
 * @param toX (jint)
 * @param toY (jint)
 */
JNIEXPORT void JNICALL Java_org_jamiga_intuition_RastPort_nativeCopy(JNIEnv *env, jclass clazz, jint rastPortPtr, jint x, jint y, jint w, jint h, jint toX, jint toY) {
    struct RastPort *rp = (struct RastPort *)rastPortPtr;

    if(!rp) return;
    ClipBlit(rp, x, y, rp, toX, toY, w, h, 0xC0);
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

/*
 * Area fill (AreaMove/AreaDraw/AreaEllipse/AreaEnd). Each fill gets its
 * own AreaInfo, vector buffer and TmpRas, installed in the RastPort from
 * nativeAreaInit() to nativeReleaseAreaBuffer(); the previous ones are
 * put back then. The TmpRas is as large as the layer (or bitmap): the
 * Java side clips the shapes to it, so AreaEnd() never needs more.
 */
/* 16 x 16 bit multiply without libnix's __mulsi3: in a library that
 * would call utility.library through an unset UtilityBase */
static ULONG Mul16(UWORD a, UWORD b) {
    ULONG r = a;
#if defined(__mc68000__) || defined(__m68k__)
    __asm__("mulu.w %1,%0" : "+d"(r) : "d"(b));
#else
    r *= b;
#endif
    return r;
}

struct JamAreaBuffer {
    struct AreaInfo ai;
    struct TmpRas tr;
    struct RastPort *rp;
    struct AreaInfo *oldAreaInfo;
    struct TmpRas *oldTmpRas;
    WORD *vectors;
    PLANEPTR plane;
    UWORD planeWidth, planeHeight;
};

/**
 * This method releases an area buffer and puts back the RastPort's
 * previous AreaInfo and TmpRas
 *
 * Class:   org_jamiga_int_RastPort
 * Method:  nativeReleaseAreaBuffer
 * Type:    (I)V
 *
 * @param env (JNIEnv *) the environment
 * @param clazz (jclass) the RastPort class
 * @param areaBuffer (jint) a pointer to the buffer
 */
JNIEXPORT void JNICALL Java_org_jamiga_intuition_RastPort_nativeReleaseAreaBuffer(JNIEnv *env, jclass clazz, jint areaBuffer) {
    struct JamAreaBuffer *ab = (struct JamAreaBuffer *)areaBuffer;
    if(!ab) return;
    if(ab->rp && ab->rp->AreaInfo == &ab->ai) {
        ab->rp->AreaInfo = ab->oldAreaInfo;
        ab->rp->TmpRas = ab->oldTmpRas;
    }
    if(ab->plane) FreeRaster(ab->plane, ab->planeWidth, ab->planeHeight);
    if(ab->vectors) FreeVec(ab->vectors);
    FreeVec(ab);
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
 * @param size (jint) the number of vectors
 * @return the buffer (0 when out of memory)
 */
JNIEXPORT jint JNICALL Java_org_jamiga_intuition_RastPort_nativeAreaInit(JNIEnv *env, jclass clazz, int rastPortPtr, int size) {
    struct RastPort *rp = (struct RastPort *)rastPortPtr;
    struct JamAreaBuffer *ab;
    int w, h;

    if(!rp || size < 1) return 0;
    if(rp->Layer) {
        w = rp->Layer->bounds.MaxX - rp->Layer->bounds.MinX + 1;
        h = rp->Layer->bounds.MaxY - rp->Layer->bounds.MinY + 1;
    }
    else if(rp->BitMap) {
        w = GetBitMapAttr(rp->BitMap, BMA_WIDTH);
        h = GetBitMapAttr(rp->BitMap, BMA_HEIGHT);
    }
    else return 0;
    if(w < 1 || h < 1) return 0;

    ab = AllocVec(sizeof(struct JamAreaBuffer), MEMF_PUBLIC | MEMF_CLEAR);
    if(!ab) return 0;
    // AreaEllipse needs 2 entries, AreaEnd one more: 5 bytes per vector
    ab->vectors = AllocVec(((size + 4) << 2) + (size + 4) + 4, MEMF_PUBLIC | MEMF_CLEAR);
    ab->plane = AllocRaster(w, h);
    if(!ab->vectors || !ab->plane) {
        if(ab->plane) FreeRaster(ab->plane, w, h);
        if(ab->vectors) FreeVec(ab->vectors);
        FreeVec(ab);
        return 0;
    }
    ab->planeWidth = w;
    ab->planeHeight = h;
    InitArea(&ab->ai, ab->vectors, size + 4);
    InitTmpRas(&ab->tr, ab->plane, Mul16(h, ((w + 15) >> 3) & 0xFFFE));   // RASSIZE(w, h)
    ab->rp = rp;
    ab->oldAreaInfo = rp->AreaInfo;
    ab->oldTmpRas = rp->TmpRas;
    rp->AreaInfo = &ab->ai;
    rp->TmpRas = &ab->tr;
    return (jint)ab;
}

/**
 * This method defines a new starting point in the area vector buffer
 *
 * Class:   org_jamiga_int_RastPort
 * Method:  nativeAreaMove
 * Type:    (III)V
 */
JNIEXPORT void JNICALL Java_org_jamiga_intuition_RastPort_nativeAreaMove(JNIEnv *env, jclass clazz, jint rastPortPtr, jint x, jint y) {
    struct RastPort *rp = (struct RastPort *)rastPortPtr;
    if(rp->AreaInfo) AreaMove(rp, x, y);
}

/**
 * This method draws a line in the area vector table
 *
 * Class:   org_jamiga_int_RastPort
 * Method:  nativeAreaDraw
 * Type:    (III)V
 */
JNIEXPORT void JNICALL Java_org_jamiga_intuition_RastPort_nativeAreaDraw(JNIEnv *env, jclass clazz, jint rastPortPtr, jint x, jint y) {
    struct RastPort *rp = (struct RastPort *)rastPortPtr;
    if(rp->AreaInfo) AreaDraw(rp, x, y);
}

/**
 * This method draws an ellipse in the area vector table
 *
 * Class:   org_jamiga_int_RastPort
 * Method:  nativeAreaEllipse
 * Type:    (IIIII)V
 */
JNIEXPORT void JNICALL Java_org_jamiga_intuition_RastPort_nativeAreaEllipse(JNIEnv *env, jclass clazz, jint rastPortPtr, jint x, jint y, jint radX, jint radY) {
    struct RastPort *rp = (struct RastPort *)rastPortPtr;
    if(rp->AreaInfo) AreaEllipse(rp, x, y, radX, radY);
}

/**
 * This method finalizes and renders the area
 *
 * Class:   org_jamiga_int_RastPort
 * Method:  nativeAreaEnd
 * Type:    (I)V
 */
JNIEXPORT void JNICALL Java_org_jamiga_intuition_RastPort_nativeAreaEnd(JNIEnv *env, jclass clazz, jint rastPortPtr) {
    struct RastPort *rp = (struct RastPort *)rastPortPtr;
    if(rp->AreaInfo && rp->TmpRas) AreaEnd(rp);
}


