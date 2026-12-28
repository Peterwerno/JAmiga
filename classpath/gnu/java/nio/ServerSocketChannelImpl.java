/*
 * File:    classpath/gnu/java/nio/ServerSocketChannelImpl.java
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
import java.lang.reflect.Field;
import java.net.ServerSocket;
import java.nio.channels.ClosedChannelException;
import java.nio.channels.NotYetBoundException;
import java.nio.channels.SelectionKey;
import java.nio.channels.ServerSocketChannel;
import java.nio.channels.SocketChannel;
import java.nio.channels.spi.SelectorProvider;

/**
 * Accepts connections
 */
final class ServerSocketChannelImpl extends ServerSocketChannel implements NIOChannel
{
  private final NIOServerSocket socket;
  private final PlainSocketImpl impl;
  private final Object lock = new Object();

  ServerSocketChannelImpl(SelectorProvider provider) throws IOException
  {
    super(provider);
    socket = new NIOServerSocket(this);
    try
      {
        Field f = ServerSocket.class.getDeclaredField("impl");
        f.setAccessible(true);
        impl = (PlainSocketImpl) f.get(socket);
      }
    catch (Exception e)
      {
        throw new IOException(e.toString());
      }
  }

  public ServerSocket socket()
  {
    return socket;
  }

  public SocketChannel accept() throws IOException
  {
    synchronized (lock)
      {
        if (! isOpen())
          throw new ClosedChannelException();
        if (! socket.isBound())
          throw new NotYetBoundException();
        SecurityManager sm = System.getSecurityManager();
        if (sm != null)
          sm.checkListen(socket.getLocalPort());
        PlainSocketImpl s = new PlainSocketImpl();
        boolean found = false;
        try
          {
            begin();
            found = impl.channelAccept(s, isBlocking());
          }
        finally
          {
            end(found);
          }
        return found ? new SocketChannelImpl(provider(), s) : null;
      }
  }

  protected void implConfigureBlocking(boolean block)
  {
  }

  protected void implCloseSelectableChannel() throws IOException
  {
    socket.closeSocket();
  }

  public int getSocket()
  {
    return impl.getNativeFD();
  }

  public int waitFor(int interest)
  {
    return interest != 0 && socket.isBound() ? READ : 0;
  }

  public int translate(int ready)
  {
    return ready != 0 ? SelectionKey.OP_ACCEPT : 0;
  }

  public int readyNow()
  {
    return 0;
  }

  public void addSelector(SelectorImpl selector)
  {
  }

  public void removeSelector(SelectorImpl selector)
  {
  }
}
