/*
 * File:    java-sound/soundserver.c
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
 * The process that plays all the sounds, see soundserver.h
 */

#include <exec/types.h>
#include <exec/memory.h>
#include <exec/errors.h>
#include <exec/execbase.h>
#include <exec/semaphores.h>
#include <dos/dos.h>
#include <dos/dostags.h>
#include <devices/audio.h>
#include <devices/ahi.h>
#include <devices/timer.h>
#include <hardware/custom.h>

#include <proto/exec.h>
#include <proto/dos.h>
#include <proto/timer.h>
#ifdef JA_NATIVE_PPC
#include <clib/alib_protos.h>
#endif

#include "config.h"
#include "soundserver.h"

/* opened by the library */
extern struct ExecBase *SysBase;
extern struct DosLibrary *DOSBase;

#define SERVER_STACK	8192
#define SERVER_PRIORITY	10	/* above programs, below the input.device */
#define TICK_MICROS	50000	/* for silent voices and short streams */

/* What the process works with, in its stack */
struct Server {
	struct MsgPort	*port;		/* requests */
	struct MsgPort	*audioPort;	/* buffers that were played */
	struct MsgPort	*controlPort;
	struct IOAudio	control;	/* everything but CMD_WRITE */
	struct AHIRequest ahi;
	LONG		ahiOpen;	/* instead of audio.device */
	struct timerequest timer;
	LONG		timerOpen;
	LONG		timerRuns;
	struct MinList	voices;
	struct MinList	waiting;	/* requests */
	LONG		lastNumber;
	ULONG		lastOrder;
	ULONG		freed[4];	/* for each channel: E clock when it stopped ... */
	ULONG		freedPeriod[4];	/* ... and how it was playing, 0: long ago */
};

static struct SignalSemaphore startLock;	/* for the three below */
static struct MsgPort *serverPort;		/* NULL: no process */
static struct Task *starter;
static LONG startSignal;

#define FOR_VOICES(s, v, n) \
	for(v = (struct Voice *)(s)->voices.mlh_Head; (n = (struct Voice *)v->node.mln_Succ) != NULL; v = n)
#define FOR_WAITING(s, r, n) \
	for(r = (struct SoundRequest *)(s)->waiting.mlh_Head; (n = (struct SoundRequest *)r->message.mn_Node.ln_Succ) != NULL; r = n)

void SoundInit(void) {
	InitSemaphore(&startLock);
	serverPort = NULL;
}

static void InitList(struct MinList *list) {
	list->mlh_Head = (struct MinNode *)&list->mlh_Tail;
	list->mlh_Tail = NULL;
	list->mlh_TailPred = (struct MinNode *)&list->mlh_Head;
}

static void Clear(void *data, LONG size) {
	UBYTE *p = data;

	while(size-- > 0) *p++ = 0;
}

void FreeVoice(struct Voice *v) {
	if(v->data[1] != v->data[0]) FreeVec(v->data[1]);
	FreeVec(v->data[0]);
	if(v->low[1] != v->low[0]) FreeVec(v->low[1]);
	FreeVec(v->low[0]);
	FreeVec(v);
}

/* --- audio.device --- */

/*
 * MorphOS has an audio.device, too, but there a buffer begins only with the
 * next buffer of the mixer, about 20 ms apart: between two of ours there is
 * a gap each time. So we use its ahi.device there, which goes on with a
 * linked request without a gap. It mixes itself, thus every voice gets a
 * place, and the volume is already in the 16 bit samples (Voice.wide).
 *
 * AmigaOS 4 has no audio.device on machines without the Amiga's own sound
 * chip, but it has ahi.device. petunia.library, its 68k emulation, is a part
 * of its Kickstart.
 */

LONG SoundFine(void) {
#ifdef JA_NATIVE_PPC
	return 1;
#else
	return FindResident((STRPTR)"MorphOS") != NULL || FindResident((STRPTR)"petunia.library") != NULL;
#endif
}

/* CMD_WRITE with the flags as they are, which SendIO() would clear */
static void Begin(struct IORequest *io) {
#ifdef JA_NATIVE_PPC
	BeginIO(io);
#else
	register struct IORequest *a1 __asm("a1") = io;
	register struct Device *a6 __asm("a6") = io->io_Device;

	__asm__ volatile("jsr -30(%%a6)" : "+r"(a1) : "r"(a6) : "d0", "d1", "a0", "cc", "memory");
#endif
}

static LONG Control(struct Server *s, struct Voice *v, UWORD command, ULONG mask, UBYTE flags) {
	struct IORequest *io = (struct IORequest *)&s->control;

	if(s->ahiOpen) return 0;
	s->control.ioa_Request.io_Command = command;
	s->control.ioa_Request.io_Flags = flags | IOF_QUICK;
	s->control.ioa_Request.io_Unit = (struct Unit *)mask;
	s->control.ioa_AllocKey = v->key;
	io->io_Message.mn_Node.ln_Type = NT_MESSAGE;
	Begin(io);
	if(!(io->io_Flags & IOF_QUICK)) WaitIO(io);
	return io->io_Error;
}

