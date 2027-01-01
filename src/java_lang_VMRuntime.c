/*
 * File:    src/java_lang_VMRuntime.c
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
 * This file implements the native methods of the java.lang.VMRuntime class
 */

#include <setjmp.h>
#include "config.h"
#include "java_lang_VMRuntime.h"
#include "java_lang_VMSystem.h"
#include "natives.h"
#include "gc.h"
#include "libs.h"
#include "fileio.h"
#include "vmprof.h"
#include "ctrlc.h"
#include "language.h"
#ifdef JAMIGA_JDK17
#include "../java17/java17.h"
#endif
#include <stdlib.h>
#include <string.h>
#include <proto/dos.h>
#include <proto/exec.h>

/**
 * This method returns the number of available processors
 *
 * Class:   java.lang.VMRuntime
 * Method:  availableProcessors
 * Type:    ()I
 * STATICMETHOD
 *
 * @param env (JNIEnv *) the environment
 * @param frame (struct MethodFrame *)
 */
void JAmiga_java_lang_VMRuntime_availableProcessors(JNIEnv *env, struct MethodFrame *frame) {
    // Return that we only have 1 processor:
    frame->stack[frame->stackPointer++] = 1;
}

/**
 * This method returns the free memory on the heap
 *
 * Class:   java.lang.VMRuntime
 * Method:  freeMemory
 * Type:    ()J
 * STATICMETHOD
 *
 * @param env (JNIEnv *) the environment
 * @param frame (struct MethodFrame *)
 */
void JAmiga_java_lang_VMRuntime_freeMemory(JNIEnv *env, struct MethodFrame *frame) {
    JavaVM *vm = (JavaVM *)(*env)->reserved0;
    struct JavaHeapDescriptor *jhd = (struct JavaHeapDescriptor *)(*vm)->reserved0;

    frame->stack[frame->stackPointer++] = 0;
    frame->stack[frame->stackPointer++] = jhd->remainingHeap;
}

/**
 * This method returns the total heap size
 *
 * Class:   java.lang.VMRuntime
 * Method:  totalMemory
 * Type:    ()J
 * STATICMETHOD
 *
 * @param env (JNIEnv *) the environment
 * @param frame (struct MethodFrame *)
 */
void JAmiga_java_lang_VMRuntime_totalMemory(JNIEnv *env, struct MethodFrame *frame) {
    JavaVM *vm = (JavaVM *)(*env)->reserved0;
    struct JavaHeapDescriptor *jhd = (struct JavaHeapDescriptor *)(*vm)->reserved0;

    frame->stack[frame->stackPointer++] = 0;
    frame->stack[frame->stackPointer++] = jhd->totalSize;
}

/**
 * The maximum number of bytes available in the heap in one piece
 *
 * Class:   java.lang.VMRuntime
 * Method:  maxMemory
 * Type:    ()J
 * STATICMETHOD
 *
 * @param env (JNIEnv *) the environment
 * @param frame (struct MethodFrame *)
 */
void JAmiga_java_lang_VMRuntime_maxMemory(JNIEnv *env, struct MethodFrame *frame) {
    JavaVM *vm = (JavaVM *)(*env)->reserved0;
    struct JavaHeapDescriptor *jhd = (struct JavaHeapDescriptor *)(*vm)->reserved0;

    frame->stack[frame->stackPointer++] = 0;
    frame->stack[frame->stackPointer++] = jhd->remainingHeap;

    // COME BACK !!!! (at one point, do the actual calculation)
}

/**
 * Run the garbage collector
 *
 * Class:   java.lang.VMRuntime
 * Method:  gc
 * Type:    ()V
 * STATICMETHOD
 *
 * @param env (JNIEnv *) the environment
 * @param frame (struct MethodFrame *)
 */
void JAmiga_java_lang_VMRuntime_gc(JNIEnv *env, struct MethodFrame *frame) {
    // Garbage is freed in the second round that misses it (see RunGCInner). A
    // program that asks expects it to be gone now, and WeakReferences empty
    RunGC(env);
    RunGC(env);
}

/**
 * Run the finalizers
 *
 * Class:   java.lang.VMRuntime
 * Method:  runFinalization
 * Type:    ()V
 * STATICMETHOD
 *
 * @param env (JNIEnv *) the environment
 * @param frame (struct MethodFrame *)
 */
void JAmiga_java_lang_VMRuntime_runFinalization(JNIEnv *env, struct MethodFrame *frame) {
    // COME BACK !!!!
}

