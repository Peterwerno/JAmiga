/*
 * Tries the synthesizer of javax.sound.midi (java-sound/synth.c) on the
 * computer that builds JAmiga, where it does not need an Amiga.
 *
 *   cc -O2 -I ci/synthtest -I java-sound -o synthtest ci/synthtest.c java-sound/synth.c java-sound/synthbank.c -lm
 *   synthtest check            all instruments and drums: pitch, loudness, envelopes
 *   synthtest play <rate> <stereo> <voices> <out.raw>   plays lines "<frame> <message>" from stdin
 *
 * Peter Werno <pwerno@gmx.de>, LGPL 2.1 or later
 */

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "synth.h"

static long blocks, bytes, failed;

void *SynthMemory(ULONG size) { blocks++; bytes += size; return malloc(size); }
void SynthFree(void *memory) { blocks--; free(memory); }

#define NOTE(channel, note, velocity) (0x90 | (channel) | (note) << 8 | (velocity) << 16)
#define PROGRAM(channel, program) (0xC0 | (channel) | (program) << 8)
#define CONTROL(channel, number, value) (0xB0 | (channel) | (number) << 8 | (value) << 16)

static void check(int ok, const char *what, int a, int b, double value) {
	if(!ok) failed++;
	if(!ok) printf("FAILED %s %d %d: %.2f\n", what, a, b, value);
}

static double rms(const BYTE *b, long n) {
	double sum = 0;
	long i;
	for(i = 0; i < n; i++) sum += b[i] * b[i];
	return sqrt(sum / n);
}

/* How strong one frequency is, with a window */
static double strength(const BYTE *b, long n, double hz, double rate) {
	double re = 0, im = 0;
	long i;
	for(i = 0; i < n; i++) {
		double w = 0.5 - 0.5 * cos(2 * M_PI * i / n), a = 2 * M_PI * hz * i / rate;
		re += w * b[i] * cos(a);
		im += w * b[i] * sin(a);
	}
	return 4 * sqrt(re * re + im * im) / n;
}

static struct Synth synth;

