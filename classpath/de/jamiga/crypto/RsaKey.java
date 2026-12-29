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
import java.security.PrivateKey;
import java.security.interfaces.RSAKey;
import java.security.interfaces.RSAPrivateCrtKey;
import java.security.interfaces.RSAPrivateKey;
import java.security.interfaces.RSAPublicKey;

/** Keys for RSA */
abstract class RsaKey extends EncodedKey implements RSAKey
{
  private static final long serialVersionUID = 1L;

  static final String OID = "1.2.840.113549.1.1.1";

  final BigInteger n;

  RsaKey(BigInteger n)
  {
    this.n = n;
  }

  public BigInteger getModulus()
  {
    return n;
  }

  public String getAlgorithm()
  {
    return "RSA";
  }

  private static byte[] algorithm()
  {
    return Der.sequence(Der.oid(OID), Der.nothing());
  }

  /** The operation of the public key; m must be below n */
  static BigInteger open(RSAPublicKey key, BigInteger m)
  {
    return Big.power(m, key.getPublicExponent(), key.getModulus());
  }

  /** The operation of the private key; c must be below n */
  static BigInteger secret(RSAPrivateKey key, BigInteger c)
  {
    if (! (key instanceof RSAPrivateCrtKey))
      return Big.power(c, key.getPrivateExponent(), key.getModulus());
    // With the two primes on their own: a quarter of the work
    RSAPrivateCrtKey k = (RSAPrivateCrtKey) key;
    BigInteger p = k.getPrimeP();
    BigInteger q = k.getPrimeQ();
    if (p.signum() == 0 || q.signum() == 0)
      return Big.power(c, key.getPrivateExponent(), key.getModulus());
    BigInteger a = Big.power(c, k.getPrimeExponentP(), p);
    BigInteger b = Big.power(c, k.getPrimeExponentQ(), q);
    BigInteger m = a.subtract(b).multiply(k.getCrtCoefficient()).mod(p).multiply(q).add(b);
    // A wrong result would tell the primes to everybody who gets it
    if (! Big.power(m, k.getPublicExponent(), n(k)).equals(c))
      throw new ArithmeticException("RSA private key operation failed");
    return m;
  }

  private static BigInteger n(RSAPrivateCrtKey k)
  {
    return k.getModulus();
  }

  static final class Public extends RsaKey implements RSAPublicKey
  {
    private static final long serialVersionUID = 1L;

    private final BigInteger e;

    Public(BigInteger n, BigInteger e)
    {
      super(n);
      this.e = e;
    }

    public BigInteger getPublicExponent()
    {
      return e;
    }

    byte[] encode()
    {
      return publicKey(algorithm(), Der.sequence(Der.integer(n), Der.integer(e)));
    }

    public String toString()
    {
      return "RSA public key, " + n.bitLength() + " bits\n  modulus: " + n + "\n  public exponent: " + e;
    }
  }

  static class Private extends RsaKey implements RSAPrivateKey
  {
    private static final long serialVersionUID = 1L;

    final BigInteger d;

    Private(BigInteger n, BigInteger d)
    {
      super(n);
      this.d = d;
    }

    public BigInteger getPrivateExponent()
    {
      return d;
    }

    byte[] encode()
    {
      return encode(Big.ZERO, Big.ZERO, Big.ZERO, Big.ZERO, Big.ZERO, Big.ZERO);
    }

    final byte[] encode(BigInteger e, BigInteger p, BigInteger q, BigInteger dp, BigInteger dq, BigInteger inverse)
    {
      return privateKey(algorithm(), Der.sequence(new byte[][] {
        Der.integer(0), Der.integer(n), Der.integer(e), Der.integer(d), Der.integer(p), Der.integer(q),
        Der.integer(dp), Der.integer(dq), Der.integer(inverse) }));
    }

    public String toString()
    {
      return "RSA private key, " + n.bitLength() + " bits";
    }
  }

  static final class Crt extends Private implements RSAPrivateCrtKey
  {
    private static final long serialVersionUID = 1L;

    private final BigInteger e, p, q, dp, dq, inverse;

    Crt(BigInteger n, BigInteger e, BigInteger d, BigInteger p, BigInteger q, BigInteger dp, BigInteger dq,
        BigInteger inverse)
    {
      super(n, d);
      this.e = e;
      this.p = p;
      this.q = q;
      this.dp = dp;
      this.dq = dq;
      this.inverse = inverse;
    }

    public BigInteger getPublicExponent()
    {
      return e;
    }

    public BigInteger getPrimeP()
    {
      return p;
    }

    public BigInteger getPrimeQ()
    {
      return q;
    }

    public BigInteger getPrimeExponentP()
    {
      return dp;
    }

    public BigInteger getPrimeExponentQ()
    {
      return dq;
    }

    public BigInteger getCrtCoefficient()
    {
      return inverse;
    }

    byte[] encode()
    {
      return encode(e, p, q, dp, dq, inverse);
    }
  }
}