/**
 * Run finalizers on all finalizationable objects
 *
 * Class:   java.lang.VMRuntime
 * Method:  runFinalizationForExit
 * Type:    ()V
 * STATICMETHOD
 *
 * @param env (JNIEnv *) the environment
 * @param frame (struct MethodFrame *)
 */
void JAmiga_java_lang_VMRuntime_runFinalizationForExit(JNIEnv *env, struct MethodFrame *frame) {
    // COME BACK !!!!
}

/**
 * Switch the instruction tracer on/off
 *
 * Class:   java.lang.VMRuntime
 * Method:  traceInstructions
 * Type:    (Z)V
 * STATICMETHOD
 *
 * @param env (JNIEnv *) the environment
 * @param frame (struct MethodFrame *)
 */
void JAmiga_java_lang_VMRuntime_traceInstructions(JNIEnv *env, struct MethodFrame *frame) {
    // JAmiga will not implement this feature
}

/**
 * Switchin the method call tracer on/off
 *
 * Class:   java.lang.VMRuntime
 * Method:  traceMethodCalls
 * Type:    (Z)V
 * STATICMETHOD
 *
 * @param env (JNIEnv *) the environment
 * @param frame (struct MethodFrame *)
 */
void JAmiga_java_lang_VMRuntime_traceMethodCalls(JNIEnv *env, struct MethodFrame *frame) {
    // Only with JAMIGAPROF=samples: samples where the time goes
    VmProfSampling(frame->locals[0]);
    if(frame->locals[0]) VmProfResetMethods((void *)*(JavaVM *)(*env)->reserved0);
}

/**
 * Switching the running of finalizers on exit
 *
 * Class:   java.lang.VMRuntime
 * Method:  runFinalizersOnExit
 * Type:    (Z)V
 * STATICMETHOD
 *
 * @param env (JNIEnv *) the environment
 * @param frame (struct MethodFrame *)
 */
void JAmiga_java_lang_VMRuntime_runFinalizersOnExit(JNIEnv *env, struct MethodFrame *frame) {
    // COME BACK !!!!
}

struct Task *jamigaMainTask = NULL;
JNIEnv *jamigaMainEnv = NULL;
volatile int jamigaExitRequested = 0;
volatile int jamigaExitCode = 0;
volatile int jamigaStopping = 0;
volatile int jamigaEnding = 0;

/**
 * Ends the VM: stops the other threads, runs the exit finalizers, frees
 * everything and exits. Only called in the main process.
 *
 * @param env (JNIEnv *) main's environment
 * @param code (int) the exit code
 */
void JaExitVM(JNIEnv *env, int code) {
    JavaVM *vm = (JavaVM *)((*env)->reserved0);

    JaStopWatcher();

    // Now browse all objects for more threads and (if not this thread)
    StopAllTasks(*vm);
    JaCloseLoops(vm);
    VmProfReport();
    VmProfReportMethods(*vm);
    VmProfReportSamples(*vm);

    // Release memory
    CallFinalizersForExit(env);
#ifdef JAMIGA_JDK17
    Java17CloseFiles();
#endif
    // Same clean-up as JNI_DestroyJavaVM: without it every System.exit()
    // left the native libraries open and the class arena and the memory
    // pool allocated until the next reboot.
    DestroyLibraries(vm);
    CloseClassPathZips(vm);
    DestructHeap(*vm);
    ClassMemFreeAll();
    InternFreeAll();
    OSFreeAllMemory();

    JaReportBreak();
    exit(code);
}

/**
 * The VM ends its threads by interrupting them. In the JDK they just stop, so
 * a wait() or sleep() of the program must not throw an exception, which many
 * programs report as an error. The classes of the library get it, because
 * some have to close something (a device, for example).
 *
 * @param env (JNIEnv *) the thread's environment
 * @param frame (struct MethodFrame *) the native method that has waited
 * @return 1 if the thread must end here
 */
int JaEndsHere(JNIEnv *env, struct MethodFrame *frame) {
    JavaVM *vm = (JavaVM *)(*env)->reserved0;
    struct ClassInfo *cl;
    const char *name;

    if(jamigaStopping) return 1;
    if(!jamigaEnding || FindTask(NULL) == jamigaMainTask) return 0;
    for(frame = frame->caller; frame; frame = frame->caller) {
        if(!frame->runningMethod || !frame->runningMethod->clazz) continue;
        cl = (struct ClassInfo *)GetHeapAddress(*vm, (HEAPHANDLE)frame->runningMethod->clazz);
        if(!cl) return 0;
        name = (const char *)cl->className;
        if(!strncmp(name, "java/lang/", 10)) continue;
        return strncmp(name, "java/", 5) && strncmp(name, "javax/", 6) &&
               strncmp(name, "gnu/", 4) && strncmp(name, "de/jamiga/", 10);
    }
    return 0;
}

