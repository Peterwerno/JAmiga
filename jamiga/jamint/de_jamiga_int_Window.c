/*
 * File:    gui/jamint/de_jamiga_int_Window.c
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
 * the class de.jamiga.intuition.Window
 */


#include <proto/intuition.h>
#include <proto/exec.h>
#include <proto/dos.h>
#include <proto/gadtools.h>
#include <proto/layers.h>
#include <proto/wb.h>
#include <graphics/layers.h>
#include <workbench/startup.h>
#include <workbench/workbench.h>

#include "jni.h"
#include "jamint.h"
#include "de_jamiga_int_Window.h"

extern struct ExecBase *SysBase;
extern struct IntuitionBase *IntuitionBase;
extern struct DosLibrary *DOSBase;
extern struct Library *GadToolsBase;
extern struct Library *LayersBase;

/* Opened when a program first wants icons, closed with this library */
struct Library *WorkbenchBase = NULL;

/**
 * This method shows a window
 *
 * Class:   de_jamiga_int_Window
 * Method:  show
 * Type:    ()I
 *
 * @param env (JNIEnv *) the environment
 * @param obj (jobject) the method class (static method)
 */
JNIEXPORT jint JNICALL Java_de_jamiga_intuition_Window_openWindow(JNIEnv *env, jobject obj) {
    jclass winCl = ((*env)->FindClass)(env, "de/jamiga/intuition/Window");
    jfieldID ttlPtr = (*env)->GetFieldID(env, winCl, "titlePtr", "I");
    jfieldID field;
    struct NewWindow newWin;
    char *title;
    jstring jttl;
    struct Window *win;
    struct Gadget *mainGadget;
    struct Gadget *list = NULL;

    // Okay, reserve some space for the title
    field = (*env)->GetFieldID(env, winCl, "title", "Ljava/lang/String;");
    jttl = (*env)->GetObjectField(env, obj, field);

    title = JamintLatin1(env, jttl);

    (*env)->SetIntField(env, obj, ttlPtr, (int)title);

    // now get window coordinates
    field = (*env)->GetFieldID(env, winCl, "x", "I");
    newWin.LeftEdge = (*env)->GetIntField(env, obj, field);
    field = (*env)->GetFieldID(env, winCl, "y", "I");
    newWin.TopEdge = (*env)->GetIntField(env, obj, field);
    field = (*env)->GetFieldID(env, winCl, "width", "I");
    newWin.Width = (*env)->GetIntField(env, obj, field);
    field = (*env)->GetFieldID(env, winCl, "height", "I");
    newWin.Height = (*env)->GetIntField(env, obj, field);

    newWin.DetailPen = -1;
    newWin.BlockPen = -1;

    field = (*env)->GetFieldID(env, winCl, "windowFlags", "I");
    newWin.Flags = (*env)->GetIntField(env, obj, field);
    field = (*env)->GetFieldID(env, winCl, "eventFlags", "I");
    newWin.IDCMPFlags = (*env)->GetIntField(env, obj, field);

    newWin.FirstGadget = NULL;
    newWin.CheckMark = NULL;
    newWin.Title = title;
    newWin.Type = WBENCHSCREEN;
    newWin.Screen = NULL;
    newWin.BitMap = NULL;
    field = (*env)->GetFieldID(env, winCl, "minWidth", "I");
    newWin.MinWidth = (*env)->GetIntField(env, obj, field);
    field = (*env)->GetFieldID(env, winCl, "minHeight", "I");
    newWin.MinHeight = (*env)->GetIntField(env, obj, field);
    field = (*env)->GetFieldID(env, winCl, "maxWidth", "I");
    newWin.MaxWidth = (*env)->GetIntField(env, obj, field);
    field = (*env)->GetFieldID(env, winCl, "maxHeight", "I");
    newWin.MaxHeight = (*env)->GetIntField(env, obj, field);

    // Let Intuition shrink and move the window to fit the screen
    // (a 500x400 frame does not fit a 640x256 PAL Workbench)
    {
        // On the default public screen, for which pictures get their colours
        struct Screen *scr = LockPubScreen(NULL);
        struct TagItem tags[] = {
            { WA_AutoAdjust, TRUE },
            { WA_NewLookMenus, TRUE },
            { scr ? WA_PubScreen : TAG_IGNORE, (ULONG)scr },
            { TAG_END, 0 }
        };
        win = OpenWindowTagList(&newWin, tags);
        if(scr) UnlockPubScreen(NULL, scr);
    }

    if(!win) {
        (*env)->SetIntField(env, obj, ttlPtr, 0);
        FreeVec(title);
        return 0;
    }

    // store window info in variables
    field = (*env)->GetFieldID(env, winCl, "borderLeft", "I");
    (*env)->SetIntField(env, obj, field, (int)win->BorderLeft);
    field = (*env)->GetFieldID(env, winCl, "borderTop", "I");
    (*env)->SetIntField(env, obj, field, (int)win->BorderTop);
    field = (*env)->GetFieldID(env, winCl, "borderRight", "I");
    (*env)->SetIntField(env, obj, field, (int)win->BorderRight);
    field = (*env)->GetFieldID(env, winCl, "borderBottom", "I");
    (*env)->SetIntField(env, obj, field, (int)win->BorderBottom);

    // Initialize Gadgets
    mainGadget = CreateContext(&list);

    field = (*env)->GetFieldID(env, winCl, "majorGadgetPtr", "I");
    (*env)->SetIntField(env, obj, field, (int)mainGadget);
    field = (*env)->GetFieldID(env, winCl, "gadListPtr", "I");
    (*env)->SetIntField(env, obj, field, (int)list);

    newWin.FirstGadget = list;

    return (jint)win;
}

