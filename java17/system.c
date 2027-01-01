/*
 * File:    java17/system.c
 * Project: JAmiga
 *
 * Copyright (C) 2026 Peter Werno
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
 * The small ones: Object, System, Runtime, Throwable, StrictMath, properties,
 * references, and what stays empty in JAmiga
 */

#include "java17.h"
#include "java_lang_Object.h"
#include "java_lang_VMObject.h"
#include "java_lang_VMSystem.h"
#include "java_lang_VMRuntime.h"
#include "java_lang_VMProcess.h"
#include "language.h"
#include "lines.h"
#include <math.h>
#include <devices/timer.h>

#define HEAP_STEP (16 * 1024 * 1024)

NATIVE(J17_Nothing) { }
NATIVE(J17_Zero) { RESULT(0); }
NATIVE(J17_One) { RESULT(1); }
NATIVE(J17_ZeroLong) { RESULT(0); RESULT(0); }

/* java.lang.Object */

static NATIVE(ObjectHashCode) { RESULT(ARG(0)); }

static NATIVE(ObjectClone) {
	jclass clazz = (*env)->GetObjectClass(env, OBJ(0)), cloneable = (*env)->FindClass(env, "java/lang/Cloneable");

	if(!(CLASS(clazz)->accessFlags & CLASS_FLAG_ARRAY) && (*env)->IsAssignableFrom(env, clazz, cloneable) != JNI_TRUE) {
		char *name = Java17ClassName((char *)CLASS(clazz)->className, 1);
		RaiseException(env, "java/lang/CloneNotSupportedException", name);
		free(name);
		return;
	}
	JAmiga_java_lang_VMObject_clone(env, frame);
}

/* java.lang.System */

/* Nanoseconds since some moment, from the clock of the system (microseconds) */
static jlong NanoTime(void) {
	static struct timerequest device;
	static int state = 0;
	struct timerequest request;
	struct MsgPort *port;
	unsigned long seconds, micros;

	Forbid();
	if(!state) state = OpenDevice((STRPTR)TIMERNAME, UNIT_MICROHZ, (struct IORequest *)&device, 0) ? -1 : 1;
	Permit();
	// (a copy of the request: several threads may ask at once)
	port = state > 0 ? CreateMsgPort() : NULL;
	if(!port) return 0;
	request = device;
	request.tr_node.io_Message.mn_ReplyPort = port;
	request.tr_node.io_Command = TR_GETSYSTIME;
	DoIO((struct IORequest *)&request);
	seconds = request.tr_time.tv_secs;
	micros = request.tr_time.tv_micro;
	DeleteMsgPort(port);
	return ((jlong)seconds * 1000000 + micros) * 1000;
}

static NATIVE(SystemNanoTime) { RESULTLONG(NanoTime()); }

/* getNanoTimeAdjustment(long seconds): nanoseconds since then (from 1970) */
static NATIVE(NanoTimeAdjustment) {
	unsigned long stack[2];
	struct MethodFrame help = *frame;
	jlong millis;

	help.stack = stack;
	help.stackPointer = 0;
	JAmiga_java_lang_VMSystem_currentTimeMillis(env, &help);
	millis = ((jlong)stack[0] << 32) | stack[1];
	RESULTLONG((millis - ARGLONG(0) * 1000) * 1000000);
}

static void SetStream(JNIEnv *env, const char *name, const char *type, jobject stream) {
	jclass clazz = (*env)->FindClass(env, "java/lang/System");
	jfieldID field = (*env)->GetStaticFieldID(env, clazz, name, type);

	if(field) (*env)->SetStaticObjectField(env, clazz, field, stream);
}

static NATIVE(SetIn) { SetStream(env, "in", "Ljava/io/InputStream;", OBJ(0)); }
static NATIVE(SetOut) { SetStream(env, "out", "Ljava/io/PrintStream;", OBJ(0)); }
static NATIVE(SetErr) { SetStream(env, "err", "Ljava/io/PrintStream;", OBJ(0)); }