static void checkAll(long rate) {
	struct Synth *s = &synth;
	long n = rate / SYNTH_STEP * SYNTH_STEP, i, note, k;
	BYTE *l = malloc(2 * n), *r = malloc(2 * n);
	double least = 999, most = 0;

	SynthInit(s, rate, 1, 24);
	check(s->clip[0] < -110 && s->clip[4095] > 110, "clip", 0, 0, s->clip[0]);
	for(i = 0; i < 128; i++) for(note = 36; note <= 84; note += 12) {
		double hz = 440 * pow(2, (note - 69) / 12.0), level, on = 0, off = 0;
		SynthMessage(s, SYNTH_RESET);
		SynthMessage(s, PROGRAM(0, i));
		SynthMessage(s, NOTE(0, note, 100));
		SynthRender(s, l, r, n);
		level = rms(l, n / 2);
		if(rms(l + n / 2, n / 2) > level) level = rms(l + n / 2, n / 2);
		if(note == 60) {
			printf("%3ld %-9ld loudness %5.1f %3d, after 0.9 s %5.1f\n", i + 1, note, level, s->sample[i][2].loudness, rms(l + n * 9 / 10, n / 10));
			if(level < least) least = level;
			if(level > most) most = level;
		}
		check(level > 2.4 && level < 60, "loudness", i + 1, note, level);
		check(!memcmp(l, r, n), "both sides", i + 1, note, 0);
		// The note itself and its overtones, against a place beside
		if(i < 112 && SynthPatches[i].shape) {
			for(k = 1; k < 5; k++) {
				double beside = hz * k * 0.03 < 10 ? hz * k + 10 : hz * k * 1.03;
				if(beside > rate / 2) break;
				on += strength(l + n / 16, n / 2, hz * k, rate);
				off += strength(l + n / 16, n / 2, beside, rate);
			}
			check(on > 2.5 * off, "pitch", i + 1, note, on / off);
		}
		// Every note ends
		SynthMessage(s, NOTE(0, note, 0));
		for(k = 0; k < 14 && s->active; k++) SynthRender(s, l, r, n);
		check(!s->active, "end", i + 1, note, k);
	}
	printf("%ld Hz: loudness from %.1f to %.1f\n", rate, least, most);
	for(note = 0; note < 128; note++) {
		LONG pan;
		SynthMessage(s, SYNTH_RESET);
		SynthMessage(s, NOTE(9, note, 100));
		SynthRender(s, l, r, n);
		if(!SynthDrum(note, &pan)) {
			check(rms(l, n) == 0, "no drum", note, 0, 0);
			continue;
		}
		printf("drum %3ld loudness %5.1f %5.1f, after 0.3 s %5.1f\n", note, rms(l, n / 8), rms(r, n / 8), rms(l + n * 3 / 10, n / 10));
		check(rms(l, n / 8) + rms(r, n / 8) > 3, "drum", note, 0, 0);
		for(k = 0; k < 5 && s->active; k++) SynthRender(s, l, r, n);
		check(!s->active, "drum end", note, 0, k);
	}

	// Wheel: two semitones up, and an octave with parameter 0
	for(k = 0; k < 2; k++) {
		double hz = 440 * pow(2, (k ? 12 : 2) / 12.0);
		SynthMessage(s, SYNTH_RESET);
		SynthMessage(s, PROGRAM(0, 79));
		if(k) {
			SynthMessage(s, CONTROL(0, 101, 0));
			SynthMessage(s, CONTROL(0, 100, 0));
			SynthMessage(s, CONTROL(0, 6, 12));
		}
		SynthMessage(s, 0xE0 | 0x7F00 | 0x7F0000);
		SynthMessage(s, NOTE(0, 69, 100));
		SynthRender(s, l, r, n);
		check(strength(l, n / 2, hz, rate) > 5 * strength(l, n / 2, hz * 1.03, rate), "wheel", k, 0, 0);
	}
	// The pedal
	SynthMessage(s, SYNTH_RESET);
	SynthMessage(s, PROGRAM(0, 16));
	SynthMessage(s, CONTROL(0, 64, 127));
	SynthMessage(s, NOTE(0, 60, 100));
	SynthMessage(s, NOTE(0, 60, 0));
	SynthRender(s, l, r, n);
	check(rms(l + n / 2, n / 2) > 5, "pedal", 0, 0, 0);
	SynthMessage(s, CONTROL(0, 64, 0));
	SynthRender(s, l, r, n);
	check(rms(l + n / 2, n / 2) == 0, "pedal up", 0, 0, 0);
	// Left and right
	SynthMessage(s, CONTROL(0, 10, 0));
	SynthMessage(s, NOTE(0, 60, 100));
	SynthRender(s, l, r, n);
	check(rms(l, n) > 3 * rms(r, n), "left", 0, 0, 0);
	SynthMessage(s, CONTROL(0, 10, 127));
	SynthRender(s, l, r, n);
	check(rms(r, n) > 3 * rms(l, n), "right", 0, 0, 0);
	// More notes than voices, with everything as loud as it goes
	SynthMessage(s, SYNTH_RESET);
	for(i = 0; i < 16; i++) {
		SynthMessage(s, PROGRAM(i, 30));
		SynthMessage(s, CONTROL(i, 7, 127));
		for(k = 0; k < 6; k++) SynthMessage(s, NOTE(i, 40 + 5 * k, 127));
	}
	SynthRender(s, l, r, n);
	check(s->active == 24, "voices", s->active, 0, 0);
	SynthSilence(s, 0);
	for(k = 0; k < 9 && s->active; k++) SynthRender(s, l, r, n);
	check(!s->active, "silence", 0, 0, 0);

	SynthClose(s);
	check(blocks == 0, "memory", blocks, 0, 0);
	free(l);
	free(r);
}

/* The same notes with 8 and with 16 bits sound alike, but the finer ones have
   less noise between the overtones */
