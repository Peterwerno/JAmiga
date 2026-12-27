/*
 * File:    java-sound/synth.c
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
 * The synthesizer: channels, notes and mixing, see synth.h
 */

#include <stddef.h>

#include "synth.h"

#if defined(__m68k__) || defined(__mc68000__)
/* 16 by 16 bits, which gcc does not always see */
static inline ULONG MulU(UWORD a, UWORD b) {
	ULONG r = a;
	__asm__("mulu.w %1,%0" : "+d"(r) : "d"(b));
	return r;
}
static inline LONG MulS(WORD a, WORD b) {
	LONG r = a;
	__asm__("muls.w %1,%0" : "+d"(r) : "d"(b));
	return r;
}
#else
#define MulU(a, b) ((ULONG)(UWORD)(a) * (UWORD)(b))
#define MulS(a, b) ((LONG)(WORD)(a) * (WORD)(b))
#endif

/* 32768 * 2^(n / 12) */
static const ULONG semitones[13] = {
	32768, 34716, 36781, 38968, 41285, 43740, 46341, 49097, 52016, 55109, 58386, 61858, 65536
};

/* --- mixing --- */

/* Adds a voice to a bus. The caller knows that the sample is long enough */
static void Mix(WORD *to, const BYTE *data, const WORD *row, ULONG pos, ULONG step) {
#if defined(__m68k__) || defined(__mc68000__)
	/* pos and step with their halves swapped: the carry of the fraction goes
	   through the X flag into the number of the sample */
	register LONG count __asm("d4") = SYNTH_STEP / 16 - 1;

	__asm__ volatile(
		"	swap	%[pos]\n"
		"	swap	%[step]\n"
		"	moveq	#0,%%d2\n"
		"	moveq	#0,%%d3\n"
		"1:\n"
		"	.rept	16\n"
		"	moveq	#0,%%d3\n"
		"	move.b	(%[data],%[pos].w),%%d3\n"
		"	add.w	%%d3,%%d3\n"
		"	move.w	(%[row],%%d3.w),%%d3\n"
		"	add.w	%%d3,(%[to])+\n"
		"	add.l	%[step],%[pos]\n"
		"	addx.w	%%d2,%[pos]\n"
		"	.endr\n"
		"	dbra	%[count],1b\n"
		: [to] "+a"(to), [pos] "+d"(pos), [step] "+d"(step), [count] "+d"(count)
		: [data] "a"(data), [row] "a"(row)
		: "d2", "d3", "cc", "memory");
#else
	LONG i;

	for(i = 0; i < SYNTH_STEP; i++, pos += step) to[i] += row[(UBYTE)data[pos >> 16]];
#endif
}

/* The same where a sample repeats or ends. Returns the new place, or
   0xFFFFFFFF at the end */
static ULONG MixEnd(WORD *to, const struct Sample *sample, const WORD *row, ULONG pos, ULONG step) {
	ULONG end = (ULONG)sample->length << 16, loop = (ULONG)sample->loop << 16;
	LONG i;

	for(i = 0; i < SYNTH_STEP; i++) {
		to[i] += row[(UBYTE)sample->data[pos >> 16]];
		pos += step;
		if(pos < end) continue;
		if(!loop) return 0xFFFFFFFF;
		// (a step is never as long as a loop)
		pos -= loop;
	}
	return pos;
}

/* For 16 bits: values in between, and the volume goes from one amplitude to
   the next. Returns the new place, or 0xFFFFFFFF at the end */
static ULONG MixFine(LONG *to, const struct Sample *sample, ULONG from, ULONG until, ULONG pos, ULONG step) {
	ULONG end = (ULONG)sample->length << 16, loop = (ULONG)sample->loop << 16;
	const BYTE *data = sample->data;
	LONG amplitude = from << 15, change = ((LONG)until - (LONG)from) * (32768 / SYNTH_STEP);
	LONG i, a, b;
	UWORD index;

	for(i = 0; i < SYNTH_STEP; i++) {
		index = pos >> 16;
		a = data[index];
		if(++index >= sample->length) index -= loop ? sample->loop : 1;
		b = data[index];
		a = a * 256 + MulS(b - a, (UBYTE)(pos >> 8));
		amplitude += change;
		to[i] += MulS(a, amplitude >> 15) >> 11;
		pos += step;
		if(pos < end) continue;
		if(!loop) return 0xFFFFFFFF;
		pos -= loop;
	}
	return pos;
}

