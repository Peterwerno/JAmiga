/*
 * File:    gui/jamint/org_jamiga_int_Gadget.c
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
 * the class org.jamiga.intuition.Gadget
 */

#include "org_jamiga_int_Gadget.h"
#include "jni.h"

#include <proto/intuition.h>
#include <proto/dos.h>
#include <proto/exec.h>
#include <proto/gadtools.h>

extern struct SysBase *SysBase;
extern struct IntuitionBase *IntuitionBase;
extern struct DOSBase *DOSBase;
extern struct GadToolsBase *GadToolsBase;

/**
 * This method creates a new gadget
 *
 * Class:   org_jamiga_int_Gadget
 * Method:  nativeCreateGadget
 * Type:    (I)I
 *
 * @param env (JNIEnv *) the environment
 * @param obj (jobject) the "this" object
 * @param vi (jint) the screen's visual info
 * @return the new gadget
 */
JNIEXPORT jint JNICALL Java_org_jamiga_intuition_Gadget_nativeCreateGadget(JNIEnv *env, jobject obj, jint prevGadPtr, jint vi) {
    jclass clazz = ((*env)->FindClass)(env, "org/jamiga/intuition/Gadget");
    jfieldID field;
    int kind;
    char *textContent;
    char *textCopy;
    jstring text;
    int i, length;

    struct NewGadget newGad;
    struct Gadget *gadget;

    Printf("Creating a gadget !!\n");
    // get kind
    field = (*env)->GetFieldID(env, clazz, "kind", "I");
    kind = (*env)->GetIntField(env, obj, field);
    Printf("Kind: %ld\n", (int)kind);
    // get gadget size & position
    field = (*env)->GetFieldID(env, clazz, "x", "I");
    newGad.ng_LeftEdge = (*env)->GetIntField(env, obj, field);
    field = (*env)->GetFieldID(env, clazz, "y", "I");
    newGad.ng_TopEdge = (*env)->GetIntField(env, obj, field);
    field = (*env)->GetFieldID(env, clazz, "width", "I");
    newGad.ng_Width = (*env)->GetIntField(env, obj, field);
    field = (*env)->GetFieldID(env, clazz, "height", "I");
    newGad.ng_Height = (*env)->GetIntField(env, obj, field);
    Printf("sizes: x:%ld, y:%ld, width:%ld, height:%ld\n", newGad.ng_LeftEdge, newGad.ng_TopEdge, newGad.ng_Width, newGad.ng_Height);
    // get text
    field = (*env)->GetFieldID(env, clazz, "text", "Ljava/lang/String;");
    text = (*env)->GetObjectField(env, obj, field);

    newGad.ng_GadgetID = 123;
    newGad.ng_TextAttr = NULL;

    length = (*env)->GetStringUTFLength(env, text);
    textCopy = (char *)AllocVec(length+1, MEMF_PUBLIC);
    textContent = (char *)((*env)->GetStringUTFChars(env, text, NULL));

    for(i=0; i<length; i++) textCopy[i] = textContent[i];
    textCopy[length] = 0;

    (*env)->ReleaseStringUTFChars(env, text, textContent);
    newGad.ng_GadgetText = textCopy;

    field = (*env)->GetFieldID(env, clazz, "textPtr", "I");
    (*env)->SetIntField(env, obj, field, (jint)textCopy);
    Printf("Gadget text: %s\n", textCopy);
    // flags
    field = (*env)->GetFieldID(env, clazz, "flags", "I");
    newGad.ng_Flags = (*env)->GetIntField(env, obj, field);
    Printf("Flags: %lx\n", newGad.ng_Flags);
    // VisualInfo

    newGad.ng_VisualInfo = (APTR)vi;
    newGad.ng_UserData = NULL;
    Printf("Visual Indo: %lx\n", (int)newGad.ng_VisualInfo);
    // Create tags
    // COME BACK !!!!
    Printf("Previous Gadget: %lx\n", (int)prevGadPtr);

    gadget = CreateGadget(kind, (struct Gadget *)prevGadPtr, &newGad, TAG_DONE);
    Printf("Gadget pointer: %lx\n", (int)gadget);
    return (jint)gadget;
}

/**
 * This method removes the Gadget from memory again
 *
 * Class:   org_jamiga_int_Gadget
 * Method:  nativeDeleteGadget
 * Type:    (I)V
 *
 * @param env (JNIEnv *) the environment
 * @param obj (jobject) the "this" object
 * @param gadgetPtr (jint) a pointer to the gadget structure
 */
JNIEXPORT void JNICALL Java_org_jamiga_intuition_Gadget_nativeDeleteGadget(JNIEnv *env, jobject obj, jint gadgetPtr) {
    struct Gadget *gadget = (struct Gadget *)gadgetPtr;
    jclass clazz = ((*env)->FindClass)(env, "org/jamiga/intuition/Gadget");
    jfieldID field;
    char *text;

    Printf("Removing Gadget %lx\n", (int)gadget);
    FreeGadgets(gadget);
    Printf("Success\n");

    // Remove allocated text
    field = (*env)->GetFieldID(env, clazz, "textPtr", "I");
    text = (char *)((*env)->GetIntField(env, obj, field));

    if(text) FreeVec(text);
    Printf("Released Text, too\n");
}

/**
 * This method disables a gadget
 *
 * Class:   org_jamiga_int_Gadget
 * Method:  nativeDisable
 * Type:    (II)V
 *
 * @param env (JNIEnv *) the environment
 * @param obj (jobject) the "this" object
 * @param gadgetPtr (jint) a pointer to the gadget structure
 * @param windowPtr (jint) a pointer to the window structure
 */
JNIEXPORT void JNICALL Java_org_jamiga_intuition_Gadget_nativeDisable(JNIEnv *env, jobject obj, jint gadgetPtr, jint windowPtr) {
    OffGadget((struct Gadget *)gadgetPtr, (struct Window *)windowPtr, NULL);
}

/**
 * This method enables a gadget
 *
 * Class:   org_jamiga_int_Gadget
 * Method:  nativeEnable
 * Type:    (II)V
 *
 * @param env (JNIEnv *) the environment
 * @param obj (jobject) the "this" object
 * @param gadgetPtr (jint) a pointer to the gadget structure
 * @param windowPtr (jint) a pointer to the window Structure
 */
JNIEXPORT void JNICALL Java_org_jamiga_intuition_Gadget_nativeEnable(JNIEnv *env, jobject obj, jint gadgetPtr, jint windowPtr) {
    OnGadget((struct Gadget *)gadgetPtr, (struct Window *)windowPtr, NULL);
}




