/*
 * File:    srclib/gc.h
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
 * Definitions for the garbage collection
 */

#ifndef JAMIGA_GC_H
#define JAMIGA_GC_H

#include "config.h"
#include "jni.h"
#include "locking.h"

struct MethodFrame;

#define JAMIGA_LEAVE_OS_MEM_MAX		(16 * 1024 * 1024)
#define JAMIGA_LEAVE_OS_MEM_MIN		(1024 * 1024)
#define JAMIGA_MAX_GC_TRIES	5

// Most heap handles (one per object, class, string, ...) there can be. They
// cost 16 bytes each and are allocated in segments of 32 KB as they are
// needed. Before, the table took 1 MB up front, a third of the memory a
// HelloWorld needed. An object with two fields takes 40 bytes with its
// handle, so 65536 handles were used up before 4 MB were. NetBeans has more
// than 200000 objects when it has started, NetBeans 29 (with Java 17) more
// than three million after a few changes in the editor. Override with -D.
#ifndef JAMIGA_HEAP_ENTRIES
#ifdef JAMIGA_JDK17
#define JAMIGA_HEAP_ENTRIES             16777216
#else
#define JAMIGA_HEAP_ENTRIES             1048576
#endif
#endif
#define HEAP_SEG_SHIFT                  11
#define HEAP_SEG_ENTRIES                (1 << HEAP_SEG_SHIFT)
#define HEAP_SEG_BYTES                  (HEAP_SEG_ENTRIES * 16)
#define HEAP_SEGMENTS                   (JAMIGA_HEAP_ENTRIES >> HEAP_SEG_SHIFT)
// Finds the segment of an address, see IsEntry(): one table per 16 MB of the
// address space, allocated when the first segment lies there
#define HEAP_MAP_RANGE(address)         (((unsigned long)(address) >> 24) & 255)
#define HEAP_MAP_SIZE                   ((1L << 24) / HEAP_SEG_BYTES)
#define HEAP_MAP_SLOT(address)          (((unsigned long)(address) / HEAP_SEG_BYTES) % HEAP_MAP_SIZE)
#define JAMIGA_HEAP_GC_THRESHOLD        (JAMIGA_HEAP_ENTRIES / 4 * 3)

#define MEM_OK		0
#define MEM_ERR	-1		// General error code
#define MEM_LOCKERR	-2	// Error when locking/unlocking memory slices

#define MEM_STATUS_LOCKED			1		// When user OP happens, do not relocate
#define MEM_STATUS_ALWAYSREACHED	2		// Use this for static stuff, classes, etc.
#define MEM_STATUS_REACHED			4		// Set when garbage collector has reached this mem
#define MEM_STATUS_DONOTLOCK		8		// Historic marker; the heap is always locked now
#define MEM_STATUS_OBJECT			16		// This points to a JAVA OBJECT
#define MEM_STATUS_CLASS			32 	// This points to a JAVA CLASS
#define MEM_STATUS_ARRAY			64		// This points to a JAVA ARRAY OBJECT
#define MEM_STATUS_FRAME			128	// This points to a method frame
#define MEM_STATUS_THREAD			256	// Defines an OS Thread (not a java thread!!)

#define MEM_STATUS_UNREACHED		512	// The last GC did not reach this object: freed if the next one doesn't either
#define MEM_STATUS_FINALIZE			1024	// Waits for its finalize() method, see RunFinalizers

#define MEM_STATUS_DEAD				2048	// Garbage, freed soon by RequestHeapMem

#define MEM_STATUS_FINALIZED		4096	// finalize() has been called

#define MEM_STATUS_REFERENCE		8192	// A java.lang.ref.Reference: its object is not followed, see ScanEntry
#define MEM_STATUS_WEAKLY			16384	// Only while the GC runs: just a Reference has this object
#define MEM_STATUS_ENQUEUE			32768	// A Reference whose object is gone, waits for its queue, see RunFinalizers

#define MEM_ALIGNMENT	4		// Make sure, addresses are aligned on 4 bytes

// This structure defines an entry in the heap. This is a chained list of
// heap entries

struct JavaHeapEntry {
	void *address;
	int status;
	int size;		// (of a dead object: the next one, see FreeDead)
	unsigned long lockWord;	// of an object or class, see monitor.h
};

// This structure contains the Main Heap descriptor. It is placed at the
// Beginning of the heap, the heap pointer actually points to this structure

