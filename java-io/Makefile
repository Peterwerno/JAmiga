#
# File:    java-io/Makefile
# Project: JAmiga
#
# Copyright (C) 2003-2004 Peter Werno
#
# This program is free software; you can redistribute it and/or modify
# it under the terms of the GNU General Public License as published by
# the Free Software Foundation; either version 2 of the License, or
# (at your option) any later version.
#
# This program is distributed in the hope that it will be useful,
# but WITHOUT ANY WARRANTY; without even the implied warranty of
# MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
# GNU General Public License for more details.
#
# You should have received a copy of the GNU General Public License
# along with this program; if not, write to the Free Software
# Foundation, Inc., 59 Temple Place, Suite 330, Boston, MA  02111-1307  USA
#
# Peter Werno
# Alpenroderstr. 26
# 65936 Frankfurt
# Germany
#
# info -at- jamiga -dot- org
#

#
# MakeFile for javaio.library which contains native methods for the
# java.io - package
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
LIBNAME = javaio.library

# examplefuncsgcc.o
$(DDIR)$(LIBNAME): javaio.o java_io_ObjectInputStream.o java_io_VMFile.o java_io_VMObjectStreamCls.o
	gcc $(LFLAGS) -o $@ *.o $(LIBFLAGS)
	
javaio.o: javaio.c javaio.h
	gcc $(CFLAGS) -o $@ javaio.c

java_io_ObjectInputStream.o: java_io_ObjectInputStream.c java_io_ObjectInputStream.h
	gcc $(CFLAGS) -o $@ java_io_ObjectInputStream.c

java_io_VMFile.o: java_io_VMFile.c java_io_VMFile.h
	gcc $(CFLAGS) -o $@ java_io_VMFile.c

java_io_VMObjectStreamCls.o: java_io_VMObjectStreamCls.c java_io_VMObjectStreamCls.h
	gcc $(CFLAGS) -o $@ java_io_VMObjectStreamCls.c


clean:
	rm *.o
	rm $(DDIR)$(LIBNAME)