/* mapLibraryName(String) */
static NATIVE(MapLibraryName) {
	const char *name = ARG(0) ? (*env)->GetStringUTFChars(env, OBJ(0), NULL) : NULL;
	char *full = name ? malloc(strlen(name) + 9) : NULL;

	if(full) {
		strcpy(full, name);
		strcat(full, ".library");
		RESULT((*env)->NewStringUTF(env, full));
		free(full);
	}
	else RaiseException(env, "java/lang/NullPointerException", NULL);
	if(name) (*env)->ReleaseStringUTFChars(env, OBJ(0), name);
}

/* Bits of a float or double are the same thing in a frame */
static NATIVE(SameInt) { RESULT(ARG(0)); }
static NATIVE(SameLong) { RESULT(ARG(0)); RESULT(ARG(1)); }

static NATIVE(ReturnOne) { RESULT(1); }

/* java.lang.StrictMath */

static double DoubleArg(struct MethodFrame *frame, int n) {
	union { unsigned long l[2]; double d; } u;
	u.l[0] = ARG(n);
	u.l[1] = ARG(n + 1);
	return u.d;
}

static void DoubleResult(struct MethodFrame *frame, double d) {
	union { unsigned long l[2]; double d; } u;
	u.d = d;
	RESULT(u.l[0]);
	RESULT(u.l[1]);
}

#define MATH(name, function) static NATIVE(name) { DoubleResult(frame, function(DoubleArg(frame, 0))); }
MATH(Sin, sin)
MATH(Cos, cos)
MATH(Tan, tan)
MATH(Asin, asin)
MATH(Acos, acos)
MATH(Atan, atan)
MATH(Log, log)
MATH(Log10, log10)
MATH(Sqrt, sqrt)
MATH(Sinh, sinh)
MATH(Cosh, cosh)
MATH(Tanh, tanh)
MATH(Expm1, expm1)
MATH(Log1p, log1p)
static NATIVE(Atan2) { DoubleResult(frame, atan2(DoubleArg(frame, 0), DoubleArg(frame, 2))); }
static NATIVE(Remainder) { DoubleResult(frame, remainder(DoubleArg(frame, 0), DoubleArg(frame, 2))); }

#define SET(object, clazz, name, type, value) (FIELD(object, (*env)->GetFieldID(env, clazz, name, type)) = (unsigned long)(value))

/* java.lang.Throwable: the methods and program counters as for Java 1.4 */

static NATIVE(FillInStackTrace) {
	static jfieldID backtraceID = 0, depthID;
	jintArray frames = StackFrames(env);

	if(!backtraceID) {
		jclass clazz = (*env)->FindClass(env, "java/lang/Throwable");
		depthID = (*env)->GetFieldID(env, clazz, "depth", "I");
		backtraceID = (*env)->GetFieldID(env, clazz, "backtrace", "Ljava/lang/Object;");
	}
	FIELD(ARG(0), backtraceID) = (unsigned long)frames;
	FIELD(ARG(0), depthID) = frames ? LENGTH(frames) / 2 : 0;
	RESULT(ARG(0));
}

/* Fills in a StackTraceElement */
static void Describe(JNIEnv *env, jobject to, struct MethodInfo *m, int pc) {
	jclass element = (*env)->FindClass(env, "java/lang/StackTraceElement");
	jclass moduleClass = (*env)->FindClass(env, "java/lang/Module"), classClass = (*env)->FindClass(env, "java/lang/Class");
	jobject module;
	char *name, *file;
	int line;

	file = MethodLine(env, m, pc, &line);
	name = Java17ClassName((char *)CLASS(m->clazz)->className, 1);
	module = (jobject)FIELD(m->clazz, (*env)->GetFieldID(env, classClass, "module", "Ljava/lang/Module;"));
	SET(to, element, "declaringClassObject", "Ljava/lang/Class;", m->clazz);
	SET(to, element, "declaringClass", "Ljava/lang/String;", name ? InternString(env, name, NULL) : NULL);
	SET(to, element, "methodName", "Ljava/lang/String;", InternString(env, m->name, NULL));
	SET(to, element, "fileName", "Ljava/lang/String;", file ? InternString(env, file, NULL) : NULL);
	SET(to, element, "lineNumber", "I", line);
	if(module) SET(to, element, "moduleName", "Ljava/lang/String;", FIELD(module, (*env)->GetFieldID(env, moduleClass, "name", "Ljava/lang/String;")));
	free(name);
}

