/*
 * File:    java-sound/de_jamiga_sound_Audio.c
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
 * The native methods of de.jamiga.sound.Audio. Everything goes to the sound
 * process (soundserver.c), but the threads themselves convert the samples to
 * the format of the hardware.
 */

#include <exec/types.h>
#include <exec/memory.h>
#include <exec/execbase.h>

#include <proto/exec.h>

#include "de_jamiga_sound_Audio.h"
#include "soundserver.h"
#include "midiport.h"
#include "recorder.h"

/* opened by the library */
extern struct ExecBase *SysBase;

#define MIN_PERIOD	124		/* what the DMA can do on a PAL and NTSC screen */
#define FINE_PERIOD	73		/* 48 kHz, for AHI */
#define RESERVE		(256 * 1024)	/* memory for the rest of the system */

/* A thread that waits here can be ended by the VM */
static void Poll(void *data) {
	JNIEnv *env = (JNIEnv *)data;
	void (*poll)(JNIEnv *) = (void (*)(JNIEnv *))(*env)->reserved2;

	if(poll) poll(env);
}

/* What tells one running VM from another */
APTR Owner(JavaVM *vm) {
	return (*vm)->reserved2;
}

/* The VM closes the library: what still plays ends, also if another program
   has the library open */
JNIEXPORT void JNICALL Java_de_jamiga_sound_Audio_unload(JavaVM *vm, void *reserved) {
	SoundForget(Owner(vm));
	ForgetSynths(Owner(vm));
	ForgetMidi(Owner(vm));
	ForgetRecorder(Owner(vm));
}

LONG Call(JNIEnv *env, struct SoundRequest *request, LONG command, LONG number) {
	request->owner = Owner((JavaVM *)(*env)->reserved0);
	request->command = command;
	request->number = number;
	return SoundCall(request, Poll, env);
}

/* A request without anything else */
static LONG Simple(JNIEnv *env, LONG command, LONG number) {
	struct SoundRequest request;

	return Call(env, &request, command, number);
}

/* For the synthesizer, too */
BYTE *Memory(ULONG size) {
	BYTE *data = AllocVec(size, MEMF_ANY);

	if(data && AvailMem(MEMF_ANY) < RESERVE) {
		FreeVec(data);
		data = NULL;
	}
	return data;
}

/* --- conversion --- */

/* A sample in u-law or A-law with 16 bits */
static WORD Expand(UBYTE code, UBYTE coding) {
	LONG value, segment;

	if(coding == 2) {
		code = ~code;
		segment = (code >> 4) & 7;
		value = ((((code & 15) << 3) + 0x84) << segment) - 0x84;
		if(code & 0x80) value = -value;
	}
	else {
		code ^= 0x55;
		segment = (code >> 4) & 7;
		value = ((code & 15) << 4) + 8;
		if(segment) value = (value + 0x100) << (segment - 1);
		if(!(code & 0x80)) value = -value;
	}
	return value;
}

/* One sample with 16 bits. from: its first byte */
static LONG Sample16(struct Voice *v, const UBYTE *from) {
	UBYTE high = from[v->msb];

	if(v->coding >= 2) return Expand(high, v->coding);
	if(v->coding == 1) high ^= 0x80;
	// (the next lower byte is behind the upper one in big endian)
	return (LONG)(BYTE)high * 256 + (v->sampleSize < 2 ? 0 : from[v->msb ? v->msb - 1 : 1]);
}

/* Put() for a voice with 16 bits */
static ULONG PutFine(struct Voice *v, const UBYTE *from, ULONG index, ULONG room, ULONG *frames) {
	LONG step = v->sampleSize * v->channels, sides = v->data[1] != v->data[0] ? 2 : 1;
	LONG side, value;
	ULONG left, done = 0;

	for(left = *frames; left > 0 && done < room; left--, from += step) {
		for(side = 0; side < sides; side++) {
			value = Sample16(v, from + side * v->sampleSize);
			v->carry[side] = v->carryCount ? v->carry[side] + value : value;
		}
		if(++v->carryCount < 1 << v->shift) continue;
		for(side = 0; side < sides; side++) {
			value = v->carry[side] >> v->shift;
			v->data[side][index] = value >> 8;
			v->low[side][index] = value;
		}
		v->carryCount = 0;
		index++;
		done++;
	}
	*frames -= left;
	return done;
}

/* One channel of the Java data. step: bytes from frame to frame, shift: 1 <<
   shift frames become one */
