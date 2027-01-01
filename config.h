/*
 * File:    config.h
 * Project: JAmiga
 *
 * Copyright (C) 2003-2004 Peter Werno
 *
 * This library is free software; you can redistribute it and/or
 * modify it under the terms of the GNU Lesser General Public
 * License as published by the Free Software Foundation; either
 * version 2.1 of the License, or (at your option) any later version.
 *
 * This library is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 * Lesser General Public License for more details.
 *
 * You should have received a copy of the GNU Lesser General Public
 * License along with this library; if not, see
 * <https://www.gnu.org/licenses/>.
 *
 * Peter Werno <pwerno@gmx.de>
 *
 */

#ifndef JAMIGA_CONFIG_H
#define JAMIGA_CONFIG_H

// The one place for the version: java -version, "Version java" in the Shell
// and the file names of ci/make-release.sh come from here
#define JAMIGA_VERSION_NUMBER "0.17.0"
#define JAMIGA_VERSION_DATE "31.12.2026"
#define JAMIGA_VERSION "JAmiga " JAMIGA_VERSION_NUMBER " (C) 2003-2026 Peter Werno"

#define JA_CLASSIC 	1
#define JA_AMIGAOS4 	2
#define JA_AROS         3
#define JA_MORPHOS      4
#define JA_MACOSX       5
#define JA_LINUX        6
#define JA_NUOS         7

#define JA_M68000       1
#define JA_M68020       2
#define JA_M68040       3
#define JA_M68060	4
#define JA_PPC		5
#define JA_PPC_ALTIVEC	6
#define JA_INTEL	7

#define JA_REACTION	1
#define JA_MUI		2
#define JA_AQUA		3
#define JA_GTK		4
#define JA_INTUITION    5

/* ---------------------------------------------------------------------
  	The next defines indicate the platform that you want to compile for
	--------------------------------------------------------------------- */

// Uncomment the appropriate define here to indicate your target operating system

// Uncomment the following line to have the configuration auto-detected
#define JA_AUTOCONFIG

//#define JA_TARGETOS JA_CLASSIC
//#define JA_TARGETOS JA_AMIGAOS4
//#define JA_TARGETOS JA_AROS
//#define JA_TARGETOS JA_MORPHOS
//#define JA_TARGETOS JA_MACOSX
//#define JA_TARGETOS JA_LINUX	// Not yet implemented
//#define JA_TARGETOS JA_NUOS		// Not yet implemented

// Uncomment the appropriate define here to indicate the processor for which
// to compile

//#define JA_PROCESSOR JA_M68000
//#define JA_PROCESSOR JA_M68020
//#define JA_PROCESSOR JA_M68040
//#define JA_PROCESSOR JA_M68060
//#define JA_PROCESSOR JA_PPC
//#define JA_PROCESSOR JA_PPC_ALTIVEC
//#define JA_PROCESSOR JA_INTEL

/* -------------------------------------------------------------------
  	The following defines are used for various configuration options:
	------------------------------------------------------------------- */

// Uncomment the appropriate define below for the process handling
#if((JA_TARGETOS == JA_MACOSX) || (JA_TARGETOS == JA_LINUX))
	#define JA_USE_THREADS
#else
	#define JA_USE_PROCESSES
	//#define JA_USE_THREADS
#endif

// Uncomment the appropriate define below for networking
// If you want to enable networking, uncomment the "USE_NET" define.
// Additionally, it is recommended to uncomment the "SEPARATE_NETWORK_PROCESS"
// define on AmigaOS 3.x, as this OS has problems with sharing sockets
// across processes

//#define JA_USE_NET
//#define JA_SEPARATE_NETWORK_PROCESS


// Uncomment the next define to enable the JIT compiler

//#define JA_USE_JIT


/* ----------------------------------------------------------------------
	The following defines are used to select the way that native methods
	are included in the executable program
	---------------------------------------------------------------------- */

// Uncomment the next define to statically link the native methods into
// the code. This will require to use a separate makefile!! Read the docs
// or ask before doing anything here!!!

//#define JA_LINK_STATIC

/* -----------------------------------------------------------------------
	The followind defines are used to identify the GUI System that should
	be used by JAmiga.
	----------------------------------------------------------------------- */

// Uncomment the appropriate define below for your GUI System.

//#define JA_GUI JA_REACTION
//#define JA_GUI JA_MUI
//#define JA_GUI JA_AQUA
//#define JA_GUI JA_GTK

/* -----------------------------------------------------------------------
	Do not change the code below this line
	----------------------------------------------------------------------- */

#ifdef JA_AUTOCONFIG

#undef JA_USE_THREADS
#undef JA_USE_PROCESSES
#undef JA_USE_NET
#undef JA_SEPARATE_NETWORK_PROCESS
#undef JA_USE_JIT
#undef JA_LINK_STATIC

#if defined(__amigaos4__)

#define JA_TARGETOS JA_AMIGAOS4
#define JA_PROCESSOR JA_PPC
#define JA_GUI JA_INTUITION
#define JA_USE_PROCESSES
#define JA_USE_NET
#define JA_LINK_STATIC
#define JA_USE_JIT

#elif defined(__MORPHOS__)

#define JA_TARGETOS JA_MORPHOS
#define JA_PROCESSOR JA_PPC
#define JA_GUI JA_INTUITION
#define JA_USE_PROCESSES
#define JA_USE_NET
#define JA_SEPARATE_NETWORK_PROCESS
#define JA_LINK_STATIC
#define JA_USE_JIT

#elif defined(__AROS__)

#define JA_TARGETOS JA_AROS
#define JA_PROCESSOR JA_INTEL
#define JA_GUI JA_INTUITION
#define JA_USE_PROCESSES

#elif defined(__apple__)

#define JA_TARGETOS JA_MACOSX
#define JA_PROCESSOR JA_PPC
#define JA_GUI JA_AQUA
#define JA_USE_THREADS
#define JA_USE_NET
#define JA_USE_JIT

#else

// Assume classic with 68020
#define JA_TARGETOS JA_CLASSIC
#define JA_PROCESSOR JA_M68020
#define JA_GUI JA_INTUITION
#define JA_USE_PROCESSES
#define JA_USE_NET
#define JA_SEPARATE_NETWORK_PROCESS
#define JA_USE_JIT
#ifdef JAMIGA_JDK17
#define JA_LINK_STATIC
#endif

#endif

#endif /* JA_AUTOCONFIG */

/* JA_AMIGA: exec, dos and Intuition as on the Amiga.
   JA_NATIVE_PPC: the native versions for AmigaOS 4 and MorphOS (ppc/) */
#if (JA_TARGETOS == JA_CLASSIC) || (JA_TARGETOS == JA_AMIGAOS4) || (JA_TARGETOS == JA_MORPHOS)
#define JA_AMIGA
#endif
#if (JA_TARGETOS == JA_AMIGAOS4) || (JA_TARGETOS == JA_MORPHOS)
#define JA_NATIVE_PPC
#endif

/* What CreateNewProcTags() gets for a process of the VM: ppc/native.h has
   its own */
#ifndef JA_NP_NATIVE
#define JA_NP_NATIVE
#define JA_NP_STACK(size) NP_StackSize, (size)
#endif


/* Developer traces at the places where the VM raises a Java exception
   (e.g. "Interpreter.exception.27"). Off by default: programs that catch
   exceptions printed them. Build with -DJAMIGA_DEBUG to see them. */
#ifdef JAMIGA_DEBUG
#define JA_DEBUGTRACE(s) Printf(s)
#else
#define JA_DEBUGTRACE(s) ((void)0)
#endif

#endif /* JAMIGA_CONFIG_H */

