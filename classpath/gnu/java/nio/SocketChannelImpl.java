/*
 * File:    classpath/gnu/java/nio/SocketChannelImpl.java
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
import java.net.InetSocketAddress;
import java.net.Socket;
import java.net.SocketAddress;
import java.nio.ByteBuffer;
import java.nio.channels.AlreadyConnectedException;
import java.nio.channels.ClosedChannelException;
import java.nio.channels.ConnectionPendingException;
import java.nio.channels.NoConnectionPendingException;
import java.nio.channels.NotYetConnectedException;
import java.nio.channels.SelectionKey;
import java.nio.channels.SocketChannel;
import java.nio.channels.UnresolvedAddressException;
import java.nio.channels.UnsupportedAddressTypeException;
import java.nio.channels.spi.SelectorProvider;

/**
 * A TCP connection
 */
final class SocketChannelImpl extends SocketChannel implements NIOChannel
{
  private static final int PART = 8192;

  private final PlainSocketImpl impl;
  private final NIOSocket socket;
  // One thread may read while another one writes
  private final Object readLock = new Object();
  private final Object writeLock = new Object();
  /** connect() has begun, for this address */
  private volatile InetSocketAddress pending;

  SocketChannelImpl(SelectorProvider provider) throws IOException
  {
    this(provider, new PlainSocketImpl());
    impl.channelCreate();
  }

  /** Accepted by a ServerSocketChannel */
  SocketChannelImpl(SelectorProvider provider, PlainSocketImpl impl) throws IOException
  {
    super(provider);
    this.impl = impl;
    impl.forChannel();
    socket = new NIOSocket(impl, this);
  }

  public Socket socket()
  {
    return socket;
  }

  public boolean isConnected()
  {
    return socket.isConnected();
  }

  public boolean isConnectionPending()
  {
    return pending != null;
  }

  public boolean connect(SocketAddress remote) throws IOException
  {
    synchronized (readLock)
      {
        synchronized (writeLock)
          {
            if (! isOpen())
              throw new ClosedChannelException();
            if (isConnected())
              throw new AlreadyConnectedException();
            if (pending != null)
              throw new ConnectionPendingException();
            if (remote == null)
              throw new NullPointerException();
            if (! (remote instanceof InetSocketAddress))
              throw new UnsupportedAddressTypeException();
            InetSocketAddress a = (InetSocketAddress) remote;
            if (a.isUnresolved())
              throw new UnresolvedAddressException();
            SecurityManager sm = System.getSecurityManager();
            if (sm != null)
              sm.checkConnect(a.getAddress().getHostAddress(), a.getPort());
            boolean done = false;
            boolean failed = true;
            try
              {
                begin();
                done = impl.channelConnect(a.getAddress(), a.getPort(), isBlocking());
                failed = false;
              }
            finally
              {
                closeAfter(failed, done);
              }
            if (! done)
              pending = a;
            return done;
          }
      }
  }

  /** The end of connect() and finishConnect(): an error closes the channel */
  private void closeAfter(boolean failed, boolean done) throws IOException
  {
    // (first: end() may throw the reason why it is closed already)
    end(done || isOpen());
    if (failed)
      close();
  }

  public boolean finishConnect() throws IOException
  {
    synchronized (readLock)
      {
        synchronized (writeLock)
          {
            if (! isOpen())
              throw new ClosedChannelException();
            if (isConnected())
              return true;
            InetSocketAddress a = pending;
            if (a == null)
              throw new NoConnectionPendingException();
            boolean done = false;
            boolean failed = true;
            try
              {
                begin();
                done = impl.channelFinish(a.getAddress(), a.getPort(), isBlocking());
                failed = false;
              }
            finally
              {
                closeAfter(failed, done);
              }
            if (done)
              pending = null;
            return done;
          }
      }
  }

  private void check() throws IOException
  {
    if (! isOpen())
      throw new ClosedChannelException();
    if (! isConnected())
      throw new NotYetConnectedException();
  }

  public int read(ByteBuffer dst) throws IOException
  {
    Buffers.checkWritable(dst);
    synchronized (readLock)
      {
        check();
        if (socket.isInputShutdown())
          return -1;
        int len = dst.remaining();
        if (len == 0)
          return 0;
        boolean direct = dst.hasArray();
        if (! direct && len > PART)
          len = PART;
        byte[] data = direct ? dst.array() : new byte[len];
        int offset = direct ? dst.arrayOffset() + dst.position() : 0;
        int n = 0;
        boolean done = false;
        try
          {
            begin();
            n = impl.channelRead(data, offset, len, isBlocking());
            // (0 or the end only because it was closed)
            done = n > 0;
          }
        finally
          {
            end(done);
          }
        if (n > 0 && direct)
          dst.position(dst.position() + n);
        else if (n > 0)
          dst.put(data, 0, n);
        return n;
      }
  }

  public long read(ByteBuffer[] dsts, int offset, int length) throws IOException
  {
    synchronized (readLock)
      {
        check();
        return Buffers.read(this, dsts, offset, length);
      }
  }

  public int write(ByteBuffer src) throws IOException
  {
    synchronized (writeLock)
      {
        check();
        if (socket.isOutputShutdown())
          throw new ClosedChannelException();
        boolean direct = src.hasArray();
        byte[] data = direct ? src.array() : new byte[Math.min(src.remaining(), PART)];
        int all = 0;
        while (src.hasRemaining())
          {
            int start = src.position();
            int len = src.remaining();
            int offset = 0;
            if (direct)
              offset = src.arrayOffset() + start;
            else
              {
                len = Math.min(len, PART);
                src.get(data, 0, len);
                src.position(start);
              }
            int n = 0;
            boolean done = false;
            try
              {
                begin();
                n = impl.channelWrite(data, offset, len, isBlocking());
                done = n > 0;
              }
            finally
              {
                end(done);
              }
            src.position(start + n);
            all += n;
            if (n < len)
              break;
          }
        return all;
      }
  }

  public long write(ByteBuffer[] srcs, int offset, int length) throws IOException
  {
    synchronized (writeLock)
      {
        check();
        return Buffers.write(this, srcs, offset, length);
      }
  }

  int available() throws IOException
  {
    return impl.channelAvailable();
  }

  protected void implConfigureBlocking(boolean block)
  {
  }

  protected void implCloseSelectableChannel() throws IOException
  {
    // (the socket closes impl only if it was used itself)
    impl.channelClose();
    socket.closeSocket();
  }

  public int getSocket()
  {
    return impl.getNativeFD();
  }

  public int waitFor(int interest)
  {
    if (pending != null)
      return (interest & SelectionKey.OP_CONNECT) != 0 ? CONNECT : 0;
    if (! isConnected())
      return 0;
    return ((interest & SelectionKey.OP_READ) != 0 ? READ : 0) | ((interest & SelectionKey.OP_WRITE) != 0 ? WRITE : 0);
  }

  public int translate(int ready)
  {
    return ((ready & READ) != 0 ? SelectionKey.OP_READ : 0) | ((ready & WRITE) != 0 ? SelectionKey.OP_WRITE : 0)
      | ((ready & CONNECT) != 0 ? SelectionKey.OP_CONNECT : 0);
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
