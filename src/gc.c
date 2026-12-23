/*
 * File:    srclib/gc.c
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
 * This file implements the memory management and garbage collection
 */

#include <string.h>
#include <proto/exec.h>
#include <proto/dos.h>

#include "config.h"

#include "jni.h"
#include "class.h"
#include "gc.h"
#include "locking.h"
#include "fastsem.h"
#include "jnienv.h"
#include "runtime.h"
#include "vmprof.h"

/**
 * This method tries to initialize the Java Heap by requesting a certain
 * amount of memory. It will try to allocate the max amount of heap
 * requested, but it will always leave 16MB of Free Memory (for the System)
 * If it cannot get the full requested 'maxHeap' number of bytes, it will
 * try to get as much as possible, but not less than 'minHeap'. In case of
 * minHeap, it will only leave 1MB free for the system (the amount of
 * memory left for the OS is decreased linear with less memory requested.)
 *
 * @param vm (struct VMInvokeInterface *) a pointer to the vm
 * @param minHeap (int) the minimum amount of bytes that must be obtained
 * @param maxHeap (int) the maximum amount of memory that will be requested
 * @return a flag indicating the success of the heap operation
 */
int InitializeHeap(struct JNIInvokeInterface *vm, int minHeap, int maxHeap) {
    // The handle table has a fixed size, because handles point into it.
    struct JavaHeapDescriptor *heap = NULL;
    int size = sizeof(struct JavaHeapDescriptor) + JAMIGA_HEAP_ENTRIES * sizeof(struct JavaHeapEntry) + 4;

    heap = OSAllocMemory(size);
    if(!heap) return JNI_ERR;

    heap->totalSize = 64*1024*1024;
    heap->remainingHeap = 64*1024*1024;
    heap->entryCount = 0;
    heap->lastEntry = 0;
    heap->usedEntries = 0;
    heap->freeHead = -1;
    heap->entryList = (struct JavaHeapEntry *)(((int)heap + sizeof(struct JavaHeapDescriptor) + 4) & ~3);

    vm->reserved0 = heap;

    InitializeLock(&vm, &(heap->lock));

    // Initialize entities
    heap->handleByID = RequestHeapMem(vm, sizeof(struct JavaEntity) * JAMIGA_INITIAL_ENTITY_SIZE, MEM_STATUS_LOCKED | MEM_STATUS_ALWAYSREACHED);
    if(!heap->handleByID) return JNI_ERR;
    heap->entitiesByID = GetHeapAddress(vm, heap->handleByID);
    heap->handleByName = RequestHeapMem(vm, sizeof(struct JavaEntity) * JAMIGA_INITIAL_ENTITY_SIZE, MEM_STATUS_LOCKED | MEM_STATUS_ALWAYSREACHED);
    if(!heap->handleByName) return JNI_ERR;
    heap->entitiesByName = GetHeapAddress(vm, heap->handleByName);
    heap->entityCount = 0;
    heap->entitySize = JAMIGA_INITIAL_ENTITY_SIZE;

    return JNI_OK;
 }

/*int InitializeHeap(struct JNIInvokeInterface *vm, int minHeap, int maxHeap) {
	// First, get total amount of free memory
	int totalMem = AvailMem(0);
	int largestBlock = AvailMem(MEMF_LARGEST);
	struct JavaHeapDescriptor *heap = NULL;
	int testHeap;

	// If not enough memory, return
	if(largestBlock < minHeap) return JNI_ERR;

	// Otherwise, if full size is available, make sure 1-16MB remains to the OS
	if((largestBlock >= maxHeap) && (totalMem - JAMIGA_LEAVE_OS_MEM_MAX >= maxHeap)) {
		heap = OSAllocMemory(maxHeap);
		if(!heap) return JNI_ERR;
		heap->totalSize = maxHeap;
	}
	else {
		if((maxHeap - minHeap) == 0) return JNI_ERR;	// Avoid div by zero
		testHeap = 1 + ((JAMIGA_LEAVE_OS_MEM_MAX - JAMIGA_LEAVE_OS_MEM_MIN) / (maxHeap - minHeap));
		if(testHeap == 0) return JNI_ERR;
		testHeap = totalMem / testHeap;
		if(testHeap <= 0) return JNI_ERR;
		if(testHeap > largestBlock) testHeap = largestBlock;
		heap = OSAllocMemory(testHeap);
		if(!heap) return JNI_ERR;
		heap->totalSize = testHeap;
	}
	if(!heap) return JNI_ERR;

	// Initialize heap descriptor
	testHeap = ((int)heap + sizeof(struct JavaHeapDescriptor) + (MEM_ALIGNMENT-1)) & ~MEM_ALIGNMENT;
	heap->remainingHeap = heap->totalSize;
	heap->entryCount = 0;
	heap->entryList = (struct JavaHeapEntry *)testHeap;
	vm->reserved0 = heap;

	// Initialize HEAP LOCK
	if(InitializeLock(&vm, &(heap->lock)) != LOCK_OK) {
		OSFreeMemory(heap);
		return JNI_ERR;
	}

	return JNI_OK;
}*/

/**
 * Removes a heap from memory again. This does NOT run any finalizers, etc.
 * It only frees the memory that the heap had used.
 *
 * @param vm (struct JNIInvokeInterface *)
 */
/* GC mark stack, see TagAsReached */
static struct JavaHeapEntry **markStack = NULL;
static int markSize = 0, markTop = 0;

/* See AddThreadEntry */
#define MAX_THREAD_ENTRIES 64
static struct JavaHeapEntry *threadEntries[MAX_THREAD_ENTRIES];
static int threadEntryCount = 0, threadsLost = 0;

/* See FreeDead */
static int deadHead = -1;		/* a dead entry keeps the next in lockCount */
static long deadBytes = 0;	/* found in the last round */

void DestructHeap(struct JNIInvokeInterface *vm) {
    struct JavaHeapDescriptor *jhd = (struct JavaHeapDescriptor *)vm->reserved0;
    int i;

    if(!jhd) return;
#if !(JA_TARGETOS == JA_CLASSIC)
    for(i=0; i<jhd->entryCount; i++) {
        if(jhd->entryList[i].address) {
            OSFreeMemory(jhd->entryList[i].address);
        }
    }
#else
    (void)i;		// OSFreeAllMemory() frees them all at once
#endif
    OSFreeMemory(jhd);
    deadHead = -1;
    deadBytes = 0;
    threadEntryCount = threadsLost = 0;
    if(markStack) OSFreeMemory(markStack);
    markStack = NULL;
    markSize = markTop = 0;
}

/*void DestructHeap(struct JNIInvokeInterface *vm) {
	OSFreeMemory(vm->reserved0);
	vm->reserved0 = NULL;
}*/

/**
 * This method allocates some of the heap's memory for a class, object, ...
 * It will actually return a pointer to the JavaHeapEntry structure, but
 * 'hides' this behind a void ** (pointer to the pointer).
 * This method will try a number of times to Find a free heap block. If not
 * successful, the garbage collector will be run until either a free block
 * is found or the number of tries has passed.
 *
 * @param vm (struct JNIInvokeInterface *)
 * @param size (int) the number of bytes required
 * @param attributes (int)
 * @return a pointer to the address (or null if error)
 */
/*
 * When to collect garbage. This used to be only when 3/4 of the handles were
 * in use, which an Amiga with 8 MB never reached: the garbage of an AWT
 * program (every mouse movement and every click leaves some) filled the
 * memory first, chip memory included, and the whole system stopped. Now the
 * heap collects after a certain number of bytes, which depends on the
 * memory that is left.
 */
#define GC_BYTES_MIN	(128L * 1024L)
#define GC_BYTES_MAX	(512L * 1024L)
#define GC_HANDLES_MIN	2048	/* new handles between two rounds */

static int inGC = 0;
static long gcBytes = 0;			/* requested since the last GC */
static long gcHandles = 0;
static long gcLimit = GC_BYTES_MAX;
static long OSFreeEstimate(void);
static void PoolFreeLocked(void *mem);
static struct SignalSemaphore memPoolSem;	/* guards the memory pool */

static int NeedGC(struct JavaHeapDescriptor *heap, int size) {
    return gcBytes + size > gcLimit ||
           (heap->usedEntries > JAMIGA_HEAP_GC_THRESHOLD && gcHandles > GC_HANDLES_MIN);
}

/*
 * The heap entries of the running threads. FindThreadMem() and others went
 * over the whole handle table (10,000 entries and more) for them. More than
 * fit into the list (threadsLost) are found that way still.
 */

static void AddThreadEntry(struct JavaHeapEntry *e) {
    if(threadEntryCount < MAX_THREAD_ENTRIES) threadEntries[threadEntryCount++] = e;
    else threadsLost = 1;
}

static void RemoveThreadEntry(struct JavaHeapEntry *e) {
    int i;
    for(i=0; i<threadEntryCount; i++) {
        if(threadEntries[i] != e) continue;
        threadEntries[i] = threadEntries[--threadEntryCount];
        return;
    }
}

/*
 * Objects that the GC found to be garbage. Freeing them all at once was the
 * longest part of a round, and every other thread waited meanwhile. Now each
 * request for heap memory frees a few of them, so the work is spread over
 * the time until the next round.
 */
#define FREE_PER_REQUEST 4
#define FREE_PER_OBJECT 2		/* (FastHeapObject; at least one, or the garbage piles up) */
static int removed = 0;			/* found so far, for JAMIGAPROF */

/* Frees up to count dead objects; the heap lock must be held */
static void FreeDead(JavaVM *vm, struct JavaHeapDescriptor *heap, int count) {
    struct JavaHeapEntry *e;

    if(deadHead < 0) return;
    SemObtain(&memPoolSem);
    while(deadHead >= 0 && count-- > 0) {
        e = &heap->entryList[deadHead];
        deadHead = e->lockCount;
        ReleaseLock(vm, &((struct ObjectInfo *)e->address)->lock);
        PoolFreeLocked(e->address);
        e->address = NULL;
        e->status = 0;
        e->lockCount = 0;
        e->size = heap->freeHead;
        heap->freeHead = e - heap->entryList;
        heap->usedEntries--;
    }
    SemRelease(&memPoolSem);
}

