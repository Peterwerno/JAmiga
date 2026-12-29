/*
 * File:    classpath/gnu/java/nio/NIOSocket.java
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

import gnu.java.net.PlainSocketImpl;

import java.io.IOException;
import java.io.InputStream;
import java.io.OutputStream;
import java.net.Socket;
import java.nio.channels.IllegalBlockingModeException;
import java.nio.channels.SocketChannel;

/**
 * SocketChannel.socket()
 */
final class NIOSocket extends Socket
{
  private final SocketChannelImpl channel;

  NIOSocket(PlainSocketImpl impl, SocketChannelImpl channel) throws IOException
  {
    super(impl);
    this.channel = channel;
  }

  public SocketChannel getChannel()
  {
    return channel;
  }

  public boolean isBound()
  {
    return super.isBound() || isConnected();
  }

  public void close() throws IOException
  {
    channel.close();
  }

  /** Called by the channel */
  void closeSocket() throws IOException
  {
    super.close();
  }

  private void check()
  {
    if (! channel.isBlocking())
      throw new IllegalBlockingModeException();
  }

  public InputStream getInputStream() throws IOException
  {
    final InputStream in = super.getInputStream();
    return new InputStream()
    {
      public int read() throws IOException
      {
        check();
        return in.read();
      }

      public int read(byte[] buf, int offset, int length) throws IOException
      {
        check();
        return in.read(buf, offset, length);
      }

      public int available() throws IOException
      {
        return in.available();
      }

      public void close() throws IOException
      {
        NIOSocket.this.close();
      }
    };
  }

  public OutputStream getOutputStream() throws IOException
  {
    final OutputStream out = super.getOutputStream();
    return new OutputStream()
    {
      public void write(int b) throws IOException
      {
        check();
        out.write(b);
      }

      public void write(byte[] buf, int offset, int length) throws IOException
      {
        check();
        out.write(buf, offset, length);
      }

      public void close() throws IOException
      {
        NIOSocket.this.close();
      }
    };
  }
}
