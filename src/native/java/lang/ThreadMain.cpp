/*
 * File: java/lang/ThreadMain
 *
 * This is the initial Thread-Class that will be
 * started by the VM before running the main-class
 *
 * Author: Peter Werno
 * Version: 1.0
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

#include <clib/exec_protos.h>
#include <clib/alib_protos.h>
#include <clib/dos_protos.h>
#include <dos/dostags.h>

#include "native/java/lang/ThreadMain.h"
#include "native/java/lang/reflect.h"
#include "JavaStream.h"
#include "monitor.h"



/*
 * JJJJJ TTTTT H   H RRRR  EEEEE  AAA  DDDD  M   M  AAA  III N   N
 *     J   T   H   H R   R E     A   A D   D MM MM A   A  I  NN  N
 *     J   T   HHHHH RRRR  EEE   AAAAA D   D M M M AAAAA  I  N N N
 * J   J   T   H   H R   R E     A   A D   D M   M A   A  I  N  NN
 *  JJJ    T   H   H R   R EEEEE A   A DDDD  M   M A   A III N   N
 */
//<
JThreadMain::JThreadMain() : JThread(1) {
	JavaStream *myStream = new JavaFileStream("java/lang/Thread.class");
	load(myStream);
	delete myStream;
	mainClassName = NULL;
	mainClassArgC = 0;
	mainClassArgV = NULL;
}

JThreadMain::~JThreadMain() {
	if(mainClassName) delete[] mainClassName;
}

void JThreadMain::setMainClass(char *className, int argc, char* argv[]) {
	mainClassName = new char[strlen(className)+1];
	mainClassArgC = argc;
	mainClassArgV = argv;
	strcpy(mainClassName, className);
}

unsigned long JThreadMain::runMethod(char *methodName, Frame *callerFrame) {
	if(!(status & JAVA_STATUS_INITIALIZED)) initialize();
#ifdef JDEBUG
	if(debug) {
		Forbid();
		printf("Running JThreadMain::%s\n", methodName);
		Permit();
	}
#endif
	if(!strcmp(methodName, "<clinit>()V")) return j_clinit(callerFrame);
	if(!strcmp(methodName, "run()V")) return j_run(callerFrame);
	return JThread::runMethod(methodName, callerFrame);
}

/* j_clinit
 *
 * Necessary for the VM to run
 */

unsigned long JThreadMain::j_clinit(Frame *callerFrame) {
	return 0L;
}

unsigned long JThreadMain::j_run(Frame *callerFrame) {
	unsigned long me = callerFrame->pop();
	if(!globalClassStack->hasClass(mainClassName))
		globalClassStack->loadClass(mainClassName);
	Java *mainClass = globalClassStack->getClass(mainClassName);
	JArray *arrayClass = (JArray *)globalClassStack->getClass("java/lang/reflect/Array");
	JString *stringClass = (JString *)globalClassStack->getClass("java/lang/String");

	if(mainClass && arrayClass && stringClass) {
		Frame *initialFrame = globalFrameStack->getNewFrame(10,10,NULL, me);

		unsigned long paramArray = arrayClass->aCreate("Ljava/lang/String;", mainClassArgC-1);

		// Uploading Strings to Array:
		ObjectInfo *arrInf = globalObjectStack->getObjectInfo(paramArray);
		if(arrInf) {
			ObjectField *field = arrInf->getField("<content>");
			if(field) {
				unsigned long *strRefs = (unsigned long *)field->getGeneric();

				for(int i=1; i<mainClassArgC; i++) {
					strRefs[i-1] = stringClass->instantiate();
					stringClass->initStringFromCString(strRefs[i-1], mainClassArgV[i]);
				}
			}
		}

		initialFrame->push(paramArray);

		int result = mainClass->runMethod("main([Ljava/lang/String;)V", initialFrame);

		if(result != 0L) {
			Forbid();
			printf("An Exception occured and got thrown by the main method!\n");
			Permit();

			if(result == 0xFF000000L) {
				Forbid();
				printf(" Threw a NULL !!!!! \n");
				Permit();
			}

			ObjectInfo *objInf = globalObjectStack->getObjectInfo(result);
			if(objInf) {
Forbid();
printf("In here !!!\n");
Permit();
				Java *clInf = objInf->getClassHandler();
				Java *sysCl = globalClassStack->getClass("java/lang/System");
				if(clInf && sysCl) {
Forbid();
printf("In here !!!\n");
Permit();
					callerFrame->push(result);
					unsigned long exc = clInf->runMethod("toString()Ljava/lang/String;", callerFrame);
					if(exc != 0L) return result;
					unsigned long strRef = callerFrame->pop();
					ObjectField *field = sysCl->getStaticField("out", "Ljava/io/PrintWriter;");
					if(field) {
Forbid();
printf("In here !!!\n");
Permit();
						unsigned long pwRef = field->getLong();
						ObjectInfo *outInf = globalObjectStack->getObjectInfo(pwRef);
						if(outInf) {
Forbid();
printf("In here !!!\n");
Permit();
							Java *outCl = outInf->getClassHandler();
							if(outCl) {
Forbid();
printf("In here !!!\n");
Permit();
								callerFrame->push(pwRef);
								callerFrame->push(strRef);
								exc = outCl->runMethod("println(Ljava/lang/String;)V", callerFrame);
								if(exc != 0L) return result;
							}
						}
					}
				}
			}
			else {
				Forbid();
				printf("No Object Reference %i !\n", (int)result);
				Permit();
			}
		}

		globalFrameStack->removeFrame(initialFrame);
	}
	return 0L;
}
//>
