/*
 * File:    src/mnemonics.h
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
 * This file defines the structures that contain mnemonic information
 */

#ifndef JAMIGA_MNEMONIC_H
#define JAMIGA_MNEMONIC_H

#define M_SIZE_1			0x00000001
#define M_SIZE_2			0x00000002
#define M_SIZE_3			0x00000003
#define M_SIZE_4			0x00000004
#define M_SIZE_5			0x00000005
#define M_SIZE_MAP		0x0000000F

#define M_USEWIDE			0x00000010		 //
#define M_SIZE_SPECIAL	0x00000020		 // For tableswitch/lookupswitch

#define M_ARG1_SIZE_0	0x00000000
#define M_ARG1_SIZE_1	0x00000100
#define M_ARG1_SIZE_2	0x00000200
#define M_ARG1_SIZE_3	0x00000300
#define M_ARG1_SIZE_4	0x00000400
#define M_ARG1_MAP		0x00000F00
#define M_ARG1_DIV		0x00000100

#define M_ARG2_SIZE_0	0x00000000
#define M_ARG2_SIZE_1	0x00001000
#define M_ARG2_SIZE_2	0x00002000
#define M_ARG2_SIZE_3	0x00003000
#define M_ARG2_SIZE_4	0x00004000
#define M_ARG2_MAP		0x0000F000
#define M_ARG2_DIV		0x00001000

#define M_ISWIDE			0x00010000
#define M_ERROR			0x80000000

#define M_ARG1_CPINDEX	0x00100000
#define M_ARG1_LOCALS   0x00200000
#define M_ARG1_CONST		0x00300000
#define M_ARG1_OFFSET	0x00400000
#define M_ARG1_PRIMTYPE	0x00500000
#define M_ARG1_USE_MAP	0x00F00000

#define M_ARG2_CPINDEX	0x01000000
#define M_ARG2_LOCALS	0x02000000
#define M_ARG2_CONST		0x03000000
#define M_ARG2_OFFSET	0x04000000
#define M_ARG2_PRIMTYPE	0x05000000
#define M_ARG2_USE_MAP	0x0F000000

extern int mnemonicInfo[256];
extern char *mnemonicName[256];

#endif


