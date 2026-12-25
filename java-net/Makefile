#
# File:    java-net/Makefile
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
# MakeFile for javanet.library which contains native methods for the
# java.net - package
#

CFLAGS = -O2 -c -Wall -I. -I../include/ -I../src/ -I../ -I../include/SDI/ -D __USE_INLINE__ -D __NOLIBBASE__
LFLAGS = -noixemul -nostartfiles -s

LIBFLAGS = -lm

DDIR = ../build/libs/
LIBNAME = javanet.library

$(DDIR)$(LIBNAME): javanet.o de_jamiga_io_Net.o netserver.o math32.o
	gcc $(LFLAGS) -o $@ *.o $(LIBFLAGS)

javanet.o: javanet.c de_jamiga_io_Net.h netserver.h
	gcc $(CFLAGS) -o $@ javanet.c

de_jamiga_io_Net.o: de_jamiga_io_Net.c de_jamiga_io_Net.h netserver.h
	gcc $(CFLAGS) -o $@ de_jamiga_io_Net.c

netserver.o: netserver.c netserver.h
	gcc $(CFLAGS) -o $@ netserver.c

# 32 bit arithmetic without utility.library
math32.o: ../jamiga/jamint/math32.c
	gcc $(CFLAGS) -o $@ ../jamiga/jamint/math32.c

clean:
	rm *.o
	rm $(DDIR)$(LIBNAME)