/* initStackTraceElements(StackTraceElement[], Throwable) */
static NATIVE(InitStackTraceElements) {
	jclass throwable = (*env)->FindClass(env, "java/lang/Throwable");
	jobject backtrace = (jobject)FIELD(ARG(1), (*env)->GetFieldID(env, throwable, "backtrace", "Ljava/lang/Object;"));
	int count, i;

	if(!backtrace || !ARG(0)) return;
	count = LENGTH(backtrace) / 2;
	if(count > LENGTH(ARG(0))) count = LENGTH(ARG(0));
	for(i = 0; i < count; i++) {
		int pc = ((int *)ELEMENTS(backtrace))[2 * i + 1];

		Describe(env, ((jobject *)ELEMENTS(ARG(0)))[i], ((struct MethodInfo **)ELEMENTS(backtrace))[2 * i], pc > 0 ? pc - 1 : pc);
	}
}

/* initStackTraceElement(StackTraceElement, StackFrameInfo) */
static NATIVE(InitStackTraceElement) {
	jclass info = (*env)->FindClass(env, "java/lang/StackFrameInfo");
	jobject member = (jobject)FIELD(ARG(1), (*env)->GetFieldID(env, info, "memberName", "Ljava/lang/Object;"));
	struct MethodInfo *m = member ? (struct MethodInfo *)Java17Target(env, member) : NULL;

	if(m) Describe(env, OBJ(0), m, FIELD(ARG(1), (*env)->GetFieldID(env, info, "bci", "I")));
}

/* java.lang.ref.Reference (see gc.c) */

static jfieldID ReferentID(JNIEnv *env) {
	static jfieldID id = 0;
	if(!id) id = (*env)->GetFieldID(env, (*env)->FindClass(env, "java/lang/ref/Reference"), "referent", "Ljava/lang/Object;");
	return id;
}

static NATIVE(RefersTo) { RESULT(FIELD(ARG(0), ReferentID(env)) == ARG(1)); }
static NATIVE(ClearReference) { FIELD(ARG(0), ReferentID(env)) = 0; }

static NATIVE(HasPending) { RESULT(Java17HasPending()); }
static NATIVE(TakePending) { RESULT(Java17TakePending()); }

static NATIVE(WaitForPending) {
	while(!Java17HasPending()) {
		Java17WaitForPending();
		if(JaEndsHere(env, frame) || jamigaEnding) JaEndThread(env);
	}
}

/* jdk.internal.util.SystemProps: name and value in turn, null at the end */

static NATIVE(VmProperties) {
	struct VMInfo *vmInfo = (struct VMInfo *)(*(JavaVM *)(*env)->reserved0)->reserved2;
	const char *fixed[] = {
		"java.home", "/PROGDIR:",
		"java.vm.specification.name", "Java Virtual Machine Specification",
		"java.vm.specification.vendor", "Oracle Corporation",
		"java.vm.specification.version", "17",
		"java.vm.name", "JAmiga",
		"java.vm.vendor", "Peter Werno",
		"java.vm.version", JAMIGA_VERSION_NUMBER,
		"java.vm.info", "native PowerPC",
		"sun.boot.library.path", "/LIBS:",
		"java.library.path", "/LIBS:",
		// (the other way needs classes made at run time)
		"sun.reflect.inflationThreshold", "2147483647",
		"java.class.path", vmInfo->userClassPath,
		"native.encoding", "ISO-8859-1",
		"sun.font.fontmanager", "sun.awt.amiga.AmigaFontManager",
	};
	jobjectArray result = (*env)->NewObjectArray(env, COUNT(fixed) + 2 * java17PropertyCount + 2, (*env)->FindClass(env, "java/lang/String"), NULL);
	int n = 0, i;

	if(!result) return;
	RESULT(result);
#define ADD(text) (((jobject *)ELEMENTS(result))[n++] = (*env)->NewStringUTF(env, text))
	for(i = 0; i < COUNT(fixed); i++) ADD(fixed[i]);
	for(i = 0; i < java17PropertyCount; i++) {
		char *name = strdup(java17Properties[i]), *value = name ? strchr(name, '=') : NULL;

		if(!name) return;
		if(value) *value++ = 0;
		ADD(name);
		ADD(value ? value : "");
		free(name);
	}
}

