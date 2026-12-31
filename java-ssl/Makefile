#
# File:    java-ssl/Makefile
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
# MakeFile for javassl.library which contains the native methods for https
# (de.jamiga.ssl). bearssl/ is a part of BearSSL and picotls/ a part of picotls,
# see README.md there
#

CFLAGS = -O2 -fomit-frame-pointer -c -Wall -I. -I../include/ -I../src/ -I../ -I../include/SDI/ -Ipicotls -Ibearssl/inc -Ibearssl/src -D __USE_INLINE__ -D __NOLIBBASE__
LFLAGS = -noixemul -nostartfiles -s

LIBFLAGS = -lm

DDIR = ../build/libs/
LIBNAME = javassl.library

HEADERS = $(wildcard *.h)
OBJECTS = javassl.o de_jamiga_ssl_Tls.o tls.o tls13.o picotls/picotls.o random.o curves.o cipher.o bignum.o bignum68k.o cipher68k.o math64.o math32.o
BEARSSL = $(patsubst %.c,%.o,$(wildcard bearssl/src/*.c))

$(DDIR)$(LIBNAME): $(OBJECTS) $(BEARSSL)
	gcc $(LFLAGS) -o $@ $(OBJECTS) $(BEARSSL) $(LIBFLAGS)

%.o: %.c $(HEADERS)
	gcc $(CFLAGS) -o $@ $<

# The protocol of TLS 1.3: small is better than fast here
picotls/picotls.o: picotls/picotls.c picotls/picotls.h picotls/port.h
	gcc $(CFLAGS) -Os -Wno-unused-function -Wno-unused-variable -o $@ $<

# (the compiler crashes with that optimization here)
tls13.o: tls13.c $(HEADERS) picotls/picotls.h
	gcc $(CFLAGS) -fno-split-wide-types -o $@ $<

# These choose at run time what to use, for the 68000 too
%68k.o: ../m68k/%68k.S
	gcc -m68020 -c -o $@ $<

# 64 bit arithmetic without utility.library
math64.o: ../m68k/math64.c
	gcc $(CFLAGS) -o $@ $<

# 32 bit arithmetic without utility.library
math32.o: ../m68k/math32.c
	gcc $(CFLAGS) -o $@ ../m68k/math32.c

clean:
	rm *.o picotls/*.o bearssl/src/*.o
	rm $(DDIR)$(LIBNAME)
