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

#define JAMIGA_LEAVE_OS_MEM_MAX		(16 * 1024 * 1024)
#define JAMIGA_LEAVE_OS_MEM_MIN		(1024 * 1024)
#define JAMIGA_MAX_GC_TRIES	5

#define JAMIGA_INITIAL_ENTITY_SIZE      2048

// Number of heap handles (one per object, class, string, ...). Each costs
// 16 bytes up front, so 65536 handles take 1 MB. The original value was
// 1000000 (16 MB), too much for a classic Amiga. Override with -D.
#ifndef JAMIGA_HEAP_ENTRIES
#define JAMIGA_HEAP_ENTRIES             65536
#endif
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

#define MEM_ALIGNMENT	4		// Make sure, addresses are aligned on 4 bytes

// This structure defines an entry in the heap. This is a chained list of
// heap entries

struct JavaHeapEntry {
	void *address;
	int status;
	int size;
	int lockCount;		// (of a dead object: the next one, see FreeDead)
};

// This structure represents an entity in a java class, e.g. a method
// or variable name.

struct JavaEntity {
    int id;
    char *name;
    char *type;
};


// This structure contains the Main Heap descriptor. It is placed at the
// Beginning of the heap, the heap pointer actually points to this structure

struct JavaHeapDescriptor {
	int totalSize;
	int remainingHeap;
	struct JavaHeapEntry *entryList;
	int entryCount;
        int lastEntry;
        int usedEntries;
        int freeHead;       // first free handle (-1: none); a free entry keeps the next in its size field
        JNIEnv *env;
	JAMIGALOCK lock;
        struct JavaEntity *entitiesByID;
        void **handleByID;
        struct JavaEntity *entitiesByName;
        void **handleByName;
        int entityCount;
        int entitySize;
};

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
void RegisterHeapClass(struct JNIInvokeInterface *vm, HEAPHANDLE h);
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

// Methods that handle the class's methods and variables into numbers
int NumberEntity(JavaVM *vm, char *name, char *type);
int FindEntityID(JavaVM *vm, const char *name, const char *type);

#endif



