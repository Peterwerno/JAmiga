/*
 * File:    classpath/gnu/java/nio/ChannelReader.java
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
import java.io.InputStream;
import java.io.Reader;
import java.nio.ByteBuffer;
import java.nio.CharBuffer;
import java.nio.channels.ReadableByteChannel;
import java.nio.charset.CharsetDecoder;
import java.nio.charset.CoderResult;

/**
 * Channels.newReader(), and InputStreamReader with a Charset or CharsetDecoder
 */
public final class ChannelReader extends Reader
{
  private final ReadableByteChannel channel;
  private final CharsetDecoder decoder;
  private final ByteBuffer bytes;
  private boolean end;
  private boolean closed;
  /** The second half of a surrogate pair, -1: none */
  private int rest = -1;

  public ChannelReader(ReadableByteChannel channel, CharsetDecoder decoder, int size)
  {
    if (channel == null || decoder == null)
      throw new NullPointerException();
    this.channel = channel;
    this.decoder = decoder;
    bytes = ByteBuffer.allocate(size < 0 ? 8192 : Math.max(size, 32));
    bytes.limit(0);
  }

  public String getEncoding()
  {
    return closed ? null : decoder.charset().name();
  }

  private void check() throws IOException
  {
    if (closed)
      throw new IOException("Stream closed");
  }

  public int read() throws IOException
  {
    char[] c = new char[1];
    return read(c, 0, 1) < 0 ? -1 : c[0];
  }

  public int read(char[] buffer, int offset, int length) throws IOException
  {
    synchronized (lock)
      {
        check();
        if (offset < 0 || length < 0 || length > buffer.length - offset)
          throw new IndexOutOfBoundsException();
        if (length == 0)
          return 0;
        if (rest >= 0)
          {
            buffer[offset] = (char) rest;
            rest = -1;
            if (length == 1 || ! ready())
              return 1;
            int n = decode(buffer, offset + 1, length - 1);
            return n < 0 ? 1 : n + 1;
          }
        return decode(buffer, offset, length);
      }
  }

  private int decode(char[] buffer, int offset, int length) throws IOException
  {
    // Some characters need two chars
    if (length == 1)
      {
        char[] two = new char[2];
        int n = decode(two, 0, 2);
        if (n < 0)
          return -1;
        buffer[offset] = two[0];
        if (n == 2)
          rest = two[1];
        return 1;
      }
    CharBuffer chars = CharBuffer.wrap(buffer, offset, length);
    for (;;)
      {
        CoderResult result = decoder.decode(bytes, chars, end);
        if (result.isError())
          {
            // First what was right
            if (chars.position() > offset)
              break;
            result.throwException();
          }
        if (result.isOverflow())
          break;
        if (end)
          {
            decoder.flush(chars);
            break;
          }
        if (chars.position() > offset)
          break;
        ChannelInputStream.checkBlocking(channel);
        bytes.compact();
        int n = channel.read(bytes);
        bytes.flip();
        if (n < 0)
          end = true;
      }
    int n = chars.position() - offset;
    if (n > 0)
      return n;
    // (from the start again, if the file gets longer)
    if (end)
      decoder.reset();
    return end ? -1 : 0;
  }

  public boolean ready() throws IOException
  {
    synchronized (lock)
      {
        check();
        if (rest >= 0 || bytes.hasRemaining())
          return true;
        return channel instanceof StreamChannel && ((StreamChannel) channel).ready();
      }
  }

  public void close() throws IOException
  {
    synchronized (lock)
      {
        if (closed)
          return;
        closed = true;
        channel.close();
      }
  }

  /** The InputStream of an InputStreamReader; unlike InputStreamChannel it reads once */
  static final class StreamChannel implements ReadableByteChannel
  {
    private final InputStream in;
    private boolean open = true;

    StreamChannel(InputStream in)
    {
      this.in = in;
    }

    boolean ready() throws IOException
    {
      return in.available() > 0;
    }

    public int read(ByteBuffer dst) throws IOException
    {
      int n = in.read(dst.array(), dst.arrayOffset() + dst.position(), dst.remaining());
      if (n > 0)
        dst.position(dst.position() + n);
      return n;
    }

    public boolean isOpen()
    {
      return open;
    }

    public void close() throws IOException
    {
      open = false;
      in.close();
    }
  }

  /** For InputStreamReader */
  public static ChannelReader forStream(InputStream in, CharsetDecoder decoder)
  {
    if (in == null)
      throw new NullPointerException();
    return new ChannelReader(new StreamChannel(in), decoder, -1);
  }
}
