#
# File:    java-lang/Makefile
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
# MakeFile for javalang.library which contains native methods for the
# java.lang - and java.lang.reflect - packages
#

CFLAGS = -O2 -c -Wall -I. -I../include/ -I../src/ -I../ -I../include/SDI/ -D __USE_INLINE__ -D __NOLIBBASE__
#CFLAGS = -O2 -c -Wall -I. -I../include/ -I../src/ -I../ -I../include/SDI/ -D __USE_INLINE__
LFLAGS = -noixemul -nostartfiles -s
#-nostdlib -s
# LIB FLAGS that worked well on classic
#LIBFLAGS = -lamiga -lnix -lm -lbfd -lfl -lauto

LIBFLAGS = -lm

EXECFLAGS = -O2 -Wall -D__USE_INLINE__ -I. -I../ -I ../include/ -I../src
EXELFLAGS = -noixemul -s -lm


DDIR = ../build/libs/
LIBNAME = javalang.library

# examplefuncsgcc.o
$(DDIR)$(LIBNAME): javalang.o java_lang_Double.o java_lang_Math.o java_lang_VMDouble.o java_lang_VMFloat.o
	gcc $(LFLAGS) -o $@ *.o $(LIBFLAGS)
	
javalang.o: javalang.c javalang.h
	gcc $(CFLAGS) -o $@ javalang.c

java_lang_Double.o: java_lang_Double.c java_lang_Double.h
	gcc $(CFLAGS) -o $@ java_lang_Double.c

java_lang_Math.o: java_lang_Math.c java_lang_Math.h
	gcc $(CFLAGS) -o $@ java_lang_Math.c

java_lang_VMDouble.o: java_lang_VMDouble.c java_lang_VMDouble.h
	gcc $(CFLAGS) -o $@ java_lang_VMDouble.c

java_lang_VMFloat.o: java_lang_VMFloat.c java_lang_VMFloat.h
	gcc $(CFLAGS) -o $@ java_lang_VMFloat.c

clean:
	rm *.o
	rm $(DDIR)$(LIBNAME)


