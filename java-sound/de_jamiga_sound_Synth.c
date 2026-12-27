/*
 * File:    java-sound/de_jamiga_sound_Synth.c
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
 * The native methods of de.jamiga.sound.Synth: they connect the synthesizer
 * (synth.c) with a line of the sound process (soundserver.c).
 */

#include <exec/types.h>
#include <exec/memory.h>
#include <exec/execbase.h>
#include <exec/semaphores.h>
#include <devices/timer.h>

#include <proto/exec.h>
#include <proto/timer.h>

#include "de_jamiga_sound_Audio.h"
#include "de_jamiga_sound_Synth.h"
#include "soundserver.h"
#include "synth.h"

/* opened by the library */
extern struct ExecBase *SysBase;

struct JavaSynth {
	struct MinNode	node;
	APTR		owner;		/* the VM */
	struct Synth	synth;
};

/* All of them, so that nothing is left over when a program ends without
   close(). A list needs no initialization this way */
static struct JavaSynth *synths;

void *SynthMemory(ULONG size) {
	return Memory(size);
}

void SynthFree(void *memory) {
	FreeVec(memory);
}

static void Delete(struct JavaSynth *s) {
	SynthClose(&s->synth);
	FreeVec(s);
}

static void Unlink(struct JavaSynth *s) {
	struct JavaSynth **p;

	Forbid();
	for(p = &synths; *p; p = (struct JavaSynth **)&(*p)->node.mln_Succ) if(*p == s) {
		*p = (struct JavaSynth *)s->node.mln_Succ;
		break;
	}
	Permit();
}

void ForgetSynths(APTR owner) {
	struct JavaSynth *s;

	do {
		Forbid();
		for(s = synths; s && s->owner != owner; s = (struct JavaSynth *)s->node.mln_Succ) ;
		Permit();
		if(s) {
			Unlink(s);
			Delete(s);
		}
	} while(s);
}

/* --- how fast is this machine? --- */

#define TEST_VOICES	8
#define TEST_STEPS	4

static ULONG Measure(struct Synth *s, struct Device *TimerBase, BYTE *left, BYTE *right) {
	struct EClockVal from, to;
	LONG fine = SoundFine();

	Forbid();
	ReadEClock(&from);
	if(fine) {
		// (only the time counts)
		BYTE *high[2] = { left, right };
		SynthRenderFine(s, high, (UBYTE **)high, TEST_STEPS * SYNTH_STEP);
	}
	else SynthRender(s, left, right, TEST_STEPS * SYNTH_STEP);
	ReadEClock(&to);
	Permit();
	return to.ev_lo - from.ev_lo;
}

/* The time that a few steps need. On MorphOS the first times count the
   translation of the 68k code, and other work can get in between: there the
   shortest time of several is the right one */
static ULONG Time(struct Synth *s, struct Device *TimerBase, BYTE *left, BYTE *right) {
	LONG i = SoundFine() ? 10 : 1;
	ULONG time, best = 0xFFFFFFFF;

	// The first time fills the caches
	Measure(s, TimerBase, left, right);
	for(; i > 0; i--) {
		time = Measure(s, TimerBase, left, right);
		if(time < best) best = time;
	}
	return best;
}

/**
 * Finds the best rate with which this machine has enough time for the notes,
 * and the number of notes: a piece with many of them may take up to about
 * half of the processor.
 */
