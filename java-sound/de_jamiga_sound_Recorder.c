/*
 * File:    java-sound/de_jamiga_sound_Recorder.c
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
 * The native methods of de.jamiga.sound.Recorder, see recorder.h
 */

#include "config.h"

#ifdef JA_NATIVE_PPC

/* It samples with the parallel port and the timers of an Amiga. The machines
   of AmigaOS 4 and MorphOS have neither */

#include "de_jamiga_sound_Recorder.h"
#include "soundserver.h"
#include "recorder.h"

#define N(name) JNICALL Java_de_jamiga_sound_Recorder_##name

void RecorderInit(void) { }
void ForgetRecorder(APTR owner) { }
JNIEXPORT jint N(present)(JNIEnv *env, jclass clazz) { return 0; }
JNIEXPORT jint N(open)(JNIEnv *env, jclass clazz, jint rate, jint frames) { return SOUND_ERROR_DEVICE; }
JNIEXPORT void N(close)(JNIEnv *env, jclass clazz) { }
JNIEXPORT jint N(start)(JNIEnv *env, jclass clazz) { return SOUND_ERROR_CLOSED; }
JNIEXPORT jint N(stop)(JNIEnv *env, jclass clazz) { return SOUND_ERROR_CLOSED; }
JNIEXPORT jint N(flush)(JNIEnv *env, jclass clazz) { return SOUND_ERROR_CLOSED; }
JNIEXPORT jint N(available)(JNIEnv *env, jclass clazz) { return 0; }
JNIEXPORT jint N(position)(JNIEnv *env, jclass clazz) { return 0; }
JNIEXPORT jint N(hardwareRate)(JNIEnv *env, jclass clazz) { return 0; }
JNIEXPORT jint N(read)(JNIEnv *env, jclass clazz, jbyteArray data, jint offset, jint frames, jint channels, jint format) { return SOUND_ERROR_CLOSED; }

#else

#include <exec/types.h>
#include <exec/memory.h>
#include <exec/execbase.h>
#include <exec/interrupts.h>
#include <exec/semaphores.h>
#include <devices/timer.h>
#include <dos/dos.h>
#include <hardware/cia.h>
#include <resources/cia.h>
#include <resources/misc.h>

#include <proto/exec.h>
#include <proto/dos.h>
#include <proto/cia.h>
#include <proto/misc.h>
#include <proto/timer.h>

#include "de_jamiga_sound_Recorder.h"
#include "de_jamiga_sound_Audio.h"
#include "soundserver.h"
#include "midiport.h"
#include "recorder.h"

/* opened by the library */
extern struct ExecBase *SysBase;
extern struct DosLibrary *DOSBase;

#define CIAA		((volatile struct CIA *)0xBFE001)
#define CIAB		((volatile struct CIA *)0xBFD000)
#define SELECT		CIAF_PRTRSEL	/* low: the left input of stereo samplers */

#define MIN_RATE	2000
#define MAX_RATE	32000
#define TRY_RATE	4000		/* to measure the interrupt */
#define ONE		0x10000L

struct Recorder {
	APTR		owner;		/* the VM, or NULL: closed */
	volatile LONG	users;		/* threads in read() */
	volatile LONG	closing;
	volatile LONG	running;

	struct Interrupt interrupt, wake;
	LONG		timerBit;	/* CIAICRB_TA or _TB */
	volatile UBYTE	*control;
	UBYTE		oldDirections, oldLine, oldSelect;

	ULONG		size;		/* of the ring */
	struct Task	*reader;
	ULONG		signal;

	UBYTE		*from;
	ULONG		rate;		/* of the interrupt */
	ULONG		outRate;	/* what the program gets */
	ULONG		step;		/* samples of the ring for one of these, 16.16 */
	ULONG		part;		/* between last and next, 0 to ONE - 1 */
	WORD		last, next;
	LONG		primed;		/* next is there */
	ULONG		position;	/* frames that were read */
};

static struct SignalSemaphore lock;	/* for owner, between programs */
static struct Recorder rec;
static struct Library *MiscBase;
static const char name[] = "JAmiga recorder";

