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

import java.security.DigestException;
import java.security.MessageDigestSpi;

/** Checksums (hashes): MD5, SHA-1 and SHA-2 by the library, MD2 and MD4 here */
public abstract class Digest extends MessageDigestSpi implements Cloneable
{
  private final int algorithm;
  private final int size;
  private int[] state;
  private byte[] buffer;
  private long length;

  /** @param size of the result in bytes */
  Digest(int algorithm, int size)
  {
    this.algorithm = algorithm;
    this.size = size;
    buffer = new byte[blockSize()];
    state = start();
  }

  abstract int[] start();

  /** Bytes in a block */
  int blockSize()
  {
    return algorithm == Native.SHA512 ? 128 : 64;
  }

  void blocks(int[] state, byte[] data, int offset, int count)
  {
    Native.hash(algorithm, state, data, offset, count);
  }

  boolean littleEndian()
  {
    return algorithm == Native.MD5;
  }

  final int algorithm()
  {
    return algorithm;
  }

  /** The state after whole blocks only */
  final int[] state()
  {
    return (int[]) state.clone();
  }

  protected int engineGetDigestLength()
  {
    return size;
  }

  protected void engineReset()
  {
    state = start();
    length = 0;
    java.util.Arrays.fill(buffer, (byte) 0);
  }

  protected void engineUpdate(byte b)
  {
    int at = (int) length & buffer.length - 1;
    buffer[at] = b;
    length++;
    if (at == buffer.length - 1)
      blocks(state, buffer, 0, 1);
  }

  protected void engineUpdate(byte[] data, int offset, int count)
  {
    if (offset < 0 || count < 0 || offset > data.length - count)
      throw new ArrayIndexOutOfBoundsException();
    int block = buffer.length;
    int at = (int) length & block - 1;
    length += count;
    if (at > 0)
      {
        int n = Math.min(block - at, count);
        System.arraycopy(data, offset, buffer, at, n);
        offset += n;
        count -= n;
        if (at + n < block)
          return;
        blocks(state, buffer, 0, 1);
      }
    if (count >= block)
      {
        blocks(state, data, offset, count / block);
        offset += count - count % block;
        count %= block;
      }
    System.arraycopy(data, offset, buffer, 0, count);
  }

  protected byte[] engineDigest()
  {
    int block = buffer.length;
    int at = (int) length & block - 1;
    int field = block >> 3;
    byte[] end = new byte[at + 1 + field > block ? 2 * block : block];
    System.arraycopy(buffer, 0, end, 0, at);
    end[at] = (byte) 0x80;
    long bits = length << 3;
    for (int i = 0; i < 8; i++)
      end[littleEndian() ? end.length - 8 + i : end.length - 1 - i] = (byte) (bits >> 8 * i);
    blocks(state, end, 0, end.length / block);
    byte[] result = new byte[size];
    for (int i = 0; i < size; i++)
      result[i] = (byte) (state[i >> 2] >> (littleEndian() ? 8 * (i & 3) : 24 - 8 * (i & 3)));
    engineReset();
    return result;
  }

  protected int engineDigest(byte[] out, int offset, int length) throws DigestException
  {
    if (length < size)
      throw new DigestException("Length must be at least " + size + " for this digest");
    if (offset < 0 || offset > out.length - length)
      throw new DigestException("Buffer too short to store digest");
    System.arraycopy(engineDigest(), 0, out, offset, size);
    return size;
  }

  public Object clone() throws CloneNotSupportedException
  {
    Digest d = (Digest) super.clone();
    d.state = (int[]) state.clone();
    d.buffer = (byte[]) buffer.clone();
    return d;
  }

  /** MD5, SHA1, SHA224 ... */
  static Digest of(String name)
  {
    if (name.equals("MD5"))
      return new MD5();
    if (name.equals("SHA1"))
      return new SHA1();
    if (name.equals("SHA224"))
      return new SHA224();
    if (name.equals("SHA256"))
      return new SHA256();
    if (name.equals("SHA384"))
      return new SHA384();
    if (name.equals("SHA512"))
      return new SHA512();
    if (name.equals("MD2"))
      return new MD2();
    if (name.equals("MD4"))
      return new MD4();
    throw new IllegalArgumentException(name);
  }

  final byte[] of(byte[] data)
  {
    engineUpdate(data, 0, data.length);
    return engineDigest();
  }

  public static final class MD5 extends Digest
  {
    public MD5()
    {
      super(Native.MD5, 16);
    }

    int[] start()
    {
      return new int[] { 0x67452301, 0xefcdab89, 0x98badcfe, 0x10325476 };
    }
  }

  public static final class SHA1 extends Digest
  {
    public SHA1()
    {
      super(Native.SHA1, 20);
    }

    int[] start()
    {
      return new int[] { 0x67452301, 0xefcdab89, 0x98badcfe, 0x10325476, 0xc3d2e1f0 };
    }
  }

  public static final class SHA224 extends Digest
  {
    public SHA224()
    {
      super(Native.SHA256, 28);
    }

    int[] start()
    {
      return new int[] { 0xc1059ed8, 0x367cd507, 0x3070dd17, 0xf70e5939, 0xffc00b31, 0x68581511, 0x64f98fa7, 0xbefa4fa4 };
    }
  }

  public static final class SHA256 extends Digest
  {
    public SHA256()
    {
      super(Native.SHA256, 32);
    }

    int[] start()
    {
      return new int[] { 0x6a09e667, 0xbb67ae85, 0x3c6ef372, 0xa54ff53a, 0x510e527f, 0x9b05688c, 0x1f83d9ab, 0x5be0cd19 };
    }
  }

