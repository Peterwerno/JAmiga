/*
 * File:    gui/jamint/de_jamiga_int_Screen.c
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
 * the class de.jamiga.intuition.Screen
 */


#include <proto/intuition.h>
#include <proto/graphics.h>
#include <proto/gadtools.h>
#include <proto/exec.h>
#include <intuition/imageclass.h>

#include "jni.h"
#include "de_jamiga_int_Screen.h"

/* (JNI has a function of the same name) */
#ifdef __amigaos4__
#define NEW_OBJECT	IIntuition->NewObjectA
#else
#define NEW_OBJECT	NewObjectA
#endif

extern struct ExecBase *SysBase;
extern struct IntuitionBase *IntuitionBase;
extern struct GfxBase *GfxBase;
extern struct Library *GadToolsBase;

/**
 * This method obtains the Workbench screen data
 *
 * Class:   de_jamiga_int_Screen
 * Method:  obtainWorkbenchScreen
 * Type:    ()V
 *
 * @param env (JNIEnv *) the environment
 * @param obj (jobject) the method class (static method)
 */
JNIEXPORT void JNICALL Java_de_jamiga_intuition_Screen_obtainWorkbenchScreen(JNIEnv *env, jobject obj) {
    jclass scrCl = ((*env)->FindClass)(env, "de/jamiga/intuition/Screen");
    jfieldID field;
    jstring title;
    struct Screen *scr = LockPubScreen(NULL);

    if(scr) {
        field = (*env)->GetFieldID(env, scrCl, "x", "I");
        (*env)->SetIntField(env, obj, field, (int)scr->LeftEdge);
        field = (*env)->GetFieldID(env, scrCl, "y", "I");
        (*env)->SetIntField(env, obj, field, (int)scr->TopEdge);
        field = (*env)->GetFieldID(env, scrCl, "width", "I");
        (*env)->SetIntField(env, obj, field, (int)scr->Width);
        field = (*env)->GetFieldID(env, scrCl, "height", "I");
        (*env)->SetIntField(env, obj, field, (int)scr->Height);
        field = (*env)->GetFieldID(env, scrCl, "title", "Ljava/lang/String;");
        title = (*env)->NewStringUTF(env, scr->Title);
        (*env)->SetObjectField(env, obj, field, title);
    }

    UnlockPubScreen(NULL, scr);
}

/**
 * This method opens a new screen
 *
 * Class:   de_jamiga_int_Screen
 * Method:  openScreen
 * Type:    ()I
 *
 * @param env (JNIEnv *) the environment
 * @param obj (jobject) the "this" object
 * @return the screen structure pointer (jint)
 */
JNIEXPORT jint JNICALL Java_de_jamiga_intuition_Screen_openScreen(JNIEnv *env, jobject obj) {
    jclass scrCl = ((*env)->FindClass)(env, "de/jamiga/intuition/Screen");
    jfieldID field;
    struct NewScreen newScr;
    char *title;
    jstring jttl;
    jobject font;
    int i, length;
    char *ttlsrc;

    field = (*env)->GetFieldID(env, scrCl, "x", "I");
    newScr.LeftEdge = (*env)->GetIntField(env, obj, field);
    field = (*env)->GetFieldID(env, scrCl, "y", "I");
    newScr.TopEdge = (*env)->GetIntField(env, obj, field);
    field = (*env)->GetFieldID(env, scrCl, "width", "I");
    newScr.Width = (*env)->GetIntField(env, obj, field);
    field = (*env)->GetFieldID(env, scrCl, "height", "I");
    newScr.Height = (*env)->GetIntField(env, obj, field);
    field = (*env)->GetFieldID(env, scrCl, "depth", "I");
    newScr.Depth = (*env)->GetIntField(env, obj, field);
    newScr.ViewModes = HIRES; // COME BACK !!!!
    field = (*env)->GetFieldID(env, scrCl, "type", "I");
    newScr.Type = (*env)->GetIntField(env, obj, field);

    // Get FONT
    field = (*env)->GetFieldID(env, scrCl, "font", "Lde/jamiga/intuition/Font;");
    font = (*env)->GetObjectField(env, obj, field);

    newScr.Font = NULL; // COME BACK !!!!

    // Get Title
    field = (*env)->GetFieldID(env, scrCl, "title", "Ljava/lang/String;");
    jttl = (*env)->GetObjectField(env, obj, field);
    if(jttl) {
        length = (*env)->GetStringUTFLength(env, jttl);
        ttlsrc = (char *)((*env)->GetStringUTFChars(env, jttl, NULL));

        title = AllocVec(length+1, MEMF_PUBLIC);

        for(i=0; i<length; i++) title[i] = ttlsrc[i];
        title[length] = 0;
        (*env)->ReleaseStringUTFChars(env, jttl, ttlsrc);

        newScr.DefaultTitle = title;

        field = (*env)->GetFieldID(env, scrCl, "titlePtr", "I");
        (*env)->SetIntField(env, obj, field, (int)title);
    }
    else
        newScr.DefaultTitle = "";

    newScr.Gadgets = NULL;
    newScr.CustomBitMap = NULL;

    return (jint)OpenScreen(&newScr);
}

