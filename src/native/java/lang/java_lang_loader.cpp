/*
 * java_lang_loader.cpp
 *
 * This implements the loader for native methods/classes
 * in the java.lang - package
 *
 * Author: Peter Werno
 * Version: 2.0
 */



#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

#include <clib/exec_protos.h>
#include <clib/alib_protos.h>
#include <clib/dos_protos.h>
#include <dos/dostags.h>

#include "java_lang_loader.h"
#include "JavaStream.h"
#include "monitor.h"

#include "native/java/lang/VMSystem.h"
#include "native/java/lang/VMClassLoader.h"
#include "native/java/lang/VMObject.h"
#include "native/java/lang/VMSecurityManager.h"
#include "native/java/lang/Runtime.h"
#include "native/java/lang/ThreadMain.h"
#include "native/java/lang/numbers.h"
#include "native/java/lang/others.h"
#include "native/java/lang/reflect.h"

#include "native/java/io/all.h"

#include "native/java/util/TimeZone.h"

#include "native/java/net/InetAddress.h"
#include "native/java/net/PlainDatagramSocketImpl.h"
#include "native/java/net/PlainSocketImpl.h"

#include "java_lang.h"

#ifndef USE_OLD_JAVA_LANG_LOADER

/*
 * JJJJJ  AAA  V   V  AAA      L      AAA  N   N  GGGG     L      OOO   AAA  DDDD  EEEEE RRRR
 *     J A   A V   V A   A     L     A   A NN  N G         L     O   O A   A D   D E     R   R
 *     J AAAAA V   V AAAAA     L     AAAAA N N N G  GG     L     O   O AAAAA D   D EEE   RRRR
 * J   J A   A  V V  A   A     L     A   A N  NN G   G     L     O   O A   A D   D E     R   R
 *  JJJ  A   A   V   A   A ___ LLLLL A   A N   N  GGGG ___ LLLLL  OOO  A   A DDDD  EEEEE R   R
 */
//<
/* Constructor for the Loader for java.lang - package
 */

JavaLangLoader::JavaLangLoader() {
	// Still don't do nothing!
}

/* Destructor
 */

JavaLangLoader::~JavaLangLoader() {
	// Also don't do nothing here !
}

/* handleClass
 *
 * checks which classes are handled by this
 * package-loader and returns 1 or 0
 */

int JavaLangLoader::handleClass(char *className) {
#ifdef JDEBUG
	if(debug) {
		Forbid();
		printf("Requesting class: %s\n", className);
		Permit();
	}
#endif
	if(!strcmp(className, "java/lang/VMSystem")) return 1;
	if(!strcmp(className, "java/lang/VMClassLoader")) return 1;
	if(!strcmp(className, "java/lang/VMObject")) return 1;
	if(!strcmp(className, "java/lang/VMSecurityManager")) return 1;

	if(!strcmp(className, "java/lang/Runtime")) return 1;
	if(!strcmp(className, "java/lang/Class")) return 1;
	if(!strcmp(className, "java/lang/String")) return 1;
	if(!strcmp(className, "java/lang/ThreadMain")) return 1;
	if(!strcmp(className, "java/lang/reflect/Array")) return 1;
	if(!strcmp(className, "java/lang/JSystem_PrintStream")) return 1;
	if(!strcmp(className, "java/lang/JSystem_InputStream")) return 1;

	if(!strcmp(className, "java/lang/Object")) return 1;
	if(!strcmp(className, "java/lang/ClassLoader")) return 1;
	if(!strcmp(className, "java/lang/Compiler")) return 1;
	if(!strcmp(className, "java/lang/Math")) return 1;
	if(!strcmp(className, "java/lang/SecurityManager")) return 1;
	if(!strcmp(className, "java/lang/StrictMath")) return 1;
	if(!strcmp(className, "java/lang/StringBuffer")) return 1;
	if(!strcmp(className, "java/lang/Throwable")) return 1;
	if(!strcmp(className, "java/lang/Thread")) return 1;
//	if(!strcmp(className, "java/lang/System")) return 1;

	if(!strcmp(className, "java/lang/reflect/Array")) return 1;
	if(!strcmp(className, "java/lang/reflect/Proxy")) return 1;
	if(!strcmp(className, "java/lang/reflect/Constructor")) return 1;
	if(!strcmp(className, "java/lang/reflect/Field")) return 1;
	if(!strcmp(className, "java/lang/reflect/Method")) return 1;

	if(!strcmp(className, "java/lang/Boolean")) return 1;
	if(!strcmp(className, "java/lang/Byte")) return 1;
	if(!strcmp(className, "java/lang/Character")) return 1;
	if(!strcmp(className, "java/lang/Double")) return 1;
	if(!strcmp(className, "java/lang/Float")) return 1;
	if(!strcmp(className, "java/lang/Integer")) return 1;
	if(!strcmp(className, "java/lang/Long")) return 1;
	if(!strcmp(className, "java/lang/Short")) return 1;
	if(!strcmp(className, "java/lang/Void")) return 1;

	if(!strcmp(className, "java/io/File")) return 1;
	if(!strcmp(className, "java/io/FileDescriptor")) return 1;
	if(!strcmp(className, "java/io/FileInputStream")) return 1;
	if(!strcmp(className, "java/io/FileOutputStream")) return 1;
	if(!strcmp(className, "java/io/ObjectInputStream")) return 1;
	if(!strcmp(className, "java/io/RandomAccessFile")) return 1;
	if(!strcmp(className, "java/io/VMObjectStream")) return 1;
	if(!strcmp(className, "java/nio/MappedByteBuffer")) return 1;

	if(!strcmp(className, "java/util/TimeZone")) return 1;

	if(!strcmp(className, "java/net/InetAddress")) return 1;
	if(!strcmp(className, "java/net/PlainDatagramSocketImplt")) return 1;
	if(!strcmp(className, "java/net/PlainSocketImpl")) return 1;

	return PackageLoader::handleClass(className);
}

