/*
 * File:    classpath/gnu/java/nio/charset/UTF_8Decoder.java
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

import gnu.java.io.decode.DecoderUTF8;
import java.nio.ByteBuffer;
import java.nio.CharBuffer;
import java.nio.charset.Charset;
import java.nio.charset.CharsetDecoder;
import java.nio.charset.CoderResult;

/** Finds the same mistakes as java.lang.String */
final class UTF_8Decoder extends CharsetDecoder
{
  UTF_8Decoder(Charset cs)
  {
    super(cs, 1.0f, 1.0f);
  }

  protected CoderResult decodeLoop(ByteBuffer in, CharBuffer out)
  {
    byte[] four = new byte[4];
    int pos = in.position();
    try
      {
        while (in.hasRemaining())
          {
            byte b = in.get(pos);
            if (b >= 0)
              {
                if (! out.hasRemaining())
                  return CoderResult.OVERFLOW;
                out.put((char) b);
                in.position(++pos);
                continue;
              }
            int n = Math.min(4, in.limit() - pos);
            for (int i = 0; i < n; i++)
              four[i] = in.get(pos + i);
            int c = DecoderUTF8.decode(four, 0, n);
            if (c == 0)
              return CoderResult.UNDERFLOW;
            if (c < 0)
              return CoderResult.malformedForLength(-c);
            n = c >> 24;
            c &= 0xFFFFFF;
            if (out.remaining() < (c > 0xFFFF ? 2 : 1))
              return CoderResult.OVERFLOW;
            if (c > 0xFFFF)
              {
                out.put((char) (0xD7C0 + (c >> 10)));
                out.put((char) (0xDC00 | c & 0x3FF));
              }
            else
              out.put((char) c);
            in.position(pos += n);
          }
        return CoderResult.UNDERFLOW;
      }
    finally
      {
        in.position(pos);
      }
  }
}
