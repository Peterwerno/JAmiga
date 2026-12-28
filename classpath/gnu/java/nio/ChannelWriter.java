/*
 * File:    classpath/gnu/java/nio/ChannelWriter.java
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

package gnu.java.nio;

import java.io.IOException;
import java.io.OutputStream;
import java.io.Writer;
import java.nio.ByteBuffer;
import java.nio.CharBuffer;
import java.nio.channels.WritableByteChannel;
import java.nio.charset.CharsetEncoder;
import java.nio.charset.CoderResult;

/**
 * Channels.newWriter(), and OutputStreamWriter with a Charset or CharsetEncoder
 */
public final class ChannelWriter extends Writer
{
  private final OutputStream out;
  private final CharsetEncoder encoder;
  private final ByteBuffer bytes;
  private boolean closed;
  /** The first half of a surrogate pair, -1: none */
  private int rest = -1;

  public ChannelWriter(WritableByteChannel channel, CharsetEncoder encoder, int size)
  {
    this(new ChannelOutputStream(channel), encoder, size);
  }

  public ChannelWriter(OutputStream out, CharsetEncoder encoder, int size)
  {
    if (out == null || encoder == null)
      throw new NullPointerException();
    this.out = out;
    this.encoder = encoder;
    bytes = ByteBuffer.allocate(size < 0 ? 8192 : Math.max(size, 32));
  }

  public String getEncoding()
  {
    return closed ? null : encoder.charset().name();
  }

  private void check() throws IOException
  {
    if (closed)
      throw new IOException("Stream closed");
  }

  private void writeBytes() throws IOException
  {
    int n = bytes.position();
    bytes.clear();
    if (n > 0)
      out.write(bytes.array(), 0, n);
  }

  public void write(int c) throws IOException
  {
    write(new char[] { (char) c }, 0, 1);
  }

  public void write(char[] buffer, int offset, int length) throws IOException
  {
    synchronized (lock)
      {
        check();
        if (offset < 0 || length < 0 || length > buffer.length - offset)
          throw new IndexOutOfBoundsException();
        if (length == 0)
          return;
        if (rest >= 0)
          {
            CharBuffer two = CharBuffer.wrap(new char[] { (char) rest, buffer[offset] });
            rest = -1;
            encode(two, false);
            // (without the second half)
            offset += two.position() - 1;
            length -= two.position() - 1;
          }
        CharBuffer chars = CharBuffer.wrap(buffer, offset, length);
        encode(chars, false);
        if (chars.hasRemaining())
          rest = chars.get();
      }
  }

  private void encode(CharBuffer chars, boolean end) throws IOException
  {
    for (;;)
      {
        CoderResult result = encoder.encode(chars, bytes, end);
        if (result.isUnderflow())
          return;
        if (result.isError())
          result.throwException();
        writeBytes();
      }
  }

  public void flush() throws IOException
  {
    synchronized (lock)
      {
        check();
        writeBytes();
        out.flush();
      }
  }

  public void close() throws IOException
  {
    synchronized (lock)
      {
        if (closed)
          return;
        try
          {
            encode(CharBuffer.wrap(rest < 0 ? new char[0] : new char[] { (char) rest }), true);
            while (encoder.flush(bytes).isOverflow())
              writeBytes();
            writeBytes();
          }
        finally
          {
            closed = true;
            out.close();
          }
      }
  }
}
