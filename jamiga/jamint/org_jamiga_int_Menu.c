/*
 * File:    gui/jamint/org_jamiga_int_Menu.c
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
 * Contains the native implementation of the class
 * org.jamiga.intuition.Menu
 */

#include "org_jamiga_int_Menu.h"
#include "jni.h"

#include <proto/exec.h>
#include <proto/dos.h>
#include <proto/intuition.h>
#include <proto/graphics.h>
#include <proto/gadtools.h>

extern struct SysBase *SysBase;
extern struct DOSBase *DOSBase;
extern struct IntuitionBase *IntuitionBase;
extern struct GfxBase *GfxBase;
extern struct GadToolsBase *GadToolsBase;


char *getMenuLabel(JNIEnv *env, jobject menuItem) {
    jclass clazz = ((*env)->FindClass)(env, "org/jamiga/intuition/MenuItem");
    jfieldID field = (*env)->GetFieldID(env, clazz, "label", "Ljava/lang/String;");
    jstring str = (*env)->GetObjectField(env, menuItem, field);

    int i, length = (*env)->GetStringUTFLength(env, str);
    char *retVal;
    char *buffer;

    retVal = AllocVec(length+1, MEMF_PUBLIC);
    if(!retVal) return NULL;

    buffer = (char *)((*env)->GetStringUTFChars(env, str, NULL));

    for(i=0; i<length; i++) retVal[i] = buffer[i];
    retVal[length] = 0;

    (*env)->ReleaseStringUTFChars(env, str, buffer);

    return retVal;
}

char *getMenuKey(JNIEnv *env, jobject menuItem) {
    jclass clazz = ((*env)->FindClass)(env, "org/jamiga/intuition/MenuItem");
    jfieldID field = (*env)->GetFieldID(env, clazz, "key", "Ljava/lang/String;");
    jstring str = (*env)->GetObjectField(env, menuItem, field);

    int i, length = (*env)->GetStringUTFLength(env, str);
    char *retVal;
    char *buffer;

    retVal = AllocVec(length+1, MEMF_PUBLIC);
    if(!retVal) return NULL;

    buffer = (char *)((*env)->GetStringUTFChars(env, str, NULL));

    for(i=0; i<length; i++) retVal[i] = buffer[i];
    retVal[length] = 0;

    (*env)->ReleaseStringUTFChars(env, str, buffer);

    return retVal;
}

int getMenuExclude(JNIEnv *env, jobject menuItem) {
    jclass clazz = ((*env)->FindClass)(env, "org/jamiga/intuition/MenuItem");
    jfieldID field = (*env)->GetFieldID(env, clazz, "mutualExclude", "I");

    return (*env)->GetIntField(env, menuItem, field);
}

int FillChildren(JNIEnv *env, struct NewMenu *newMenu, int count, jobject item, int level) {
    jclass clazz = ((*env)->FindClass)(env, "org/jamiga/intuition/MenuItem");
    jmethodID method = (*env)->GetMethodID(env, clazz, "getMenuItems", "()[Lorg/jamiga/intuition/MenuItem;");

    jobjectArray arr = (*env)->CallObjectMethod(env, item, method);
    jobject subItem;
    int i, arrayLength = (*env)->GetArrayLength(env, arr);

    if(level > 3) return count;


    for(i=0; i<arrayLength; i++) {
        subItem = (*env)->GetObjectArrayElement(env, arr, i);

        newMenu[count].nm_Type = level;
        newMenu[count].nm_Label = getMenuLabel(env, subItem);
        newMenu[count].nm_CommKey = getMenuKey(env, subItem);
        newMenu[count].nm_Flags = 0;
        newMenu[count].nm_MutualExclude = getMenuExclude(env, subItem);
        newMenu[count].nm_UserData = subItem;
        count++;

        count = FillChildren(env, newMenu, count, subItem, level+1);
    }

    return count;
}

/**
 * This method shows the menu
 *
 * Class:   org_jamiga_int_Menu
 * Method:  nativeShowMenu
 * Type:    (II)I
 *
 * @param env (JNIEnv *) the environment
 * @param jobject (jobject) the "this" object
 * @param windowPtr (jint) a pointer to the window structure
 * @param vi (jint) the screen's visual info
 * @return a pointer to the menu structure (jint)
 */
