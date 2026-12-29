/*
 * File:    classpath/gnu/java/nio/NIODatagramSocket.java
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

import gnu.java.net.PlainDatagramSocketImpl;

import java.io.IOException;
import java.net.DatagramSocket;
import java.nio.channels.DatagramChannel;

/**
 * DatagramChannel.socket()
 */
final class NIODatagramSocket extends DatagramSocket
{
  private final DatagramChannelImpl channel;

  NIODatagramSocket(PlainDatagramSocketImpl impl, DatagramChannelImpl channel)
  {
    super(impl);
    this.channel = channel;
  }

  public DatagramChannel getChannel()
  {
    return channel;
  }

  public void close()
  {
    try
      {
        channel.close();
      }
    catch (IOException e)
      {
      }
  }

  /** Called by the channel */
  void closeSocket()
  {
    super.close();
  }
}