/* Tries to get one of the combinations of channels */
static ULONG TakeChannels(struct Server *s, struct Voice *v, UBYTE *masks, LONG count) {
	v->key = 0;
	s->control.ioa_Request.io_Message.mn_Node.ln_Pri = 0;
	s->control.ioa_Data = masks;
	s->control.ioa_Length = count;
	if(Control(s, v, ADCMD_ALLOCATE, 0, ADIOF_NOWAIT)) return 0;
	v->key = s->control.ioa_AllocKey;
	return (ULONG)s->control.ioa_Request.io_Unit & 15;
}

/* What a channel plays at once. With one channel for both sides the louder
   one counts */
static UWORD Volume(struct Voice *v, LONG side) {
	UWORD volume = v->volume[side];

	if(!v->mask[side ^ 1] && v->volume[side ^ 1] > volume) volume = v->volume[side ^ 1];
	return volume;
}

static void SetVolume(struct Server *s, struct Voice *v) {
	LONG side;

	for(side = 0; side < 2; side++) {
		if(!v->mask[side]) continue;
		s->control.ioa_Period = v->period;
		s->control.ioa_Volume = Volume(v, side);
		Control(s, v, ADCMD_PERVOL, v->mask[side], ADIOF_PERVOL);
	}
}

/* --- what a voice has to play --- */

static ULONG Clock(struct Server *s) {
	struct EClockVal now;
	struct Device *TimerBase = s->timer.tr_node.io_Device;

	ReadEClock(&now);
	return now.ev_lo;
}

/* The colour clock, which the periods count, is five E clocks */
static ULONG FramesSince(struct Server *s, struct Voice *v) {
	ULONG passed = Clock(s) - v->stamp;

	// (after a long time the clip has ended anyway)
	if(passed > 0x20000000) passed = 0x20000000;
	return passed * 5 / v->period;
}

/* The frames that come in one piece */
static ULONG Piece(struct Voice *v) {
	ULONG left, room;

	if(v->stream) {
		left = v->written - v->pos;
		room = v->size - (v->pos & (v->size - 1));
		return left < room ? left : room;
	}
	return (v->loops && v->pos < v->loopEnd ? v->loopEnd : v->length) - v->pos;
}

/* AHI repeats frames for its own, higher rate, which can be heard as a hiss.
   This puts the middle in front of each frame, from the end to the beginning */
static void Between(struct Voice *v, WORD *data, ULONG frames) {
	WORD *from = data + 2 * frames, *to = data + 4 * frames, left, right;
	WORD lastLeft, lastRight;

	left = from[-2];
	right = from[-1];
	lastLeft = v->last[0];
	lastRight = v->last[1];
	v->last[0] = left;
	v->last[1] = right;
	for(; frames > 0; frames--) {
		WORD l = left, r = right;
		from -= 2;
		left = frames > 1 ? from[-2] : lastLeft;
		right = frames > 1 ? from[-1] : lastRight;
		*--to = r;
		*--to = l;
		*--to = ((LONG)r + right) >> 1;
		*--to = ((LONG)l + left) >> 1;
	}
}

/* Goes on, without (to == NULL) or with copying. Returns the frames */
static ULONG Advance(struct Voice *v, BYTE **to, ULONG frames) {
	ULONG done = 0, n, i, from;
	LONG side;

	while(done < frames && (n = Piece(v)) > 0) {
		if(n > frames - done) n = frames - done;
		if(to && v->wide) {
			from = v->stream ? v->pos & (v->size - 1) : v->pos;
			BYTE *a = v->data[0] + from, *b = v->data[1] + from;
			WORD *d = (WORD *)to[0] + (v->twice ? 4 : 2) * done;
			WORD left = v->volume[0], right = v->volume[1];
			if(v->low[0]) {
				UBYTE *e = v->low[0] + from, *f = v->low[1] + from;
				for(i = n; i > 0; i--) {
					*d++ = (LONG)(WORD)(*a++ * 256 + *e++) * left >> 6;
					*d++ = (LONG)(WORD)(*b++ * 256 + *f++) * right >> 6;
				}
			}
			else for(left *= 4, right *= 4, i = n; i > 0; i--) {
				*d++ = *a++ * left;
				*d++ = *b++ * right;
			}
			if(v->twice) Between(v, (WORD *)to[0] + 4 * done, n);
		}
		else if(to) {
			from = v->stream ? v->pos & (v->size - 1) : v->pos;
			if(!to[1] && v->data[1] != v->data[0]) {
				// Both sides through one channel
				BYTE *a = v->data[0] + from, *b = v->data[1] + from, *d = to[0] + done;
				for(i = n; i > 0; i--) *d++ = (*a++ + *b++) >> 1;
			}
			else for(side = 0; side < 2; side++)
				if(to[side] && (!side || to[1] != to[0])) CopyMem(v->data[side] + from, to[side] + done, n);
		}
		done += n;
		v->pos += n;
		if(!v->stream && v->loops && v->pos == v->loopEnd) {
			v->pos = v->loopStart;
			if(v->loops > 0) v->loops--;
		}
	}
	return done;
}

/* --- playing --- */

static struct Voice *Find(struct Server *s, LONG number) {
	struct Voice *v, *n;