/**
 * After an interrupted wait: ends the current thread if the VM is about to
 * exit and the thread did not end after the first interrupts
 *
 * @param env (JNIEnv *) the thread's environment
 */
void JaEndThread(JNIEnv *env) {
    struct VMThread *thrd = (struct VMThread *)(*env)->reserved1;

    if((jamigaStopping || jamigaEnding) && thrd && thrd->exitJump && FindTask(NULL) != jamigaMainTask)
        longjmp(*(jmp_buf *)thrd->exitJump, 1);
}

/**
 * This method will terminate the VM
 *
 * Class:   java.lang.VMRuntime
 * Method:  exit
 * Type:    (I)V
 * STATICMETHOD
 *
 * @param env (JNIEnv *) the environment
 * @param frame (struct MethodFrame *)
 */
void JAmiga_java_lang_VMRuntime_exit(JNIEnv *env, struct MethodFrame *frame) {
    struct VMThread *thrd = (struct VMThread *)(*env)->reserved1;
    jint result = frame->locals[0];

    // exit() only ends the process it is called in: another thread hands
    // the exit to main (which waits for it or is woken by CTRL-E) and
    // ends itself (back to startThread)
    if(jamigaMainTask && FindTask(NULL) != jamigaMainTask && thrd && thrd->exitJump) {
        jamigaExitCode = result;
        jamigaExitRequested = 1;
        // main may be in a loop
        JaOpenLoops((JavaVM *)(*env)->reserved0);
        Signal(jamigaMainTask, SIGBREAKF_CTRL_E);
        longjmp(*(jmp_buf *)thrd->exitJump, 1);
    }
    JaExitVM(env, result);
}

/**
 * Loads a file ( I *guess* this will load a library !!! )
 *
 * Class:   java.lang.VMRuntime
 * Method:  nativeLoad
 * Type:    (Ljava/lang/String;)I
 * STATICMETHOD
 *
 * @param env (JNIEnv *) the environment
 * @param frame (struct MethodFrame *)
 */
void JAmiga_java_lang_VMRuntime_nativeLoad(JNIEnv *env, struct MethodFrame *frame) {
    JavaVM *vm = (JavaVM *)(*env)->reserved0;
    jstring str = (jstring)frame->locals[0];
    const char *fileName = (*env)->GetStringUTFChars(env, str, NULL);

    int ok = (RegisterLibrary(vm, (char *)fileName) == JNI_OK);

    (*env)->ReleaseStringUTFChars(env, str, (char *)fileName);
    // 0 lets Runtime.loadLibrary() try the next path entry
    frame->stack[frame->stackPointer++] = ok ? 1 : 0;
}

/**
 * Transfer a library short name into the full name
 *
 * Class:   java.lang.VMRuntime
 * Method:  nativeGetLibname
 * Type:    (Ljava/lang/String;Ljava/lang/String;)Ljava/lang/String;
 * STATICMETHOD
 *
 * @param env (JNIEnv *) the environment
 * @param frame (struct MethodFrame *)
 */
void JAmiga_java_lang_VMRuntime_nativeGetLibname(JNIEnv *env, struct MethodFrame *frame) {
    jstring fileName = (jstring)frame->locals[1];
    const char *name = fileName ? (*env)->GetStringUTFChars(env, fileName, NULL) : NULL;
    char buf[128];
    jstring result = NULL;

    // name + ".library", built here: through StringBuffer it took 30 ms
    if(name) {
        if(strlen(name) < sizeof(buf) - 9) {
            strcpy(buf, name);
            strcat(buf, ".library");
            result = (*env)->NewStringUTF(env, buf);
        }
        (*env)->ReleaseStringUTFChars(env, fileName, name);
    }
    frame->stack[frame->stackPointer++] = (unsigned long)result;
}

/*
 * The place for the settings of programs (user.home): the Workbench volume,
 * because classic AmigaOS has no user homes, or RAM: when nothing can be
 * written there (a live CD such as that of MorphOS)
 */
static char *HomeDirectory(void) {
    struct InfoData *info;
    char *home = "SYS:";
    BPTR lock = Lock((STRPTR)"SYS:", ACCESS_READ);

    if(!lock) return home;
    // AllocVec(), because it must be long word aligned
    info = AllocVec(sizeof(struct InfoData), MEMF_PUBLIC | MEMF_CLEAR);
    if(info) {
        if(Info(lock, info) && info->id_DiskState == ID_WRITE_PROTECTED) home = "RAM:";
        FreeVec(info);
    }
    UnLock(lock);
    return home;
}

