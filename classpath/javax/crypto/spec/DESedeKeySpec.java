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

import java.security.InvalidKeyException;
import java.security.spec.KeySpec;

/** Three keys for DES */
public class DESedeKeySpec implements KeySpec
{
  public static final int DES_EDE_KEY_LEN = 24;

  private final byte[] key;

  public DESedeKeySpec(byte[] key) throws InvalidKeyException
  {
    this(key, 0);
  }

  public DESedeKeySpec(byte[] key, int offset) throws InvalidKeyException
  {
    DESKeySpec.check(key, offset, DES_EDE_KEY_LEN);
    this.key = new byte[DES_EDE_KEY_LEN];
    System.arraycopy(key, offset, this.key, 0, DES_EDE_KEY_LEN);
  }

  public byte[] getKey()
  {
    return (byte[]) key.clone();
  }

  public static boolean isParityAdjusted(byte[] key, int offset) throws InvalidKeyException
  {
    DESKeySpec.check(key, offset, DES_EDE_KEY_LEN);
    return DESKeySpec.odd(key, offset, DES_EDE_KEY_LEN);
  }
}
