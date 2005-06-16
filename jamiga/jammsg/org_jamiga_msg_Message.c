/*
 * File:    jamiga/jammsg/org_jamiga_msg_Message.c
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
 * the class org.jamiga.msg.Message
 */


#include <proto/dos.h>
#include <proto/exec.h>

#include "jni.h"
#include "org_jamiga_msg_Message.h"

extern struct SysBase *SysBase;

/**
 * This method creates a new message structure with the given message
 *
 * Class:   org_jamiga_msg_Message
 * Method:  nativeCreateMessage
 * Type:    ([BLorg/jamiga/msg/MessagePort;)I
 *
 * @param env (JNIEnv *) the environment
 * @param clazz (jclass) the class Message
 * @param content (jbyteArray) the message content
 * @param replyPort (jobject) the reply port (optional, can be null)
 * @return the message port pointer (jint)
 */
JNIEXPORT jint JNICALL Java_org_jamiga_msg_Message_nativeCreateMessage(JNIEnv *env, jclass clazz, jbyteArray content, jobject replyPort) {
    int i, length = 0;
    struct Message *msg;
    jbyte *msgContent;
    unsigned char *dest;
    jclass msgPortCl;
    jmethodID method;

    // first, get length of array, if array is not null
    if(content) length = (*env)->GetArrayLength(env, content);

    // Now create new message structure
    msg = AllocVec(sizeof(struct Message) + length, MEMF_PUBLIC);
    if(!msg) return 0;

#if (JA_TARGETOS == JA_AROS) || (JA_TARGETOS == JA_MORPHOS)
    msg->mn_Length = sizeof(struct Message) + length;
#else
    msg->mn_Lenght = length;
#endif
    msg->mn_ReplyPort = NULL;
    msg->mn_Node.ln_Name = NULL;

    // obtain reply port
    if(replyPort) {
        msgPortCl = (*env)->FindClass(env, "org/jamiga/msg/MessagePort");
        if(!msgPortCl) return 0;
        method = (*env)->GetMethodID(env, msgPortCl, "getPortPtr", "()I");
        if(!method) return 0;

        msg->mn_ReplyPort = (struct MsgPort *)((*env)->CallIntMethod(env, replyPort, method));
    }

    // Copy content
    if(content) {
        msgContent = (*env)->GetByteArrayElements(env, content, NULL);
        if(!msgContent) return 0;

        dest = (char *)((int)msg + sizeof(struct Message));
        for(i=0; i<length; i++) {
            dest[i] = msgContent[i];
        }
    }

    // Finished
    return (jint)msg;
}

/**
 * This method sends a reply for a given message
 *
 * Class:   org_jamiga_msg_Message
 * Method:  nativeReply
 * Type:    (I)V
 *
 * @param env (JNIEnv *) the environment
 * @param clazz (jclass) the Message class
 * @param messagePtr (jint) a pointer to the message structure
 */
JNIEXPORT void JNICALL Java_org_jamiga_msg_Message_nativeReply(JNIEnv *env, jclass clazz, jint messagePtr) {
    struct Message *msg = (struct Message *)messagePtr;

    ReplyMsg(msg);
}

/**
 * This method deallocates a previously created message
 *
 * Class:   org_jamiga_msg_Message
 * Method:  nativeDeallocateMessage
 * Type:    (I)V
 *
 * @param env (JNIEnv *) the environment
 * @param clazz (jclass) the Message class
 * @param messagePtr (jint)
 */
JNIEXPORT void JNICALL Java_org_jamiga_msg_Message_nativeDeallicateMessage(JNIEnv *env, jclass clazz, jint messagePtr) {
    FreeVec((struct Message *)messagePtr);
}


