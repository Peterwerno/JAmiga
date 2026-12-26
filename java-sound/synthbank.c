/*
 * File:    java-sound/synthbank.c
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
 * The sounds of the synthesizer, see synth.h: what the instruments and the
 * drums of General MIDI are made of, and how samples come from that.
 *
 * An instrument has overtones (a shape), partials that are no overtones (a
 * bell), or both, and noise. Each sample has two halves: in the first one the
 * overtones fade away or come, as when a string is hit or a trumpet is blown,
 * the second one repeats. What else happens with the volume is the envelope.
 */

#include "synth.h"

#define FRAMES		4096	/* in each half */
#define KEYS		4	/* waves between which the first half goes over */
#define DRUM_LENGTH	3	/* the most of a drum without a loop: rate / 3 */

/* A quarter of a wave */
static const WORD sine[65] = {
	0, 402, 804, 1205, 1606, 2006, 2404, 2801, 3196, 3590, 3981, 4370, 4756,
	5139, 5520, 5897, 6270, 6639, 7005, 7366, 7723, 8076, 8423, 8765, 9102, 9434,
	9760, 10080, 10394, 10702, 11003, 11297, 11585, 11866, 12140, 12406, 12665, 12916, 13160,
	13395, 13623, 13842, 14053, 14256, 14449, 14635, 14811, 14978, 15137, 15286, 15426, 15557,
	15679, 15791, 15893, 15986, 16069, 16143, 16207, 16261, 16305, 16340, 16364, 16379, 16384,
};

/* The strength of the overtones */
enum {
	S_NONE,
	S_SINE,
	S_PIANO,
	S_BRIGHT,
	S_EPIANO,
	S_HARPSI,
	S_CLAV,
	S_SOFT,
	S_DRAWBAR,
	S_PERCORGAN,
	S_ROCKORGAN,
	S_CHURCH,
	S_REED,
	S_NYLON,
	S_STEEL,
	S_JAZZ,
	S_DIST,
	S_BASS,
	S_SLAP,
	S_SAW,
	S_SQUARE,
	S_STRINGS,
	S_VIOLIN,
	S_AAH,
	S_OOH,
	S_TRUMPET,
	S_TROMBONE,
	S_HORN,
	S_SAX,
	S_OBOE,
	S_BASSOON,
	S_CLARINET,
	S_FLUTE,
};

#define OVERTONES	16

static const UBYTE shapes[][OVERTONES] = {
	{ 0 },	/* none */
	{ 99 },	/* sine */
	{ 99, 62, 40, 26, 16, 11, 7, 5, 3, 2 },	/* piano */
	{ 90, 80, 66, 50, 38, 30, 22, 16, 12, 8, 6, 4 },	/* bright */
	{ 99, 8, 20, 4, 8, 2, 3 },	/* epiano */
	{ 70, 80, 90, 80, 70, 60, 55, 50, 40, 35, 30, 25, 20, 15, 12, 10 },	/* harpsi */
	{ 99, 20, 80, 15, 60, 12, 45, 10, 30, 8, 20, 6, 12 },	/* clav */
	{ 99, 20, 6, 2 },	/* soft */
	{ 70, 99, 60, 60, 0, 30, 0, 40 },	/* drawbar */
	{ 60, 99, 70, 20, 0, 12 },	/* percorgan */
	{ 80, 99, 90, 80, 0, 60, 0, 70, 0, 40, 0, 40, 0, 0, 0, 40 },	/* rockorgan */
	{ 80, 99, 30, 80, 12, 20, 6, 55, 4, 8, 3, 10, 2, 2, 2, 24 },	/* church */
	{ 99, 45, 60, 30, 50, 25, 30, 15, 20, 10, 8, 5 },	/* reed */
	{ 99, 70, 45, 25, 18, 9, 8, 4, 2 },	/* nylon */
	{ 90, 80, 60, 55, 40, 35, 28, 22, 16, 12, 8, 6 },	/* steel */
	{ 99, 50, 22, 10, 4 },	/* jazz */
	{ 99, 80, 90, 60, 70, 50, 60, 40, 50, 35, 40, 30, 30, 25, 20, 20 },	/* dist */
	{ 99, 70, 50, 30, 20, 12, 8, 5 },	/* bass */
	{ 99, 90, 80, 70, 60, 50, 40, 35, 30, 25, 20, 15, 10, 8 },	/* slap */
	{ 99, 50, 33, 25, 20, 17, 14, 12, 11, 10, 9, 8, 8, 7, 7, 6 },	/* saw */
	{ 99, 0, 33, 0, 20, 0, 14, 0, 11, 0, 9, 0, 8, 0, 7 },	/* square */
	{ 90, 60, 50, 35, 30, 20, 18, 12, 10, 8, 6, 5, 4, 3 },	/* strings */
	{ 80, 70, 75, 50, 55, 30, 28, 30, 20, 12, 10, 8, 6, 5 },	/* violin */
	{ 99, 60, 50, 45, 30, 8, 6, 10, 12, 6 },	/* aah */
	{ 99, 40, 12, 4, 2 },	/* ooh */
	{ 70, 85, 99, 90, 75, 60, 45, 35, 25, 18, 12, 8, 6, 4 },	/* trumpet */
	{ 80, 99, 85, 60, 45, 30, 20, 13, 8, 5 },	/* trombone */
	{ 99, 70, 40, 22, 10, 5, 2 },	/* horn */
	{ 90, 80, 60, 65, 45, 35, 25, 20, 15, 12, 8, 6 },	/* sax */
	{ 50, 70, 99, 80, 60, 40, 35, 25, 15, 10 },	/* oboe */
	{ 40, 70, 99, 60, 50, 25, 20, 15, 10 },	/* bassoon */
	{ 99, 6, 60, 8, 40, 12, 25, 12, 14, 8, 8 },	/* clarinet */
	{ 99, 35, 12, 5, 2 },	/* flute */
};