/* java -Dfile.encoding=name: the class library reads it when the VM starts */
const char *jaFileEncoding = "8859_1";

/**
 * This method adds a property information to a properties object
 *
 * @param env (JNIEnv *) the environment
 * @param props (jobject) the properties object
 * @param name (char *) the property name
 * @param value (char *) the property value
 */
void AddProperty(JNIEnv *env, jobject props, char *name, char *value) {
    jclass propCl = (*env)->GetObjectClass(env, props);
    jmethodID methodID = (*env)->GetMethodID(env, propCl, "setProperty", "(Ljava/lang/String;Ljava/lang/String;)Ljava/lang/Object;");

    jstring propName = (*env)->NewStringUTF(env, name);
    jstring propValue = (*env)->NewStringUTF(env, value);

    (*env)->CallObjectMethod(env, props, methodID, propName, propValue);
}

/*
 * The default for java.library.path: the drawer Libs next to java, if
 * JAmiga's libraries are in there, else LIBS: like any Amiga library. The
 * full path is used because PROGDIR: is not the same in every process.
 */
static char *DefaultLibraryPath(char *buf, int size) {
#ifdef JA_AMIGA
    BPTR dir;

    if((dir = GetProgramDir()) && NameFromLock(dir, (STRPTR)buf, size) &&
       AddPart((STRPTR)buf, (STRPTR)"Libs", size) &&
       FileExists("PROGDIR:Libs/javalang.library"))
        return buf;   // Runtime.loadLibrary() appends the "/"
#endif
    return "LIBS:";
}

/* The drawer of the java command */
static char *JavaHome(char *buf, int size) {
#ifdef JA_AMIGA
    BPTR dir = GetProgramDir();

    if(dir && NameFromLock(dir, (STRPTR)buf, size)) return buf;
#endif
    return "Java:";
}

/**
 * The files of the class library, for sun.boot.class.path: programs that
 * contain a Java compiler or parser (NetBeans) look there for the classes.
 */
static char *BootClassPath(struct VMInfo *vmInfo, char *buf, int size) {
    char *out = buf;
    int i;

    *buf = 0;
    for(i = 0; vmInfo && i < 3 && i < vmInfo->classPathCount; i++) {
        char *path = vmInfo->classPaths[i];
        int len;

        if(!strstr(path, ".zip")) break;
        if(out > buf) *out++ = ',';
#ifdef JA_AMIGA
        if(!strncmp(path, "PROGDIR:", 8)) {
            BPTR dir = GetProgramDir();
            int left = size - (int)(out - buf);

            if(!dir || !NameFromLock(dir, (STRPTR)out, left) || !AddPart((STRPTR)out, (STRPTR)(path + 8), left)) {
                *buf = 0;
                return buf;
            }
            out += strlen(out);
            if(size - (int)(out - buf) < 2) break;
            continue;
        }
#endif
        len = strlen(path);
        if(len + 2 > size - (int)(out - buf)) {
            *buf = 0;
            return buf;
        }
        strcpy(out, path);
        out += len;
    }
    return buf;
}

/**
 * Add all required System properties
 *
 * Class:   java.lang.VMRuntime
 * Method:  insertSystemProperties
 * Type:    (Ljava/util/Properties;)V
 * STATICMETHOD
 *
 * @param env (JNIEnv *) the environment
 * @param frame (struct MethodFrame *)
 */
