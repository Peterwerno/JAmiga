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

void DestructHeap(struct JNIInvokeInterface *vm) {
    struct JavaHeapDescriptor *jhd = (struct JavaHeapDescriptor *)vm->reserved0;
    int i;

    if(!jhd) return;
    for(i=0; i<jhd->entryCount; i++) {
        if(jhd->entryList[i].address) {
            OSFreeMemory(jhd->entryList[i].address);
        }
    }
    OSFreeMemory(jhd);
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
HEAPHANDLE RequestHeapMem(struct JNIInvokeInterface *vm, int size, int attributes) {
    struct JavaHeapDescriptor *heap = (struct JavaHeapDescriptor *)vm->reserved0;
    void **retVal = NULL;
    int i;
    int gcDone = 0;

    if(!size) return NULL;
    JAmigaLock(&(heap->lock));

retry:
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

    // Running out of handles: collect garbage once, then look again
    if(!retVal && !gcDone && (heap->usedEntries > JAMIGA_HEAP_GC_THRESHOLD)) {
        RunVMGC(&vm);
        gcDone = 1;
        goto retry;
    }

    if(!retVal && (heap->entryCount < JAMIGA_HEAP_ENTRIES)) {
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

    JAmigaUnlock(&(heap->lock));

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

    for(i=0; i<heap->entryCount; i++) {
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
	// lock (e.g. a GC sweep). Before, it took the heap semaphore twice
	// per Lock/Unlock pair: 15,000 semaphore pairs at VM start-up, a large
	// part of the time of every synchronized block and native call.
	Forbid();
	if(!heap->lock.semaphore.ss_Owner) {
		addr = entry->address;
		Permit();
		return addr;
	}
	Permit();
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
 * from an exec memory pool (V39+) instead; each block keeps its size in
 * front for FreePooled().
 */
static APTR memPool = NULL;
static struct SignalSemaphore memPoolSem;
static int memPoolReady = 0;

/*
 * Freed small blocks are kept in free lists by size (16 byte steps up to
 * 512 bytes) and handed out again: FreePooled() has to find the block's
 * puddle and its place in the puddle's free list, which cost 1-2 ms per
 * object on a 14 MHz 68020 (AROS), so a System.gc() that freed a few
 * thousand objects took seconds. The lists hold at most SMALL_KEEP_BYTES;
 * when the pool runs dry they are given back to it first.
 */
#define SMALL_STEP	16
#define SMALL_MAX	512
#define SMALL_LISTS	(SMALL_MAX / SMALL_STEP)
#define SMALL_KEEP_BYTES (1024L * 1024L)

static ULONG *smallFree[SMALL_LISTS];
static long smallBytes = 0;

/* Gives all kept blocks back to the pool; memPoolSem must be held */
static void SmallFlush(void) {
	int i;
	ULONG *p;
	for(i = 0; i < SMALL_LISTS; i++) {
		while((p = smallFree[i]) != NULL) {
			smallFree[i] = (ULONG *)p[1];
			FreePooled(memPool, p, p[0]);
		}
	}
	smallBytes = 0;
}

static void *PoolAllocMemory(int size) {
	ULONG *p;
	int full = size + 8, list = -1;
	Forbid();
	if(!memPoolReady) { InitSemaphore(&memPoolSem); memPoolReady = 1; }
	Permit();
	if(full <= SMALL_MAX) {
		full = (full + SMALL_STEP - 1) & ~(SMALL_STEP - 1);
		list = full / SMALL_STEP - 1;
	}
	ObtainSemaphore(&memPoolSem);
	if(list >= 0 && smallFree[list]) {
		p = smallFree[list];
		smallFree[list] = (ULONG *)p[1];
		smallBytes -= full;
		ReleaseSemaphore(&memPoolSem);
		memset(p, 0, full);		// pool memory comes cleared (MEMF_CLEAR)
	}
	else {
		if(!memPool) memPool = CreatePool(MEMF_PUBLIC | MEMF_CLEAR, 32768, 4096);
		p = memPool ? (ULONG *)AllocPooled(memPool, full) : NULL;
		if(!p && memPool && smallBytes) {
			SmallFlush();
			p = (ULONG *)AllocPooled(memPool, full);
		}
		ReleaseSemaphore(&memPoolSem);
		if(!p) return NULL;
	}
	p[0] = full;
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
    for(i = 0; i < SMALL_LISTS; i++)
        smallFree[i] = NULL;
    smallBytes = 0;
}

static void PoolFreeMemory(void *mem) {
	ULONG *p;
	int list;
	if(!mem) return;
	p = ((ULONG *)mem) - 2;
	list = (p[0] <= SMALL_MAX && !(p[0] & (SMALL_STEP - 1))) ? (int)(p[0] / SMALL_STEP) - 1 : -1;
	ObtainSemaphore(&memPoolSem);
	if(list >= 0 && smallBytes < SMALL_KEEP_BYTES) {
		p[1] = (ULONG)smallFree[list];
		smallFree[list] = p;
		smallBytes += p[0];
	}
	else
		FreePooled(memPool, p, p[0]);
	ReleaseSemaphore(&memPoolSem);
}
#else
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

static int inGC = 0;
extern int debug;
static int HasFinalizer(JNIEnv *env, jclass clazz, jmethodID objectFinalize);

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
                if(HasFinalizer(env, (jclass)objInf->clazz, method)) {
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
int IsHeapEntry(struct JavaHeapDescriptor *heap, unsigned long pointer) {
    unsigned long firstEntry = (unsigned long)heap->entryList;
    unsigned long  whichEntry = ((pointer - firstEntry) / sizeof(struct JavaHeapEntry));

    if((whichEntry < 0) || (whichEntry > heap->entryCount)) return 0;

    whichEntry = (whichEntry * (unsigned long)sizeof(struct JavaHeapEntry)) + firstEntry;

    if(pointer != whichEntry) return 0;

    return 1;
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
        for(i=0; i<objInf->instanceVarCount; i++) {
            if(IsHeapEntry(heap, instanceVars[i]))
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
 * class (it was a GetMethodID() per dead object whenever a small cache
 * missed).
 */
static int HasFinalizer(JNIEnv *env, jclass clazz, jmethodID objectFinalize) {
    JavaVM *vm = (JavaVM *)((*env)->reserved0);
    struct ClassInfo *clInfo = (struct ClassInfo *)GetHeapAddress(*vm, clazz);
    jmethodID m;
    if(clInfo && clInfo->finalizerState) return clInfo->finalizerState == 2;
    m = (*env)->GetMethodID(env, clazz, "finalize", "()V");
    (*env)->ExceptionClear(env);
    if(clInfo) clInfo->finalizerState = (m && m != objectFinalize) ? 2 : 1;
    return (m && m != objectFinalize) ? 1 : 0;
}

int finalized = 0;
int removed = 0;
static int javaFinalized = 0;	/* calls of a finalize() method in Java */

/**
 * This method runs a garbage collection round
 *
 * @param vm (JavaVM *) the virtual machine
 */
static void RunGCInner(JNIEnv *env) {
    JavaVM *vm = (JavaVM *)((*env)->reserved0);
    jclass objCl;
    jmethodID method;
    struct JavaHeapDescriptor *heap = (struct JavaHeapDescriptor *)((*vm)->reserved0);
    int i, j;
    struct MethodFrame *frame;
    struct ObjectInfo *objInf;
    jclass someCl;
    struct ClassInfo *clInfo;
    struct VMThread *thrd;

    int countLocked = 0;
    int countAlways = 0;
    int countReached = 0;
    int countDoNotLock = 0;
    int countObject = 0;
    int countClass = 0;
    int countArray = 0;
    int countFrame = 0;
    int countThread = 0;

    if(inGC) return;

//    Printf("Inside Garbage Collection\n");
    JAmigaLock(&(heap->lock));
//    Printf("Locked !!!!\n");
    inGC = 1;

    // Remove all "REACHED" tags (classes too: otherwise the fields of a
    // Class object were only followed in the first GC)
    for(i=0; i<heap->entryCount; i++) {
        if(heap->entryList[i].status & (MEM_STATUS_OBJECT | MEM_STATUS_CLASS))
            heap->entryList[i].status &= ~MEM_STATUS_REACHED;
    }

    // Search through all frames
//    Printf("Running Garbage Collection\n");
    for(i=0; i<heap->entryCount; i++) {
        if(heap->entryList[i].status & MEM_STATUS_LOCKED) countLocked++;
        if(heap->entryList[i].status & MEM_STATUS_ALWAYSREACHED) countAlways++;
        if(heap->entryList[i].status & MEM_STATUS_REACHED) countReached++;
        if(heap->entryList[i].status & MEM_STATUS_DONOTLOCK) countDoNotLock++;
        if(heap->entryList[i].status & MEM_STATUS_OBJECT) countObject++;
        if(heap->entryList[i].status & MEM_STATUS_CLASS) countClass++;
        if(heap->entryList[i].status & MEM_STATUS_ARRAY) countArray++;
        if(heap->entryList[i].status & MEM_STATUS_FRAME) countFrame++;
        if(heap->entryList[i].status & MEM_STATUS_THREAD) countThread++;
        if(heap->entryList[i].status & MEM_STATUS_FRAME) {
            frame = (struct MethodFrame *)heap->entryList[i].address;

            // Now follow all objects in the frame
            for(j=0; j<frame->localSize; j++) {
                if(IsHeapEntry(heap, frame->locals[j]))
                    TagAsReached(heap, (struct JavaHeapEntry *)frame->locals[j]);
            }
            for(j=0; j<frame->stackSize; j++) {
                if(IsHeapEntry(heap, frame->stack[j]))
                    TagAsReached(heap, (struct JavaHeapEntry *)frame->stack[j]);
            }
        }
        // Objects that always stay (interned strings) keep what they refer to
        if((heap->entryList[i].status & (MEM_STATUS_ALWAYSREACHED | MEM_STATUS_OBJECT)) == (MEM_STATUS_ALWAYSREACHED | MEM_STATUS_OBJECT))
            TagAsReached(heap, &heap->entryList[i]);
        if(heap->entryList[i].status & MEM_STATUS_THREAD) {
            thrd = (struct VMThread *)heap->entryList[i].address;
            if(IsHeapEntry(heap, (int)thrd->javaThread)) {
                TagAsReached(heap, (struct JavaHeapEntry *)thrd->javaThread);
            }
            // Its frame area up to the end of the current frame. All longs
            // in there, not frame by frame: the thread may be anywhere in a
            // call or return, and in native code the arguments of a call
            // are the locals of the callee. Other values than references
            // (frame headers) are no heap entries.
            if(thrd->frameArea) {
                unsigned long *p = (unsigned long *)thrd->frameArea;
                frame = thrd->currentFrame;
                while((char *)p < (frame ? frame->end : thrd->frameFloor)) {
                    if(IsHeapEntry(heap, *p)) TagAsReached(heap, (struct JavaHeapEntry *)*p);
                    p++;
                }
            }
        }
        if(heap->entryList[i].status & MEM_STATUS_CLASS) {
            clInfo = (struct ClassInfo *)heap->entryList[i].address;
            TagAsReached(heap, &heap->entryList[i]);

            // Static variables for this class
            for(j=0; j<clInfo->classVarCount; j++) {
                if(IsHeapEntry(heap, clInfo->classVars[j].value.i)) {
                    TagAsReached(heap, (struct JavaHeapEntry *)clInfo->classVars[j].value.i);
                }
            }
        }
    }

    if(vmProfOn) VmProfSwitch(PROF_GCSWEEP);
    // Get finalizer method ID
    objCl = (*env)->FindClass(env, "java/lang/Object");
    method = (*env)->GetMethodID(env, objCl, "finalize", "()V");
    j = 0;
    // Now remove all objects that aren't reached:
    for(i=0; i<heap->entryCount; i++) {
        if(!(heap->entryList[i].status & (MEM_STATUS_ALWAYSREACHED | MEM_STATUS_CLASS))) {
            j++;
            if((heap->entryList[i].status & (MEM_STATUS_OBJECT | MEM_STATUS_REACHED)) == MEM_STATUS_OBJECT) {
                objInf = (struct ObjectInfo *)heap->entryList[i].address;
                someCl = (jclass)objInf->clazz;
                // Most classes keep Object.finalize(), which does nothing:
                // skip that Java call. The object is still freed only in
                // the next GC, as before: natives and the interpreter hold
                // new objects in C variables that the GC cannot see, and
                // that grace period keeps them alive.
                if(!objInf->isFinalized && !HasFinalizer(env, someCl, method)) {
                    objInf->isFinalized = 1;
                    finalized++;
                }
                else if(!objInf->isFinalized) {
//                    Printf("Finalizing %ld, addr: %lx, status: %ld, size: %ld, class: %s\n", i, (int)&heap->entryList[i], heap->entryList[i].status, heap->entryList[i].size, clInfo->className);

                    if(vmProfOn) VmProfSwitch(PROF_GCFINAL);
                    (*env)->CallVoidMethod(env, (jobject)(&heap->entryList[i]), method);
                    if(vmProfOn) VmProfSwitch(PROF_GCSWEEP);
                    javaFinalized++;

                    (*env)->ExceptionClear(env);
                    objInf->isFinalized = 1;
                    finalized++;
                }
                else {
                    ReleaseLock(vm, &(objInf->lock));
//                    Printf("Releasing %ld, class: %s\n", i, clInfo->className);
                    ReleaseHeapMem(*vm, (HEAPHANDLE)&heap->entryList[i]);
                    removed++;
                }
            }
        }
    }

    JAmigaUnlock(&(heap->lock));
    inGC = 0;
    if(vmProfOn) Printf("GC: %ld entries, %ld used, %ld finalized (%ld by finalize()), %ld freed so far\n", (LONG)heap->entryCount, (LONG)heap->usedEntries, (LONG)finalized, (LONG)javaFinalized, (LONG)removed);
//    Printf("Finishing GC, fnlzd: %ld, rem: %ld chk: %ld, highest: %ld, ttl: %ld\n", finalized, removed, j, heap->entryCount, heap->usedEntries);
//    Printf("Lk: %ld, Alw: %ld, Rch: %ld, DNL: %ld, Obj: %ld, Cls: %ld, Arr: %ld, Frm: %ld, Thr: %ld\n", countLocked, countAlways, countReached, countDoNotLock, countObject, countClass, countArray, countFrame, countThread);
}

/**
 * Runs the Garbage Collection from the VM perspective (i.e. if Memory
 * is requested but low
 *
 * @param vm (JavaVM *)
 */

void RunVMGC(JavaVM *vm) {
    struct JavaHeapDescriptor *heap = (struct JavaHeapDescriptor *)((*vm)->reserved0);
    JNIEnv *env = heap->env;
    jclass gcThrCl;
    jmethodID method;

    Printf("Running Garbage Collector from VM\n");

/*    // Get Class and method
    gcThrCl = (*env)->FindClass(env, "org/jamiga/gc/GCThread");
    method = (*env)->GetStaticMethodID(env, gcThrCl, "runGC", "()V");

    // Start GC
    (*env)->CallStaticVoidMethod(env, gcThrCl, method);
    */

    RunGC(env);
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

void RunGC(JNIEnv *env) {
	PROF_ENTER(PROF_GC, profSave);
	RunGCInner(env);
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