/* The environment of the calling task, NULL if it is no thread of the VM (yet) */
static JNIEnv *CurrentEnvironment(struct JavaHeapDescriptor *heap) {
    struct Task *task = FindTask(NULL);
    struct VMThread *thrd;
    JNIEnv *env = NULL;
    int i;

    JAmigaLock(&(heap->lock));
    for(i=0; i<threadEntryCount && !env; i++) {
        thrd = (struct VMThread *)threadEntries[i]->address;
        if(thrd && thrd->systemTask == task && thrd->env && (*(JNIEnv *)thrd->env)->reserved1 == (void *)thrd)
            env = (JNIEnv *)thrd->env;
    }
    JAmigaUnlock(&(heap->lock));
    return env;
}

HEAPHANDLE RequestHeapMem(struct JNIInvokeInterface *vm, int size, int attributes) {
    struct JavaHeapDescriptor *heap = (struct JavaHeapDescriptor *)vm->reserved0;
    void **retVal = NULL;
    int i;
    int gcDone = 0;

    if(!size) return NULL;

    // heap->env: not before the VM is complete
    if(heap->env && !inGC && NeedGC(heap, size)) {
        // (once more: this may have waited for the GC of another thread)
        JNIEnv *env = CurrentEnvironment(heap);
        if(env && NeedGC(heap, size)) RunGC(env);
    }

retry:
    JAmigaLock(&(heap->lock));
    if(deadHead >= 0) FreeDead(&vm, heap, FREE_PER_REQUEST);

    // First reuse a released handle. (Searching upwards from the lowest
    // released one went over every used handle again after each release:
    // ~400,000 cycles per println with 19,000 handles in use.)
    if(heap->freeHead >= 0) {
        i = heap->freeHead;
        heap->entryList[i].address = OSAllocMemory(size);
        if(heap->entryList[i].address) {
            heap->freeHead = heap->entryList[i].size;
            heap->entryList[i].status = attributes;
            heap->entryList[i].size = size;
            heap->entryList[i].lockCount = (attributes & MEM_STATUS_LOCKED)?1:0;
            retVal = (void **)(&(heap->entryList[i]));
            heap->usedEntries++;
        }
    }
    else if(heap->entryCount < JAMIGA_HEAP_ENTRIES) {
        heap->entryList[heap->entryCount].address = OSAllocMemory(size);
        if(heap->entryList[heap->entryCount].address) {
            heap->entryList[heap->entryCount].status = attributes;
            heap->entryList[heap->entryCount].size = size;
            heap->entryList[heap->entryCount].lockCount = (attributes & MEM_STATUS_LOCKED)?1:0;
            retVal = (void **)(&(heap->entryList[heap->entryCount]));
            heap->entryCount++;
            heap->usedEntries++;
            heap->lastEntry = heap->entryCount;
        }
    }
    if(retVal) {
        gcBytes += size;
        gcHandles++;
        if(attributes & MEM_STATUS_THREAD) AddThreadEntry((struct JavaHeapEntry *)retVal);
    }

    JAmigaUnlock(&(heap->lock));

    // Out of memory or handles: an object is freed in the second round that
    // does not reach it, one with a finalizer in the third
    if(!retVal && !gcDone && heap->env && !inGC) {
        for(i=0; i<3; i++) RunVMGC(&vm);
        JAmigaLock(&(heap->lock));
        FreeDead(&vm, heap, JAMIGA_HEAP_ENTRIES);
        JAmigaUnlock(&(heap->lock));
        gcDone = 1;
        goto retry;
    }

    return retVal;
}

/*HEAPHANDLE RequestHeapMem(struct JNIInvokeInterface *vm, int size, int attributes) {
	void **retVal = FindFreeHeapBlock(vm, size, attributes);
	int counter = JAMIGA_MAX_GC_TRIES;

	while(counter && !retVal) {
		retVal = FindFreeHeapBlock(vm, size, attributes);
		counter--;
	}

	return retVal;
}*/

/**
 * This method releases a previously requested heap element back to the
 * heap "pool". If the element has already been released, this method will
 * (usually) NOT crash :)
 *
 * @param vm (struct JNIInvokeInterface *)
 * @param address (HEAPHANDLE)
 */
void ReleaseHeapMem(struct JNIInvokeInterface *vm, HEAPHANDLE address) {
    struct JavaHeapEntry *entry = (struct JavaHeapEntry *)address;
    struct JavaHeapDescriptor *heap = (struct JavaHeapDescriptor *)vm->reserved0;
    int position;

    JAmigaLock(&(heap->lock));

    position = ((int)address - (int)heap->entryList) / sizeof(struct JavaHeapEntry);
    if(!entry->address) {
        // released twice: must not go onto the free list again
        JAmigaUnlock(&(heap->lock));
        return;
    }

    if(entry->status & MEM_STATUS_THREAD) RemoveThreadEntry(entry);
    OSFreeMemory(entry->address);
    entry->address = NULL;
    entry->lockCount = 0;
    entry->status = 0;
    // onto the list of free handles
    entry->size = heap->freeHead;
    heap->freeHead = position;
    heap->usedEntries--;

    JAmigaUnlock(&(heap->lock));
}
/*void ReleaseHeapMem(struct JNIInvokeInterface *vm, HEAPHANDLE address) {
	struct JavaHeapDescriptor *heap = (struct JavaHeapDescriptor *)vm->reserved0;
	struct JavaHeapEntry *entry = (struct JavaHeapEntry *)address;

	return;	// COME BACK !!!!

	if(((int)entry >= (int)heap) && ((int)entry < (int)heap + heap->totalSize)) {
		entry->address = NULL;
		entry->size = 0;
		entry->status = 0;
		entry->lockCount = 0;
	}
}*/

/**
 * This method searches the heap for a class definition
 *
 * @param JNIInvokeInterface *vm
 * @param className (char *) the name of the class
 * @param loader (void *) the loader of the class
 * @return the class (void *) if found, or NULL
 */
/*
 * Class lookups by name are very frequent (every FindClass), and a scan
 * goes over every heap entry, objects included: on a 68000 that was a
 * large part of the start-up time. A small cache maps a name hash to the
 * heap entry last found; a hit is checked against the entry, so a freed
 * or reused entry simply misses and falls back to the scan.
 */
#define CLASS_CACHE_SIZE 1024

struct ClassRegEntry {
	struct ClassRegEntry *next;
	struct JavaHeapEntry *entry;
};

static struct ClassRegEntry *classRegistry[CLASS_CACHE_SIZE];

static unsigned int classNameHash(const char *name) {
	unsigned int h = 0;
	while(*name) h = h * 31 + (unsigned char)*name++;
	return h & (CLASS_CACHE_SIZE - 1);
}

/**
 * Makes a class findable by FindHeapClass(). Called as soon as the class
 * name is known (loadClass, GeneratePrimitiveClass). Classes are never
 * freed, so entries stay; a reused or released heap entry is filtered out
 * on lookup.
 *
 * @param vm (struct JNIInvokeInterface *)
 * @param h (HEAPHANDLE) the class
 */
void RegisterHeapClass(struct JNIInvokeInterface *vm, HEAPHANDLE h) {
	struct JavaHeapEntry *e = (struct JavaHeapEntry *)h;
	struct ClassInfo *cls;
	struct ClassRegEntry *r;
	unsigned int hash;

	if(!e || !e->address) return;
	cls = (struct ClassInfo *)e->address;
	if(!cls->className) return;
	r = (struct ClassRegEntry *)ClassMemAlloc(sizeof(struct ClassRegEntry));
	if(!r) return;
	hash = classNameHash(cls->className);
	r->entry = e;
	Forbid();
	r->next = classRegistry[hash];
	classRegistry[hash] = r;
	Permit();
}

/*
 * Before, every miss (each class not loaded yet, i.e. every class load)
 * scanned all heap entries, objects included. Now classes are kept in a
 * hash table of their own.
 */
void *FindHeapClass(struct JNIInvokeInterface *vm, char *className, void *loader) {
	struct ClassRegEntry *r = classRegistry[classNameHash(className)];
	struct JavaHeapEntry *e;
	struct ClassInfo *cls;

	for(; r; r = r->next) {
		e = r->entry;
		if((e->status & MEM_STATUS_CLASS) && e->address) {
			cls = (struct ClassInfo *)e->address;
			if((cls->loader == loader) && cls->className && !strcmp((char *)cls->className, className)) return e;
		}
	}

	return NULL;
}

/**
 * This Method tried to find a certain THREAD entry by the thread
 * object
 *
 * @param vm (struct JNIInvokeInterface *)
 * @param thrObject (HEAPHANDLE)
 * @return a pointer to the actual address that contains the data
 */
struct VMThread *FindThreadMem(struct JNIInvokeInterface *vm, HEAPHANDLE thrObject) {
    struct JavaHeapDescriptor *heap = (struct JavaHeapDescriptor *)vm->reserved0;
    struct VMThread *thrd;
    int i;

    JAmigaLock(&(heap->lock));
    for(i=0; i<threadEntryCount; i++) {
        thrd = (struct VMThread *)threadEntries[i]->address;
        if(thrd && thrd->javaThread == thrObject) {
            JAmigaUnlock(&(heap->lock));
            return thrd;
        }
    }
    JAmigaUnlock(&(heap->lock));
    for(i=0; threadsLost && i<heap->entryCount; i++) {
        if(heap->entryList[i].status & MEM_STATUS_THREAD) {
            thrd = (struct VMThread *)heap->entryList[i].address;
            if(thrd->javaThread == thrObject) {
                return thrd;
            }
        }
    }
    return NULL;
}

/**
 * This method finds a heap block that most closely fits the requested size.
 *
 * @param vm (struct JNIInvokeInterface *)
 * @param size (int) the number of bytes required
 * @param attributes (int)
 * @return a pointer to the address or null if no free space is found
 */