void JAmiga_java_lang_VMRuntime_insertSystemProperties(JNIEnv *env, struct MethodFrame *frame) {
    char *libPath = getenv("JAMIGALIBPATH");
    char pathBuf[512];
    jobject props = (jobject)frame->locals[0];
    JavaVM *vm = (JavaVM *)(*env)->reserved0;
    struct VMInfo *vmInfo = (struct VMInfo *)(*vm)->reserved2;

    AddProperty(env, props, "java.version", "1.4.2");
    AddProperty(env, props, "java.vendor", "JAmiga");
    AddProperty(env, props, "java.vendor.url", "https://jamiga.de/");
    AddProperty(env, props, "java.home", JavaHome(pathBuf, sizeof(pathBuf)));
    AddProperty(env, props, "java.vm.specification.version", "1.4");
    AddProperty(env, props, "java.vm.specification.vendor", "Sun Microsystems");
    AddProperty(env, props, "java.vm.specification.name", "Java");
    AddProperty(env, props, "java.vm.version", "1.4");
    AddProperty(env, props, "java.vm.vendor", "JAmiga");
    AddProperty(env, props, "java.vm.name", "JAmiga");
    AddProperty(env, props, "java.specification.version", "1.4");
    AddProperty(env, props, "java.specification.vendor", "Sun Microsystems");
    AddProperty(env, props, "java.specification.name", "Java");
    AddProperty(env, props, "java.class.version", "48.0");
    AddProperty(env, props, "java.class.path", (vmInfo && vmInfo->userClassPath)?vmInfo->userClassPath:"");
    AddProperty(env, props, "java.library.path", (libPath && *libPath)?libPath:DefaultLibraryPath(pathBuf, sizeof(pathBuf)));
    AddProperty(env, props, "sun.boot.class.path", BootClassPath(vmInfo, pathBuf, sizeof(pathBuf)));
    AddProperty(env, props, "java.io.tmpdir", "T:");
#ifndef JA_NATIVE_PPC
    AddProperty(env, props, "java.compiler", "JAmiga JIT");
#else
    AddProperty(env, props, "java.compiler", "");
#endif
    AddProperty(env, props, "java.ext.dirs", "");

#if JA_TARGETOS==JA_CLASSIC
    AddProperty(env, props, "os.name", "Amiga OS");
    AddProperty(env, props, "os.version", "3.x");
#elif JA_TARGETOS==JA_AROS
    AddProperty(env, props, "os.name", "Amiga Research OS");
    AddProperty(env, props, "os.version", "3.1");
#elif JA_TARGETOS==JA_AMIGAOS4
    AddProperty(env, props, "os.name", "Amiga OS");
    AddProperty(env, props, "os.version", "4.1");
#elif JA_TARGETOS==JA_MORPHOS
    AddProperty(env, props, "os.name", "MorphOS");
    AddProperty(env, props, "os.version", "3.x");
#elif JA_TARGETOS==JA_MACOSX
    AddProperty(env, props, "os.name", "Apple Macintosh OS X");
    AddProperty(env, props, "os.version", "10.x");
#elif JA_TARGETOS==JA_LINUX
    AddProperty(env, props, "os.name", "Linux");
    AddProperty(env, props, "os.version", "unknown");
#elif JA_TARGETOS==JA_NUOS
    AddProperty(env, props, "os.name", "NUOS");
    AddProperty(env, props, "os.version", "unknown");
#else
    AddProperty(env, props, "os.name", "Unknown");
    AddProperty(env, props, "os.version", "unknown");
#endif

#if JA_PROCESSOR==JA_M68000
    AddProperty(env, props, "os.arch", "Motorola 68000");
#elif JA_PROCESSOR==JA_M68020
    AddProperty(env, props, "os.arch", "Motorola 68020");
#elif JA_PROCESSOR==JA_M68040
    AddProperty(env, props, "os.arch", "Motorola 68040");
#elif JA_PROCESSOR==JA_M68060
    AddProperty(env, props, "os.arch", "Motorola 68060");
#elif JA_PROCESSOR==JA_PPC
    AddProperty(env, props, "os.arch", "ppc");
#elif JA_PROCESSOR==JA_PPC_ALTIVEC
    AddProperty(env, props, "os.arch", "Power PC with Altivec");
#elif JA_PROCESSOR==JA_INTEL
    AddProperty(env, props, "os.arch", "Intel x86");
#else
    AddProperty(env, props, "os.arch", "uknown");
#endif

    AddProperty(env, props, "file.separator", "/");
    AddProperty(env, props, "file.encoding", (char *)jaFileEncoding);
    AddProperty(env, props, "path.separator", ",");
    AddProperty(env, props, "line.separator", "\n");
    AddProperty(env, props, "user.name", "unknown");
    {
        char language[3], country[3];
        UserLanguage(language, country);
        AddProperty(env, props, "user.language", language);
        AddProperty(env, props, "user.region", country);
    }
    {
        // The current directory of the process (as "Work:dir")
        char cwd[256];
        BPTR lock = CurrentDir(0);
        CurrentDir(lock);
        if(!NameFromLock(lock, (STRPTR)cwd, sizeof(cwd))) strcpy(cwd, "");
        AddProperty(env, props, "user.dir", cwd);
        AddProperty(env, props, "user.home", HomeDirectory());
    }
#if JA_GUI == JA_INTUITION
    AddProperty(env, props, "awt.toolkit", "de.jamiga.intuition.peer.IntuiToolkit");
#elif JA_GUI == JA_REACTION
#elif JA_GUI == JA_MUI
#elif JA_GUI == JA_AQUA
#endif
}









