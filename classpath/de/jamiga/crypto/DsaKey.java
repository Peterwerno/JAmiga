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
import java.security.interfaces.DSAKey;
import java.security.interfaces.DSAParams;
import java.security.interfaces.DSAPrivateKey;
import java.security.interfaces.DSAPublicKey;
import java.security.spec.DSAParameterSpec;

/** Keys for DSA */
abstract class DsaKey extends EncodedKey implements DSAKey
{
  private static final long serialVersionUID = 1L;

  static final String OID = "1.2.840.10040.4.1";

  // null: the key has none (it is from a certificate whose issuer has the same)
  final BigInteger p, q, g;
  /** y or x */
  final BigInteger value;

  DsaKey(BigInteger p, BigInteger q, BigInteger g, BigInteger value)
  {
    this.p = p;
    this.q = q;
    this.g = g;
    this.value = value;
  }

  public DSAParams getParams()
  {
    return p == null ? null : new DSAParameterSpec(p, q, g);
  }

  public String getAlgorithm()
  {
    return "DSA";
  }

  static byte[] params(BigInteger p, BigInteger q, BigInteger g)
  {
    return Der.sequence(Der.integer(p), Der.integer(q), Der.integer(g));
  }

  final byte[] algorithm()
  {
    return p == null ? Der.sequence(Der.oid(OID)) : Der.sequence(Der.oid(OID), params(p, q, g));
  }

  static final class Public extends DsaKey implements DSAPublicKey
  {
    private static final long serialVersionUID = 1L;

    Public(BigInteger p, BigInteger q, BigInteger g, BigInteger y)
    {
      super(p, q, g, y);
    }

    public BigInteger getY()
    {
      return value;
    }

    byte[] encode()
    {
      return publicKey(algorithm(), Der.integer(value));
    }

    public String toString()
    {
      return "DSA public key" + (p == null ? "" : ", " + p.bitLength() + " bits") + "\n  y: " + value.toString(16);
    }
  }

  static final class Private extends DsaKey implements DSAPrivateKey
  {
    private static final long serialVersionUID = 1L;

    Private(BigInteger p, BigInteger q, BigInteger g, BigInteger x)
    {
      super(p, q, g, x);
    }

    public BigInteger getX()
    {
      return value;
    }

    byte[] encode()
    {
      return privateKey(algorithm(), Der.integer(value));
    }

    public String toString()
    {
      return "DSA private key" + (p == null ? "" : ", " + p.bitLength() + " bits");
    }
  }
}