static void Choose(struct Synth *s, LONG *rate, LONG *stereo, LONG *voices) {
	static const UWORD rates[] = { 22050, 16000, 11025, 8000 };
	struct timerequest timer;
	BYTE left[TEST_STEPS * SYNTH_STEP], right[TEST_STEPS * SYNTH_STEP];
	ULONG one, more, frequency = SysBase->ex_EClockFrequency, voice, rest, step;
	LONG i, n;
	UBYTE *p = (UBYTE *)&timer;

	*rate = 8000;
	*stereo = 0;
	*voices = 8;
	for(i = sizeof(timer); i > 0; i--) *p++ = 0;
	if(OpenDevice((STRPTR)TIMERNAME, UNIT_MICROHZ, (struct IORequest *)&timer, 0)) return;
	if(!frequency) frequency = 709379;
	SynthInit(s, 11025, 1, TEST_VOICES + 1);
	// (an organ: its sample is made quickly) One on the left side, so that
	// both sides are different
	SynthMessage(s, 0xC0 | 16 << 8);
	SynthMessage(s, 0xB0 | 10 << 8);
	SynthMessage(s, 0x90 | 60 << 8 | 100 << 16);
	one = Time(s, timer.tr_node.io_Device, left, right);
	for(i = 0; i < TEST_VOICES; i++) SynthMessage(s, 0x90 | (62 + i) << 8 | 100 << 16);
	more = Time(s, timer.tr_node.io_Device, left, right);
	SynthClose(s);
	CloseDevice((struct IORequest *)&timer);

	// E clocks * 64 for each SYNTH_STEP
	voice = (more > one ? more - one : 1) * 64 / (TEST_VOICES * TEST_STEPS) + 1;
	rest = one * 64 / TEST_STEPS;
	rest = rest > voice ? rest - voice : 1;
	for(i = 0; i < 4; i++) {
		step = frequency * 64 / rates[i] * SYNTH_STEP;
		if(rest + 16 * voice <= step * 2 / 5) {
			*rate = rates[i];
			*stereo = 1;
			break;
		}
	}
	step = frequency * 64 / *rate * SYNTH_STEP;
	// One side needs less than half of the time
	if(!*stereo) rest = rest * 2 / 5;
	n = step / 2 > rest ? (step / 2 - rest) / voice : 0;
	*voices = n < 6 ? 6 : n > SYNTH_VOICES ? SYNTH_VOICES : n;
}

JNIEXPORT jint JNICALL Java_de_jamiga_sound_Synth_create(JNIEnv *env, jclass clazz, jint wantedRate, jint wantedVoices) {
	struct JavaSynth *s = (struct JavaSynth *)Memory(sizeof(*s));
	ULONG clock = SysBase->ex_EClockFrequency * 5, period;
	LONG rate, stereo, voices;

	if(!s) return SOUND_ERROR_MEMORY;
	if(!clock) clock = 3546895;
	Choose(&s->synth, &rate, &stereo, &voices);
	if(wantedRate >= 4000 && wantedRate <= 28000) {
		rate = wantedRate;
		stereo = 1;
	}
	if(SoundFine()) stereo = 1;
	if(wantedVoices > 0) voices = wantedVoices;
	// The rate that the hardware really has
	period = (clock + rate / 2) / rate;
	SynthInit(&s->synth, (clock + period / 2) / period, stereo, voices);
	s->owner = Owner((JavaVM *)(*env)->reserved0);
	Forbid();
	s->node.mln_Succ = (struct MinNode *)synths;
	synths = s;
	Permit();
	return (jint)s;
}

#define SYNTH(address) (&((struct JavaSynth *)(address))->synth)

JNIEXPORT void JNICALL Java_de_jamiga_sound_Synth_free(JNIEnv *env, jclass clazz, jint synth) {
	Unlink((struct JavaSynth *)synth);
	Delete((struct JavaSynth *)synth);
}

JNIEXPORT jint JNICALL Java_de_jamiga_sound_Synth_rate(JNIEnv *env, jclass clazz, jint synth) {
	return SYNTH(synth)->rate;
}

JNIEXPORT jint JNICALL Java_de_jamiga_sound_Synth_voices(JNIEnv *env, jclass clazz, jint synth) {
	return SYNTH(synth)->maxVoices;
}

JNIEXPORT jint JNICALL Java_de_jamiga_sound_Synth_line(JNIEnv *env, jclass clazz, jint synth, jint frames) {
	struct Synth *s = SYNTH(synth);
	jint v = Java_de_jamiga_sound_Audio_open(env, clazz, s->rate, s->stereo ? 2 : 1, 1, frames, 1);

	if(v < 0 && v >= SOUND_ERROR_CANCELLED) return v;
	// Shorter pieces than usual: notes that a program plays are heard sooner
	((struct Voice *)v)->chunk = (s->rate / 30 + 1) & ~1;
	return v;
}

JNIEXPORT void JNICALL Java_de_jamiga_sound_Synth_message(JNIEnv *env, jclass clazz, jint synth, jint message) {
	SynthMessage(SYNTH(synth), message);
}

