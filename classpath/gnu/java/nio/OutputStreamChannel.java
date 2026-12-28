/*
 * File:    classpath/gnu/java/nio/OutputStreamChannel.java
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
import java.nio.channels.ClosedChannelException;
import java.nio.channels.WritableByteChannel;
import java.nio.channels.spi.AbstractInterruptibleChannel;

/**
 * Channels.newChannel(OutputStream)
 */
public final class OutputStreamChannel extends AbstractInterruptibleChannel implements WritableByteChannel
{
  private static final int PART = 8192;

  private final OutputStream out;
  private final Object lock = new Object();

  public OutputStreamChannel(OutputStream out)
  {
    this.out = out;
  }

  protected void implCloseChannel() throws IOException
  {
    out.close();
  }

  public int write(ByteBuffer src) throws IOException
  {
    if (! isOpen())
      throw new ClosedChannelException();
    synchronized (lock)
      {
        int all = src.remaining();
        byte[] buffer = new byte[Math.min(all, PART)];
        while (src.hasRemaining())
          {
            int n = Math.min(src.remaining(), buffer.length);
            src.get(buffer, 0, n);
            boolean done = false;
            try
              {
                begin();
                out.write(buffer, 0, n);
                done = true;
              }
            finally
              {
                end(done);
              }
          }
        return all;
      }
  }
}
