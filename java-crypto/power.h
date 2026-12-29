/*
 * File:    java-crypto/power.h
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
 * Powers modulo a long number, and primes: for RSA, DSA and Diffie-Hellman.
 * The numbers are those of java-ssl/bignum.h.
 */

#ifndef JAMIGA_POWER_H
#define JAMIGA_POWER_H

#include "bignum.h"

/* Words of memory that Power() and NextPrime() need for numbers of n words */
#define POWER_WORK(n)	(12 * (n))
#define PRIME_WORK(n)	(POWER_WORK(n) + 2 * (n))

/* r (n words) = base (n words) ^ exponent (en words) modulo m (n words, odd) */
void Power(u32 *r, const u32 *base, const u32 *exponent, long en, const u32 *m, long n, u32 *work);

/* Goes on from the odd number p to the next one that has no small factor
   and passes Fermat's test with the base 2. Returns 0 if there is none
   before the highest word would overflow. */
int NextPrime(u32 *p, long n, u32 *work);

#endif /* JAMIGA_POWER_H */