/*HEAPHANDLE FindFreeHeapBlock(struct JNIInvokeInterface *vm, int size, int attributes) {
	struct JavaHeapDescriptor *heap = (struct JavaHeapDescriptor *)vm->reserved0;
	int pos=0, i;
	int minAddr=0;
	int maxAddr=(int)heap + heap->totalSize;
	int bestFitPos, bestFitDiff;
	int thePos, theDiff;

	JAmigaLock(&(heap->lock));
	// First, find a free heap handle:
	for(pos=0; pos<heap->entryCount; pos++) {
		if(heap->entryList[pos].address == NULL) break;
	}

	if(pos == heap->entryCount) heap->entryCount++;

	// Calculate lowest possible ram address
	minAddr = ((int)&(heap->entryList[heap->entryCount+1]) + (MEM_ALIGNMENT-1)) & ~MEM_ALIGNMENT;

	bestFitPos=minAddr;
	bestFitDiff=0xFFFFFFFF;

	// Try to find an appropriately sized place in the top end of the heap
	for(i=0; i<heap->entryCount; i++) {
		if((i!=pos) && (heap->entryList[i].address)) {
			thePos = ((int)heap->entryList[i].address + heap->entryList[i].size + (MEM_ALIGNMENT-1)) & ~MEM_ALIGNMENT;
			theDiff = (maxAddr - thePos) - size;
			if((size > 0) && (size < bestFitDiff)) {
				bestFitPos = thePos;
				bestFitDiff = theDiff;
			}
			maxAddr = (int)heap->entryList[i].address;
		}
	}

	// If no free block was found in between, set new block at TOP of available
	// rest!!!
	if(bestFitPos == minAddr) {
		bestFitPos = (maxAddr - size) & ~MEM_ALIGNMENT;
		if(bestFitPos < minAddr) {
			JAmigaUnlock(&(heap->lock));
			if(pos == heap->entryCount-1) heap->entryCount--;
			return NULL;
		}
	}

	// Apparently we have found the address in 'bestFitPos' now. Fill the
	// List entry with the appropriate values:
	heap->entryList[pos].size = size;
	heap->entryList[pos].status = attributes;
	heap->entryList[pos].lockCount = (attributes & MEM_STATUS_LOCKED)?1:0;
	heap->entryList[pos].address = (void *)bestFitPos;

	heap->remainingHeap -= size;

	// finally, ensure that memory area is always blanked out:
	for(i=0; i<size; ((unsigned char *)heap->entryList[pos].address)[i++]=0);

	JAmigaUnlock(&(heap->lock));

	return &(heap->entryList[pos].address);
}*/

/**
 * This method returns a pointer to the memory area that is actually
 * represented by the handle address. It does NO locking whatsoever, so the
 * memory must be requested with LOCKED attribute or be locked previously.
 *
 * @param vm (struct JNIInvokeInterface *)
 * @param address (HEAPHANDLE)
 * @return the memory address (void *)
 */
void *GetHeapAddress(struct JNIInvokeInterface *vm, HEAPHANDLE address) {
	struct JavaHeapEntry *entry = (struct JavaHeapEntry *)address;
	if(entry) return entry->address;
	return NULL;
}

/**
 * This method marks a heap block as unmovable which is required when the VM
 * accesses memory and needs to avoid the block being moved around (unlikely
 * but possible :/ )
 *
 * @param vm (struct JNIInvokeInterface *)
 * @param address (HEAPHANDLE) pointer to the heapentry structure
 * @return the actual pointer under which it was locked.
 */
extern int debug;
void *LockHeapMem(struct JNIInvokeInterface *vm, HEAPHANDLE address) {
	struct JavaHeapDescriptor *heap = (struct JavaHeapDescriptor *)vm->reserved0;
	struct JavaHeapEntry *entry = (struct JavaHeapEntry *)address;
	void *addr;

	// Objects never move and nothing reads the LOCKED state (the GC does
	// not), so this only has to wait while another task holds the heap
	// lock (e.g. a GC round). Before, it took the heap semaphore twice
	// per Lock/Unlock pair: 15,000 semaphore pairs at VM start-up, a large
	// part of the time of every synchronized block and native call.
	if(!heap->lock.semaphore.ss_Owner) return entry->address;
	JAmigaLock(&(heap->lock));
	addr = entry->address;
	JAmigaUnlock(&(heap->lock));

	return addr;
}

/**
 * This method frees up the lock of a heap entry (nothing to do, see
 * LockHeapMem)
 *
 * @param vm (struct JNIInvokeInterface *)
 * @param address (HEAPHANDLE) pointer to the heapentry structure
 */
void UnlockHeapMem(struct JNIInvokeInterface *vm, HEAPHANDLE address) {
}

/**
 * This method checks, if a supplied pointer is a valid pointer and
 * NOT NULL!
 *
 * @param vm (struct JNIInvokeInterface *)
 * @param address (HEAPHANDLE)
 * @returns if the pointer is valid (1/0)
 */
int IsValidHeap(struct JNIInvokeInterface *vm, HEAPHANDLE address) {
    struct JavaHeapDescriptor *heap = (struct JavaHeapDescriptor *)vm->reserved0;
    struct JavaHeapEntry *entry = (struct JavaHeapEntry *)address;
    int entryNum;
    int entryAddr;

    // calculate entryNum
    entryNum = ((int)address - (int)heap->entryList) / sizeof(struct JavaHeapEntry);

    // If out of bounds, then null
    if((entryNum < 0) || (entryNum > heap->entryCount)) return 0;

    // Now back-calculate the address
    entryAddr = (int)heap->entryList + entryNum * sizeof(struct JavaHeapEntry);
    if(entryAddr != (int)address) return 0;

    // When it gets here, the handle is valid, so check if it points to null
    if(!entry->address) return 0;
    return 1;
}

/* The header of a new object in cleared memory */
static __inline__ void InitObject(struct ObjectInfo *obj, HEAPHANDLE clazz, int size, int attributes) {
#ifndef LOCK_PTHREAD
	// InitSemaphore(), without the call
	struct SignalSemaphore *s = &obj->lock.semaphore;

	s->ss_Link.ln_Type = NT_SIGNALSEM;
	s->ss_WaitQueue.mlh_Head = (struct MinNode *)&s->ss_WaitQueue.mlh_Tail;
	s->ss_WaitQueue.mlh_TailPred = (struct MinNode *)&s->ss_WaitQueue.mlh_Head;
	s->ss_QueueCount = -1;
#else
	InitializeLock(NULL, &obj->lock);
#endif
	if(attributes & MEM_STATUS_ARRAY)
		obj->instanceVarStart = sizeof(struct ArrayObjectInfo);
	else {
		obj->instanceVarStart = sizeof(struct ObjectInfo);
		obj->instanceVarCount = size - sizeof(struct ObjectInfo);
	}
	obj->clazz = clazz;
}

/**
 * This method actually requests the memory from the OS. It needs to
 * be separated to support the various ways of requesting memory depending
 * on the OS.
 *
 * @param size (int)
 * @return a pointer to the requested memory (void *) or NULL if error
 */
#if !((JA_TARGETOS == JA_AMIGAOS4) || (JA_TARGETOS == JA_MACOSX) || (JA_TARGETOS == JA_LINUX))
/*
 * Classic AmigaOS: thousands of small AllocVec() calls make the system's
 * free list long and every allocation slow on a 68000. Small blocks come
 * from exec memory pools (V39+) instead. Each block has two longs in front:
 * its size, and for a block of up to SMALL_MAX bytes its chunk.
 */
static APTR memPool = NULL;		/* cleared memory */
static APTR chunkPool = NULL;		/* chunks, not cleared */
static int memPoolReady = 0;

/*
 * Blocks of up to 512 bytes (in steps of 16) are cut from chunks of 2 KB
 * and kept in free lists by size: AllocPooled() and FreePooled() cost about
 * 0.4 and 1 to 2 ms per object on a 14 MHz 68020 (AROS). A free block has
 * the next one behind its chunk. When there is too much in the lists or a
 * pool runs dry, SmallFlush() gives the chunks back that are not in use.
 * Blocks between 512 and 3968 bytes (buffers, longer strings) come from the
 * pool one by one, but wait in lists too when they are freed.
 */
#define SMALL_STEP	16
#define SMALL_MAX	512
#define SMALL_LISTS	(SMALL_MAX / SMALL_STEP)
#define SMALL_KEEP_BYTES (1024L * 1024L)
#define CHUNK_BYTES	2048

struct Chunk {
	struct Chunk *next;	/* only used by SmallFlush() */
	ULONG size;
	short count;		/* blocks */
	short unused;		/* 0, only used by SmallFlush() */
	ULONG pad;
};

static ULONG *smallFree[SMALL_LISTS];
static long smallBytes = 0;

#define MEDIUM_STEP	128
#define MEDIUM_MAX	(31 * MEDIUM_STEP)	/* below OS_LARGE */
#define MEDIUM_LIST(full) ((full) / MEDIUM_STEP - SMALL_MAX / MEDIUM_STEP - 1)
#define MEDIUM_LISTS	(MEDIUM_LIST(MEDIUM_MAX) + 1)

static ULONG *mediumFree[MEDIUM_LISTS];	/* the next one is in the second long */
static long mediumBytes = 0;
static long smallLimit = SMALL_KEEP_BYTES;

/*
 * The VM never takes the last memory: AmigaOS has no memory protection and
 * Intuition, layers and the file system stop working without any. Java gets
 * an OutOfMemoryError instead. While that is thrown (osMemEmergency), the VM
 * may take a part of the reserve.
 */
#define OS_RESERVE		(256L * 1024L)
#define OS_RESERVE_EMERGENCY	(128L * 1024L)
#define OS_CHECK_BYTES		8192

int osMemEmergency = 0;
static long osLargeUse = 0;		/* bytes of blocks above SMALL_MAX, for JAMIGAPROF */
static long osUnchecked = 0;		/* taken from the pool since the last look */

