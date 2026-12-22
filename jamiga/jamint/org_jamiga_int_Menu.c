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
#include "jamint.h"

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


/*
 * A string field of org.jamiga.intuition.MenuItem in the Amiga's character
 * set (AllocVec memory), NULL when it is null or empty
 */
static STRPTR getMenuString(JNIEnv *env, jobject menuItem, const char *name) {
    jclass clazz = ((*env)->FindClass)(env, "org/jamiga/intuition/MenuItem");
    jfieldID field = (*env)->GetFieldID(env, clazz, name, "Ljava/lang/String;");
    jstring str = field ? (*env)->GetObjectField(env, menuItem, field) : NULL;

    if(!str || (*env)->GetStringLength(env, str) == 0) return NULL;
    return JamintLatin1(env, str);
}

static int getMenuInt(JNIEnv *env, jobject menuItem, const char *name) {
    jclass clazz = ((*env)->FindClass)(env, "org/jamiga/intuition/MenuItem");
    jfieldID field = (*env)->GetFieldID(env, clazz, name, "I");

    return field ? (*env)->GetIntField(env, menuItem, field) : 0;
}

/* Fills one NewMenu entry; the label "-" is a separator line (as in AWT) */
static void FillEntry(JNIEnv *env, struct NewMenu *nm, jobject item, int level) {
    STRPTR label = getMenuString(env, item, "label");

    nm->nm_Type = level;
    nm->nm_CommKey = NULL;
    nm->nm_Flags = getMenuInt(env, item, "flags");
    nm->nm_MutualExclude = getMenuInt(env, item, "mutualExclude");
    nm->nm_UserData = NULL;
    if(level != NM_TITLE && label && label[0] == '-' && !label[1]) {
        FreeVec(label);
        nm->nm_Label = NM_BARLABEL;
        nm->nm_Flags = 0;
    }
    else {
        nm->nm_Label = label;
        if(level != NM_TITLE) nm->nm_CommKey = getMenuString(env, item, "key");
    }
}

static int FillChildren(JNIEnv *env, struct NewMenu *newMenu, int count, jobject item, int level) {
    jclass clazz = ((*env)->FindClass)(env, "org/jamiga/intuition/MenuItem");
    jmethodID method = (*env)->GetMethodID(env, clazz, "getMenuItems", "()[Lorg/jamiga/intuition/MenuItem;");
    jobjectArray arr = (*env)->CallObjectMethod(env, item, method);
    int i, arrayLength = arr ? (*env)->GetArrayLength(env, arr) : 0;

    for(i=0; i<arrayLength; i++) {
        jobject subItem = (*env)->GetObjectArrayElement(env, arr, i);

        FillEntry(env, &newMenu[count++], subItem, level);
        // Intuition has titles, items and one level of sub-items
        if(level == NM_ITEM) count = FillChildren(env, newMenu, count, subItem, NM_SUB);
    }

    return count;
}