JNIEXPORT jint JNICALL Java_org_jamiga_intuition_Menu_nativeShowMenu(JNIEnv *env, jobject obj, jint windowPtr, jint vi) {
    struct Window *win = (struct Window *)windowPtr;
    int i, count = 0;
    jclass clazz = ((*env)->FindClass)(env, "org/jamiga/intuition/Menu");
    jmethodID method = (*env)->GetMethodID(env, clazz, "countMenuItems", "()I");
    struct NewMenu *newMenu, *help;
    jobjectArray menuItems;
    jobject item;
    int arrayLength;
    struct Menu *menu;
    jfieldID field;

    if(!method || !clazz || !win) return 0;

    count = (*env)->CallIntMethod(env, obj, method);

    Printf("Creating menu of size %ld\n", count);

    // Now create and fill the newmenu array
    newMenu = AllocVec(sizeof(struct NewMenu) * (count + 1), MEMF_PUBLIC);
    if(!newMenu) return 0;
    Printf("First alloc went OK: %lx\n", (int)newMenu);

    help = newMenu;

    // Load the initial array
    method = (*env)->GetMethodID(env, clazz, "getMenuItems", "()[Lorg/jamiga/intuition/MenuItem;");
    if(!method) {
        FreeVec(newMenu);
        return 0;
    }
    menuItems = (*env)->CallObjectMethod(env, obj, method);
    arrayLength = (*env)->GetArrayLength(env, menuItems);

    count = 0;
    for(i=0; i<arrayLength; i++) {
        item = (*env)->GetObjectArrayElement(env, menuItems, i);
        newMenu[count].nm_Type = NM_TITLE;
        newMenu[count].nm_Label = getMenuLabel(env, item);
        newMenu[count].nm_CommKey = getMenuKey(env, item);
        newMenu[count].nm_Flags = 0;
        newMenu[count].nm_MutualExclude = getMenuExclude(env, item);
        newMenu[count].nm_UserData = item;
        count++;

        count = FillChildren(env, newMenu, count, item, 2);
    }

    newMenu[count].nm_Type = NM_END;

    menu = CreateMenusA(newMenu, NULL);

    Printf("new menu pointer: %lx\n", (int)menu);
    field = (*env)->GetFieldID(env, clazz, "newWinArr", "I");
    (*env)->SetIntField(env, obj, field, (jint)newMenu);
    field = (*env)->GetFieldID(env, clazz, "newWinArrCount", "I");
    (*env)->SetIntField(env, obj, field, count);

    // now placing menu in screen/window
    LayoutMenusA(menu, (APTR)vi, NULL);
    // A window without menu has WFLG_RMBTRAP (see IntuiFramePeer): give the
    // right mouse button back to Intuition, or the menu would never show
    Forbid();
    win->Flags &= ~WFLG_RMBTRAP;
    Permit();
    SetMenuStrip(win, menu);

    return (jint)menu;
}

/**
 * This method removes a menu from a window and removes the menu from
 * memory
 *
 * Class:   org_jamiga_int_Menu
 * Method:  nativeRemoveMenu
 * Type:    (II)V
 *
 * @param env (JNIEnv *) the environment
 * @param obj (jobject) the "this" object
 * @param menuPtr (jint)
 * @param windowPtr (jint)
 */
JNIEXPORT void JNICALL Java_org_jamiga_intuition_Menu_nativeRemoveMenu(JNIEnv *env, jobject obj, jint menuPtr, jint windowPtr) {
    jclass clazz = ((*env)->FindClass)(env, "org/jamiga/intuition/Menu");
    jfieldID field;
    struct NewMenu *newMenu;
    int i, count;

    ClearMenuStrip((struct Window *)windowPtr);
    FreeMenus((struct Menu *)menuPtr);

    // Free the newwinstructures
    field = (*env)->GetFieldID(env, clazz, "newWinArrCount", "I");
    count = (*env)->GetIntField(env, obj, field);
    field = (*env)->GetFieldID(env, clazz, "newWinArr", "I");
    newMenu = (struct NewMenu *)((*env)->GetIntField(env, obj, field));

    for(i=0; i<count; i++) {
        if(newMenu[i].nm_Label) FreeVec(newMenu[i].nm_Label);
        if(newMenu[i].nm_CommKey) FreeVec(newMenu[i].nm_CommKey);
    }

    FreeVec(newMenu);
}