/* What the interrupt works with. The assembler code knows the offsets */
struct Work {
	UBYTE		*volatile to;		/* 0 */
	UBYTE		*end;			/* 4 */
	volatile LONG	free;			/* 8: counts down, -1: the ring is full */
	volatile UWORD	wanted;			/* 12: the reader wakes up after this many */
	UBYTE		only;			/* 14: the ICR if it is only our timer */
	UBYTE		bit;			/* 15: our timer in the ICR ... */
	UBYTE		others;			/* 16: ... and all but this one */
	UBYTE		fast;			/* 17: not a 68000 */
	UBYTE		*ring;			/* 18 */
	volatile ULONG	missed;			/* 22: samples while the ring was full */
	struct Interrupt *wake;			/* 26 */
	struct Library	*cia;			/* 30 */
	APTR		old;			/* 34: the vector before */
};
struct Work recorderWork;
#define work recorderWork

void RecorderInit(void) {
	InitSemaphore(&lock);
	rec.owner = NULL;
}

/*
 * For each sample, so it goes before Exec and cia.resource: their way takes
 * so long that a 68000 does nothing else at 4000 samples a second. Reading
 * the ICR clears it, thus cia.resource has to be told about the other bits.
 * If there are none, the interrupt is not from the CIA.
 */
void RecorderInterrupt(void);
__asm__(
"	.text\n"
"	.even\n"
"	.globl	_RecorderInterrupt\n"
"_RecorderInterrupt:\n"
"	movem.l	%d0/%a0-%a1,-(%sp)\n"
"	lea	_recorderWork,%a0\n"
"	move.b	0xBFDD00,%d0\n"
"	cmp.b	14(%a0),%d0\n"
"	jne	4f\n"
"0:	subq.l	#1,8(%a0)\n"
"	jcs	3f\n"
"	move.l	(%a0),%a1\n"
"	move.b	0xBFE101,(%a1)+\n"
"	cmp.l	4(%a0),%a1\n"
"	jeq	6f\n"
"1:	move.l	%a1,(%a0)\n"
"	subq.w	#1,12(%a0)\n"
"	jeq	7f\n"
"2:	move.w	#0x2000,0xDFF09C\n"
"	tst.b	17(%a0)\n"
"	jne	8f\n"
"	movem.l	(%sp)+,%d0/%a0-%a1\n"
"	rte\n"
"3:	clr.l	8(%a0)\n"			/* full */
"	addq.l	#1,22(%a0)\n"
"	jra	2b\n"
"6:	move.l	18(%a0),%a1\n"
"	jra	1b\n"
"7:	movem.l	%d0-%d1/%a0/%a6,-(%sp)\n"
"	move.l	26(%a0),%a1\n"
"	move.l	4.w,%a6\n"
"	jsr	-180(%a6)\n"			/* Cause() */
"	movem.l	(%sp)+,%d0-%d1/%a0/%a6\n"
"	jra	2b\n"
"8:	move.w	#0x2000,0xDFF09C\n"		/* until it has arrived */
"	tst.w	0xDFF01E\n"
"	movem.l	(%sp)+,%d0/%a0-%a1\n"
"	rte\n"
	/* Other bits, perhaps with ours. cia.resource sees to them at once: if
	   we came back first, the next sample would clear its interrupt */
"4:	move.w	%d0,-(%sp)\n"
"	and.b	16(%a0),%d0\n"
"	jeq	5f\n"
"	move.w	(%sp),%d0\n"
"	and.b	15(%a0),%d0\n"
"	jeq	9f\n"
"	subq.l	#1,8(%a0)\n"
"	jcs	10f\n"
"	move.l	(%a0),%a1\n"
"	move.b	0xBFE101,(%a1)+\n"
"	cmp.l	4(%a0),%a1\n"
"	jne	11f\n"
"	move.l	18(%a0),%a1\n"
"11:	move.l	%a1,(%a0)\n"
"	subq.w	#1,12(%a0)\n"
"	jne	9f\n"
"	movem.l	%d1/%a0/%a6,-(%sp)\n"
"	move.l	26(%a0),%a1\n"
"	move.l	4.w,%a6\n"
"	jsr	-180(%a6)\n"			/* Cause() */
"	movem.l	(%sp)+,%d1/%a0/%a6\n"
"	jra	9f\n"
"10:	clr.l	8(%a0)\n"
"	addq.l	#1,22(%a0)\n"
"9:	move.w	#0x2000,0xDFF09C\n"
"	move.w	(%sp),%d0\n"
"	and.b	16(%a0),%d0\n"
"	or.w	#0x80,%d0\n"
"	and.l	#0xFF,%d0\n"
"	movem.l	%d1/%a0/%a6,-(%sp)\n"
"	move.l	30(%a0),%a6\n"
"	jsr	-24(%a6)\n"			/* SetICR() */
"	movem.l	(%sp)+,%d1/%a0/%a6\n"
"5:	addq.l	#2,%sp\n"
"	movem.l	(%sp)+,%d0/%a0-%a1\n"
"	move.l	_recorderWork+34,-(%sp)\n"
"	rts\n"
"_RecorderVbr:\n"
"	.word	0x4E7A,0x0801\n"		/* movec vbr,d0 */
"	rte\n"
);