/**
 * This method hides a previously opened window
 *
 * Class:   de_jamiga_int_Window
 * Method:  hide
 * Type:    ()V
 *
 * @param env (JNIEnv *) the environment
 * @param obj (jobject) the "this" object
 */
JNIEXPORT void JNICALL Java_de_jamiga_intuition_Window_closeWindow(JNIEnv *env, jobject obj, jint windowPtr) {
    jclass winCl = ((*env)->FindClass)(env, "de/jamiga/intuition/Window");
    jfieldID ttlPtr = (*env)->GetFieldID(env, winCl, "titlePtr", "I");
    jfieldID field;
    char *title;
    struct Window *win;
    struct Gadget *glist;

    win = (struct Window *)(windowPtr);
    if(win) CloseWindow(win);

    title = (char *)((*env)->GetIntField(env, obj, ttlPtr));
    (*env)->SetIntField(env, obj, ttlPtr, 0);
    if(title) FreeVec(title);

    // Free Gadgets (!!!!)
    field = (*env)->GetFieldID(env, winCl, "gadListPtr", "I");
    glist = (struct Gadget *)((*env)->GetIntField(env, obj, field));

    // The GadTools context gadget of CreateContext(): without this every
    // window lost it (Avail shrank with every run of an AWT program).
    // Gadgets added after it are freed by their Gadget objects, so the
    // list is only freed here while it holds nothing but the context.
    if(glist && !glist->NextGadget) {
        FreeGadgets(glist);
        (*env)->SetIntField(env, obj, field, 0);
        field = (*env)->GetFieldID(env, winCl, "majorGadgetPtr", "I");
        (*env)->SetIntField(env, obj, field, 0);
    }
}

/**
 * This method returns a messageport that this window is associated to
 *
 * Class:   de_jamiga_int_Window
 * Method:  getMessagePort
 * Type:    (I)Lde/jamiga/msg/MessagePort;
 *
 * @param env (JNIEnv *) the environment
 * @param obj (jobject) the "this" object
 * @param windowPtr (jint) a pointer to the window object
 * @return a new messageport object (or null)
 */