	FOR_VOICES(s, v, n) if(v->number == number) return v;
	return NULL;
}

static void Answer(struct SoundRequest *r, LONG result) {
	r->result = result;
	ReplyMsg(&r->message);
}

/* Answers what waits for a voice, if that is possible now or if there is an
   error */
static void Wake(struct Server *s, struct Voice *v, LONG error) {
	struct SoundRequest *r, *n;
	ULONG room;

	FOR_WAITING(s, r, n) {
		if(r->number != v->number || r->command == SOUND_NEXTEND) continue;
		if(!error) {
			if(r->command == SOUND_DRAIN) {
				if(v->started && (v->playing || (v->stream && v->written != v->pos))) continue;
				r->voice = v;
				r->result = 0;
			}
			else {
				// (not for every few frames)
				room = v->size - (v->written - (ULONG)v->length);
				if(room < v->chunk / 2 && room < (ULONG)r->value) continue;
				r->voice = v;
				r->result = room;
			}
		}
		else r->result = error;
		Remove((struct Node *)r);
		ReplyMsg(&r->message);
	}
}

/* A watched clip has ended: tells it to the thread that waits for that */
static void Report(struct Server *s) {
	struct SoundRequest *r, *nr;
	struct Voice *v, *nv;

	FOR_WAITING(s, r, nr) {
		if(r->command != SOUND_NEXTEND) continue;
		FOR_VOICES(s, v, nv) {
			if(!v->ended || !v->watched || v->owner != r->owner) continue;
			v->ended = 0;
			Remove((struct Node *)r);
			Answer(r, v->number);
			break;
		}
	}
}

/* Channels that were just stopped */
static void Stopped(struct Server *s, ULONG mask, ULONG period) {
	LONG i;

	for(i = 0; i < 4; i++) if(mask & (1 << i)) {
		s->freed[i] = Clock(s);
		s->freedPeriod[i] = period;
	}
}

/* A channel looks at its DMA bit only between two words (two samples). When
   it is switched on again before that, it plays the old buffer to the end
   first. At 8000 Hz this waits for half a millisecond */
static void WaitStopped(struct Server *s, ULONG mask) {
	LONG i;

	if(s->ahiOpen) return;
	for(i = 0; i < 4; i++) if((mask & (1 << i)) && s->freedPeriod[i]) {
		// two words, and some lines of the screen; an E clock is five periods
		ULONG ticks = s->freedPeriod[i] * 4 / 5 + 100;
		while(Clock(s) - s->freed[i] < ticks) ;
		s->freedPeriod[i] = 0;
	}
}

/* Gives the channels back and the chip RAM. Nothing may be out */
static void FreeChannels(struct Server *s, struct Voice *v) {
	ULONG mask = v->mask[0] | v->mask[1];

	if(mask) {
		Stopped(s, mask, v->period);
		Control(s, v, ADCMD_FREE, mask, 0);
	}
	v->mask[0] = v->mask[1] = 0;
	if(v->chip) FreeMem(v->chip, v->chipSize);
	v->chip = NULL;
}

/* Ends one or both sides (3) at once */
static void Abort(struct Voice *v, LONG sides) {
	LONG i, slot, side;
	struct IORequest *io;

	for(i = 1; i >= 0; i--) {
		slot = v->current ^ i;	// the one that has not begun first
		if(!v->slots[slot].busy) continue;
		for(side = 0; side < 2; side++) {
			if(!v->mask[side] || !(sides & (1 << side))) continue;
			io = (struct IORequest *)&v->slots[slot].io[side];
			if(!io->io_Command) continue;
			if(!CheckIO(io)) AbortIO(io);
			WaitIO(io);
			io->io_Command = 0;
			v->slots[slot].busy--;
		}
	}
}

/* Stops, so that it can go on at this place */
static void Pause(struct Server *s, struct Voice *v) {
	ULONG frames;
	struct Slot *slot = &v->slots[v->current];

	if(!v->playing) return;
	frames = FramesSince(s, v);
	if(!v->silent) {
		if(frames > (ULONG)slot->frames) frames = slot->frames;
		Abort(v, 3);
		FreeChannels(s, v);
		v->pos = slot->pos;
		v->loops = slot->loops;
	}
	v->total += Advance(v, NULL, frames);
	v->length = v->stream ? v->pos : v->length;
	v->playing = v->silent = 0;
}

static void RemoveVoice(struct Server *s, struct Voice *v) {
	Wake(s, v, SOUND_ERROR_CLOSED);
	Pause(s, v);
	Remove((struct Node *)v);
	FreeVoice(v);
}

/* There is nothing more to play. The voice may be gone afterwards */
static void Ended(struct Server *s, struct Voice *v) {
	FreeChannels(s, v);
	v->playing = v->silent = 0;
	if(!v->stream) {
		v->started = 0;
		v->ended = 1;
	}
	if(v->detached) {
		RemoveVoice(s, v);
		return;
	}
	Wake(s, v, 0);
	Report(s);
}

