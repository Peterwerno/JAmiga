/*
 * File:    /jamiga/jamint/org_jamiga_int_Font.c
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
    //CloseFont((struct TextFont *)textFontPtr);
}