static void Convert(UBYTE coding, LONG shift, const UBYTE *from, LONG step, BYTE *to, LONG frames) {
	UBYTE sign = coding == 1 ? 0x80 : 0;
	LONG sum, i;

	if(coding >= 2) {
		BYTE table[256];

		for(i = 0; i < 256; i++) table[i] = Expand(i, coding) >> 8;
		for(; frames > 0; frames--) {
			for(sum = 0, i = 1 << shift; i > 0; i--, from += step) sum += table[*from];
			*to++ = sum >> shift;
		}
	}
	else if(!shift) for(; frames > 0; frames--, from += step) *to++ = *from ^ sign;
	else if(shift == 1) {
		for(; frames > 0; frames--, from += 2 * step)
			*to++ = ((WORD)(BYTE)(*from ^ sign) + (BYTE)(from[step] ^ sign)) >> 1;
	}
	else for(; frames > 0; frames--) {
		for(sum = 0, i = 1 << shift; i > 0; i--, from += step) sum += (BYTE)(*from ^ sign);
		*to++ = sum >> shift;
	}
}

/**
 * Converts Java data. Frames that are not enough for one of the hardware's
 * are kept in the voice
 *
 * @param index where to in the voice's data
 * @param room frames that fit in there without a break
 * @param frames of the Java data; gets how many were used
 * @return frames written
 */
static ULONG Put(struct Voice *v, const UBYTE *from, ULONG index, ULONG room, ULONG *frames) {
	LONG step = v->sampleSize * v->channels, sides = v->data[1] != v->data[0] ? 2 : 1;
	LONG shift = v->shift, group = 1 << shift, side;
	ULONG left = *frames, done = 0, n;

	if(v->low[0]) return PutFine(v, from, index, room, frames);
	from += v->msb;
	// One by one for what was left over the last time
	while(room > 0 && left > 0 && v->carryCount) {
		for(side = 0; side < sides; side++) {
			BYTE sample;
			Convert(v->coding, 0, from + side * v->sampleSize, step, &sample, 1);
			v->carry[side] += sample;
		}
		from += step;
		left--;
		if(++v->carryCount < group) continue;
		for(side = 0; side < sides; side++) {
			v->data[side][index] = v->carry[side] >> shift;
			v->carry[side] = 0;
		}
		v->carryCount = 0;
		index++;
		room--;
		done++;
	}
	n = v->carryCount ? 0 : left >> shift;
	if(n > room) n = room;
	if(n) {
		for(side = 0; side < sides; side++)
			Convert(v->coding, shift, from + side * v->sampleSize, step, v->data[side] + index, n);
		done += n;
		left -= n << shift;
		from += step * (n << shift);
	}
	// The rest
	if(!v->carryCount && left < (ULONG)group) {
		for(; left > 0; left--, from += step, v->carryCount++)
			for(side = 0; side < sides; side++) {
				BYTE sample;
				Convert(v->coding, 0, from + side * v->sampleSize, step, &sample, 1);
				v->carry[side] = (v->carryCount ? v->carry[side] : 0) + sample;
			}
	}
	*frames -= left;
	return done;
}

/* --- lines --- */

/**
 * Makes a voice
 *
 * @param format bytes of a sample, the number of the upper one * 256,
 *        coding * 65536
 * @param frames of the buffer of a stream, or a guess for a clip
 * @return the address for append() and ready()
 */
JNIEXPORT jint JNICALL Java_de_jamiga_sound_Audio_open(JNIEnv *env, jclass clazz, jint rate, jint channels, jint format, jint frames, jint stream) {
	struct Voice *v;
	ULONG clock = SysBase->ex_EClockFrequency * 5, size;
	LONG shift = 0, fine = SoundFine();
	UBYTE *p;

	if(!clock) clock = 3546895;
	// Halve the rate until the hardware can play it
	while(shift < 6 && clock / ((ULONG)rate >> shift ? (ULONG)rate >> shift : 1) < (fine ? FINE_PERIOD : MIN_PERIOD)) shift++;
	if(rate <= 0 || channels <= 0 || ((clock << shift) + rate / 2) / rate > 65535) return SOUND_ERROR_FORMAT;
	v = AllocVec(sizeof(*v), MEMF_PUBLIC);
	if(!v) return SOUND_ERROR_MEMORY;
	for(p = (UBYTE *)v, size = sizeof(*v); size > 0; size--) *p++ = 0;

	v->period = ((clock << shift) + rate / 2) / rate;
	v->shift = shift;
	v->channels = channels;
	v->sampleSize = format;
	v->msb = format >> 8;
	v->coding = format >> 16;
	v->stream = stream;
	v->volume[0] = v->volume[1] = 64;
	size = ((ULONG)frames >> shift) + 1;
	if(stream) for(size = 512; size < ((ULONG)frames >> shift) && size < 0x100000; size <<= 1);
	v->size = size;
	// A tenth of a second
	v->chunk = clock / v->period / 10;
	if(stream && v->chunk > size / 2) v->chunk = size / 2;
	if(v->chunk < 64) v->chunk = 64;
	v->chunk = (v->chunk + 1) & ~1;
	v->data[0] = Memory(size);
	v->data[1] = channels > 1 ? Memory(size) : v->data[0];
	if(fine) {
		v->low[0] = (UBYTE *)Memory(size);
		v->low[1] = channels > 1 ? (UBYTE *)Memory(size) : v->low[0];
	}
	if(!v->data[0] || !v->data[1] || (fine && (!v->low[0] || !v->low[1]))) {
		if(!v->data[1]) v->data[1] = v->data[0];
		if(!v->low[1]) v->low[1] = v->low[0];
		FreeVoice(v);
		return SOUND_ERROR_MEMORY;
	}
	return (jint)v;
}

