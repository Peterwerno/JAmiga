/*
 * File:    java17/manage.c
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
 * The natives of java.lang.management (modules java.management and
 * jdk.management): what a program wants to know about the VM. There are no
 * pools of memory and no collectors with names, so those lists are empty.
 */

#include "java17.h"
#include "java_lang_VMSystem.h"
#include <exec/memory.h>

static jlong Now(JNIEnv *env, struct MethodFrame *frame) {
	unsigned long stack[2];
	struct MethodFrame help = *frame;

	help.stack = stack;
	help.stackPointer = 0;
	JAmiga_java_lang_VMSystem_currentTimeMillis(env, &help);
	return ((jlong)stack[0] << 32) | stack[1];
}

static jlong startTime = 0;

static NATIVE(Version) { RESULT((*env)->NewStringUTF(env, "4.0")); }

/* The first one that asks starts the clock */
static NATIVE(OptionalSupport) {
	// (without these findDeadlockedThreads() throws an exception; it finds none)
	static const char *supported[] = { "objectMonitorUsageSupport", "synchronizerUsageSupport" };
	jclass clazz = (*env)->FindClass(env, "sun/management/VMManagementImpl");
	int i;

	if(!startTime) startTime = Now(env, frame);
	for(i = 0; clazz && i < COUNT(supported); i++)
		(*env)->SetStaticBooleanField(env, clazz, (*env)->GetStaticFieldID(env, clazz, supported[i], "Z"), JNI_TRUE);
}

static NATIVE(StartTime) { RESULTLONG(startTime); }
static NATIVE(Uptime) { RESULTLONG(Now(env, frame) - startTime); }

static NATIVE(ProcessId) { RESULT((unsigned long)FindTask(NULL) >> 2); }

static NATIVE(NoPools) {
	jobject result = (*env)->NewObjectArray(env, 0, (*env)->FindClass(env, "java/lang/management/MemoryPoolMXBean"), NULL);
	if(result) RESULT(result);
}

static NATIVE(NoManagers) {
	jobject result = (*env)->NewObjectArray(env, 0, (*env)->FindClass(env, "java/lang/management/MemoryManagerMXBean"), NULL);
	if(result) RESULT(result);
}

static NATIVE(NoStrings) {
	jobject result = (*env)->NewObjectArray(env, 0, (*env)->FindClass(env, "java/lang/String"), NULL);
	if(result) RESULT(result);
}

/* getMemoryUsage0(boolean heap): all memory of the VM counts as its heap */
static NATIVE(MemoryUsage) {
	jclass clazz = (*env)->FindClass(env, "java/lang/management/MemoryUsage");
	jmethodID init = clazz ? (*env)->GetMethodID(env, clazz, "<init>", "(JJJJ)V") : NULL;
	jlong used = ARG(1) ? Java17MemoryUsed() : 0, most = ARG(1) ? used + Java17MemoryLeft() : -1;
	jobject result;

	if(!init) return;
	result = (*env)->NewObject(env, clazz, init, (jlong)0, used, used, most);
	if(result) RESULT(result);
}

/* Threads */

#define MOST_THREADS 256

static int AllThreads(JNIEnv *env, HEAPHANDLE *threads) {
	JavaVM *vm = (JavaVM *)(*env)->reserved0;
	struct JavaHeapDescriptor *heap = (struct JavaHeapDescriptor *)(*vm)->reserved0;
	struct VMThread *thrd;
	int i = 0, n = 0;

	JAmigaLock(&(heap->lock));
	while(n < MOST_THREADS && (thrd = NextVMThread(heap, &i)) != NULL) if(thrd->javaThread) threads[n++] = thrd->javaThread;
	JAmigaUnlock(&(heap->lock));
	return n;
}

static jfieldID ThreadField(JNIEnv *env, const char *name, const char *type) {
	return (*env)->GetFieldID(env, (*env)->FindClass(env, "java/lang/Thread"), name, type);
}

static int peakThreads = 0;

static int CountThreads(JNIEnv *env) {
	HEAPHANDLE threads[MOST_THREADS];
	int n = AllThreads(env, threads);

	if(n > peakThreads) peakThreads = n;
	return n;
}