/* Where the vector of the level 6 is */
static APTR *Vector(void) {
	register ULONG d0 __asm("d0") = 0;
	register struct ExecBase *a6 __asm("a6") = SysBase;

	if(SysBase->AttnFlags & AFF_68010) {
		__asm__ volatile(
			"move.l	%%a5,-(%%sp)\n"
			"	lea	_RecorderVbr,%%a5\n"
			"	jsr	-30(%%a6)\n"	/* Supervisor() */
			"	move.l	(%%sp)+,%%a5"
			: "=r"(d0) : "r"(a6) : "d1", "a0", "a1", "cc", "memory");
	}
	return (APTR *)(d0 + 0x78);
}

/* Never comes here, only if someone else has read the ICR */
static void Nothing(void) {
}

static void WakeReader(void) {
	if(rec.reader) Signal(rec.reader, rec.signal);
}

/* --- open and close --- */

static void Clear(void *data, LONG size) {
	UBYTE *p = data;

	while(size-- > 0) *p++ = 0;
}

static ULONG ClockRate(void) {
	ULONG clock = SysBase->ex_EClockFrequency;

	return clock ? clock : 709379;
}

/* Takes a timer of the CIA B that is free: the other one has the keyboard */
static LONG TakeTimer(void) {
	APTR *vector;
	LONG i;

	work.cia = OpenResource((STRPTR)CIABNAME);
	if(!work.cia) return 0;
	rec.interrupt.is_Node.ln_Type = NT_INTERRUPT;
	rec.interrupt.is_Node.ln_Name = (char *)name;
	rec.interrupt.is_Code = (void (*)())Nothing;
	rec.wake.is_Node.ln_Type = NT_INTERRUPT;
	rec.wake.is_Node.ln_Name = (char *)name;
	rec.wake.is_Code = (void (*)())WakeReader;
	work.wake = &rec.wake;
	work.fast = SysBase->AttnFlags & AFF_68010;
	for(i = CIAICRB_TA; i <= CIAICRB_TB; i++) {
		Disable();
		if(!AddICRVector(work.cia, i, &rec.interrupt)) {
			AbleICR(work.cia, 1 << i);
			SetICR(work.cia, 1 << i);
			rec.timerBit = i;
			rec.control = i == CIAICRB_TA ? &CIAB->ciacra : &CIAB->ciacrb;
			work.bit = 1 << i;
			work.only = 0x80 | work.bit;
			work.others = 0x1F & ~work.bit;
			vector = Vector();
			work.old = *vector;
			*vector = (APTR)RecorderInterrupt;
			Enable();
			return 1;
		}
		Enable();
	}
	return 0;
}

static void FreeTimer(void) {
	Disable();
	*Vector() = work.old;
	RemICRVector(work.cia, rec.timerBit, &rec.interrupt);
	Enable();
}

