/*
 * File:    java-sound/soundserver.h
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
 * The sound process.
 *
 * The four channels of the Amiga belong to audio.device, and what they play
 * has to be in chip RAM. A process of its own with a high priority plays all
 * lines of a program ("voices" here), so that a sound has no gaps while the
 * Java threads work or the garbage collector runs. The threads send it
 * requests (struct SoundRequest); those that have to wait stay on a list.
 *
 * A voice has its samples in any memory, already in the format of the
 * hardware: 8 bits with a sign, left and right apart, at most 28 kHz. While
 * it plays, two small buffers in chip RAM take turns. There is no mixing:
 * the hardware plays each voice with its own rate and volume, which costs
 * nearly no time. If there are more voices than channels, the oldest sound
 * goes on without being heard, as games on the Amiga do it.
 *
 * On MorphOS and AmigaOS 4 it is ahi.device, with 16 bits (Voice.low) and up to 48 kHz.
 */

#ifndef JAMIGA_SOUNDSERVER_H
#define JAMIGA_SOUNDSERVER_H

#include <exec/types.h>
#include <exec/lists.h>
#include <exec/ports.h>
#include <devices/audio.h>
#include <devices/ahi.h>

#define SOUND_ADD	1	/* voice: from now on the process owns it; result: its number */
#define SOUND_FIND	2	/* voice is filled in */
#define SOUND_START	3
#define SOUND_STOP	4	/* a pause; ends write() */
#define SOUND_FLUSH	5	/* a stream forgets what is not played yet */
#define SOUND_DRAIN	6	/* waits for the end */
#define SOUND_SPACE	7	/* waits until a stream has room; result: frames, voice is filled in */
#define SOUND_COMMIT	8	/* value: frames that were written into the ring */
#define SOUND_POSITION	9	/* result: frames played */
#define SOUND_SETPOSITION 10	/* value */
#define SOUND_LOOP	11	/* value: count, from, to */
#define SOUND_VOLUME	12	/* from, to: left and right, 0 to 64 */
#define SOUND_STATE	13	/* result: SOUNDF_... */
#define SOUND_WATCH	14	/* the end is reported to SOUND_NEXTEND */
#define SOUND_NEXTEND	15	/* waits until a watched clip ends; result: its number */
#define SOUND_HALT	16	/* stops, and ends all that waits for the voice */
#define SOUND_FREE	17
#define SOUND_DETACH	18	/* free it as soon as it has ended */
#define SOUND_CANCEL	19	/* other: a request that has to come back at once */
#define SOUND_FORGET	20	/* frees all voices of a program (owner) */
#define SOUND_QUIT	21

#define SOUNDF_STARTED	1	/* between start and stop or the end */
#define SOUNDF_PLAYING	2	/* there is something to hear */

/* results (numbers known to de.jamiga.sound.Audio, too) */
#define SOUND_ERROR_DEVICE	(-1)	/* no audio.device */
#define SOUND_ERROR_MEMORY	(-2)
#define SOUND_ERROR_CLOSED	(-3)
#define SOUND_ERROR_STOPPED	(-4)
#define SOUND_ERROR_FORMAT	(-5)
/* only inside of the library */
#define SOUND_ERROR_CANCELLED	(-6)

/* a request to audio.device (or to ahi.device, see soundserver.c), and whose
   it is */
struct SoundIO {
	union {
		struct IOAudio	io;	/* must be first */
		struct AHIRequest ahi;
	};
	struct Voice	*voice;
	LONG		slot;
};

/* one of the two buffers in chip RAM */
struct Slot {
	struct SoundIO	io[2];		/* left, right; AHI: only the first */
	BYTE		*data[2];
	LONG		busy;		/* requests that are out */
	LONG		frames;
	ULONG		pos;		/* where it began, to go back there */
	LONG		loops;
};

struct Voice {
	struct MinNode	node;
	LONG		number;
	APTR		owner;		/* the VM: several programs share the process */

	/* What to play. In a stream pos, written and flushed count on and on,
	   the place in the ring is the rest by size (a power of two) */
	BYTE		*data[2];	/* the same one twice: mono */
	UBYTE		*low[2];	/* the lower halves of 16 bits, or NULL; the same way */
	ULONG		size;		/* frames that fit in */
	ULONG		length;		/* of a clip */
	ULONG		pos;		/* next frame to copy into a slot */
	ULONG		written;
	LONG		total;		/* frames played, for Java */
	ULONG		loopStart, loopEnd;
	LONG		loops;		/* -1: for ever */
	ULONG		period;
	ULONG		chunk;		/* frames in a slot */
	UWORD		volume[2];
	UBYTE		stream;
	UBYTE		started;	/* by Java */
	UBYTE		playing;	/* with channels, or silent and only by the clock */
	UBYTE		silent;
	UBYTE		watched;
	UBYTE		ended;
	UBYTE		halted;
	UBYTE		detached;
	UBYTE		draining;
	UBYTE		stale;		/* nothing was written since the last tick */
	UBYTE		wide;		/* AHI: slots with 16 bit, left and right in turn */
	UBYTE		twice;		/* ... and a frame in between two of them */
	WORD		last[2];	/* the frame before, for that */
	ULONG		rate;		/* AHI: frames per second, and in 40 ms (or 0) */
	ULONG		block;

	/* The conversion, for the thread that writes */
	UBYTE		channels;	/* in the Java data */
	UBYTE		sampleSize;	/* bytes */
	UBYTE		msb;		/* the most significant one */
	UBYTE		coding;		/* 0: signed, 1: unsigned, 2: u-law, 3: A-law */
	UBYTE		shift;		/* 1 << shift frames become one */
	UBYTE		carryCount;
	LONG		carry[2];

	/* The channels it has */
	ULONG		mask[2];	/* bits of audio.device for left and right or 0 */
	WORD		key;
	BYTE		*chip;
	ULONG		chipSize;
	LONG		current;	/* the slot that is heard */
	ULONG		stamp;		/* E clock when that began */
	ULONG		order;		/* which one started last */
	struct Slot	slots[2];
};

struct SoundRequest {
	struct Message	message;	/* must be first */
	LONG		command;
	LONG		number;
	LONG		value, from, to;
	LONG		result;
	struct Voice	*voice;
	struct SoundRequest *other;
	APTR		owner;		/* of SOUND_ADD, SOUND_NEXTEND, SOUND_FORGET */
};

/* Can this system play 16 bits and more than 28 kHz? */
LONG SoundFine(void);

/* Sends a request and waits for the answer. poll(data) is called when a
   CTRL-E arrives (it does not return when the thread has to end) */
LONG SoundCall(struct SoundRequest *request, void (*poll)(void *), void *data);

/* Frees a voice that the process does not know (any more) */
void FreeVoice(struct Voice *voice);

/* A program ends */
void SoundForget(APTR owner);

/* In de_jamiga_sound_Audio.c and de_jamiga_sound_Synth.c */
BYTE *Memory(ULONG size);
void ForgetSynths(APTR owner);

/* Before the last user closes the library */
void SoundInit(void);
void SoundStop(void);

#endif /* JAMIGA_SOUNDSERVER_H */