/* May the pool take this many bytes more? memPoolSem must be held.
   Blocks of at least OS_LARGE bytes are allocated from the system one by
   one, smaller ones may still fit into what the pool has. */
#define OS_LARGE		4096
struct PoolUse { long now, max; };	/* small blocks out of a pool, now and at most */
static struct PoolUse memPoolUse, chunkPoolUse;

static int OSRoomFor(struct PoolUse *use, long full) {
	if(full < OS_LARGE && use->now + full <= use->max) return 1;
	osUnchecked += full;
	if(osUnchecked < OS_CHECK_BYTES) return 1;
	if((long)AvailMem(MEMF_ANY) - full < (osMemEmergency ? OS_RESERVE_EMERGENCY : OS_RESERVE)) {
		osUnchecked = OS_CHECK_BYTES;	// look again next time
		return 0;
	}
	osUnchecked = 0;
	return 1;
}

/* Bytes handed out, for JAMIGAPROF */
static long OSMemoryInUse(void) {
	return osLargeUse + chunkPoolUse.now - smallBytes;
}

/* Memory the heap can still take, about */
static long OSFreeEstimate(void) {
	return (long)AvailMem(MEMF_ANY) - OS_RESERVE + smallBytes + mediumBytes;
}

static void *PoolTake(APTR *pool, struct PoolUse *use, ULONG flags, long full) {
	void *p;

	if(!*pool) *pool = CreatePool(flags, 32768, OS_LARGE);
	if(!*pool || !OSRoomFor(use, full)) return NULL;
	p = AllocPooled(*pool, full);
	if(p && full < OS_LARGE) {
		use->now += full;
		if(use->now > use->max) use->max = use->now;
	}
	return p;
}

/* Gives the free medium blocks back, and the chunks of which no block is in
   use; memPoolSem must be held */
static void SmallFlush(void) {
	struct Chunk *c, *empty;
	ULONG *p, **link;
	int i;

	for(i = 0; i < MEDIUM_LISTS; i++) {
		while((p = mediumFree[i]) != NULL) {
			mediumFree[i] = (ULONG *)p[1];
			memPoolUse.now -= p[0];
			FreePooled(memPool, p, p[0]);
		}
	}
	mediumBytes = 0;

	for(i = 0; i < SMALL_LISTS; i++) {
		empty = NULL;
		for(p = smallFree[i]; p; p = (ULONG *)p[2]) ((struct Chunk *)p[1])->unused++;
		for(link = &smallFree[i]; (p = *link) != NULL; ) {
			c = (struct Chunk *)p[1];
			if(c->unused == c->count) {
				c->unused = -1;
				c->next = empty;
				empty = c;
			}
			if(c->unused < 0) {
				*link = (ULONG *)p[2];
				smallBytes -= p[0];
			}
			else link = (ULONG **)&p[2];
		}
		for(p = smallFree[i]; p; p = (ULONG *)p[2]) ((struct Chunk *)p[1])->unused = 0;
		while((c = empty) != NULL) {
			empty = c->next;
			chunkPoolUse.now -= c->size;
			FreePooled(chunkPool, c, c->size);
		}
	}
	smallLimit = smallBytes + SMALL_KEEP_BYTES / 2;
	if(smallLimit < SMALL_KEEP_BYTES) smallLimit = SMALL_KEEP_BYTES;
}

/* Cuts a new chunk into free blocks; memPoolSem must be held */
static int NewChunk(int list) {
	long full = (list + 1) * SMALL_STEP;
	int n = (CHUNK_BYTES - sizeof(struct Chunk)) / full;
	struct Chunk *c = PoolTake(&chunkPool, &chunkPoolUse, MEMF_PUBLIC, sizeof(struct Chunk) + n * full);
	ULONG *p;

	if(!c) return 0;
	c->size = sizeof(struct Chunk) + n * full;
	c->count = n;
	c->unused = 0;
	smallBytes += n * full;
	for(p = (ULONG *)(c + 1); n > 0; n--) {
		p[0] = full;
		p[1] = (ULONG)c;
		p[2] = (ULONG)smallFree[list];
		smallFree[list] = p;
		p = (ULONG *)((char *)p + full);
	}
	return 1;
}

/* Clears a small block behind its two longs. full is a multiple of 16 */
static __inline__ void ClearSmall(ULONG *p, long full) {
#if (JA_TARGETOS == JA_CLASSIC)
	int n = full / SMALL_STEP - 1;

	p += 2;
	// move.l takes half the time of clr.l on a 68000
	__asm__ __volatile__(
		"	move.l	%2,(%0)+\n"
		"	move.l	%2,(%0)+\n"
		"	bra	2f\n"
		"1:	move.l	%2,(%0)+\n"
		"	move.l	%2,(%0)+\n"
		"	move.l	%2,(%0)+\n"
		"	move.l	%2,(%0)+\n"
		"2:	dbra	%1,1b\n"
		: "+&a"(p), "+&d"(n) : "d"(0) : "cc", "memory");
#else
	memset(p + 2, 0, full - 8);
#endif
}

static void *PoolAllocMemory(int size) {
	ULONG *p;
	int full = size + 8, list, i;
	if(!memPoolReady) {
		Forbid();
		if(!memPoolReady) { InitSemaphore(&memPoolSem); memPoolReady = 1; }
		Permit();
	}
	if(full <= SMALL_MAX) {
		list = (full + SMALL_STEP - 1) / SMALL_STEP - 1;
		SemObtain(&memPoolSem);
		if(!smallFree[list] && !NewChunk(list)) {
			// no room for a chunk: a larger block will do
			for(i = list + 1; i < SMALL_LISTS && !smallFree[i]; i++);
			if(i < SMALL_LISTS) list = i;
			else if(smallBytes + mediumBytes) {
				SmallFlush();
				NewChunk(list);
			}
		}
		p = smallFree[list];
		if(!p) {
			SemRelease(&memPoolSem);
			return NULL;
		}
		smallFree[list] = (ULONG *)p[2];
		smallBytes -= p[0];
		SemRelease(&memPoolSem);
		ClearSmall(p, p[0]);
	}
	else {
		list = -1;
		if(full <= MEDIUM_MAX) {
			full = (full + MEDIUM_STEP - 1) & ~(MEDIUM_STEP - 1);
			list = MEDIUM_LIST(full);
		}
		SemObtain(&memPoolSem);
		if(list >= 0 && (p = mediumFree[list]) != NULL) {
			mediumFree[list] = (ULONG *)p[1];
			mediumBytes -= full;
			osLargeUse += full;
			SemRelease(&memPoolSem);
			memset(p + 2, 0, full - 8);
			return (void *)(p + 2);
		}
		p = PoolTake(&memPool, &memPoolUse, MEMF_PUBLIC | MEMF_CLEAR, full);
		if(!p && smallBytes + mediumBytes) {
			SmallFlush();
			p = PoolTake(&memPool, &memPoolUse, MEMF_PUBLIC | MEMF_CLEAR, full);
		}
		if(p) {
			p[0] = full;
			osLargeUse += full;
		}
		SemRelease(&memPoolSem);
		if(!p) return NULL;
	}
	return (void *)(p + 2);		// keep 8 byte alignment
}

/**
 * Releases the whole memory pool at VM shutdown, so that nothing the VM
 * forgot to free is lost until the next reboot.
 */
void OSFreeAllMemory(void) {
    int i;
    if(memPool) {
        DeletePool(memPool);
        memPool = NULL;
    }
    if(chunkPool) {
        DeletePool(chunkPool);
        chunkPool = NULL;
    }
    for(i = 0; i < SMALL_LISTS; i++)
        smallFree[i] = NULL;
    smallBytes = mediumBytes = 0;
    for(i = 0; i < MEDIUM_LISTS; i++)
        mediumFree[i] = NULL;
    smallLimit = SMALL_KEEP_BYTES;
    osLargeUse = osUnchecked = 0;
    memPoolUse.now = memPoolUse.max = chunkPoolUse.now = chunkPoolUse.max = 0;
}

/* memPoolSem must be held */
static void PoolFreeLocked(void *mem) {
	ULONG *p = ((ULONG *)mem) - 2, **slot;

	if(p[0] <= SMALL_MAX) {
		slot = &smallFree[p[0] / SMALL_STEP - 1];
		p[2] = (ULONG)*slot;
		*slot = p;
		smallBytes += p[0];
		if(smallBytes >= smallLimit) SmallFlush();
	}
	else {
		osLargeUse -= p[0];
		if(p[0] <= MEDIUM_MAX && smallBytes + mediumBytes + (long)p[0] < smallLimit) {
			slot = &mediumFree[MEDIUM_LIST(p[0])];
			p[1] = (ULONG)*slot;
			*slot = p;
			mediumBytes += p[0];
			return;
		}
		if(p[0] < OS_LARGE) memPoolUse.now -= p[0];
		FreePooled(memPool, p, p[0]);
	}
}

static void PoolFreeMemory(void *mem) {
	if(!mem) return;
	SemObtain(&memPoolSem);
	PoolFreeLocked(mem);
	SemRelease(&memPoolSem);
}

/**
 * A new object or array from the lists of free blocks and handles, NULL if
 * that is not possible right now (then NewHeapObject() has to do it). Never
 * runs the GC and never waits.
 *
 * RequestHeapMem() takes two semaphores and goes through five functions for
 * every object. Here one Forbid() covers it all. The code that changes the
 * heap or the lists elsewhere holds heap->lock or memPoolSem, so nobody is
 * in the middle of that if both are free.
 *
 * @param vm (struct JNIInvokeInterface *)
 * @param clazz (HEAPHANDLE) the class of the object
 * @param size (int) its size with the header
 * @param attributes (int) MEM_STATUS_OBJECT, for arrays also MEM_STATUS_ARRAY
 * @return the object: all zero but the header (arrays: struct ObjectInfo)
 */
