/*
 * File:    java-sound/recorder.h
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
 * Records from a sampler at the parallel port: it puts a number from 0 to 255
 * there, 128 is silence. Nothing tells if there is one.
 *
 * Only for machines with the chips of the Amiga: an interrupt of a timer in
 * the CIA B reads the port for each sample, with a vector of its own. open() measures how long that takes and
 * chooses a rate that leaves the program half of the processor. read() makes
 * the rate the program wants of it.
 *
 * One program at a time can have the port.
 */

#ifndef JAMIGA_RECORDER_H
#define JAMIGA_RECORDER_H

#include <exec/types.h>

/* When the library is loaded */
void RecorderInit(void);

/* A program ends */
void ForgetRecorder(APTR owner);

#endif /* JAMIGA_RECORDER_H */