/* --- notes --- */

static ULONG StepOf(struct Synth *s, struct SynthVoice *v, LONG pitch) {
	ULONG ratio, step;
	LONG octave = 0, semitone;

	// 1/256 semitones; without a division
	if(pitch < 0) pitch = 0;
	while(pitch >= 12 * 256) {
		pitch -= 12 * 256;
		octave++;
	}
	semitone = pitch >> 8;
	ratio = semitones[semitone];
	ratio += MulU(semitones[semitone + 1] - ratio, pitch & 255) >> 8;
	octave = 15 + 8 - octave - v->sample->cycle;
	step = MulU(s->pitch, ratio);
	step = octave >= 0 ? step >> octave : 0xFFFFFFFF;
	return step > (ULONG)15 << 16 ? (ULONG)15 << 16 : step;
}

static void SetPitch(struct Synth *s, struct SynthVoice *v) {
	LONG pitch;

	// Drums were made for the rate
	if(!v->sample->cycle) {
		v->base = v->step = 65536;
		return;
	}
	pitch = ((LONG)(v->note + 12 * v->patch->octave) << 8) + s->channel[v->channel].bend;
	v->base = v->step = StepOf(s, v, pitch);
}

static void SetGain(struct Synth *s, struct SynthVoice *v) {
	struct Channel *c = &s->channel[v->channel];
	ULONG gain;

	gain = MulU(v->velocity, c->control[7]);			// 14 bits
	gain = MulU(gain, c->control[11]) >> 7;
	gain = MulU(gain, s->master) >> 7;
	gain = MulU(gain, v->patch->gain) >> 6;
	gain = MulU(gain, v->sample->loudness) >> 6;
	v->gain = gain > 16383 ? 16383 : gain;
}

static void SetPan(struct Synth *s, struct SynthVoice *v) {
	LONG pan = s->channel[v->channel].control[10], drum = 0;

	if(v->channel == SYNTH_DRUMS && SynthDrum(v->note, &drum)) pan += drum * 40;
	v->bus = !s->stereo || (pan > 42 && pan < 86) ? 0 : pan <= 42 ? 1 : 2;
}

/* What is taken away in each SYNTH_STEP, for a time in 10 ms */
static UWORD Decay(struct Synth *s, ULONG time) {
	ULONG part;

	// The level is the square root, so it needs twice the time
	part = 65536 / 2 * 100 / s->rate * SYNTH_STEP;
	part = time ? part / time : 65535;
	return part > 65535 ? 65535 : part < 1 ? 1 : part;
}

static void Release(struct SynthVoice *v) {
	v->held = 0;
	// A drum plays to its end
	if(v->channel != SYNTH_DRUMS) v->phase = VOICE_RELEASE;
}

static void Free(struct SynthVoice *v) {
	v->phase = VOICE_FREE;
}

/* A voice for a new note: a free one, else one that is missed least */
static struct SynthVoice *TakeVoice(struct Synth *s) {
	struct SynthVoice *v, *best = NULL;
	ULONG value, least = 0xFFFFFFFF;
	LONG i;

	for(i = 0; i < s->maxVoices; i++) {
		v = &s->voice[i];
		if(v->phase == VOICE_FREE) return v;
		value = MulU(v->level, v->gain) >> 10;
		if(v->phase != VOICE_RELEASE) value += 1 << 19;
		// The one that has begun just now may be the first of a chord
		if(v->phase == VOICE_ATTACK) value += 1 << 19;
		if(v->channel == SYNTH_DRUMS) value >>= 1;
		if(value < least) {
			least = value;
			best = v;
		}
	}
	return best;
}

static struct Sample *GetSample(struct Synth *s, LONG program, LONG note, LONG drum, LONG *made) {
	const struct Patch *patch;
	struct Sample *sample;
	LONG zone, i, pan;