/* The same for ahi.device. fresh: nothing is playing that it has to follow */
static void QueueWide(struct Voice *v, struct MsgPort *port, LONG number, LONG fresh) {
	struct Slot *slot = &v->slots[number];
	struct AHIRequest *io = &slot->io[0].ahi;

	slot->io[0].voice = v;
	slot->io[0].slot = number;
	io->ahir_Std.io_Message.mn_ReplyPort = port;
	io->ahir_Std.io_Message.mn_Length = sizeof(struct SoundIO);
	io->ahir_Std.io_Message.mn_Node.ln_Type = NT_MESSAGE;
	io->ahir_Std.io_Command = CMD_WRITE;
	io->ahir_Std.io_Flags = 0;
	io->ahir_Std.io_Error = 0;
	io->ahir_Std.io_Data = slot->data[0];
	io->ahir_Std.io_Length = slot->frames * (v->twice ? 8 : 4);
	io->ahir_Std.io_Offset = 0;
	io->ahir_Type = AHIST_S16S;
	io->ahir_Frequency = v->twice ? 2 * v->rate : v->rate;
	io->ahir_Volume = 0x10000;
	io->ahir_Position = 0x8000;
	io->ahir_Link = fresh ? NULL : &v->slots[number ^ 1].io[0].ahi;
	slot->busy++;
	SendIO((struct IORequest *)io);
}

/* Sends a slot to the channels. fresh: with period and volume, what is
   queued behind another one keeps those */
static void Queue(struct Voice *v, struct MsgPort *port, LONG number, LONG fresh) {
	struct Slot *slot = &v->slots[number];
	struct IOAudio *io;
	LONG side, length = slot->frames;

	if(v->wide) {
		QueueWide(v, port, number, fresh);
		return;
	}
	// The hardware plays words
	if(length & 1) {
		for(side = 0; side < 2; side++) if(v->mask[side]) slot->data[side][length] = 0;
		length++;
	}
	for(side = 0; side < 2; side++) {
		if(!v->mask[side]) continue;
		io = &slot->io[side].io;
		slot->io[side].voice = v;
		slot->io[side].slot = number;
		io->ioa_Request.io_Command = CMD_WRITE;
		io->ioa_Request.io_Flags = fresh ? ADIOF_PERVOL : 0;
		io->ioa_Request.io_Unit = (struct Unit *)v->mask[side];
		io->ioa_Request.io_Error = 0;
		io->ioa_Request.io_Message.mn_ReplyPort = port;
		io->ioa_Request.io_Message.mn_Length = sizeof(struct SoundIO);
		io->ioa_Request.io_Message.mn_Node.ln_Type = NT_MESSAGE;
		io->ioa_AllocKey = v->key;
		io->ioa_Data = (UBYTE *)slot->data[side];
		io->ioa_Length = length;
		io->ioa_Period = v->period;
		io->ioa_Volume = Volume(v, side);
		io->ioa_Cycles = 1;
		slot->busy++;
		Begin((struct IORequest *)io);
	}
}

/*
 * AHI mixes 20 ms at a time. If a request ends just before the end of those,
 * the next one begins only with the following 20 ms: a click. So the slots
 * are multiples of that time, and the first one is 10 ms shorter, which keeps
 * all changes in the middle. For that the rate must be exact, too.
 */
static void ChooseSlots(struct Voice *v) {
	static const UWORD rates[] = { 8000, 11025, 16000, 22050, 32000, 44100, 48000 };
	ULONG clock = SysBase->ex_EClockFrequency * 5, chunk;
	LONG i, difference;

	if(!clock) clock = 3546895;
	v->rate = (clock + v->period / 2) / v->period;
	for(i = 0; i < 7; i++) {
		difference = (LONG)v->rate - rates[i];
		if(difference < 0) difference = -difference;
		// (the periods are not that fine)
		if(difference * 100 < rates[i]) v->rate = rates[i];
	}
	v->block = v->rate / 25;
	if(v->block < 16) v->block = 0;
	if(!v->block) return;
	chunk = (v->chunk + v->block / 2) / v->block * v->block;
	if(!chunk) chunk = v->block;
	while(v->stream && chunk > v->size / 2) chunk -= v->block;
	// (a very short buffer)
	if(chunk) v->chunk = chunk;
	else v->block = 0;
}

/* Is it worth to fill a slot? At the end of a stream always */
static LONG Enough(struct Voice *v) {
	return v->draining || v->written - v->pos >= (v->wide && v->block ? v->block : v->chunk / 4);
}

/* Copies the next frames into a slot. fresh: nothing plays before it. Returns
   if there were any */
static LONG Fill(struct Voice *v, LONG number, LONG fresh) {
	struct Slot *slot = &v->slots[number];
	BYTE *to[2];
	ULONG frames = v->chunk, left = v->written - v->pos;

	if(v->wide && v->block) {
		if(v->stream && left < frames && left > v->block) frames = left / v->block * v->block;
		if(fresh) frames -= v->block / 4;
		if(v->stream && left < frames) frames = left;
	}
	else if(v->stream) {
		if(left < frames) frames = left;
		// Zeros only at the end
		if(frames > 1) frames &= ~1;
	}
	// The first of the channels in use, and the other one if it differs
	to[0] = v->mask[0] ? slot->data[0] : slot->data[1];
	to[1] = v->mask[0] && v->mask[1] ? slot->data[1] : NULL;
	slot->pos = v->pos;
	slot->loops = v->loops;
	slot->frames = Advance(v, to, frames);
	return slot->frames > 0;
}