static NATIVE(LiveThreads) { RESULT(CountThreads(env)); }
static NATIVE(PeakThreads) { CountThreads(env); RESULT(peakThreads); }
static NATIVE(ResetPeak) { peakThreads = CountThreads(env); }

/* The numbers of threads go up by one */
static NATIVE(StartedThreads) {
	HEAPHANDLE threads[MOST_THREADS];
	jfieldID tid = ThreadField(env, "tid", "J");
	int n = AllThreads(env, threads), i;
	jlong most = 0, id;

	for(i = 0; i < n; i++) {
		id = (*env)->GetLongField(env, (jobject)threads[i], tid);
		if(id > most) most = id;
	}
	RESULTLONG(most);
}

static NATIVE(DaemonThreads) {
	HEAPHANDLE threads[MOST_THREADS];
	jfieldID daemon = ThreadField(env, "daemon", "Z");
	int n = AllThreads(env, threads), i, count = 0;

	for(i = 0; i < n; i++) if(FIELD(threads[i], daemon)) count++;
	RESULT(count);
}

static NATIVE(GetThreads) {
	HEAPHANDLE threads[MOST_THREADS];
	int n = AllThreads(env, threads);
	jobjectArray result = (*env)->NewObjectArray(env, n, (*env)->FindClass(env, "java/lang/Thread"), NULL);

	if(!result) return;
	memcpy(ELEMENTS(result), threads, n * sizeof(HEAPHANDLE));
	RESULT(result);
}

/* A ThreadInfo. Its stack is empty, as in Thread.getStackTrace() */
static jobject Describe(JNIEnv *env, HEAPHANDLE thread, int dump) {
	jclass clazz = (*env)->FindClass(env, "java/lang/management/ThreadInfo");
	jobject stack = (*env)->NewObjectArray(env, 0, (*env)->FindClass(env, "java/lang/StackTraceElement"), NULL), none, depths;
	jint status = FIELD(thread, ThreadField(env, "threadStatus", "I"));
	jlong zero = 0, unknown = -1;
	jmethodID init;

	if(!clazz || !stack) return NULL;
	if(!dump) {
		init = (*env)->GetMethodID(env, clazz, "<init>", "(Ljava/lang/Thread;ILjava/lang/Object;Ljava/lang/Thread;JJJJ[Ljava/lang/StackTraceElement;)V");
		return init ? (*env)->NewObject(env, clazz, init, (jobject)thread, status, NULL, NULL, zero, unknown, zero, unknown, stack) : NULL;
	}
	none = (*env)->NewObjectArray(env, 0, (*env)->FindClass(env, "java/lang/Object"), NULL);
	depths = (*env)->NewIntArray(env, 0);
	init = (*env)->GetMethodID(env, clazz, "<init>", "(Ljava/lang/Thread;ILjava/lang/Object;Ljava/lang/Thread;JJJJ[Ljava/lang/StackTraceElement;[Ljava/lang/Object;[I[Ljava/lang/Object;)V");
	if(!none || !depths || !init) return NULL;
	return (*env)->NewObject(env, clazz, init, (jobject)thread, status, NULL, NULL, zero, unknown, zero, unknown, stack, none, depths, none);
}

static void DescribeAll(JNIEnv *env, jobject ids, jobjectArray to, int dump) {
	HEAPHANDLE threads[MOST_THREADS];
	jfieldID tid = ThreadField(env, "tid", "J");
	int n = AllThreads(env, threads), i, k;

	for(i = 0; i < LENGTH(to); i++) for(k = 0; k < n; k++) {
		jobject info;

		if((*env)->GetLongField(env, (jobject)threads[k], tid) != ((jlong *)ELEMENTS(ids))[i]) continue;
		info = Describe(env, threads[k], dump);
		if(!info) return;
		((jobject *)ELEMENTS(to))[i] = info;
		break;
	}
}

/* getThreadInfo1(long[] ids, int depth, ThreadInfo[] result) */
static NATIVE(GetThreadInfo) { DescribeAll(env, OBJ(0), (jobjectArray)ARG(2), 0); }