	if(drum) {
		if(!SynthDrum(note, &pan)) return NULL;
		sample = &s->drum[note];
		if(!sample->data) *made = SynthMakeDrum(s, sample, note);
		return sample->data ? sample : NULL;
	}
	patch = &SynthPatches[program];
	note += 12 * patch->octave;
	for(zone = SYNTH_ZONES - 1; zone > 0 && note < SynthZones[zone]; zone--) ;
	sample = &s->sample[program][zone];
	if(!sample->data) *made = SynthMakeSample(s, sample, patch, zone);
	if(sample->data) return sample;
	// No memory: one that is there already is better than nothing
	for(i = 1; i < SYNTH_ZONES; i++) {
		if(zone - i >= 0 && s->sample[program][zone - i].data) return &s->sample[program][zone - i];
		if(zone + i < SYNTH_ZONES && s->sample[program][zone + i].data) return &s->sample[program][zone + i];
	}
	for(i = 0; i < 128 * SYNTH_ZONES; i++)
		if(s->sample[i >> 2][i & 3].data) return &s->sample[i >> 2][i & 3];
	return NULL;
}

LONG SynthPrepare(struct Synth *s, LONG program, LONG note, LONG drum) {
	LONG made = 0;

	GetSample(s, program & 127, note & 127, drum, &made);
	return made;
}

static void NoteOff(struct Synth *s, LONG channel, LONG note) {
	struct SynthVoice *v, *end = s->voice + SYNTH_VOICES;

	for(v = s->voice; v < end; v++) {
		if(v->phase == VOICE_FREE || v->phase == VOICE_RELEASE || v->channel != channel || v->note != note) continue;
		if(s->channel[channel].control[64] >= 64) v->held = 1;
		else Release(v);
	}
}

/* Drums that end each other: the hi-hats and some more */
static LONG Group(LONG note) {
	switch(note) {
		case 42: case 44: case 46: return 1;
		case 71: case 72: return 2;
		case 73: case 74: return 3;
		case 78: case 79: return 4;
		case 80: case 81: return 5;
	}
	return 0;
}

static void NoteOn(struct Synth *s, LONG channel, LONG note, LONG velocity) {
	struct Channel *c = &s->channel[channel];
	struct SynthVoice *v, *end = s->voice + SYNTH_VOICES;
	struct Sample *sample;
	const struct Patch *patch;
	LONG drum = channel == SYNTH_DRUMS, made, group, pan;
	ULONG time;

	sample = GetSample(s, c->program, note, drum, &made);
	if(!sample) return;
	patch = drum ? SynthDrum(note, &pan) : &SynthPatches[c->program];
	// The same key again; and an open hi-hat is closed
	group = drum ? Group(note) : 0;
	for(v = s->voice; v < end; v++) {
		if(v->phase == VOICE_FREE || v->channel != channel) continue;
		if(group ? Group(v->note) == group : !drum && v->note == note) {
			v->phase = VOICE_RELEASE;
			v->held = 0;
			if(drum) v->release = Decay(s, 2);
		}
	}
	v = TakeVoice(s);
	v->channel = channel;
	v->note = note;
	v->velocity = velocity;
	v->held = 0;
	v->program = c->program;
	v->sample = sample;
	v->patch = patch;
	v->pos = 0;
	v->lfo = 0;
	v->age = 0;
	v->phase = VOICE_ATTACK;
	v->level = 0;
	v->amplitude = 0;
	// 5 ms are this many steps
	time = MulU(patch->attack, s->rate / 200) / SYNTH_STEP;
	v->attack = time < 2 ? 32767 : 32767 / time;
	v->sustain = MulU(patch->sustain, 511);
	// High notes are shorter
	time = patch->decay;
	if(time && !drum) time = (MulU(time, 140 - note) >> 6) + 1;
	v->decay = time ? Decay(s, time) : 0;
	v->release = Decay(s, patch->release);
	SetGain(s, v);
	SetPitch(s, v);
	SetPan(s, v);
	// Higher than half of the rate it would be another, wrong note
	if(!drum && v->base >= (ULONG)32768 << sample->cycle) Free(v);
}

/* --- messages --- */

static void ForChannel(struct Synth *s, LONG channel, void (*what)(struct Synth *, struct SynthVoice *)) {
	LONG i;

	for(i = 0; i < SYNTH_VOICES; i++)
		if(s->voice[i].phase != VOICE_FREE && s->voice[i].channel == channel) what(s, &s->voice[i]);
}

static void ResetControllers(struct Channel *c) {
	c->control[1] = 0;
	c->control[11] = 127;
	c->control[64] = 0;
	c->control[98] = c->control[99] = c->control[100] = c->control[101] = 127;
	c->pressure = 0;
	c->bend = 0;
	c->bendValue = 8192;
}

