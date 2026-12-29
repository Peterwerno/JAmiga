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

import java.io.ByteArrayOutputStream;
import java.io.IOException;
import java.math.BigInteger;

/** Reads and writes ASN.1 data (DER, and what others write in PKCS #12 files as BER) */
final class Der
{
  static final int INTEGER = 2;
  static final int BITS = 3;
  static final int OCTETS = 4;
  static final int NULL = 5;
  static final int OID = 6;
  static final int BMP = 30;
  static final int SEQUENCE = 0x30;
  static final int SET = 0x31;
  /** + n: [n], with other elements inside */
  static final int CONTEXT = 0xa0;

  private final byte[] data;
  private int at;
  private final int end;

  // the element that was read last
  private int start;
  private int content;
  private int contentEnd;

  Der(byte[] data)
  {
    this(data, 0, data.length);
  }

  private Der(byte[] data, int from, int end)
  {
    this.data = data;
    this.at = from;
    this.end = end;
  }

  boolean more()
  {
    return at < end;
  }

  /** The tag of the next element, or -1 */
  int peek()
  {
    return at < end ? data[at] & 255 : -1;
  }

  private static IOException bad()
  {
    return new IOException("DER input, Integer tag or length error");
  }

  private int next() throws IOException
  {
    if (at >= end)
      throw bad();
    return data[at++] & 255;
  }

  /** Steps over an element and returns its tag */
  int skip() throws IOException
  {
    start = at;
    int tag = next();
    if ((tag & 31) == 31)
      while ((next() & 128) != 0)
        ;
    int length = next();
    if (length == 128)
      {
        // up to two zeros
        content = at;
        int first = start;
        while (true)
          {
            if (at + 2 > end)
              throw bad();
            if (data[at] == 0 && data[at + 1] == 0)
              break;
            int c = content;
            skip();
            content = c;
          }
        start = first;
        contentEnd = at;
        at += 2;
        return tag;
      }
    if (length > 128)
      {
        int n = length - 128;
        if (n > 4)
          throw bad();
        length = 0;
        while (n-- > 0)
          length = length << 8 | next();
      }
    if (length < 0 || length > end - at)
      throw bad();
    content = at;
    at += length;
    contentEnd = at;
    return tag;
  }

  /** What is in the next element, which must have this tag */
  Der in(int tag) throws IOException
  {
    if (skip() != tag)
      throw new IOException("Unexpected ASN.1 tag " + (data[start] & 255) + " instead of " + tag);
    return new Der(data, content, contentEnd);
  }

  Der sequence() throws IOException
  {
    return in(SEQUENCE);
  }

  private byte[] part(int from, int to)
  {
    byte[] b = new byte[to - from];
    System.arraycopy(data, from, b, 0, b.length);
    return b;
  }

  /** The content of a simple element */
  byte[] bytes(int tag) throws IOException
  {
    in(tag);
    return part(content, contentEnd);
  }

  /** The next element with its tag and length */
  byte[] raw() throws IOException
  {
    skip();
    return part(start, at);
  }

  /** Everything that is left */
  byte[] rest()
  {
    return part(at, end);
  }

  BigInteger integer() throws IOException
  {
    byte[] b = bytes(INTEGER);
    if (b.length == 0)
      throw bad();
    return new BigInteger(b);
  }

  /** Also in pieces. tag is OCTETS, or that of a context without 0x20 */
  byte[] octets(int tag) throws IOException
  {
    if (peek() == tag)
      return bytes(tag);
    Der pieces = in(tag | 0x20);
    ByteArrayOutputStream all = new ByteArrayOutputStream();
    while (pieces.more())
      {
        byte[] b = pieces.octets(OCTETS);
        all.write(b, 0, b.length);
      }
    return all.toByteArray();
  }

  byte[] octets() throws IOException
  {
    return octets(OCTETS);
  }

  /** A whole number of bytes */
  byte[] bits() throws IOException
  {
    in(BITS);
    if (contentEnd - content < 1 || data[content] != 0)
      throw bad();
    return part(content + 1, contentEnd);
  }

  String oid() throws IOException
  {
    in(OID);
    StringBuffer s = new StringBuffer();
    long n = 0;
    for (int i = content; i < contentEnd; i++)
      {
        n = n << 7 | data[i] & 127;
        if (data[i] < 0)
          continue;
        if (s.length() == 0)
          {
            int first = (int) Math.min(n / 40, 2);
            s.append(first);
            n -= 40 * first;
          }
        s.append('.').append(n);
        n = 0;
      }
    return s.toString();
  }

  // --- writing ---

  static byte[] make(int tag, byte[] content)
  {
    int n = content.length;
    int extra = n < 128 ? 0 : n < 256 ? 1 : n < 65536 ? 2 : n < 1 << 24 ? 3 : 4;
    byte[] b = new byte[2 + extra + n];
    b[0] = (byte) tag;
    b[1] = (byte) (extra == 0 ? n : 128 + extra);
    for (int i = 0; i < extra; i++)
      b[2 + i] = (byte) (n >> 8 * (extra - 1 - i));
    System.arraycopy(content, 0, b, 2 + extra, n);
    return b;
  }

  static byte[] join(byte[][] parts)
  {
    int n = 0;
    for (int i = 0; i < parts.length; i++)
      n += parts[i].length;
    byte[] b = new byte[n];
    n = 0;
    for (int i = 0; i < parts.length; i++)
      {
        System.arraycopy(parts[i], 0, b, n, parts[i].length);
        n += parts[i].length;
      }
    return b;
  }

  static byte[] sequence(byte[][] parts)
  {
    return make(SEQUENCE, join(parts));
  }

  static byte[] sequence(byte[] a)
  {
    return make(SEQUENCE, a);
  }

  static byte[] sequence(byte[] a, byte[] b)
  {
    return sequence(new byte[][] { a, b });
  }

  static byte[] sequence(byte[] a, byte[] b, byte[] c)
  {
    return sequence(new byte[][] { a, b, c });
  }

  static byte[] integer(BigInteger n)
  {
    return make(INTEGER, n.toByteArray());
  }

  static byte[] integer(int n)
  {
    return integer(BigInteger.valueOf(n));
  }

  static byte[] octets(byte[] b)
  {
    return make(OCTETS, b);
  }

  static byte[] bits(byte[] b)
  {
    return make(BITS, join(new byte[][] { new byte[1], b }));
  }

  static byte[] nothing()
  {
    return new byte[] { NULL, 0 };
  }

  static byte[] oid(String s)
  {
    java.util.StringTokenizer t = new java.util.StringTokenizer(s, ".");
    ByteArrayOutputStream out = new ByteArrayOutputStream();
    long n = 40 * Long.parseLong(t.nextToken());
    n += Long.parseLong(t.nextToken());
    while (true)
      {
        int shift = 0;
        while (n >> shift > 127)
          shift += 7;
        for (; shift >= 0; shift -= 7)
          out.write((int) (n >> shift) & 127 | (shift > 0 ? 128 : 0));
        if (! t.hasMoreTokens())
          return make(OID, out.toByteArray());
        n = Long.parseLong(t.nextToken());
      }
  }
}
