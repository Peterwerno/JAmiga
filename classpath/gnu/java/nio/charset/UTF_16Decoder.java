/*
 * File:    classpath/gnu/java/nio/charset/UTF_16Decoder.java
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
import java.nio.charset.CharsetDecoder;
import java.nio.charset.CoderResult;

/**
 * Replaces the class of GNU Classpath, which ran over the end of the buffer
 * and treated marks and halves of pairs differently from a JDK.
 */
final class UTF_16Decoder extends CharsetDecoder
{
  // byte orders
  static final int BIG_ENDIAN = 0;
  static final int LITTLE_ENDIAN = 1;
  /** as the mark says; without one big, or in the second case little */
  static final int UNKNOWN_ENDIAN = 2;
  static final int MAYBE_LITTLE_ENDIAN = 4;

  private final int originalByteOrder;
  private int byteOrder;

  UTF_16Decoder(Charset cs, int byteOrder)
  {
    super(cs, 0.5f, 1.0f);
    originalByteOrder = byteOrder;
    this.byteOrder = byteOrder;
  }

  private char next(ByteBuffer in)
  {
    int b1 = in.get() & 0xFF, b2 = in.get() & 0xFF;
    return (char) (byteOrder == LITTLE_ENDIAN ? b2 << 8 | b1 : b1 << 8 | b2);
  }

  protected CoderResult decodeLoop(ByteBuffer in, CharBuffer out)
  {
    int pos = in.position();
    try
      {
        while (in.remaining() >= 2)
          {
            if (byteOrder > LITTLE_ENDIAN)
              {
                char mark = next(in);
                if (mark == 0xFEFF || mark == 0xFFFE)
                  {
                    byteOrder = mark == 0xFEFF ? BIG_ENDIAN : LITTLE_ENDIAN;
                    pos += 2;
                    continue;
                  }
                byteOrder = byteOrder == UNKNOWN_ENDIAN ? BIG_ENDIAN : LITTLE_ENDIAN;
                in.position(pos);
              }
            char c = next(in);
            if (c == 0xFFFE || c >= 0xDC00 && c < 0xE000)
              return CoderResult.malformedForLength(2);
            if (c >= 0xD800 && c < 0xDC00)
              {
                if (in.remaining() < 2)
                  return CoderResult.UNDERFLOW;
                char d = next(in);
                if (d < 0xDC00 || d >= 0xE000)
                  return CoderResult.malformedForLength(4);
                if (out.remaining() < 2)
                  return CoderResult.OVERFLOW;
                out.put(c);
                out.put(d);
                pos += 4;
                continue;
              }
            if (! out.hasRemaining())
              return CoderResult.OVERFLOW;
            out.put(c);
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
    byteOrder = originalByteOrder;
  }
}