static void EndNotes(struct Synth *s, LONG channel, LONG hard) {
	struct SynthVoice *v, *end = s->voice + SYNTH_VOICES;

	for(v = s->voice; v < end; v++) {
		if(v->phase == VOICE_FREE || (channel >= 0 && v->channel != channel)) continue;
		if(hard) Free(v);
		else if(channel >= 0 && s->channel[channel].control[64] >= 64) v->held = 1;
		else Release(v);
	}
}

void SynthSilence(struct Synth *s, LONG hard) {
	LONG i;

	for(i = 0; i < SYNTH_CHANNELS; i++) s->channel[i].control[64] = 0;
	EndNotes(s, -1, hard);
}

static void Reset(struct Synth *s) {
	LONG i, j;

	s->master = 127;
	for(i = 0; i < SYNTH_CHANNELS; i++) {
		struct Channel *c = &s->channel[i];
		for(j = 0; j < 128; j++) c->control[j] = 0;
		c->program = c->bank = 0;
		c->control[7] = 100;
		c->control[10] = 64;
		c->bendRange = 2;
		ResetControllers(c);
	}
}

static void ControlChange(struct Synth *s, LONG channel, LONG number, LONG value) {
	struct Channel *c = &s->channel[channel];
	struct SynthVoice *v, *end = s->voice + SYNTH_VOICES;

	if(number < 120) c->control[number] = value;
	switch(number) {
		case 0:
			c->bank = value;
			break;
		case 6:
			// Registered parameter 0: the range of the pitch wheel
			if(!c->control[100] && !c->control[101]) c->bendRange = value > 24 ? 24 : value;
			break;
		case 7:
		case 11:
			ForChannel(s, channel, SetGain);
			break;
		case 10:
			ForChannel(s, channel, SetPan);
			break;
		case 64:
			if(value >= 64) break;
			for(v = s->voice; v < end; v++)
				if(v->phase != VOICE_FREE && v->channel == channel && v->held) Release(v);
			break;
		case 98:
		case 99:
			// Others follow, not the registered ones
			c->control[100] = c->control[101] = 127;
			break;
		case 120:
			EndNotes(s, channel, 1);
			break;
		case 121:
			ResetControllers(c);
			for(v = s->voice; v < end; v++)
				if(v->phase != VOICE_FREE && v->channel == channel && v->held) Release(v);
			ForChannel(s, channel, SetGain);
			ForChannel(s, channel, SetPitch);
			break;
		case 123:
		case 124:
		case 125:
		case 126:
		case 127:
			EndNotes(s, channel, 0);
			break;
	}
}

void SynthMessage(struct Synth *s, ULONG message) {
	LONG status = message & 0xF0, channel = message & 15;
	LONG a = message >> 8 & 127, b = message >> 16 & 127, i;
	struct Channel *c = &s->channel[channel];

	switch(status) {
		case 0x90:
			if(b) {
				NoteOn(s, channel, a, b);
				break;
			}
			// fall through
		case 0x80:
			NoteOff(s, channel, a);
			break;
		case 0xB0:
			ControlChange(s, channel, a, b);
			break;
		case 0xC0:
			c->program = a;
			break;
		case 0xD0:
			c->pressure = a;
			break;
		case 0xE0:
			c->bendValue = b << 7 | a;
			c->bend = ((LONG)(c->bendValue - 8192) * c->bendRange) >> 5;
			ForChannel(s, channel, SetPitch);
			break;
		case 0xF0:
			if((message & 255) == SYNTH_RESET) {
				SynthSilence(s, 1);
				Reset(s);
			}
			else if((message & 255) == SYNTH_MASTER) {
				s->master = a;
				for(i = 0; i < SYNTH_CHANNELS; i++) ForChannel(s, i, SetGain);
			}
			break;
	}
}

/* --- frames --- */

static inline LONG Limit(WORD x) {
	return x < -2048 ? -2048 : x > 2047 ? 2047 : x;
}

/* The envelope and the vibrato go on. Returns the row for the volume, 0 for
   silence, -1 at the end */