/* More data for a clip that is not ready yet */
JNIEXPORT jint JNICALL Java_de_jamiga_sound_Audio_append(JNIEnv *env, jclass clazz, jint address, jbyteArray buffer, jint offset, jint frames) {
	struct Voice *v = (struct Voice *)address;
	ULONG more = ((ULONG)frames >> v->shift) + 1, size, used = frames;
	LONG side, sides = v->data[1] != v->data[0] ? 2 : 1;
	BYTE *data[4];
	jbyte *from;

	if(v->length + more > v->size) {
		size = v->length + more + v->size / 2;
		// (the lower halves behind the others)
		LONG count = v->low[0] ? 2 * sides : sides;
		for(side = 0; side < count; side++) {
			data[side] = Memory(size);
			if(data[side]) continue;
			while(side > 0) FreeVec(data[--side]);
			return SOUND_ERROR_MEMORY;
		}
		for(side = 0; side < sides; side++) {
			CopyMem(v->data[side], data[side], v->length);
			FreeVec(v->data[side]);
			v->data[side] = data[side];
			if(!v->low[0]) continue;
			CopyMem(v->low[side], data[sides + side], v->length);
			FreeVec(v->low[side]);
			v->low[side] = (UBYTE *)data[sides + side];
		}
		if(sides == 1) {
			v->data[1] = v->data[0];
			v->low[1] = v->low[0];
		}
		v->size = size;
	}
	from = (*env)->GetByteArrayElements(env, buffer, NULL);
	if(!from) return SOUND_ERROR_MEMORY;
	v->length += Put(v, (UBYTE *)from + offset, v->length, v->size - v->length, &used);
	(*env)->ReleaseByteArrayElements(env, buffer, from, 0);
	return used;
}

/* Hands the voice over. Returns its number for all other methods */
JNIEXPORT jint JNICALL Java_de_jamiga_sound_Audio_ready(JNIEnv *env, jclass clazz, jint address) {
	struct SoundRequest request;
	struct Voice *v = (struct Voice *)address;
	LONG result;

	v->loopEnd = v->length;
	request.voice = v;
	result = Call(env, &request, SOUND_ADD, 0);
	if(result < 0) FreeVoice(v);
	return result;
}

JNIEXPORT jint JNICALL Java_de_jamiga_sound_Audio_start(JNIEnv *env, jclass clazz, jint number) {
	return Simple(env, SOUND_START, number);
}

JNIEXPORT jint JNICALL Java_de_jamiga_sound_Audio_stop(JNIEnv *env, jclass clazz, jint number) {
	return Simple(env, SOUND_STOP, number);
}

JNIEXPORT jint JNICALL Java_de_jamiga_sound_Audio_flush(JNIEnv *env, jclass clazz, jint number) {
	return Simple(env, SOUND_FLUSH, number);
}

JNIEXPORT jint JNICALL Java_de_jamiga_sound_Audio_drain(JNIEnv *env, jclass clazz, jint number) {
	return Simple(env, SOUND_DRAIN, number);
}

