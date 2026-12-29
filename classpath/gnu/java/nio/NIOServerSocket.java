/*
 * File:    classpath/gnu/java/nio/NIOServerSocket.java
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
import java.net.ServerSocket;
import java.net.Socket;
import java.nio.channels.IllegalBlockingModeException;
import java.nio.channels.NotYetBoundException;
import java.nio.channels.ServerSocketChannel;

/**
 * ServerSocketChannel.socket()
 */
final class NIOServerSocket extends ServerSocket
{
  private final ServerSocketChannelImpl channel;

  NIOServerSocket(ServerSocketChannelImpl channel) throws IOException
  {
    this.channel = channel;
  }

  public ServerSocketChannel getChannel()
  {
    return channel;
  }

  public Socket accept() throws IOException
  {
    if (! isBound())
      throw new NotYetBoundException();
    if (! channel.isBlocking())
      throw new IllegalBlockingModeException();
    SocketChannelImpl client = new SocketChannelImpl(channel.provider(), new PlainSocketImpl());
    // (with the timeout of this socket)
    implAccept(client.socket());
    return client.socket();
  }

  public void close() throws IOException
  {
    // (null: the constructor of ServerSocket has failed)
    if (channel == null)
      super.close();
    else
      channel.close();
  }

  /** Called by the channel */
  void closeSocket() throws IOException
  {
    super.close();
  }
}
