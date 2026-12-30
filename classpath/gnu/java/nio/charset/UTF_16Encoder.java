/*
 * File:    classpath/gnu/java/nio/charset/UTF_16Encoder.java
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

/**
 * Replaces the class of GNU Classpath, which ran over the end of the buffer
 * at a pair.
 */
final class UTF_16Encoder extends CharsetEncoder
{
  // byte orders
  static final int BIG_ENDIAN = 0;
  static final int LITTLE_ENDIAN = 1;

  private final boolean little;
  private final boolean useByteOrderMark;
  private boolean needsByteOrderMark;

  UTF_16Encoder(Charset cs, int byteOrder, boolean useByteOrderMark)
  {
    super(cs, 2.0f, useByteOrderMark ? 4.0f : 2.0f,
          byteOrder == BIG_ENDIAN ? new byte[] { (byte) 0xFF, (byte) 0xFD } : new byte[] { (byte) 0xFD, (byte) 0xFF });
    little = byteOrder == LITTLE_ENDIAN;
    this.useByteOrderMark = useByteOrderMark;
    needsByteOrderMark = useByteOrderMark;
  }

  private void put(ByteBuffer out, char c)
  {
    if (little)
      {
        out.put((byte) c);
        out.put((byte) (c >> 8));
      }
    else
      {
        out.put((byte) (c >> 8));
        out.put((byte) c);
      }
  }

  protected CoderResult encodeLoop(CharBuffer in, ByteBuffer out)
  {
    if (needsByteOrderMark && in.hasRemaining())
      {
        if (out.remaining() < 2)
          return CoderResult.OVERFLOW;
        put(out, '\uFEFF');
        needsByteOrderMark = false;
      }
    int pos = in.position();
    try
      {
        while (in.hasRemaining())
          {
            char c = in.get();
            if (c < 0xD800 || c >= 0xE000)
              {
                if (out.remaining() < 2)
                  return CoderResult.OVERFLOW;
                put(out, c);
                pos++;
                continue;
              }
            if (c >= 0xDC00)
              return CoderResult.malformedForLength(1);
            if (! in.hasRemaining())
              return CoderResult.UNDERFLOW;
            char d = in.get();
            if (d < 0xDC00 || d >= 0xE000)
              return CoderResult.malformedForLength(1);
            if (out.remaining() < 4)
              return CoderResult.OVERFLOW;
            put(out, c);
            put(out, d);
            pos += 2;
          }
        return CoderResult.UNDERFLOW;
      }
    finally
      {
        in.position(pos);
      }
  }

  protected void implReset()
  {
    needsByteOrderMark = useByteOrderMark;
  }
}
