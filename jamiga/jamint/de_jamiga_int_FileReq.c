/*
 * File:    jamiga/jamint/de_jamiga_int_FileReq.c
 * Project: JAmiga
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
 * the class de.jamiga.intuition.FileRequester: the file requester of
 * asl.library. The library is only open while there is a requester.
 */

#include <exec/memory.h>
#include <dos/dos.h>
#include <dos/dosasl.h>
#include <libraries/asl.h>
#include <utility/hooks.h>

#include <proto/exec.h>
#include <proto/asl.h>

#include "SDI_compiler.h"

#include "jni.h"
#include "jamint.h"
#include "de_jamiga_int_FileReq.h"

extern struct ExecBase *SysBase;

struct Library *AslBase = NULL;

struct JavaRequester {
    struct FileRequester *req;
    /* asl.library copies the start values, but not the title */
    char *title;
    struct Hook hook;
    /* For the hook, while the requester is open */
    JNIEnv *env;
    jobject obj;
    jmethodID accept;
    struct Task *task;
};

/* A string of the Amiga (ISO 8859-1) as a Java string */
jstring JamintNewLatin1(JNIEnv *env, const char *s) {
    jchar *chars;
    jstring result;
    int i, n = 0;

    if(!s) s = "";
    while(s[n]) n++;
    chars = AllocVec((n + 1) << 1, MEMF_PUBLIC);
    if(!chars) return NULL;
    for(i = 0; i < n; i++) chars[i] = (UBYTE)s[i];
    result = (*env)->NewString(env, chars, n);
    FreeVec(chars);
    return result;
}

/*
 * asl.library asks for each file whether to show it. Java can only be
 * called in the process of the Java thread; when asl.library calls from
 * another one all files are shown. So they are with the asl.library 50.11
 * of AROS/68k, which passes the wrong registers (the requester in a1).
 */
static SAVEDS ASM ULONG AcceptFile(REG(a0, struct Hook *hook), REG(a2, struct FileRequester *fr), REG(a1, struct AnchorPath *ap)) {
    struct JavaRequester *r = (struct JavaRequester *)hook->h_Data;
    JNIEnv *env = r->env;
    jstring drawer, name;
    jboolean ok;

    if((APTR)ap == (APTR)r->req) return TRUE;
    if(ap->ap_Info.fib_DirEntryType > 0 || FindTask(NULL) != r->task || !r->accept) return TRUE;
    drawer = JamintNewLatin1(env, (const char *)fr->fr_Drawer);
    name = JamintNewLatin1(env, (const char *)ap->ap_Info.fib_FileName);
    if(!drawer || !name) return TRUE;
    ok = (*env)->CallBooleanMethod(env, r->obj, r->accept, drawer, name);
    if((*env)->ExceptionOccurred(env)) {
        (*env)->ExceptionClear(env);
        return TRUE;
    }
    return ok ? TRUE : FALSE;
}

/**
 * This method prepares a file requester
 *
 * Class:   de_jamiga_int_FileRequester
 * Method:  nativeCreate
 * Type:    (Ljava/lang/String;Ljava/lang/String;Ljava/lang/String;ZZII)I
 *
 * @param env (JNIEnv *) the environment
 * @param obj (jobject) the "this" object
 * @param title (jstring) the title of its window
 * @param drawer (jstring) the drawer to show first
 * @param file (jstring) the file name to start with
 * @param save (jboolean) true to choose a file to write
 * @param filter (jboolean) call accept() for each file
 * @param x (jint) where the window opens
 * @param y (jint)
 * @return a pointer for the other methods, 0 without asl.library or memory
 */