struct JavaHeapDescriptor {
	int totalSize;
	int remainingHeap;
	struct JavaHeapEntry *segments[HEAP_SEGMENTS];	// each aligned to HEAP_SEG_BYTES
	struct JavaHeapEntry **segmentMap[256];
	void *segmentMemory[HEAP_SEGMENTS];		// as allocated, if not just the segment
	int entryLimit;     // entries in the segments
	int entryCount;     // entries that have been in use so far
	int usedEntries;
	struct JavaHeapEntry *freeHead;	// first free handle; a free entry keeps the next in its size field
        JNIEnv *env;
	JAMIGALOCK lock;
        int entityCount;
};

// The entry with a number from 0 to entryCount - 1
#define HeapEntryAt(heap, i) (&(heap)->segments[(i) >> HEAP_SEG_SHIFT][(i) & (HEAP_SEG_ENTRIES - 1)])

// A JAmiga Heap Handle
typedef void **HEAPHANDLE;

// Initializes the heap
int InitializeHeap(struct JNIInvokeInterface *vm, int minHeap, int maxHeap);

// Releases the heap from OS mem
void DestructHeap(struct JNIInvokeInterface *vm);

// Methods for allocating, deallocating and locking the heap mem

HEAPHANDLE RequestHeapMem(struct JNIInvokeInterface *vm, int size, int attributes);
HEAPHANDLE NewHeapObject(struct JNIInvokeInterface *vm, HEAPHANDLE clazz, int size, int attributes);
HEAPHANDLE FastHeapObject(struct JNIInvokeInterface *vm, HEAPHANDLE clazz, int size, int attributes);
void ReleaseHeapMem(struct JNIInvokeInterface *vm, HEAPHANDLE address);
void *FindHeapClass(struct JNIInvokeInterface *vm, char *className, void *loader);
void RegisterHeapClass(struct JNIInvokeInterface *vm, HEAPHANDLE h, void *loader);
int IsClassLoaded(const char *className);
#ifdef JAMIGA_JDK17
void ForEachClass(JNIEnv *env, void (*f)(JNIEnv *env, HEAPHANDLE clazz, void *data), void *data);
#endif
extern volatile unsigned long osMemRefused;
/* All threads, one after the other: *i starts at 0, the heap lock must be held.
   (Never go over all entries for them: a big program has 100,000 and more) */
struct VMThread *NextVMThread(struct JavaHeapDescriptor *heap, int *i);
struct VMThread *FindThreadMem(struct JNIInvokeInterface *vm, HEAPHANDLE thrObject);
HEAPHANDLE FindFreeHeapBlock(struct JNIInvokeInterface *vm, int size, int attributes);
void *GetHeapAddress(struct JNIInvokeInterface *vm, HEAPHANDLE address);
void *LockHeapMem(struct JNIInvokeInterface *vm, HEAPHANDLE address);
void UnlockHeapMem(struct JNIInvokeInterface *vm, HEAPHANDLE address);
int IsValidHeap(struct JNIInvokeInterface *vm, HEAPHANDLE address);

// Methods that request memory from the OS (NOT the heap)

void *OSAllocMemory(int size);
void OSFreeMemory(void *mem);
void OSFreeAllMemory(void);
extern int osMemEmergency;		// > 0: may use memory kept for the system
void *ClassMemAlloc(int size);
void *ClassMemAllocForbidden(int size);
char *InternUtf8(const unsigned char *text, int length);
void ClassMemFreeAll(void);

// Methods to handle tasks/threads

void StopAllTasks(struct JNIInvokeInterface *vm);
int CountAllTasks(struct JNIInvokeInterface *vm);
void WaitForAllTasks(struct JNIInvokeInterface *vm);
void WaitForUserThreads(JNIEnv *env);

// Methods that handle garbage collection

void SetGCEnvironment(JavaVM *vm, JNIEnv *env);
void CallFinalizersForExit(JNIEnv *env);
void CallFinalizersForExitVM(JavaVM *vm);
void RunGC(JNIEnv *env);
void RunVMGC(JavaVM *vm);
void IdleGC(JNIEnv *env);
void JAmiga_java_lang_ref_Reference_watch(JNIEnv *env, struct MethodFrame *frame);

// Methods that handle the class's methods and variables into numbers
int NumberEntity(JavaVM *vm, char *name, char *type);
int FindEntityID(JavaVM *vm, const char *name, const char *type);

#ifdef JA_NATIVE_PPC
/* Cleared memory at a multiple of its size, a power of two (ppc/native.c) */
void *JaAllocAligned(ULONG size);
void JaFreeAligned(void *memory, ULONG size);

/* The registers r0 to r31 of a task that does not run; returns r1, its stack
   pointer, or NULL (ppc/native.c) */
void *JaTaskRegisters(struct Task *task, unsigned long *registers);
#endif

#endif



