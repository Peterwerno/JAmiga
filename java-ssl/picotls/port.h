/*
 * What picotls needs from the system, for JAmiga (java-ssl/tls13.c) and for
 * the tests on the machine that builds. See README.md.
 */
#ifndef JAMIGA_PICOTLS_PORT_H
#define JAMIGA_PICOTLS_PORT_H

#if defined(__m68k__) || defined(__mc68000__) || defined(JA_NATIVE_PPC)
/* a shared library cannot stop the program */
#define NDEBUG
#endif

#include <assert.h>
#include <errno.h>
#include <stdarg.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/types.h>

#define PTLS_HAVE_LOG 0
/* only the client; the functions for servers are left out */
#define PTLS_HAVE_SERVER 0
#define PTLS_HAVE_ECH 0

#if defined(__m68k__) || defined(__mc68000__) || defined(JA_NATIVE_PPC)
/* tls13.c: AllocVec() */
void *TlsAllocate(size_t size);
void TlsRelease(void *memory);
#undef malloc
#undef free
#undef abort
#define malloc(size)	TlsAllocate(size)
#define free(memory)	TlsRelease(memory)
#define abort()		do { } while(0)
/* never asked for */
#define posix_memalign(memory, align, size)	((void)(size), 1)
#endif

#endif
