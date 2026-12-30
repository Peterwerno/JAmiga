/*
 * File:    classpath/gnu/java/io/decode/DecoderASCII.java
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

/** US-ASCII: it used to be the same as ISO 8859-1 */
public class DecoderASCII extends Decoder
{
  public DecoderASCII(InputStream in)
  {
    super(in, "ASCII");
  }

  public int charsInByteArray(byte[] buf, int offset, int len)
  {
    return len;
  }

  public char[] convertToChars(byte[] buf, int buf_offset, int len, char[] cbuf, int cbuf_offset)
  {
    for (int i = 0; i < len; i++)
      {
        byte b = buf[buf_offset + i];
        cbuf[cbuf_offset + i] = b < 0 ? '\uFFFD' : (char) b;
      }
    return cbuf;
  }

  public int read(char[] cbuf, int offset, int len) throws IOException
  {
    byte[] buf = new byte[len];
    int n = in.read(buf);
    if (n > 0)
      convertToChars(buf, 0, n, cbuf, offset);
    return n;
  }

  public boolean ready() throws IOException
  {
    return in.available() > 0;
  }
}