  public static final class SHA384 extends Digest
  {
    public SHA384()
    {
      super(Native.SHA512, 48);
    }

    int[] start()
    {
      return new int[] { 0xcbbb9d5d, 0xc1059ed8, 0x629a292a, 0x367cd507, 0x9159015a, 0x3070dd17, 0x152fecd8, 0xf70e5939,
                         0x67332667, 0xffc00b31, 0x8eb44a87, 0x68581511, 0xdb0c2e0d, 0x64f98fa7, 0x47b5481d, 0xbefa4fa4 };
    }
  }

  public static final class SHA512 extends Digest
  {
    public SHA512()
    {
      super(Native.SHA512, 64);
    }

    int[] start()
    {
      return new int[] { 0x6a09e667, 0xf3bcc908, 0xbb67ae85, 0x84caa73b, 0x3c6ef372, 0xfe94f82b, 0xa54ff53a, 0x5f1d36f1,
                         0x510e527f, 0xade682d1, 0x9b05688c, 0x2b3e6c1f, 0x1f83d9ab, 0xfb41bd6b, 0x5be0cd19, 0x137e2179 };
    }
  }

  /** RFC 1320 */
  public static final class MD4 extends Digest
  {
    public MD4()
    {
      super(-1, 16);
    }

    int[] start()
    {
      return new int[] { 0x67452301, 0xefcdab89, 0x98badcfe, 0x10325476 };
    }

    boolean littleEndian()
    {
      return true;
    }

    private static final String ORDER = "0123456789abcdef048c159d26ae37bf082a4c6e195d3b7f";
    private static final int[] SHIFTS = { 3, 7, 11, 19, 3, 5, 9, 13, 3, 9, 11, 15 };

    void blocks(int[] state, byte[] data, int offset, int count)
    {
      int[] x = new int[16];
      for (; count > 0; count--, offset += 64)
        {
          for (int i = 0; i < 16; i++)
            x[i] = data[offset + 4 * i] & 255 | (data[offset + 4 * i + 1] & 255) << 8
              | (data[offset + 4 * i + 2] & 255) << 16 | data[offset + 4 * i + 3] << 24;
          int a = state[0], b = state[1], c = state[2], d = state[3];
          for (int i = 0; i < 48; i++)
            {
              int f = i < 16 ? b & c | ~b & d : i < 32 ? (b & c | b & d | c & d) + 0x5a827999 : (b ^ c ^ d) + 0x6ed9eba1;
              f += a + x[Character.digit(ORDER.charAt(i), 16)];
              int s = SHIFTS[(i >> 4) * 4 + (i & 3)];
              a = d;
              d = c;
              c = b;
              b = f << s | f >>> 32 - s;
            }
          state[0] += a;
          state[1] += b;
          state[2] += c;
          state[3] += d;
        }
    }
  }

  /** RFC 1319: another way to fill up the last block, so nothing is taken from above but the interface */
  public static final class MD2 extends Digest
  {
    private static byte[] table;
    private byte[] x = new byte[48];
    private byte[] sum = new byte[16];
    private int used;

    public MD2()
    {
      super(-2, 16);
    }

    int[] start()
    {
      return new int[0];
    }

    /** The digits of pi mix the numbers from 0 to 255 */
    private static synchronized byte[] table()
    {
      if (table != null)
        return table;
      String pi = Pi.DIGITS;
      byte[] s = new byte[256];
      for (int i = 0; i < 256; i++)
        s[i] = (byte) i;
      int at = 0;
      for (int i = 2; i <= 256; i++)
        {
          int x, y;
          do
            {
              x = pi.charAt(at++) - '0';
              y = 10;
              while (y < i)
                {
                  x = x * 10 + pi.charAt(at++) - '0';
                  y *= 10;
                }
            }
          while (x >= i * (y / i));
          x %= i;
          byte b = s[x];
          s[x] = s[i - 1];
          s[i - 1] = b;
        }
      return table = s;
    }

    private void block()
    {
      byte[] s = table();
      int c = sum[15];
      for (int i = 0; i < 16; i++)
        {
          c = sum[i] ^= s[(x[16 + i] ^ c) & 255];
          x[32 + i] = (byte) (x[16 + i] ^ x[i]);
        }
      int t = 0;
      for (int i = 0; i < 18; i++)
        {
          for (int j = 0; j < 48; j++)
            t = (x[j] ^= s[t]) & 255;
          t = t + i & 255;
        }
      used = 0;
    }

    protected void engineUpdate(byte b)
    {
      x[16 + used++] = b;
      if (used == 16)
        block();
    }

    protected void engineUpdate(byte[] data, int offset, int count)
    {
      for (int i = 0; i < count; i++)
        engineUpdate(data[offset + i]);
    }

    protected byte[] engineDigest()
    {
      for (int n = 16 - used; ; )
        {
          engineUpdate((byte) n);
          if (used == 0)
            break;
        }
      System.arraycopy(sum, 0, x, 16, 16);
      block();
      byte[] result = new byte[16];
      System.arraycopy(x, 0, result, 0, 16);
      engineReset();
      return result;
    }

    protected void engineReset()
    {
      // (called by the constructor above, too)
      x = new byte[48];
      sum = new byte[16];
      used = 0;
    }

    int blockSize()
    {
      return 16;
    }

    public Object clone() throws CloneNotSupportedException
    {
      MD2 d = (MD2) super.clone();
      d.x = (byte[]) x.clone();
      d.sum = (byte[]) sum.clone();
      return d;
    }
  }
}