HEAPHANDLE FastHeapObject(struct JNIInvokeInterface *vm, HEAPHANDLE clazz, int size, int attributes) {
	struct JavaHeapDescriptor *heap = (struct JavaHeapDescriptor *)vm->reserved0;
	struct JavaHeapEntry *e;
	struct ObjectInfo *obj;
	ULONG *p, **slot;
	int full, n;

	if((unsigned int)size > SMALL_MAX - 8) return NULL;
	full = (size + 8 + SMALL_STEP - 1) & ~(SMALL_STEP - 1);

	FastForbid();
	if(heap->lock.semaphore.ss_QueueCount != -1 || memPoolSem.ss_QueueCount != -1 ||
	   inGC || NeedGC(heap, size)) goto slow;

	// As in RequestHeapMem(): free some of the garbage
	for(n = FREE_PER_OBJECT; deadHead >= 0 && n > 0; n--) {
		e = &heap->entryList[deadHead];
		obj = (struct ObjectInfo *)e->address;
		p = (ULONG *)obj - 2;
		// a large block, or somebody waited for the object
		if(p[0] > SMALL_MAX || obj->lock.taskList || smallBytes >= smallLimit) goto slow;
		slot = &smallFree[p[0] / SMALL_STEP - 1];
		p[2] = (ULONG)*slot;
		*slot = p;
		smallBytes += p[0];
		e->address = NULL;
		e->status = 0;
		e->size = heap->freeHead;
		heap->freeHead = deadHead;
		deadHead = e->lockCount;
		e->lockCount = 0;
		heap->usedEntries--;
	}

	slot = &smallFree[full / SMALL_STEP - 1];
	p = *slot;
	if(!p) goto slow;
	if(heap->freeHead >= 0) {
		e = &heap->entryList[heap->freeHead];
		heap->freeHead = e->size;
	}
	else if(heap->entryCount < JAMIGA_HEAP_ENTRIES) {
		e = &heap->entryList[heap->entryCount++];
		heap->lastEntry = heap->entryCount;
	}
	else goto slow;
	*slot = (ULONG *)p[2];
	smallBytes -= full;
	heap->usedEntries++;
	gcBytes += size;
	gcHandles++;

	ClearSmall(p, full);
	obj = (struct ObjectInfo *)(p + 2);
	InitObject(obj, clazz, size, attributes);

	e->size = size;
	e->lockCount = 0;
	e->address = obj;
	e->status = attributes;
	FastPermit();
	return (HEAPHANDLE)e;

slow:
	FastPermit();
	return NULL;
}
#else
HEAPHANDLE FastHeapObject(struct JNIInvokeInterface *vm, HEAPHANDLE clazz, int size, int attributes) {
	return NULL;
}

static void PoolFreeLocked(void *mem) {
	OSFreeMemory(mem);
}

int osMemEmergency = 0;

static long OSMemoryInUse(void) {
	return 0;
}

static long OSFreeEstimate(void) {
	return 4 * GC_BYTES_MAX;
}

void OSFreeAllMemory(void) {
}
#endif

void *OSAllocMemory(int size) {
	void *retVal = NULL;
#if JA_TARGETOS == JA_AMIGAOS4
	retVal = AllocVec(size, MEMF_PUBLIC | MEMF_CLEAR | MEMF_EXECUTABLE);
#elif (JA_TARGETOS == JA_MACOSX) || (JA_TARGETOS == JA_LINUX)
	retVal = calloc(1, size);	// cleared like MEMF_CLEAR
#else
	retVal = PoolAllocMemory(size);
#endif
	return retVal;
}

/**
 * Creates an object or an array (the caller fills in the rest of struct
 * ArrayObjectInfo). May run the GC.
 *
 * @param vm (struct JNIInvokeInterface *)
 * @param clazz (HEAPHANDLE) the class of the object
 * @param size (int) its size with the header
 * @param attributes (int) MEM_STATUS_OBJECT, for arrays also MEM_STATUS_ARRAY
 * @return the object or NULL (no memory)
 */
HEAPHANDLE NewHeapObject(struct JNIInvokeInterface *vm, HEAPHANDLE clazz, int size, int attributes) {
	HEAPHANDLE h = FastHeapObject(vm, clazz, size, attributes);

	if(h) return h;
	h = RequestHeapMem(vm, size, attributes);
	if(h) InitObject((struct ObjectInfo *)GetHeapAddress(vm, h), clazz, size, attributes);
	return h;
}

/**
 * This method frees a previously requested memory area.
 *
 * @param mem (void *) pointer to the memory (address)
 */
void OSFreeMemory(void *mem) {
#if (JA_TARGETOS == JA_MACOSX) || (JA_TARGETOS == JA_LINUX)
	free(mem);
#else
	PoolFreeMemory(mem);
#endif
}

/**
 * This method stops all "other" Java-Tasks
 */
void StopAllTasks(struct JNIInvokeInterface *vm) {
    struct JavaHeapDescriptor *heap = vm->reserved0;
    int i;
    struct VMThread *thrd;
    struct Task *current = FindTask(NULL);
    JNIEnv *env;
    jthrowable exc;
    jclass excCl;
    jmethodID method;
    int count;
    struct ObjectInfo *lock;

    JAmigaLock(&(heap->lock));

    for(i=0; i<heap->entryCount; i++) {
        if(heap->entryList[i].status & MEM_STATUS_THREAD) {
            thrd = (struct VMThread *)heap->entryList[i].address;

//            if(thrd->systemTask != current) {
#ifdef JAMIGA_DEBUG
                Printf("Need to stop task: %lx\n", (int)thrd->systemTask);
#endif
/*                env = thrd->env;
                excCl = (*env)->FindClass(env, "java/lang/Error");
                method = (*env)->GetMethodID(env, excCl, "<init>", "()V");
                exc = (*env)->NewObject(env, excCl, method);
                (*env)->Throw(env, exc);*/
                Signal(thrd->systemTask, SIGBREAKF_CTRL_E);
/*                JAmigaWaitTime(&(heap->lock), 200,0);

                if(thrd->currentLock) {
                    Printf("Thread to kill is waiting on a lock\n");
                    lock = (struct ObjectInfo *)GetHeapAddress(vm, thrd->currentLock);
                    Printf("Result of LOCK: %ld\n", JAmigaLock(&(lock->lock)));
                    Printf("Result of Notify All: %ld\n", JAmigaNotifyAll(&(lock->lock)));
                    Printf("Result of Unlock: %ld\n", JAmigaUnlock(&(lock->lock)));
                }

                count = 0;
                while((heap->entryList[i].status & MEM_STATUS_THREAD) && (count++ < 50)) Delay(5);

                if(heap->entryList[i].status & MEM_STATUS_THREAD) {
                    printf("Force quitting a process\n");
                    RemTask(thrd->systemTask);
                }*/
//            }
        }
    }

    JAmigaUnlock(&(heap->lock));

    // Okay, all tasks are signalled, now wait for them to stop whatever
    // they are doing

    WaitForAllTasks(vm);
}

/**
 * This method returns the number of currently running Tasks
 *
 * @param vm (struct JNIInvokeInterface *)
 * @return the number of tasks running in the vm
 */
int CountAllTasks(struct JNIInvokeInterface *vm) {
    struct JavaHeapDescriptor *heap = vm->reserved0;
    int i;
    int count = 0;

    for(i=0; i<heap->entryCount; i++) {
        if(heap->entryList[i].status & MEM_STATUS_THREAD) count++;
    }

    return count;
}

/**
 * This method waits, until all "other" tasks have been ended
 *
 * @param vm (struct JNIInvokeInterface *)
 */
void WaitForAllTasks(struct JNIInvokeInterface *vm) {
    struct JavaHeapDescriptor *heap = vm->reserved0;
    struct Task *current = FindTask(NULL);
    struct VMThread *thrd;
    int i, ticks = 0;

    while(CountAllTasks(vm) > 1) {
        Delay(5);
        // A thread that was busy when StopAllTasks() signalled it clears
        // CTRL-E before its next wait, so repeat the signal every second
        if(++ticks % 10 == 0) {
            JAmigaLock(&(heap->lock));
            for(i=0; i<heap->entryCount; i++) {
                if(heap->entryList[i].status & MEM_STATUS_THREAD) {
                    thrd = (struct VMThread *)heap->entryList[i].address;
                    if(thrd && thrd->systemTask && thrd->systemTask != current)
                        Signal(thrd->systemTask, SIGBREAKF_CTRL_E);
                }
            }
            JAmigaUnlock(&(heap->lock));
        }
    }
}

/**
 * Waits after main() until only daemon threads are left, as Java does:
 * an AWT program whose main() only opens a window keeps running until
 * System.exit(). Daemon threads are stopped later by StopAllTasks().
 *
 * @param env (JNIEnv *) the main thread's environment
 */
void WaitForUserThreads(JNIEnv *env) {
    JavaVM *vm = (JavaVM *)(*env)->reserved0;
    struct JavaHeapDescriptor *heap = (*vm)->reserved0;
    struct Task *current = FindTask(NULL);
    struct VMThread *thrd;
    jclass thrClass;
    jfieldID daemonField;
    jobject threads[32];
    int i, n, busy;

    thrClass = (*env)->FindClass(env, "java/lang/Thread");
    daemonField = thrClass ? (*env)->GetFieldID(env, thrClass, "daemon", "Z") : 0;
    if(!daemonField) {
        (*env)->ExceptionClear(env);
        WaitForAllTasks(*vm);
        return;
    }

    for(;;) {
        busy = 0;
        n = 0;
        JAmigaLock(&(heap->lock));
        for(i=0; i<heap->entryCount; i++) {
            if(heap->entryList[i].status & MEM_STATUS_THREAD) {
                thrd = (struct VMThread *)heap->entryList[i].address;
                if(!thrd || thrd->systemTask == current) continue;
                if(!thrd->javaThread || n >= 32) busy = 1;   // still starting
                else threads[n++] = thrd->javaThread;
            }
        }
        JAmigaUnlock(&(heap->lock));

        for(i=0; i<n && !busy; i++)
            if(!(*env)->GetBooleanField(env, threads[i], daemonField)) busy = 1;
        (*env)->ExceptionClear(env);
        if(!busy) return;
        JaCheckExitRequest();   // System.exit() in another thread
        Delay(10);
    }
}

