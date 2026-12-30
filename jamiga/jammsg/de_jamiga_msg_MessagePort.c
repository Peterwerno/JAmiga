/*
 * File:    jamiga/jammsg/de_jamiga_msg_MessagePort.c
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
 * the class de.jamiga.msg.MessagePort
 */


#include <proto/dos.h>
#include <proto/exec.h>
#include <proto/keymap.h>
#include <devices/inputevent.h>
#include <intuition/intuition.h>

#include "jni.h"
#include "de_jamiga_msg_MessagePort.h"

#ifndef JA_DEBUGTRACE
#define JA_DEBUGTRACE(s) ((void)0)
#endif

extern struct SysBase *SysBase;
extern struct DOSBase *DOSBase;

/**
 * This method throws an exception
 *
 * @param env (JNIEnv *) the environment
 * @param exc (char *) the exception class
 * @param msg (char *) a message
 */
void ThrowException(JNIEnv *env, char *exc, char *msg) {
    jclass clazz;
    jmethodID constructor;
    jstring msgStr;
    jobject thr;

    clazz = (*env)->FindClass(env, exc);
    if(!clazz) return;

    if(msg) {
        constructor = (*env)->GetMethodID(env, clazz, "<init>", "(Ljava/lang/String;)V");
        if(!constructor) return;

        msgStr = (*env)->NewStringUTF(env, msg);

        thr = (*env)->NewObject(env, clazz, constructor, msgStr);
    }
    else {
        constructor = (*env)->GetMethodID(env, clazz, "<init>", "()V");
        if(!constructor) return;

        thr = (*env)->NewObject(env, clazz, constructor);
    }

    if(thr) (*env)->Throw(env, thr);
}

/**
 * This method finds a named port
 *
 * Class:   de_jamiga_msg_MessagePort
 * Method:  findPort
 * Type:    (Ljava/lang/String;)I
 *
 * @param env (JNIEnv *) the environment
 * @param clazz (jclass) the MessagePort class
 * @param name (jstring) the port name
 * @return a new MessagePort object
 */
JNIEXPORT jobject JNICALL Java_de_jamiga_msg_MessagePort_findPort(JNIEnv *env, jclass clazz, jstring name) {
    char *portName;
    struct MsgPort *port;
    jmethodID method;
    jobject retVal;

    if(!name) {
JA_DEBUGTRACE("de.jamiga.msg.MessagePort.exception.1\n");
        ThrowException(env, "java/lang/NullPointerException", NULL);
        return NULL;
    }

    portName = (char *)((*env)->GetStringUTFChars(env, name, NULL));
    if(!portName) {
JA_DEBUGTRACE("de.jamiga.msg.MessagePort.exception.2\n");
        ThrowException(env, "java/lang/NullPointerException", NULL);
        return NULL;
    }

    port = FindPort(portName);

    (*env)->ReleaseStringUTFChars(env, name, portName);
    if(!port) {
JA_DEBUGTRACE("de.jamiga.msg.MessagePort.exception.3\n");
        ThrowException(env, "de/jamiga/msg/MessagingException", "Port not found");
        return NULL;
    }

    method = (*env)->GetMethodID(env, clazz, "<init>", "(I)V");
    retVal = (*env)->NewObject(env, clazz, method, (int)port);

    return retVal;
}

/**
 * This method opens a new Message port
 *
 * Class:   de_jamiga_msg_MessagePort
 * Method:  openPort
 * Type:    (Ljava/lang/String;)I
 *
 * @param env (JNIEnv *) the environment
 * @param clazz (jclass) the MessagePort class
 * @param name (jstring) an optional name
 * @return a pointer to a messageport structure (jint)
 */
JNIEXPORT jint JNICALL Java_de_jamiga_msg_MessagePort_openPort(JNIEnv *env, jclass clazz, jstring name) {
    // COME BACK !!!! ignoring port name for now!!!
    struct MsgPort *port = CreateMsgPort();

    return (jint)port;
}

/**
 * This method waits on a port for an incoming message
 *
 * Class:   de_jamiga_msg_MessagePort
 * Method:  nativeWaitPort
 * Type:    (I)V
 *
 * @param env (JNIEnv *) the environment
 * @param clazz (jclass) the MessagePort class
 * @param portPtr (jint) the pointer to the port structure
 */
