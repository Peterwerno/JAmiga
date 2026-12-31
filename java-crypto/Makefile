#
# File:    java-crypto/Makefile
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
# MakeFile for javacrypto.library which contains the native methods for
# javax.crypto and java.security (de.jamiga.crypto). Long numbers, random
# numbers and the parts of BearSSL are those of ../java-ssl
#

SSL = ../java-ssl/
CFLAGS = -O2 -fomit-frame-pointer -c -Wall -I. -I$(SSL) -I../include/ -I../src/ -I../ -I../include/SDI/ -I$(SSL)bearssl/inc -I$(SSL)bearssl/src -D __USE_INLINE__ -D __NOLIBBASE__
LFLAGS = -noixemul -nostartfiles -s

LIBFLAGS = -lm

DDIR = ../build/libs/
LIBNAME = javacrypto.library

HEADERS = $(wildcard *.h) $(SSL)bignum.h $(SSL)random.h
OBJECTS = javacrypto.o de_jamiga_crypto_Native.o block.o hash.o power.o bignum.o bignum68k.o random.o math64.o math32.o
BEARSSL = $(patsubst %,br_%.o,aes_common aes_big_enc aes_big_dec sha1 sha2small sha2big enc32be dec32be enc32le dec32le enc64be dec64be)

$(DDIR)$(LIBNAME): $(OBJECTS) $(BEARSSL)
	gcc $(LFLAGS) -o $@ $(OBJECTS) $(BEARSSL) $(LIBFLAGS)

%.o: %.c $(HEADERS)
	gcc $(CFLAGS) -o $@ $<

%.o: $(SSL)%.c $(HEADERS)
	gcc $(CFLAGS) -o $@ $<

br_%.o: $(SSL)bearssl/src/%.c
	gcc $(CFLAGS) -o $@ $<

# These choose at run time what to use, for the 68000 too
%68k.o: ../m68k/%68k.S
	gcc -m68020 -c -o $@ $<

# 64 bit arithmetic without utility.library
math64.o: ../m68k/math64.c
	gcc $(CFLAGS) -o $@ $<

# 32 bit arithmetic without utility.library
math32.o: ../m68k/math32.c
	gcc $(CFLAGS) -o $@ $<

clean:
	rm *.o
	rm $(DDIR)$(LIBNAME)
