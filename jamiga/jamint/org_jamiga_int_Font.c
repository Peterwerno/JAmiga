/*
 * File:    /jamiga/jamint/org_jamiga_int_Font.c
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
 * the class org.jamiga.intuition.Font
 */

#include "org_jamiga_int_Font.h"
#include "jni.h"

#include <proto/intuition.h>
#include <proto/dos.h>
#include <proto/exec.h>
#include <proto/gadtools.h>
#include <proto/diskfont.h>
#include <proto/graphics.h>

extern struct SysBase *SysBase;
extern struct IntuitionBase *IntuitionBase;
extern struct DOSBase *DOSBase;
extern struct GadToolsBase *GadToolsBase;
extern struct DiskfontBase *DiskfontBase;
extern struct GfxBase *GfxBase;

/*
 * Fonts opened through this library. They are closed when the last user
 * closes jamint.library (VM exit), otherwise every run kept its fonts
 * locked and AmigaOS could never free them again.
 */
#define JAMINT_MAX_FONTS 64
static struct TextFont *openFonts[JAMINT_MAX_FONTS];

static void RememberFont(struct TextFont *font) {
    int i;
    if(!font) return;
    Forbid();
    for(i=0; i<JAMINT_MAX_FONTS; i++) {
        if(!openFonts[i]) {
            openFonts[i] = font;
            break;
        }
    }
    Permit();
    // Table full: the font stays open (as before)
}

static int ForgetFont(struct TextFont *font) {
    int i, found = 0;
    Forbid();
    for(i=0; i<JAMINT_MAX_FONTS; i++) {
        if(openFonts[i] == font) {
            openFonts[i] = NULL;
            found = 1;
            break;
        }
    }
    Permit();
    return found;
}

/**
 * Closes all fonts still open (called by LibClose when the open count
 * drops to zero)
 */
void JamintCloseAllFonts(void) {
    int i;
    for(i=0; i<JAMINT_MAX_FONTS; i++) {
        if(openFonts[i]) {
            CloseFont(openFonts[i]);
            openFonts[i] = NULL;
        }
    }
}

/**
 * This method creates a list of all available fonts
 *
 * Class:   org_jamiga_int_Font
 * Method:  nativeGetAvailableFonts
 * Type:    (I)[Lorg/jamiga/intuition/Font;
 *
 * @param env (JNIEnv *) the environment
 * @param clazz (jclass) the Font class
 * @param flags (jint)
 * @return the array of Fonts (jobjectArray)
 */
JNIEXPORT jobjectArray JNICALL Java_org_jamiga_intuition_Font_nativeGetAvailableFonts(JNIEnv *env, jclass clazz, jint flags) {
    int afShortage, afSize;
    int i, type;
    struct AvailFontsHeader *afh;
    struct AvailFonts *af;
    jobjectArray retVal = NULL;
    jmethodID method = (*env)->GetMethodID(env, clazz, "<init>", "(Ljava/lang/String;IIII)V");
    jobject obj;
    jstring jName;

    afSize = 400;
    do {
        afh = (struct AvailFontsHeader *)AllocMem(afSize, 0);
        if(afh) {
            afShortage = AvailFonts((void *)afh, afSize, flags);
            if(afShortage) {
                FreeMem(afh, afSize);
                afSize += afShortage;
            }
        }
        else {
            return NULL;
        }
    } while(afShortage);

    af = (struct AvailFonts *)((int)afh + sizeof(afh->afh_NumEntries));

    // Now copy info over to array
    retVal = (*env)->NewObjectArray(env, afh->afh_NumEntries, clazz, NULL);

    for(i=0; i<afh->afh_NumEntries; i++) {
        type = af[i].af_Type;
        jName = (*env)->NewStringUTF(env, af[i].af_Attr.ta_Name);
        obj = ((*env)->NewObject)(env, clazz, method, jName, af[i].af_Attr.ta_YSize, af[i].af_Attr.ta_Style, af[i].af_Attr.ta_Flags, type);

        (*env)->SetObjectArrayElement(env, retVal, i, obj);
    }

    FreeMem(afh, afSize);

    return retVal;
}

/**
 * This method opens a font that is already in memory
 *
 * Class:   org_jamiga_int_Font
 * Method:  nativeOpenFont
 * Type:    (Ljava/lang/String;III)I
 *
 * @param env (JNIEnv *) the environment
 * @param clazz (jclass) the Font class
 * @param name (jstring) the font name
 * @param height (jint) the font height
 * @param style (jint) the font style
 * @param flags (jint) the font flags
 * @return the pointer to the textfont structure
 */