/* dumpThreads0(long[] ids, boolean, boolean, int); ids null: all threads */
static NATIVE(DumpThreads) {
	HEAPHANDLE threads[MOST_THREADS];
	int n = ARG(0) ? LENGTH(ARG(0)) : AllThreads(env, threads), i;
	jobjectArray result = (*env)->NewObjectArray(env, n, (*env)->FindClass(env, "java/lang/management/ThreadInfo"), NULL);

	if(!result) return;
	RESULT(result);
	if(ARG(0)) DescribeAll(env, OBJ(0), result, 1);
	else for(i = 0; i < n; i++) {
		jobject info = Describe(env, threads[i], 1);
		if(!info) return;
		((jobject *)ELEMENTS(result))[i] = info;
	}
}

static NATIVE(Unknown) { RESULTLONG(-1); }

/* jdk.management: the machine */

static NATIVE(MemoryFree) { RESULTLONG(AvailMem(MEMF_ANY)); }
static NATIVE(MemoryTotal) { RESULTLONG(AvailMem(MEMF_ANY | MEMF_TOTAL)); }
static NATIVE(MemoryInUse) { RESULTLONG(Java17MemoryUsed()); }
static NATIVE(NoLoad) { RESULTLONG(0xBFF0000000000000LL); }	/* -1.0 */

#define VMM(name, type, function) { "sun/management/VMManagementImpl", name, type, function, SPECIAL }
#define MTHREAD(name, type, function) { "sun/management/ThreadImpl", name, type, function, SPECIAL }
#define MACHINE(name, type, function) { "com/sun/management/internal/OperatingSystemImpl", name, type, function, SPECIAL }