/* Partials: 1/32 of the frequency of the note, strength */
enum {
	B_NONE,
	B_GLOCK,
	B_BARS,
	B_XYLO,
	B_TUBE,
	B_STEELDRUM,
	B_TINE,
	B_METAL,
	B_WOOD,
};

#define PARTIALS	7

static const UBYTE bells[][PARTIALS][2] = {
	{ { 0, 0 } },	/* none */
	{ { 32, 99 }, { 88, 50 }, { 173, 25 } },	/* glock */
	{ { 32, 99 }, { 126, 45 }, { 255, 20 } },	/* bars */
	{ { 32, 99 }, { 96, 60 }, { 195, 30 } },	/* xylo */
	{ { 16, 30 }, { 32, 80 }, { 38, 50 }, { 64, 99 }, { 80, 45 }, { 96, 60 }, { 133, 40 } },	/* tube */
	{ { 32, 99 }, { 64, 80 }, { 97, 35 }, { 129, 25 } },	/* steeldrum */
	{ { 32, 99 }, { 224, 35 } },	/* tine */
	{ { 32, 99 }, { 45, 60 }, { 77, 50 }, { 109, 45 }, { 151, 40 } },	/* metal */
	{ { 32, 99 }, { 83, 40 }, { 157, 20 } },	/* wood */
};

const UBYTE SynthZones[SYNTH_ZONES] = { 0, 44, 60, 76 };
static const UBYTE cycles[SYNTH_ZONES] = { 7, 6, 6, 5 };

/* shape, bell, fade, chorus, chiff, breath, octave, attack, decay, sustain,
   release, vibrato, gain */
