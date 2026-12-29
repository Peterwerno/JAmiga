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

/** Eight bytes, of which the lowest bits only make the number of ones odd */
public class DESKeySpec implements KeySpec
{
  public static final int DES_KEY_LEN = 8;

  /** Keys with which encrypting twice gives the text again (alone or in pairs), with the odd number of ones */
  private static final long[] WEAK = {
    0x0101010101010101L, 0xfefefefefefefefeL, 0x1f1f1f1f0e0e0e0eL, 0xe0e0e0e0f1f1f1f1L,
    0x01fe01fe01fe01feL, 0xfe01fe01fe01fe01L, 0x1fe01fe00ef10ef1L, 0xe01fe01ff10ef10eL,
    0x01e001e001f101f1L, 0xe001e001f101f101L, 0x1ffe1ffe0efe0efeL, 0xfe1ffe1ffe0efe0eL,
    0x011f011f010e010eL, 0x1f011f010e010e01L, 0xe0fee0fef1fef1feL, 0xfee0fee0fef1fef1L
  };

  private final byte[] key;

  public DESKeySpec(byte[] key) throws InvalidKeyException
  {
    this(key, 0);
  }

  public DESKeySpec(byte[] key, int offset) throws InvalidKeyException
  {
    check(key, offset, DES_KEY_LEN);
    this.key = new byte[DES_KEY_LEN];
    System.arraycopy(key, offset, this.key, 0, DES_KEY_LEN);
  }

  static void check(byte[] key, int offset, int length) throws InvalidKeyException
  {
    if (key == null)
      throw new InvalidKeyException("null key");
    if (key.length - offset < length)
      throw new InvalidKeyException("Wrong key size");
  }

  public byte[] getKey()
  {
    return (byte[]) key.clone();
  }

  static boolean odd(byte[] key, int offset, int length)
  {
    while (length-- > 0)
      {
        int n = key[offset++];
        n ^= n >> 4;
        n ^= n >> 2;
        n ^= n >> 1;
        if ((n & 1) == 0)
          return false;
      }
    return true;
  }

  public static boolean isParityAdjusted(byte[] key, int offset) throws InvalidKeyException
  {
    check(key, offset, DES_KEY_LEN);
    return odd(key, offset, DES_KEY_LEN);
  }

  public static boolean isWeak(byte[] key, int offset) throws InvalidKeyException
  {
    check(key, offset, DES_KEY_LEN);
    long k = 0;
    for (int i = 0; i < DES_KEY_LEN; i++)
      k = k << 8 | key[offset + i] & 255;
    for (int i = 0; i < WEAK.length; i++)
      if (k == WEAK[i])
        return true;
    return false;
  }
}