/* Lets the voice begin on the channels it has */
static LONG Launch(struct Server *s, struct Voice *v) {
	ULONG both = v->mask[0] | v->mask[1];
	LONG slot, side, two = v->mask[0] && v->mask[1];
	LONG apart = two && v->data[0] != v->data[1];

	v->wide = s->ahiOpen;
	v->twice = v->wide && v->period > 140;	// (up to about 25 kHz)
	v->last[0] = v->last[1] = 0;
	if(v->wide) ChooseSlots(v);
	v->chipSize = v->chunk * (v->wide ? v->twice ? 16 : 8 : apart ? 4 : 2);
	v->chip = AllocMem(v->chipSize, v->wide ? MEMF_PUBLIC : MEMF_CHIP | MEMF_PUBLIC);
	if(!v->chip) {
		FreeChannels(s, v);
		return 0;
	}
	for(slot = 0; slot < 2; slot++)
		for(side = 0; side < 2; side++)
			v->slots[slot].data[side] = v->chip + v->chunk * (v->wide ? (v->twice ? 8 : 4) * slot : slot + (apart ? 2 * side : 0));
	v->current = 0;
	v->slots[0].busy = v->slots[1].busy = 0;
	WaitStopped(s, both);
	if(two) Control(s, v, CMD_STOP, both, 0);
	if(Fill(v, 0, 1)) Queue(v, s->audioPort, 0, 1);
	if(Fill(v, 1, 0)) Queue(v, s->audioPort, 1, 0);
	if(two) Control(s, v, CMD_START, both, 0);
	v->stamp = Clock(s);
	return 1;
}

/* Two channels, for mono sounds too, so that they come from both sides */
static UBYTE pairs[] = { 3, 5, 10, 12 };
static UBYTE leftFirst[] = { 1, 8, 2, 4 };
static UBYTE rightFirst[] = { 2, 4, 1, 8 };

static LONG GetChannels(struct Server *s, struct Voice *v) {
	ULONG mask;

	if(s->ahiOpen) {
		// One request for both sides
		v->mask[0] = 1;
		v->mask[1] = 0;
		return 1;
	}
	mask = TakeChannels(s, v, pairs, sizeof(pairs));
	if(!mask) mask = TakeChannels(s, v, v->volume[1] > v->volume[0] ? rightFirst : leftFirst, sizeof(leftFirst));
	// Channels 0 and 3 are on the left side, 1 and 2 on the right one
	v->mask[0] = mask & 9;
	v->mask[1] = mask & 6;
	return mask != 0;
}

/* From now on by the clock only */
static void Silence(struct Server *s, struct Voice *v) {
	Pause(s, v);
	v->playing = v->silent = 1;
	v->stamp = Clock(s);
}

/* Takes a channel away from another voice */
static LONG MakeRoom(struct Server *s, struct Voice *me) {
	struct Voice *v, *n, *victim = NULL;
	LONG side, rank, best = 0;

	// A mono sound that has two can do with one
	FOR_VOICES(s, v, n) {
		if(v == me || !v->playing || v->silent || v->data[0] != v->data[1]) continue;
		// (both sides must be at the same place)
		if(v->slots[v->current].busy == 2 && (!victim || v->order < victim->order)) victim = v;
	}
	if(victim) {
		side = victim->volume[0] >= victim->volume[1];	// the one to lose
		Abort(victim, 1 << side);
		Stopped(s, victim->mask[side], victim->period);
		Control(s, victim, ADCMD_FREE, victim->mask[side], 0);
		victim->mask[side] = 0;
		SetVolume(s, victim);
		return 1;
	}
	// The oldest one, but music (loops for ever, streams) last
	FOR_VOICES(s, v, n) {
		if(v == me || !v->playing || v->silent) continue;
		rank = v->stream ? 1 : v->loops < 0 ? 2 : 3;
		if(!victim || rank > best || (rank == best && v->order < victim->order)) {
			victim = v;
			best = rank;
		}
	}
	if(!victim) return 0;
	Silence(s, victim);
	return 1;
}

static void Play(struct Server *s, struct Voice *v) {
	v->order = ++s->lastOrder;
	v->ended = 0;
	v->playing = 1;
	v->silent = 0;
	if((GetChannels(s, v) || (MakeRoom(s, v) && GetChannels(s, v))) && Launch(s, v)) return;
	// Other programs have the channels, or there is no chip RAM
	v->silent = 1;
	v->stamp = Clock(s);
}

/* Goes on after something has changed: a stream begins when it has enough */
static void Continue(struct Server *s, struct Voice *v) {
	ULONG left = v->written - v->pos;
	LONG next = v->current ^ 1;

	if(!v->stream || !v->started || !left) return;
	if(!v->playing) {
		if(left >= 2 * v->chunk || left >= v->size / 2 || v->draining || v->stale) Play(s, v);
	}
	else if(!v->silent && !v->slots[next].busy && v->slots[v->current].busy && Enough(v)) {
		if(Fill(v, next, 0)) Queue(v, s->audioPort, next, 0);
	}
}