const struct Patch SynthPatches[128] = {
	{ S_PIANO, B_NONE, 12, 10, 12, 0, 0, 0, 90, 0, 12, 0, 64 },	/* 1 Acoustic Grand Piano */
	{ S_BRIGHT, B_NONE, 10, 10, 12, 0, 0, 0, 80, 0, 12, 0, 60 },	/* 2 Bright Acoustic Piano */
	{ S_BRIGHT, B_NONE, 14, 24, 8, 0, 0, 0, 90, 0, 14, 0, 60 },	/* 3 Electric Grand Piano */
	{ S_BRIGHT, B_NONE, 10, 56, 12, 0, 0, 0, 80, 0, 12, 0, 58 },	/* 4 Honky-tonk Piano */
	{ S_EPIANO, B_TINE, 18, 24, 0, 0, 0, 0, 110, 0, 14, 0, 62 },	/* 5 Electric Piano 1 */
	{ S_EPIANO, B_TINE, 12, 50, 0, 0, 0, 0, 110, 0, 14, 0, 62 },	/* 6 Electric Piano 2 */
	{ S_HARPSI, B_NONE, 6, 0, 10, 0, 0, 0, 60, 0, 10, 0, 50 },	/* 7 Harpsichord */
	{ S_CLAV, B_NONE, 8, 0, 14, 0, 0, 0, 50, 0, 6, 0, 54 },	/* 8 Clavi */
	{ S_SINE, B_GLOCK, 14, 0, 4, 0, 0, 0, 60, 0, 20, 0, 60 },	/* 9 Celesta */
	{ S_NONE, B_GLOCK, 12, 0, 6, 0, 0, 0, 55, 0, 30, 0, 54 },	/* 10 Glockenspiel */
	{ S_SINE, B_GLOCK, 10, 20, 6, 0, 0, 0, 60, 0, 30, 0, 58 },	/* 11 Music Box */
	{ S_SINE, B_BARS, 18, 0, 0, 0, 0, 0, 120, 0, 40, 6, 62 },	/* 12 Vibraphone */
	{ S_SINE, B_BARS, 24, 0, 10, 0, 0, 0, 24, 0, 16, 0, 70 },	/* 13 Marimba */
	{ S_NONE, B_XYLO, 20, 0, 16, 0, 0, 0, 14, 0, 12, 0, 66 },	/* 14 Xylophone */
	{ S_NONE, B_TUBE, 10, 0, 8, 0, 0, 0, 170, 0, 80, 0, 56 },	/* 15 Tubular Bells */
	{ S_STEEL, B_NONE, 10, 30, 14, 0, 0, 0, 60, 0, 20, 0, 56 },	/* 16 Dulcimer */
	{ S_DRAWBAR, B_NONE, 0, 16, 0, 0, -1, 1, 0, 64, 4, 8, 54 },	/* 17 Drawbar Organ */
	{ S_PERCORGAN, B_NONE, 6, 12, 24, 0, -1, 0, 0, 64, 4, 8, 54 },	/* 18 Percussive Organ */
	{ S_ROCKORGAN, B_NONE, 0, 40, 0, 0, -1, 1, 0, 64, 4, 14, 50 },	/* 19 Rock Organ */
	{ S_CHURCH, B_NONE, 0, 28, 0, 2, -1, 8, 0, 64, 20, 0, 54 },	/* 20 Church Organ */
	{ S_REED, B_NONE, 0, 20, 0, 2, 0, 10, 0, 64, 8, 0, 50 },	/* 21 Reed Organ */
	{ S_REED, B_NONE, 0, 48, 0, 0, 0, 8, 0, 64, 8, 0, 50 },	/* 22 Accordion */
	{ S_REED, B_NONE, -4, 0, 0, 3, 0, 8, 0, 64, 8, 14, 52 },	/* 23 Harmonica */
	{ S_REED, B_NONE, 0, 60, 0, 0, 0, 8, 0, 64, 8, 0, 50 },	/* 24 Tango Accordion */
	{ S_NYLON, B_NONE, 14, 0, 16, 0, 0, 0, 60, 0, 12, 0, 66 },	/* 25 Acoustic Guitar (nylon) */
	{ S_STEEL, B_NONE, 11, 10, 18, 0, 0, 0, 70, 0, 14, 0, 58 },	/* 26 Acoustic Guitar (steel) */
	{ S_JAZZ, B_NONE, 12, 0, 10, 0, 0, 0, 80, 0, 10, 0, 64 },	/* 27 Electric Guitar (jazz) */
	{ S_STEEL, B_NONE, 10, 34, 8, 0, 0, 0, 90, 0, 12, 0, 56 },	/* 28 Electric Guitar (clean) */
	{ S_STEEL, B_NONE, 24, 0, 24, 0, 0, 0, 12, 0, 6, 0, 62 },	/* 29 Electric Guitar (muted) */
	{ S_DIST, B_NONE, 3, 20, 4, 0, 0, 0, 250, 30, 10, 6, 46 },	/* 30 Overdriven Guitar */
	{ S_DIST, B_NONE, 0, 36, 6, 0, 0, 0, 300, 40, 10, 6, 44 },	/* 31 Distortion Guitar */
	{ S_SINE, B_GLOCK, 10, 0, 8, 0, 1, 0, 70, 0, 16, 0, 56 },	/* 32 Guitar Harmonics */
	{ S_BASS, B_NONE, 18, 0, 14, 0, 0, 0, 60, 0, 8, 0, 82 },	/* 33 Acoustic Bass */
	{ S_BASS, B_NONE, 12, 0, 8, 0, 0, 0, 110, 10, 8, 0, 78 },	/* 34 Electric Bass (finger) */
	{ S_SLAP, B_NONE, 12, 0, 16, 0, 0, 0, 100, 10, 8, 0, 70 },	/* 35 Electric Bass (pick) */
	{ S_JAZZ, B_NONE, -3, 12, 0, 0, 0, 3, 160, 20, 10, 8, 80 },	/* 36 Fretless Bass */
	{ S_SLAP, B_NONE, 18, 0, 30, 0, 0, 0, 70, 6, 7, 0, 70 },	/* 37 Slap Bass 1 */
	{ S_SLAP, B_NONE, 14, 0, 34, 0, 0, 0, 70, 6, 7, 0, 68 },	/* 38 Slap Bass 2 */
	{ S_SAW, B_NONE, 14, 16, 0, 0, 0, 0, 80, 20, 8, 0, 66 },	/* 39 Synth Bass 1 */
	{ S_SQUARE, B_NONE, 12, 20, 0, 0, 0, 0, 90, 24, 8, 0, 66 },	/* 40 Synth Bass 2 */
	{ S_VIOLIN, B_NONE, -3, 0, 6, 2, 0, 14, 0, 64, 12, 16, 54 },	/* 41 Violin */
	{ S_VIOLIN, B_NONE, -4, 0, 6, 2, 0, 16, 0, 64, 12, 14, 54 },	/* 42 Viola */
	{ S_VIOLIN, B_NONE, -5, 0, 6, 2, 0, 16, 0, 64, 14, 12, 58 },	/* 43 Cello */
	{ S_VIOLIN, B_NONE, -6, 0, 6, 2, 0, 18, 0, 64, 14, 8, 66 },	/* 44 Contrabass */
	{ S_STRINGS, B_NONE, 0, 50, 0, 3, 0, 14, 0, 64, 16, 24, 52 },	/* 45 Tremolo Strings */
	{ S_NYLON, B_NONE, 26, 0, 16, 0, 0, 0, 14, 0, 12, 0, 72 },	/* 46 Pizzicato Strings */
	{ S_NYLON, B_NONE, 16, 0, 8, 0, 0, 0, 80, 0, 30, 0, 64 },	/* 47 Orchestral Harp */
	{ S_NONE, B_METAL, 22, 0, 24, 0, 0, 0, 60, 0, 40, 0, 90 },	/* 48 Timpani */
	{ S_STRINGS, B_NONE, -2, 56, 0, 2, 0, 20, 0, 64, 26, 6, 50 },	/* 49 String Ensemble 1 */
	{ S_STRINGS, B_NONE, -3, 64, 0, 2, 0, 32, 0, 64, 34, 6, 50 },	/* 50 String Ensemble 2 */
	{ S_SAW, B_NONE, -2, 60, 0, 0, 0, 24, 0, 64, 30, 0, 48 },	/* 51 SynthStrings 1 */
	{ S_SAW, B_NONE, -4, 64, 0, 0, 0, 40, 0, 64, 40, 0, 48 },	/* 52 SynthStrings 2 */
	{ S_AAH, B_NONE, 0, 48, 0, 3, 0, 24, 0, 64, 24, 10, 52 },	/* 53 Choir Aahs */
	{ S_OOH, B_NONE, 0, 40, 0, 3, 0, 24, 0, 64, 24, 10, 56 },	/* 54 Voice Oohs */
	{ S_AAH, B_NONE, -2, 30, 0, 0, 0, 20, 0, 64, 24, 12, 52 },	/* 55 Synth Voice */
	{ S_SAW, B_NONE, 10, 64, 40, 0, 0, 0, 30, 0, 20, 0, 60 },	/* 56 Orchestra Hit */
	{ S_TRUMPET, B_NONE, -5, 0, 4, 0, 0, 5, 0, 60, 8, 8, 50 },	/* 57 Trumpet */
	{ S_TROMBONE, B_NONE, -6, 0, 4, 0, 0, 8, 0, 60, 9, 6, 54 },	/* 58 Trombone */
	{ S_HORN, B_NONE, -6, 0, 4, 0, 0, 8, 0, 60, 9, 0, 70 },	/* 59 Tuba */
	{ S_OBOE, B_NONE, -4, 0, 4, 2, 0, 5, 0, 60, 8, 8, 46 },	/* 60 Muted Trumpet */
	{ S_HORN, B_NONE, -7, 20, 0, 0, 0, 10, 0, 62, 14, 4, 60 },	/* 61 French Horn */
	{ S_TRUMPET, B_NONE, -6, 50, 4, 0, 0, 7, 0, 60, 10, 4, 48 },	/* 62 Brass Section */
	{ S_SAW, B_NONE, -6, 44, 0, 0, 0, 6, 200, 48, 14, 0, 48 },	/* 63 SynthBrass 1 */
	{ S_SAW, B_NONE, -8, 56, 0, 0, 0, 10, 250, 50, 18, 0, 48 },	/* 64 SynthBrass 2 */
	{ S_SAX, B_NONE, -4, 0, 4, 3, 0, 6, 0, 62, 8, 12, 50 },	/* 65 Soprano Sax */
	{ S_SAX, B_NONE, -4, 0, 6, 4, 0, 6, 0, 62, 8, 12, 52 },	/* 66 Alto Sax */
	{ S_SAX, B_NONE, -5, 0, 6, 5, 0, 7, 0, 62, 9, 10, 54 },	/* 67 Tenor Sax */
	{ S_SAX, B_NONE, -5, 0, 6, 4, 0, 7, 0, 62, 9, 6, 58 },	/* 68 Baritone Sax */
	{ S_OBOE, B_NONE, -3, 0, 0, 2, 0, 7, 0, 62, 8, 10, 48 },	/* 69 Oboe */
	{ S_OBOE, B_NONE, -4, 0, 0, 2, 0, 9, 0, 62, 9, 8, 50 },	/* 70 English Horn */
	{ S_BASSOON, B_NONE, -4, 0, 0, 2, 0, 8, 0, 62, 8, 4, 56 },	/* 71 Bassoon */
	{ S_CLARINET, B_NONE, -4, 0, 0, 2, 0, 8, 0, 62, 8, 4, 54 },	/* 72 Clarinet */
	{ S_FLUTE, B_NONE, 0, 0, 10, 4, 0, 7, 0, 62, 8, 10, 50 },	/* 73 Piccolo */
	{ S_FLUTE, B_NONE, 0, 0, 12, 5, 0, 10, 0, 62, 10, 12, 56 },	/* 74 Flute */
	{ S_SOFT, B_NONE, 0, 0, 12, 4, 0, 7, 0, 62, 8, 4, 54 },	/* 75 Recorder */
	{ S_SOFT, B_NONE, 0, 0, 24, 12, 0, 10, 0, 58, 12, 8, 56 },	/* 76 Pan Flute */
	{ S_SINE, B_NONE, 0, 0, 24, 14, 0, 14, 0, 58, 14, 6, 58 },	/* 77 Blown Bottle */
	{ S_FLUTE, B_NONE, 0, 0, 30, 12, 0, 10, 0, 58, 12, 16, 54 },	/* 78 Shakuhachi */
	{ S_SINE, B_NONE, 0, 0, 4, 4, 0, 10, 0, 62, 10, 14, 48 },	/* 79 Whistle */
	{ S_SINE, B_NONE, 0, 0, 6, 3, 0, 8, 0, 62, 10, 8, 52 },	/* 80 Ocarina */
	{ S_SQUARE, B_NONE, 0, 24, 0, 0, 0, 1, 0, 60, 8, 6, 48 },	/* 81 Lead 1 (square) */
	{ S_SAW, B_NONE, 0, 30, 0, 0, 0, 1, 0, 60, 8, 6, 48 },	/* 82 Lead 2 (sawtooth) */
	{ S_FLUTE, B_NONE, 0, 16, 24, 5, 0, 4, 0, 60, 10, 6, 54 },	/* 83 Lead 3 (calliope) */
	{ S_SQUARE, B_NONE, 4, 10, 40, 2, 0, 1, 0, 56, 10, 6, 50 },	/* 84 Lead 4 (chiff) */
	{ S_DIST, B_NONE, 4, 30, 20, 0, 0, 0, 300, 40, 10, 6, 46 },	/* 85 Lead 5 (charang) */
	{ S_AAH, B_NONE, 0, 40, 0, 2, 0, 8, 0, 60, 14, 10, 52 },	/* 86 Lead 6 (voice) */
	{ S_CHURCH, B_NONE, 2, 30, 0, 0, 0, 1, 0, 58, 10, 4, 48 },	/* 87 Lead 7 (fifths) */
	{ S_SAW, B_NONE, 8, 40, 0, 0, 0, 0, 250, 40, 10, 4, 54 },	/* 88 Lead 8 (bass + lead) */
	{ S_PIANO, B_NONE, 4, 50, 4, 2, 0, 2, 300, 30, 60, 0, 54 },	/* 89 Pad 1 (new age) */
	{ S_STRINGS, B_NONE, 2, 60, 0, 0, 0, 50, 0, 60, 60, 0, 52 },	/* 90 Pad 2 (warm) */
	{ S_SAW, B_NONE, 4, 56, 0, 0, 0, 6, 0, 54, 50, 0, 48 },	/* 91 Pad 3 (polysynth) */
	{ S_OOH, B_NONE, 0, 60, 0, 4, 0, 40, 0, 60, 60, 8, 54 },	/* 92 Pad 4 (choir) */
	{ S_VIOLIN, B_GLOCK, 4, 40, 0, 2, 0, 60, 0, 60, 60, 0, 48 },	/* 93 Pad 5 (bowed) */
	{ S_STEEL, B_METAL, 4, 40, 0, 0, 0, 20, 400, 40, 60, 0, 46 },	/* 94 Pad 6 (metallic) */
	{ S_AAH, B_NONE, -2, 64, 0, 4, 0, 60, 0, 60, 70, 6, 50 },	/* 95 Pad 7 (halo) */
	{ S_SAW, B_NONE, -10, 60, 0, 0, 0, 60, 0, 60, 60, 0, 48 },	/* 96 Pad 8 (sweep) */
	{ S_SINE, B_GLOCK, 8, 50, 20, 2, 0, 0, 120, 10, 50, 0, 52 },	/* 97 FX 1 (rain) */
	{ S_CHURCH, B_NONE, -4, 60, 0, 0, 0, 50, 0, 60, 60, 0, 48 },	/* 98 FX 2 (soundtrack) */
	{ S_NONE, B_GLOCK, 6, 0, 8, 0, 0, 0, 130, 0, 50, 0, 52 },	/* 99 FX 3 (crystal) */
	{ S_NYLON, B_NONE, 8, 40, 12, 3, 0, 0, 200, 20, 50, 0, 56 },	/* 100 FX 4 (atmosphere) */
	{ S_BRIGHT, B_GLOCK, 4, 40, 4, 0, 0, 2, 250, 30, 50, 0, 48 },	/* 101 FX 5 (brightness) */
	{ S_OOH, B_METAL, 0, 60, 0, 8, 0, 50, 0, 56, 60, 20, 50 },	/* 102 FX 6 (goblins) */
	{ S_SOFT, B_NONE, 4, 50, 4, 0, 0, 10, 120, 10, 60, 0, 54 },	/* 103 FX 7 (echoes) */
	{ S_SQUARE, B_METAL, 4, 50, 0, 0, 0, 10, 300, 30, 60, 16, 46 },	/* 104 FX 8 (sci-fi) */
	{ S_HARPSI, B_NONE, 4, 24, 10, 0, 0, 0, 90, 0, 16, 6, 50 },	/* 105 Sitar */
	{ S_STEEL, B_NONE, 14, 0, 26, 0, 0, 0, 30, 0, 10, 0, 58 },	/* 106 Banjo */
	{ S_HARPSI, B_NONE, 14, 0, 30, 0, 0, 0, 26, 0, 10, 0, 54 },	/* 107 Shamisen */
	{ S_STEEL, B_NONE, 12, 0, 16, 0, 0, 0, 60, 0, 18, 0, 56 },	/* 108 Koto */
	{ S_SINE, B_WOOD, 16, 0, 12, 0, 0, 0, 40, 0, 14, 0, 64 },	/* 109 Kalimba */
	{ S_REED, B_NONE, 0, 30, 0, 2, 0, 3, 0, 64, 6, 0, 46 },	/* 110 Bag pipe */
	{ S_VIOLIN, B_NONE, -2, 0, 8, 3, 0, 8, 0, 64, 8, 14, 52 },	/* 111 Fiddle */
	{ S_OBOE, B_NONE, 0, 12, 4, 3, 0, 6, 0, 64, 8, 16, 46 },	/* 112 Shanai */
	{ S_NONE, B_GLOCK, 8, 0, 4, 0, 1, 0, 60, 0, 40, 0, 46 },	/* 113 Tinkle Bell */
	{ S_NONE, B_METAL, 14, 0, 8, 0, 0, 0, 30, 0, 20, 0, 54 },	/* 114 Agogo */
	{ S_SOFT, B_STEELDRUM, 14, 10, 8, 0, 0, 0, 50, 0, 24, 0, 60 },	/* 115 Steel Drums */
	{ S_NONE, B_WOOD, 30, 0, 30, 0, 0, 0, 6, 0, 6, 0, 70 },	/* 116 Woodblock */
	{ S_NONE, B_METAL, 30, 0, 40, 0, -1, 0, 40, 0, 30, 0, 96 },	/* 117 Taiko Drum */
	{ S_SINE, B_WOOD, 26, 0, 34, 0, 0, 0, 30, 0, 20, 0, 86 },	/* 118 Melodic Tom */
	{ S_SINE, B_NONE, 10, 0, 20, 0, 0, 0, 30, 0, 20, 0, 86 },	/* 119 Synth Drum */
	{ S_NONE, B_METAL, 0, 0, 0, 64, 0, 200, 0, 64, 10, 0, 40 },	/* 120 Reverse Cymbal */
	{ S_NONE, B_METAL, 20, 0, 64, 40, 0, 0, 10, 0, 10, 0, 64 },	/* 121 Guitar Fret Noise */
	{ S_NONE, B_NONE, 0, 0, 0, 64, 0, 20, 30, 0, 20, 0, 52 },	/* 122 Breath Noise */
	{ S_NONE, B_NONE, 0, 0, 0, 64, 0, 200, 0, 50, 120, 0, 40 },	/* 123 Seashore */
	{ S_SINE, B_GLOCK, 0, 0, 0, 2, 1, 2, 20, 0, 20, 60, 40 },	/* 124 Bird Tweet */
	{ S_NONE, B_METAL, 0, 0, 0, 0, 1, 0, 0, 64, 10, 60, 40 },	/* 125 Telephone Ring */
	{ S_NONE, B_NONE, 0, 64, 0, 64, -1, 40, 0, 64, 60, 60, 46 },	/* 126 Helicopter */
	{ S_NONE, B_NONE, 0, 0, 0, 64, 0, 80, 0, 56, 100, 0, 40 },	/* 127 Applause */
	{ S_NONE, B_METAL, 20, 0, 64, 50, -1, 0, 24, 0, 30, 0, 80 },	/* 128 Gunshot */
};