static void StopTimer(void) {
	Disable();
	// (the bits that are not about the timer stay)
	*rec.control &= rec.timerBit == CIAICRB_TA ? CIACRAF_SPMODE | CIACRAF_TODIN : CIACRBF_ALARM;
	AbleICR(work.cia, 1 << rec.timerBit);
	SetICR(work.cia, 1 << rec.timerBit);
	Enable();
}

static void StartTimer(ULONG rate) {
	ULONG ticks = (ClockRate() + rate / 2) / rate - 1;

	StopTimer();
	Disable();
	if(rec.timerBit == CIAICRB_TA) {
		CIAB->ciatalo = ticks;
		CIAB->ciatahi = ticks >> 8;
	}
	else {
		CIAB->ciatblo = ticks;
		CIAB->ciatbhi = ticks >> 8;
	}
	AbleICR(work.cia, CIAICRF_SETCLR | 1 << rec.timerBit);
	*rec.control |= CIACRAF_LOAD | CIACRAF_START;
	Enable();
}

/* How far a loop counts in some time */
static ULONG Count(void) {
	struct DateStamp begin, now;
	volatile ULONG n = 0;
	LONG i;

	// (from tick to tick, 20 ms)
	DateStamp(&begin);
	do DateStamp(&now); while(now.ds_Tick == begin.ds_Tick);
	begin = now;
	do {
		for(i = 0; i < 20; i++) n++;
		DateStamp(&now);
	} while(now.ds_Tick == begin.ds_Tick);
	return n;
}

/* The interrupts take a part of the time that grows with the rate. Returns
   the rate that takes half of it */
static ULONG FastestRate(void) {
	ULONG alone = 0, with = 0, n, rate;
	LONG i;

	// The best of some: other programs only make it slower
	for(i = 0; i < 3; i++) if((n = Count()) > alone) alone = n;
	work.free = 0;
	StartTimer(TRY_RATE);
	for(i = 0; i < 3; i++) if((n = Count()) > with) with = n;
	StopTimer();
	if(with >= alone) return MAX_RATE;
	// (with room in the ring it takes a bit longer)
	rate = TRY_RATE * (alone / 5 * 2) / (alone - with);
	return rate < MIN_RATE ? MIN_RATE : rate > MAX_RATE ? MAX_RATE : rate;
}

/* Does an interrupt come for each sample? */
static LONG Keeps(ULONG rate) {
	struct DateStamp begin, now;
	ULONG n;

	StartTimer(rate);
	DateStamp(&begin);
	do DateStamp(&now); while(now.ds_Tick == begin.ds_Tick);
	begin = now;
	work.missed = 0;
	do DateStamp(&now); while((now.ds_Tick - begin.ds_Tick + 3000) % 3000 < 3);
	n = work.missed;
	StopTimer();
	// (60 ms, and the ticks are not that exact)
	return n >= rate / 50 * 3 - rate / 160;
}

/* Returns who has it, or NULL: now it is ours */
static UBYTE *TakeMisc(ULONG unit) {
	UBYTE *other = AllocMiscResource(unit, (STRPTR)name);
	struct Library *device;

	if(!other) return NULL;
	// parallel.device keeps the port after it was closed until it is removed
	Forbid();
	device = (struct Library *)FindName(&SysBase->DeviceList, (STRPTR)"parallel.device");
	if(device && !device->lib_OpenCnt) RemDevice((struct Device *)device);
	Permit();
	return AllocMiscResource(unit, (STRPTR)name);
}

/**
 * @return 1 on machines that have a parallel port that we can read
 */
JNIEXPORT jint JNICALL Java_de_jamiga_sound_Recorder_present(JNIEnv *env, jclass clazz) {
	return !SoundFine() && OpenResource((STRPTR)MISCNAME) && OpenResource((STRPTR)CIABNAME);
}