/**
 * This method closes a previously opened Screen
 *
 * Class:   de_jamiga_int_Screen
 * Method:  closeScreen
 * Type:    (I)V
 *
 * @param env (JNIEnv *) the environment
 * @param obj (jobject) the "this" object
 * @param screenPtr (jint)
 */
JNIEXPORT void JNICALL Java_de_jamiga_intuition_Screen_closeScreen(JNIEnv *env, jobject obj, jint screenPtr) {
    jclass scrCl = ((*env)->FindClass)(env, "de/jamiga/intuition/Screen");
    jfieldID field;
    char *title;

    if(screenPtr) CloseScreen((struct Screen *)screenPtr);

    // checking title
    field = (*env)->GetFieldID(env, scrCl, "titlePtr", "I");
    title = (char *)((*env)->GetIntField(env, obj, field));

    if(title) FreeVec(title);
}

/**
 * This method returns a new RastPort object for this screen
 *
 * Class:   de_jamiga_int_Screen
 * Method:  nativeGetRastPort
 * Type:    (I)Lde/jamiga/intuition/RastPort;
 *
 * @param env (JNIEnv *) the environment
 * @param obj (jobject) the "this" object
 * @param screenPtr (jint)
 * @return the new rastport (jobject)
 */
JNIEXPORT jobject JNICALL Java_de_jamiga_intuition_Screen_nativeGetRastPort(JNIEnv *env, jobject obj, jint screenPtr) {
    struct Screen *scr = (struct Screen *)screenPtr;
    jclass rpCl = ((*env)->FindClass)(env, "de/jamiga/intuition/RastPort");
    jmethodID method;
    jobject retVal = NULL;

    if(scr && rpCl) {
        method = (*env)->GetMethodID(env, rpCl, "<init>", "(ILde/jamiga/intuition/Drawable;)V");
        if(method) retVal = ((*env)->NewObject)(env, rpCl, method, (int)&(scr->RastPort), obj);
    }

    return retVal;
}

/**
 * This method returns a new ViewPort object for this screen
 *
 * Class:   de_jamiga_int_Screen
 * Method:  nativeGetViewPort
 * Type:    (I)Lde/jamiga/intuition/ViewPort;
 *
 * @param env (JNIEnv *) the environment
 * @param obj (jobject) the "this" object
 * @param screenPtr (jint)
 * @return the new viewport (jobject)
 */
JNIEXPORT jobject JNICALL Java_de_jamiga_intuition_Screen_nativeGetViewPort(JNIEnv *env, jobject obj, jint screenPtr) {
    struct Screen *scr = (struct Screen *)screenPtr;
    // 0 stands for the Workbench screen, which stays open while we use it
    struct Screen *locked = scr ? NULL : (scr = LockPubScreen(NULL));
    jclass vpCl = ((*env)->FindClass)(env, "de/jamiga/intuition/ViewPort");
    jmethodID method;
    jobject retVal = NULL;

    if(scr && vpCl) {
        method = (*env)->GetMethodID(env, vpCl, "<init>", "(ILde/jamiga/intuition/Drawable;)V");
        if(method) retVal = ((*env)->NewObject)(env, vpCl, method, (int)&(scr->ViewPort), obj);
    }
    if(locked) UnlockPubScreen(NULL, locked);

    return retVal;
}

/**
 * Lets the screen beep/flash
 *
 * Class:   de_jamiga_int_Screen
 * Method:  nativeDisplayBeep
 * Type:    (I)V
 *
 * @param env (JNIEnv *) the environment
 * @param obj (jobject) the "this" object
 * @param screenPtr (jint) a pointer to the screen structure
 */
JNIEXPORT void JNICALL Java_de_jamiga_intuition_Screen_nativeDisplayBeep(JNIEnv *env, jobject obj, jint screenPtr) {
    DisplayBeep((struct Screen *)screenPtr);
}

/**
 * Returns the screen's visual info structure
 *
 * Class:   de_jamiga_int_Screen
 * Method:  nativeGetVisualInfo
 * Type:    (I)I
 *
 * @param env (JNIEnv *) the environment
 * @param obj (jobject) the "this" object
 * @param screenPtr (jint) a pointer to the screen structure
 */
