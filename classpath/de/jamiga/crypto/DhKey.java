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
import javax.crypto.interfaces.DHKey;
import javax.crypto.interfaces.DHPrivateKey;
import javax.crypto.interfaces.DHPublicKey;
import javax.crypto.spec.DHParameterSpec;

/** Keys for Diffie-Hellman */
abstract class DhKey extends EncodedKey implements DHKey
{
  private static final long serialVersionUID = 1L;

  static final String OID = "1.2.840.113549.1.3.1";

  final BigInteger p, g;
  /** Bits of the private key, 0 if it is not known */
  final int l;
  /** y or x */
  final BigInteger value;

  DhKey(BigInteger p, BigInteger g, int l, BigInteger value)
  {
    this.p = p;
    this.g = g;
    this.l = l;
    this.value = value;
  }

  public DHParameterSpec getParams()
  {
    return l == 0 ? new DHParameterSpec(p, g) : new DHParameterSpec(p, g, l);
  }

  public String getAlgorithm()
  {
    return "DH";
  }

  static byte[] params(BigInteger p, BigInteger g, int l)
  {
    return l == 0 ? Der.sequence(Der.integer(p), Der.integer(g))
      : Der.sequence(Der.integer(p), Der.integer(g), Der.integer(l));
  }

  final byte[] algorithm()
  {
    return Der.sequence(Der.oid(OID), params(p, g, l));
  }

  static final class Public extends DhKey implements DHPublicKey
  {
    private static final long serialVersionUID = 1L;

    Public(BigInteger p, BigInteger g, int l, BigInteger y)
    {
      super(p, g, l, y);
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
      return "Diffie-Hellman public key, " + p.bitLength() + " bits\n  y: " + value.toString(16);
    }
  }

  static final class Private extends DhKey implements DHPrivateKey
  {
    private static final long serialVersionUID = 1L;

    Private(BigInteger p, BigInteger g, int l, BigInteger x)
    {
      super(p, g, l, x);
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
      return "Diffie-Hellman private key, " + p.bitLength() + " bits";
    }
  }
}