JNIEXPORT jobject JNICALL Java_de_jamiga_intuition_Window_getMessagePort(JNIEnv *env, jobject obj, jint windowPtr) {
    struct Window *win = (struct Window *)windowPtr;
    jclass msgCl = ((*env)->FindClass)(env, "de/jamiga/intuition/WindowMessagePort");
    jmethodID method = (*env)->GetMethodID(env, msgCl, "<init>", "(I)V");
    jobject retVal = NULL;

    // check, if window HAS a message port
    if(win->UserPort) {
        retVal = ((*env)->NewObject)(env, msgCl, method, (int)win->UserPort);
    }

    return retVal;
}

/**
 * This method replaces the window's userport with a different
 * Messageport
 *
 * Class:   de_jamiga_int_Window
 * Method:  nativeSetMessagePort
 * Type:    (ILde/jamiga/msg/MessagePort;)V
 *
 * @param env (JNIEnv *) the environment
 * @param obj (jobject) the "this" object
 * @param windowPtr (jint) a pointer to the window object
 * @param port (jobject) the new messageport object
 */
JNIEXPORT void JNICALL Java_de_jamiga_intuition_Window_nativeSetMessagePort(JNIEnv *env, jobject obj, jint windowPtr, jobject port) {
    struct Window *win = (struct Window *)windowPtr;
    jclass msgCl = ((*env)->FindClass)(env, "de/jamiga/msg/MessagePort");
    jmethodID method = (*env)->GetMethodID(env, msgCl, "getPortPtr", "()I");
    struct MsgPort *msgPort;

    Printf("Setting new messageport for window\n");
    if(win && msgCl && method) {
        msgPort = (struct MsgPort *)((*env)->CallIntMethod(env, port, method));
        Forbid();
        win->UserPort = msgPort;
        Permit();
        Printf("Done!!!\n");
    }
}

/**
 * This method returns the window's rastport
 *
 * Class:   de_jamiga_int_Window
 * Method:  nativeGetRastPort
 * Type:    (I)Lde/jamiga/intuition/RastPort;
 *
 * @param env (JNIEnv *) the environment
 * @param obj (jobject) the "this" object
 * @param windowPtr (jint) a pointer to the window structure
 * @return a new rasport object
 */
JNIEXPORT jobject JNICALL Java_de_jamiga_intuition_Window_nativeGetRastPort(JNIEnv *env, jobject obj, jint windowPtr) {
    struct Window *win = (struct Window *)windowPtr;
    jclass rpCl = ((*env)->FindClass)(env, "de/jamiga/intuition/RastPort");
    jmethodID method = (*env)->GetMethodID(env, rpCl, "<init>", "(ILde/jamiga/intuition/Drawable;)V");
    jobject retVal = NULL;

    if(win && win->RPort) {
        retVal = ((*env)->NewObject)(env, rpCl, method, (jint)win->RPort, obj);
    }
    return retVal;
}

/**
 * This method returns the window's viewport
 *
 * Class:   de_jamiga_int_Window
 * Method:  nativeGetViewPort
 * Type:    (I)Lde/jamiga/intuition/ViewPort;
 *
 * @param env (JNIEnv *) the environment
 * @param obj (jobject) the "this" object
 * @param windowPtr (jint) a pointer to the window structure
 * @return a new viewport object
 */
JNIEXPORT jobject JNICALL Java_de_jamiga_intuition_Window_nativeGetViewPort(JNIEnv *env, jobject obj, jint windowPtr) {
    struct Window *win = (struct Window *)windowPtr;
    jclass vpCl = ((*env)->FindClass)(env, "de/jamiga/intuition/ViewPort");
    jmethodID method;
    jobject retVal = NULL;
    struct ViewPort *vp = ViewPortAddress(win);

    if(vp) {
        method = (*env)->GetMethodID(env, vpCl, "<init>", "(ILde/jamiga/intuition/Drawable;)V");
        if(method) retVal = ((*env)->NewObject)(env, vpCl, method, (jint)vp, obj);
    }
    return retVal;
}

/**
 * This method changes the IDCMP (event) flags for the window
 *
 * Class:   de_jamiga_int_Window
 * Method:  nativeSetEvents
 * Type:    (II)V
 *
 * @param env (JNIEnv *) the environment
 * @param obj (jobject) the "this" object
 * @param windowPtr (jint) a pointer to the window structure
 * @param evemts (jint) the new events
 */
