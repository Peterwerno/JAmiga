#
# File:    java-util/Makefile
# Project: JAmiga
#
# Copyright (C) 2003-2004 Peter Werno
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
# Peter Werno
# Alpenroderstr. 26
# 65936 Frankfurt
# Germany
#
# info -at- jamiga -dot- org
#

#
# MakeFile for javautil.library which contains native methods for the
# java.util - package
#

CFLAGS = -O2 -c -Wall -I. -I../include/ -I../src/ -I../ -I../include/SDI/ -D __USE_INLINE__ -D __NOLIBBASE__
#CFLAGS = -O2 -c -Wall -I. -I../include/ -I../src/ -I../ -I../include/SDI/ -D __USE_INLINE__
LFLAGS = -noixemul -nostartfiles -nostdlib -s
# LIB FLAGS that worked well on classic
#LIBFLAGS = -lamiga -lnix -lm -lbfd -lfl -lauto

LIBFLAGS = -lm

EXECFLAGS = -O2 -Wall -D__USE_INLINE__ -I. -I../ -I ../include/ -I../src
EXELFLAGS = -noixemul -s -lm


DDIR = ../build/libs/
LIBNAME = javautil.library

# examplefuncsgcc.o
$(DDIR)$(LIBNAME): javautil.o java_util_VMTimeZone.o
	gcc $(LFLAGS) -o $@ *.o $(LIBFLAGS)
	
javautil.o: javautil.c javautil.h
	gcc $(CFLAGS) -o $@ javautil.c

java_util_VMTimeZone.o: java_util_VMTimeZone.c java_util_VMTimeZone.h
	gcc $(CFLAGS) -o $@ java_util_VMTimeZone.c


clean:
	rm *.o
	rm $(DDIR)$(LIBNAME)