JNIEXPORT void JNICALL Java_de_jamiga_msg_MessagePort_nativeWaitPort(JNIEnv *env, jclass clazz, jint portPtr) {
    struct MsgPort *port = (struct MsgPort *)portPtr;
    int portSig = 1L << port->mp_SigBit;
    int sig;
    jclass excCl;
    jmethodID method;
    jobject obj;

    // Do not clear CTRL-E first: an interrupt that arrived just before
    // must still end the wait (see VMThread.interrupt)
    if(port->mp_MsgList.lh_Head->ln_Succ) return;
    sig = Wait(portSig | SIGBREAKF_CTRL_E);

    if(sig & SIGBREAKF_CTRL_E) {
        SetSignal(0L, SIGBREAKF_CTRL_E);
        excCl = (*env)->FindClass(env, "java/lang/InterruptedException");
        method = (*env)->GetMethodID(env, excCl, "<init>", "()V");
        obj = (*env)->NewObject(env, excCl, method);
        (*env)->Throw(env, obj);
    }
}

/* Finds the character of a key, and the one it has without shift and the
 * others; -1 when it has none, or several (cursor and function keys).
 * IDCMP_VANILLAKEY would do the first, but it does not tell when the key goes
 * up. */
static void MapKey(struct IntuiMessage *msg, jint *keys) {
    struct Library *KeymapBase = OpenLibrary((CONST_STRPTR)"keymap.library", 36);
    struct InputEvent event;
    UBYTE text[8];
    int i;

    if(!KeymapBase) return;
    event.ie_NextEvent = NULL;
    event.ie_Class = IECLASS_RAWKEY;
    event.ie_SubClass = 0;
    event.ie_Code = msg->Code;
    event.ie_Qualifier = msg->Qualifier;
    /* The keys before it, for accents. Only valid until the reply. */
    event.ie_EventAddress = msg->IAddress ? *(APTR *)msg->IAddress : NULL;
    for(i = 0; i < 2; i++) {
        if(MapRawKey(&event, (STRPTR)text, sizeof(text), NULL) == 1) keys[i] = text[0];
        event.ie_Qualifier &= IEQUALIFIER_NUMERICPAD;
        event.ie_EventAddress = NULL;
    }
    CloseLibrary(KeymapBase);
}

/**
 * This method waits for the next message of Intuition, copies what the
 * window peers need into an array and replies to it. Without an object for
 * the message it costs a small part of nativeGetMsg(). Movements of the mouse
 * that pile up are merged into the last one.
 *
 * Class:   de_jamiga_msg_MessagePort
 * Method:  nativeWaitIntuiMsg
 * Type:    (I[I)V
 *
 * @param env (JNIEnv *) the environment
 * @param clazz (jclass) the MessagePort class
 * @param portPtr (jint) the pointer to the port structure
 * @param data (jintArray) gets class, code, qualifier, mouse x, mouse y,
 *             the pointer to the window, and for a key that went down its
 *             character and the one without qualifiers (-1: none);
 *             all 0: there was a signal but no message
 */
JNIEXPORT void JNICALL Java_de_jamiga_msg_MessagePort_nativeWaitIntuiMsg(JNIEnv *env, jclass clazz, jint portPtr, jintArray data) {
    struct MsgPort *port = (struct MsgPort *)portPtr;
    struct IntuiMessage *msg, *next;
    jint values[8];
    int i;

    while(!(msg = (struct IntuiMessage *)GetMsg(port))) {
        Java_de_jamiga_msg_MessagePort_nativeWaitPort(env, clazz, portPtr);
        if((*env)->ExceptionOccurred(env)) return;
        // The signal was for the icons that were dropped on the window,
        // see Window.nativeAcceptIcons()
        if(!port->mp_MsgList.lh_Head->ln_Succ) {
            for(i = 0; i < 8; i++) values[i] = 0;
            (*env)->SetIntArrayRegion(env, data, 0, 8, values);
            return;
        }
    }

    if(msg->Class == IDCMP_MOUSEMOVE) {
        // Only this process takes messages from the port, so the first one
        // stays where it is
        for(;;) {
            next = (struct IntuiMessage *)port->mp_MsgList.lh_Head;
            if(!next->ExecMessage.mn_Node.ln_Succ) break;
            if(next->Class != IDCMP_MOUSEMOVE || next->Qualifier != msg->Qualifier ||
               next->IDCMPWindow != msg->IDCMPWindow) break;
            next = (struct IntuiMessage *)GetMsg(port);
            ReplyMsg((struct Message *)msg);
            msg = next;
        }
    }

    values[0] = msg->Class;
    values[1] = msg->Code;
    values[2] = msg->Qualifier;
    values[3] = msg->MouseX;
    values[4] = msg->MouseY;
    values[5] = (jint)msg->IDCMPWindow;
    values[6] = values[7] = -1;
    if(msg->Class == IDCMP_RAWKEY && !(msg->Code & IECODE_UP_PREFIX)) MapKey(msg, values + 6);
    ReplyMsg((struct Message *)msg);

    (*env)->SetIntArrayRegion(env, data, 0, 8, values);
}