JNIEXPORT jint JNICALL Java_de_jamiga_intuition_Screen_nativeGetVisualInfo(JNIEnv *env, jobject obj, jint screenPtr) {
    if(!screenPtr) {
        screenPtr = (int)LockPubScreen(NULL);
        UnlockPubScreen(NULL, (struct Screen *)screenPtr);
    }
    return (jint)GetVisualInfoA((struct Screen *)screenPtr, NULL);
}

/**
 * Frees up the screen's visual info structure
 *
 * Class:   de_jamiga_int_Screen
 * Method:  nativeFreeVisualInfo
 * Type:    (I)V
 *
 * @param env (JNIEnv *) the environment
 * @param obj (jobject) the "this" object
 * @param vi (jint) the visual info
 */
JNIEXPORT void JNICALL Java_de_jamiga_intuition_Screen_nativeFreeVisualInfo(JNIEnv *env, jobject obj, jint vi) {
    FreeVisualInfo((APTR)vi);
}

/**
 * This method returns the pens for text, light and dark edges, filled and
 * background areas that the user chose for the screen
 *
 * Class:   de_jamiga_int_Screen
 * Method:  nativeGetDrawPens
 * Type:    (I[I)V
 *
 * @param env (JNIEnv *) the environment
 * @param obj (jobject) the "this" object
 * @param screenPtr (jint) a pointer to the screen
 * @param pens (jintArray) receives text, shine, shadow, fill, fill text
 *                         and background pen
 */
JNIEXPORT void JNICALL Java_de_jamiga_intuition_Screen_nativeGetDrawPens(JNIEnv *env, jobject obj, jint screenPtr, jintArray pens) {
    static const UBYTE which[6] = { TEXTPEN, SHINEPEN, SHADOWPEN, FILLPEN, FILLTEXTPEN, BACKGROUNDPEN };
    struct Screen *scr = (struct Screen *)screenPtr, *locked = NULL;
    struct DrawInfo *di;
    jint result[6];
    int i;

    // 0 stands for the Workbench screen
    if(!scr) scr = locked = LockPubScreen(NULL);
    if(!scr) return;
    di = GetScreenDrawInfo(scr);
    if(di) {
        for(i = 0; i < 6; i++) result[i] = which[i] < di->dri_NumPens ? di->dri_Pens[which[i]] : 0;
        FreeScreenDrawInfo(scr, di);
        (*env)->SetIntArrayRegion(env, pens, 0, 6, result);
    }
    if(locked) UnlockPubScreen(NULL, locked);
}

/**
 * This method returns the border sizes that a window with a title bar gets
 * on the screen, before one is open: a Java program lays out its window
 * with them
 *
 * Class:   de_jamiga_int_Screen
 * Method:  nativeGetBorders
 * Type:    (I[I)V
 *
 * @param env (JNIEnv *) the environment
 * @param obj (jobject) the "this" object
 * @param screenPtr (jint) a pointer to the screen
 * @param sizes (jintArray) receives top, left, bottom, right and the
 *                          bottom border with a size gadget in it
 */
JNIEXPORT void JNICALL Java_de_jamiga_intuition_Screen_nativeGetBorders(JNIEnv *env, jobject obj, jint screenPtr, jintArray sizes) {
    struct Screen *scr = (struct Screen *)screenPtr, *locked = NULL;
    struct DrawInfo *di;
    jint result[5];

    // 0 stands for the Workbench screen
    if(!scr) scr = locked = LockPubScreen(NULL);
    if(!scr) return;
    result[0] = scr->WBorTop + scr->Font->ta_YSize + 1;
    result[1] = scr->WBorLeft;
    result[2] = scr->WBorBottom;
    result[3] = scr->WBorRight;
    result[4] = 10;
    di = GetScreenDrawInfo(scr);
    if(di) {
        // The size gadget makes the border as high as its picture
        struct TagItem tags[] = {
            { SYSIA_DrawInfo, (ULONG)di },
            { SYSIA_Which, SIZEIMAGE },
            { SYSIA_Size, (scr->Flags & SCREENHIRES) ? SYSISIZE_MEDRES : SYSISIZE_LOWRES },
            { TAG_END, 0 }
        };
        struct Image *image = (struct Image *)NEW_OBJECT(NULL, (CONST_STRPTR)"sysiclass", tags);
        if(image) {
            result[4] = image->Height;
            DisposeObject(image);
        }
        FreeScreenDrawInfo(scr, di);
    }
    if(locked) UnlockPubScreen(NULL, locked);
    if(result[4] < result[2]) result[4] = result[2];
    (*env)->SetIntArrayRegion(env, sizes, 0, 5, result);
}
