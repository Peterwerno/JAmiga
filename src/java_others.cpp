/*
 * File: java_others.cpp
 *
 * Implements the native methods of all the
 * java.* - packages that are not encapsulated
 * in their own cpp-files (such as java_lang.cpp)
 *
 * Author: Peter Werno
 * (C) 19-Apr-2003
 *
 * Version 1.0
 *
 */

#include <stdio.h>
#include <string.h>

#include <clib/exec_protos.h>

#include "java_others.h"

/*
 * JJJJJ  AAA  V   V  AAA   OOO  TTTTT H   H EEEEE RRRR   SSSS L      OOO   AAA  DDDD  EEEEE RRRR
 *     J A   A V   V A   A O   O   T   H   H E     R   R S     L     O   O A   A D   D E     R   R
 *     J AAAAA V   V AAAAA O   O   T   HHHHH EEE   RRRR   SSS  L     O   O AAAAA D   D EEE   RRRR
 * J   J A   A  V V  A   A O   O   T   H   H E     R   R     S L     O   O A   A D   D E     R   R
 *  JJJ  A   A   V   A   A  OOO    T   H   H EEEEE R   R SSSS  LLLLL  OOO  A   A DDDD  EEEEE R   R
 */
//<

JavaOthersLoader::JavaOthersLoader() {
	// Do nothing!!
}

JavaOthersLoader::~JavaOthersLoader() {
	// Do nothing!!
}

int JavaOthersLoader::handleClass(char *className) {
	if(!strcmp(className, "java/security/AccessController")) return 1;
	return 0;
}

Java *JavaOthersLoader::loadClass(char *className) {
	if(!strcmp(className, "java/security/AccessController")) return new JSECAccessController();
	return NULL;
}

//>
/*
 * JJJJJ  SSSS EEEEE  CCCC  AAA   CCCC  CCCC EEEEE  SSSS  SSSS  CCCC  OOO  N   N TTTTT RRRR   OOO  L     L     EEEEE RRRR
 *     J S     E     C     A   A C     C     E     S     S     C     O   O NN  N   T   R   R O   O L     L     E     R   R
 *     J  SSS  EEE   C     AAAAA C     C     EEE    SSS   SSS  C     O   O N N N   T   RRRR  O   O L     L     EEE   RRRR
 * J   J     S E     C     A   A C     C     E         S     S C     O   O N  NN   T   R   R O   O L     L     E     R   R
 *  JJJ  SSSS  EEEEE  CCCC A   A  CCCC  CCCC EEEEE SSSS  SSSS   CCCC  OOO  N   N   T   R   R  OOO  LLLLL LLLLL EEEEE R   R
 */
//<

JSECAccessController::JSECAccessController() {
	JavaStream *myStream = new JavaFileStream("java/security/AccessController.class");
	load(myStream);
	delete myStream;
}

JSECAccessController::~JSECAccessController() {
	// Do nothing !!!
}

unsigned long JSECAccessController::runMethod(char *methodName, Frame *callerFrame) {
	if((status & JAVA_STATUS_INITIALIZED) == 0) initialize();
#ifdef JDEBUG
	if(debug) {
		Forbid();
		printf("Running AccessController::%s\n", methodName);
		Permit();
	}
#endif
	if(!strcmp(methodName, "doPrivileged(Ljava/security/PrivilegedAction;)Ljava/lang/Object;")) return j_doPrivilegedL(callerFrame);
	if(!strcmp(methodName, "doPrivileged(Ljava/security/PrivilegedAction;Ljava/security/AccessControlContext;)Ljava/lang/Object;")) return j_doPrivilegedLL(callerFrame);
	if(!strcmp(methodName, "doPrivileged(Ljava/security/PrivilegedExceptionAction;)Ljava/lang/Object;")) return j_doPrivilegedL2(callerFrame);
	if(!strcmp(methodName, "doPrivileged(Ljava/security/PrivilegedExceptionAction;Ljava/security/AccessControlContext;)Ljava/lang/Object;")) return j_doPrivilegedLL2(callerFrame);
	if(!strcmp(methodName, "getStackAccessControlContext()Ljava/security/AccessControlContext;")) return j_getStackAccessControlContext(callerFrame);
	if(!strcmp(methodName, "getInheritedAccessControlContext()Ljava/security/AccessControlContext;")) return j_getInheritedAccessControlContext(callerFrame);
	return Java::runMethod(methodName, callerFrame);
}

/* j_doPrivilegedL
 *
 * Runs a method in a privileged environment
 */

unsigned long JSECAccessController::j_doPrivilegedL(Frame *callerFrame) {
	unsigned long actRef = callerFrame->pop();
	ObjectInfo *objInf = globalObjectStack->getObjectInfo(actRef);
	if(objInf) {
		Java *clHndl = objInf->getClassHandler();
		if(clHndl) {
			callerFrame->push(actRef);
			return clHndl->runMethod("run()Ljava/lang/Object;", callerFrame);
		}
		else
			return newException("java/lang/NullPointerException", callerFrame);
	}
	else
		return newException("java/lang/NullPointerException", callerFrame);
}

/* j_doPrivilegedLL
 *
 * See above
 */

unsigned long JSECAccessController::j_doPrivilegedLL(Frame *callerFrame) {
	unsigned long ctxRef = callerFrame->pop();
	unsigned long actRef = callerFrame->pop();
	ObjectInfo *objInf = globalObjectStack->getObjectInfo(actRef);
	if(objInf) {
		Java *clHndl = objInf->getClassHandler();
		if(clHndl) {
			callerFrame->push(actRef);
			return clHndl->runMethod("run()Ljava/lang/Object;", callerFrame);
		}
		else
			return newException("java/lang/NullPointerException", callerFrame);
	}
	else
		return newException("java/lang/NullPointerException", callerFrame);
}

/* j_doPrivilegedL2
 *
 * See above
 */

unsigned long JSECAccessController::j_doPrivilegedL2(Frame *callerFrame) {
	return j_doPrivilegedL(callerFrame);
}

/* j_doPrivilegedLL2
 *
 * See above
 */

unsigned long JSECAccessController::j_doPrivilegedLL2(Frame *callerFrame) {
	return j_doPrivilegedLL(callerFrame);
}

/* j_getStackAccessControlContext
 *
 * COME BACK !!!!
 */

unsigned long JSECAccessController::j_getStackAccessControlContext(Frame *callerFrame) {
	callerFrame->push(0xFF000000L);
	return 0L;
}

/* j_getInheritedAccessControlContext
 *
 * COME BACK !!!!
 */

unsigned long JSECAccessController::j_getInheritedAccessControlContext(Frame *callerFrame) {
	callerFrame->push(0xFF000000L);
	return 0L;
}

//>