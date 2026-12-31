#
# File:    gui/jamint/Makefile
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
# Peter Werno <pwerno@gmx.de>
#
#

#
# MakeFile for jamint.library which contains native methods for the
# de.jamiga.intuition package
#

CFLAGS = -O2 -c -Wall -I. -I../../include/ -I../../src/ -I../../ -I../../include/SDI/ -D __USE_INLINE__ -D __NOLIBBASE__
#CFLAGS = -O2 -c -Wall -I. -I../include/ -I../src/ -I../ -I../include/SDI/ -D __USE_INLINE__
LFLAGS = -noixemul -nostartfiles -s
#-nostdlib -s
# LIB FLAGS that worked well on classic
#LIBFLAGS = -lamiga -lnix -lm -lbfd -lfl -lauto

LIBFLAGS = -lm

DDIR = ../../build/libs/
LIBNAME = jamint.library

# examplefuncsgcc.o
$(DDIR)$(LIBNAME): jamint.o de_jamiga_int_Window.o de_jamiga_int_Screen.o de_jamiga_int_RastPort.o de_jamiga_int_ViewPort.o de_jamiga_int_Gadget.o de_jamiga_int_Menu.o de_jamiga_int_Font.o de_jamiga_int_FileReq.o de_jamiga_int_BitMap.o de_jamiga_int_Clip.o de_jamiga_int_Input.o drawlist.o truecolour.o imgdecode.o math32.o
	gcc $(LFLAGS) -o $@ *.o $(LIBFLAGS)
	
jamint.o: jamint.c jamint.h
	gcc $(CFLAGS) -o $@ jamint.c

de_jamiga_int_Window.o: de_jamiga_int_Window.c de_jamiga_int_Window.h
	gcc $(CFLAGS) -o $@ de_jamiga_int_Window.c

de_jamiga_int_Screen.o: de_jamiga_int_Screen.c de_jamiga_int_Screen.h
	gcc $(CFLAGS) -o $@ de_jamiga_int_Screen.c

de_jamiga_int_RastPort.o: de_jamiga_int_RastPort.c de_jamiga_int_RastPort.h
	gcc $(CFLAGS) -o $@ de_jamiga_int_RastPort.c

de_jamiga_int_ViewPort.o: de_jamiga_int_ViewPort.c de_jamiga_int_ViewPort.h
	gcc $(CFLAGS) -o $@ de_jamiga_int_ViewPort.c

de_jamiga_int_Gadget.o: de_jamiga_int_Gadget.c de_jamiga_int_Gadget.h
	gcc $(CFLAGS) -o $@ de_jamiga_int_Gadget.c

de_jamiga_int_Menu.o: de_jamiga_int_Menu.c de_jamiga_int_Menu.h
	gcc $(CFLAGS) -o $@ de_jamiga_int_Menu.c

de_jamiga_int_Font.o: de_jamiga_int_Font.c de_jamiga_int_Font.h
	gcc $(CFLAGS) -o $@ de_jamiga_int_Font.c

de_jamiga_int_FileReq.o: de_jamiga_int_FileReq.c de_jamiga_int_FileReq.h
	gcc $(CFLAGS) -o $@ de_jamiga_int_FileReq.c

truecolour.o: truecolour.c de_jamiga_int_BitMap.h
	gcc $(CFLAGS) -o $@ truecolour.c

drawlist.o: drawlist.c de_jamiga_int_RastPort.h
	gcc $(CFLAGS) -o $@ drawlist.c

de_jamiga_int_BitMap.o: de_jamiga_int_BitMap.c de_jamiga_int_BitMap.h imgdecode.h
	gcc $(CFLAGS) -o $@ de_jamiga_int_BitMap.c

de_jamiga_int_Clip.o: de_jamiga_int_Clip.c de_jamiga_int_Clip.h jamint.h
	gcc $(CFLAGS) -o $@ de_jamiga_int_Clip.c

de_jamiga_int_Input.o: de_jamiga_int_Input.c de_jamiga_int_Input.h de_jamiga_int_BitMap.h
	gcc $(CFLAGS) -o $@ de_jamiga_int_Input.c

imgdecode.o: imgdecode.c imgdecode.h
	gcc $(CFLAGS) -o $@ imgdecode.c

math32.o: ../../m68k/math32.c
	gcc $(CFLAGS) -o $@ ../../m68k/math32.c

clean:
	rm *.o
	rm $(DDIR)$(LIBNAME)