/* Drums: a tone that falls from one frequency to another, and noise */
enum { WHITE, LOW, HIGH, METAL };

struct DrumSound {
	UWORD	from, to;	/* Hz */
	UBYTE	tone;		/* strength */
	UBYTE	toneTime;	/* 10 ms until 37 % */
	UBYTE	noise;
	UBYTE	noiseTime;	/* 0: it repeats, the envelope ends it */
	UBYTE	color;
	UBYTE	envelope;
	BYTE	pan;
};

enum { E_ONCE, E_LOUD, E_SOFT, E_QUIET, E_OPENHAT, E_CRASH, E_RIDE };

static const struct Patch envelopes[] = {
	/* decay, sustain, release, vibrato, gain */
	{ 0, 0, 0, 0, 0, 0, 0, 0, 0, 64, 10, 0, 64 },
	{ 0, 0, 0, 0, 0, 0, 0, 0, 0, 64, 10, 0, 84 },
	{ 0, 0, 0, 0, 0, 0, 0, 0, 0, 64, 10, 0, 74 },
	{ 0, 0, 0, 0, 0, 0, 0, 0, 0, 64, 10, 0, 44 },
	{ 0, 0, 0, 0, 0, 0, 0, 0, 14, 0, 10, 0, 74 },
	{ 0, 0, 0, 0, 0, 0, 0, 0, 45, 0, 10, 0, 62 },
	{ 0, 0, 0, 0, 0, 0, 0, 0, 34, 0, 10, 0, 64 },
};