/**
 * This method creates a JNI Environment for garbage collection
 *
 * @param vm (JavaVM *)
 * @return the environment (JNIEnv *)
 */
JNIEnv *CreateEnvironment(JavaVM *vm) {
    JNIEnv *retVal;
    HEAPHANDLE h;
    struct VMThread *thrd;

    h = RequestHeapMem(*vm, sizeof(struct JNINativeInterface), MEM_STATUS_LOCKED);
    if(!h) return NULL;
    retVal = (JNIEnv *)h;

    (*retVal)->reserved0 = (void *)vm;
    InitializeNativeInterface(vm, *retVal);

    // Inside the ENV structure, initialize thread:
    h = RequestHeapMem(*vm, sizeof(struct VMThread), MEM_STATUS_LOCKED | MEM_STATUS_ALWAYSREACHED | MEM_STATUS_DONOTLOCK | MEM_STATUS_THREAD);
    if(!h) return NULL;

    thrd = GetHeapAddress(*vm, h);
    thrd->javaThread = NULL; // COME BACK !!!! Assign the thread ID here!
    thrd->env = retVal;
    thrd->systemTask = FindTask(NULL);
    thrd->exception = NULL;
    thrd->currentFrame = NULL;
    thrd->internalStackBottom = NULL;
    thrd->jitDepth = 0;
    thrd->interrupted = JNI_FALSE;
    thrd->next = NULL;
    thrd->frameCacheCount = 0;
    thrd->exitJump = NULL;
    // finalizers are short: their frames come from the heap
    thrd->frameArea = thrd->frameFloor = thrd->frameLimit = NULL;
    thrd->frameAreaHandle = NULL;
    thrd->heapFrames = 0;

    (*retVal)->reserved1 = (void *)thrd;

    return retVal;
}

/**
 * Removes the JNI Environment again.
 *
 * @param env (JNIEnv *)
 */
void DeallocateEnvironment(JNIEnv *env) {
    JavaVM *vm = (JavaVM *)((*env)->reserved0);
    //struct VMThread *thrd = (struct VMThread *)((*env)->reserved1);

    ReleaseHeapMem(*vm, (HEAPHANDLE)env);
}

extern int debug;
static int HasFinalizer(JNIEnv *env, jclass clazz);

/**
 * This method calls all finalizers, just before the VM exits
 *
 * @param env (JNIEnv *) the environment
 */
void CallFinalizersForExit(JNIEnv *env) {
    JavaVM *vm = (JavaVM *)((*env)->reserved0);
    struct JavaHeapDescriptor *heap = (struct JavaHeapDescriptor *)((*vm)->reserved0);
    int i;
    struct ObjectInfo *objInf;
    struct ClassInfo *clInfo;
    jclass cls = (*env)->FindClass(env, "java/lang/Object");
    jmethodID method = (*env)->GetMethodID(env, cls, "finalize", "()V");

#ifdef JAMIGA_DEBUG
    Printf("In Final GC\n");
#endif
    inGC = 1;

    for (i=0; i<heap->entryCount; i++) {
        if((heap->entryList[i].status & MEM_STATUS_OBJECT) && heap->entryList[i].address) {
            objInf = (struct ObjectInfo *)heap->entryList[i].address;
            clInfo = (struct ClassInfo *)(*((void **)(objInf->clazz)));
//            debug = 1;
//            printf("Ref: %i, class: %s, env: %lx\n", i, clInfo->className, (int)(env));
            if(!objInf->isFinalized) {
                objInf->isFinalized = 1;
                // Object.finalize() does nothing: skip the Java call that
                // every object cost at exit
                if(HasFinalizer(env, (jclass)objInf->clazz)) {
                    (*env)->ExceptionClear(env);
                    (*env)->CallVoidMethod(env, (jobject)&heap->entryList[i], method);
                }
            }
        }
    }

//    DeallocateEnvironment(env);
}

void CallFinalizersForExitVM(JavaVM *vm) {
    struct JavaHeapDescriptor *heap = (struct JavaHeapDescriptor *)((*vm)->reserved0);

    CallFinalizersForExit(heap->env);
}

/**
 * This method returns, if a certain pointer (as int) IS a heap entry
 *
 * @param heap (struct JavaHeapDescriptor *)
 * @param pointer (int)
 * @returns if this a heap entry (1/0)
 */
static __inline__ int IsEntry(struct JavaHeapDescriptor *heap, unsigned long pointer) {
    unsigned long offset = pointer - (unsigned long)heap->entryList;

    // (handles are 16 bytes)
    return offset < (unsigned long)heap->entryCount * sizeof(struct JavaHeapEntry) &&
           !(offset & (sizeof(struct JavaHeapEntry) - 1));
}

int IsHeapEntry(struct JavaHeapDescriptor *heap, unsigned long pointer) {
    return IsEntry(heap, pointer);
}

/**
 * This method recursively tags an object and all related objects
 *
 * @param heap (struct JavaHeapDescriptor *)
 * @param entry (struct JavaHeapEntry *)
 */
/*
 * Marking used to recurse into every reference: a linked list of a few
 * thousand objects overflowed the 64 KB stack of a thread. Entries to
 * scan now go onto a mark stack in memory; only if that cannot grow does
 * marking recurse as before.
 */
static void ScanEntry(struct JavaHeapDescriptor *heap, struct JavaHeapEntry *entry);

static void MarkChild(struct JavaHeapDescriptor *heap, struct JavaHeapEntry *child) {
    if(child->status & MEM_STATUS_REACHED) return;
    child->status |= MEM_STATUS_REACHED;
    if(!(child->status & (MEM_STATUS_OBJECT | MEM_STATUS_CLASS | MEM_STATUS_ARRAY))) return;
    if(markTop >= markSize) {
        int newSize = markSize ? markSize * 2 : 1024;
        struct JavaHeapEntry **newStack = OSAllocMemory(newSize * sizeof(struct JavaHeapEntry *));
        if(!newStack) {
            ScanEntry(heap, child);         // no memory: recurse
            return;
        }
        if(markStack) {
            CopyMem(markStack, newStack, markTop * sizeof(struct JavaHeapEntry *));
            OSFreeMemory(markStack);
        }
        markStack = newStack;
        markSize = newSize;
    }
    markStack[markTop++] = child;
}

/* Marks the references of an entry that is already marked */
static void ScanEntry(struct JavaHeapDescriptor *heap, struct JavaHeapEntry *entry) {
    int i;
    struct ObjectInfo *objInf;
    struct ArrayObjectInfo *arrInf;
    unsigned long *instanceVars;

    if((entry->status & MEM_STATUS_OBJECT) || (entry->status & MEM_STATUS_CLASS)) {
        objInf = (struct ObjectInfo *)entry->address;
        instanceVars = (unsigned long *)((int)objInf + objInf->instanceVarStart);
        // instanceVarCount is in bytes
        for(i=0; i<(objInf->instanceVarCount + 3) / 4; i++) {
            if(IsEntry(heap, instanceVars[i]))
                MarkChild(heap, (struct JavaHeapEntry *)instanceVars[i]);
        }
    }
    if(entry->status & MEM_STATUS_ARRAY) {
        arrInf = (struct ArrayObjectInfo *)entry->address;
        if(arrInf->flags & ARRAY_TYPE_REF) {
            instanceVars = (unsigned long *)((int)arrInf + arrInf->arrayStartOffset);
            for(i=0; i<arrInf->arrayLength; i++) {
                if(instanceVars[i]) MarkChild(heap, (struct JavaHeapEntry *)instanceVars[i]);
            }
        }
    }
}

void TagAsReached(struct JavaHeapDescriptor *heap, struct JavaHeapEntry *entry) {
    if(entry->status & MEM_STATUS_REACHED) return;
    entry->status |= MEM_STATUS_REACHED;
    ScanEntry(heap, entry);
    while(markTop > 0)
        ScanEntry(heap, markStack[--markTop]);
}

/*
 * Does the class override Object.finalize()? The answer is kept in the
 * class. Only looks through the method tables: the GC must not wait for a
 * lock of the class loader, whose owner may wait for the GC.
 */
static int HasFinalizer(JNIEnv *env, jclass clazz) {
    JavaVM *vm = (JavaVM *)((*env)->reserved0);
    struct ClassInfo *clInfo = (struct ClassInfo *)GetHeapAddress(*vm, clazz);
    struct ClassInfo *c;
    int i, found = 0;

    if(!clInfo) return 0;
    if(clInfo->finalizerState) return clInfo->finalizerState == 2;
    for(c = clInfo; c && c->superClass && !found; c = (struct ClassInfo *)GetHeapAddress(*vm, c->superClass)) {
        for(i=0; i<c->methodCount && !found; i++)
            found = !strcmp((char *)c->methods[i].name, "finalize") && !strcmp((char *)c->methods[i].type, "()V");
    }
    clInfo->finalizerState = found ? 2 : 1;
    return found;
}

static int missed = 0;		/* objects a GC did not reach for the first time */
static int javaFinalized = 0;	/* calls of a finalize() method in Java */

/**
 * Marks what the C stack of a thread refers to: natives, the interpreter and
 * the JIT's code hold objects in C variables and registers. The registers of
 * a task that is not running are on its stack, too.
 */
static void MarkTaskStack(struct JavaHeapDescriptor *heap, struct VMThread *thrd) {
#if (JA_TARGETOS == JA_CLASSIC) || (JA_TARGETOS == JA_AROS)
    struct Task *task = thrd->systemTask;
    unsigned long v;
    char *p, *end;
    unsigned long regs[11];

    // the calling task: also the registers its functions keep
    __asm__ __volatile__("movem.l d2-d7/a2-a6,%0" : "=m" (regs));
    if(!task) return;
    p = (task == FindTask(NULL)) ? (char *)regs : (char *)task->tc_SPReg;
    end = (char *)task->tc_SPUpper - sizeof(unsigned long);
    if(p < (char *)task->tc_SPLower || p > end) return;
    for(p = (char *)(((unsigned long)p + 1) & ~1UL); p <= end; p += 2) {
        v = *(unsigned long *)p;
        if(IsEntry(heap, v))
            TagAsReached(heap, (struct JavaHeapEntry *)v);
    }
#endif
}

