/*
 * File:    classpath/gnu/java/nio/Buffers.java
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
import java.nio.ByteBuffer;
import java.nio.channels.ReadableByteChannel;
import java.nio.channels.WritableByteChannel;

/**
 * For all channels: several buffers in one call
 */
public final class Buffers
{
  private Buffers()
  {
  }

  /** Before something is read into the buffer */
  public static void checkWritable(ByteBuffer buffer)
  {
    if (buffer.isReadOnly())
      throw new IllegalArgumentException("Read-only buffer");
  }

  private static void check(ByteBuffer[] buffers, int offset, int length)
  {
    if (offset < 0 || length < 0 || offset > buffers.length - length)
      throw new IndexOutOfBoundsException();
  }

  /** Goes on with the next buffer only if one was filled */
  public static long read(ReadableByteChannel channel, ByteBuffer[] dsts, int offset, int length)
    throws IOException
  {
    check(dsts, offset, length);
    for (int i = 0; i < length; i++)
      checkWritable(dsts[offset + i]);
    long all = 0;
    for (int i = 0; i < length; i++)
      {
        ByteBuffer dst = dsts[offset + i];
        if (! dst.hasRemaining())
          continue;
        // What is there is enough: no second wait
        if (all > 0 && ! (channel instanceof NIOFile) && ! ready(channel))
          return all;
        int n = channel.read(dst);
        if (n < 0)
          return all > 0 ? all : -1;
        all += n;
        if (dst.hasRemaining())
          return all;
      }
    return all;
  }

  /** A file, which never waits */
  public interface NIOFile
  {
  }

  private static boolean ready(ReadableByteChannel channel) throws IOException
  {
    if (channel instanceof SocketChannelImpl)
      return ((SocketChannelImpl) channel).available() > 0;
    return channel instanceof NIOChannel && ((NIOChannel) channel).readyNow() != 0;
  }

  public static long write(WritableByteChannel channel, ByteBuffer[] srcs, int offset, int length)
    throws IOException
  {
    check(srcs, offset, length);
    long all = 0;
    for (int i = 0; i < length; i++)
      {
        ByteBuffer src = srcs[offset + i];
        if (! src.hasRemaining())
          continue;
        all += channel.write(src);
        if (src.hasRemaining())
          break;
      }
    return all;
  }
}
