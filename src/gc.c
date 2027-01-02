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

#include <stdio.h>
#include <string.h>
#include <proto/exec.h>
#include <proto/dos.h>

#include "config.h"

#include "jni.h"
#include "class.h"
#include "gc.h"
#include "jit.h"
#include "locking.h"
#include "monitor.h"
#include "fastsem.h"
#include "jnienv.h"
#include "runtime.h"
#include "vmprof.h"
#include "ctrlc.h"
#include "threads.h"

#ifdef JAMIGA_JIT
#define JIT_CACHE_USED jitCacheUsed
#else
#define JIT_CACHE_USED 0
#endif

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
    struct JavaHeapDescriptor *heap = NULL;
    int size = sizeof(struct JavaHeapDescriptor);

    heap = OSAllocMemory(size);
    if(!heap) return JNI_ERR;

    heap->totalSize = 64*1024*1024;
    heap->remainingHeap = 64*1024*1024;
    vm->reserved0 = heap;

    InitializeLock(&vm, &(heap->lock));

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

/*
 * The VM never takes the last memory: AmigaOS has no memory protection and
 * Intuition, layers and the file system stop working without any. Java gets
 * an OutOfMemoryError instead. While that is thrown (osMemEmergency), the VM
 * may take a part of the reserve.
 */
#define OS_RESERVE		(256L * 1024L)
#define OS_RESERVE_EMERGENCY	(128L * 1024L)
#define OS_CHECK_BYTES		8192

/* See AddThreadEntry */
#define MAX_THREAD_ENTRIES 64
static struct JavaHeapEntry *threadEntries[MAX_THREAD_ENTRIES];
static int threadEntryCount = 0, threadsLost = 0;

/* Changes the status of an entry in one instruction (gcc may take several,
   and a GC of another thread between them would be undone) */
#if (JA_TARGETOS == JA_CLASSIC)
#define StatusOn(e, bits) __asm__ __volatile__("or.l %1,%0" : "+m" ((e)->status) : "d" (bits) : "cc")
#define StatusOff(e, bits) __asm__ __volatile__("and.l %1,%0" : "+m" ((e)->status) : "d" (~(bits)) : "cc")
#elif defined(JA_NATIVE_PPC)
#define StatusOn(e, bits) __sync_fetch_and_or(&(e)->status, (bits))
#define StatusOff(e, bits) __sync_fetch_and_and(&(e)->status, ~(bits))
#else
#define StatusOn(e, bits) ((e)->status |= (bits))
#define StatusOff(e, bits) ((e)->status &= ~(bits))
#endif

/* All entries e that have been in use, segment by segment (no break inside) */
#define FOR_ALL_ENTRIES(heap, seg, e, end) \
    for(seg = 0; (seg << HEAP_SEG_SHIFT) < (heap)->entryCount; seg++) \
        for(e = (heap)->segments[seg], \
            end = e + ((heap)->entryCount - (seg << HEAP_SEG_SHIFT) < HEAP_SEG_ENTRIES ? \
                       (heap)->entryCount - (seg << HEAP_SEG_SHIFT) : HEAP_SEG_ENTRIES); e < end; e++)

/* Is this value a handle? (Segments lie at a multiple of their size) */
static __inline__ int IsEntry(struct JavaHeapDescriptor *heap, unsigned long pointer) {
    struct JavaHeapEntry **map, *segment;

    if(!pointer || (pointer & (sizeof(struct JavaHeapEntry) - 1))) return 0;
    map = heap->segmentMap[HEAP_MAP_RANGE(pointer)];
    if(!map) return 0;
    segment = map[HEAP_MAP_SLOT(pointer)];
    return segment && ((pointer ^ (unsigned long)segment) & ~(HEAP_SEG_BYTES - 1L)) == 0;
}

/*
 * Allocates cleared memory for a segment at a multiple of its size. AllocMem()
 * cannot do that: finds twice the size and takes the aligned part of it. If
 * that fails, it keeps all of it: *memory is what has to be freed then.
 */
static struct JavaHeapEntry *AllocSegment(void **memory) {
    char *p, *aligned = NULL;

    *memory = NULL;
#ifdef JA_AMIGA
    if((long)AvailMem(MEMF_ANY) - HEAP_SEG_BYTES < OS_RESERVE_EMERGENCY) return NULL;
#endif
#if defined(JA_NATIVE_PPC)
    (void)p;
    return JaAllocAligned(HEAP_SEG_BYTES);
#elif defined(JA_AMIGA)
    Forbid();
    p = AllocMem(2 * HEAP_SEG_BYTES, MEMF_PUBLIC);
    if(p) {
        aligned = (char *)(((unsigned long)p + HEAP_SEG_BYTES - 1) & ~(HEAP_SEG_BYTES - 1L));
        FreeMem(p, 2 * HEAP_SEG_BYTES);
        aligned = AllocAbs(HEAP_SEG_BYTES, aligned);
    }
    Permit();
    if(aligned) memset(aligned, 0, HEAP_SEG_BYTES);
#endif
    if(!aligned) {
        p = *memory = OSAllocMemory(2 * HEAP_SEG_BYTES);
        if(p) aligned = (char *)(((unsigned long)p + HEAP_SEG_BYTES - 1) & ~(HEAP_SEG_BYTES - 1L));
    }
    return (struct JavaHeapEntry *)aligned;
}

static void FreeSegment(struct JavaHeapEntry *segment, void *memory) {
    if(memory) OSFreeMemory(memory);
#if defined(JA_NATIVE_PPC)
    else JaFreeAligned(segment, HEAP_SEG_BYTES);
#elif defined(JA_AMIGA)
    else FreeMem(segment, HEAP_SEG_BYTES);
#endif
}

/*
 * One more segment of handles; the heap lock must be held.
 */
static int GrowHandles(struct JavaHeapDescriptor *heap) {
    struct JavaHeapEntry *segment, ***map;
    void *memory;
    int number = heap->entryLimit >> HEAP_SEG_SHIFT;

    if(number >= HEAP_SEGMENTS) return 0;
    segment = AllocSegment(&memory);
    if(!segment) return 0;
    map = &heap->segmentMap[HEAP_MAP_RANGE(segment)];
    if(!*map) *map = OSAllocMemory(HEAP_MAP_SIZE * sizeof(struct JavaHeapEntry *));
    if(!*map) {
        FreeSegment(segment, memory);
        return 0;
    }
    (*map)[HEAP_MAP_SLOT(segment)] = segment;
    heap->segments[number] = segment;
    heap->segmentMemory[number] = memory;
    heap->entryLimit += HEAP_SEG_ENTRIES;
    return 1;
}

/* A free handle, NULL if there is none; the heap lock must be held */
static struct JavaHeapEntry *TakeEntry(struct JavaHeapDescriptor *heap) {
    struct JavaHeapEntry *e = heap->freeHead;

    if(e) heap->freeHead = (struct JavaHeapEntry *)e->size;
    else {
        if(heap->entryCount >= heap->entryLimit && !GrowHandles(heap)) return NULL;
        e = HeapEntryAt(heap, heap->entryCount);
        heap->entryCount++;
    }
    heap->usedEntries++;
    return e;
}

/* Puts a handle (without address) on the list of free ones; the heap lock must be held */
static void ReturnEntry(struct JavaHeapDescriptor *heap, struct JavaHeapEntry *e) {
    e->size = (int)heap->freeHead;
    heap->freeHead = e;
    heap->usedEntries--;
}

/* See FreeDead */
static struct JavaHeapEntry *deadHead = NULL;		/* a dead entry keeps the next in size */
static long deadBytes = 0;	/* found in the last round */

