/*
 * File:    classpath/gnu/java/nio/ChannelInputStream.java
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
import java.nio.ByteBuffer;
import java.nio.channels.FileChannel;
import java.nio.channels.IllegalBlockingModeException;
import java.nio.channels.ReadableByteChannel;
import java.nio.channels.SelectableChannel;

/**
 * Channels.newInputStream()
 */
public final class ChannelInputStream extends InputStream
{
  private final ReadableByteChannel channel;

  public ChannelInputStream(ReadableByteChannel channel)
  {
    this.channel = channel;
  }

  static void checkBlocking(Object channel)
  {
    if (channel instanceof SelectableChannel && ! ((SelectableChannel) channel).isBlocking())
      throw new IllegalBlockingModeException();
  }

  public int read() throws IOException
  {
    byte[] b = new byte[1];
    return read(b, 0, 1) < 0 ? -1 : b[0] & 0xff;
  }

  public int read(byte[] buffer, int offset, int length) throws IOException
  {
    if (offset < 0 || length < 0 || length > buffer.length - offset)
      throw new IndexOutOfBoundsException();
    if (length == 0)
      return 0;
    checkBlocking(channel);
    return channel.read(ByteBuffer.wrap(buffer, offset, length));
  }

  public int available() throws IOException
  {
    if (! (channel instanceof FileChannel))
      return 0;
    FileChannel file = (FileChannel) channel;
    return (int) Math.min(Integer.MAX_VALUE, Math.max(0, file.size() - file.position()));
  }

  public void close() throws IOException
  {
    channel.close();
  }
}