/* Both channels have played a slot, or have lost it */
static void Played(struct Server *s, struct Voice *v, LONG number) {
	struct Slot *slot = &v->slots[number], *other = &v->slots[number ^ 1];
	LONG fresh = !other->busy;

	v->total += slot->frames;
	if(v->stream) v->length += slot->frames;
	v->stamp = Clock(s);
	if(!fresh) v->current = number ^ 1;
	if((fresh || !v->stream || Enough(v)) && Fill(v, number, fresh)) {
		if(fresh) v->current = number;
		Queue(v, s->audioPort, number, fresh);
	}
	else if(fresh) {
		Ended(s, v);
		return;
	}
	if(v->stream) Wake(s, v, 0);
}

static void AudioDone(struct Server *s, struct SoundIO *io) {
	struct Voice *v = io->voice;
	struct Slot *slot = &v->slots[io->slot];
	BYTE error = io->io.ioa_Request.io_Error;

	io->io.ioa_Request.io_Command = 0;
	slot->busy--;
	if(error) {
		// Another program has taken the channel
		Silence(s, v);
		return;
	}
	if(!slot->busy) Played(s, v, io->slot);
}

/* Silent voices go on, and some get a channel again */
static void Tick(struct Server *s) {
	struct Voice *v, *n;
	ULONG frames, done;

	FOR_VOICES(s, v, n) {
		if(v->playing && v->silent) {
			frames = FramesSince(s, v);
			done = Advance(v, NULL, frames);
			v->total += done;
			if(v->stream) v->length += done;
			v->stamp += frames * v->period / 5;
			if(done < frames) Ended(s, v);
			else {
				if(GetChannels(s, v)) {
					v->silent = 0;
					if(!Launch(s, v)) v->silent = 1;
					else if(!v->slots[0].busy) Ended(s, v);
				}
				if(v->stream) Wake(s, v, 0);
			}
		}
		else if(v->stream && v->started && !v->playing && v->written != v->pos) {
			v->stale = 1;
			Continue(s, v);
		}
	}
}

static void StartTimer(struct Server *s) {
	struct Voice *v, *n;

	if(s->timerRuns) return;
	FOR_VOICES(s, v, n) {
		if(v->playing ? !v->silent : !v->stream || !v->started || v->written == v->pos) continue;
		s->timer.tr_node.io_Command = TR_ADDREQUEST;
		s->timer.tr_time.tv_secs = 0;
		s->timer.tr_time.tv_micro = TICK_MICROS;
		SendIO((struct IORequest *)&s->timer);
		s->timerRuns = 1;
		return;
	}
}

/* --- requests --- */

