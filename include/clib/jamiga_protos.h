/*
 * File:    include/clib/jamiga_protos.h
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
 * Peter Werno
 * Alpenroderstr. 26
 * 65936 Frankfurt
 * Germany
 *
 * info -at- jamiga -dot- org
 */

/*
 * This file is the clib/protos - header for the main JAmiga library
 * The JAmiga library will contain the virtual machine. It will be called
 * by a small command-line application.
 */


#ifndef CLIB_JAMIGA_PROTOS_H
#define CLIB_JAMIGA_PROTOS_H

//#ifndef  LIBRARIES_JAMIGA_H
//#include <libraries/jamiga.h>
//#endif
#include "jni.h"

ULONG GetVersion();
ULONG JNI_GetDefaultJavaVMInitArgs(void *args);
ULONG JNI_CreateJavaVM(JavaVM **vms, void **args, void *arg2);
ULONG JNI_GetCreatedJavaVMs(JavaVM **vms, int size, int *size2);
ULONG JNI_OnLoad(JavaVM *vm, void *arg);
VOID JNI_OnUnload(JavaVM *vm, void *arg);

#endif	/*  CLIB_JAMIGA_PROTOS_H  */
