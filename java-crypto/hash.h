/*
 * File:    java-crypto/hash.h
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
 * Checksums (hashes) for java.security and javax.crypto. The state is an
 * array of words (an int[] of Java); Java adds the padding at the end.
 */

#ifndef JAMIGA_HASH_H
#define JAMIGA_HASH_H

#include <stddef.h>
#include <stdint.h>

/* The same numbers as in de.jamiga.crypto.Native */
#define HASH_MD5	0
#define HASH_SHA1	1
#define HASH_SHA256	2	/* and SHA-224 */
#define HASH_SHA512	3	/* and SHA-384 */

/* Whole blocks of 64 bytes, with SHA-512 128 */
void HashBlocks(int algorithm, uint32_t *state, const unsigned char *data, size_t blocks);

/* data = hash(data and suffix), count times. data has the size of the hash
   (MD5, SHA-1, SHA-256), and at most 55 bytes together with the suffix */
void HashRepeat(int algorithm, unsigned char *data, const unsigned char *suffix, size_t length, unsigned long count);

/* PBKDF2: u = HMAC(u), t = t ^ u, count times. inner and outer are the states
   after the first block of the HMAC; u and t have the size of the hash */
void HashDerive(int algorithm, const uint32_t *inner, const uint32_t *outer, unsigned char *u, unsigned char *t, unsigned long count);

#endif /* JAMIGA_HASH_H */