/* Returns 1 for SOUND_QUIT */
static int Take(struct Server *s, struct SoundRequest *r) {
	struct SoundRequest *w, *n;
	struct Voice *v = NULL;
	LONG result = 0;

	switch(r->command) {
		case SOUND_QUIT:
			return 1;

		case SOUND_CANCEL:
			// (if it is no longer here, it was answered before)
			FOR_WAITING(s, w, n) {
				if(w != r->other) continue;
				if(w->command == SOUND_DRAIN && (v = Find(s, w->number)) != NULL) v->draining = 0;
				Remove((struct Node *)w);
				Answer(w, SOUND_ERROR_CANCELLED);
			}
			Answer(r, 0);
			return 0;

		case SOUND_ADD:
			s->lastNumber = (s->lastNumber & 0x3FFFFFFF) + 1;
			r->voice->number = s->lastNumber;
			r->voice->owner = r->owner;
			AddTail((struct List *)&s->voices, (struct Node *)r->voice);
			Answer(r, s->lastNumber);
			return 0;

		case SOUND_NEXTEND:
			AddTail((struct List *)&s->waiting, (struct Node *)r);
			Report(s);
			return 0;

		case SOUND_FORGET: {
			struct Voice *next;
			FOR_VOICES(s, v, next) if(v->owner == r->owner) RemoveVoice(s, v);
			FOR_WAITING(s, w, n) {
				if(w->command != SOUND_NEXTEND || w->owner != r->owner) continue;
				Remove((struct Node *)w);
				Answer(w, SOUND_ERROR_CLOSED);
			}
			Answer(r, 0);
			return 0;
		}
	}

	v = Find(s, r->number);
	if(!v || (v->halted && r->command != SOUND_FREE)) {
		Answer(r, SOUND_ERROR_CLOSED);
		return 0;
	}
	switch(r->command) {
		case SOUND_FIND:
			r->voice = v;
			break;

		case SOUND_START:
			if(v->started) break;
			if(!v->stream) {
				if(!v->length) break;
				// Once more from the beginning
				if(v->pos >= v->length) v->pos = v->total = 0;
				v->started = 1;
				Play(s, v);
			}
			else {
				v->started = 1;
				v->stale = 0;
				Continue(s, v);
			}
			break;

		case SOUND_STOP:
			Pause(s, v);
			v->started = 0;
			v->loops = 0;
			v->ended = 0;
			Wake(s, v, SOUND_ERROR_STOPPED);
			break;

		case SOUND_FLUSH:
			if(!v->stream) break;
			Pause(s, v);
			v->pos = v->written = v->length = 0;
			v->carryCount = 0;
			Wake(s, v, SOUND_ERROR_STOPPED);
			break;

		case SOUND_COMMIT:
			v->written += r->value;
			v->stale = 0;
			Continue(s, v);
			break;

		case SOUND_DRAIN:
			if(!v->started) break;
			v->draining = 1;
			// fall through
		case SOUND_SPACE:
			AddTail((struct List *)&s->waiting, (struct Node *)r);
			Continue(s, v);
			Wake(s, v, 0);
			return 0;

		case SOUND_POSITION:
			result = v->total;
			if(v->playing) {
				ULONG frames = FramesSince(s, v);
				ULONG most = v->silent ? v->chunk : v->slots[v->current].frames;
				result += frames < most ? frames : most;
			}
			break;

		case SOUND_SETPOSITION: {
			LONG playing = v->playing;
			LONG loops = v->loops;
			if(playing) {
				Pause(s, v);
				loops = v->loops;
			}
			v->total = r->value;
			v->pos = (ULONG)r->value < v->length ? (ULONG)r->value : v->length;
			v->loops = loops;
			v->ended = 0;
			if(playing) {
				if(v->pos < v->length || loops) Play(s, v);
				else Ended(s, v);
			}
			break;
		}

		case SOUND_LOOP: {
			LONG playing = v->playing;
			// What is in the slots already was copied for the old loop
			if(playing) Pause(s, v);
			v->loopStart = r->from;
			v->loopEnd = r->to;
			v->loops = r->value;
			if(v->pos >= v->loopEnd && v->loops) {
				if(v->pos >= v->length) v->total = 0;
				v->pos = v->loopStart;
			}
			if(playing) Play(s, v);
			break;
		}

		case SOUND_VOLUME:
			v->volume[0] = r->from;
			v->volume[1] = r->to;
			if(v->playing && !v->silent) SetVolume(s, v);
			break;

		case SOUND_STATE:
			if(v->started) result |= SOUNDF_STARTED;
			if(v->playing) result |= SOUNDF_PLAYING;
			break;

		case SOUND_WATCH:
			v->watched = 1;
			break;

		case SOUND_HALT:
			Pause(s, v);
			v->started = 0;
			v->halted = 1;
			v->ended = 0;
			Wake(s, v, SOUND_ERROR_CLOSED);
			break;

		case SOUND_DETACH:
			v->detached = 1;
			if(!v->playing) RemoveVoice(s, v);
			break;

		case SOUND_FREE:
			RemoveVoice(s, v);
			break;
	}
	Answer(r, result);
	return 0;
}

/* --- the process --- */

static LONG OpenAll(struct Server *s) {
	s->port = CreateMsgPort();
	s->audioPort = CreateMsgPort();
	s->controlPort = CreateMsgPort();
	if(!s->port || !s->audioPort || !s->controlPort) return 0;
	s->timer.tr_node.io_Message.mn_ReplyPort = s->controlPort;
	s->timer.tr_node.io_Message.mn_Length = sizeof(s->timer);
	if(OpenDevice((STRPTR)TIMERNAME, UNIT_VBLANK, (struct IORequest *)&s->timer, 0)) return 0;
	s->timerOpen = 1;
	// The ticks come to the port of the process, not between Control()
	s->timer.tr_node.io_Message.mn_ReplyPort = s->audioPort;
	s->control.ioa_Request.io_Message.mn_ReplyPort = s->controlPort;
	s->control.ioa_Request.io_Message.mn_Length = sizeof(s->control);
	if(SoundFine()) {
		s->ahi.ahir_Std.io_Message.mn_ReplyPort = s->controlPort;
		s->ahi.ahir_Std.io_Message.mn_Length = sizeof(s->ahi);
		s->ahi.ahir_Version = 4;
		if(!OpenDevice((STRPTR)AHINAME, AHI_DEFAULT_UNIT, (struct IORequest *)&s->ahi, 0)) {
			s->ahiOpen = 1;
			return 1;
		}
	}
	// Length 0: no channels yet
	return !OpenDevice((STRPTR)AUDIONAME, 0, (struct IORequest *)&s->control, 0);
}

static void CloseAll(struct Server *s, LONG audio) {
	if(audio) CloseDevice(s->ahiOpen ? (struct IORequest *)&s->ahi : (struct IORequest *)&s->control);
	if(s->timerRuns) {
		AbortIO((struct IORequest *)&s->timer);
		WaitIO((struct IORequest *)&s->timer);
	}
	if(s->timerOpen) CloseDevice((struct IORequest *)&s->timer);
	if(s->controlPort) DeleteMsgPort(s->controlPort);
	if(s->audioPort) DeleteMsgPort(s->audioPort);
	if(s->port) DeleteMsgPort(s->port);
}

