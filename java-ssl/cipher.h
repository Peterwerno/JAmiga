/*
 * File:    java-ssl/cipher.h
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
 * The two checksums of TLS that take most of the time for a page:
 * Poly1305 (with ChaCha20) and GHASH (with AES). They replace those of
 * BearSSL, which are made for processors with a quick multiplication.
 */

#ifndef JAMIGA_CIPHER_H
#define JAMIGA_CIPHER_H

#include "bearssl.h"

void CipherInit(int fast);
void FastPoly1305(const void *key, const void *iv, void *data, size_t len, const void *aad, size_t aad_len, void *tag, br_chacha20_run ichacha, int encrypt);
void FastGhash(void *y, const void *h, const void *data, size_t len);

#endif /* JAMIGA_CIPHER_H */