JNIEXPORT jint JNICALL Java_de_jamiga_intuition_FileRequester_nativeCreate(JNIEnv *env, jobject obj, jstring title, jstring drawer, jstring file, jboolean save, jboolean filter, jint x, jint y) {
    struct JavaRequester *r;
    struct Library *base = OpenLibrary("asl.library", 38);
    char *cDrawer, *cFile;

    if(!base) return 0;
    AslBase = base;
    r = AllocVec(sizeof(struct JavaRequester), MEMF_PUBLIC | MEMF_CLEAR);
    if(!r) {
        CloseLibrary(base);
        return 0;
    }
    r->title = JamintLatin1(env, title);
#ifdef JA_NATIVE_PPC
    JaInitHook(&r->hook, AcceptFile);
#else
    r->hook.h_Entry = (APTR)AcceptFile;
#endif
    r->hook.h_Data = r;
    cDrawer = JamintLatin1(env, drawer);
    cFile = JamintLatin1(env, file);
    if(r->title && cDrawer && cFile) {
        struct TagItem tags[] = {
            { ASLFR_TitleText, (ULONG)r->title },
            { ASLFR_InitialDrawer, (ULONG)cDrawer },
            { ASLFR_InitialFile, (ULONG)cFile },
            { ASLFR_InitialLeftEdge, x },
            { ASLFR_InitialTopEdge, y },
            { ASLFR_DoSaveMode, save ? TRUE : FALSE },
            { ASLFR_RejectIcons, TRUE },
            { filter ? ASLFR_FilterFunc : TAG_IGNORE, (ULONG)&r->hook },
            { TAG_END, 0 }
        };
        r->req = AllocAslRequest(ASL_FileRequest, tags);
    }
    if(cDrawer) FreeVec(cDrawer);
    if(cFile) FreeVec(cFile);
    if(!r->req) {
        if(r->title) FreeVec(r->title);
        FreeVec(r);
        CloseLibrary(base);
        return 0;
    }
    return (jint)r;
}

/**
 * This method shows the requester and waits for the user
 *
 * Class:   de_jamiga_int_FileRequester
 * Method:  nativeRequest
 * Type:    (I)Z
 *
 * @param env (JNIEnv *) the environment
 * @param obj (jobject) the "this" object
 * @param ptr (jint) the result of nativeCreate()
 * @return true when a file was chosen
 */
JNIEXPORT jboolean JNICALL Java_de_jamiga_intuition_FileRequester_nativeRequest(JNIEnv *env, jobject obj, jint ptr) {
    struct JavaRequester *r = (struct JavaRequester *)ptr;
    jclass clazz = (*env)->FindClass(env, "de/jamiga/intuition/FileRequester");

    r->env = env;
    r->obj = obj;
    r->task = FindTask(NULL);
    r->accept = clazz ? (*env)->GetMethodID(env, clazz, "accept", "(Ljava/lang/String;Ljava/lang/String;)Z") : NULL;
    return AslRequest(r->req, NULL) ? JNI_TRUE : JNI_FALSE;
}

/**
 * This method returns what was chosen
 *
 * Class:   de_jamiga_int_FileRequester
 * Method:  nativeResult
 * Type:    (IZ)Ljava/lang/String;
 *
 * @param env (JNIEnv *) the environment
 * @param obj (jobject) the "this" object
 * @param ptr (jint) the result of nativeCreate()
 * @param file (jboolean) true: the file, false: its drawer
 */
JNIEXPORT jstring JNICALL Java_de_jamiga_intuition_FileRequester_nativeResult(JNIEnv *env, jobject obj, jint ptr, jboolean file) {
    struct JavaRequester *r = (struct JavaRequester *)ptr;

    return JamintNewLatin1(env, (const char *)(file ? r->req->fr_File : r->req->fr_Drawer));
}

/**
 * This method closes a requester that waits in another process: its
 * nativeRequest() returns false
 *
 * Class:   de_jamiga_int_FileRequester
 * Method:  nativeAbort
 * Type:    (I)V
 */
JNIEXPORT void JNICALL Java_de_jamiga_intuition_FileRequester_nativeAbort(JNIEnv *env, jobject obj, jint ptr) {
    struct JavaRequester *r = (struct JavaRequester *)ptr;

    AbortAslRequest(r->req);
}

/**
 * This method frees the requester
 *
 * Class:   de_jamiga_int_FileRequester
 * Method:  nativeFree
 * Type:    (I)V
 */
JNIEXPORT void JNICALL Java_de_jamiga_intuition_FileRequester_nativeFree(JNIEnv *env, jobject obj, jint ptr) {
    struct JavaRequester *r = (struct JavaRequester *)ptr;

    FreeAslRequest(r->req);
    FreeVec(r->title);
    FreeVec(r);
    CloseLibrary(AslBase);
}
