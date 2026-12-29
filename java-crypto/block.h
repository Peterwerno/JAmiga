/*
 * File:    java-crypto/block.h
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
 * Block ciphers for javax.crypto. A cipher with its key is an array of
 * words (an int[] of Java): the algorithm, a number, and the round keys.
 */

#ifndef JAMIGA_BLOCK_H
#define JAMIGA_BLOCK_H

#include <stddef.h>
#include <stdint.h>

/* The same numbers as in de.jamiga.crypto.Native */
#define BLOCK_AES		0
#define BLOCK_DES		1
#define BLOCK_DESEDE	2
#define BLOCK_BLOWFISH	3
#define BLOCK_RC2		4
#define BLOCK_RC4		5	/* a stream, only StreamRun() */

#define MODE_ECB	0
#define MODE_CBC	1
#define MODE_PCBC	2
#define MODE_CTR	3
#define MODE_OFB	4
#define MODE_CFB	5

/* Words for a cipher with its key */
int BlockWords(int algorithm);

/* Sets a key. "bits" is the effective length for RC2 only. inverse: to
   decrypt with ECB, CBC or PCBC; the other modes always encrypt a block.
   Returns 0 if the key has a length that is not possible. */
int BlockKey(uint32_t *cipher, int algorithm, const unsigned char *key, size_t length, int bits, int inverse);

/* Whole blocks (with OFB and CFB whole segments); in and out may be the same.
   iv is changed, so that the next call goes on. */
void BlockRun(const uint32_t *cipher, int mode, int decrypt, unsigned char *iv, int segment, const unsigned char *in, unsigned char *out, size_t length);

/* RC4 */
void StreamRun(uint32_t *cipher, const unsigned char *in, unsigned char *out, size_t length);

#endif /* JAMIGA_BLOCK_H */