void DestructHeap(struct JNIInvokeInterface *vm) {
    struct JavaHeapDescriptor *jhd = (struct JavaHeapDescriptor *)vm->reserved0;
    int i;

    if(!jhd) return;
#ifndef JA_AMIGA
    // (Amiga: OSFreeAllMemory() frees them all at once)
    for(i=0; i<jhd->entryCount; i++) {
        if(HeapEntryAt(jhd, i)->address) {
            OSFreeMemory(HeapEntryAt(jhd, i)->address);
        }
    }
#endif
    for(i=0; i<HEAP_SEGMENTS && jhd->segments[i]; i++) FreeSegment(jhd->segments[i], jhd->segmentMemory[i]);
#ifndef JA_AMIGA
    for(i=0; i<256; i++) if(jhd->segmentMap[i]) OSFreeMemory(jhd->segmentMap[i]);
#endif
    OSFreeMemory(jhd);
    deadHead = NULL;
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
/* A big program on an Amiga with much memory: a round takes as long as there
   are objects, so it comes only after as many new bytes as are in use */
#ifdef JAMIGA_JDK17
#define GC_BYTES_BIG	(64L * 1024L * 1024L)
#else
#define GC_BYTES_BIG	(32L * 1024L * 1024L)
#endif
/* What an object counts besides its own size: 24 bytes for the handle and
   the block, the rest because a round looks at every handle. Otherwise a
   round came only after 40,000 small objects and took long */
#define GC_OBJECT_COST	48
#define GC_HANDLES_MIN	2048	/* new handles between two rounds */

static int inGC = 0;
static int softClear = 0;	/* out of memory: SoftReferences keep nothing */
static long gcBytes = 0;			/* requested since the last GC */
static long gcHandles = 0;
static long gcLimit = GC_BYTES_MAX;
static long OSFreeEstimate(void);
static void PoolFreeLocked(void *mem);
static struct SignalSemaphore memPoolSem;	/* guards the memory pool */

static int NeedGC(struct JavaHeapDescriptor *heap, int size) {
    return gcBytes + size + GC_OBJECT_COST > gcLimit ||
           (heap->usedEntries > JAMIGA_HEAP_GC_THRESHOLD && gcHandles > GC_HANDLES_MIN &&
            // (if most of them stay in use, a round every 2048 objects left
            // no time for the program: NetBeans 29 did not go on for minutes)
            gcHandles > (JAMIGA_HEAP_ENTRIES - heap->usedEntries) / 4);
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

/*
 * The heap entries of the threads, one after the other; *i starts at 0. The
 * heap lock must be held. (A big program has 100,000 entries and more: the
 * main task, which looks five times a second whether all threads have ended,
 * took most of the processor time with going over all of them.)
 */
static struct JavaHeapEntry *NextThread(struct JavaHeapDescriptor *heap, int *i) {
    struct JavaHeapEntry *e;

    if(!threadsLost) return *i < threadEntryCount ? threadEntries[(*i)++] : NULL;
    while(*i < heap->entryCount) {
        e = HeapEntryAt(heap, *i);
        (*i)++;
        if(e->status & MEM_STATUS_THREAD) return e;
    }
    return NULL;
}

/* The same for others: the next thread, or NULL */
struct VMThread *NextVMThread(struct JavaHeapDescriptor *heap, int *i) {
    struct JavaHeapEntry *e;

    while((e = NextThread(heap, i)) != NULL)
        if(e->address) return (struct VMThread *)e->address;
    return NULL;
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
static long classMemUsed = 0;		/* bytes for classes, for JAMIGAPROF */
static int removed = 0;			/* found so far, for JAMIGAPROF */

/* Frees up to count dead objects; the heap lock must be held */
static void FreeDead(JavaVM *vm, struct JavaHeapDescriptor *heap, int count) {
    struct JavaHeapEntry *e;

    if(!deadHead) return;
    SemObtain(&memPoolSem);
    while(deadHead && count-- > 0) {
        e = deadHead;
        deadHead = (struct JavaHeapEntry *)e->size;
        if(e->lockWord) FreeMonitor(vm, e);
        PoolFreeLocked(e->address);
        e->address = NULL;
        e->status = 0;
        e->size = (int)heap->freeHead;
        heap->freeHead = e;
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
    struct JavaHeapEntry *e;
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
    if(deadHead) FreeDead(&vm, heap, FREE_PER_REQUEST);

    if((e = TakeEntry(heap)) != NULL) {
        e->address = OSAllocMemory(size);
        if(e->address) {
            e->status = attributes;
            e->size = size;
            e->lockWord = 0;
            retVal = (void **)e;
        }
        else ReturnEntry(heap, e);
    }
    if(retVal) {
        gcBytes += size + GC_OBJECT_COST;
        gcHandles++;
        if(attributes & MEM_STATUS_THREAD) AddThreadEntry((struct JavaHeapEntry *)retVal);
    }

    JAmigaUnlock(&(heap->lock));

    // Out of memory or handles: an object is freed in the second round that
    // does not reach it, one with a finalizer in the third
    if(!retVal && !gcDone && heap->env && !inGC) {
        softClear = 1;
        for(i=0; i<3; i++) RunVMGC(&vm);
        softClear = 0;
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

    JAmigaLock(&(heap->lock));

    if(!entry->address) {
        // released twice: must not go onto the free list again
        JAmigaUnlock(&(heap->lock));
        return;
    }

    if(entry->status & MEM_STATUS_THREAD) RemoveThreadEntry(entry);
    OSFreeMemory(entry->address);
    entry->address = NULL;
    if(entry->lockWord) FreeMonitor(&vm, entry);
    entry->status = 0;
    ReturnEntry(heap, entry);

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
#ifdef JAMIGA_JDK17
/* This and the tables below for 20,000 classes (NetBeans 29) */
#define CLASS_CACHE_SIZE 8192
#else
#define CLASS_CACHE_SIZE 1024
#endif

struct ClassRegEntry {
	struct ClassRegEntry *next;
	struct JavaHeapEntry *entry;
	void *loader;	/* that has defined the class, or got it from another one */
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
 * @param loader (void *) the class loader that finds this class under its
 *               name. A class can be registered for several: once for the one
 *               that defined it, and for those that ask that one.
 */
void RegisterHeapClass(struct JNIInvokeInterface *vm, HEAPHANDLE h, void *loader) {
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
	r->loader = loader;
	FastForbid();
	r->next = classRegistry[hash];
	classRegistry[hash] = r;
	FastPermit();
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
		if(r->loader != loader) continue;
		e = r->entry;
		if((e->status & MEM_STATUS_CLASS) && e->address) {
			cls = (struct ClassInfo *)e->address;
			if(cls->className && !strcmp((char *)cls->className, className)) return e;
		}
	}

	return NULL;
}

#ifdef JAMIGA_JDK17
/* Calls f for all classes; one that several class loaders know more than once */
void ForEachClass(JNIEnv *env, void (*f)(JNIEnv *env, HEAPHANDLE clazz, void *data), void *data) {
	struct ClassRegEntry *r;
	unsigned int i;

	for(i=0; i<sizeof(classRegistry) / sizeof(classRegistry[0]); i++)
		for(r = classRegistry[i]; r; r = r->next)
			if((r->entry->status & MEM_STATUS_CLASS) && r->entry->address) f(env, (HEAPHANDLE)r->entry, data);
}
#endif

/* Is there a class of this name, from any class loader? */
int IsClassLoaded(const char *className) {
	struct ClassRegEntry *r = classRegistry[classNameHash(className)];

	for(; r; r = r->next) {
		if((r->entry->status & MEM_STATUS_CLASS) && r->entry->address &&
		   !strcmp((char *)((struct ClassInfo *)r->entry->address)->className, className)) return 1;
	}
	return 0;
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
        if(HeapEntryAt(heap, i)->status & MEM_STATUS_THREAD) {
            thrd = (struct VMThread *)HeapEntryAt(heap, i)->address;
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
		if(HeapEntryAt(heap, pos)->address == NULL) break;
	}

	if(pos == heap->entryCount) heap->entryCount++;

	// Calculate lowest possible ram address
	minAddr = ((int)&(heap->entryList[heap->entryCount+1]) + (MEM_ALIGNMENT-1)) & ~MEM_ALIGNMENT;

	bestFitPos=minAddr;
	bestFitDiff=0xFFFFFFFF;

	// Try to find an appropriately sized place in the top end of the heap
	for(i=0; i<heap->entryCount; i++) {
		if((i!=pos) && (HeapEntryAt(heap, i)->address)) {
			thePos = ((int)HeapEntryAt(heap, i)->address + heap->entryList[i].size + (MEM_ALIGNMENT-1)) & ~MEM_ALIGNMENT;
			theDiff = (maxAddr - thePos) - size;
			if((size > 0) && (size < bestFitDiff)) {
				bestFitPos = thePos;
				bestFitDiff = theDiff;
			}
			maxAddr = (int)HeapEntryAt(heap, i)->address;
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
	HeapEntryAt(heap, pos)->size = size;
	HeapEntryAt(heap, pos)->status = attributes;
	HeapEntryAt(heap, pos)->address = (void *)bestFitPos;

	heap->remainingHeap -= size;

	// finally, ensure that memory area is always blanked out:
	for(i=0; i<size; ((unsigned char *)HeapEntryAt(heap, pos)->address)[i++]=0);

	JAmigaUnlock(&(heap->lock));

	return &(HeapEntryAt(heap, pos)->address);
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

    // It is valid, if it is a handle and does not point to null
    return IsEntry(heap, (unsigned long)address) && entry->address;
}

/**
 * This method actually requests the memory from the OS. It needs to
 * be separated to support the various ways of requesting memory depending
 * on the OS.
 *
 * @param size (int)
 * @return a pointer to the requested memory (void *) or NULL if error
 */
#if !((JA_TARGETOS == JA_MACOSX) || (JA_TARGETOS == JA_LINUX))
/*
 * Classic AmigaOS: thousands of small AllocVec() calls make the system's
 * free list long and every allocation slow on a 68000. Small blocks come
 * from exec memory pools (V39+) instead. Each block has two longs in front:
 * its size, and for a block of up to BLOCK_MAX bytes its chunk.
 */
static APTR memPool = NULL;		/* cleared memory */
static APTR chunkPool = NULL;		/* chunks, not cleared */
static int memPoolReady = 0;

/*
 * Blocks of up to 512 bytes (in steps of 8) and up to 3968 bytes (in steps
 * of 128) are cut from chunks and kept in free lists by size: AllocPooled()
 * and FreePooled() cost about 0.4 and 1 to 2 ms per object on a 14 MHz 68020
 * (AROS). The first chunks of a size are small, each new one is twice as
 * large up to a limit. A free block has the next one behind its chunk. When
 * there is too much in the lists or a pool runs dry, FlushChunks() gives
 * the chunks back that are not in use.
 */
#define SMALL_STEP	8
#define SMALL_MAX	512
#define SMALL_LISTS	(SMALL_MAX / SMALL_STEP)
#define MEDIUM_STEP	128
#define BLOCK_MAX	(31 * MEDIUM_STEP)	/* below OS_LARGE */
#define BLOCK_LISTS	(SMALL_LISTS + (BLOCK_MAX - SMALL_MAX) / MEDIUM_STEP)
#define BLOCK_LIST(full) ((full) <= SMALL_MAX ? ((full) + SMALL_STEP - 1) / SMALL_STEP - 1 : \
			  SMALL_LISTS + ((full) - SMALL_MAX + MEDIUM_STEP - 1) / MEDIUM_STEP - 1)
#define BLOCK_SIZE(list) ((list) < SMALL_LISTS ? ((list) + 1) * SMALL_STEP : \
			  SMALL_MAX + ((list) - SMALL_LISTS + 1) * MEDIUM_STEP)
#define KEEP_BYTES	(1024L * 1024L)
#define CHUNK_FIRST	512
#define CHUNK_SMALL	2048
#define CHUNK_MEDIUM	8192

struct Chunk {
	struct Chunk *next;	/* only used by FlushChunks() */
	ULONG size;
	short count;		/* blocks */
	short unused;		/* 0, only used by FlushChunks() */
	ULONG pad;
};

static ULONG *freeBlocks[BLOCK_LISTS];
static unsigned char nextCount[BLOCK_LISTS];	/* blocks of the next chunk, 0: none yet */
static long freeBytes = 0;			/* in the lists */
static long chunkBytes = 0;
static long keepLimit = KEEP_BYTES;

int osMemEmergency = 0;
volatile unsigned long osMemRefused = 0;	/* how often there was not enough memory */
static long osLargeUse = 0;		/* bytes of blocks above BLOCK_MAX, for JAMIGAPROF */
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
		osMemRefused++;
		return 0;
	}
	osUnchecked = 0;
	return 1;
}

/* Bytes handed out, for JAMIGAPROF */
static long OSMemoryInUse(void) {
	return osLargeUse + chunkBytes - freeBytes;
}

/* Memory the heap can still take, about */
static long OSFreeEstimate(void) {
	return (long)AvailMem(MEMF_ANY) - OS_RESERVE + freeBytes;
}

static void *PoolTake(APTR *pool, struct PoolUse *use, ULONG flags, long full) {
	void *p;

	if(!*pool) *pool = CreatePool(flags, 32768 - 128, OS_LARGE);
	if(!*pool || !OSRoomFor(use, full)) return NULL;
	p = AllocPooled(*pool, full);
	if(p && full < OS_LARGE) {
		use->now += full;
		if(use->now > use->max) use->max = use->now;
	}
	return p;
}

/* Gives the chunks back of which no block is in use; memPoolSem must be held */
static void FlushChunks(void) {
	struct Chunk *c, *empty;
	ULONG *p, **link;
	int i;

	for(i = 0; i < BLOCK_LISTS; i++) {
		empty = NULL;
		for(p = freeBlocks[i]; p; p = (ULONG *)p[2]) ((struct Chunk *)p[1])->unused++;
		for(link = &freeBlocks[i]; (p = *link) != NULL; ) {
			c = (struct Chunk *)p[1];
			if(c->unused == c->count) {
				c->unused = -1;
				c->next = empty;
				empty = c;
			}
			if(c->unused < 0) {
				*link = (ULONG *)p[2];
				freeBytes -= p[0];
			}
			else link = (ULONG **)&p[2];
		}
		for(p = freeBlocks[i]; p; p = (ULONG *)p[2]) ((struct Chunk *)p[1])->unused = 0;
		while((c = empty) != NULL) {
			empty = c->next;
			chunkBytes -= c->size;
			if(c->size < OS_LARGE) chunkPoolUse.now -= c->size;
			FreePooled(chunkPool, c, c->size);
		}
		nextCount[i] = 0;
	}
	keepLimit = freeBytes + KEEP_BYTES / 2;
#ifdef JAMIGA_JDK17
	// It looks at every free block. After a round in a big program, 60 MB
	// come back: not after each half of a megabyte
	if(chunkBytes / 8 > KEEP_BYTES / 2) keepLimit = freeBytes + chunkBytes / 8;
#endif
	if(keepLimit < KEEP_BYTES) keepLimit = KEEP_BYTES;
}

/* Cuts a new chunk into free blocks; memPoolSem must be held */
static int NewChunk(int list) {
	long full = BLOCK_SIZE(list), size;
	int n = nextCount[list], max = ((full <= SMALL_MAX ? CHUNK_SMALL : CHUNK_MEDIUM) - sizeof(struct Chunk)) / full;
	struct Chunk *c;
	ULONG *p;

	if(!n) n = (CHUNK_FIRST - sizeof(struct Chunk)) / full;
	if(!n) n = 1;
	if(n > max) n = max;
	size = sizeof(struct Chunk) + n * full;
	c = PoolTake(&chunkPool, &chunkPoolUse, MEMF_PUBLIC, size);
	if(!c && n > 1) {
		n = 1;
		size = sizeof(struct Chunk) + full;
		c = PoolTake(&chunkPool, &chunkPoolUse, MEMF_PUBLIC, size);
	}
	if(!c) return 0;
	nextCount[list] = n * 2;	// (n is at most 127)
	c->size = size;
	c->count = n;
	c->unused = 0;
	chunkBytes += size;
	freeBytes += n * full;
	for(p = (ULONG *)(c + 1); n > 0; n--) {
		p[0] = full;
		p[1] = (ULONG)c;
		p[2] = (ULONG)freeBlocks[list];
		freeBlocks[list] = p;
		p = (ULONG *)((char *)p + full);
	}
	return 1;
}

/* Clears a small block behind its two longs. full is a multiple of 8, 16 or more */
static __inline__ void ClearSmall(ULONG *p, long full) {
#if (JA_TARGETOS == JA_CLASSIC)
	int n = full / 8 - 1;

	p += 2;
	// move.l takes half the time of clr.l on a 68000
	__asm__ __volatile__(
		"	lsr.w	#1,%1\n"
		"	bcc	2f\n"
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
	if(full <= BLOCK_MAX) {
		list = BLOCK_LIST(full);
		SemObtain(&memPoolSem);
		if(!freeBlocks[list] && !NewChunk(list)) {
			// no room for a chunk: a larger block will do
			for(i = list + 1; i < BLOCK_LISTS && !freeBlocks[i]; i++);
			if(i < BLOCK_LISTS) list = i;
			else if(freeBytes) {
				FlushChunks();
				NewChunk(list);
			}
		}
		p = freeBlocks[list];
		if(!p) {
			SemRelease(&memPoolSem);
			return NULL;
		}
		freeBlocks[list] = (ULONG *)p[2];
		freeBytes -= p[0];
		SemRelease(&memPoolSem);
		if(p[0] <= SMALL_MAX) ClearSmall(p, p[0]);
		else memset(p + 2, 0, p[0] - 8);
	}
	else {
		SemObtain(&memPoolSem);
		p = PoolTake(&memPool, &memPoolUse, MEMF_PUBLIC | MEMF_CLEAR, full);
		if(!p && freeBytes) {
			FlushChunks();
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
#ifdef JAMIGA_JIT
    JitFreeCode();
#endif
    if(memPool) {
        DeletePool(memPool);
        memPool = NULL;
    }
    if(chunkPool) {
        DeletePool(chunkPool);
        chunkPool = NULL;
    }
    for(i = 0; i < BLOCK_LISTS; i++) {
        freeBlocks[i] = NULL;
        nextCount[i] = 0;
    }
    freeBytes = chunkBytes = 0;
    keepLimit = KEEP_BYTES;
    osLargeUse = osUnchecked = 0;
    memPoolUse.now = memPoolUse.max = chunkPoolUse.now = chunkPoolUse.max = 0;
#ifdef JAMIGA_NATIVE_H
    JaFreeBlocks();
#endif
}

/* memPoolSem must be held */
static void PoolFreeLocked(void *mem) {
	ULONG *p = ((ULONG *)mem) - 2, **slot;

	if(p[0] <= BLOCK_MAX) {
		slot = &freeBlocks[BLOCK_LIST(p[0])];
		p[2] = (ULONG)*slot;
		*slot = p;
		freeBytes += p[0];
		if(freeBytes >= keepLimit) FlushChunks();
	}
	else {
		osLargeUse -= p[0];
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
	for(n = FREE_PER_OBJECT; deadHead && n > 0; n--) {
		e = deadHead;
		p = (ULONG *)e->address - 2;
		// a very large block, or it has a semaphore
		if(p[0] > BLOCK_MAX || e->lockWord || freeBytes >= keepLimit) goto slow;
		slot = &freeBlocks[BLOCK_LIST(p[0])];
		p[2] = (ULONG)*slot;
		*slot = p;
		freeBytes += p[0];
		deadHead = (struct JavaHeapEntry *)e->size;
		e->address = NULL;
		e->status = 0;
		e->size = (int)heap->freeHead;
		heap->freeHead = e;
		heap->usedEntries--;
	}

	slot = &freeBlocks[full / SMALL_STEP - 1];
	p = *slot;
	if(!p) goto slow;
	if(heap->freeHead) {
		e = heap->freeHead;
		heap->freeHead = (struct JavaHeapEntry *)e->size;
	}
	else if(heap->entryCount < heap->entryLimit) {
		e = HeapEntryAt(heap, heap->entryCount);
		heap->entryCount++;
	}
	else goto slow;
	*slot = (ULONG *)p[2];
	freeBytes -= full;
	heap->usedEntries++;
	gcBytes += size + GC_OBJECT_COST;
	gcHandles++;

	ClearSmall(p, full);
	obj = (struct ObjectInfo *)(p + 2);
	obj->clazz = clazz;

	e->size = size;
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
volatile unsigned long osMemRefused = 0;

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
#if (JA_TARGETOS == JA_MACOSX) || (JA_TARGETOS == JA_LINUX)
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
	if(h) ((struct ObjectInfo *)GetHeapAddress(vm, h))->clazz = clazz;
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

    jamigaEnding = 1;
    JAmigaLock(&(heap->lock));

    for(i=0; i<heap->entryCount; i++) {
        if(HeapEntryAt(heap, i)->status & MEM_STATUS_THREAD) {
            thrd = (struct VMThread *)HeapEntryAt(heap, i)->address;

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
                while((HeapEntryAt(heap, i)->status & MEM_STATUS_THREAD) && (count++ < 50)) Delay(5);

                if(HeapEntryAt(heap, i)->status & MEM_STATUS_THREAD) {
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
    int i = 0;
    int count = 0;

    JAmigaLock(&(heap->lock));
    while(NextThread(heap, &i)) count++;
    JAmigaUnlock(&(heap->lock));

    return count;
}

/**
 * Shows which threads do not end, and where they are
 */
static void ShowWaitingThreads(struct JNIInvokeInterface *vm) {
    struct JavaHeapDescriptor *heap = vm->reserved0;
    struct JavaHeapEntry *e;
    struct VMThread *thrd;
    struct MethodFrame *frame;
    struct ClassInfo *cl;
    int i, n;

    JAmigaLock(&(heap->lock));
    for(i=0; (e = NextThread(heap, &i)); ) {
        thrd = (struct VMThread *)e->address;
        if(!thrd || !thrd->systemTask || thrd->systemTask == FindTask(NULL)) continue;
        fprintf(stderr, "java: waiting for the end of the thread %s\n", thrd->systemTask->tc_Node.ln_Name);
        for(n=0, frame = thrd->currentFrame; n<12 && frame && frame->runningMethod; n++, frame = frame->caller) {
            cl = (struct ClassInfo *)GetHeapAddress(vm, frame->runningMethod->clazz);
            fprintf(stderr, "   at %s.%s (pc %d)\n", cl ? (char *)cl->className : "?", frame->runningMethod->name, frame->pc);
        }
    }
    JAmigaUnlock(&(heap->lock));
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
    struct JavaHeapEntry *e;
    int i, count, last = 0, ticks = 0, busy = 0;

    while((count = CountAllTasks(vm)) > 1) {
        Delay(5);
        // A thread that was busy when StopAllTasks() signalled it clears
        // CTRL-E before its next wait, so repeat the signal every second
        // Threads that go on after an InterruptedException (java.util.Timer)
        // do not end by themselves: their next wait does it, see JaEndThread()
        ticks++;
        if(ticks == 3) jamigaStopping = 1;
        // Those that never wait are ended in their loop, if nothing has
        // happened for a second. What an ended thread or main has locked
        // is free for the others
        busy = (count == last) ? busy + 1 : 0;
        if(busy == 100) ShowWaitingThreads(vm);
        last = count;
        if(busy >= 10 && busy % 5 == 0) JaEndBusyThreads((JavaVM *)&vm->reserved1);
        if(ticks > 3 && ticks % 5 == 0) JaFreeLocks((JavaVM *)&vm->reserved1, 1);
        if(ticks % 10 == 0 || ticks == 3) {
            JAmigaLock(&(heap->lock));
            for(i=0; (e = NextThread(heap, &i)); ) {
                thrd = (struct VMThread *)e->address;
                if(thrd && thrd->systemTask && thrd->systemTask != current)
                    Signal(thrd->systemTask, SIGBREAKF_CTRL_E);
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
    struct JavaHeapEntry *e;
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
        for(i=0; (e = NextThread(heap, &i)); ) {
            thrd = (struct VMThread *)e->address;
            if(!thrd || thrd->systemTask == current) continue;
            if(!thrd->javaThread || n >= 32) busy = 1;   // still starting
            else threads[n++] = thrd->javaThread;
        }
        JAmigaUnlock(&(heap->lock));

        for(i=0; i<n && !busy; i++)
            if(!(*env)->GetBooleanField(env, threads[i], daemonField)) busy = 1;
        (*env)->ExceptionClear(env);
        // System.exit() in another thread (which may have been the last one)
        JaCheckExitRequest();
        if(!busy) return;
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
    JaInitThread(thrd);
    thrd->javaThread = NULL; // COME BACK !!!! Assign the thread ID here!
    thrd->env = retVal;
    thrd->systemTask = FindTask(NULL);
    thrd->exception = NULL;
    thrd->currentFrame = NULL;
    SetThreadStack(thrd);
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
        if((HeapEntryAt(heap, i)->status & MEM_STATUS_OBJECT) && HeapEntryAt(heap, i)->address) {
            objInf = (struct ObjectInfo *)HeapEntryAt(heap, i)->address;
            clInfo = (struct ClassInfo *)(*((void **)(objInf->clazz)));
//            debug = 1;
//            printf("Ref: %i, class: %s, env: %lx\n", i, clInfo->className, (int)(env));
            if(!(HeapEntryAt(heap, i)->status & MEM_STATUS_FINALIZED)) {
                HeapEntryAt(heap, i)->status |= MEM_STATUS_FINALIZED;
                // Object.finalize() does nothing: skip the Java call that
                // every object cost at exit
                if(HasFinalizer(env, (jclass)objInf->clazz)) {
                    (*env)->ExceptionClear(env);
                    (*env)->CallVoidMethod(env, (jobject)HeapEntryAt(heap, i), method);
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

/*
 * java.lang.ref: the GC does not follow the field "referent" of a Reference
 * (see ScanEntry), but puts each one that it reaches onto a list. What only
 * a Reference has is found from there:
 *
 * An object may be gone for the program only when two rounds have missed it,
 * see RunGCInner(). Until then get() can still give it to the program, so all
 * it refers to has to stay (MEM_STATUS_WEAKLY); this is what makes it
 * different from other missed objects. In the second round the References
 * lose it (ReferentGone), in one go with the decision that it is garbage: no
 * other Java thread runs between the two.
 */
static int refReferent = 0, refAge, refNext, refQueue;	/* longs from the start of a Reference */
static struct JavaHeapEntry *foundRefs = NULL;		/* through their field gcNext */
static int softLimit = 0;	/* rounds without a get() that a SoftReference keeps its object */
static int waiting = 0;		/* there are objects for RunFinalizers() */
static int cleared = 0;		/* for JAMIGAPROF */

#define REF_PHANTOM		-2	/* as in Reference.java */
#ifdef JAMIGA_JDK17
#define REF_WEAK		-1
#endif
/* With this much free memory SoftReferences keep everything. With less, it
   is one round of the GC for every 64 KB */
#define SOFT_ALL_FREE		(2048L * 1024L)
#define SOFT_ROUND_SHIFT	16
#ifdef JAMIGA_JDK17
/* A big program with Java 17 gives up what nobody has asked for in the last
   rounds, more of them with more free memory. NetBeans 29 puts a compiler
   with all it knows behind SoftReferences after each change in the editor:
   40 MB each time, and every round of the GC took longer */
#define SOFT_BIG_USED		(64L * 1024L * 1024L)
#define SOFT_BIG_ROUNDS(available) (4 + ((available) >> 26))
#endif

#define REF_FIELD(e, field) (((unsigned long *)(e)->address)[field])

#ifdef JAMIGA_JDK17
/*
 * The same with the Reference of OpenJDK, which knows nothing of us: its class
 * says what it is, and its field "discovered" is the one for our lists. Those
 * that have lost their object form such a list, too, which the thread
 * "Reference Handler" takes (waitForReferencePendingList()); without an
 * object, a Reference is scanned like any other object, so this list stays.
 * The clock of SoftReference counts the rounds of the GC.
 */
enum { KIND_UNKNOWN, KIND_NONE, KIND_SOFT, KIND_WEAK, KIND_PHANTOM };
static struct JavaHeapEntry *pending = NULL;
static struct Task *pendingTask = NULL;		/* waits for them */
static jlong *softClock = NULL;

int Java17FindReferences(JNIEnv *env) {
    jclass clazz = (*env)->FindClass(env, "java/lang/ref/Reference"), soft = (*env)->FindClass(env, "java/lang/ref/SoftReference");
    struct ClassInfo *cl;
    int i;

    if(!clazz || !soft) return 0;
    cl = *(struct ClassInfo **)soft;
    for(i = 0; i < cl->classVarCount; i++) if(!strcmp(cl->classVars[i].name, "clock")) softClock = &cl->classVars[i].value.j;
    refAge = (int)(*env)->GetFieldID(env, soft, "timestamp", "J") / 4 + 1;
    refNext = (int)(*env)->GetFieldID(env, clazz, "discovered", "Ljava/lang/ref/Reference;") / 4;
    refReferent = (int)(*env)->GetFieldID(env, clazz, "referent", "Ljava/lang/Object;") / 4;
    return softClock != NULL;
}

static int ReferenceKind(struct JavaHeapEntry *e) {
    struct ObjectInfo *object = (struct ObjectInfo *)e->address;
    struct ClassInfo *cl, *c;
    int kind = KIND_NONE;

    if(!object || !object->clazz || !refReferent) return KIND_NONE;
    cl = *(struct ClassInfo **)object->clazz;
    if(cl->referenceKind) return cl->referenceKind;
    for(c = cl; c && c->className; c = c->superClass ? *(struct ClassInfo **)c->superClass : NULL) {
        if(c->loader || strncmp((char *)c->className, "java/lang/ref/", 14)) continue;
        if(!strcmp((char *)c->className + 14, "SoftReference")) kind = KIND_SOFT;
        else if(!strcmp((char *)c->className + 14, "WeakReference")) kind = KIND_WEAK;
        else if(!strcmp((char *)c->className + 14, "PhantomReference")) kind = KIND_PHANTOM;
    }
    return cl->referenceKind = kind;
}

/* (without an object it is one like all others) */
#define IS_REFERENCE(e) (((e)->status & (MEM_STATUS_OBJECT | MEM_STATUS_CLASS | MEM_STATUS_ARRAY)) == MEM_STATUS_OBJECT && \
                        ReferenceKind(e) > KIND_NONE && REF_FIELD(e, refReferent))

static int AgeOf(struct JavaHeapEntry *ref) {
    int kind = ReferenceKind(ref);
    if(kind != KIND_SOFT) return kind == KIND_WEAK ? REF_WEAK : REF_PHANTOM;
    return ((int)*softClock - (int)REF_FIELD(ref, refAge)) & 0x7fffffff;
}

/* Memory outside of the heap, which a Cleaner frees one day: counts, too */
void Java17CountBytes(JNIEnv *env, long size) {
    struct JavaHeapDescriptor *heap = (struct JavaHeapDescriptor *)((*(JavaVM *)(*env)->reserved0)->reserved0);

    Forbid();
    gcBytes += size;
    Permit();
    if(NeedGC(heap, 0)) RunGC(env);
}

int Java17HasPending(void) { return pending != NULL; }

HEAPHANDLE Java17TakePending(void) {
    struct JavaHeapEntry *list;
    Forbid();
    list = pending;
    pending = NULL;
    Permit();
    return (HEAPHANDLE)list;
}

/* Waits for a signal (the caller looks whether there are any) */
void Java17WaitForPending(void) {
    Forbid();
    pendingTask = FindTask(NULL);
    // (Wait() ends the Forbid() while it waits)
    if(!pending) Wait(SIGBREAKF_CTRL_E);
    Permit();
}
#else
#define IS_REFERENCE(e) ((e)->status & MEM_STATUS_REFERENCE)
#endif

/**
 * The GC knows this Reference from now on
 *
 * Class:   java.lang.ref.Reference
 * Method:  watch
 * Type:    (Ljava/lang/ref/Reference;)V
 * STATICMETHOD
 *
 * @param env (JNIEnv *) the environment
 * @param frame (struct MethodFrame *)
 */
void JAmiga_java_lang_ref_Reference_watch(JNIEnv *env, struct MethodFrame *frame) {
    struct JavaHeapEntry *e = (struct JavaHeapEntry *)frame->locals[0];

    if(!refReferent) {
        jclass clazz = (*env)->FindClass(env, "java/lang/ref/Reference");

        refAge = (int)(*env)->GetFieldID(env, clazz, "age", "I") / 4;
        refNext = (int)(*env)->GetFieldID(env, clazz, "gcNext", "I") / 4;
        refQueue = (int)(*env)->GetFieldID(env, clazz, "queue", "Ljava/lang/ref/ReferenceQueue;") / 4;
        refReferent = (int)(*env)->GetFieldID(env, clazz, "referent", "Ljava/lang/Object;") / 4;
    }
    StatusOn(e, MEM_STATUS_REFERENCE);
}

#ifdef JAMIGA_JDK17
/* The same for an object whose class knows where its references are */
static __inline__ void ScanWords(struct JavaHeapDescriptor *heap, unsigned long *words, unsigned long bits) {
    for(; bits; bits >>= 1, words++) {
        if((bits & 1) && IsEntry(heap, *words)) MarkChild(heap, (struct JavaHeapEntry *)*words);
    }
}

static void ScanObject(struct JavaHeapDescriptor *heap, unsigned long *words, struct ClassInfo *cl) {
    int i, more = ((cl->instanceVarEnd - (int)sizeof(struct ObjectInfo)) / 4 + 31) / 32 - 1;

    ScanWords(heap, words, cl->refWords);
    for(i = 0; i < more; i++) ScanWords(heap, words + 32 * (i + 1), cl->refMore[i]);
}
#endif

/* Marks the references of an entry that is already marked */
static void ScanEntry(struct JavaHeapDescriptor *heap, struct JavaHeapEntry *entry) {
    int i, n;
    struct ArrayObjectInfo *arrInf;
    unsigned long *instanceVars;

    if((entry->status & MEM_STATUS_OBJECT) || (entry->status & MEM_STATUS_CLASS)) {
        instanceVars = (unsigned long *)((struct ObjectInfo *)entry->address + 1);
        if(entry->status & MEM_STATUS_CLASS) n = CLASS_JAVA_FIELDS;
        else if(entry->status & MEM_STATUS_ARRAY) n = 0;
        else n = (entry->size - sizeof(struct ObjectInfo)) / 4;
#ifdef JAMIGA_JDK17
        if(IS_REFERENCE(entry)) {
#else
        if((entry->status & MEM_STATUS_REFERENCE) && !(entry->status & MEM_STATUS_CLASS)) {
#endif
            // The first fields are those of Reference: only the queue and
            // the next one there are followed
            REF_FIELD(entry, refNext) = (unsigned long)foundRefs;
            foundRefs = entry;
#ifdef JAMIGA_JDK17
            struct ClassInfo *cl = *(struct ClassInfo **)((struct ObjectInfo *)entry->address)->clazz;
            int known = cl->refKnown ? 32 : 0;
#endif
            for(i=0; i<n; i++) {
#ifdef JAMIGA_JDK17
                if(i < known && !(cl->refWords >> i & 1)) continue;
#endif
                if(i + 1 != refReferent && i + 1 != refNext && IsEntry(heap, instanceVars[i]))
                    MarkChild(heap, (struct JavaHeapEntry *)instanceVars[i]);
            }
            n = 0;
        }
#ifdef JAMIGA_JDK17
        if(n > 0 && !(entry->status & MEM_STATUS_CLASS) && ((struct ObjectInfo *)entry->address)->clazz) {
            struct ClassInfo *cl = *(struct ClassInfo **)((struct ObjectInfo *)entry->address)->clazz;

            if(cl->refKnown) {
                ScanObject(heap, instanceVars, cl);
                n = 0;
            }
        }
#endif
        for(i=0; i<n; i++) {
            if(IsEntry(heap, instanceVars[i]))
                MarkChild(heap, (struct JavaHeapEntry *)instanceVars[i]);
        }
    }
    if(entry->status & MEM_STATUS_ARRAY) {
        arrInf = (struct ArrayObjectInfo *)entry->address;
        if(arrInf->object.clazz && (ARRAY_FLAGS(arrInf) & ARRAY_TYPE_REF)) {
            instanceVars = (unsigned long *)((int)arrInf + sizeof(struct ArrayObjectInfo));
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

/* Has this object been missed for the second time? */
#define GC_IS_DEAD(status) (((status) & (MEM_STATUS_OBJECT | MEM_STATUS_REACHED | MEM_STATUS_UNREACHED | \
                        MEM_STATUS_ALWAYSREACHED | MEM_STATUS_CLASS)) == (MEM_STATUS_OBJECT | MEM_STATUS_UNREACHED))

/* A Reference loses its object, and goes to its queue if it has one */
static void ReferentGone(struct JavaHeapEntry *ref) {
    REF_FIELD(ref, refReferent) = 0;
    cleared++;
#ifdef JAMIGA_JDK17
    REF_FIELD(ref, refNext) = (unsigned long)pending;
    pending = ref;
    return;
#endif
    if(REF_FIELD(ref, refQueue)) {
        ref->status |= MEM_STATUS_ENQUEUE;
        waiting = 1;
    }
}

/*
 * Goes through the References that have been reached since the last call.
 * Soft and weak ones whose object is garbage go onto the list *gone, phantom
 * ones whose object has not been reached onto *phantoms.
 */
static void LookAtReferences(struct JavaHeapDescriptor *heap, struct JavaHeapEntry **gone, struct JavaHeapEntry **phantoms) {
    struct JavaHeapEntry *ref, *obj;
    int age;

    // (marking adds more)
    while((ref = foundRefs) != NULL) {
        foundRefs = (struct JavaHeapEntry *)REF_FIELD(ref, refNext);
        REF_FIELD(ref, refNext) = 0;
        obj = (struct JavaHeapEntry *)REF_FIELD(ref, refReferent);
#ifdef JAMIGA_JDK17
        age = AgeOf(ref);
#else
        age = (int)REF_FIELD(ref, refAge);
        if(age >= 0 && age < 0x7fffffff) REF_FIELD(ref, refAge) = age + 1;
#endif
        if(!obj || (obj->status & (MEM_STATUS_REACHED | MEM_STATUS_ALWAYSREACHED | MEM_STATUS_CLASS))) continue;
        if(age == REF_PHANTOM) {
            REF_FIELD(ref, refNext) = (unsigned long)*phantoms;
            *phantoms = ref;
        }
        else if(age >= 0 && age <= softLimit) TagAsReached(heap, obj);
        else if(obj->status & MEM_STATUS_UNREACHED) {
            REF_FIELD(ref, refNext) = (unsigned long)*gone;
            *gone = ref;
        }
        else {
            obj->status |= MEM_STATUS_WEAKLY;
            TagAsReached(heap, obj);
        }
    }
}

/* Takes the objects that are still garbage away from the References of a list */
static void ClearReferences(struct JavaHeapEntry *list) {
    struct JavaHeapEntry *ref;

    while((ref = list) != NULL) {
        list = (struct JavaHeapEntry *)REF_FIELD(ref, refNext);
        REF_FIELD(ref, refNext) = 0;
        if(GC_IS_DEAD(((struct JavaHeapEntry *)REF_FIELD(ref, refReferent))->status)) ReferentGone(ref);
    }
}

static int missed = 0;		/* objects a GC did not reach for the first time */
static int javaFinalized = 0;	/* calls of a finalize() method in Java */

/**
 * Marks what the C stack of a thread refers to: natives, the interpreter and
 * the JIT's code hold objects in C variables and registers. The registers of
 * a task that is not running are on its stack, too.
 */
static void MarkTaskStack(struct JavaHeapDescriptor *heap, struct VMThread *thrd) {
#if defined(JA_NATIVE_PPC)
    struct Task *task = thrd->systemTask;
    unsigned long regs[32];
    unsigned long *p, *end;
    char *lower;
    int i;

    if(!task) return;
    memset(regs, 0, sizeof(regs));
    if(task == FindTask(NULL)) {
        // the registers that its functions keep, r14 to r31, and the stack
        // from here on
        __asm__ __volatile__("stmw 14,%0" : "=m" (*(unsigned long (*)[18])&regs[14]));
        p = regs;
    }
    else {
        // Another task's registers are not on its stack. (All of them: the
        // task may have been interrupted anywhere)
        p = (unsigned long *)JaTaskRegisters(task, regs);
        for(i = 0; i < 32; i++)
            if(IsEntry(heap, regs[i])) TagAsReached(heap, (struct JavaHeapEntry *)regs[i]);
    }
    lower = JaStackLower(task);
    end = (unsigned long *)JaStackUpper(task);
    // (the system does not tell the registers: all of the stack then)
    if((char *)p < lower || p > end) p = (unsigned long *)lower;
    // (the compiler keeps longs at a multiple of 4)
    for(p = (unsigned long *)(((unsigned long)p + 3) & ~3UL); p < end; p++)
        if(IsEntry(heap, *p)) TagAsReached(heap, (struct JavaHeapEntry *)*p);
#elif (JA_TARGETOS == JA_CLASSIC) || (JA_TARGETOS == JA_AROS)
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

/*
 * JAMIGAPROF=objects: prints which classes have the most bytes in objects,
 * whenever these have grown by a quarter. The heap lock must be held.
 */
#define PROF_CLASSES 4096
#define PROF_LINES 25
static void ProfObjects(struct JavaHeapDescriptor *heap) {
    static struct ProfClass { HEAPHANDLE clazz; long count, bytes; } *list = NULL;
    static long before = 0;
    struct JavaHeapEntry *e, *end;
    long total = 0;
    int seg, i, n;

    if(!profOut) return;
    if(!list && !(list = AllocVec(PROF_CLASSES * sizeof(*list), MEMF_PUBLIC))) return;
    memset(list, 0, PROF_CLASSES * sizeof(*list));
    FOR_ALL_ENTRIES(heap, seg, e, end) {
        struct ObjectInfo *obj = (struct ObjectInfo *)e->address;
        if((e->status & (MEM_STATUS_OBJECT | MEM_STATUS_CLASS | MEM_STATUS_DEAD)) != MEM_STATUS_OBJECT || !obj || !obj->clazz) continue;
        i = ((unsigned long)obj->clazz >> 4) % PROF_CLASSES;
        for(n = 0; n < PROF_CLASSES && list[i].clazz && list[i].clazz != obj->clazz; n++) i = (i + 1) % PROF_CLASSES;
        if(n == PROF_CLASSES) continue;
        list[i].clazz = obj->clazz;
        list[i].count++;
        list[i].bytes += e->size;
        total += e->size;
    }
    if(total < before + before / 4) return;
    before = total;
    FPrintf(profOut, "Objects: %ld KB\n", (LONG)(total / 1024));
    for(n = 0; n < PROF_LINES; n++) {
        struct ProfClass *best = list;
        for(i = 1; i < PROF_CLASSES; i++) if(list[i].bytes > best->bytes) best = &list[i];
        if(!best->bytes) break;
        FPrintf(profOut, "%8ld KB %7ld  %s\n", (LONG)(best->bytes / 1024), (LONG)best->count, (LONG)(*(struct ClassInfo **)best->clazz)->className);
        best->bytes = 0;
    }
    Flush(profOut);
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
    int seg;
    long big;
    struct JavaHeapEntry *e, *end;
    struct MethodFrame *frame;
    struct ObjectInfo *objInf;
    struct ClassInfo *clInfo;
    struct VMThread *thrd;
    struct JavaHeapEntry *gone = NULL, *phantoms = NULL, *missedRefs = NULL;
    long available;

    JAmigaLock(&(heap->lock));
    if(inGC) {
        JAmigaUnlock(&(heap->lock));
        return;
    }
    inGC = 1;
#ifdef JA_AMIGA
    // The other Java threads do not run meanwhile (they have the same
    // priority, the one of the MIDI synthesizer one more): they would only
    // make the round longer and change what is being marked. Input and
    // Intuition have higher priorities and go on.
    SetTaskPri(FindTask(NULL), FindTask(NULL)->tc_Node.ln_Pri + 2);
#endif
    // Held until the end of the round: if the GC had to wait for it in the
    // middle (for a larger mark stack), other Java threads would run
    SemObtain(&memPoolSem);
    FreeDead(vm, heap, JAMIGA_HEAP_ENTRIES);
    deadBytes = 0;

    // How long SoftReferences keep an object that nobody asks for
    available = OSFreeEstimate();
    if(softClear) softLimit = -1;
#ifdef JAMIGA_JDK17
    else if(available >= SOFT_ALL_FREE && OSMemoryInUse() > SOFT_BIG_USED) softLimit = SOFT_BIG_ROUNDS(available);
#endif
    else if(available >= SOFT_ALL_FREE) softLimit = 0x7fffffff;
    else softLimit = available > 0 ? available >> SOFT_ROUND_SHIFT : 0;

    // Remove all "REACHED" tags (classes too: otherwise the fields of a
    // Class object were only followed in the first GC)
    FOR_ALL_ENTRIES(heap, seg, e, end) e->status &= ~MEM_STATUS_REACHED;

#ifdef JAMIGA_JDK17
    if(softClock) ++*softClock;
    if(pending) TagAsReached(heap, pending);
#endif

    // Search through all frames
    FOR_ALL_ENTRIES(heap, seg, e, end) {
        status = e->status;
        if(!(status & (MEM_STATUS_FRAME | MEM_STATUS_ALWAYSREACHED | MEM_STATUS_FINALIZE | MEM_STATUS_ENQUEUE | MEM_STATUS_THREAD | MEM_STATUS_CLASS))) continue;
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
           (status & (MEM_STATUS_FINALIZE | MEM_STATUS_ENQUEUE)))
            TagAsReached(heap, e);
        if(status & MEM_STATUS_THREAD) {
            thrd = (struct VMThread *)e->address;
            if(IsEntry(heap, (unsigned long)thrd->javaThread)) {
                TagAsReached(heap, (struct JavaHeapEntry *)thrd->javaThread);
            }
            if(IsEntry(heap, (unsigned long)thrd->exception))
                TagAsReached(heap, (struct JavaHeapEntry *)thrd->exception);
            if(IsEntry(heap, (unsigned long)thrd->stopWith))
                TagAsReached(heap, (struct JavaHeapEntry *)thrd->stopWith);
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
            // Classes stay for good, and so does what loads more for them
            if(clInfo->loader) TagAsReached(heap, (struct JavaHeapEntry *)clInfo->loader);

            // Static variables for this class
            for(j=0; j<clInfo->classVarCount; j++) {
#ifdef JAMIGA_JDK17
                if(clInfo->classVars[j].type[0] != 'L' && clInfo->classVars[j].type[0] != '[') continue;
#endif
                if(IsEntry(heap, clInfo->classVars[j].value.i)) {
                    TagAsReached(heap, (struct JavaHeapEntry *)clInfo->classVars[j].value.i);
                }
            }
        }
    }

    LookAtReferences(heap, &gone, &phantoms);

    if(vmProfOn) VmProfSwitch(PROF_GCSWEEP);
    // Before finalize(), as Java wants
    ClearReferences(gone);
    gone = NULL;

    // Objects missed for the second time that have a finalizer: they and all
    // they refer to stay until it has run
    FOR_ALL_ENTRIES(heap, seg, e, end) {
        if(!GC_IS_DEAD(e->status)) continue;
        objInf = (struct ObjectInfo *)e->address;
        if(!(e->status & MEM_STATUS_FINALIZED) && HasFinalizer(env, (jclass)objInf->clazz)) {
            e->status |= MEM_STATUS_FINALIZE;
            finalizers++;
        }
    }
    if(finalizers) FOR_ALL_ENTRIES(heap, seg, e, end) {
        if((e->status & (MEM_STATUS_FINALIZE | MEM_STATUS_REACHED)) == MEM_STATUS_FINALIZE)
            TagAsReached(heap, e);
    }
    if(finalizers) {
        waiting = 1;
        // References that only objects with a finalizer have
        LookAtReferences(heap, &gone, &phantoms);
        ClearReferences(gone);
    }
    ClearReferences(phantoms);

    // Now all objects that aren't reached go onto the list of dead ones:
    FOR_ALL_ENTRIES(heap, seg, e, end) {
        status = e->status;
        if((status & (MEM_STATUS_OBJECT | MEM_STATUS_ALWAYSREACHED | MEM_STATUS_CLASS)) != MEM_STATUS_OBJECT) continue;
        // (keeps UNREACHED: freed in the next round unless in use again)
        if(status & MEM_STATUS_FINALIZE) continue;
        if(status & MEM_STATUS_REACHED) {
            if(status & MEM_STATUS_WEAKLY) {
                e->status = (status & ~MEM_STATUS_WEAKLY) | MEM_STATUS_UNREACHED;
                missed++;
            }
            else e->status = status & ~MEM_STATUS_UNREACHED;
            continue;
        }
        objInf = (struct ObjectInfo *)e->address;
        // no class yet: another thread is just creating it
        if(!objInf || !objInf->clazz) continue;
        if(!(status & MEM_STATUS_UNREACHED)) {
            e->status = status | MEM_STATUS_UNREACHED;
            missed++;
#ifdef JAMIGA_JDK17
            if(IS_REFERENCE(e)) {
#else
            if((status & MEM_STATUS_REFERENCE) && REF_FIELD(e, refReferent)) {
#endif
                REF_FIELD(e, refNext) = (unsigned long)missedRefs;
                missedRefs = e;
            }
            continue;
        }
        e->status = MEM_STATUS_DEAD;
        deadBytes += e->size;
        e->size = (int)deadHead;
        deadHead = e;
        removed++;
    }

    // A Reference that was missed for the first time stays, but its object
    // may be gone
    while((e = missedRefs) != NULL) {
        missedRefs = (struct JavaHeapEntry *)REF_FIELD(e, refNext);
        REF_FIELD(e, refNext) = 0;
        if(((struct JavaHeapEntry *)REF_FIELD(e, refReferent))->status & MEM_STATUS_DEAD) REF_FIELD(e, refReferent) = 0;
    }
    SemRelease(&memPoolSem);

    if(vmProfObjects) ProfObjects(heap);

    // The next round: a dead object stays for two rounds, so three times the
    // limit must fit into the free memory
    gcBytes = 0;
    gcHandles = 0;
    gcLimit = (OSFreeEstimate() + deadBytes) / 4;
    if(gcLimit < GC_BYTES_MIN) gcLimit = GC_BYTES_MIN;
    if(gcLimit > GC_BYTES_MAX) {
#ifdef JAMIGA_JDK17
        big = gcLimit / 2;
        gcLimit = OSMemoryInUse() - deadBytes;
        // (the first rounds of a program that is about to become big)
        if(gcLimit < big / 2) gcLimit = big / 2;
#else
        big = gcLimit / 4;
        gcLimit = OSMemoryInUse() - deadBytes;
#endif
        if(gcLimit > big) gcLimit = big;
        if(gcLimit > GC_BYTES_BIG) gcLimit = GC_BYTES_BIG;
        if(gcLimit < GC_BYTES_MAX) gcLimit = GC_BYTES_MAX;
    }

    inGC = 0;
#ifdef JA_AMIGA
    SetTaskPri(FindTask(NULL), FindTask(NULL)->tc_Node.ln_Pri - 2);
#endif
    JAmigaUnlock(&(heap->lock));
#ifdef JAMIGA_JDK17
    if(pending && pendingTask) Signal(pendingTask, SIGBREAKF_CTRL_E);
#endif
    if(vmProfOn && profOut) FPrintf(profOut, "GC: %ld entries, %ld used, %ld missed (%ld by finalize()), %ld references cleared, %ld garbage so far, %ld KB garbage, %ld KB in use, %ld KB classes, %ld KB JIT, free: %ld chip %ld fast\n", (LONG)heap->entryCount, (LONG)heap->usedEntries, (LONG)missed, (LONG)javaFinalized, (LONG)cleared, (LONG)removed, (LONG)(deadBytes / 1024), (LONG)(OSMemoryInUse() / 1024), (LONG)(classMemUsed / 1024), (LONG)(JIT_CACHE_USED / 1024), (LONG)(AvailMem(MEMF_CHIP) / 1024), (LONG)(AvailMem(MEMF_FAST) / 1024));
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
#ifdef JAMIGA_JDK17
#define ENTITY_HASH_SIZE 32768
#else
#define ENTITY_HASH_SIZE 4096
#endif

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

    // Look up and insert under FastForbid() instead of the heap semaphore
    // (about 2,000 semaphore pairs at start-up). The memory for a new
    // entry is taken outside: ClassMemAlloc() may have to wait for the
    // memory pool, which would break the FastForbid().
    for(;;) {
        struct EntityHashEntry *f;
        FastForbid();
        for(f = entityHash[hash & (ENTITY_HASH_SIZE - 1)]; f; f = f->next) {
            if(f->hash == hash && (name == f->name || !strcmp(name, f->name)) && (type == f->type || !strcmp(type, f->type))) {
                FastPermit();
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
            FastPermit();
            return id;
        }
        FastPermit();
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

/* (AROS needs whole 4 KB pages for a chunk with its administration: exactly
   32 KB would take 36) */
#define CLASSMEM_CHUNK (32768 - 128)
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

    FastForbid();
    c = classMem;
    if(size >= CLASSMEM_LARGE || !c || c->used + size > c->size) {
        FastPermit();
        csize = (size >= CLASSMEM_LARGE) ? size : CLASSMEM_CHUNK - (int)sizeof(struct ClassMemChunk);
        c = (struct ClassMemChunk *)OSAllocMemory(sizeof(struct ClassMemChunk) + csize);
        if(!c) return NULL;     // cleared by OSAllocMemory (MEMF_CLEAR)
        classMemUsed += csize;
        c->size = csize;
        c->used = 0;
        FastForbid();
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
    FastPermit();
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

/*
 * The longer UTF8 constants of all classes: names, types and texts. Each is
 * kept only once, most are in many classes ("(Ljava/lang/String;)V").
 */
struct Utf8Entry {
    struct Utf8Entry *next;
    char text[4];
};

#ifdef JAMIGA_JDK17
#define UTF8_HASH_SIZE 65536	/* (NetBeans 29: 160,000 texts) */
#else
#define UTF8_HASH_SIZE 4096
#endif
static struct Utf8Entry *utf8Hash[UTF8_HASH_SIZE];

/* Is known (with a 0 at the end) the text? No text has a 0 inside, so the
   comparison stops at the end of the shorter one. length must not be 0 */
static __inline__ int SameText(const unsigned char *text, const char *known, int length) {
#if (JA_TARGETOS == JA_CLASSIC)
    // a third of what gcc needs per character; length is below 65536
    __asm__ __volatile__(
        "	subq.w	#1,%2\n"
        "1:	cmpm.b	(%0)+,(%1)+\n"
        "	dbne	%2,1b\n"
        "	bne	2f\n"
        "	tst.b	(%1)\n"
        "2:	seq	%2\n"
        : "+a"(text), "+a"(known), "+d"(length) : : "cc", "memory");
    return (char)length;
#else
    return !memcmp(text, known, length) && !known[length];
#endif
}

/**
 * Returns the only copy of a UTF8 constant. It stays as long as the VM and
 * must not be changed.
 *
 * @param text (const unsigned char *) the characters, without a 0 at the end
 * @param length (int) more than 0
 * @return the text with a 0 at the end or NULL (no memory)
 */
char *InternUtf8(const unsigned char *text, int length) {
    struct Utf8Entry *e, **slot;
    const unsigned char *p, *end = text + length;
    unsigned int hash = length;
    int i;

    // names differ at the end more often than at the beginning
    for(p = length > 6 ? end - 6 : text; p < end; ) hash = (hash << 3) + (hash >> 9) + *p++;
    if(length > 12) hash += (text[length / 2] << 4) + (text[length / 2 + 2] << 7);
    slot = &utf8Hash[hash & (UTF8_HASH_SIZE - 1)];

    FastForbid();
    for(e = *slot; e; e = e->next) {
        if(SameText(text, e->text, length)) {
            FastPermit();
            return e->text;
        }
    }
    e = (struct Utf8Entry *)ClassMemAllocForbidden(sizeof(struct Utf8Entry *) + length + 1);
    if(!e) {
        // The current chunk is full. (Another task may add the same text
        // meanwhile: no harm)
        FastPermit();
        e = (struct Utf8Entry *)ClassMemAlloc(sizeof(struct Utf8Entry *) + length + 1);
        if(!e) return NULL;
        FastForbid();
    }
    for(i = 0; i < length; i++) e->text[i] = text[i];
    e->next = *slot;
    *slot = e;
    FastPermit();
    return e->text;
}

/**
 * Frees all class metadata (when the VM is destroyed)
 */
void ClassMemFreeAll(void) {
    struct ClassMemChunk *c, *next;

    Forbid();
    c = classMem;
    classMem = NULL;
    classMemUsed = 0;
    // the hash tables point into class memory
    memset(classRegistry, 0, sizeof(classRegistry));
    memset(entityHash, 0, sizeof(entityHash));
    memset(utf8Hash, 0, sizeof(utf8Hash));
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
static int inFinalizers = 0;	/* (also puts References into their queues) */

static void RunFinalizers(JNIEnv *env) {
    JavaVM *vm = (JavaVM *)((*env)->reserved0);
    struct JavaHeapDescriptor *heap = (struct JavaHeapDescriptor *)((*vm)->reserved0);
    struct VMThread *thrd = (struct VMThread *)(*env)->reserved1;
    jmethodID method = 0, toQueue = 0;
    int i;

    if(!waiting) return;
    Forbid();
    if(inFinalizers) {
        Permit();
        return;
    }
    inFinalizers = 1;
    waiting = 0;
    Permit();
    thrd->finalizing = 1;

    for(i=0; i<heap->entryCount; i++) {
        struct JavaHeapEntry *e = HeapEntryAt(heap, i);
        if(e->status & MEM_STATUS_ENQUEUE) {
            if(!toQueue) toQueue = (*env)->GetMethodID(env, (*env)->FindClass(env, "java/lang/ref/Reference"), "toQueue", "()Z");
            if(toQueue) (*env)->CallBooleanMethod(env, (jobject)e, toQueue);
            (*env)->ExceptionClear(env);
            StatusOff(e, MEM_STATUS_ENQUEUE);
        }
        if(!(e->status & MEM_STATUS_FINALIZE)) continue;
        if(!method) method = (*env)->GetMethodID(env, (*env)->FindClass(env, "java/lang/Object"), "finalize", "()V");
        StatusOn(e, MEM_STATUS_FINALIZED);
        if(method) (*env)->CallVoidMethod(env, (jobject)e, method);
        (*env)->ExceptionClear(env);
        javaFinalized++;
        StatusOff(e, MEM_STATUS_FINALIZE);
    }
    thrd->finalizing = 0;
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
 * JAMIGAPROF=methods, natives: starts counting again, so that the report is
 * about what comes after Runtime.traceMethodCalls(true) only
 */
void VmProfResetMethods(void *javaVM) {
    struct JNIInvokeInterface *vm = (struct JNIInvokeInterface *)javaVM;
    struct JavaHeapDescriptor *heap = (struct JavaHeapDescriptor *)vm->reserved0;
    int i;

    if(!(vmProfMethods || vmProfNatives) || !heap) return;
    for(i = 0; i < heap->entryCount; i++) {
        struct ClassInfo *cl = (struct ClassInfo *)HeapEntryAt(heap, i)->address;
        if(!(HeapEntryAt(heap, i)->status & MEM_STATUS_CLASS) || !cl) continue;
        if(cl->profile) memset(cl->profile, 0, sizeof(struct MethodProfile) * cl->methodCount);
    }
}

/* The counters of a method. They are not in struct MethodInfo: 8 bytes for each
   of thousands of methods, only for measuring */
struct MethodProfile *MethodProfile(struct MethodInfo *method) {
    static struct MethodProfile none;
    struct ClassInfo *cl = (struct ClassInfo *)*method->clazz;

    if(!cl->profile) {
        cl->profile = ClassMemAlloc(sizeof(struct MethodProfile) * cl->methodCount);
        if(!cl->profile) return &none;
    }
    return &cl->profile[method - cl->methods];
}

/**
 * JAMIGAPROF=methods: prints the 100 most called methods
 */
#define PROF_TOP 100
#define PROF_KEY(m) (vmProfNatives ? MethodProfile(m)->time : MethodProfile(m)->calls)
void VmProfReportMethods(void *javaVM) {
    struct JNIInvokeInterface *vm = (struct JNIInvokeInterface *)javaVM;
    struct JavaHeapDescriptor *heap = (struct JavaHeapDescriptor *)vm->reserved0;
    struct MethodInfo *top[PROF_TOP];
    struct ClassInfo *top_cl[PROF_TOP];
    int n = 0, i, j, k;
    if(!(vmProfMethods || vmProfNatives) || !heap) return;
    for(i = 0; i < heap->entryCount; i++) {
        struct ClassInfo *cl;
        if(!(HeapEntryAt(heap, i)->status & MEM_STATUS_CLASS) || !HeapEntryAt(heap, i)->address) continue;
        cl = (struct ClassInfo *)HeapEntryAt(heap, i)->address;
        for(j = 0; cl->profile && j < cl->methodCount; j++) {
            struct MethodInfo *m = &cl->methods[j];
            unsigned long key = PROF_KEY(m);
            if(!cl->profile[j].calls) continue;
            if(n == PROF_TOP && key <= PROF_KEY(top[PROF_TOP - 1])) continue;
            k = (n < PROF_TOP) ? n++ : PROF_TOP - 1;
            while(k > 0 && PROF_KEY(top[k-1]) < key) { top[k] = top[k-1]; top_cl[k] = top_cl[k-1]; k--; }
            top[k] = m; top_cl[k] = cl;
        }
    }
    if(vmProfNatives) {
        Printf("Native methods by time (ms, calls; wall time, all tasks):\n");
        for(i = 0; i < n; i++)
            Printf("  %6ld %6ld  %s.%s%s\n", (LONG)VmProfMs(MethodProfile(top[i])->time), (LONG)MethodProfile(top[i])->calls, (LONG)top_cl[i]->className, (LONG)top[i]->name, (LONG)top[i]->type);
        return;
    }
    Printf("Most called methods:\n");
    for(i = 0; i < n; i++)
        Printf("  %8ld  %s.%s%s\n", (LONG)MethodProfile(top[i])->calls, (LONG)top_cl[i]->className, (LONG)top[i]->name, (LONG)top[i]->type);
}

#ifdef JAMIGA_JDK17
/* For java.lang.Runtime, in bytes */
long Java17MemoryUsed(void) { return OSMemoryInUse(); }

long Java17MemoryLeft(void) {
    long left = OSFreeEstimate();

    return left > 0 ? left : 0;
}
#endif
