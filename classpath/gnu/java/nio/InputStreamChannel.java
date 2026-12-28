/*
 * File:    classpath/gnu/java/nio/InputStreamChannel.java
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
import java.nio.channels.ReadableByteChannel;
import java.nio.channels.ClosedChannelException;
import java.nio.channels.spi.AbstractInterruptibleChannel;

/**
 * Channels.newChannel(InputStream)
 */
public final class InputStreamChannel extends AbstractInterruptibleChannel implements ReadableByteChannel
{
  private static final int PART = 8192;

  private final InputStream in;
  private final Object lock = new Object();

  public InputStreamChannel(InputStream in)
  {
    this.in = in;
  }

  protected void implCloseChannel() throws IOException
  {
    in.close();
  }

  public int read(ByteBuffer dst) throws IOException
  {
    if (! isOpen())
      throw new ClosedChannelException();
    Buffers.checkWritable(dst);
    synchronized (lock)
      {
        byte[] buffer = new byte[Math.min(dst.remaining(), PART)];
        int all = 0;
        // Fills the buffer, but waits only for the first bytes
        while (dst.hasRemaining() && (all == 0 || in.available() > 0))
          {
            int n = -1;
            boolean done = false;
            try
              {
                begin();
                n = in.read(buffer, 0, Math.min(dst.remaining(), buffer.length));
                done = n > 0;
              }
            finally
              {
                end(done);
              }
            if (n <= 0)
              return all > 0 ? all : -1;
            dst.put(buffer, 0, n);
            all += n;
          }
        return all;
      }
  }
}