static LONG Envelope(struct Synth *s, struct SynthVoice *v) {
	struct Channel *c = &s->channel[v->channel];
	LONG level = v->level, depth, row;

	switch(v->phase) {
		case VOICE_ATTACK:
			level += v->attack;
			if(level >= 32767) {
				level = 32767;
				v->phase = VOICE_DECAY;
			}
			break;
		case VOICE_DECAY:
			if(!v->decay || level <= v->sustain) break;
			level -= MulU(level, v->decay) >> 16;
			// (the last steps would be 0)
			level -= 1;
			if(level < v->sustain) level = v->sustain;
			break;
		case VOICE_RELEASE:
			level -= (MulU(level, v->release) >> 16) + 1;
			break;
	}
	if(level < 600 && v->phase != VOICE_ATTACK) return -1;
	v->level = level;

	// The wheel, the pressure and what belongs to the instrument
	if(v->age < 65535) v->age++;
	depth = v->sample->cycle ? (c->control[1] + (c->pressure >> 1)) >> 1 : 0;
	if(v->patch->vibrato && v->age > 24 && v->sample->cycle) depth += v->patch->vibrato;
	if(depth) {
		LONG wave;
		v->lfo += s->lfoStep;
		wave = (WORD)v->lfo >> 7;		// -256 to 255
		if(wave < 0) wave = -wave;
		wave -= 128;				// -128 to 128
		wave = (WORD)wave * (WORD)depth >> 7;
		// 1/100 of a semitone is about 1/1731
		v->step = v->base + (((WORD)(v->base >> 8) * (WORD)wave * 19) >> 7);
	}
	else v->step = v->base;
	row = MulU(level >> 1, v->gain) >> 22;
	// Nobody hears the rest
	return row < 3 && v->phase == VOICE_RELEASE ? -1 : row;
}

static void Voice(struct Synth *s, struct SynthVoice *v) {
	LONG row = Envelope(s, v);
	ULONG pos, end;

	if(row < 0) {
		Free(v);
		return;
	}
	pos = v->pos;
	end = pos + v->step * SYNTH_STEP;
	if(end < (ULONG)v->sample->length << 16) {
		if(row) Mix(s->mix[v->bus], v->sample->data, s->table[row], pos, v->step);
		v->pos = end;
	}
	else {
		v->pos = MixEnd(s->mix[v->bus], v->sample, s->table[row], pos, v->step);
		if(v->pos == 0xFFFFFFFF) Free(v);
	}
}

void SynthRender(struct Synth *s, BYTE *left, BYTE *right, LONG frames) {
	const BYTE *clip = s->clip + 2048;
	struct SynthVoice *v, *end = s->voice + s->maxVoices;
	LONG i, active, sides;
	ULONG *clear;

	for(; frames >= SYNTH_STEP; frames -= SYNTH_STEP) {
		active = sides = 0;
		for(v = s->voice; v < end; v++) if(v->phase != VOICE_FREE) {
			active++;
			if(v->bus) sides = 1;
		}
		s->active = active;
		if(!active) {
			for(i = SYNTH_STEP; i > 0; i--) *left++ = 0;
			if(s->stereo) for(i = SYNTH_STEP; i > 0; i--) *right++ = 0;
			continue;
		}
		clear = (ULONG *)s->mix[0];
		for(i = (sides ? 3 : 1) * SYNTH_STEP * sizeof(WORD) / sizeof(ULONG); i > 0; i--) *clear++ = 0;
		for(v = s->voice; v < end; v++) if(v->phase != VOICE_FREE) Voice(s, v);

		if(!sides) {
			WORD *m = s->mix[0];
			for(i = SYNTH_STEP / 4; i > 0; i--) {
				*left++ = clip[*m++ >> 4];
				*left++ = clip[*m++ >> 4];
				*left++ = clip[*m++ >> 4];
				*left++ = clip[*m++ >> 4];
			}
			if(s->stereo) for(i = 0; i < SYNTH_STEP; i++) *right++ = left[i - SYNTH_STEP];
		}
		else {
			// Left is a bit on the right side, too
			WORD *m = s->mix[0], *l = s->mix[1], *r = s->mix[2], a, b, c;
			for(i = SYNTH_STEP; i > 0; i--) {
				a = *l++ >> 4;
				b = *r++ >> 4;
				c = *m++ >> 4;
				*left++ = clip[Limit(c + a + (b >> 2))];
				*right++ = clip[Limit(c + b + (a >> 2))];
			}
		}
	}
}

/* --- frames with 16 bits --- */