static LONG OpenPort(ULONG rate, ULONG frames) {
	ULONG fastest, wanted, ticks;

	MiscBase = OpenResource((STRPTR)MISCNAME);
	if(SoundFine() || !MiscBase) return SOUND_ERROR_DEVICE;
	if(TakeMisc(MR_PARALLELPORT)) return MIDI_ERROR_BUSY;
	if(TakeMisc(MR_PARALLELBITS)) {
		FreeMiscResource(MR_PARALLELPORT);
		return MIDI_ERROR_BUSY;
	}
	if(!TakeTimer()) {
		FreeMiscResource(MR_PARALLELBITS);
		FreeMiscResource(MR_PARALLELPORT);
		return MIDI_ERROR_BUSY;
	}
	Disable();
	rec.oldDirections = CIAA->ciaddrb;
	CIAA->ciaddrb = 0;
	rec.oldLine = CIAB->ciaddra & SELECT;
	rec.oldSelect = CIAB->ciapra & SELECT;
	CIAB->ciapra &= ~SELECT;
	CIAB->ciaddra |= SELECT;
	Enable();

	fastest = FastestRate();
	// A whole part of the rate the program wants, if possible
	for(wanted = rate, ticks = 1; wanted > fastest || (wanted > MIN_RATE && !Keeps(wanted)); ) wanted = rate / ++ticks;
	ticks = (ClockRate() + wanted / 2) / wanted;
	rec.rate = (ClockRate() + ticks / 2) / ticks;
	rec.outRate = rate;
	// (the timer does not have every rate: this one is exact)
	rec.step = ((ClockRate() / ticks) << 14) / rate << 2;
	if(!rec.step) rec.step = 1;
	rec.size = frames / 64 * (rec.step / 64) / 16 + 256;
	work.ring = AllocVec(rec.size, MEMF_PUBLIC);
	return work.ring ? 0 : SOUND_ERROR_MEMORY;
}

static void Reset(void) {
	Disable();
	work.to = rec.from = work.ring;
	work.end = work.ring + rec.size;
	work.free = rec.size;
	Enable();
	rec.primed = 0;
	rec.part = 0;
}

static void Wake(void) {
	Forbid();
	if(rec.reader) Signal(rec.reader, rec.signal);
	Permit();
}

/* Everything but the ring, which was perhaps never there */
static void ClosePort(void) {
	if(rec.running) StopTimer();
	rec.running = 0;
	rec.closing = 1;
	Wake();
	while(rec.users > 0) Delay(1);
	FreeTimer();
	Disable();
	CIAA->ciaddrb = rec.oldDirections;
	CIAB->ciaddra = (CIAB->ciaddra & ~SELECT) | rec.oldLine;
	CIAB->ciapra = (CIAB->ciapra & ~SELECT) | rec.oldSelect;
	Enable();
	FreeMiscResource(MR_PARALLELBITS);
	FreeMiscResource(MR_PARALLELPORT);
	FreeVec(work.ring);
	work.ring = NULL;
	rec.owner = NULL;
}

static APTR Me(JNIEnv *env) {
	return Owner((JavaVM *)(*env)->reserved0);
}

/**
 * @param rate samples in a second
 * @param frames for the buffer
 * @return frames that fit in, or an error
 */
JNIEXPORT jint JNICALL Java_de_jamiga_sound_Recorder_open(JNIEnv *env, jclass clazz, jint rate, jint frames) {
	LONG result;

	ObtainSemaphore(&lock);
	if(rec.owner) result = MIDI_ERROR_BUSY;
	else {
		Clear(&rec, sizeof(rec));
		Clear(&work, sizeof(work));
		result = OpenPort(rate, frames);
		if(!result) {
			rec.owner = Me(env);
			Reset();
			result = frames;
		}
		else if(result == SOUND_ERROR_MEMORY) ClosePort();
	}
	ReleaseSemaphore(&lock);
	return result;
}

JNIEXPORT void JNICALL Java_de_jamiga_sound_Recorder_close(JNIEnv *env, jclass clazz) {
	ObtainSemaphore(&lock);
	if(rec.owner == Me(env)) ClosePort();
	ReleaseSemaphore(&lock);
}

/* A program ends; its threads are gone, perhaps in the middle of read() */
void ForgetRecorder(APTR owner) {
	ObtainSemaphore(&lock);
	if(rec.owner && rec.owner == owner) {
		rec.reader = NULL;
		rec.users = 0;
		ClosePort();
	}
	ReleaseSemaphore(&lock);
}

/* --- record --- */

