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

/** What the first block is mixed with */
public class IvParameterSpec implements AlgorithmParameterSpec
{
  private final byte[] iv;

  public IvParameterSpec(byte[] iv)
  {
    this(iv, 0, iv.length);
  }

  public IvParameterSpec(byte[] iv, int offset, int length)
  {
    if (iv == null)
      throw new IllegalArgumentException("IV missing");
    if (length < 0)
      throw new ArrayIndexOutOfBoundsException("len is negative");
    if (iv.length - offset < length)
      throw new IllegalArgumentException("IV buffer too short for given offset/length combination");
    this.iv = new byte[length];
    System.arraycopy(iv, offset, this.iv, 0, length);
  }

  public byte[] getIV()
  {
    return (byte[]) iv.clone();
  }
}
