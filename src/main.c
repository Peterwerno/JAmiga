
#include <string.h>
#include <stdlib.h>
#include <stdio.h>
#include <proto/exec.h>
#include <proto/dos.h>

#include "config.h"
#include "jni.h"
#ifdef JAMIGA_JDK17
#include "../java17/java17.h"
#endif

#include "libs.h"   // remove this again
#include "class.h"
#include "gc.h"
#include "zipfile.h"
#include "ctrlc.h"
#include "monitor.h"
#include "java_lang_VMClassLoader.h"

char *version = "JAMIGA V" JAMIGA_VERSION_NUMBER " (C) 2003-2027 P.Werno";

// For the AmigaOS Version command (major.revision only: 1.4.0 -> 1.4)
__attribute__((used)) static const char versionTag[] =
#ifdef JAMIGA_JDK17
    "$VER: java 17.0 (" JAMIGA_VERSION_DATE ") JAmiga " JAMIGA_VERSION_NUMBER;
#else
    "$VER: java 1.4 (" JAMIGA_VERSION_DATE ") JAmiga " JAMIGA_VERSION_NUMBER;
#endif

#if JA_TARGETOS == JA_CLASSIC
// The Shell gives programs 4 KB of stack, the interpreter needs 64 KB:
// libnix' start-up code swaps to a stack of this size if the Shell's is
// smaller (__stkinit() in libnix)
unsigned long __stack = 65536;
#define MIN_FREE_MEMORY (2560L * 1024L)
// Refers to __stkinit(), so that the linker takes swapstack.o from libnix
extern void __stkinit(void);
__attribute__((used)) void (*const stackSwapper)(void) = __stkinit;
#elif defined(JA_NATIVE_PPC)
// PowerPC code needs more. The Shell of AmigaOS 4 reads the text, the start-up
// code of the C libraries the variables (clib2, libnix)
__attribute__((used)) static const char stackTag[] = "$STACK: 524288";
int __stack_size = 524288;
unsigned long __stack = 524288;
#define MIN_FREE_MEMORY (8192L * 1024L)
#endif

#ifdef JAMIGA_JDK17
/* Add-Opens and Add-Exports in the manifest: module/package, with blanks between */
static void JarModules(struct ZipIndex *zip, const char *name, const char *option) {
    char *value = ZipManifestValue(zip, name), *p, *end;
    char text[300];

    for(p = value; p && *p; p = end) {
        for(end = p; *end && *end != ' '; end++) ;
        if(end > p && end - p < 200) {
            sprintf(text, "%s=%.*s=ALL-UNNAMED", option, (int)(end - p), p);
            Java17ModuleOption(text, NULL);
        }
        while(*end == ' ') end++;
    }
    free(value);
}
#endif

/*
 * java -jar: the Main-Class of the JAR's manifest, with '/' instead of '.'.
 * Returns 1 and the name in mainClass, or 0.
 */
static int JarMainClass(const char *jarName, char *mainClass, int size) {
    struct ZipIndex *zip;
    char *value, *p, *q = mainClass, name[512];

    // Java writes /Work:/x.jar for Work:x.jar
    if(jarName[0] == '/' && (p = strchr(jarName, ':')) && p[1] == '/' && strlen(jarName) < sizeof(name)) {
        sprintf(name, "%.*s%s", (int)(p - jarName), jarName + 1, p + 2);
        jarName = name;
    }
    zip = ZipOpenIndex(jarName);
    if(!zip) return 0;
    value = ZipManifestValue(zip, "Main-Class");
    if(value) {
        for(p = value; *p && *p != ' ' && q < mainClass + size - 1; p++) *q++ = (*p == '.') ? '/' : *p;
        free(value);
    }
    *q = 0;
#ifdef JAMIGA_JDK17
    JarModules(zip, "Add-Opens", "--add-opens");
    JarModules(zip, "Add-Exports", "--add-exports");
#endif
    ZipFreeIndex(zip);
    return q > mainClass;
}

extern struct Task *jamigaMainTask;   /* java_lang_VMRuntime.c */
extern JNIEnv *jamigaMainEnv;

/*
 * No "Please insert volume" requesters: File.exists("T:") and friends
 * would otherwise block the program until the user answers. The old
 * window pointer is restored on exit.
 */
static APTR oldWindowPtr;
static struct Process *mainProcess;

static void RestoreWindowPtr(void) {
    if(mainProcess) mainProcess->pr_WindowPtr = oldWindowPtr;
}

/*
 * Checks what JAmiga needs from the system, so that an unsuitable Amiga
 * gives a message and not a crash later on. Returns 1 if all is there.
 */