JNIEXPORT jint JNICALL Java_de_jamiga_sound_Recorder_start(JNIEnv *env, jclass clazz) {
	if(!rec.owner) return SOUND_ERROR_CLOSED;
	if(!rec.running) {
		rec.running = 1;
		StartTimer(rec.rate);
	}
	return 0;
}

/* What was recorded can still be read */
JNIEXPORT jint JNICALL Java_de_jamiga_sound_Recorder_stop(JNIEnv *env, jclass clazz) {
	if(!rec.owner) return SOUND_ERROR_CLOSED;
	if(rec.running) StopTimer();
	rec.running = 0;
	Wake();
	return 0;
}

/* Not while a thread is in read() */
JNIEXPORT jint JNICALL Java_de_jamiga_sound_Recorder_flush(JNIEnv *env, jclass clazz) {
	if(!rec.owner) return SOUND_ERROR_CLOSED;
	Reset();
	return 0;
}

/* As good as the same rate */
static LONG Near(ULONG step) {
	return step >= ONE - ONE / 256 && step <= ONE + ONE / 256;
}

/* Frames for the program in some samples of the ring */
static ULONG Frames(ULONG samples) {
	// (two of them are for the line between them)
	if(!Near(rec.step)) samples = samples < 3 ? 0 : samples - 2;
	// samples * ONE / step without 64 bits
	return samples / rec.step * ONE + (((samples % rec.step) << 15) / rec.step << 1);
}

JNIEXPORT jint JNICALL Java_de_jamiga_sound_Recorder_available(JNIEnv *env, jclass clazz) {
	ULONG samples;

	if(!rec.owner) return 0;
	samples = rec.size - work.free;
	return Frames(samples);
}

JNIEXPORT jint JNICALL Java_de_jamiga_sound_Recorder_position(JNIEnv *env, jclass clazz) {
	ULONG samples;

	if(!rec.owner) return 0;
	samples = rec.size - work.free;
	return rec.position + Frames(samples);
}

JNIEXPORT jint JNICALL Java_de_jamiga_sound_Recorder_hardwareRate(JNIEnv *env, jclass clazz) {
	return rec.owner ? rec.rate : 0;
}

/* The next samples with 16 bits and the rate of the program: these are on the
   line between two of the ring. Returns how many there were */
static ULONG Make(WORD *to, ULONG frames) {
	ULONG there = rec.size - work.free, used = 0, done = 0;
	const UBYTE *from = rec.from, *end = work.end;
	ULONG part = rec.part, step = rec.step;
	LONG last = rec.last, next = rec.next;

	const LONG near = Near(step);

#define NEXT() (last = next, next = ((LONG)*from++ - 128) << 8, from == end ? (void)(from = work.ring) : (void)0)

	if(!rec.primed && !near) {
		if(there < 2) return 0;
		NEXT();
		NEXT();
		used = 2;
		rec.primed = 1;
	}
	if(near) {
		// Now and then one twice or one less
		ULONG slip = step < ONE ? ONE - step : step - ONE;

		while(done < frames && used < there) {
			ULONG run = slip ? (ONE - 1 - part) / slip : frames;

			if(run > frames - done) run = frames - done;
			if(run > there - used) run = there - used;
			if(run > (ULONG)(end - from)) run = end - from;
			done += run;
			used += run;
			part += run * slip;
			if(run) {
				for(; run > 0; run--) *to++ = (WORD)((*from++ ^ 0x80) << 8);
				if(from == end) from = work.ring;
				next = to[-1];
			}
			else if(step < ONE) {
				part = part + slip - ONE;
				*to++ = next;
				done++;
			}
			else {
				part = part + slip - ONE;
				NEXT();
				used++;
			}
		}
		last = next;
	}
	else for(; done < frames; done++) {
		while(part >= ONE) {
			if(used >= there) goto end;
			NEXT();
			used++;
			part -= ONE;
		}
		// (7 bits of the place between the two are enough)
		*to++ = last + ((LONG)(WORD)((next - last) >> 7) * (WORD)(part >> 9));
		part += step;
	}
end:
#undef NEXT
	rec.from = (UBYTE *)from;
	rec.part = part;
	rec.last = last;
	rec.next = next;
	Disable();
	work.free += used;
	Enable();
	return done;
}