JNIEXPORT void JNICALL Java_de_jamiga_intuition_Window_nativeSetEvents(JNIEnv *env, jobject obj, jint windowPtr, jint events) {
    struct Window *win = (struct Window *)windowPtr;

    if(win) {
        ModifyIDCMP(win, events);
    }
}

/**
 * This method updates the window object's size properties from
 * the window structure
 *
 * Class:   de_jamiga_int_Window
 * Method:  nativeUpdateCoordinates
 * Type:    (I)V
 *
 * @param env (JNIEnv *) the environment
 * @param obj (jobject) the "this" object
 * @param windowPtr (jint) a pointer to the window structure
 */
JNIEXPORT void JNICALL Java_de_jamiga_intuition_Window_nativeUpdateCoordinates(JNIEnv *env, jobject obj, jint windowPtr) {
    jclass winCl = ((*env)->FindClass)(env, "de/jamiga/intuition/Window");
    jfieldID field;
    struct Window *win = (struct Window *)windowPtr;

    field = (*env)->GetFieldID(env, winCl, "x", "I");
    (*env)->SetIntField(env, obj, field, (int)win->LeftEdge);
    field = (*env)->GetFieldID(env, winCl, "y", "I");
    (*env)->SetIntField(env, obj, field, (int)win->TopEdge);
    field = (*env)->GetFieldID(env, winCl, "width", "I");
    (*env)->SetIntField(env, obj, field, (int)win->Width);
    field = (*env)->GetFieldID(env, winCl, "height", "I");
    (*env)->SetIntField(env, obj, field, (int)win->Height);
}

/**
 * This method starts a refresh cycle on a window
 *
 * Class:   de_jamiga_int_Window
 * Method:  nativeBeginRefresh
 * Type:    (I)V
 *
 * @param env (JNIEnv *) the environment
 * @param obj (jobject) the "this" object
 * @param windowPtr (jint) a pointer to the window structure
 */
JNIEXPORT void JNICALL Java_de_jamiga_intuition_Window_nativeBeginRefresh(JNIEnv *env, jobject obj, jint windowPtr) {
    struct Window *win = (struct Window *)windowPtr;

    BeginRefresh(win);
}

/**
 * This method ends a refresh cycle on a window
 *
 * Class:   de_jamiga_int_Window
 * Method:  nativeEndRefresh
 * Type:    (I)V
 *
 * @param env (JNIEnv *) the environment
 * @param obj (jobject) the "this" object
 * @param windowPtr (jint) a pointer to the window structure
 */
JNIEXPORT void JNICALL Java_de_jamiga_intuition_Window_nativeEndRefresh(JNIEnv *env, jobject obj, jint windowPtr) {
    struct Window *win = (struct Window *)windowPtr;

    EndRefresh(win, TRUE);
}

/**
 * This method moves a window to the front
 *
 * Class:   de_jamiga_int_Window
 * Method:  nativeToFront
 * Type:    (I)V
 *
 * @param env (JNIEnv *) the environment
 * @param obj (jobject) the "this" object
 * @param windowPtr (jint) a pointer to the window structure
 */
JNIEXPORT void JNICALL Java_de_jamiga_intuition_Window_nativeToFront(JNIEnv *env, jobject obj, jint windowPtr) {
    struct Window *win = (struct Window *)windowPtr;

    WindowToFront(win);
}

/**
 * This method moves a window to the back
 *
 * Class:   de_jamiga_int_Window
 * Method:  nativeToBack
 * Type:    (I)V
 *
 * @param env (JNIEnv *) the environment
 * @param obj (jobject) the "this" object
 * @param windowPtr (jint) a pointer to the window structure
 */
JNIEXPORT void JNICALL Java_de_jamiga_intuition_Window_nativeToBack(JNIEnv *env, jobject obj, jint windowPtr) {
    struct Window *win = (struct Window *)windowPtr;

    WindowToBack(win);
}