static struct JNINativeMethod methods[] = {
	VMM("getVersion0", "()Ljava/lang/String;", Version),
	VMM("initOptionalSupportFields", "()V", OptionalSupport),
	VMM("isThreadContentionMonitoringEnabled", "()Z", J17_Zero),
	VMM("isThreadCpuTimeEnabled", "()Z", J17_Zero),
	VMM("isThreadAllocatedMemoryEnabled", "()Z", J17_Zero),
	VMM("getTotalClassCount", "()J", J17_ZeroLong),
	VMM("getUnloadedClassCount", "()J", J17_ZeroLong),
	VMM("getVerboseClass", "()Z", J17_Zero),
	VMM("getVerboseGC", "()Z", J17_Zero),
	VMM("getProcessId", "()I", ProcessId),
	VMM("getVmArguments0", "()[Ljava/lang/String;", NoStrings),
	VMM("getStartupTime", "()J", StartTime),
	VMM("getUptime0", "()J", Uptime),
	VMM("getAvailableProcessors", "()I", J17_One),
	VMM("getTotalCompileTime", "()J", J17_ZeroLong),
	VMM("getTotalThreadCount", "()J", StartedThreads),
	VMM("getLiveThreadCount", "()I", LiveThreads),
	VMM("getPeakThreadCount", "()I", PeakThreads),
	VMM("getDaemonThreadCount", "()I", DaemonThreads),
	VMM("getSafepointCount", "()J", J17_ZeroLong),
	VMM("getTotalSafepointTime", "()J", J17_ZeroLong),
	VMM("getSafepointSyncTime", "()J", J17_ZeroLong),
	VMM("getTotalApplicationNonStoppedTime", "()J", J17_ZeroLong),
	VMM("getLoadedClassSize", "()J", J17_ZeroLong),
	VMM("getUnloadedClassSize", "()J", J17_ZeroLong),
	VMM("getClassLoadingTime", "()J", J17_ZeroLong),
	VMM("getMethodDataSize", "()J", J17_ZeroLong),
	VMM("getInitializedClassCount", "()J", J17_ZeroLong),
	VMM("getClassInitializationTime", "()J", J17_ZeroLong),
	VMM("getClassVerificationTime", "()J", J17_ZeroLong),
	{ "sun/management/MemoryImpl", "getMemoryPools0", "()[Ljava/lang/management/MemoryPoolMXBean;", NoPools, SPECIAL },
	{ "sun/management/MemoryImpl", "getMemoryManagers0", "()[Ljava/lang/management/MemoryManagerMXBean;", NoManagers, SPECIAL },
	{ "sun/management/MemoryImpl", "getMemoryUsage0", "(Z)Ljava/lang/management/MemoryUsage;", MemoryUsage, SPECIAL },
	{ "sun/management/MemoryImpl", "setVerboseGC", "(Z)V", J17_Nothing, SPECIAL },
	{ "sun/management/ClassLoadingImpl", "setVerboseClass", "(Z)V", J17_Nothing, SPECIAL },
	MTHREAD("getThreads", "()[Ljava/lang/Thread;", GetThreads),
	MTHREAD("getThreadInfo1", "([JI[Ljava/lang/management/ThreadInfo;)V", GetThreadInfo),
	MTHREAD("getThreadTotalCpuTime0", "(J)J", Unknown),
	MTHREAD("getThreadTotalCpuTime1", "([J[J)V", J17_Nothing),
	MTHREAD("getThreadUserCpuTime0", "(J)J", Unknown),
	MTHREAD("getThreadUserCpuTime1", "([J[J)V", J17_Nothing),
	MTHREAD("getThreadAllocatedMemory0", "(J)J", Unknown),
	MTHREAD("getThreadAllocatedMemory1", "([J[J)V", J17_Nothing),
	MTHREAD("getTotalThreadAllocatedMemory", "()J", Unknown),
	MTHREAD("setThreadCpuTimeEnabled0", "(Z)V", J17_Nothing),
	MTHREAD("setThreadAllocatedMemoryEnabled0", "(Z)V", J17_Nothing),
	MTHREAD("setThreadContentionMonitoringEnabled0", "(Z)V", J17_Nothing),
	MTHREAD("findMonitorDeadlockedThreads0", "()[Ljava/lang/Thread;", J17_Zero),
	MTHREAD("findDeadlockedThreads0", "()[Ljava/lang/Thread;", J17_Zero),
	MTHREAD("resetPeakThreadCount0", "()V", ResetPeak),
	MTHREAD("dumpThreads0", "([JZZI)[Ljava/lang/management/ThreadInfo;", DumpThreads),
	MTHREAD("resetContentionTimes0", "(J)V", J17_Nothing),
	MACHINE("initialize0", "()V", J17_Nothing),
	MACHINE("getCommittedVirtualMemorySize0", "()J", MemoryInUse),
	MACHINE("getFreeMemorySize0", "()J", MemoryFree),
	MACHINE("getFreeSwapSpaceSize0", "()J", J17_ZeroLong),
	MACHINE("getMaxFileDescriptorCount0", "()J", Unknown),
	MACHINE("getOpenFileDescriptorCount0", "()J", Unknown),
	MACHINE("getProcessCpuTime0", "()J", Unknown),
	MACHINE("getProcessCpuLoad0", "()D", NoLoad),
	MACHINE("getCpuLoad0", "()D", NoLoad),
	MACHINE("getTotalMemorySize0", "()J", MemoryTotal),
	MACHINE("getTotalSwapSpaceSize0", "()J", J17_ZeroLong),
	MACHINE("getSingleCpuLoad0", "(I)D", NoLoad),
	MACHINE("getHostConfiguredCpuCount0", "()I", J17_One),
	MACHINE("getHostOnlineCpuCount0", "()I", J17_One),
	MACHINE("getHostTotalCpuTicks0", "()J", J17_ZeroLong),
	{ "sun/management/BaseOperatingSystemImpl", "getLoadAverage0", "()D", NoLoad, SPECIAL },
	{ "jdk/internal/platform/CgroupMetrics", "isUseContainerSupport", "()Z", J17_Zero, SPECIAL },
	{ "com/sun/management/internal/Flag", "initialize", "()V", J17_Nothing, SPECIAL },
	{ "com/sun/management/internal/Flag", "getAllFlagNames", "()[Ljava/lang/String;", NoStrings, SPECIAL },
	{ "com/sun/management/internal/Flag", "getFlags", "([Ljava/lang/String;[Lcom/sun/management/internal/Flag;I)I", J17_Zero, SPECIAL },
	{ "com/sun/management/internal/Flag", "getInternalFlagCount", "()I", J17_Zero, SPECIAL },
};

struct JNINativeLibrary java17Manage = { "java17Manage", 1, COUNT(methods), methods };
