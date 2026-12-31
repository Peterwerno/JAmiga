#
# File:    srclib/Makefile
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

# This makefile generates the jamiga.library which contains the main VM
# functionality

NAME=jamiga.library
VERSION=1

CFLAGS = -g -O2 -c -Wall -D__USE_INLINE__ -I. -I../ -I../m68k -I ../include/
#CFLAGS = -O2 -c -Wall -D__USE_INLINE__ -D__NOLIBBASE__ -I. -I../ -I ../include/
LFLAGS = -noixemul -s
# libauto opens libraries automatically on OS4; on 68k libnix does that
LIBS = -lauto -lm

java: main.o jni.o gc.o locking.o monitor.o ctrlc.o threads.o language.o jnienv.o bufread.o class.o fileio.o zipfile.o inflate.o lines.o jconv.o runtime.o interpreter.o jitvm.o jitemit.o jit68k.o jitmath.o vmprof.o mnemonics.o libs.o math32.o reflectlib
	gcc -g -o $@ $(LFLAGS) *.o $(LIBS)

main.o: main.c
	gcc $(CFLAGS) -o $@ main.c

jni.o: jni.c jni.h
	gcc $(CFLAGS) -o $@ jni.c

gc.o:	gc.c gc.h
	gcc $(CFLAGS) -o $@ gc.c

locking.o: locking.c locking.h
	gcc $(CFLAGS) -o $@ locking.c

monitor.o: monitor.c monitor.h locking.h fastsem.h
	gcc $(CFLAGS) -o $@ monitor.c

threads.o: threads.c threads.h ctrlc.h
	gcc $(CFLAGS) -o $@ threads.c

ctrlc.o: ctrlc.c ctrlc.h jit.h monitor.h threads.h
	gcc $(CFLAGS) -o $@ ctrlc.c
language.o: language.c language.h
	gcc $(CFLAGS) -o $@ language.c

jnienv.o: jnienv.c jnienv.h
	gcc $(CFLAGS) -o $@ jnienv.c

lines.o: lines.c lines.h class.h
	gcc $(CFLAGS) -o $@ lines.c

zipfile.o: zipfile.c zipfile.h inflate.h
	gcc $(CFLAGS) -o $@ zipfile.c

inflate.o: inflate.c inflate.h
	gcc $(CFLAGS) -o $@ inflate.c

jconv.o: jconv.c jconv.h
	gcc $(CFLAGS) -o $@ jconv.c

# The JIT for the 68k
jitemit.o: ../m68k/jitemit.c ../m68k/jitemit.h jitcode.h
	gcc $(CFLAGS) -o $@ ../m68k/jitemit.c

vmprof.o: vmprof.c vmprof.h
	gcc $(CFLAGS) -o $@ vmprof.c

# 32 bit multiplication and division without utility.library: the 68k emulation
# of AmigaOS 4.1 now and then crashes at that call when java is started for the
# first time after a boot
math32.o: ../m68k/math32.c
	gcc $(CFLAGS) -o $@ ../m68k/math32.c

jitmath.o: ../m68k/jitmath.S
	gcc $(CFLAGS) -m68000 -o $@ ../m68k/jitmath.S

jitvm.o: jitvm.c jitvm.h jitcode.h jit.h class.h runtime.h
	gcc $(CFLAGS) -o $@ jitvm.c

jit68k.o: ../m68k/jit68k.c jitvm.h jitcode.h jit.h ../m68k/jitemit.h class.h runtime.h
	gcc $(CFLAGS) -o $@ ../m68k/jit68k.c

bufread.o: bufread.c bufread.h
	gcc $(CFLAGS) -o $@ bufread.c

class.o: class.c class.h
	gcc $(CFLAGS) -o $@ class.c

fileio.o: fileio.c fileio.h
	gcc $(CFLAGS) -o $@ fileio.c

runtime.o: runtime.c runtime.h
	gcc $(CFLAGS) -o $@ runtime.c

interpreter.o: interpreter.c interpreter.h
	gcc $(CFLAGS) -o $@ interpreter.c

mnemonics.o: mnemonics.c mnemonics.h
	gcc $(CFLAGS) -o $@ mnemonics.c

libs.o: libs.c libs.h natives.h
	gcc $(CFLAGS) -o $@ libs.c

# Targets for making the native methods that are directly linked into
# the vm
reflectlib: java_lang_reflect_Array.o java_lang_reflect_Const.o java_lang_reflect_Field.o java_lang_reflect_Meth.o java_lang_VMClass.o java_lang_VMClassLoader.o java_lang_VMObject.o java_lang_VMProcess.o java_lang_VMRuntime.o java_lang_VMSecurityMgr.o java_lang_VMSystem.o java_lang_VMThread.o java_lang_Object.o

java_lang_reflect_Array.o: java_lang_reflect_Array.c java_lang_reflect_Array.h
	gcc $(CFLAGS) -o $@ java_lang_reflect_Array.c

java_lang_reflect_Const.o: java_lang_reflect_Const.c java_lang_reflect_Const.h
	gcc $(CFLAGS) -o $@ java_lang_reflect_Const.c

java_lang_reflect_Field.o: java_lang_reflect_Field.c java_lang_reflect_Field.h
	gcc $(CFLAGS) -o $@ java_lang_reflect_Field.c

java_lang_reflect_Meth.o: java_lang_reflect_Meth.c java_lang_reflect_Meth.h
	gcc $(CFLAGS) -o $@ java_lang_reflect_Meth.c

java_lang_Object.o: java_lang_Object.c java_lang_Object.h
	gcc $(CFLAGS) -o $@ java_lang_Object.c

java_lang_VMClass.o: java_lang_VMClass.c java_lang_VMClass.h
	gcc $(CFLAGS) -o $@ java_lang_VMClass.c

java_lang_VMClassLoader.o: java_lang_VMClassLoader.c java_lang_VMClassLoader.h
	gcc $(CFLAGS) -o $@ java_lang_VMClassLoader.c

java_lang_VMObject.o: java_lang_VMObject.c java_lang_VMObject.h
	gcc $(CFLAGS) -o $@ java_lang_VMObject.c

java_lang_VMProcess.o: java_lang_VMProcess.c java_lang_VMProcess.h
	gcc $(CFLAGS) -o $@ java_lang_VMProcess.c

java_lang_VMRuntime.o: java_lang_VMRuntime.c java_lang_VMRuntime.h
	gcc $(CFLAGS) -o $@ java_lang_VMRuntime.c

java_lang_VMSecurityMgr.o: java_lang_VMSecurityMgr.c java_lang_VMSecurityMgr.h
	gcc $(CFLAGS) -o $@ java_lang_VMSecurityMgr.c

java_lang_VMSystem.o: java_lang_VMSystem.c java_lang_VMSystem.h
	gcc $(CFLAGS) -o $@ java_lang_VMSystem.c

java_lang_VMThread.o: java_lang_VMThread.c java_lang_VMThread.h
	gcc $(CFLAGS) -o $@ java_lang_VMThread.c

# The Clean target that forces a recompile
clean:
	rm *.o
	rm java

