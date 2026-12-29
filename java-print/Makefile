#
# File:    java-print/Makefile
# Project: JAmiga
#
# Copyright (C) 2003-2026 Peter Werno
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
# MakeFile for javaprint.library which contains the native methods for
# printing (de.jamiga.print)
#

CFLAGS = -O2 -fomit-frame-pointer -c -Wall -I. -I../include/ -I../src/ -I../ -I../include/SDI/ -D __USE_INLINE__ -D __NOLIBBASE__
LFLAGS = -noixemul -nostartfiles -s

LIBFLAGS = -lm

DDIR = ../build/libs/
LIBNAME = javaprint.library

HEADERS = $(wildcard *.h)
OBJECTS = javaprint.o de_jamiga_print_Device.o math32.o

$(DDIR)$(LIBNAME): $(OBJECTS)
	gcc $(LFLAGS) -o $@ $(OBJECTS) $(LIBFLAGS)

%.o: %.c $(HEADERS)
	gcc $(CFLAGS) -o $@ $<

# 32 bit arithmetic without utility.library
math32.o: ../jamiga/jamint/math32.c
	gcc $(CFLAGS) -o $@ $<

clean:
	rm *.o
	rm $(DDIR)$(LIBNAME)