JNIEXPORT jint JNICALL Java_org_jamiga_intuition_Font_nativeOpenFont(JNIEnv *env, jclass clazz, jstring name, jint height, jint style, jint flags) {
    struct TextAttr txtAtt;
    struct TextFont *font;

    txtAtt.ta_Name = (char *)(*env)->GetStringUTFChars(env, name, NULL);
    txtAtt.ta_YSize = height;
    txtAtt.ta_Style = style;
    txtAtt.ta_Flags = flags;

    font = OpenFont(&txtAtt);
    RememberFont(font);

    (*env)->ReleaseStringUTFChars(env, name, txtAtt.ta_Name);

    return (jint)font;
}

/**
 * This method opens a font that is not loaded to memory yet.
 *
 * Class:   org_jamiga_int_Font
 * Method:  nativeOpenDiskFont
 * Type:    (Ljava/lang/String;III)I
 *
 * @param env (JNIEnv *) the environment
 * @param clazz (jclass) the Font class
 * @param name (jstring) the font name
 * @param height (jint) the font height
 * @param style (jint) the font style
 * @param flags (jint) the font flags
 * @return the pointer to the textfont structure
 */
JNIEXPORT jint JNICALL Java_org_jamiga_intuition_Font_nativeOpenDiskFont(JNIEnv *env, jclass clazz, jstring name, jint height, jint style, jint flags) {
    struct TextAttr txtAtt;
    struct TextFont *font;

    txtAtt.ta_Name = (char *)(*env)->GetStringUTFChars(env, name, NULL);
    txtAtt.ta_YSize = height;
    txtAtt.ta_Style = style;
    txtAtt.ta_Flags = flags;

    font = OpenDiskFont(&txtAtt);
    RememberFont(font);

    (*env)->ReleaseStringUTFChars(env, name, txtAtt.ta_Name);

    return (jint)font;
}

/**
 * This method closes a previously opened font
 *
 * Class:   org_jamiga_int_Font
 * Method:  nativeCloseFont
 * Type:    (I)V
 *
 * @param env (JNIEnv *) the environment
 * @param clazz (jclass) the Font class
 * @param textFontPtr (jint) the pointer
 */
JNIEXPORT void JNICALL Java_org_jamiga_intuition_Font_nativeCloseFont(JNIEnv *env, jclass clazz, jint textFontPtr) {
    // Only fonts this library opened (and only once)
    if(textFontPtr && ForgetFont((struct TextFont *)textFontPtr))
        CloseFont((struct TextFont *)textFontPtr);
}

/**
 * This method returns the sizes of a font (0: the one that windows draw
 * with, the system's default font): height, baseline, then the width of each of the
 * 256 characters
 *
 * Class:   org_jamiga_int_Font
 * Method:  nativeMetrics
 * Type:    (I[I)V
 *
 * @param env (JNIEnv *) the environment
 * @param clazz (jclass) the Font class
 * @param textFontPtr (jint) the font
 * @param sizes (jintArray) receives the 258 values
 */
JNIEXPORT void JNICALL Java_org_jamiga_intuition_Font_nativeMetrics(JNIEnv *env, jclass clazz, jint textFontPtr, jintArray sizes) {
    struct TextFont *font = textFontPtr ? (struct TextFont *)textFontPtr : GfxBase->DefaultFont;
    struct RastPort rp;
    jint widths[64];
    int i, n;

    widths[0] = font->tf_YSize;
    widths[1] = font->tf_Baseline;
    (*env)->SetIntArrayRegion(env, sizes, 0, 2, widths);

    InitRastPort(&rp);
    SetFont(&rp, font);
    for(n = 0; n < 256; n += 64) {
        for(i = 0; i < 64; i++) {
            char c = (char)(n + i);
            widths[i] = TextLength(&rp, (CONST_STRPTR)&c, 1);
        }
        (*env)->SetIntArrayRegion(env, sizes, n + 2, 64, widths);
    }
}

/**
 * This method returns the style bits of an open font
 *
 * Class:   org_jamiga_int_Font
 * Method:  nativeGetStyle
 * Type:    (I)I
 *
 * @param env (JNIEnv *) the environment
 * @param clazz (jclass) the Font class
 * @param textFontPtr (jint) the font
 * @return FSF_BOLD and the others
 */
JNIEXPORT jint JNICALL Java_org_jamiga_intuition_Font_nativeGetStyle(JNIEnv *env, jclass clazz, jint textFontPtr) {
    return textFontPtr ? ((struct TextFont *)textFontPtr)->tf_Style : 0;
}
