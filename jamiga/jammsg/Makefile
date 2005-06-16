#
# File:    jamiga/jammsg/Makefile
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
# MakeFile for jamint.library which contains native methods for the
# org.jamiga.msg package
#

CFLAGS = -O2 -c -Wall -I. -I../../include/ -I../../src/ -I../../ -I../../include/SDI/ -D __USE_INLINE__ -D __NOLIBBASE__
#CFLAGS = -O2 -c -Wall -I. -I../include/ -I../src/ -I../ -I../include/SDI/ -D __USE_INLINE__
LFLAGS = -noixemul -nostartfiles -s
#-nostdlib -s
# LIB FLAGS that worked well on classic
#LIBFLAGS = -lamiga -lnix -lm -lbfd -lfl -lauto

LIBFLAGS = -lm

DDIR = ../../build/libs/
LIBNAME = jammsg.library

# examplefuncsgcc.o
$(DDIR)$(LIBNAME): jammsg.o org_jamiga_msg_MessagePort.o org_jamiga_msg_Message.o
	gcc $(LFLAGS) -o $@ *.o $(LIBFLAGS)
	
jammsg.o: jammsg.c jammsg.h
	gcc $(CFLAGS) -o $@ jammsg.c

org_jamiga_msg_MessagePort.o: org_jamiga_msg_MessagePort.c org_jamiga_msg_MessagePort.h
	gcc $(CFLAGS) -o $@ org_jamiga_msg_MessagePort.c

org_jamiga_msg_Message.o: org_jamiga_msg_Message.c org_jamiga_msg_Message.h
	gcc $(CFLAGS) -o $@ org_jamiga_msg_Message.c

clean:
	rm *.o
	rm $(DDIR)$(LIBNAME)