/**
 * This method changes a window position & size
 *
 * Class:   de_jamiga_int_Window
 * Method:  nativeSetWindowSize
 * Type:    (IIIII)V
 *
 * @param env (JNIEnv *) the environment
 * @param obj (jobject) the "this" object
 * @param windowPtr (jint) a pointer to the window structure
 * @param x (jint)
 * @param y (jint)
 * @param width (jint)
 * @param height (jint)
 */
JNIEXPORT void JNICALL Java_de_jamiga_intuition_Window_nativeSetWindowSize(JNIEnv *env, jobject obj, jint windowPtr, jint x, jint y, jint width, jint height) {
    struct Window *win = (struct Window *)windowPtr;

    ChangeWindowBox(win, x, y, width, height);
}

/**
 * This method adds a gadget to the window
 *
 * Class:   de_jamiga_int_Window
 * Method:  nativeAddGadget
 * Type:    (II)V
 *
 * @param env (JNIEnv *) the environment
 * @param obj (jobject) the "this" object
 * @param windowPtr (jint) a pointer to the window structure
 * @param gadgetPtr (jint) a pointer to the gadget structure
 */
JNIEXPORT void JNICALL Java_de_jamiga_intuition_Window_nativeAddGadget(JNIEnv *env, jobject obj, jint windowPtr, jint gadgetPtr) {
    struct Window *win = (struct Window *)windowPtr;

    AddGadget(win, (struct Gadget *)gadgetPtr, 0);
    RefreshGList((struct Gadget *)gadgetPtr, win, NULL, 1);
}

/**
 * This method removes a gadget from the window
 *
 * Class:   de_jamiga_int_Window
 * Method:  nativeRemoveGadget
 * Type:    (II)V
 *
 * @param env (JNIEnv *) the environment
 * @param obj (jobject) the "this" object
 * @param windowPtr (jint) a pointer to the window structure
 * @param gadgetPtr (jint) a pointer to the gadget structure
 */
JNIEXPORT void JNICALL Java_de_jamiga_intuition_Window_nativeRemoveGadget(JNIEnv *env, jobject obj, jint windowPtr, jint gadgetPtr) {
    struct Window *win = (struct Window *)windowPtr;

    RemoveGadget(win, (struct Gadget *)gadgetPtr);
}

/**
 * This method sets new min&max width/height for the window
 *
 * Class:   de_jamiga_int_Window
 * Method:  nativeSetWindowLimits
 * Type:    (IIIII)V
 *
 * @param env (JNIEnv *) the environment
 * @param obj (jobject) the "this" object
 * @param minWidth (jint)
 * @param minHeight (jint)
 * @param maxWidth (jint)
 * @param maxHeight (jint)
 */
JNIEXPORT void JNICALL Java_de_jamiga_intuition_Window_nativeSetWindowLimits(JNIEnv *env, jobject obj, jint windowPtr, jint minWidth, jint minHeight, jint maxWidth, jint maxHeight) {
    WindowLimits((struct Window *)windowPtr, minWidth, minHeight, maxWidth, maxHeight);
}

/**
 * This method changes the title on an existing window
 *
 * Class:   de_jamiga_int_Window
 * Method:  nativeSetTitle
 * Type:    (IILjava/lang/String;)I
 *
 * @param env (JNIEnv *) the environment
 * @param obj (jobject) the "this" object
 * @param windowPtr (jint) a pointer to the window structure
 * @param titlePtr (jint) a pointer to the current title
 * @param title (jstring) the new title
 * @return a pointer to the new title (char *)
 */
JNIEXPORT jint JNICALL Java_de_jamiga_intuition_Window_nativeSetTitle(JNIEnv *env, jobject obj, jint windowPtr, jint titlePtr, jstring title) {
    struct Window *win = (struct Window *)windowPtr;
    char *oldTitle = (char *)(titlePtr);
    char *newTitle;

    // Create new "native" title
    newTitle = JamintLatin1(env, title);

    // Change window title
    SetWindowTitles(win, newTitle, (char *)~0);

    // Remove old title. The field gets the new one first: Ctrl-C can end the
    // thread before setTitle() stores it, and closeWindow() freed the old one
    // once more
    (*env)->SetIntField(env, obj, (*env)->GetFieldID(env, (*env)->GetObjectClass(env, obj), "titlePtr", "I"), (jint)newTitle);
    if(oldTitle) FreeVec(oldTitle);

    // Done :)
    return (jint)newTitle;
}