static int CheckSystem(void) {
#if JA_TARGETOS == JA_CLASSIC
    static const char *mathLibs[] = { "mathieeedoubbas.library", "mathieeedoubtrans.library" };
    struct Library *lib;
    int i;

    // Memory pools (CreatePool) came with exec 39
    if(SysBase->LibNode.lib_Version < 39) {
        static const char msg[] = "JAmiga needs AmigaOS 3.0 (Kickstart 39) or newer\n";
        Write(Output(), (APTR)msg, sizeof(msg) - 1);
        return 0;
    }
#ifdef __HAVE_68881__
    if(!(SysBase->AttnFlags & 0x70)) {
        Printf("This java needs an FPU, use java.nofpu\n");
        return 0;
    }
#endif
    for(i = 0; i < 2; i++) {
        lib = OpenLibrary((STRPTR)mathLibs[i], 0);
        if(!lib) {
            Printf("JAmiga needs LIBS:%s (part of Workbench)\n", mathLibs[i]);
            return 0;
        }
        CloseLibrary(lib);
    }
#elif defined(JA_NATIVE_PPC)
    if(SysBase->LibNode.lib_Version < 50) {
        Printf("This JAmiga needs AmigaOS 4.1 or MorphOS\n");
        return 0;
    }
#endif
    return 1;
}

/*
 * main() has returned: Thread.join() and isAlive() of the main thread must
 * know it. (The process stays, it ends the VM.)
 */
static void EndMainThread(JNIEnv *env) {
#ifdef JAMIGA_JDK17
    Java17EndThread(env, (jobject)((struct VMThread *)(*env)->reserved1)->javaThread);
    return;
#else
    jobject thread = (jobject)((struct VMThread *)(*env)->reserved1)->javaThread;
    jfieldID field = (*env)->GetFieldID(env, (*env)->GetObjectClass(env, thread), "vmThread", "Ljava/lang/VMThread;");
    jobject vmThread = field ? (*env)->GetObjectField(env, thread, field) : NULL;

    if(!vmThread) return;
    (*env)->MonitorEnter(env, vmThread);
    (*env)->SetObjectField(env, thread, field, NULL);
    ObjectNotify(env, (HEAPHANDLE)vmThread, 1);
    (*env)->MonitorExit(env, vmThread);
#endif
}

extern const char *jaFileEncoding;  // java_lang_VMRuntime.c

/* java -Dname=value: System.setProperty(name, value). definition: name=value */
static void SetProperty(JNIEnv *env, const char *definition) {
    char name[256];
    const char *value = strchr(definition, '=');
    int length = value ? value - definition : (int)strlen(definition);
    jclass clazz;
    jmethodID method;
    jstring nameString, valueString;

    if(length == 0 || length >= (int)sizeof(name)) return;
    memcpy(name, definition, length);
    name[length] = 0;
    clazz = (*env)->FindClass(env, "java/lang/System");
    method = clazz ? (*env)->GetStaticMethodID(env, clazz, "setProperty", "(Ljava/lang/String;Ljava/lang/String;)Ljava/lang/String;") : NULL;
    nameString = method ? (*env)->NewStringUTF(env, name) : NULL;
    valueString = nameString ? (*env)->NewStringUTF(env, value ? value + 1 : "") : NULL;
    if(valueString) (*env)->CallStaticObjectMethod(env, clazz, method, nameString, valueString);
    (*env)->ExceptionClear(env);
}

/*
 * java -ea[:<package>...|:<class>], -da, -esa, -dsa and their long names.
 * Returns 0 if it is something else. VMClassLoader (ci/classpath.sh) gets all
 * of them as one text, a line for each: + or -, then S for the classes of the
 * system, or what is behind the colon.
 */
static int AddAssertion(const char *option) {
    static const struct { const char *name, *line; } names[] = {
        { "-ea", "+" }, { "-enableassertions", "+" }, { "-da", "-" }, { "-disableassertions", "-" },
        { "-esa", "+S" }, { "-enablesystemassertions", "+S" }, { "-dsa", "-S" }, { "-disablesystemassertions", "-S" }
    };
    const char *colon = strchr(option, ':');
    int length = colon ? colon - option : (int)strlen(option), old, i;
    char *text;

    for(i = 0; i < 8; i++) {
        if((int)strlen(names[i].name) != length || strncmp(option, names[i].name, length)) continue;
        if(colon && names[i].line[1]) return 0;
        old = jamigaAssertions ? strlen(jamigaAssertions) : 0;
        text = malloc(old + 4 + (colon ? strlen(colon) : 0));
        if(!text) return 1;
        strcpy(text, jamigaAssertions ? jamigaAssertions : "");
        strcat(text, names[i].line);
        if(colon) strcat(text, colon);
        strcat(text, "\n");
        free(jamigaAssertions);
        jamigaAssertions = text;
        return 1;
    }
    return 0;
}

