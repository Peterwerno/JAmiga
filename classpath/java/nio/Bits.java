/*
 * File:    classpath/java/nio/Bits.java
 * Project: JAmiga
 *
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
 *
 */

package java.nio;

/**
 * Numbers in an array of bytes, with the low (little) or the high byte first
 */
final class Bits
{
  private Bits()
  {
  }

  static short getShort(byte[] d, int i, boolean little)
  {
    return little ? (short) (d[i] & 0xff | d[i + 1] << 8) : (short) (d[i] << 8 | d[i + 1] & 0xff);
  }

  static void putShort(byte[] d, int i, short v, boolean little)
  {
    if (little)
      {
        d[i] = (byte) v;
        d[i + 1] = (byte) (v >> 8);
      }
    else
      {
        d[i] = (byte) (v >> 8);
        d[i + 1] = (byte) v;
      }
  }

  static char getChar(byte[] d, int i, boolean little)
  {
    return (char) getShort(d, i, little);
  }

  static void putChar(byte[] d, int i, char v, boolean little)
  {
    putShort(d, i, (short) v, little);
  }

  static int getInt(byte[] d, int i, boolean little)
  {
    if (little)
      return d[i] & 0xff | (d[i + 1] & 0xff) << 8 | (d[i + 2] & 0xff) << 16 | d[i + 3] << 24;
    return d[i] << 24 | (d[i + 1] & 0xff) << 16 | (d[i + 2] & 0xff) << 8 | d[i + 3] & 0xff;
  }

  static void putInt(byte[] d, int i, int v, boolean little)
  {
    if (little)
      {
        d[i] = (byte) v;
        d[i + 1] = (byte) (v >> 8);
        d[i + 2] = (byte) (v >> 16);
        d[i + 3] = (byte) (v >> 24);
      }
    else
      {
        d[i] = (byte) (v >> 24);
        d[i + 1] = (byte) (v >> 16);
        d[i + 2] = (byte) (v >> 8);
        d[i + 3] = (byte) v;
      }
  }

  static long getLong(byte[] d, int i, boolean little)
  {
    int a = getInt(d, i, little);
    int b = getInt(d, i + 4, little);
    return little ? (long) b << 32 | a & 0xffffffffL : (long) a << 32 | b & 0xffffffffL;
  }

  static void putLong(byte[] d, int i, long v, boolean little)
  {
    putInt(d, little ? i + 4 : i, (int) (v >> 32), little);
    putInt(d, little ? i : i + 4, (int) v, little);
  }

  static float getFloat(byte[] d, int i, boolean little)
  {
    return Float.intBitsToFloat(getInt(d, i, little));
  }

  static void putFloat(byte[] d, int i, float v, boolean little)
  {
    putInt(d, i, Float.floatToRawIntBits(v), little);
  }

  static double getDouble(byte[] d, int i, boolean little)
  {
    return Double.longBitsToDouble(getLong(d, i, little));
  }

  static void putDouble(byte[] d, int i, double v, boolean little)
  {
    putLong(d, i, Double.doubleToRawLongBits(v), little);
  }
}
