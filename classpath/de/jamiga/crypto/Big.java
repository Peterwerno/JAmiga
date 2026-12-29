/*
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
 */

package de.jamiga.crypto;

import java.math.BigInteger;
import java.security.SecureRandom;

/** Long numbers for RSA, DSA and Diffie-Hellman, with the library */
final class Big
{
  static final BigInteger ZERO = BigInteger.ZERO;
  static final BigInteger ONE = BigInteger.ONE;

  private Big()
  {
  }

  /** b ^ e modulo m, for positive numbers */
  static BigInteger power(BigInteger b, BigInteger e, BigInteger m)
  {
    if (b.signum() < 0 || b.compareTo(m) >= 0)
      b = b.mod(m);
    if (! m.testBit(0) || m.bitLength() < 2 || e.signum() <= 0)
      return b.modPow(e, m);
    byte[] r = Native.power(b.toByteArray(), e.toByteArray(), bytes(m));
    if (r == null)
      throw new OutOfMemoryError();
    return new BigInteger(1, r);
  }

  /** Without a zero in front that is only for the sign */
  static byte[] bytes(BigInteger b)
  {
    byte[] a = b.toByteArray();
    if (a.length < 2 || a[0] != 0)
      return a;
    byte[] c = new byte[a.length - 1];
    System.arraycopy(a, 1, c, 0, c.length);
    return c;
  }

  /** Exactly so many bytes, or null if there are more */
  static byte[] bytes(BigInteger b, int length)
  {
    byte[] a = bytes(b);
    if (a.length > length)
      return null;
    byte[] c = new byte[length];
    System.arraycopy(a, 0, c, length - a.length, a.length);
    return c;
  }

  static BigInteger random(int bits, SecureRandom random)
  {
    byte[] b = new byte[(bits + 7) / 8];
    random.nextBytes(b);
    if (b.length > 0)
      b[0] &= 255 >> 8 * b.length - bits;
    return new BigInteger(1, b);
  }

  /** From 1 to limit - 1 */
  static BigInteger below(BigInteger limit, SecureRandom random)
  {
    BigInteger b;
    do
      b = random(limit.bitLength(), random);
    while (b.signum() == 0 || b.compareTo(limit) >= 0);
    return b;
  }

  /** Numbers up to 2 ^ 32: so few tests are enough for numbers of this length, if these were random */
  static boolean isPrime(BigInteger n, SecureRandom random)
  {
    if (n.bitLength() < 64)
      return n.isProbablePrime(50);
    BigInteger less = n.subtract(ONE);
    int twos = less.getLowestSetBit();
    BigInteger odd = less.shiftRight(twos);
    int tests = n.bitLength() >= 1000 ? 4 : n.bitLength() >= 500 ? 7 : 30;
    while (tests-- > 0)
      {
        BigInteger x = power(below(less, random), odd, n);
        if (x.equals(ONE) || x.equals(less))
          continue;
        int i = 1;
        for (; i < twos; i++)
          {
            x = x.multiply(x).mod(n);
            if (x.equals(less))
              break;
          }
        if (i == twos)
          return false;
      }
    return true;
  }

  /** The first number from this odd one on that passes the quick test, or null */
  static BigInteger next(BigInteger start)
  {
    byte[] p = Native.prime(bytes(start));
    return p == null ? null : new BigInteger(1, p);
  }

  /** A random prime. The product of two with n bits has 2 * n bits. */
  static BigInteger prime(int bits, SecureRandom random)
  {
    for (;;)
      {
        BigInteger p = next(random(bits, random).setBit(bits - 1).setBit(bits - 2).setBit(0));
        if (p != null && p.bitLength() == bits && isPrime(p, random))
          return p;
      }
  }
}
