/*
 * File:    classpath/gnu/java/io/encode/EncoderUTF8.java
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

package gnu.java.io.encode;

import java.io.IOException;
import java.io.OutputStream;

/**
 * Replaces the class of GNU Classpath, which wrote the two halves of a pair
 * (characters above U+FFFF) as two characters.
 */
public class EncoderUTF8 extends Encoder
{
  /** write(): the first half of a pair, 0: none */
  private char half;

  public EncoderUTF8(OutputStream out)
  {
    super(out, "UTF8");
  }

  private static boolean isPair(char[] buf, int i, int end)
  {
    return buf[i] < 0xDC00 && i + 1 < end && buf[i + 1] >= 0xDC00 && buf[i + 1] < 0xE000;
  }

  public int bytesInCharArray(char[] buf, int offset, int len)
  {
    int n = 0, end = offset + len;
    for (int i = offset; i < end; i++)
      {
        char c = buf[i];
        if (c < 0x80)
          n++;
        else if (c < 0x800)
          n += 2;
        else if (c < 0xD800 || c >= 0xE000)
          n += 3;
        else if (isPair(buf, i, end))
          {
            n += 4;
            i++;
          }
        else
          n++;
      }
    return n;
  }

  public byte[] convertToBytes(char[] buf, int buf_offset, int len, byte[] bbuf, int bbuf_offset)
  {
    int n = bbuf_offset, end = buf_offset + len;
    for (int i = buf_offset; i < end; i++)
      {
        char c = buf[i];
        if (c < 0x80)
          bbuf[n++] = (byte) c;
        else if (c < 0x800)
          {
            bbuf[n++] = (byte) (0xC0 | c >> 6);
            bbuf[n++] = (byte) (0x80 | c & 0x3F);
          }
        else if (c < 0xD800 || c >= 0xE000)
          {
            bbuf[n++] = (byte) (0xE0 | c >> 12);
            bbuf[n++] = (byte) (0x80 | c >> 6 & 0x3F);
            bbuf[n++] = (byte) (0x80 | c & 0x3F);
          }
        else if (isPair(buf, i, end))
          {
            int code = (c - 0xD7C0 << 10) + (buf[++i] & 0x3FF);
            bbuf[n++] = (byte) (0xF0 | code >> 18);
            bbuf[n++] = (byte) (0x80 | code >> 12 & 0x3F);
            bbuf[n++] = (byte) (0x80 | code >> 6 & 0x3F);
            bbuf[n++] = (byte) (0x80 | code & 0x3F);
          }
        else
          bbuf[n++] = '?';
      }
    return bbuf;
  }

  public void write(char[] buf, int offset, int len) throws IOException
  {
    if (len <= 0)
      return;
    if (half != 0)
      {
        char[] all = new char[len + 1];
        all[0] = half;
        half = 0;
        System.arraycopy(buf, offset, all, 1, len);
        buf = all;
        offset = 0;
        len++;
      }
    char last = buf[offset + len - 1];
    if (last >= 0xD800 && last < 0xDC00)
      {
        half = last;
        if (--len == 0)
          return;
      }
    out.write(convertToBytes(buf, offset, len));
  }

  public void close() throws IOException
  {
    if (half != 0)
      {
        half = 0;
        out.write('?');
      }
    super.close();
  }
}
