/*
 * File:    java-sound/synth.h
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
 * The synthesizer for javax.sound.midi.
 *
 * It mixes all notes into one stream of 8 bit samples, stereo or, on slow
 * machines, mono. The sounds are not recorded ones: synthbank.c makes those
 * that a piece of music needs when it needs them, from a few numbers for
 * each of the 128 instruments and the drums of General MIDI. So there are no
 * large files, and nobody else has a copyright on them.
 *
 * Volumes: velocity, channel volume, expression and envelopes are kept as
 * the square root of the amplitude, as General MIDI has it. The product
 * selects one of 64 rows of a table, which has the squares, so the inner loop
 * needs no multiplication.
 *
 * Where a sound system can play 16 bits (AHI of MorphOS), there is enough time
 * for a finer way, too: no rows but the exact volume, which glides from step
 * to step, and values between those of a sample. The 8 bits of the usual way
 * are a slight noise there, which the Paula and its filter hide.
 *
 * This and synthbank.c do not call the system (apart from the two functions
 * for memory), so they can be tried on any computer: ci/synthtest.c
 */

#ifndef JAMIGA_SYNTH_H
#define JAMIGA_SYNTH_H

#include <exec/types.h>

#define SYNTH_STEP	64	/* frames that are made at a time; events begin there */
#define SYNTH_CHANNELS	16
#define SYNTH_DRUMS	9	/* the channel for them */
#define SYNTH_VOICES	32	/* the most that can play */
#define SYNTH_ZONES	4	/* samples of an instrument for low to high notes */
#define SYNTH_ROWS	64	/* volumes */

/* A message is status | data1 << 8 | data2 << 16. And two for sysex: */
#define SYNTH_RESET	0xF0	/* General MIDI on */
#define SYNTH_MASTER	0xF1	/* volume in data1 */

/* A sound: a beginning and a part that repeats (loop == 0: none) */
struct Sample {
	BYTE	*data;
	UWORD	length;		/* at most 32767 */
	UWORD	loop;		/* frames at the end that repeat */
	UBYTE	cycle;		/* 1 << cycle frames are one wave, 0: a drum */
	UBYTE	loudness;	/* 64: normal */
};

/* The envelope and the rest of an instrument, for the voices */
struct Patch {
	UBYTE	shape;		/* numbers for synthbank.c ... */
	UBYTE	bell;
	BYTE	fade;		/* overtones go (> 0) or come (< 0) in the beginning */
	UBYTE	chorus;
	UBYTE	chiff;		/* noise at the beginning */
	UBYTE	breath;		/* noise all the time */
	BYTE	octave;
	UBYTE	attack;		/* ... and times: 5 ms */
	UWORD	decay;		/* 10 ms until 37 %, 0: none */
	UBYTE	sustain;	/* where the decay ends, of 64 */
	UBYTE	release;	/* 10 ms until 37 % */
	UBYTE	vibrato;	/* 1/100 of a semitone */
	UBYTE	gain;		/* 64: normal */
};

struct Channel {
	UBYTE	program;
	UBYTE	bank;
	UBYTE	pressure;
	UBYTE	bendRange;	/* semitones */
	WORD	bend;		/* 1/256 semitones */
	UWORD	bendValue;	/* as it came */
	UBYTE	control[128];
};

/* phases of an envelope */
#define VOICE_FREE	0
#define VOICE_ATTACK	1
#define VOICE_DECAY	2
#define VOICE_RELEASE	3

struct SynthVoice {
	UBYTE	phase;
	UBYTE	channel;
	UBYTE	note;
	UBYTE	velocity;
	UBYTE	held;		/* only by the pedal */
	UBYTE	bus;		/* 0 middle, 1 left, 2 right */
	UBYTE	program;
	struct Sample *sample;
	const struct Patch *patch;
	ULONG	pos;		/* 16.16 */
	ULONG	base;		/* step without vibrato */
	ULONG	step;
	WORD	level;		/* envelope, 32767: full */
	WORD	attack;		/* per SYNTH_STEP */
	WORD	sustain;
	UWORD	decay;		/* 65536 - this is left after a SYNTH_STEP */
	UWORD	release;
	UWORD	gain;		/* 0 to 16383 */
	UWORD	amplitude;	/* where the last step ended, only for 16 bits */
	UWORD	lfo;		/* phase */
	UWORD	age;		/* steps, for the vibrato */
};

struct Synth {
	ULONG	rate;
	WORD	stereo;
	WORD	maxVoices;
	WORD	active;		/* voices in the last step */
	UBYTE	master;		/* volume, 0 to 127 */
	UWORD	pitch;		/* step of note 0 with waves of 256 frames */
	UWORD	lfoStep;	/* vibrato: 5.5 times a second */
	ULONG	seed;
	struct Channel channel[SYNTH_CHANNELS];
	struct SynthVoice voice[SYNTH_VOICES];
	struct Sample sample[128][SYNTH_ZONES];
	struct Sample drum[128];
	WORD	mix[3][SYNTH_STEP];
	LONG	fine[3][SYNTH_STEP];	/* mix for 16 bits, times 256 */
	WORD	table[SYNTH_ROWS][256];	/* by volume and (unsigned) sample */
	BYTE	clip[4096];
};

/* From outside. SynthMemory() returns NULL when there is not enough */
void *SynthMemory(ULONG size);
void SynthFree(void *memory);

void SynthInit(struct Synth *s, ULONG rate, LONG stereo, LONG voices);
void SynthClose(struct Synth *s);

/* A message to a channel, at once */
void SynthMessage(struct Synth *s, ULONG message);

/* Ends all notes; hard: without release */
void SynthSilence(struct Synth *s, LONG hard);

/* Makes frames, a multiple of SYNTH_STEP. right may be the same as left (mono) */
void SynthRender(struct Synth *s, BYTE *left, BYTE *right, LONG frames);

/* The same with 16 bits: low[] gets the lower halves. Always stereo */
void SynthRenderFine(struct Synth *s, BYTE **high, UBYTE **low, LONG frames);

/* Makes the sound that a note needs. Returns 1 if it was not there yet */
LONG SynthPrepare(struct Synth *s, LONG program, LONG note, LONG drum);

/* synthbank.c */
extern const struct Patch SynthPatches[128];
extern const UBYTE SynthZones[SYNTH_ZONES];	/* the lowest note of each */
LONG SynthMakeSample(struct Synth *s, struct Sample *to, const struct Patch *patch, LONG zone);
LONG SynthMakeDrum(struct Synth *s, struct Sample *to, LONG note);
/* How a drum plays: patch (envelope) and -1 left, 0, 1 right; NULL: there is none */
const struct Patch *SynthDrum(LONG note, LONG *pan);

#endif /* JAMIGA_SYNTH_H */
