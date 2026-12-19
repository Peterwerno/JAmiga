
#include <string.h>
#include <stdio.h>
#include <proto/exec.h>
#include <proto/dos.h>

#include "config.h"
#include "jni.h"

#include "libs.h"   // remove this again
#include "class.h"
#include "gc.h"

char *version = "JAMIGA V0.0.5 (C) 2004-2005 P.Werno";

extern int debug;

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
            Printf("    -D<name>=<value>\n");
            Printf("                  set a system property\n");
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
        else if(!strcmp(argv[argp], "-cp") || !strcmp(argv[argp], "-classpath")) {
            vmArgs.classpath = argv[++argp];
        }
        else if(!strcmp(argv[argp], "-version")) {
            Printf("JAmiga - Java for Amiga - Version %s\n", version);
            return 0;
        }
        else if((argv[argp][0] == '-') && (argv[argp][1] == 'd')) {
            if(argv[argp][2] == '1')
                showDebug = 1;
            else
                showDebug = 0;
        }
        else if((argv[argp][0] == '-') && (argv[argp][1] == 'D')) {
            // COME BACK !!!! Set System Property here!
        }
        else {
            // Create Java VM & run app
            result = JNI_CreateJavaVM(&vm, &env, &vmArgs);
            if(result != JNI_OK) {
                Printf("Error creating Java VM\n");
                return 1;
            }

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

            // Load Class as in parameter
            // COME BACK !!!! Replace dots with / or $ !!!
            clazz = (*env)->FindClass(env, argv[argp]);
            if(!clazz) {
                Printf("Error: Class not found\n");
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
            if(showDebug) debug = 1;
            (*env)->CallStaticVoidMethod(env, clazz, method, args);

            // Check for Exception
            if((*env)->ExceptionOccurred(env)) {
                jthrowable exc = (*env)->ExceptionOccurred(env);
                struct ClassInfo *excInfo = (struct ClassInfo *)GetHeapAddress(*vm, (HEAPHANDLE)(*env)->GetObjectClass(env, exc));
                jmethodID getMsg;
                jstring msg = NULL;
                const char *msgUtf = NULL;
                (*env)->ExceptionClear(env);
                getMsg = (*env)->GetMethodID(env, (*env)->GetObjectClass(env, exc), "getMessage", "()Ljava/lang/String;");
                if(getMsg) msg = (jstring)(*env)->CallObjectMethod(env, exc, getMsg);
                (*env)->ExceptionClear(env);
                if(msg) msgUtf = (*env)->GetStringUTFChars(env, msg, NULL);
                Printf("Exception in thread \"main\": %s%s%s\n", excInfo ? (char *)excInfo->className : "(unknown)",
                       msgUtf ? ": " : "", msgUtf ? msgUtf : "");
                if(msgUtf) (*env)->ReleaseStringUTFChars(env, msg, msgUtf);
                // COME BACK !!!! Have stack trace etc. be printed!
            }

            // When finished, wait for all threads to finish
            WaitForAllTasks(*vm);
            debug = 0;

            (*vm)->DestroyJavaVM(vm);
            break;
        }

        argp++;
    }

    return 0;
}