int main(int argc, char *argv[]) {
    struct JDK1_1InitArgs vmArgs;
    JavaVM *vm;
    JNIEnv *env;
    int result;
    int i, argp;
    jclass clazz;
    jobjectArray args;
    jstring arg;
    jmethodID method;
    int showDebug=0;
    char className[256];
    char *jarFile = NULL;
#ifdef JAMIGA_JDK17
    char *modulePath = NULL, *name;
    int classPath = 0;
#endif

    mainProcess = (struct Process *)FindTask(NULL);
    oldWindowPtr = mainProcess->pr_WindowPtr;
    mainProcess->pr_WindowPtr = (APTR)-1;
    atexit(RestoreWindowPtr);

    if(!CheckSystem()) return 20;

    // First, get default arguments
    vmArgs.version = 0x00010001;
    result = JNI_GetDefaultJavaVMInitArgs(&vmArgs);

    if(result != JNI_OK) {
        Printf("Error obtaining Virtual Machine\n");
        return 1;
    }

    // second, browse command line arguments
    argp=1;
    while(argp < argc) {
        if(!strcmp(argv[argp], "-help") || !strcmp(argv[argp], "-?")) {
            Printf("Usage: java [-options] class [args...]\n");
            Printf("           (to execute a class)\n");
            Printf("    or java [-options] -jar jarfile [args...]\n");
            Printf("           (to execute a jar file)\n\n");
            Printf("where options include:\n");
            Printf("    -cp <class search path of directories and zip/jar files>\n");
            Printf("    -classpath <class search path of directories and zip/jar files>\n");
            Printf("                  A , (comma) separated list of directories, JAR archives\n");
            Printf("                  and ZIP archives to search for class files\n");
            Printf("                  (default: CLASSPATH variable, else the current directory;\n");
            Printf("                  classes.zip next to java is always searched first)\n");
            Printf("    -D<name>=<value>\n");
            Printf("                  set a system property\n");
            Printf("    -ea[:<package>...|:<class>], -enableassertions\n");
            Printf("                  check the assertions of the program (or of these classes)\n");
            Printf("    -da[:<package>...|:<class>], -disableassertions\n");
            Printf("                  do not check them (default)\n");
            Printf("    -esa | -dsa   the same for the classes of the system\n");
            Printf("    -version\n");
            Printf("                  print produce version and exit\n");
            Printf("    -? -help\n");
            Printf("                  print this help message\n");
            Printf("    -jX\n");
            Printf("                  Enable (X=1) or Disable (X=0) Just-In-Time compiler\n");
            Printf("    -dX\n");
            Printf("                  Enable (X=1) or Disable (X=0) JavaByteCode output\n");
            return 0;
        }
        else if((!strcmp(argv[argp], "-cp") || !strcmp(argv[argp], "-classpath")) && argp + 1 < argc) {
            vmArgs.classpath = argv[++argp];
#ifdef JAMIGA_JDK17
            vmArgs.classpath = Java17ClassPath(vmArgs.classpath);
            classPath = 1;
#endif
        }
        else if(!strcmp(argv[argp], "-jar") && argp + 1 < argc) {
            // The JAR is the class path; its manifest names the main class
            jarFile = argv[++argp];
#ifdef JAMIGA_JDK17
            jarFile = Java17ClassPath(jarFile);
#endif
            if(!JarMainClass(jarFile, className, sizeof(className))) {
                Printf("Error: no Main-Class in %s\n", jarFile);
                return 1;
            }
            vmArgs.classpath = jarFile;
            goto runClass;
        }
        else if(!strcmp(argv[argp], "-version")) {
#if defined(JAMIGA_JDK17) && !defined(JA_NATIVE_PPC)
            Printf("JAmiga - Java for Amiga - Version %s, with the classes of OpenJDK 17\n", version);
#elif defined(JAMIGA_JDK17)
            Printf("JAmiga - Java for Amiga - Version %s, native PowerPC, with the classes of OpenJDK 17\n", version);
#elif defined(JA_NATIVE_PPC)
            Printf("JAmiga - Java for Amiga - Version %s, native PowerPC\n", version);
#else
            Printf("JAmiga - Java for Amiga - Version %s\n", version);
#endif
            return 0;
        }
        else if(AddAssertion(argv[argp])) {
            // Used when the first class asks for it
        }
        else if((argv[argp][0] == '-') && (argv[argp][1] == 'd')) {
            if(argv[argp][2] == '1')
                showDebug = 1;
            else
                showDebug = 0;
        }
        else if((argv[argp][0] == '-') && (argv[argp][1] == 'D')) {
            // System property: set below, when the VM runs
#ifdef JAMIGA_JDK17
            if(java17PropertyCount < JAVA17_PROPERTIES) java17Properties[java17PropertyCount++] = argv[argp] + 2;
#endif
            if(!strncmp(argv[argp], "-Dfile.encoding=", 16) && argv[argp][16]) jaFileEncoding = argv[argp] + 16;
        }
#ifdef JAMIGA_JDK17
        else if(!strncmp(argv[argp], "-Xbootclasspath:", 16)) java17BootPath = argv[argp] + 16;
        else if((i = Java17ModuleOption(argv[argp], argv[argp + 1])) > 0) argp += i - 1;
        else if(!strcmp(argv[argp], "--class-path") && argp + 1 < argc) {
            vmArgs.classpath = Java17ClassPath(argv[++argp]);
            classPath = 1;
        }
        // Modules of a program are only searched, like the class path
        else if((!strcmp(argv[argp], "--module-path") || !strcmp(argv[argp], "-p")) && argp + 1 < argc) modulePath = argv[++argp];
        else if(!strncmp(argv[argp], "--module-path=", 14)) modulePath = argv[argp] + 14;
        else if((!strcmp(argv[argp], "--module") || !strcmp(argv[argp], "-m")) && argp + 1 < argc) {
            // module/main.Class
            name = strchr(argv[++argp], '/');
            if(!name || strlen(name) > sizeof(className)) {
                Printf("Error: no main class in %s (module/class)\n", argv[argp]);
                return 1;
            }
            strcpy(className, name + 1);
            for(name = className; *name; name++) if(*name == '.') *name = '/';
            goto runClass;
        }
        else if(!strncmp(argv[argp], "-X", 2) || !strcmp(argv[argp], "-server") || !strcmp(argv[argp], "-client") || !strncmp(argv[argp], "--enable-", 9)) {
            // Memory and the like: options of the JDK that mean nothing here
        }
#endif
        else {
            // Class name as given, with '/' for '.' (java my.pkg.Main)
            for(i = 0; argv[argp][i] && i < (int)sizeof(className) - 1; i++)
                className[i] = (argv[argp][i] == '.') ? '/' : argv[argp][i];
            className[i] = 0;
runClass:
#ifdef JAMIGA_JDK17
            if(modulePath && *modulePath) {
                name = malloc(strlen(vmArgs.classpath) + strlen(modulePath) + 2);
                if(name) {
                    sprintf(name, "%s%s%s", classPath ? vmArgs.classpath : "", classPath ? "," : "", modulePath);
                    vmArgs.classpath = Java17ClassPath(name);
                }
            }
#endif
#ifdef JA_AMIGA
            // HelloWorld ran with 2.9 MB free and hung without a message
            // with 1.8 MB (A1200 without fast RAM)
            if(AvailMem(MEMF_ANY) < MIN_FREE_MEMORY) {
                Printf("JAmiga needs at least %ld KB of free memory (now %ld KB)\n",
                       MIN_FREE_MEMORY / 1024, (long)(AvailMem(MEMF_ANY) / 1024));
                return 20;
            }
#endif
            // Create Java VM & run app
            result = JNI_CreateJavaVM(&vm, &env, &vmArgs);
            if(result != JNI_OK) {
                Printf("Error creating Java VM\n");
                return 1;
            }
            jamigaMainTask = FindTask(NULL);
            jamigaMainEnv = env;
            JaStartWatcher(env);

            clazz = (*env)->FindClass(env, "java/lang/String");
            if(!clazz) {
                Printf("Error: cannot load class\n");
                (*vm)->DestroyJavaVM(vm);
                return 1;
            }
            args = (*env)->NewObjectArray(env, argc - argp - 1, clazz, NULL);
            if(!args) {
                Printf("Error: Cannot create parameter array\n");
                (*vm)->DestroyJavaVM(vm);
                return 1;
            }

            // Fill parameter array
            for(i=0; i<(argc-argp-1); i++) {
                arg = (*env)->NewStringUTF(env, argv[argp+1+i]);
                if(!arg) {
                    Printf("Error: Cannot create parameter String\n");
                    (*vm)->DestroyJavaVM(vm);
                    return 1;
                }
                (*env)->SetObjectArrayElement(env, args, i, arg);
            }

            // System properties (-Dname=value)
#ifndef JAMIGA_JDK17	// (they are in the first ones already)
            for(i=1; i<argp; i++)
                if(argv[i][0] == '-' && argv[i][1] == 'D') SetProperty(env, argv[i] + 2);
#endif

            // Load Class as in parameter
            // COME BACK !!!! Replace dots with / or $ !!!
#ifdef JAMIGA_JDK17
            clazz = Java17MainClass(env, className);
#else
            clazz = (*env)->FindClass(env, className);
#endif
            if(!clazz) {
                (*env)->ExceptionClear(env);
                Printf("Error: Class not found: %s\n", className);
#ifdef JAMIGA_JDK17
                Java17MissingPaths(vmArgs.classpath);
#endif
                (*vm)->DestroyJavaVM(vm);
                return 1;
            }

            // Find main method
            method = (*env)->GetStaticMethodID(env, clazz, "main", "([Ljava/lang/String;)V");
            if(!method) {
                Printf("Error: Class has no main method\n");
                (*vm)->DestroyJavaVM(vm);
                return 1;
            }

            // Run method
            if(showDebug) debug |= DEBUG_TRACE;
            (*env)->CallStaticVoidMethod(env, clazz, method, args);

            // Check for Exception
            if((*env)->ExceptionOccurred(env)) {
                jthrowable exc = (*env)->ExceptionOccurred(env);
                struct ClassInfo *excInfo = (struct ClassInfo *)GetHeapAddress(*vm, (HEAPHANDLE)(*env)->GetObjectClass(env, exc));
                jmethodID getMsg;
                jstring msg = NULL;
                const char *msgUtf = NULL;
                (*env)->ExceptionClear(env);
                // Thread.stop() ends a thread without a message
                if(excInfo && !strcmp((char *)excInfo->className, "java/lang/ThreadDeath")) goto ended;
                getMsg = (*env)->GetMethodID(env, (*env)->GetObjectClass(env, exc), "getMessage", "()Ljava/lang/String;");
                if(getMsg) msg = (jstring)(*env)->CallObjectMethod(env, exc, getMsg);
                (*env)->ExceptionClear(env);
                if(msg) msgUtf = (*env)->GetStringUTFChars(env, msg, NULL);
                jmethodID printTrace = (*env)->GetMethodID(env, (*env)->GetObjectClass(env, exc), "printStackTrace", "()V");
                (*env)->ExceptionClear(env);
                Printf("Exception in thread \"main\" ");
                if(printTrace) {
                    // "java.lang.X: message" and the "at ..." lines, on System.err
                    (*env)->CallVoidMethod(env, exc, printTrace);
                }
                if(!printTrace || (*env)->ExceptionOccurred(env)) {
                    (*env)->ExceptionClear(env);
                    Printf("%s%s%s\n", excInfo ? (char *)excInfo->className : "(unknown)",
                           msgUtf ? ": " : "", msgUtf ? msgUtf : "");
                }
                if(msgUtf) (*env)->ReleaseStringUTFChars(env, msg, msgUtf);
            }

ended:
            // When finished, wait for all non-daemon threads to finish
            EndMainThread(env);
            WaitForUserThreads(env);
            // Shutdown hooks (System.exit() runs them itself)
#ifdef JAMIGA_JDK17
            Java17Shutdown(env);
#endif
            if(JaHasShutdownHooks(env)) {
                clazz = (*env)->FindClass(env, "java/lang/System");
                method = clazz ? (*env)->GetStaticMethodID(env, clazz, "exit", "(I)V") : 0;
                if(method) (*env)->CallStaticVoidMethod(env, clazz, method, 0);
            }
            debug &= ~DEBUG_TRACE;

            (*vm)->DestroyJavaVM(vm);
            break;
        }

        argp++;
    }

#ifdef JAMIGA_JDK17
    if(argp >= argc) {
        // Options, but nothing to run ("java -cp my.jar")
        const char *path = vmArgs.classpath;
        int length = (argc > 2 && path) ? strlen(path) : 0;
        int isJar = length > 4 && !strcmp(path + length - 4, ".jar") && !strchr(path, ',');

        Printf("Error: the name of the class is missing\n");
        Printf("Usage: java -cp %s ClassName\n", isJar ? path : "<class search path>");
        Printf("    or java -jar %s\n", isJar ? path : "<jar file>");
        Printf("(java -help shows all options)\n");
        return 1;
    }
#endif

    return 0;
}