static void ServerProcess(void) {
	struct Server data, *s = &data;
	struct SoundRequest *r, *quit = NULL;
	struct Message *message;
	struct Voice *v, *n;
	LONG open, slot, side;

	Clear(s, sizeof(*s));
	InitList(&s->voices);
	InitList(&s->waiting);
	open = OpenAll(s);
	if(!open) CloseAll(s, 0);

	// Without audio.device the process ends, and the next call tries it again
	Forbid();
	serverPort = open ? s->port : NULL;
	Signal(starter, startSignal);
	if(!open) return;
	Permit();

	while(!quit) {
		StartTimer(s);
		Wait((1L << s->port->mp_SigBit) | (1L << s->audioPort->mp_SigBit));
		while((message = GetMsg(s->audioPort)) != NULL) {
			if(message == &s->timer.tr_node.io_Message) {
				s->timerRuns = 0;
				Tick(s);
			}
			else AudioDone(s, (struct SoundIO *)message);
		}
		while((r = (struct SoundRequest *)GetMsg(s->port)) != NULL) {
			if(r->command == SOUND_ADD) {
				// The requests of a voice belong to our device
				for(slot = 0; slot < 2; slot++) for(side = 0; side < 2; side++) {
					struct SoundIO *io = &r->voice->slots[slot].io[side];
					if(s->ahiOpen) io->ahi = s->ahi;
					else io->io.ioa_Request.io_Device = s->control.ioa_Request.io_Device;
				}
			}
			if(Take(s, r)) quit = r;
		}
		FOR_VOICES(s, v, n) if(v->stream && v->written == v->pos) v->draining = 0;
	}

	FOR_VOICES(s, v, n) RemoveVoice(s, v);
	CloseAll(s, 1);
	// The library may be gone from memory as soon as this process is
	Forbid();
	Answer(quit, 0);
}

/* --- in the threads --- */

/* Starts the process if there is none */
static LONG Start(void) {
	LONG bit;

	if(serverPort) return 0;
	bit = AllocSignal(-1);
	if(bit < 0) return SOUND_ERROR_MEMORY;
	ObtainSemaphore(&startLock);
	if(!serverPort) {
		starter = FindTask(NULL);
		startSignal = 1L << bit;
		if(CreateNewProcTags(JA_NP_NATIVE NP_Entry, (ULONG)ServerProcess, JA_NP_STACK(SERVER_STACK),
		                     NP_Name, (ULONG)"JAmiga sound", NP_Priority, SERVER_PRIORITY, TAG_END))
			Wait(startSignal);
	}
	ReleaseSemaphore(&startLock);
	FreeSignal(bit);
	return serverPort ? 0 : SOUND_ERROR_DEVICE;
}

static void Send(struct SoundRequest *r, struct MsgPort *port) {
	r->message.mn_Node.ln_Type = NT_MESSAGE;
	r->message.mn_ReplyPort = port;
	r->message.mn_Length = sizeof(*r);
	PutMsg(serverPort, &r->message);
}

static void InitPort(struct MsgPort *port, LONG bit) {
	port->mp_Node.ln_Type = NT_MSGPORT;
	port->mp_Node.ln_Name = NULL;
	port->mp_Node.ln_Pri = 0;
	port->mp_Flags = PA_SIGNAL;
	port->mp_SigBit = bit;
	port->mp_SigTask = FindTask(NULL);
	InitList((struct MinList *)&port->mp_MsgList);
}

LONG SoundCall(struct SoundRequest *r, void (*poll)(void *), void *data) {
	struct SoundRequest cancel;
	struct MsgPort port;
	LONG bit, rc = Start();
	ULONG signals;

	if(rc < 0) return rc;
	for(;;) {
		bit = AllocSignal(-1);
		if(bit < 0) return SOUND_ERROR_MEMORY;
		InitPort(&port, bit);
		Send(r, &port);
		signals = 0;
		while(!GetMsg(&port)) {
			signals = Wait((1L << bit) | SIGBREAKF_CTRL_E);
			if(!(signals & SIGBREAKF_CTRL_E)) continue;
			// CTRL-E: the VM may want to end this thread, which must not
			// leave a request behind. Take it back
			cancel.command = SOUND_CANCEL;
			cancel.other = r;
			Send(&cancel, &port);
			// both come back
			for(rc = 0; rc < 2; rc++) {
				while(!GetMsg(&port)) Wait(1L << bit);
			}
			break;
		}
		FreeSignal(bit);
		if((signals & SIGBREAKF_CTRL_E) && poll) poll(data);
		if(r->result != SOUND_ERROR_CANCELLED) return r->result;
	}
}

void SoundForget(APTR owner) {
	struct SoundRequest request;

	if(!serverPort) return;
	request.command = SOUND_FORGET;
	request.owner = owner;
	SoundCall(&request, NULL, NULL);
}

void SoundStop(void) {
	struct SoundRequest quit;
	struct MsgPort port;
	LONG bit;

	ObtainSemaphore(&startLock);
	if(serverPort) {
		bit = AllocSignal(-1);
		InitPort(&port, bit < 0 ? SIGB_SINGLE : bit);
		quit.command = SOUND_QUIT;
		Send(&quit, &port);
		serverPort = NULL;
		while(!GetMsg(&port)) Wait(1L << port.mp_SigBit);
		if(bit >= 0) FreeSignal(bit);
	}
	ReleaseSemaphore(&startLock);
}