#define FIRST_DRUM	35

static const struct DrumSound drums[] = {
	{ 110, 45, 99, 12, 20, 1, LOW, E_LOUD, 0 },		/* 35 acoustic bass drum */
	{ 150, 52, 99, 10, 30, 1, LOW, E_LOUD, 0 },		/* bass drum 1 */
	{ 1700, 1500, 70, 2, 50, 1, HIGH, E_ONCE, 0 },		/* side stick */
	{ 240, 180, 60, 5, 90, 8, WHITE, E_LOUD, 0 },		/* acoustic snare */
	{ 0, 0, 0, 0, 99, 7, WHITE, E_LOUD, 0 },		/* hand clap */
	{ 330, 220, 60, 4, 90, 7, WHITE, E_LOUD, 0 },		/* 40 electric snare */
	{ 110, 70, 99, 16, 14, 2, LOW, E_ONCE, -1 },		/* low floor tom */
	{ 0, 0, 0, 0, 99, 2, METAL, E_SOFT, 1 },		/* closed hi-hat */
	{ 140, 90, 99, 15, 14, 2, LOW, E_ONCE, -1 },		/* high floor tom */
	{ 0, 0, 0, 0, 99, 1, METAL, E_SOFT, 1 },		/* pedal hi-hat */
	{ 170, 110, 99, 14, 14, 2, LOW, E_ONCE, -1 },		/* 45 low tom */
	{ 0, 0, 0, 0, 99, 0, METAL, E_OPENHAT, 1 },		/* open hi-hat */
	{ 205, 135, 99, 13, 14, 2, LOW, E_ONCE, 0 },		/* low-mid tom */
	{ 245, 165, 99, 12, 14, 2, LOW, E_ONCE, 0 },		/* hi-mid tom */
	{ 0, 0, 0, 0, 99, 0, HIGH, E_CRASH, -1 },		/* crash cymbal 1 */
	{ 300, 200, 99, 11, 14, 2, LOW, E_ONCE, 1 },		/* 50 high tom */
	{ 0, 0, 0, 0, 99, 0, METAL, E_RIDE, 1 },		/* ride cymbal 1 */
	{ 0, 0, 0, 0, 99, 0, WHITE, E_CRASH, -1 },		/* Chinese cymbal */
	{ 0, 0, 0, 0, 99, 0, METAL, E_RIDE, 1 },		/* ride bell */
	{ 0, 0, 0, 0, 99, 6, METAL, E_SOFT, 0 },		/* tambourine */
	{ 0, 0, 0, 0, 99, 0, HIGH, E_CRASH, -1 },		/* 55 splash cymbal */
	{ 800, 540, 80, 7, 30, 2, METAL, E_QUIET, 0 },		/* cowbell */
	{ 0, 0, 0, 0, 99, 0, HIGH, E_CRASH, 1 },		/* crash cymbal 2 */
	{ 0, 0, 0, 0, 99, 14, METAL, E_SOFT, -1 },		/* vibraslap */
	{ 0, 0, 0, 0, 99, 0, METAL, E_RIDE, 1 },		/* ride cymbal 2 */
	{ 640, 600, 99, 5, 20, 1, LOW, E_ONCE, 1 },		/* 60 hi bongo */
	{ 450, 420, 99, 6, 20, 1, LOW, E_ONCE, 1 },		/* low bongo */
	{ 380, 360, 99, 3, 40, 1, WHITE, E_ONCE, -1 },		/* mute hi conga */
	{ 360, 330, 99, 10, 24, 1, LOW, E_ONCE, -1 },		/* open hi conga */
	{ 250, 220, 99, 12, 24, 1, LOW, E_ONCE, -1 },		/* low conga */
	{ 420, 390, 99, 9, 50, 3, WHITE, E_LOUD, 1 },		/* 65 high timbale */
	{ 300, 270, 99, 10, 50, 3, WHITE, E_LOUD, 1 },		/* low timbale */
	{ 1130, 1100, 99, 9, 0, 0, METAL, E_QUIET, -1 },		/* high agogo */
	{ 820, 790, 99, 10, 0, 0, METAL, E_QUIET, -1 },		/* low agogo */
	{ 0, 0, 0, 0, 99, 4, HIGH, E_SOFT, -1 },		/* cabasa */
	{ 0, 0, 0, 0, 99, 3, HIGH, E_SOFT, -1 },		/* 70 maracas */
	{ 2300, 2250, 99, 8, 20, 6, HIGH, E_QUIET, 0 },		/* short whistle */
	{ 2300, 2200, 99, 25, 20, 20, HIGH, E_QUIET, 0 },	/* long whistle */
	{ 0, 0, 0, 0, 99, 5, WHITE, E_SOFT, 1 },		/* short guiro */
	{ 0, 0, 0, 0, 99, 14, WHITE, E_SOFT, 1 },		/* long guiro */
	{ 2400, 2350, 99, 3, 30, 1, HIGH, E_ONCE, 0 },		/* 75 claves */
	{ 1100, 1050, 99, 3, 30, 1, WHITE, E_ONCE, 0 },		/* hi wood block */
	{ 780, 740, 99, 4, 30, 1, WHITE, E_ONCE, 0 },		/* low wood block */
	{ 420, 640, 99, 7, 0, 0, LOW, E_QUIET, 1 },		/* mute cuica */
	{ 640, 380, 99, 12, 0, 0, LOW, E_QUIET, 1 },		/* open cuica */
	{ 2900, 2900, 99, 4, 20, 1, HIGH, E_QUIET, -1 },		/* 80 mute triangle */
	{ 2900, 2900, 99, 28, 10, 2, HIGH, E_QUIET, -1 },	/* open triangle */
};