/* In the order of SystemProps.Raw */
enum {
	PROP_displayCountry, PROP_displayLanguage, PROP_displayScript, PROP_displayVariant, PROP_fileEncoding, PROP_fileSeparator,
	PROP_formatCountry, PROP_formatLanguage, PROP_formatScript, PROP_formatVariant, PROP_ftpNonProxy, PROP_ftpProxy, PROP_ftpPort,
	PROP_httpNonProxy, PROP_httpProxy, PROP_httpPort, PROP_httpsProxy, PROP_httpsPort, PROP_tmpdir, PROP_lineSeparator, PROP_osArch, PROP_osName,
	PROP_osVersion, PROP_pathSeparator, PROP_socksNonProxy, PROP_socksProxy, PROP_socksPort, PROP_abi, PROP_dataModel, PROP_endian, PROP_isalist,
	PROP_unicode, PROP_jnuEncoding, PROP_patchLevel, PROP_stderrEncoding, PROP_stdoutEncoding, PROP_userDir, PROP_userHome, PROP_userName, PROP_count
};

static NATIVE(PlatformProperties) {
	const char *values[PROP_count];
	char dir[256], *path, version[24], language[3], country[3];
	jobjectArray result = (*env)->NewObjectArray(env, PROP_count, (*env)->FindClass(env, "java/lang/String"), NULL);
	struct Process *me = (struct Process *)FindTask(NULL);
	int i, n = SysBase->LibNode.lib_Version;

	if(!result) return;
	RESULT(result);
	memset(values, 0, sizeof(values));
	UserLanguage(language, country);
	values[PROP_displayLanguage] = values[PROP_formatLanguage] = language;
	if(*country) values[PROP_displayCountry] = values[PROP_formatCountry] = country;
	values[PROP_fileEncoding] = values[PROP_jnuEncoding] = values[PROP_stderrEncoding] = values[PROP_stdoutEncoding] = "ISO-8859-1";
	values[PROP_fileSeparator] = "/";
	values[PROP_pathSeparator] = ",";
	values[PROP_lineSeparator] = "\n";
	values[PROP_tmpdir] = "/T:";
#ifdef __mc68000__
	values[PROP_osArch] = "m68k";	/* as OpenJDK calls it; with a name like "Motorola 68020" of 1.4 programs find no processor */
#else
	values[PROP_osArch] = "ppc";
#endif
#ifdef __MORPHOS__
	values[PROP_osName] = "MorphOS";
#else
	values[PROP_osName] = "AmigaOS";
#endif
	// (kickstart version, two or three digits)
	version[0] = '0' + n / 100;
	version[1] = '0' + n / 10 % 10;
	version[2] = '0' + n % 10;
	version[3] = 0;
	values[PROP_osVersion] = n < 100 ? version + 1 : version;
	values[PROP_dataModel] = "32";
	values[PROP_endian] = "big";
	values[PROP_unicode] = "UnicodeBig";
	if(!NameFromLock(me->pr_CurrentDir, (STRPTR)dir, sizeof(dir))) strcpy(dir, "SYS:");
	path = Java17JavaPath(dir);
	values[PROP_userDir] = path ? path : "/SYS:";
	values[PROP_userHome] = "/SYS:";
	values[PROP_userName] = "amiga";
	for(i = 0; i < PROP_count; i++)
		if(values[i]) ((jobject *)ELEMENTS(result))[i] = (*env)->NewStringUTF(env, values[i]);
	free(path);
}

/* The clock of the Amiga is taken as GMT, as in the version with Java 1.4 */
static NATIVE(SystemTimeZone) { RESULT((*env)->NewStringUTF(env, "GMT")); }