/* loadClass
 *
 * loads a given class from the package. Attention!
 * The handleClass - method should be called
 * FIRST, to see if a given class is handled by
 * this package-loader!
 */

Java *JavaLangLoader::loadClass(char *className) {
	if(!strcmp(className, "java/lang/VMSystem")) return new JVMSystem();
	if(!strcmp(className, "java/lang/VMClassLoader")) return new JVMClassLoader();
	if(!strcmp(className, "java/lang/VMObject")) return new JVMObject();
	if(!strcmp(className, "java/lang/VMSecurityManager")) return new JVMSecurityManager();

	if(!strcmp(className, "java/lang/Runtime")) return new JRuntime();
	if(!strcmp(className, "java/lang/Class")) return new JClass();
	if(!strcmp(className, "java/lang/String")) return new JString();
	if(!strcmp(className, "java/lang/ThreadMain")) return new JThreadMain();
	if(!strcmp(className, "java/lang/JSystem_PrintStream")) return new JSystem_PrintStream();
	if(!strcmp(className, "java/lang/JSystem_InputStream")) return new JSystem_InputStream();

	if(!strcmp(className, "java/lang/Object")) return new JObject();
	if(!strcmp(className, "java/lang/String")) return new JString();
	if(!strcmp(className, "java/lang/Class")) return new JClass();
	if(!strcmp(className, "java/lang/ClassLoader")) return new JClassLoader();
	if(!strcmp(className, "java/lang/Compiler")) return new JCompiler();
	if(!strcmp(className, "java/lang/Math")) return new JMath();
	if(!strcmp(className, "java/lang/SecurityManager")) return new JSecurityManager();
	if(!strcmp(className, "java/lang/StrictMath")) return new JStrictMath();
	if(!strcmp(className, "java/lang/StringBuffer")) return new JStringBuffer();
	if(!strcmp(className, "java/lang/Throwable")) return new JThrowable();
	if(!strcmp(className, "java/lang/Thread")) return new JThread();
//	if(!strcmp(className, "java/lang/System")) return new JSystem();

	if(!strcmp(className, "java/lang/reflect/Array")) return new JArray();
	if(!strcmp(className, "java/lang/reflect/Proxy")) return new JProxy();
	if(!strcmp(className, "java/lang/reflect/Constructor")) return new JConstructor();
	if(!strcmp(className, "java/lang/reflect/Field")) return new JField();
	if(!strcmp(className, "java/lang/reflect/Method")) return new JMethod();

	if(!strcmp(className, "java/lang/Boolean")) return new JBoolean();
	if(!strcmp(className, "java/lang/Byte")) return new JByte();
	if(!strcmp(className, "java/lang/Character")) return new JCharacter();
	if(!strcmp(className, "java/lang/Double")) return new JDouble();
	if(!strcmp(className, "java/lang/Float")) return new JFloat();
	if(!strcmp(className, "java/lang/Integer")) return new JInteger();
	if(!strcmp(className, "java/lang/Long")) return new JLong();
	if(!strcmp(className, "java/lang/Short")) return new JShort();
	if(!strcmp(className, "java/lang/Void")) return new JVoid();

	if(!strcmp(className, "java/io/File")) return new JIOFile();
	if(!strcmp(className, "java/io/FileDescriptor")) return new JIOFileDescriptor();
	if(!strcmp(className, "java/io/FileInputStream")) return new JIOFileInputStream();
	if(!strcmp(className, "java/io/FileOutputStream")) return new JIOFileOutputStream();
	if(!strcmp(className, "java/io/ObjectInputStream")) return new JIOObjectInputStream();
	if(!strcmp(className, "java/io/RandomAccessFile")) return new JIORandomAccessFile();
	if(!strcmp(className, "java/io/VMObjectStream")) return new JIOVMObjectStream();
	if(!strcmp(className, "java/nio/MappedByteBuffer")) return new JNIOMappedByteBuffer();

	if(!strcmp(className, "java/util/TimeZone")) return new JUTILTimeZone();

	if(!strcmp(className, "java/net/InetAddress")) return new JNETInetAddress();
	if(!strcmp(className, "java/net/PlainDatagramSocketImplt")) return new JNETPlainDatagramSocketImpl();
	if(!strcmp(className, "java/net/PlainSocketImpl")) return new JNETPlainSocketImpl();

	return NULL;
}
//>

#endif