const struct Patch *SynthDrum(LONG note, LONG *pan) {
	const struct DrumSound *d;

	note -= FIRST_DRUM;
	if(note < 0 || note >= (LONG)(sizeof(drums) / sizeof(drums[0]))) return NULL;
	d = &drums[note];
	*pan = d->pan;
	return &envelopes[d->envelope];
}

/* --- how samples are made --- */

/* A whole wave of 256 numbers, 16384 is 1 */
static void MakeSines(WORD *to) {
	LONG i;

	for(i = 0; i < 64; i++) {
		to[i] = sine[i];
		to[64 + i] = sine[64 - i];
		to[128 + i] = -sine[i];
		to[192 + i] = -sine[64 - i];
	}
}

/* -128 to 127 */
static inline LONG Noise(struct Synth *s) {
	ULONG x = s->seed;

	x ^= x << 13;
	x ^= x >> 17;
	x ^= x << 5;
	s->seed = x;
	return (BYTE)(x >> 11);
}

/* The square root of a small number */
static LONG Root(LONG x) {
	LONG r = 0;

	while((r + 1) * (r + 1) <= x) r++;
	return r;
}

/* Brings the numbers to 8 bits, as loud as possible, and measures how loud
   that is for the ear (the average) */
static LONG Finish(struct Sample *to, const WORD *from, LONG length, LONG loop, LONG cycle) {
	LONG i, x, factor, first = length > FRAMES ? length - FRAMES : 0;
	WORD most = 1;
	ULONG sum = 0;

	to->data = SynthMemory(length);
	if(!to->data) return 0;
	for(i = 0; i < length; i++) {
		WORD y = from[i];
		if(y < 0) y = -y;
		if(y > most) most = y;
	}
	factor = (127L << 15) / most;
	if(factor > 32767) factor = 32767;
	for(i = 0; i < length; i++) {
		x = (from[i] * (WORD)factor + 16384) >> 15;
		to->data[i] = x;
		if(i >= first) sum += x < 0 ? -x : x;
	}
	to->length = length;
	to->loop = loop;
	to->cycle = cycle;
	to->loudness = 64;
	if(cycle) {
		// The volume is a square root, too. 60 is somewhere in the middle
		x = sum / (length - first);
		x = Root(64 * 64 * 60 / (x < 8 ? 8 : x));
		to->loudness = x > 110 ? 110 : x;
	}
	return 1;
}