static NATIVE(EmptyStrings) {
	jobject result = (*env)->NewObjectArray(env, 0, (*env)->FindClass(env, "java/lang/String"), NULL);
	if(result) RESULT(result);
}

static NATIVE(EmptyEnvironment) {
	jobject result = (*env)->NewObjectArray(env, 0, (*env)->FindClass(env, "[B"), NULL);
	if(result) RESULT(result);
}

/* No signals: Signal.handle() throws an exception that all callers expect */
static NATIVE(FindSignal) { RESULT(-1); }

#define SYSTEM(name, type, function) { "java/lang/System", name, type, function, SPECIAL }
#define STRICT(name, function) { "java/lang/StrictMath", name, "(D)D", function, SPECIAL }
#define CDS(name, type, function) { "jdk/internal/misc/CDS", name, type, function, SPECIAL }
#define VMISC(name, type, function) { "jdk/internal/misc/VM", name, type, function, SPECIAL }

/* The heap has no size of its own. The total goes up in steps as in the JDK,
   so that total - free is what is in use */
static long HeapSize(long used) {
	static volatile long total = HEAP_STEP;

	while(total < used) total += HEAP_STEP;
	return total;
}

static NATIVE(FreeMemory) {
	long used = Java17MemoryUsed(), left = Java17MemoryLeft(), free = HeapSize(used) - used;

	RESULTLONG(free < left ? free : left);
}

static NATIVE(TotalMemory) { RESULTLONG(HeapSize(Java17MemoryUsed())); }

static NATIVE(MaxMemory) {
	long used = Java17MemoryUsed(), most = used + Java17MemoryLeft();

	RESULTLONG(most > HeapSize(used) ? most : HeapSize(used));
}