/* Waits for room in a stream and fills it. Returns how many frames were used */
JNIEXPORT jint JNICALL Java_de_jamiga_sound_Audio_write(JNIEnv *env, jclass clazz, jint number, jbyteArray buffer, jint offset, jint frames) {
	struct SoundRequest request;
	struct Voice *v;
	ULONG index, room, used, total = 0;
	LONG result;
	jbyte *from;

	request.value = ((ULONG)frames >> 6) + 1;
	result = Call(env, &request, SOUND_SPACE, number);
	if(result < 0) return result;
	v = request.voice;
	room = result;
	from = (*env)->GetByteArrayElements(env, buffer, NULL);
	if(!from) return SOUND_ERROR_MEMORY;
	request.value = 0;
	// Twice, if the end of the ring is in between
	while(room > 0 && total < (ULONG)frames) {
		ULONG n, done;

		index = (v->written + request.value) & (v->size - 1);
		n = v->size - index;
		if(n > room) n = room;
		used = frames - total;
		done = Put(v, (UBYTE *)from + offset + total * v->channels * v->sampleSize, index, n, &used);
		total += used;
		room -= done;
		request.value += done;
		if(!used) break;
	}
	(*env)->ReleaseByteArrayElements(env, buffer, from, 0);
	result = Call(env, &request, SOUND_COMMIT, number);
	return result < 0 ? result : total;
}

/* Java frames that can be written without waiting */
JNIEXPORT jint JNICALL Java_de_jamiga_sound_Audio_space(JNIEnv *env, jclass clazz, jint number) {
	struct SoundRequest request;
	LONG result = Call(env, &request, SOUND_FIND, number);

	if(result < 0) return result;
	return (request.voice->size - (request.voice->written - request.voice->length)) << request.voice->shift;
}

/* Positions are in frames of the Java data */
JNIEXPORT jint JNICALL Java_de_jamiga_sound_Audio_position(JNIEnv *env, jclass clazz, jint number) {
	struct SoundRequest request;
	LONG shift, result = Call(env, &request, SOUND_FIND, number);

	if(result < 0) return result;
	shift = request.voice->shift;
	result = Call(env, &request, SOUND_POSITION, number);
	return result < 0 ? result : result << shift;
}

JNIEXPORT jint JNICALL Java_de_jamiga_sound_Audio_setPosition(JNIEnv *env, jclass clazz, jint number, jint frame) {
	struct SoundRequest request;
	LONG result = Call(env, &request, SOUND_FIND, number);

	if(result < 0) return result;
	request.value = frame >> request.voice->shift;
	return Call(env, &request, SOUND_SETPOSITION, number);
}

/* to: the first frame behind the loop */
JNIEXPORT jint JNICALL Java_de_jamiga_sound_Audio_loop(JNIEnv *env, jclass clazz, jint number, jint count, jint from, jint to) {
	struct SoundRequest request;
	struct Voice *v;
	LONG result = Call(env, &request, SOUND_FIND, number);

	if(result < 0) return result;
	v = request.voice;
	request.value = count;
	request.from = from >> v->shift;
	request.to = to >> v->shift;
	if((ULONG)request.to > v->length) request.to = v->length;
	// Nothing to repeat
	if(request.from >= request.to) request.value = 0;
	return Call(env, &request, SOUND_LOOP, number);
}

JNIEXPORT jint JNICALL Java_de_jamiga_sound_Audio_volume(JNIEnv *env, jclass clazz, jint number, jint left, jint right) {
	struct SoundRequest request;

	request.from = left;
	request.to = right;
	return Call(env, &request, SOUND_VOLUME, number);
}

JNIEXPORT jint JNICALL Java_de_jamiga_sound_Audio_state(JNIEnv *env, jclass clazz, jint number) {
	return Simple(env, SOUND_STATE, number);
}

JNIEXPORT jint JNICALL Java_de_jamiga_sound_Audio_watch(JNIEnv *env, jclass clazz, jint number) {
	return Simple(env, SOUND_WATCH, number);
}

JNIEXPORT jint JNICALL Java_de_jamiga_sound_Audio_nextEnd(JNIEnv *env, jclass clazz) {
	return Simple(env, SOUND_NEXTEND, 0);
}

JNIEXPORT jint JNICALL Java_de_jamiga_sound_Audio_halt(JNIEnv *env, jclass clazz, jint number) {
	return Simple(env, SOUND_HALT, number);
}

JNIEXPORT jint JNICALL Java_de_jamiga_sound_Audio_free(JNIEnv *env, jclass clazz, jint number) {
	return Simple(env, SOUND_FREE, number);
}

JNIEXPORT jint JNICALL Java_de_jamiga_sound_Audio_detach(JNIEnv *env, jclass clazz, jint number) {
	return Simple(env, SOUND_DETACH, number);
}