/* The samples as the program wants them */
static void Put(const WORD *from, UBYTE *to, LONG frames, LONG channels, LONG format) {
	LONG size = format & 255, msb = format >> 8 & 255, i, k;
	LONG lsb = size > 1 ? (msb ? msb - 1 : 1) : -1;
	UWORD sign = format >> 16 == 1 ? 0x8000 : 0;

	if(size == 1) {
		for(; frames > 0; frames--) {
			UBYTE value = (UWORD)*from++ >> 8;

			value ^= sign >> 8;
			*to++ = value;
			if(channels > 1) *to++ = value;
		}
	}
	else if(size == 2 && !((ULONG)to & 1)) {
		UWORD *words = (UWORD *)to;

		for(; frames > 0; frames--) {
			UWORD value = (UWORD)*from++ ^ sign;

			if(msb) value = value << 8 | value >> 8;
			*words++ = value;
			if(channels > 1) *words++ = value;
		}
	}
	else for(; frames > 0; frames--) {
		UWORD value = (UWORD)*from++ ^ sign;

		for(k = 0; k < channels; k++, to += size) {
			for(i = 0; i < size; i++) to[i] = 0;
			to[msb] = value >> 8;
			if(lsb >= 0) to[lsb] = value;
		}
	}
}

/**
 * Waits until there is something.
 *
 * @param format as for Audio.open()
 * @return frames, 0: stopped and empty, or an error
 */
JNIEXPORT jint JNICALL Java_de_jamiga_sound_Recorder_read(JNIEnv *env, jclass clazz, jbyteArray data, jint offset, jint frames, jint channels, jint format) {
	void (*poll)(JNIEnv *) = (void (*)(JNIEnv *))(*env)->reserved2;
	ULONG buffer[512 / 4];
	WORD samples[256];
	LONG frame = channels * (format & 255), bit, n = 0, fit, all;
	ULONG signals = 0, wanted;
	jbyte *to;

	if(frame <= 0 || frame > (LONG)sizeof(buffer)) return SOUND_ERROR_FORMAT;
	fit = sizeof(buffer) / frame;
	if(fit > 256) fit = 256;
	// Waits for more than it takes now: the next calls need not wait then
	all = frames > 16384 ? 16384 : frames;
	if(frames > fit) frames = fit;
	Forbid();
	if(!rec.owner || rec.closing) {
		Permit();
		return SOUND_ERROR_CLOSED;
	}
	rec.users++;
	Permit();
	bit = AllocSignal(-1);
	if(bit < 0) n = SOUND_ERROR_MEMORY;
	else {
		rec.signal = 1L << bit;
		rec.reader = FindTask(NULL);
		while(!rec.closing && !(n = Make(samples, frames))) {
			if(!rec.running || signals & SIGBREAKF_CTRL_E) break;
			Disable();
			wanted = (ULONG)all * (rec.step >> 4) / (ONE >> 4) + 2;
			work.wanted = wanted > rec.size / 2 ? rec.size / 2 : wanted;
			Enable();
			signals = Wait((1L << bit) | SIGBREAKF_CTRL_E);
		}
		work.wanted = 0;
		rec.reader = NULL;
		FreeSignal(bit);
		if(n > 0) rec.position += n;
	}
	Forbid();
	rec.users--;
	Permit();
	if(signals & SIGBREAKF_CTRL_E) {
		// (the thread may end here)
		if(poll) poll(env);
		if(n <= 0) {
			// For the sleep() that comes next, see AmigaRecorder.read()
			Signal(FindTask(NULL), SIGBREAKF_CTRL_E);
			return SOUND_ERROR_STOPPED;
		}
	}
	if(n <= 0) return n;
	Put(samples, (UBYTE *)buffer, n, channels, format);
	to = (*env)->GetByteArrayElements(env, data, NULL);
	if(!to) return SOUND_ERROR_MEMORY;
	CopyMem(buffer, to + offset, n * frame);
	(*env)->ReleaseByteArrayElements(env, data, to, 0);
	return n;
}

#endif /* JA_NATIVE_PPC */
