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

import java.security.Key;
import java.security.PrivateKey;
import java.security.PublicKey;

/** What all keys for RSA, DSA and Diffie-Hellman have in common */
abstract class EncodedKey implements Key
{
  private static final long serialVersionUID = 1L;

  private transient byte[] encoded;

  /** X.509 or PKCS #8 */
  abstract byte[] encode();

  private synchronized byte[] encoded()
  {
    if (encoded == null)
      encoded = encode();
    return encoded;
  }

  public byte[] getEncoded()
  {
    return (byte[]) encoded().clone();
  }

  public String getFormat()
  {
    return this instanceof PublicKey ? "X.509" : "PKCS#8";
  }

  public boolean equals(Object o)
  {
    if (o == this)
      return true;
    if (! (this instanceof PublicKey ? o instanceof PublicKey : o instanceof PrivateKey))
      return false;
    return java.util.Arrays.equals(encoded(), ((Key) o).getEncoded());
  }

  public int hashCode()
  {
    byte[] b = encoded();
    int h = 0;
    for (int i = 0; i < b.length; i++)
      h = 31 * h + b[i];
    return h;
  }

  static byte[] publicKey(byte[] algorithm, byte[] key)
  {
    return Der.sequence(algorithm, Der.bits(key));
  }

  static byte[] privateKey(byte[] algorithm, byte[] key)
  {
    return Der.sequence(Der.integer(0), algorithm, Der.octets(key));
  }
}
