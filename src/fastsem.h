/*
 * File:    src/fastsem.h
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

#ifndef JAMIGA_FASTSEM_H
#define JAMIGA_FASTSEM_H

#ifndef LOCK_PTHREAD
#ifdef JAMIGA_JDK17
/*
 * exec gives a semaphore to the task that waits for it as soon as it is free,
 * long before that task runs. If two threads take a lock again and again (the
 * heap's, for new objects), each of them then has to wait for the other every
 * time, and a third one that computes gets a whole time slice in between:
 * both hardly got on beside it. With these a free lock belongs to who comes
 * first, see locking.c.
 */
void JaObtain(struct SignalSemaphore *s);
void JaRelease(struct SignalSemaphore *s);
#endif
#if (JA_TARGETOS == JA_CLASSIC)
#include <exec/execbase.h>
/*
 * ObtainSemaphore() and ReleaseSemaphore() for the usual case, in which
 * nobody else wants the semaphore. They do what exec does, on the public
 * fields of the semaphore and under the same Forbid(), and leave every
 * other case to exec. Every new object, every synchronized method and every
 * monitor needs them; the calls of the ROM took about 10 % of the time of a
 * click on a button.
 */
extern struct ExecBase *SysBase;

/* the FORBID and PERMIT macros of exec/ables.i */
#define FastForbid() __asm__ __volatile__("addq.b #1,%0" : "+m" (SysBase->TDNestCnt) : : "cc", "memory")
#define FastPermit() do { \
	__asm__ __volatile__("subq.b #1,%0" : "+m" (SysBase->TDNestCnt) : : "cc", "memory"); \
	/* a task switch became due meanwhile: exec does it */ \
	if(*(volatile UWORD *)&SysBase->AttnResched) { FastForbid(); Permit(); } \
} while(0)

static __inline__ void SemObtain(struct SignalSemaphore *s) {
	struct Task *me = SysBase->ThisTask;

	FastForbid();
	if(s->ss_QueueCount == -1) {		/* free */
		s->ss_QueueCount = 0;
		s->ss_NestCount = 1;
		s->ss_Owner = me;
		FastPermit();
		return;
	}
	if(s->ss_Owner == me) {
		s->ss_QueueCount++;
		s->ss_NestCount++;
		FastPermit();
		return;
	}
	FastPermit();
#ifdef JAMIGA_JDK17
	JaObtain(s);
#else
	ObtainSemaphore(s);
#endif
}

static __inline__ void SemRelease(struct SignalSemaphore *s) {
	FastForbid();
	if(s->ss_NestCount > 1) {
		s->ss_NestCount--;
		s->ss_QueueCount--;
		FastPermit();
		return;
	}
#ifdef JAMIGA_JDK17
	if(s->ss_NestCount == 1 && !s->ss_WaitQueue.mlh_Head->mln_Succ) {	/* nobody waits */
#else
	if(s->ss_NestCount == 1 && s->ss_QueueCount == 0) {	/* nobody waits */
#endif
		s->ss_NestCount = 0;
		s->ss_QueueCount = -1;
		s->ss_Owner = NULL;
		FastPermit();
		return;
	}
	FastPermit();
#ifdef JAMIGA_JDK17
	JaRelease(s);
#else
	ReleaseSemaphore(s);
#endif
}
#else
#ifdef JAMIGA_JDK17
#define SemObtain(s) JaObtain(s)
#define SemRelease(s) JaRelease(s)
#else
#define SemObtain(s) ObtainSemaphore(s)
#define SemRelease(s) ReleaseSemaphore(s)
#endif
#define FastForbid() Forbid()
#define FastPermit() Permit()
#endif
#ifdef JAMIGA_JDK17
#define SemFree(s) SemRelease(s)
#else
#define SemFree(s) ReleaseSemaphore(s)	/* left to exec: rare */
#endif
#endif

#endif