/**
 * This methos sends a message to a port
 *
 * Class:   de_jamiga_msg_MessagePort
 * Method:  nativePutMsg
 * Type:    (ILde/jamiga/msg/Message;)V
 *
 * @param env (JNIEnv *) the environment
 * @param clazz (jclass) the MessagePort class
 * @param portPtr (jint) the pointer to the port structre
 * @param message (jobject) the message to be sent
 */
JNIEXPORT void JNICALL Java_de_jamiga_msg_MessagePort_nativePutMsg(JNIEnv *env, jclass clazz, jint portPtr, jobject message) {
    struct MsgPort *port = (struct MsgPort *)portPtr;
    jclass msgCl = (*env)->FindClass(env, "de/jamiga/msg/Message");
    jmethodID method = (*env)->GetMethodID(env, msgCl, "getMessagePtr", "()I");
    struct Message *msg;

    msg = (struct Message *)((*env)->CallIntMethod(env, message, method));

    PutMsg(port, msg);
}

/**
 * This method reads a message from a port
 *
 * Class:   de_jamiga_msg_MessagePort
 * Method:  nativeGetMsg
 * Type:    (I)Lde/jamiga/msg/Message;
 *
 * @param env (JNIEnv *) the environment
 * @param clazz (jclass) the MessagePort class
 * @param portPtr (jint) the pointer to the port structure
 * @param expectedLength (jint) the expected length or -1
 * @return the message (jobject)
 */
JNIEXPORT jobject JNICALL Java_de_jamiga_msg_MessagePort_nativeGetMsg(JNIEnv *env, jclass clazz, jint portPtr, jint expectedLength) {
    struct MsgPort *port = (struct MsgPort *)portPtr;
    struct Message *msg;
    jclass msgCl;
    jmethodID method;
    jbyteArray content;
    jobject replyPort = NULL;
    int length;
    unsigned char *src;
    jobject retVal;

    // Read message
    msg = GetMsg(port);

    if(!msg) return NULL;

    // check for reply port
    if(msg->mn_ReplyPort) {
        method = (*env)->GetMethodID(env, clazz, "<init>", "(I)V");
        replyPort = (*env)->NewObject(env, clazz, method, (int)msg->mn_ReplyPort);
    }

    // loading content
    if(expectedLength < 0) {
#if (JA_TARGETOS == JA_AROS) || (JA_TARGETOS == JA_MORPHOS)
        length = msg->mn_Length - sizeof(struct Message);
#else
        length = msg->mn_Length;
#endif
    }
    else {
        length = expectedLength;
    }

    if(length < 0) length = 0;
    content = (*env)->NewByteArray(env, length);
    if(length) {
        src = (char *)((int)msg + sizeof(struct Message));
        (*env)->SetByteArrayRegion(env, content, 0, length, src);
    }

    // create new Message object
    msgCl = (*env)->FindClass(env, "de/jamiga/msg/Message");
    method = (*env)->GetMethodID(env, msgCl, "<init>", "([BLde/jamiga/msg/MessagePort;I)V");
    retVal = (*env)->NewObject(env, msgCl, method, content, replyPort, (int)msg);

    // done
    return retVal;
}

/**
 * This method closes a previously opened messageport
 *
 * Class:   de_jamiga_msg_MessagePort
 * Method:  nativeClose
 * Type:    (I)V
 *
 * @param env (JNIEnv *) the environment
 * @param clazz (jclass) the MessagePort class
 * @param portPtr (jint) the pointer to the port structure
 */
JNIEXPORT void JNICALL Java_de_jamiga_msg_MessagePort_nativeClose(JNIEnv *env, jclass clazz, jint portPtr) {
    struct MsgPort *port = (struct MsgPort *)portPtr;

    DeleteMsgPort(port);
}




