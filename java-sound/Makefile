#
# File:    java-sound/Makefile
# Project: JAmiga
#
# Copyright (C) 2026 Peter Werno
#
# This library is free software; you can redistribute it and/or
# modify it under the terms of the GNU Lesser General Public
# License as published by the Free Software Foundation; either
# version 2.1 of the License, or (at your option) any later version.
#
# This library is distributed in the hope that it will be useful,
# but WITHOUT ANY WARRANTY; without even the implied warranty of
# MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
# Lesser General Public License for more details.
#
# You should have received a copy of the GNU Lesser General Public
# License along with this library; if not, see
# <https://www.gnu.org/licenses/>.
#
# Peter Werno <pwerno@gmx.de>
#
#

#
# MakeFile for javasound.library which contains native methods for the
# javax.sound - package
#

CFLAGS = -O2 -c -Wall -I. -I../include/ -I../src/ -I../ -I../include/SDI/ -D __USE_INLINE__ -D __NOLIBBASE__
LFLAGS = -noixemul -nostartfiles -s

LIBFLAGS = -lm

DDIR = ../build/libs/
LIBNAME = javasound.library

$(DDIR)$(LIBNAME): javasound.o de_jamiga_sound_Audio.o de_jamiga_sound_Synth.o de_jamiga_sound_MidiPort.o de_jamiga_sound_Recorder.o soundserver.o synth.o synthbank.o math32.o
	gcc $(LFLAGS) -o $@ *.o $(LIBFLAGS)

javasound.o: javasound.c de_jamiga_sound_Audio.h de_jamiga_sound_Synth.h de_jamiga_sound_MidiPort.h de_jamiga_sound_Recorder.h midiport.h recorder.h soundserver.h
	gcc $(CFLAGS) -o $@ javasound.c

de_jamiga_sound_Audio.o: de_jamiga_sound_Audio.c de_jamiga_sound_Audio.h soundserver.h
	gcc $(CFLAGS) -o $@ de_jamiga_sound_Audio.c

de_jamiga_sound_Synth.o: de_jamiga_sound_Synth.c de_jamiga_sound_Synth.h de_jamiga_sound_Audio.h soundserver.h synth.h
	gcc $(CFLAGS) -o $@ de_jamiga_sound_Synth.c

de_jamiga_sound_MidiPort.o: de_jamiga_sound_MidiPort.c de_jamiga_sound_MidiPort.h de_jamiga_sound_Audio.h soundserver.h midiport.h
	gcc $(CFLAGS) -o $@ de_jamiga_sound_MidiPort.c

de_jamiga_sound_Recorder.o: de_jamiga_sound_Recorder.c de_jamiga_sound_Recorder.h de_jamiga_sound_Audio.h soundserver.h midiport.h recorder.h
	gcc $(CFLAGS) -o $@ de_jamiga_sound_Recorder.c

synth.o: synth.c synth.h
	gcc $(CFLAGS) -o $@ synth.c

synthbank.o: synthbank.c synth.h
	gcc $(CFLAGS) -o $@ synthbank.c

soundserver.o: soundserver.c soundserver.h
	gcc $(CFLAGS) -o $@ soundserver.c

# 32 bit arithmetic without utility.library
math32.o: ../jamiga/jamint/math32.c
	gcc $(CFLAGS) -o $@ ../jamiga/jamint/math32.c

clean:
	rm *.o
	rm $(DDIR)$(LIBNAME)