/**
 * This method runs a garbage collection round
 *
 * The other threads go on while the heap is marked, so an object may be
 * missed though it is in use (on its way from one place to another).
 * It is therefore freed only when two rounds in a row did not reach it.
 * Objects with a finalize() method are finalized in the second and freed in
 * a later round; RunFinalizers() calls the methods when the heap is unlocked
 * again, as they may need locks of other threads.
 *
 * @param vm (JavaVM *) the virtual machine
 */
static void RunGCInner(JNIEnv *env) {
    JavaVM *vm = (JavaVM *)((*env)->reserved0);
    struct JavaHeapDescriptor *heap = (struct JavaHeapDescriptor *)((*vm)->reserved0);
    int j, finalizers = 0, status, pri = 0;
    struct JavaHeapEntry *e, *end;
    struct MethodFrame *frame;
    struct ObjectInfo *objInf;
    struct ClassInfo *clInfo;
    struct VMThread *thrd;

    JAmigaLock(&(heap->lock));
    if(inGC) {
        JAmigaUnlock(&(heap->lock));
        return;
    }
    inGC = 1;
#if (JA_TARGETOS == JA_CLASSIC)
    // The other Java threads do not run meanwhile (they have the same
    // priority): they would only make the round longer and change what is
    // being marked. Input and Intuition have higher priorities and go on.
    pri = SetTaskPri(FindTask(NULL), FindTask(NULL)->tc_Node.ln_Pri + 1);
#endif
    FreeDead(vm, heap, JAMIGA_HEAP_ENTRIES);
    deadBytes = 0;
    end = &heap->entryList[heap->entryCount];

    // Remove all "REACHED" tags (classes too: otherwise the fields of a
    // Class object were only followed in the first GC)
    for(e = heap->entryList; e < end; e++) e->status &= ~MEM_STATUS_REACHED;

    // Search through all frames
    for(e = heap->entryList; e < end; e++) {
        status = e->status;
        if(!(status & (MEM_STATUS_FRAME | MEM_STATUS_ALWAYSREACHED | MEM_STATUS_FINALIZE | MEM_STATUS_THREAD | MEM_STATUS_CLASS))) continue;
        if(status & MEM_STATUS_FRAME) {
            frame = (struct MethodFrame *)e->address;

            // Now follow all objects in the frame
            for(j=0; j<frame->localSize; j++) {
                if(IsEntry(heap, frame->locals[j]))
                    TagAsReached(heap, (struct JavaHeapEntry *)frame->locals[j]);
            }
            for(j=0; j<frame->stackSize; j++) {
                if(IsEntry(heap, frame->stack[j]))
                    TagAsReached(heap, (struct JavaHeapEntry *)frame->stack[j]);
            }
        }
        // Objects that always stay (interned strings) keep what they refer to
        // and so do those that wait for their finalizer
        if((status & (MEM_STATUS_ALWAYSREACHED | MEM_STATUS_OBJECT)) == (MEM_STATUS_ALWAYSREACHED | MEM_STATUS_OBJECT) ||
           (status & MEM_STATUS_FINALIZE))
            TagAsReached(heap, e);
        if(status & MEM_STATUS_THREAD) {
            thrd = (struct VMThread *)e->address;
            if(IsEntry(heap, (unsigned long)thrd->javaThread)) {
                TagAsReached(heap, (struct JavaHeapEntry *)thrd->javaThread);
            }
            if(IsEntry(heap, (unsigned long)thrd->exception))
                TagAsReached(heap, (struct JavaHeapEntry *)thrd->exception);
            MarkTaskStack(heap, thrd);
            // Its frame area up to the end of the current frame. All longs
            // in there, not frame by frame: the thread may be anywhere in a
            // call or return, and in native code the arguments of a call
            // are the locals of the callee. Other values than references
            // (frame headers) are no heap entries.
            if(thrd->frameArea) {
                unsigned long *p = (unsigned long *)thrd->frameArea;
                frame = thrd->currentFrame;
                while((char *)p < (frame ? frame->end : thrd->frameFloor)) {
                    if(IsEntry(heap, *p)) TagAsReached(heap, (struct JavaHeapEntry *)*p);
                    p++;
                }
            }
        }
        if(status & MEM_STATUS_CLASS) {
            clInfo = (struct ClassInfo *)e->address;
            TagAsReached(heap, e);

            // Static variables for this class
            for(j=0; j<clInfo->classVarCount; j++) {
                if(IsEntry(heap, clInfo->classVars[j].value.i)) {
                    TagAsReached(heap, (struct JavaHeapEntry *)clInfo->classVars[j].value.i);
                }
            }
        }
    }

    if(vmProfOn) VmProfSwitch(PROF_GCSWEEP);
    // Objects missed for the second time that have a finalizer: they and all
    // they refer to stay until it has run
#define GC_IS_DEAD(status) (((status) & (MEM_STATUS_OBJECT | MEM_STATUS_REACHED | MEM_STATUS_UNREACHED | \
                        MEM_STATUS_ALWAYSREACHED | MEM_STATUS_CLASS)) == (MEM_STATUS_OBJECT | MEM_STATUS_UNREACHED))
    for(e = heap->entryList; e < end; e++) {
        if(!GC_IS_DEAD(e->status)) continue;
        objInf = (struct ObjectInfo *)e->address;
        if(!objInf->isFinalized && HasFinalizer(env, (jclass)objInf->clazz)) {
            e->status |= MEM_STATUS_FINALIZE;
            finalizers++;
        }
    }
    for(e = heap->entryList; finalizers && e < end; e++) {
        if((e->status & (MEM_STATUS_FINALIZE | MEM_STATUS_REACHED)) == MEM_STATUS_FINALIZE)
            TagAsReached(heap, e);
    }

    // Now all objects that aren't reached go onto the list of dead ones:
    for(e = heap->entryList; e < end; e++) {
        status = e->status;
        if((status & (MEM_STATUS_OBJECT | MEM_STATUS_ALWAYSREACHED | MEM_STATUS_CLASS)) != MEM_STATUS_OBJECT) continue;
        // (keeps UNREACHED: freed in the next round unless in use again)
        if(status & MEM_STATUS_FINALIZE) continue;
        if(status & MEM_STATUS_REACHED) {
            e->status = status & ~MEM_STATUS_UNREACHED;
            continue;
        }
        objInf = (struct ObjectInfo *)e->address;
        // no class yet: another thread is just creating it
        if(!objInf || !objInf->clazz) continue;
        if(!(status & MEM_STATUS_UNREACHED)) {
            e->status = status | MEM_STATUS_UNREACHED;
            missed++;
            continue;
        }
        e->status = MEM_STATUS_DEAD;
        e->lockCount = deadHead;
        deadHead = e - heap->entryList;
        deadBytes += e->size;
        removed++;
    }

    // The next round: a dead object stays for two rounds, so three times the
    // limit must fit into the free memory
    gcBytes = 0;
    gcHandles = 0;
    gcLimit = (OSFreeEstimate() + deadBytes) / 4;
    if(gcLimit < GC_BYTES_MIN) gcLimit = GC_BYTES_MIN;
    if(gcLimit > GC_BYTES_MAX) gcLimit = GC_BYTES_MAX;

    inGC = 0;
#if (JA_TARGETOS == JA_CLASSIC)
    SetTaskPri(FindTask(NULL), pri);
#endif
    JAmigaUnlock(&(heap->lock));
    if(vmProfOn) Printf("GC: %ld entries, %ld used, %ld missed (%ld by finalize()), %ld garbage so far, %ld KB garbage, %ld KB in use\n", (LONG)heap->entryCount, (LONG)heap->usedEntries, (LONG)missed, (LONG)javaFinalized, (LONG)removed, (LONG)(deadBytes / 1024), (LONG)(OSMemoryInUse() / 1024));
}

/**
 * Called when a thread is about to wait: if no other task wants the CPU and
 * a good part of the bytes until the next round is used up, this is the
 * moment for it. An AWT program collects its garbage between two clicks
 * then, not in the middle of one.
 *
 * @param env (JNIEnv *) the environment of the thread
 */
void IdleGC(JNIEnv *env) {
#if (JA_TARGETOS == JA_CLASSIC)
    struct Node *ready;

    if(gcBytes < gcLimit / 2 || inGC) return;
    // (a task at the lowest priorities only uses up idle time)
    ready = SysBase->TaskReady.lh_Head;
    if(ready->ln_Succ && ready->ln_Pri > -20) return;
    RunGC(env);
#endif
}

/**
 * Runs the Garbage Collection from the VM perspective (i.e. if Memory
 * is requested but low
 *
 * @param vm (JavaVM *)
 */

void RunVMGC(JavaVM *vm) {
    // The finalizers run in the calling thread, so with its environment
    // (they ran on the main thread's frames before, whatever thread it was)
    JNIEnv *env = CurrentEnvironment((struct JavaHeapDescriptor *)((*vm)->reserved0));

    if(env) RunGC(env);
}

/**
 * Sets the garbage collector's default GC Environment (not nice,
 * but should work !!!
 *
 * @param vm (JavaVM *) the virtual machine
 * @param env (JNIEnv *) the environment
 */
void SetGCEnvironment(JavaVM *vm, JNIEnv *env) {
    struct JavaHeapDescriptor *heap = (struct JavaHeapDescriptor *)((*vm)->reserved0);

    heap->env = env;
}

/**
 * This method returns a new integer number for an entity (name/type)
 *
 * @param vm (JavaVM *) the virtual machine
 * @param name (char *) the entity's name
 * @param type (char *) the entity's type
 * @return the entitiy ID
 */