static void checkFine(long rate) {
	static struct Synth fine;
	long n = rate / SYNTH_STEP * SYNTH_STEP, i, k, chord;
	BYTE *l = malloc(n), *r = malloc(n), *high[2] = { malloc(n), malloc(n) };
	UBYTE *low[2] = { malloc(n), malloc(n) };

	for(chord = 0; chord < 2; chord++) {
		double sum = 0, difference = 0, coarse = 0, better = 0, w, a, re[2] = { 0, 0 }, im[2] = { 0, 0 };
		SynthInit(&synth, rate, 1, 32);
		SynthInit(&fine, rate, 1, 32);
		// (an organ goes on with the same volume)
		SynthMessage(&synth, PROGRAM(0, 16));
		SynthMessage(&fine, PROGRAM(0, 16));
		for(i = 0; i < (chord ? 32 : 1); i++) {
			SynthMessage(&synth, chord ? NOTE(i % 9, 36 + 2 * i, 127) : NOTE(0, 60, 100));
			SynthMessage(&fine, chord ? NOTE(i % 9, 36 + 2 * i, 127) : NOTE(0, 60, 100));
		}
		SynthRender(&synth, l, r, n);
		SynthRenderFine(&fine, high, low, n);
		for(i = 0; i < n; i++) {
			double x = high[0][i] + low[0][i] / 256.0 - l[i];
			difference += x * x;
			sum += l[i] * l[i];
		}
		check(difference < sum / 16, "16 bits differ", rate, chord, sqrt(difference / sum));
		check(!memcmp(high[0], high[1], n) && !memcmp(low[0], low[1], n), "16 bits, both sides", rate, chord, 0);
		// Places in the middle of two overtones
		for(k = 6; !chord && k < 14; k++) {
			for(i = 0, re[0] = re[1] = im[0] = im[1] = 0; i < n; i++) {
				w = 0.5 - 0.5 * cos(2 * M_PI * i / n);
				a = 2 * M_PI * 261.63 * (k + 0.5) * i / rate;
				re[0] += w * l[i] * cos(a);
				im[0] += w * l[i] * sin(a);
				re[1] += w * (high[0][i] + low[0][i] / 256.0) * cos(a);
				im[1] += w * (high[0][i] + low[0][i] / 256.0) * sin(a);
			}
			coarse += re[0] * re[0] + im[0] * im[0];
			better += re[1] * re[1] + im[1] * im[1];
		}
		if(!chord) {
			printf("16 bits: noise %.1f dB lower\n", 10 * log10(coarse / better));
			check(better < coarse / 30, "16 bits, noise", rate, 0, coarse / better);
		}
		SynthSilence(&fine, 0);
		for(k = 0; k < 9 && fine.active; k++) SynthRenderFine(&fine, high, low, n);
		SynthRenderFine(&fine, high, low, SYNTH_STEP);
		check(!fine.active && !high[0][0] && !low[0][0], "16 bits, silence", fine.active, chord, 0);
		SynthClose(&synth);
		SynthClose(&fine);
	}
	for(i = 0; i < 2; i++) {
		free(high[i]);
		free(low[i]);
	}
	free(l);
	free(r);
}

static void play(long rate, int stereo, int voices, FILE *out) {
	struct Synth *s = &synth;
	long now = 0, end = -1, notes = 0, most = 0, stolen = 0;
	unsigned long at, message;
	BYTE l[SYNTH_STEP], r[SYNTH_STEP];
	int i, more = scanf("%lu %lx", &at, &message) == 2;

	SynthInit(s, rate, stereo, voices);
	while(more || now < end) {
		while(more && (long)at < now + SYNTH_STEP) {
			SynthMessage(s, message);
			if((message & 0xF0) == 0x90 && message >> 16) {
				notes++;
				if(s->active >= voices) stolen++;
			}
			more = scanf("%lu %lx", &at, &message) == 2;
			end = now + 2 * rate;
		}
		SynthRender(s, l, stereo ? r : l, SYNTH_STEP);
		if(s->active > most) most = s->active;
		for(i = 0; i < SYNTH_STEP; i++) {
			putc(l[i], out);
			putc(stereo ? r[i] : l[i], out);
		}
		now += SYNTH_STEP;
	}
	fprintf(stderr, "%ld notes, at most %ld voices, %ld notes with all voices in use, %ld bytes for sounds\n", notes, most, stolen, bytes);
	SynthClose(s);
}

int main(int argc, char **argv) {
	if(argc == 6 && !strcmp(argv[1], "play")) {
		FILE *out = fopen(argv[5], "wb");
		play(atol(argv[2]), atoi(argv[3]), atoi(argv[4]), out);
		return fclose(out);
	}
	checkAll(11025);
	checkAll(8000);
	checkAll(22050);
	checkFine(22050);
	puts(failed ? "FAILED" : "ALL OK");
	return failed != 0;
}
