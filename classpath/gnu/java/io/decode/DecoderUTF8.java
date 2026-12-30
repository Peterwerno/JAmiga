/*
 * File:    classpath/gnu/java/io/decode/DecoderUTF8.java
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

package gnu.java.io.decode;

import java.io.IOException;
import java.io.InputStream;

/**
 * Replaces the class of GNU Classpath, which did not know characters of four
 * bytes, threw an exception where a JDK puts U+FFFD, and read single bytes.
 */
public class DecoderUTF8 extends Decoder
{
  private static final char BAD = '\uFFFD';

  /** read(): bytes that did not fit or are not a complete character, and the second half of a pair */
  private final byte[] rest = new byte[4];
  private int restCount;
  private int half = -1;

  public DecoderUTF8(InputStream in)
  {
    super(in, "UTF8");
  }

  /**
   * One character that does not start with an ASCII byte. Returns its length
   * in bytes &lt;&lt; 24 | code, 0 if more bytes are needed, or -n if these n
   * bytes are wrong. (java.nio uses it, too)
   */
  public static int decode(byte[] b, int i, int end)
  {
    int b1 = b[i] & 0xFF;
    if (b1 < 0xC2 || b1 > 0xF4)
      return -1;
    if (i + 1 >= end)
      return 0;
    int b2 = b[i + 1] & 0xFF;
    if (b1 < 0xE0)
      return (b[i + 1] & 0xC0) != 0x80 ? -1 : 2 << 24 | (b1 & 0x1F) << 6 | b2 & 0x3F;
    if (b1 < 0xF0)
      {
        if ((b2 & 0xC0) != 0x80 || b1 == 0xE0 && b2 < 0xA0)
          return -1;
        if (i + 2 >= end)
          return 0;
        if ((b[i + 2] & 0xC0) != 0x80)
          return -2;
        int c = (b1 & 0xF) << 12 | (b2 & 0x3F) << 6 | b[i + 2] & 0x3F;
        // halves of pairs are not allowed here
        return c >= 0xD800 && c < 0xE000 ? -3 : 3 << 24 | c;
      }
    if ((b2 & 0xC0) != 0x80 || b1 == 0xF0 && b2 < 0x90 || b1 == 0xF4 && b2 > 0x8F)
      return -1;
    if (i + 2 >= end)
      return 0;
    if ((b[i + 2] & 0xC0) != 0x80)
      return -2;
    if (i + 3 >= end)
      return 0;
    if ((b[i + 3] & 0xC0) != 0x80)
      return -3;
    return 4 << 24 | (b1 & 7) << 18 | (b2 & 0x3F) << 12 | (b[i + 2] & 0x3F) << 6 | b[i + 3] & 0x3F;
  }

  public int charsInByteArray(byte[] buf, int offset, int len)
  {
    int n = 0, end = offset + len;
    for (int i = offset; i < end; n++)
      {
        if (buf[i] >= 0)
          {
            i++;
            continue;
          }
        int c = decode(buf, i, end);
        if (c == 0)
          return n + 1;
        if (c < 0)
          i -= c;
        else
          {
            if ((c & 0xFFFFFF) > 0xFFFF)
              n++;
            i += c >> 24;
          }
      }
    return n;
  }

  public char[] convertToChars(byte[] buf, int buf_offset, int len, char[] cbuf, int cbuf_offset)
  {
    int end = buf_offset + len, n = cbuf_offset;
    for (int i = buf_offset; i < end; )
      {
        byte b = buf[i];
        if (b >= 0)
          {
            cbuf[n++] = (char) b;
            i++;
            continue;
          }
        int c = decode(buf, i, end);
        if (c == 0)
          {
            // (the end is missing)
            cbuf[n++] = BAD;
            break;
          }
        if (c < 0)
          c = -c << 24 | BAD;
        i += c >> 24;
        c &= 0xFFFFFF;
        if (c > 0xFFFF)
          {
            cbuf[n++] = (char) (0xD7C0 + (c >> 10));
            cbuf[n++] = (char) (0xDC00 | c & 0x3FF);
          }
        else
          cbuf[n++] = (char) c;
      }
    return cbuf;
  }

  private static boolean isComplete(byte[] b, int count)
  {
    return count > 0 && (b[0] >= 0 || decode(b, 0, count) != 0);
  }

  public boolean ready() throws IOException
  {
    return half >= 0 || isComplete(rest, restCount) || in.available() > 0;
  }

  /** Reads what is there, but at least one character */
  public int read(char[] cbuf, int offset, int len) throws IOException
  {
    if (len <= 0)
      return 0;
    int n = offset, stop = offset + len;
    if (half >= 0)
      {
        cbuf[n++] = (char) half;
        half = -1;
        if (n == stop || in.available() <= 0)
          return n - offset;
      }
    byte[] buf = new byte[Math.max(4, Math.min(stop - n, 2048))];
    for (;;)
      {
        int count = restCount;
        System.arraycopy(rest, 0, buf, 0, count);
        restCount = 0;
        if (! isComplete(rest, count))
          {
            // (each byte is one char at most; four bytes are two)
            int got = in.read(buf, count, Math.max(1, Math.min(stop - n, buf.length) - count));
            if (got <= 0)
              {
                if (count > 0)
                  cbuf[n++] = BAD;
                return n > offset ? n - offset : -1;
              }
            count += got;
          }
        for (int i = 0; i < count; )
          {
            if (n == stop)
              {
                // (only after a character that was cut off: up to three bytes)
                restCount = count - i;
                System.arraycopy(buf, i, rest, 0, restCount);
                break;
              }
            byte b = buf[i];
            if (b >= 0)
              {
                cbuf[n++] = (char) b;
                i++;
                continue;
              }
            int c = decode(buf, i, count);
            if (c == 0)
              {
                restCount = count - i;
                System.arraycopy(buf, i, rest, 0, restCount);
                break;
              }
            if (c < 0)
              c = -c << 24 | BAD;
            i += c >> 24;
            c &= 0xFFFFFF;
            if (c > 0xFFFF)
              {
                cbuf[n++] = (char) (0xD7C0 + (c >> 10));
                c = 0xDC00 | c & 0x3FF;
                if (n == stop)
                  {
                    half = c;
                    continue;
                  }
              }
            cbuf[n++] = (char) c;
          }
        if (n > offset)
          return n - offset;
      }
  }
}