/* One wave: the overtones are sines, so its second half is the first one
   backwards and upside down */
static void MakeWave(WORD *to, LONG size, const WORD *sines, const UBYTE *shape, LONG highest, LONG fade, LONG key) {
	LONG sums[65], i, k, n, half = size / 2, strength;
	LONG spread = 256 / size;

	for(i = 0; i <= half; i++) sums[i] = 0;
	for(k = 0; k < OVERTONES && k < highest; k++) {
		UBYTE phase = 0, step = (k + 1) * spread;
		WORD factor;

		strength = shape[k];
		if(!strength) continue;
		if(fade > 0) {
			LONG left = 256 - 2 * fade * k;
			if(left < 40) left = 40;
			for(n = key; n > 0; n--) strength = strength * left >> 8;
		}
		else if(fade < 0) {
			LONG missing = -fade * k;
			if(missing > 32) missing = 32;
			strength -= strength * missing * (KEYS - key) / (32 * KEYS);
		}
		factor = strength;
		for(i = 0; i <= half; i++, phase += step) sums[i] += factor * sines[phase];
	}
	to[0] = to[half] = 0;
	for(i = 1; i < half; i++) {
		to[i] = sums[i] >> 11;
		to[size - i] = -to[i];
	}
}

LONG SynthMakeSample(struct Synth *s, struct Sample *to, const struct Patch *patch, LONG zone) {
	/* The frequencies in the middle of the zones */
	static const UWORD middle[SYNTH_ZONES] = { 65, 165, 415, 1318 };
	LONG cycle = cycles[zone], size = 1 << cycle, mask = size - 1;
	LONG changes = patch->fade || patch->chiff || patch->bell != B_NONE;
	LONG length = changes ? 2 * FRAMES : FRAMES;
	LONG i, j, k, key, strength, last = 0, rc = 0;
	LONG highest = s->rate * 7 / 16 / middle[zone];
	WORD chorus = patch->chorus;
	WORD *work, *waves, *sines, *out;
	const WORD *a, *b;

	if(highest > size / 2 - 1) highest = size / 2 - 1;
	work = SynthMemory((length + (KEYS + 1) * size + 256) * sizeof(WORD));
	if(!work) return 0;
	waves = work + length;
	sines = waves + (KEYS + 1) * size;
	MakeSines(sines);

	// One wave for each of some moments of the first half
	for(key = 0; key <= (changes ? KEYS : 0); key++)
		MakeWave(waves + key * size, size, sines, shapes[patch->shape], highest, patch->fade, key);

	out = work;
	if(changes) {
		// The first half goes from one to the next
		for(i = 0; i < FRAMES; i += size) {
			WORD part = (i & (FRAMES / KEYS - 1)) >> 2;	// of 256
			a = waves + i / (FRAMES / KEYS) * size;
			b = a + size;
			for(j = size; j > 0; j--, a++) *out++ = *a + (((WORD)(*b++ - *a) * part) >> 8);
		}
	}
	a = waves + (changes ? KEYS : 0) * size;
	for(i = 0; i < FRAMES; i += size)
		for(j = 0; j < size; j++) *out++ = a[j];

	// A second one that is one wave late at the end of each half: the two
	// beat, like several instruments
	if(chorus) {
		LONG same = FRAMES >> cycle, place = 0;
		out = work;
		for(i = 0; i < length; i += same) {
			// (each time a frame further)
			place = (i + i / same) & mask;
			for(j = same; j > 0; j--) {
				*out++ += (a[place] * chorus) >> 6;
				place = (place + 1) & mask;
			}
		}
	}

	// Partials between the overtones. All fit into the part that repeats
	for(k = 0; k < PARTIALS; k++) {
		const UBYTE *bell = bells[patch->bell][k];
		UWORD phase = 0, step = bell[0] << (11 - cycle);
		LONG left = 256 - patch->fade * k;
		WORD factor;
		if(!bell[1] || bell[0] > highest << 5) continue;
		if(left < 80) left = 80;
		if(left > 256) left = 256;
		strength = bell[1] << 4;
		out = work;
		for(i = 0; i < length; i += 512) {
			if(i && i <= FRAMES) strength = strength * left >> 8;
			factor = strength;
			for(j = 512; j > 0; j--, phase += step) *out++ += (factor * sines[phase >> 8]) >> 15;
		}
	}

	if(patch->chiff || patch->breath) {
		for(i = 0; i < (patch->breath ? length : 1024); i++) {
			WORD much = patch->breath * 4;
			if(i < 1024) much += (WORD)(patch->chiff * (WORD)(1024 - i)) >> 8;
			last = (last + Noise(s)) >> 1;
			work[i] += ((WORD)last * much) >> 5;
		}
	}
	rc = Finish(to, work, length, FRAMES, cycle);
	SynthFree(work);
	return rc;
}

