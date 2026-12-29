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

package de.jamiga.ldap;

import java.io.IOException;
import java.io.UnsupportedEncodingException;

/**
 * The part of ASN.1 BER that LDAP uses (RFC 2251, 5.1). An object is either
 * written, from begin() to toByteArray(), or read, from a piece of an array.
 */
final class Ber
{
  static final int BOOLEAN = 1, INTEGER = 2, OCTETS = 4, ENUMERATED = 10, SEQUENCE = 0x30, SET = 0x31;

  private byte[] data;
  private int pos;
  private int end;

  /** For writing */
  Ber()
  {
    data = new byte[256];
  }

  /** For reading */
  Ber(byte[] data, int pos, int length)
  {
    this.data = data;
    this.pos = pos;
    end = pos + length;
  }

  // --- writing ---

  private void room(int n)
  {
    if (pos + n <= data.length)
      return;
    byte[] more = new byte[Math.max(pos + n, 2 * data.length)];
    System.arraycopy(data, 0, more, 0, pos);
    data = more;
  }

  /** Begins something with parts; the result is for finish() */
  int begin(int tag)
  {
    room(2);
    data[pos++] = (byte) tag;
    return ++pos;
  }

  /** Now the length is known */
  void finish(int start)
  {
    int length = pos - start;
    if (length < 128)
      {
        data[start - 1] = (byte) length;
        return;
      }
    int n = length < 0x100 ? 1 : length < 0x10000 ? 2 : length < 0x1000000 ? 3 : 4;
    room(n);
    System.arraycopy(data, start, data, start + n, length);
    data[start - 1] = (byte) (0x80 | n);
    for (int i = n; --i >= 0; length >>= 8)
      data[start + i] = (byte) length;
    pos += n;
  }

  void octets(int tag, byte[] b)
  {
    int start = begin(tag);
    room(b.length);
    System.arraycopy(b, 0, data, pos, b.length);
    pos += b.length;
    finish(start);
  }

  void string(int tag, String s)
  {
    octets(tag, utf8(s));
  }

  void string(String s)
  {
    octets(OCTETS, utf8(s));
  }

  void integer(int tag, int value)
  {
    int n = 1;
    while (n < 4 && value >> 8 * n - 1 != 0 && value >> 8 * n - 1 != -1)
      n++;
    room(2 + n);
    data[pos++] = (byte) tag;
    data[pos++] = (byte) n;
    while (--n >= 0)
      data[pos++] = (byte) (value >> 8 * n);
  }

  void bool(int tag, boolean value)
  {
    room(3);
    data[pos++] = (byte) tag;
    data[pos++] = 1;
    data[pos++] = (byte) (value ? 0xff : 0);
  }

  /** Something that is encoded already */
  void raw(byte[] b)
  {
    room(b.length);
    System.arraycopy(b, 0, data, pos, b.length);
    pos += b.length;
  }

  byte[] toByteArray()
  {
    byte[] b = new byte[pos];
    System.arraycopy(data, 0, b, 0, pos);
    return b;
  }

  static byte[] utf8(String s)
  {
    try
      {
        return s.getBytes("UTF-8");
      }
    catch (UnsupportedEncodingException e)
      {
        throw new InternalError(e.toString());
      }
  }

  static String utf8(byte[] b, int offset, int length)
  {
    try
      {
        return new String(b, offset, length, "UTF-8");
      }
    catch (UnsupportedEncodingException e)
      {
        throw new InternalError(e.toString());
      }
  }

  // --- reading ---

  boolean more()
  {
    return pos < end;
  }

  /** The next tag, or -1 */
  int peek()
  {
    return pos < end ? data[pos] & 0xff : -1;
  }

  private static IOException bad(String what)
  {
    return new IOException("Bad answer from the LDAP server: " + what);
  }

  /** Goes over the tag and gives the length of the rest */
  private int length() throws IOException
  {
    pos++;
    if (pos >= end)
      throw bad("no length");
    int length = data[pos++];
    if (length < 0)
      {
        int n = length & 0x7f;
        if (n == 0 || n > 4 || n > end - pos)
          throw bad("unknown length");
        for (length = 0; n > 0; n--)
          length = length << 8 | data[pos++] & 0xff;
      }
    if (length < 0 || length > end - pos)
      throw bad("too long");
    return length;
  }

  private int length(int tag) throws IOException
  {
    if (peek() != tag)
      throw bad("tag " + peek() + " instead of " + tag);
    return length();
  }

  /** The parts of the next element, whatever it is */
  Ber open() throws IOException
  {
    int length = length();
    Ber b = new Ber(data, pos, length);
    pos += length;
    return b;
  }

  Ber open(int tag) throws IOException
  {
    if (peek() != tag)
      throw bad("tag " + peek() + " instead of " + tag);
    return open();
  }

  byte[] octets(int tag) throws IOException
  {
    int length = length(tag);
    byte[] b = new byte[length];
    System.arraycopy(data, pos, b, 0, length);
    pos += length;
    return b;
  }

  String string(int tag) throws IOException
  {
    int length = length(tag);
    String s = utf8(data, pos, length);
    pos += length;
    return s;
  }

  String string() throws IOException
  {
    return string(OCTETS);
  }

  int integer(int tag) throws IOException
  {
    int length = length(tag);
    if (length < 1 || length > 4)
      throw bad("number too large");
    int value = data[pos++];
    while (--length > 0)
      value = value << 8 | data[pos++] & 0xff;
    return value;
  }

  boolean bool() throws IOException
  {
    int length = length(BOOLEAN);
    if (length != 1)
      throw bad("truth value");
    return data[pos++] != 0;
  }
}
