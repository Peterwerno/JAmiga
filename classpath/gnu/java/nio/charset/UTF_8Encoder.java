/*
 * File:    classpath/gnu/java/nio/charset/UTF_8Encoder.java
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

package gnu.java.nio.charset;

import java.nio.ByteBuffer;
import java.nio.CharBuffer;
import java.nio.charset.Charset;
import java.nio.charset.CharsetEncoder;
import java.nio.charset.CoderResult;

/** UTF-8 with four bytes for a pair */
final class UTF_8Encoder extends CharsetEncoder
{
  UTF_8Encoder(Charset cs)
  {
    super(cs, 1.1f, 3.0f);
  }

  protected CoderResult encodeLoop(CharBuffer in, ByteBuffer out)
  {
    int pos = in.position();
    try
      {
        while (in.hasRemaining())
          {
            char c = in.get();
            int need = c < 0x80 ? 1 : c < 0x800 ? 2 : c < 0xD800 || c >= 0xE000 ? 3 : 4;
            char d = 0;
            if (need == 4)
              {
                if (c >= 0xDC00)
                  return CoderResult.malformedForLength(1);
                if (! in.hasRemaining())
                  return CoderResult.UNDERFLOW;
                d = in.get();
                if (d < 0xDC00 || d >= 0xE000)
                  return CoderResult.malformedForLength(1);
              }
            if (out.remaining() < need)
              return CoderResult.OVERFLOW;
            if (need == 1)
              out.put((byte) c);
            else if (need == 2)
              {
                out.put((byte) (0xC0 | c >> 6));
                out.put((byte) (0x80 | c & 0x3F));
              }
            else if (need == 3)
              {
                out.put((byte) (0xE0 | c >> 12));
                out.put((byte) (0x80 | c >> 6 & 0x3F));
                out.put((byte) (0x80 | c & 0x3F));
              }
            else
              {
                int code = (c - 0xD7C0 << 10) + (d & 0x3FF);
                out.put((byte) (0xF0 | code >> 18));
                out.put((byte) (0x80 | code >> 12 & 0x3F));
                out.put((byte) (0x80 | code >> 6 & 0x3F));
                out.put((byte) (0x80 | code & 0x3F));
                pos++;
              }
            pos++;
          }
        return CoderResult.UNDERFLOW;
      }
    finally
      {
        in.position(pos);
      }
  }
}