/* events: pairs of a frame and a message, in order */
JNIEXPORT jint JNICALL Java_de_jamiga_sound_Synth_render(JNIEnv *env, jclass clazz, jint synth, jint line, jintArray events, jint count, jint frames) {
	struct Synth *s = SYNTH(synth);
	struct SoundRequest request;
	struct Voice *v;
	ULONG index, n;
	LONG result, done = 0, next = 0, until;
	jint *e;

	result = Call(env, &request, SOUND_FIND, line);
	if(result < 0) return result;
	v = request.voice;
	n = v->size - (v->written - (ULONG)v->length);
	if((ULONG)frames > n) frames = n & ~(SYNTH_STEP - 1);
	e = (*env)->GetIntArrayElements(env, events, NULL);
	if(!e) return SOUND_ERROR_MEMORY;
	while(done < frames) {
		for(; next < count && e[next] < done + SYNTH_STEP; next += 2) SynthMessage(s, e[next + 1]);
		// Up to the step with the next event, or the end of the ring
		until = next < count && e[next] < frames ? e[next] & ~(SYNTH_STEP - 1) : frames;
		index = (v->written + done) & (v->size - 1);
		n = v->size - index;
		if(n > (ULONG)(until - done)) n = until - done;
		if(v->low[0] && s->stereo) {
			BYTE *high[2] = { v->data[0] + index, v->data[1] + index };
			UBYTE *low[2] = { v->low[0] + index, v->low[1] + index };
			SynthRenderFine(s, high, low, n);
		}
		else SynthRender(s, v->data[0] + index, v->data[1] + index, n);
		done += n;
	}
	for(; next < count; next += 2) SynthMessage(s, e[next + 1]);
	(*env)->ReleaseIntArrayElements(env, events, e, 0);
	request.value = frames;
	result = Call(env, &request, SOUND_COMMIT, line);
	return result < 0 ? result : frames;
}

JNIEXPORT jint JNICALL Java_de_jamiga_sound_Synth_active(JNIEnv *env, jclass clazz, jint synth) {
	struct Synth *s = SYNTH(synth);
	LONG i, n = 0;

	for(i = 0; i < SYNTH_VOICES; i++) if(s->voice[i].phase != VOICE_FREE) n++;
	return n;
}

JNIEXPORT jint JNICALL Java_de_jamiga_sound_Synth_prepare(JNIEnv *env, jclass clazz, jint synth, jint program, jint note, jint drum) {
	return SynthPrepare(SYNTH(synth), program, note, drum);
}

/* what: a controller, or as in Synth.java */
JNIEXPORT jint JNICALL Java_de_jamiga_sound_Synth_get(JNIEnv *env, jclass clazz, jint synth, jint channel, jint what) {
	struct Channel *c = &SYNTH(synth)->channel[channel & 15];

	switch(what) {
		case 128: return c->program;
		case 129: return c->bendValue;
		case 130: return c->pressure;
	}
	return c->control[what & 127];
}

JNIEXPORT jint JNICALL Java_de_jamiga_sound_Synth_status(JNIEnv *env, jclass clazz, jint synth, jintArray voices) {
	struct Synth *s = SYNTH(synth);
	LONG i, n = (*env)->GetArrayLength(env, voices);
	jint *e = (*env)->GetIntArrayElements(env, voices, NULL);

	if(!e) return 0;
	if(n > s->maxVoices) n = s->maxVoices;
	for(i = 0; i < n; i++) {
		struct SynthVoice *v = &s->voice[i];
		e[i] = v->phase == VOICE_FREE || v->phase == VOICE_RELEASE ? 0
			: 1L << 28 | (ULONG)v->channel << 24 | (ULONG)v->program << 16 | v->note << 8 | v->velocity;
	}
	(*env)->ReleaseIntArrayElements(env, voices, e, 0);
	return n;
}

/* Before the other Java threads, which all have the priority of the program,
   but not before a garbage collection */
JNIEXPORT void JNICALL Java_de_jamiga_sound_Synth_urgent(JNIEnv *env, jclass clazz, jboolean yes) {
	struct Task *me = FindTask(NULL);

	SetTaskPri(me, me->tc_Node.ln_Pri + (yes ? 1 : -1));
}