/**
 * This method makes the window the active one, which gets the keys
 *
 * Class:   de_jamiga_int_Window
 * Method:  nativeActivate
 * Type:    (I)V
 *
 * @param env (JNIEnv *) the environment
 * @param obj (jobject) the "this" object
 * @param windowPtr (jint) a pointer to the window structure
 */
JNIEXPORT void JNICALL Java_de_jamiga_intuition_Window_nativeActivate(JNIEnv *env, jobject obj, jint windowPtr) {
    if(windowPtr) ActivateWindow((struct Window *)windowPtr);
}

/**
 * This method lets a window that was opened without IDCMP events send
 * them to the message port of another window
 *
 * Class:   de_jamiga_int_Window
 * Method:  nativeSharePort
 * Type:    (III)V
 *
 * @param env (JNIEnv *) the environment
 * @param obj (jobject) the "this" object
 * @param windowPtr (jint) a pointer to the window structure
 * @param otherPtr (jint) the window that has the port
 * @param events (jint) the events
 */
JNIEXPORT void JNICALL Java_de_jamiga_intuition_Window_nativeSharePort(JNIEnv *env, jobject obj, jint windowPtr, jint otherPtr, jint events) {
    struct Window *win = (struct Window *)windowPtr;

    win->UserPort = ((struct Window *)otherPtr)->UserPort;
    ModifyIDCMP(win, events);
}

/**
 * This method ends nativeSharePort(); only for the process that reads the
 * port. Messages of the window that still wait there are answered, and the
 * port is taken away from it, or CloseWindow() would free the port.
 *
 * Class:   de_jamiga_int_Window
 * Method:  nativeUnsharePort
 * Type:    (I)V
 *
 * @param env (JNIEnv *) the environment
 * @param obj (jobject) the "this" object
 * @param windowPtr (jint) a pointer to the window structure
 */
JNIEXPORT void JNICALL Java_de_jamiga_intuition_Window_nativeUnsharePort(JNIEnv *env, jobject obj, jint windowPtr) {
    struct Window *win = (struct Window *)windowPtr;
    struct Node *node, *next;

    if(!win->UserPort) return;
    Forbid();
    for(node = win->UserPort->mp_MsgList.lh_Head; (next = node->ln_Succ); node = next) {
        if(((struct IntuiMessage *)node)->IDCMPWindow == win) {
            Remove(node);
            ReplyMsg((struct Message *)node);
        }
    }
    win->UserPort = NULL;
    ModifyIDCMP(win, 0);
    Permit();
}

/**
 * This method sets what the right mouse button does while the window is
 * the active one
 *
 * Class:   de_jamiga_int_Window
 * Method:  nativeTrapRightButton
 * Type:    (IZ)V
 *
 * @param env (JNIEnv *) the environment
 * @param obj (jobject) the "this" object
 * @param windowPtr (jint) a pointer to the window structure
 * @param trap (jboolean) true: the window gets it, false: it shows the menu
 */
JNIEXPORT void JNICALL Java_de_jamiga_intuition_Window_nativeTrapRightButton(JNIEnv *env, jobject obj, jint windowPtr, jboolean trap) {
    struct Window *win = (struct Window *)windowPtr;

    Forbid();
    if(trap) win->Flags |= WFLG_RMBTRAP;
    else win->Flags &= ~WFLG_RMBTRAP;
    Permit();
}

/* The pictures of createPointer(), in one list */
struct PointerData {
    struct PointerData *next;
    ULONG size;
    UWORD data[1];		// two words more at both ends
};
static struct PointerData *pointers;

void JamintFreePointers(void) {
    struct PointerData *p;
    while((p = pointers)) {
        pointers = p->next;
        FreeMem(p, p->size);
    }
}