static void VoiceFine(struct Synth *s, struct SynthVoice *v) {
	LONG row = Envelope(s, v);
	ULONG amplitude = 0;

	// (the last step goes down to 0). What a row does is row * row / 384; this
	// has 256 times as many of them
	if(row >= 0) {
		amplitude = MulU(v->level >> 1, v->gain) >> 14;
		amplitude = MulU(amplitude, amplitude) / 384 >> 5;
	}
	v->pos = MixFine(s->fine[v->bus], v->sample, v->amplitude, amplitude, v->pos, v->step);
	v->amplitude = amplitude;
	if(row < 0 || v->pos == 0xFFFFFFFF) Free(v);
}

/* The curve of clip[] with 16 bits */
static WORD Round(LONG x) {
	LONG y = x < 0 ? -x : x;

	y = (y >> 4) * 5 >> 2;
	if(y > 72 * 256) {
		// (at most 32000 << 8 / 16 with all voices: this fits)
		y = (y - 72 * 256) >> 4;
		if(y > 100000) y = 100000;
		y = 72 * 256 + (ULONG)y * (54 * 256) / (y + 90 * 16);
	}
	return x < 0 ? -y : y;
}

void SynthRenderFine(struct Synth *s, BYTE **high, UBYTE **low, LONG frames) {
	struct SynthVoice *v, *end = s->voice + s->maxVoices;
	BYTE *left = high[0], *right = high[1];
	UBYTE *leftLow = low[0], *rightLow = low[1];
	LONG i, active, *clear, *m, *l, *r;
	WORD x;

	for(; frames >= SYNTH_STEP; frames -= SYNTH_STEP) {
		active = 0;
		clear = s->fine[0];
		for(i = 3 * SYNTH_STEP; i > 0; i--) *clear++ = 0;
		for(v = s->voice; v < end; v++) if(v->phase != VOICE_FREE) {
			active++;
			VoiceFine(s, v);
		}
		s->active = active;
		m = s->fine[0];
		l = s->fine[1];
		r = s->fine[2];
		for(i = SYNTH_STEP; i > 0; i--, m++, l++, r++) {
			// Left is a bit on the right side, too
			x = Round(*m + *l + (*r >> 2));
			*left++ = x >> 8;
			*leftLow++ = x;
			x = Round(*m + *r + (*l >> 2));
			*right++ = x >> 8;
			*rightLow++ = x;
		}
	}
}

/* --- begin and end --- */

void SynthInit(struct Synth *s, ULONG rate, LONG stereo, LONG voices) {
	ULONG *p = (ULONG *)s;
	ULONG i;
	LONG row, x, y, sum, step;

	// (up to the tables)
	for(i = offsetof(struct Synth, table) / sizeof(ULONG); i > 0; i--) *p++ = 0;
	s->rate = rate;
	s->stereo = stereo;
	s->maxVoices = voices < 1 ? 1 : voices > SYNTH_VOICES ? SYNTH_VOICES : voices;
	s->seed = 0x12345678;
	// Note 0 has 8.1758 Hz. This is the step for waves of 256 frames
	s->pitch = 535808 * 256UL / rate;
	s->lfoStep = 5632UL * SYNTH_STEP * 64 / rate;
	// The squares of the rows. 24 voices as loud as possible still fit into a
	// WORD
	for(row = 0; row < SYNTH_ROWS; row++) {
		WORD *up = s->table[row], *down = up + 256;
		step = ((LONG)(row * row) * (65536 / 128) + 2) / 3;	// of 65536, for a sample of 1
		for(x = 0, sum = 0; x < 128; x++, sum += step) *up++ = sum >> 16;
		for(x = 0, sum = step; x < 128; x++, sum += step) *--down = -(sum >> 16);
	}
	// Loud places get rounder instead of being cut off
	for(x = 0, row = 0; x < 2048; x++) {
		y = (WORD)x * 5 >> 2;
		// (these divisions take long: they need not be exact)
		if(y > 72) {
			if(x < 512 || !(x & 15)) row = 72 + (y - 72) * 54 / (y - 72 + 90);
			y = row;
		}
		s->clip[2048 + x] = y;
		s->clip[2047 - x] = -y;
	}
	Reset(s);
}

void SynthClose(struct Synth *s) {
	LONG i, j;

	for(i = 0; i < 128; i++) {
		for(j = 0; j < SYNTH_ZONES; j++) if(s->sample[i][j].data) SynthFree(s->sample[i][j].data);
		if(s->drum[i].data) SynthFree(s->drum[i].data);
	}
}