LONG SynthMakeDrum(struct Synth *s, struct Sample *to, LONG note) {
	const struct DrumSound *d = &drums[note - FIRST_DRUM];
	/* Six waves that do not fit together, of 65536 at 4000 Hz */
	static const UWORD metal[6] = { 8200, 12160, 14760, 20880, 21600, 32000 };
	LONG repeats = d->noise && !d->noiseTime;
	LONG length, most = s->rate / DRUM_LENGTH, i, j, k, x, noise = 0, last = 0, before, rc;
	LONG tone = (LONG)d->tone << 16, hiss = (LONG)d->noise << 16;
	LONG toneLoss, hissLoss, longest = d->toneTime > d->noiseTime ? d->toneTime : d->noiseTime;
	ULONG frequency = (ULONG)d->from << 8, phase = 0, step = 0, each = 16777216 / s->rate;
	UWORD phases[6], steps[6];
	WORD toneNow, hissNow;
	WORD *work, *sines, *out;

	length = repeats ? FRAMES : longest * 5 * (LONG)s->rate / 100;
	if(length > most && !repeats) length = most;
	length = (length + 15) & ~15;
	work = SynthMemory((length + 256) * sizeof(WORD));
	if(!work) return 0;
	sines = work + length;
	MakeSines(sines);
	// What is lost in 16 frames, of 4096
	toneLoss = d->toneTime ? 6553600L / d->toneTime / (LONG)s->rate : 0;
	hissLoss = d->noiseTime ? 6553600L / d->noiseTime / (LONG)s->rate : 0;
	for(k = 0; k < 6; k++) {
		phases[k] = 0;
		steps[k] = metal[k] * 4000UL / s->rate * 4;
	}
	out = work;
	for(i = 0; i < length; i += 16) {
		if(i) {
			tone -= (tone >> 12) * toneLoss;
			hiss -= (hiss >> 12) * hissLoss;
			frequency -= ((LONG)(frequency - ((ULONG)d->to << 8)) >> 12) * toneLoss * 3;
			// The end without a click
			if(!repeats && length - i <= 128) {
				tone -= tone >> 2;
				hiss -= hiss >> 2;
			}
		}
		toneNow = tone >> 12;
		hissNow = hiss >> 12;
		if(d->tone) step = frequency * each;
		for(j = 16; j > 0; j--) {
			x = 0;
			if(d->tone) {
				x = (toneNow * sines[phase >> 24]) >> 14;
				phase += step;
			}
			if(d->noise) {
				noise = Noise(s);
				if(d->color == LOW) {
					last += (noise - last) >> 2;
					noise = last * 2;
				}
				else if(d->color != WHITE) {
					if(d->color == METAL) {
						noise >>= 1;
						for(k = 0; k < 6; k++) {
							phases[k] += steps[k];
							noise += phases[k] & 0x8000 ? 24 : -24;
						}
					}
					// only what is high
					before = noise - last;
					last = noise;
					noise = before >> 1;
				}
				x += (hissNow * (WORD)noise) >> 7;
			}
			*out++ = x;
		}
	}
	rc = Finish(to, work, length, repeats ? FRAMES : 0, 0);
	SynthFree(work);
	return rc;
}