/**
 * This method makes a picture for the mouse pointer
 *
 * Class:   de_jamiga_int_Window
 * Method:  nativeCreatePointer
 * Type:    ([I)I
 *
 * @param env (JNIEnv *) the environment
 * @param clazz (jclass) the Window class
 * @param rows (jintArray) the two bitplanes of each row
 * @return the data for SetPointer(), 0 when out of memory
 */
JNIEXPORT jint JNICALL Java_de_jamiga_intuition_Window_nativeCreatePointer(JNIEnv *env, jclass clazz, jintArray rows) {
    int n = (*env)->GetArrayLength(env, rows);
    ULONG size = sizeof(struct PointerData) + ((n + 2) << 2);
    struct PointerData *p = AllocMem(size, MEMF_CHIP | MEMF_CLEAR);

    if(!p) return 0;
    p->size = size;
    // (a jint is two words in the right order)
    (*env)->GetIntArrayRegion(env, rows, 0, n, (jint *)(p->data + 2));
    Forbid();
    p->next = pointers;
    pointers = p;
    Permit();
    return (jint)p->data;
}

/**
 * This method sets the mouse pointer of a window
 *
 * Class:   de_jamiga_int_Window
 * Method:  nativeSetPointer
 * Type:    (IIIII)V
 *
 * @param env (JNIEnv *) the environment
 * @param obj (jobject) the "this" object
 * @param windowPtr (jint) a pointer to the window structure
 * @param pointer (jint) from nativeCreatePointer(), 0: the normal one, -1:
 *                       the one that tells the user to wait
 * @param height (jint) the number of rows
 * @param x (jint) the pixel that points
 * @param y (jint)
 */
JNIEXPORT void JNICALL Java_de_jamiga_intuition_Window_nativeSetPointer(JNIEnv *env, jobject obj, jint windowPtr, jint pointer, jint height, jint x, jint y) {
    struct Window *win = (struct Window *)windowPtr;
    struct TagItem busy[] = {
        { WA_BusyPointer, TRUE },
        { TAG_DONE, 0 }
    };

    if(pointer == 0) ClearPointer(win);
    else if(pointer == -1) SetWindowPointerA(win, busy);
    // The hardware starts a pixel later
    else SetPointer(win, (UWORD *)pointer, height, 16, -x - 1, -y);
}

/**
 * This method finds the window on top at a place of the screen
 *
 * Class:   de_jamiga_int_Window
 * Method:  nativeWindowAt
 * Type:    (III)I
 *
 * @param env (JNIEnv *) the environment
 * @param obj (jobject) the "this" object
 * @param windowPtr (jint) a window on this screen
 * @param x (jint) the place on the screen
 * @param y (jint)
 * @return a pointer to the window structure, which may belong to another
 *         program; 0: none
 */
JNIEXPORT jint JNICALL Java_de_jamiga_intuition_Window_nativeWindowAt(JNIEnv *env, jobject obj, jint windowPtr, jint x, jint y) {
    struct Layer_Info *info = &((struct Window *)windowPtr)->WScreen->LayerInfo;
    struct Layer *layer;
    jint result = 0;

    LockLayerInfo(info);
    layer = WhichLayer(info, x, y);
    if(layer) result = (jint)layer->Window;
    UnlockLayerInfo(info);
    return result;
}

/*
 * Icons that the user drops on a window. Workbench sends them to a port of
 * their own, which uses the signal of the window's IDCMP port: the process
 * that waits there (MessagePort.nativeWaitIntuiMsg) wakes up for both.
 */
struct IconDrop {
    struct MsgPort port;
    struct AppWindow *app;
};

/**
 * This method lets Workbench tell when icons are dropped on the window
 *
 * Class:   de_jamiga_int_Window
 * Method:  nativeAcceptIcons
 * Type:    (I)I
 *
 * @param env (JNIEnv *) the environment
 * @param obj (jobject) the "this" object
 * @param windowPtr (jint) a pointer to the window structure
 * @return for nativeGetIcons() and nativeRefuseIcons(), 0: there is no
 *         Workbench
 */
