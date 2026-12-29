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

package javax.crypto.spec;

import java.security.spec.AlgorithmParameterSpec;
import java.util.Arrays;

/** For RC2: how many bits of the key count, and the IV */
public class RC2ParameterSpec implements AlgorithmParameterSpec
{
  private final int bits;
  private final byte[] iv;

  public RC2ParameterSpec(int bits)
  {
    this.bits = bits;
    iv = null;
  }

  public RC2ParameterSpec(int bits, byte[] iv)
  {
    this(bits, iv, 0);
  }

  public RC2ParameterSpec(int bits, byte[] iv, int offset)
  {
    this.bits = bits;
    this.iv = copy(iv, offset, 8);
  }

  static byte[] copy(byte[] iv, int offset, int length)
  {
    if (iv == null)
      throw new IllegalArgumentException("IV missing");
    if (iv.length - offset < length)
      throw new IllegalArgumentException("IV too short");
    byte[] b = new byte[length];
    System.arraycopy(iv, offset, b, 0, length);
    return b;
  }

  public int getEffectiveKeyBits()
  {
    return bits;
  }

  /** null: none was given */
  public byte[] getIV()
  {
    return iv == null ? null : (byte[]) iv.clone();
  }

  public boolean equals(Object o)
  {
    return o == this || o instanceof RC2ParameterSpec && bits == ((RC2ParameterSpec) o).bits
      && Arrays.equals(iv, ((RC2ParameterSpec) o).iv);
  }

  public int hashCode()
  {
    int h = 0;
    if (iv != null)
      for (int i = 1; i < iv.length; i++)
        h += iv[i] * i;
    return h + bits;
  }
}
