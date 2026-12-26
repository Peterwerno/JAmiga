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

package gnu.java.security.x509;

import java.security.PublicKey;

/**
 * The key of a certificate that is neither RSA nor DSA, such as one for an
 * elliptic curve: a program can show it, but not use it.
 */
final class OtherPublicKey implements PublicKey
{
  private final String algorithm;
  private final byte[] encoded;

  OtherPublicKey(String algorithm, byte[] encoded)
  {
    this.algorithm = algorithm;
    this.encoded = encoded;
  }

  public String getAlgorithm()
  {
    return algorithm;
  }

  public String getFormat()
  {
    return "X.509";
  }

  public byte[] getEncoded()
  {
    return (byte[]) encoded.clone();
  }

  public String toString()
  {
    return algorithm + " public key";
  }
}
