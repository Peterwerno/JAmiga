/*
 * File:    classpath/gnu/java/nio/ChannelOutputStream.java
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
import java.nio.ByteBuffer;
import java.nio.channels.WritableByteChannel;

/**
 * Channels.newOutputStream()
 */
public final class ChannelOutputStream extends OutputStream
{
  private final WritableByteChannel channel;

  public ChannelOutputStream(WritableByteChannel channel)
  {
    this.channel = channel;
  }

  public void write(int b) throws IOException
  {
    write(new byte[] { (byte) b }, 0, 1);
  }

  public void write(byte[] buffer, int offset, int length) throws IOException
  {
    ChannelInputStream.checkBlocking(channel);
    ByteBuffer src = ByteBuffer.wrap(buffer, offset, length);
    while (src.hasRemaining())
      channel.write(src);
  }

  public void close() throws IOException
  {
    channel.close();
  }
}