JNIEXPORT jint JNICALL Java_de_jamiga_intuition_Window_nativeAcceptIcons(JNIEnv *env, jobject obj, jint windowPtr) {
    struct Window *win = (struct Window *)windowPtr;
    struct IconDrop *d;

    if(!win->UserPort) return 0;
    if(!WorkbenchBase) {
        struct Library *base = OpenLibrary("workbench.library", 37);
        Forbid();
        if(!WorkbenchBase) {
            WorkbenchBase = base;
            base = NULL;
        }
        Permit();
        if(base) CloseLibrary(base);
        if(!WorkbenchBase) return 0;
    }
    d = AllocMem(sizeof(struct IconDrop), MEMF_PUBLIC | MEMF_CLEAR);
    if(!d) return 0;
    d->port.mp_Node.ln_Type = NT_MSGPORT;
    d->port.mp_Flags = PA_SIGNAL;
    d->port.mp_SigBit = win->UserPort->mp_SigBit;
    d->port.mp_SigTask = win->UserPort->mp_SigTask;
    d->port.mp_MsgList.lh_Head = (struct Node *)&d->port.mp_MsgList.lh_Tail;
    d->port.mp_MsgList.lh_TailPred = (struct Node *)&d->port.mp_MsgList.lh_Head;
    d->app = AddAppWindowA(0, 0, win, &d->port, NULL);
    if(!d->app) {
        FreeMem(d, sizeof(struct IconDrop));
        return 0;
    }
    return (jint)d;
}

/**
 * This method ends nativeAcceptIcons(), before the window is closed
 *
 * Class:   de_jamiga_int_Window
 * Method:  nativeRefuseIcons
 * Type:    (I)V
 *
 * @param env (JNIEnv *) the environment
 * @param obj (jobject) the "this" object
 * @param ptr (jint) from nativeAcceptIcons()
 */
JNIEXPORT void JNICALL Java_de_jamiga_intuition_Window_nativeRefuseIcons(JNIEnv *env, jobject obj, jint ptr) {
    struct IconDrop *d = (struct IconDrop *)ptr;
    struct Message *msg;

    RemoveAppWindow(d->app);
    while((msg = GetMsg(&d->port))) ReplyMsg(msg);
    FreeMem(d, sizeof(struct IconDrop));
}

/**
 * This method tells which icons were dropped on the window
 *
 * Class:   de_jamiga_int_Window
 * Method:  nativeGetIcons
 * Type:    (I[I)[Ljava/lang/String;
 *
 * @param env (JNIEnv *) the environment
 * @param obj (jobject) the "this" object
 * @param ptr (jint) from nativeAcceptIcons()
 * @param place (jintArray) gets the place in the window, x and y
 * @return the files, drawers and volumes, null: nothing was dropped
 */
JNIEXPORT jobjectArray JNICALL Java_de_jamiga_intuition_Window_nativeGetIcons(JNIEnv *env, jobject obj, jint ptr, jintArray place) {
    struct IconDrop *d = (struct IconDrop *)ptr;
    struct AppMessage *msg = (struct AppMessage *)GetMsg(&d->port);
    jobjectArray result;
    char *name;
    jint xy[2];
    int i;

    if(!msg) return NULL;
    xy[0] = msg->am_MouseX;
    xy[1] = msg->am_MouseY;
    (*env)->SetIntArrayRegion(env, place, 0, 2, xy);
    result = (*env)->NewObjectArray(env, msg->am_NumArgs, (*env)->FindClass(env, "java/lang/String"), NULL);
    name = AllocVec(1024, MEMF_PUBLIC);
    if(result && name) for(i = 0; i < msg->am_NumArgs; i++) {
        struct WBArg *arg = &msg->am_ArgList[i];
        // An icon for something that is no file has no lock
        if(!arg->wa_Lock || !NameFromLock(arg->wa_Lock, name, 1024)) continue;
        if(arg->wa_Name && *arg->wa_Name && !AddPart(name, arg->wa_Name, 1024)) continue;
        (*env)->SetObjectArrayElement(env, result, i, JamintNewLatin1(env, name));
    }
    if(name) FreeVec(name);
    ReplyMsg((struct Message *)msg);
    return result;
}
