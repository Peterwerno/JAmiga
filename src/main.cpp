/*
 * File:    main.cpp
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
 * The project's MAIN method with global variable initialisation, etc.
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "JavaStream.h"
#include "Java.h"
#include "Stack.h"
#include "StringRepository.h"
#include "JAmiga.h"
#include "FileStack.h"
#include "LibraryStack.h"
#include "AmigaSpec.h"

char *VERSION = "$VER: JAmiga V0.0.3 (06.04.2004) (C)2003-2004 jamiga.org\n";

ClassStack *globalClassStack = NULL;
FrameStack *globalFrameStack = NULL;
ThreadStack *globalThreadStack = NULL;
ObjectStack *globalObjectStack = NULL;
StringRepository *globalStringRepository = NULL;
FileStack *globalFileStack = NULL;
#ifdef __AMIGA__
LibraryStack *globalLibraryStack = NULL;
#endif

int jit_on = 1;
int debug  = 0;
int exitStatus = 0;

int openStacks() {
    globalFrameStack = new FrameStack();
    if(!globalFrameStack) return 0;
    if(globalFrameStack->getError() != 0) return 0;

    globalClassStack = new ClassStack();
    if(!globalClassStack) return 0;
    if(globalClassStack->getError() != 0) return 0;

    globalThreadStack = new ThreadStack();
    if(!globalThreadStack) return 0;
    if(globalThreadStack->getError() != 0) return 0;

    globalObjectStack = new ObjectStack();
    if(!globalObjectStack) return 0;
    if(globalObjectStack->getError() != 0) return 0;

    globalStringRepository = new StringRepository();
    if(!globalStringRepository) return 0;
    if(globalStringRepository->getError() != 0) return 0;

    globalFileStack = new FileStack();
    if(!globalFileStack) return 0;
    if(globalFileStack->getError() != 0) return 0;

#ifdef __AMIGA__
    globalLibraryStack = new LibraryStack();
    if(!globalLibraryStack) return 0;
    if(globalLibraryStack->getError() != 0) return 0;
#endif

    return 1;
}

void closeStacks() {
    if(globalFrameStack) delete globalFrameStack;
    if(globalThreadStack) delete globalThreadStack;
    if(globalObjectStack) delete globalObjectStack;
    if(globalClassStack) delete globalClassStack;
    if(globalFileStack) delete globalFileStack;
#ifdef __AMIGA__
    if(globalLibraryStack) delete globalLibraryStack;
#endif
    if(globalStringRepository) delete globalStringRepository;
}

int readCommandLine(int argc, char *argv[]) {
    // Set default CLASSPATH
    globalClassStack->setClassPath("classpath/,");

    // Try getting CP from environment
    char *cp = getenv("CLASSPATH");
    if(cp) globalClassStack->setClassPath(cp);

    // Read Commandline-arguments:
    int argpos = 1;
    while((argpos < argc) && (argv[argpos][0] == '-')) {
        // CLASSPATH
        if(!strcmp(argv[argpos], "-cp")) {
            if(argpos+1 < argc) globalClassStack->setClassPath(argv[++argpos]);
        }
        // JIT
        else if(!strcmp(argv[argpos], "-j1")) {
            jit_on = 1;
        }
        else if(!strcmp(argv[argpos], "-j0")) {
            jit_on = 0;
        }
        // VERSION
        else if(!strcmp(argv[argpos], "-version")) {
            printf("JAmiga Java Virtual Machine\n%s\nFor Sun's Java 1.4.1\n", VERSION);
            return -1;
        }
        // HELP
        else if(!strcmp(argv[argpos], "-?") || !strcmp(argv[argpos], "-help")) {
            printf("Usage: JAmiga [-options] class [args...]\n");
            printf("             (to execute a class)\n");
            printf("   or  JAmiga [-options] jarfile [args...]\n");
            printf("             (to execute a jar file)\n\n");
            printf("where options include:\n");
            printf("    -cp CLASSPATH <directories and zip/jar files separated by ','>\n");
            printf("    -D<name>=<value>\n");
            printf("                  set a system property\n");
            printf("    -version      print version information\n");
            printf("    -? -helpn     print this help message\n");
            printf("    -p CLASSNAME  print information about class (like 'javap')\n");
            printf("    -p2 CLASSNAME print information, but include disassembly\n");
#ifdef JDEBUG
            printf("    -o            print Debug-Output\n");
            printf("    -o2           print detailes Debug-Output\n");
#endif
#ifdef USE_JIT
            printf("    -jx           JIT switch:\n");
            printf("                      x=0 JIT off\n");
            printf("                      x=1 JIT on (default)\n");
#endif
            return -1;
        }
        // PRINT only
        else if(!strcmp(argv[argpos], "-p") || !strcmp(argv[argpos], "-p2")) {
            if(argpos+1 < argc) {
                Java *printClass = globalClassStack->loadClass(argv[argpos+1]);
                if(!printClass) {
                    printf("Error when loading class\n");
                    return -1;
                }
                if(printClass->getError() != 0) {
                    printf("Error when loading class\n");
                    return -1;
                }

                if(!strcmp(argv[argpos], "-p")) {
                    printClass->printFields();
                    printClass->printMethods(0);
                }
                else {
                    printClass->printClassInfo(1);
                }
                return -1;
            }
        }
        // DEBUG option
        else if(!strcmp(argv[argpos], "-o"))
            debug = 1;
        else if(!strcmp(argv[argpos], "-o2"))
            debug = 2;
        // PROPERT(Y/IES)
        else if((argv[argpos][0] == '-') && (argv[argpos][1] == 'D')) {
            // COME BACK !!!!
        }
        argpos++;
    }

    return argpos;
}

extern int compileSuccess;
extern int compileFailed;

int main(int argc, char *argv[]) {
    if(!openStacks()) {
        closeStacks();
        printf("Error on JVM startup\n");
        return 1;
    }

    // Okay, initialization worked, so now read Command line

    int classNamePos = readCommandLine(argc, argv);
	 if((classNamePos >= 0) && (classNamePos < argc)) runJAmiga(argc, argv, classNamePos);

    closeStacks();

    if(compileSuccess + compileFailed > 0) {
        printf("Successfully JIT-compiled %i methods, failed on %i methods\nThat is a success quota of %i percent\n", (int)compileSuccess, (int)compileFailed, (int)(compileSuccess * 100 / (compileSuccess + compileFailed)));
    }

    return exitStatus;
}
