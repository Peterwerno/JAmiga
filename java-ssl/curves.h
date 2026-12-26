/*
 * File:    java-ssl/curves.h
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
 * Elliptic curves and RSA for BearSSL, on top of bignum.h. BearSSL's own
 * versions take the same time for every number, which nobody can measure on
 * an Amiga, and are several times slower.
 */

#ifndef JAMIGA_CURVES_H
#define JAMIGA_CURVES_H

#include "bearssl.h"

/* P-256, P-384 and Curve25519. muladd() is there only for the first two */
extern const br_ec_impl CurvesEC;

uint32_t CurvesVerify(const br_ec_impl *impl, const void *hash, size_t hash_len, const br_ec_public_key *pk, const void *sig, size_t sig_len);

/* RSA with a public key */
uint32_t FastRsaPublic(unsigned char *x, size_t xlen, const br_rsa_public_key *pk);
uint32_t FastRsaVerify(const unsigned char *x, size_t xlen, const unsigned char *hash_oid, size_t hash_len, const br_rsa_public_key *pk, unsigned char *hash_out);

#endif /* JAMIGA_CURVES_H */