static void FreeNewMenu(struct NewMenu *newMenu, int count) {
    int i;

    if(!newMenu) return;
    for(i=0; i<count; i++) {
        if(newMenu[i].nm_Label && newMenu[i].nm_Label != NM_BARLABEL) FreeVec((APTR)newMenu[i].nm_Label);
        if(newMenu[i].nm_CommKey) FreeVec((APTR)newMenu[i].nm_CommKey);
    }
    FreeVec(newMenu);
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
    int i, count, arrayLength;
    jclass clazz = ((*env)->FindClass)(env, "org/jamiga/intuition/Menu");
    jmethodID method = (*env)->GetMethodID(env, clazz, "countMenuItems", "()I");
    struct NewMenu *newMenu;
    jobjectArray menuItems;
    struct Menu *menu;
    jfieldID field;
    struct TagItem tags[] = { { GTMN_NewLookMenus, TRUE }, { TAG_END, 0 } };

    if(!method || !clazz || !win) return 0;

    // The number counts every level, so it is always enough. MEMF_CLEAR:
    // the entry after the last one is NM_END.
    count = (*env)->CallIntMethod(env, obj, method);
    {
        // (no multiplication in a library, see Mul16 in RastPort.c)
        ULONG size = sizeof(struct NewMenu);
        for(i=0; i<count; i++) size += sizeof(struct NewMenu);
        newMenu = AllocVec(size, MEMF_PUBLIC | MEMF_CLEAR);
    }
    if(!newMenu) return 0;

    method = (*env)->GetMethodID(env, clazz, "getMenuItems", "()[Lorg/jamiga/intuition/MenuItem;");
    menuItems = method ? (*env)->CallObjectMethod(env, obj, method) : NULL;
    arrayLength = menuItems ? (*env)->GetArrayLength(env, menuItems) : 0;

    count = 0;
    for(i=0; i<arrayLength; i++) {
        jobject item = (*env)->GetObjectArrayElement(env, menuItems, i);

        FillEntry(env, &newMenu[count++], item, NM_TITLE);
        count = FillChildren(env, newMenu, count, item, NM_ITEM);
    }
    newMenu[count].nm_Type = NM_END;

    menu = count > 0 ? CreateMenusA(newMenu, NULL) : NULL;
    if(menu && !LayoutMenusA(menu, (APTR)vi, tags)) {
        FreeMenus(menu);
        menu = NULL;
    }
    if(!menu) {
        FreeNewMenu(newMenu, count);
        return 0;
    }

    field = (*env)->GetFieldID(env, clazz, "newWinArr", "I");
    (*env)->SetIntField(env, obj, field, (jint)newMenu);
    field = (*env)->GetFieldID(env, clazz, "newWinArrCount", "I");
    (*env)->SetIntField(env, obj, field, count);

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
    int count;

    if(!menuPtr) return;
    if(windowPtr) ClearMenuStrip((struct Window *)windowPtr);
    FreeMenus((struct Menu *)menuPtr);

    // The strings belong to the NewMenu array
    field = (*env)->GetFieldID(env, clazz, "newWinArrCount", "I");
    count = (*env)->GetIntField(env, obj, field);
    field = (*env)->GetFieldID(env, clazz, "newWinArr", "I");
    newMenu = (struct NewMenu *)((*env)->GetIntField(env, obj, field));
    (*env)->SetIntField(env, obj, field, 0);
    FreeNewMenu(newMenu, count);
}

/**
 * This method enables or disables a menu, item or sub-item and sets or
 * clears its check mark, without building the menu again
 *
 * Class:   org_jamiga_int_Menu
 * Method:  nativeSetItem
 * Type:    (IIIZZ)V
 *
 * @param env (JNIEnv *) the environment
 * @param clazz (jclass) the Menu class
 * @param menuPtr (jint)
 * @param windowPtr (jint)
 * @param number (jint) the menu number as in IDCMP_MENUPICK
 * @param enabled (jboolean)
 * @param checked (jboolean)
 */
JNIEXPORT void JNICALL Java_org_jamiga_intuition_Menu_nativeSetItem(JNIEnv *env, jclass clazz, jint menuPtr, jint windowPtr, jint number, jboolean enabled, jboolean checked) {
    struct Window *win = (struct Window *)windowPtr;
    struct MenuItem *item;

    if(!menuPtr || !win) return;
    if(ITEMNUM(number) != NOITEM) {
        item = ItemAddress((struct Menu *)menuPtr, number);
        if(!item) return;
        if(item->Flags & CHECKIT) {
            // Wait until the menu is not in use, then change the mark
            ClearMenuStrip(win);
            if(checked) item->Flags |= CHECKED;
            else item->Flags &= ~CHECKED;
            ResetMenuStrip(win, (struct Menu *)menuPtr);
        }
    }
    if(enabled) OnMenu(win, number);
    else OffMenu(win, number);
}

/**
 * This method returns the number of the next menu item chosen in the same
 * menu operation (several can be picked with the left button)
 *
 * Class:   org_jamiga_int_Menu
 * Method:  nativeNextSelect
 * Type:    (II)I
 *
 * @param env (JNIEnv *) the environment
 * @param clazz (jclass) the Menu class
 * @param menuPtr (jint)
 * @param number (jint) the menu number
 * @return the next number, 0xFFFF (MENUNULL) after the last one
 */
JNIEXPORT jint JNICALL Java_org_jamiga_intuition_Menu_nativeNextSelect(JNIEnv *env, jclass clazz, jint menuPtr, jint number) {
    struct MenuItem *item;

    if(!menuPtr || (number & 0xFFFF) == MENUNULL) return MENUNULL;
    item = ItemAddress((struct Menu *)menuPtr, number);
    return item ? (jint)item->NextSelect : MENUNULL;
}
