/*
 * File:    java-sound/midiport.h
 * Project: JAmiga
 *
 * Copyright (C) 2026 Peter Werno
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


/*
 * The serial port with a MIDI interface: 31250 baud, 8 bits, no parity.
 *
 * On a classic Amiga this works with the hardware itself, as camd.library
 * does it: misc.resource hands out the port, one interrupt receives and one
 * sends. serial.device would lose bytes on a 68000, tells nothing about when
 * a byte came, and AROS has none for the Amiga. Each byte gets its time in
 * the interrupt, so that a recording does not depend on how busy the Java
 * threads are or on the garbage collector.
 *
 * On MorphOS and AmigaOS 4, and if a program names a device (that of a card
 * with more ports for example), it is a device like serial.device.
 *
 * One program at a time can have the port.
 */

#ifndef JAMIGA_MIDIPORT_H
#define JAMIGA_MIDIPORT_H

#include <exec/types.h>

/* results, as in soundserver.h, and one more (known to de.jamiga.sound.MidiPort) */
#define MIDI_ERROR_BUSY	(-7)	/* another program has the port */

/* flags beside a byte */
#define MIDIF_LOST	0x100	/* something before it was lost */

/* When the library is loaded */
void MidiInit(void);

/* A program ends */
void ForgetMidi(APTR owner);

#endif /* JAMIGA_MIDIPORT_H */