/*
 * Entities (name + type of fields and methods) used to be kept in an array
 * sorted by name; adding one moved and compared every larger entry, which
 * made strcmp() the top item of the start-up profile. Now a hash table.
 */
#define ENTITY_HASH_SIZE 4096

struct EntityHashEntry {
    struct EntityHashEntry *next;
    char *name;
    char *type;
    int id;
    unsigned int hash;      // full hash: compared before the strings
};

static struct EntityHashEntry *entityHash[ENTITY_HASH_SIZE];

static unsigned int entityHashOf(const char *name, const char *type) {
    unsigned int h = 0;
    while(*name) h = h * 31 + (unsigned char)*name++;
    h = h * 31 + ':';
    while(*type) h = h * 31 + (unsigned char)*type++;
    return h;
}

/**
 * Returns the ID of an entity that is already numbered, or -1 (unlike
 * NumberEntity it never adds one, so name and type may be temporary)
 */
int FindEntityID(JavaVM *vm, const char *name, const char *type) {
    struct JavaHeapDescriptor *heap = (struct JavaHeapDescriptor *)((*vm)->reserved0);
    struct EntityHashEntry *e;
    unsigned int hash;
    int id = -1;

    if(!name || !type) return -1;
    hash = entityHashOf(name, type);
    // Entries are only ever added at the head of a chain (under Forbid()),
    // so a lookup needs no semaphore: Forbid() costs far less on AROS
    Forbid();
    for(e = entityHash[hash & (ENTITY_HASH_SIZE - 1)]; e; e = e->next) {
        if(e->hash == hash && !strcmp(name, e->name) && !strcmp(type, e->type)) {
            id = e->id;
            break;
        }
    }
    Permit();
    return id;
}

int NumberEntity(JavaVM *vm, char *name, char *type) {
    struct JavaHeapDescriptor *heap = (struct JavaHeapDescriptor *)((*vm)->reserved0);
    struct EntityHashEntry *e = NULL;   // arena memory: an unused entry is simply left over
    unsigned int hash;
    int id;

    if(!name || !type) {
        Printf("Name or type is null: name: %lx, type: %lx\n", (int)name, (int)type);
        return -1;
    }

    hash = entityHashOf(name, type);

    // Look up and insert under Forbid() instead of the heap semaphore
    // (about 2,000 semaphore pairs at start-up). The memory for a new
    // entry is taken outside: ClassMemAlloc() may have to wait for the
    // memory pool, which would break the Forbid().
    for(;;) {
        struct EntityHashEntry *f;
        Forbid();
        for(f = entityHash[hash & (ENTITY_HASH_SIZE - 1)]; f; f = f->next) {
            if(f->hash == hash && !strcmp(name, f->name) && !strcmp(type, f->type)) {
                Permit();
                return f->id;
            }
        }
        if(!e) e = (struct EntityHashEntry *)ClassMemAllocForbidden(sizeof(struct EntityHashEntry));
        if(e) {
            id = heap->entityCount++;
            e->name = name;
            e->type = type;
            e->id = id;
            e->hash = hash;
            e->next = entityHash[hash & (ENTITY_HASH_SIZE - 1)];
            entityHash[hash & (ENTITY_HASH_SIZE - 1)] = e;
            Permit();
            return id;
        }
        Permit();
        e = (struct EntityHashEntry *)ClassMemAlloc(sizeof(struct EntityHashEntry));
        if(!e) return -1;
    }
}

/*
 * Class metadata (constant pool entries, method tables, byte code) lives
 * as long as the VM, so it does not need a heap handle per item. Loading
 * the AWT classes used ~40000 of the 65536 handles that way. It is now
 * taken from a simple bump allocator in 32 KB chunks and freed when the
 * VM is destroyed.
 */
struct ClassMemChunk {
    struct ClassMemChunk *next;
    int size;
    int used;
};

#define CLASSMEM_CHUNK 32768
#define CLASSMEM_LARGE (CLASSMEM_CHUNK / 4)

static struct ClassMemChunk *classMem = NULL;

/**
 * Allocates cleared memory for class metadata. Never freed singly.
 *
 * @param size (int) the size in bytes
 * @return a pointer to the memory (void *) or NULL
 */
void *ClassMemAlloc(int size) {
    struct ClassMemChunk *c;
    void *p;
    int csize;

    size = (size + 3) & ~3;
    if(size <= 0) size = 4;

    Forbid();
    c = classMem;
    if(size >= CLASSMEM_LARGE || !c || c->used + size > c->size) {
        Permit();
        csize = (size >= CLASSMEM_LARGE) ? size : CLASSMEM_CHUNK - (int)sizeof(struct ClassMemChunk);
        c = (struct ClassMemChunk *)OSAllocMemory(sizeof(struct ClassMemChunk) + csize);
        if(!c) return NULL;     // cleared by OSAllocMemory (MEMF_CLEAR)
        c->size = csize;
        c->used = 0;
        Forbid();
        if(size >= CLASSMEM_LARGE && classMem) {
            // keep the current chunk in front for small allocations
            c->next = classMem->next;
            classMem->next = c;
        }
        else {
            c->next = classMem;
            classMem = c;
        }
    }
    p = (char *)(c + 1) + c->used;
    c->used += size;
    Permit();
    return p;
}

/*
 * The same for callers that hold Forbid(): only takes memory from the
 * current chunk and returns NULL when a new chunk would be needed (the
 * caller then Permit()s and uses ClassMemAlloc()).
 */
void *ClassMemAllocForbidden(int size) {
    struct ClassMemChunk *c = classMem;
    void *p;

    size = (size + 3) & ~3;
    if(size <= 0) size = 4;
    if(size >= CLASSMEM_LARGE || !c || c->used + size > c->size) return NULL;
    p = (char *)(c + 1) + c->used;
    c->used += size;
    return p;
}

/**
 * Frees all class metadata (when the VM is destroyed)
 */
void ClassMemFreeAll(void) {
    struct ClassMemChunk *c, *next;

    Forbid();
    c = classMem;
    classMem = NULL;
    // the hash tables point into class memory
    memset(classRegistry, 0, sizeof(classRegistry));
    memset(entityHash, 0, sizeof(entityHash));
    Permit();
    while(c) {
        next = c->next;
        OSFreeMemory(c);
        c = next;
    }
}

/*
 * Calls the finalize() methods of the objects that the GC found. Only one
 * thread does this at a time; MEM_STATUS_FINALIZE protects an object until
 * its method has returned.
 */
static int inFinalizers = 0;

static void RunFinalizers(JNIEnv *env) {
    JavaVM *vm = (JavaVM *)((*env)->reserved0);
    struct JavaHeapDescriptor *heap = (struct JavaHeapDescriptor *)((*vm)->reserved0);
    jmethodID method = 0;
    int i;

    Forbid();
    if(inFinalizers) {
        Permit();
        return;
    }
    inFinalizers = 1;
    Permit();

    for(i=0; i<heap->entryCount; i++) {
        struct JavaHeapEntry *e = &heap->entryList[i];
        if(!(e->status & MEM_STATUS_FINALIZE)) continue;
        if(!method) method = (*env)->GetMethodID(env, (*env)->FindClass(env, "java/lang/Object"), "finalize", "()V");
        ((struct ObjectInfo *)e->address)->isFinalized = 1;
        if(method) (*env)->CallVoidMethod(env, (jobject)e, method);
        (*env)->ExceptionClear(env);
        javaFinalized++;
        e->status &= ~MEM_STATUS_FINALIZE;
    }
    inFinalizers = 0;
}

void RunGC(JNIEnv *env) {
	struct VMThread *thrd = (struct VMThread *)(*env)->reserved1;
	HEAPHANDLE exception = thrd->exception;

	PROF_ENTER(PROF_GC, profSave);
	RunGCInner(env);
	if(vmProfOn) VmProfSwitch(PROF_GCFINAL);
	// not in the middle of throwing an exception: the next round does it
	if(!exception) RunFinalizers(env);
	PROF_LEAVE(profSave);
}

/**
 * JAMIGAPROF=methods: prints the 40 most called methods
 */
void VmProfReportMethods(void *javaVM) {
    struct JNIInvokeInterface *vm = (struct JNIInvokeInterface *)javaVM;
    struct JavaHeapDescriptor *heap = (struct JavaHeapDescriptor *)vm->reserved0;
    struct MethodInfo *top[40];
    struct ClassInfo *top_cl[40];
    int n = 0, i, j, k;
    if(!(vmProfMethods || vmProfNatives) || !heap) return;
    for(i = 0; i < heap->entryCount; i++) {
        struct ClassInfo *cl;
        if(!(heap->entryList[i].status & MEM_STATUS_CLASS) || !heap->entryList[i].address) continue;
        cl = (struct ClassInfo *)heap->entryList[i].address;
        for(j = 0; j < cl->methodCount; j++) {
            struct MethodInfo *m = &cl->methods[j];
            unsigned long key = vmProfNatives ? m->profTime : m->profCalls;
            if(!m->profCalls) continue;
            if(n == 40 && key <= (vmProfNatives ? top[39]->profTime : top[39]->profCalls)) continue;
            k = (n < 40) ? n++ : 39;
            while(k > 0 && (vmProfNatives ? top[k-1]->profTime : top[k-1]->profCalls) < key) { top[k] = top[k-1]; top_cl[k] = top_cl[k-1]; k--; }
            top[k] = m; top_cl[k] = cl;
        }
    }
    if(vmProfNatives) {
        Printf("Native methods by time (ms, calls; wall time, all tasks):\n");
        for(i = 0; i < n; i++)
            Printf("  %6ld %6ld  %s.%s%s\n", (LONG)VmProfMs(top[i]->profTime), (LONG)top[i]->profCalls, (LONG)top_cl[i]->className, (LONG)top[i]->name, (LONG)top[i]->type);
        return;
    }
    Printf("Most called methods:\n");
    for(i = 0; i < n; i++)
        Printf("  %8ld  %s.%s%s\n", (LONG)top[i]->profCalls, (LONG)top_cl[i]->className, (LONG)top[i]->name, (LONG)top[i]->type);
}
