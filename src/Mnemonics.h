/*
 * File:    Mnemonics.h
 * Project: JAmiga
 *
 * Copyright (C) 2003-2004 Peter Werno
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program; if not, write to the Free Software
 * Foundation, Inc., 59 Temple Place, Suite 330, Boston, MA  02111-1307  USA
 *
 * Peter Werno
 * Alpenroderstr. 26
 * 65936 Frankfurt
 * Germany
 *
 * info -at- jamiga -dot- org
 */


/*
 * Contains the size, names etc. for the Java assembly language mnemonics
 */

#ifndef MNEMONICS_H
#define MNEMONICS_H

#define JAVA_MNEM_SIZEMASK	0x000F
#define JAVA_MNEM_WIDE1		0x0010
#define JAVA_MNEM_WIDE2		0x0020
#define JAVA_MNEM_COMPLEX	0x0040
#define JAVA_MNEM_TWOPARAMS	0x0080
#define JAVA_MNEM_PARAM1NUMERIC	0x0100
#define JAVA_MNEM_PARAM2NUMERIC	0x0200
#define JAVA_MNEM_PARAM1OFFSET	0x0400
#define JAVA_MNEM_WIDE		0x0800
#define JAVA_MNEM_FIRSTPARAM2	0x1000

extern char *mnemonics[256];

// The following array contains the sizes of the opcodes. As some are variable,
// please be advised that:
// Bits 0-3 (0-15) contain the SIZE
// Bit  4   (16)   is set, if the opcode can be "wide"ned by 1
// Bit  5   (32)   is set, if the opcode can be "wide"ned by 2
// Bit  6   (64)   indicates a complex instruction (tableswitch, lookupswitch)
// Bit  7   (128)  is set, if the opcode takes 2 operands
// Bit  8   (256)  is set, if parameter 1 is NUMERIC
// Bit  9   (512)  is set, if parameter 2 is NUMERIC
// Bit 10   (1024) indicates, that parameter 1 is an OFFSET
// Bit 11   (2048) indicates that this is the "wide" opcode
// Bit 12   (4096) indicates that first parameter takes 2 bytes

extern int mnemonicSize[256];

#endif