static struct JNINativeMethod methods[] = {
	{ "java/lang/Object", "getClass", "()Ljava/lang/Class;", Java_java_lang_Object_getClass, SPECIAL },
	{ "java/lang/Object", "hashCode", "()I", ObjectHashCode, SPECIAL },
	{ "java/lang/Object", "clone", "()Ljava/lang/Object;", ObjectClone, SPECIAL },
	{ "java/lang/Object", "notify", "()V", JAmiga_java_lang_VMObject_notify, SPECIAL },
	{ "java/lang/Object", "notifyAll", "()V", JAmiga_java_lang_VMObject_notifyAll, SPECIAL },
	{ "java/lang/Object", "wait", "(J)V", JAmiga_java_lang_VMObject_wait, SPECIAL },
	{ "java/util/TimeZone", "getSystemTimeZoneID", "(Ljava/lang/String;)Ljava/lang/String;", SystemTimeZone, SPECIAL },
	{ "java/util/TimeZone", "getSystemGMTOffsetID", "()Ljava/lang/String;", SystemTimeZone, SPECIAL },
	SYSTEM("registerNatives", "()V", J17_Nothing),
	SYSTEM("currentTimeMillis", "()J", JAmiga_java_lang_VMSystem_currentTimeMillis),
	SYSTEM("nanoTime", "()J", SystemNanoTime),
	SYSTEM("arraycopy", "(Ljava/lang/Object;ILjava/lang/Object;II)V", JAmiga_java_lang_VMSystem_arraycopy),
	SYSTEM("identityHashCode", "(Ljava/lang/Object;)I", JAmiga_java_lang_VMSystem_identityHashCode),
	SYSTEM("setIn0", "(Ljava/io/InputStream;)V", SetIn),
	SYSTEM("setOut0", "(Ljava/io/PrintStream;)V", SetOut),
	SYSTEM("setErr0", "(Ljava/io/PrintStream;)V", SetErr),
	SYSTEM("mapLibraryName", "(Ljava/lang/String;)Ljava/lang/String;", MapLibraryName),
	{ "java/lang/String", "intern", "()Ljava/lang/String;", JAmiga_java_lang_VMString_intern, SPECIAL },
	{ "java/lang/StringUTF16", "isBigEndian", "()Z", ReturnOne, SPECIAL },
	{ "java/lang/Float", "floatToRawIntBits", "(F)I", SameInt, SPECIAL },
	{ "java/lang/Float", "intBitsToFloat", "(I)F", SameInt, SPECIAL },
	{ "java/lang/Double", "doubleToRawLongBits", "(D)J", SameLong, SPECIAL },
	{ "java/lang/Double", "longBitsToDouble", "(J)D", SameLong, SPECIAL },
	STRICT("sin", Sin), STRICT("cos", Cos), STRICT("tan", Tan), STRICT("asin", Asin), STRICT("acos", Acos), STRICT("atan", Atan),
	STRICT("log", Log), STRICT("log10", Log10), STRICT("sqrt", Sqrt), STRICT("sinh", Sinh), STRICT("cosh", Cosh), STRICT("tanh", Tanh),
	STRICT("expm1", Expm1), STRICT("log1p", Log1p),
	{ "java/lang/StrictMath", "atan2", "(DD)D", Atan2, SPECIAL },
	{ "java/lang/StrictMath", "IEEEremainder", "(DD)D", Remainder, SPECIAL },
	{ "java/lang/Runtime", "availableProcessors", "()I", JAmiga_java_lang_VMRuntime_availableProcessors, SPECIAL },
	{ "java/lang/Runtime", "freeMemory", "()J", FreeMemory, SPECIAL },
	{ "java/lang/Runtime", "totalMemory", "()J", TotalMemory, SPECIAL },
	{ "java/lang/Runtime", "maxMemory", "()J", MaxMemory, SPECIAL },
	{ "java/lang/Runtime", "gc", "()V", JAmiga_java_lang_VMRuntime_gc, SPECIAL },
	{ "java/lang/Shutdown", "beforeHalt", "()V", J17_Nothing, SPECIAL },
	{ "java/lang/Shutdown", "halt0", "(I)V", JAmiga_java_lang_VMRuntime_exit, SPECIAL },
	{ "java/util/concurrent/atomic/AtomicLong", "VMSupportsCS8", "()Z", ReturnOne, SPECIAL },
	{ "java/lang/Throwable", "fillInStackTrace", "(I)Ljava/lang/Throwable;", FillInStackTrace, SPECIAL },
	{ "java/lang/StackTraceElement", "initStackTraceElements", "([Ljava/lang/StackTraceElement;Ljava/lang/Throwable;)V", InitStackTraceElements, SPECIAL },
	{ "java/lang/StackTraceElement", "initStackTraceElement", "(Ljava/lang/StackTraceElement;Ljava/lang/StackFrameInfo;)V", InitStackTraceElement, SPECIAL },
	{ "java/lang/NullPointerException", "getExtendedNPEMessage", "()Ljava/lang/String;", J17_Zero, SPECIAL },
	{ "java/lang/ProcessImpl", "nativeOpen", "()I", JAmiga_java_lang_VMProcess_nativeOpen, SPECIAL },
	{ "java/lang/ProcessImpl", "nativeServe", "(I[B)I", JAmiga_java_lang_VMProcess_nativeServe, SPECIAL },
	{ "java/lang/ProcessImpl", "nativeFree", "(I)V", JAmiga_java_lang_VMProcess_nativeFree, SPECIAL },
	{ "java/lang/ProcessImpl", "nativeFeed", "(I[BII)Z", JAmiga_java_lang_VMProcess_nativeFeed, SPECIAL },
	{ "java/lang/ProcessImpl", "nativeHold", "(IZ)V", JAmiga_java_lang_VMProcess_nativeHold, SPECIAL },
	{ "java/lang/ProcessImpl", "nativeBreak", "(I)V", JAmiga_java_lang_VMProcess_nativeBreak, SPECIAL },
	{ "java/lang/ProcessImpl", "nativeRun", "(ILjava/lang/String;Ljava/lang/String;[Ljava/lang/String;)I", JAmiga_java_lang_VMProcess_nativeRun, SPECIAL },
	{ "java/lang/ProcessImpl", "nativeFind", "(Ljava/lang/String;Ljava/lang/String;)Ljava/lang/String;", JAmiga_java_lang_VMProcess_nativeFind, SPECIAL },
	{ "java/lang/ProcessEnvironment", "environ", "()[[B", EmptyEnvironment, SPECIAL },
	{ "java/lang/ref/Reference", "getAndClearReferencePendingList", "()Ljava/lang/ref/Reference;", TakePending, SPECIAL },
	{ "java/lang/ref/Reference", "hasReferencePendingList", "()Z", HasPending, SPECIAL },
	{ "java/lang/ref/Reference", "waitForReferencePendingList", "()V", WaitForPending, SPECIAL },
	{ "java/lang/ref/Reference", "refersTo0", "(Ljava/lang/Object;)Z", RefersTo, SPECIAL },
	{ "java/lang/ref/Reference", "clear0", "()V", ClearReference, SPECIAL },
	{ "java/lang/ref/PhantomReference", "refersTo0", "(Ljava/lang/Object;)Z", RefersTo, SPECIAL },
	{ "java/security/AccessController", "getStackAccessControlContext", "()Ljava/security/AccessControlContext;", J17_Zero, SPECIAL },
	{ "java/security/AccessController", "getInheritedAccessControlContext", "()Ljava/security/AccessControlContext;", J17_Zero, SPECIAL },
	{ "java/security/AccessController", "getProtectionDomain", "(Ljava/lang/Class;)Ljava/security/ProtectionDomain;", J17_Zero, SPECIAL },
	{ "java/security/AccessController", "ensureMaterializedForStackWalk", "(Ljava/lang/Object;)V", J17_Nothing, SPECIAL },
	// (no archive of classes)
	CDS("isDumpingClassList0", "()Z", J17_Zero),
	CDS("isDumpingArchive0", "()Z", J17_Zero),
	CDS("isSharingEnabled0", "()Z", J17_Zero),
	CDS("logLambdaFormInvoker", "(Ljava/lang/String;)V", J17_Nothing),
	CDS("initializeFromArchive", "(Ljava/lang/Class;)V", J17_Nothing),
	CDS("defineArchivedModules", "(Ljava/lang/ClassLoader;Ljava/lang/ClassLoader;)V", J17_Nothing),
	CDS("getRandomSeedForDumping", "()J", J17_ZeroLong),
	VMISC("initialize", "()V", J17_Nothing),
	VMISC("getuid", "()J", J17_ZeroLong),
	VMISC("geteuid", "()J", J17_ZeroLong),
	VMISC("getgid", "()J", J17_ZeroLong),
	VMISC("getegid", "()J", J17_ZeroLong),
	VMISC("getNanoTimeAdjustment", "(J)J", NanoTimeAdjustment),
	VMISC("getRuntimeArguments", "()[Ljava/lang/String;", EmptyStrings),
	{ "jdk/internal/misc/Signal", "findSignal0", "(Ljava/lang/String;)I", FindSignal, SPECIAL },
	{ "jdk/internal/misc/Signal", "handle0", "(IJ)J", J17_ZeroLong, SPECIAL },
	{ "jdk/internal/misc/Signal", "raise0", "(I)V", J17_Nothing, SPECIAL },
	{ "jdk/internal/misc/ScopedMemoryAccess", "registerNatives", "()V", J17_Nothing, SPECIAL },
	{ "jdk/internal/util/SystemProps$Raw", "vmProperties", "()[Ljava/lang/String;", VmProperties, SPECIAL },
	{ "jdk/internal/util/SystemProps$Raw", "platformProperties", "()[Ljava/lang/String;", PlatformProperties, SPECIAL },
	{ "java/lang/invoke/MethodHandleNatives", "registerNatives", "()V", J17_Nothing, SPECIAL },
	{ "java/lang/invoke/MethodHandleNatives", "getNamedCon", "(I[Ljava/lang/Object;)I", J17_Zero, SPECIAL },
	{ "java/util/TimeZone", "getSystemTimeZoneID", "(Ljava/lang/String;)Ljava/lang/String;", J17_Zero, SPECIAL },
	{ "java/util/TimeZone", "getSystemGMTOffsetID", "()Ljava/lang/String;", J17_Zero, SPECIAL },
};

struct JNINativeLibrary java17System = { "java17System", 1, COUNT(methods), methods };
