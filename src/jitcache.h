/*
 * Written by Peter Werno <pwerno@gmx.de>, part of JAmiga (LGPL).
 *
 * The size of jitMethodCache (jitvm.c), which the call stubs of both
 * processors search, too. The mask is for the address of a slot with 4 bytes:
 * at most 65532 (16 bits without a sign on the PowerPC).
 */
#ifndef JITCACHE_H_INC
#define JITCACHE_H_INC

#ifdef JAMIGA_JDK17
/* NetBeans 29 needs more than 8192 entries: without room each of its other
   calls went through the interpreter */
#define JIT_CACHE_MASK 65532
#define JIT_CACHE_ENTRIES 65536
#else
#define JIT_CACHE_MASK 4092
#define JIT_CACHE_ENTRIES 8192
#endif
#define JIT_CACHE_SLOTS ((JIT_CACHE_MASK + 4) / 4)

#endif
