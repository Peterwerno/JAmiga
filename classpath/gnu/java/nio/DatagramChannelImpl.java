/*
 * File:    classpath/gnu/java/nio/DatagramChannelImpl.java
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

import de.jamiga.io.Net;
import gnu.java.net.PlainDatagramSocketImpl;

import java.io.IOException;
import java.net.DatagramSocket;
import java.net.InetSocketAddress;
import java.net.SocketAddress;
import java.nio.ByteBuffer;
import java.nio.channels.ClosedChannelException;
import java.nio.channels.DatagramChannel;
import java.nio.channels.NotYetConnectedException;
import java.nio.channels.SelectionKey;
import java.nio.channels.UnresolvedAddressException;
import java.nio.channels.UnsupportedAddressTypeException;
import java.nio.channels.spi.SelectorProvider;

/**
 * UDP packets
 */
final class DatagramChannelImpl extends DatagramChannel implements NIOChannel
{
  private final PlainDatagramSocketImpl impl;
  private final NIODatagramSocket socket;
  private final Object readLock = new Object();
  private final Object writeLock = new Object();

  DatagramChannelImpl(SelectorProvider provider) throws IOException
  {
    super(provider);
    impl = new PlainDatagramSocketImpl();
    socket = new NIODatagramSocket(impl, this);
    impl.channelCreate();
  }

  public DatagramSocket socket()
  {
    return socket;
  }

  public boolean isConnected()
  {
    return socket.isConnected();
  }

  private static InetSocketAddress address(SocketAddress a)
  {
    if (a == null)
      throw new NullPointerException();
    if (! (a instanceof InetSocketAddress))
      throw new UnsupportedAddressTypeException();
    if (((InetSocketAddress) a).isUnresolved())
      throw new UnresolvedAddressException();
    return (InetSocketAddress) a;
  }

  private void check() throws IOException
  {
    if (! isOpen())
      throw new ClosedChannelException();
  }

  private void checkConnected() throws IOException
  {
    check();
    if (! isConnected())
      throw new NotYetConnectedException();
  }

  /** Without a port nothing can arrive */
  private synchronized void bind() throws IOException
  {
    if (! socket.isBound())
      socket.bind(new InetSocketAddress(0));
  }

  public DatagramChannel connect(SocketAddress remote) throws IOException
  {
    synchronized (readLock)
      {
        synchronized (writeLock)
          {
            check();
            if (isConnected())
              throw new IllegalStateException();
            InetSocketAddress a = address(remote);
            bind();
            socket.connect(a);
          }
      }
    return this;
  }

  public DatagramChannel disconnect() throws IOException
  {
    synchronized (readLock)
      {
        synchronized (writeLock)
          {
            if (isConnected() && isOpen())
              socket.disconnect();
          }
      }
    return this;
  }

  /** Reads a packet into the buffers; what does not fit is lost. Returns null if there is none */
  private int[] receive(ByteBuffer[] dsts, int offset, int length) throws IOException
  {
    int size = 0;
    for (int i = 0; i < length; i++)
      size = Math.min(65536, size + Math.min(65536, dsts[offset + i].remaining()));
    bind();
    // {address, port, length}
    int[] from = new int[3];
    byte[] data = new byte[Math.max(size, 1)];
    int n = -1;
    try
      {
        begin();
        do
          n = impl.channelReceive(data, 0, data.length, isBlocking(), from);
        while (n >= 0 && isConnected()
               && (from[1] != socket.getPort() || from[0] != Net.toInt(socket.getInetAddress())));
      }
    finally
      {
        end(n >= 0);
      }
    if (n < 0)
      return null;
    if (n > size)
      n = size;
    from[2] = n;
    int done = 0;
    for (int i = 0; i < length && done < n; i++)
      {
        ByteBuffer dst = dsts[offset + i];
        int part = Math.min(n - done, dst.remaining());
        dst.put(data, done, part);
        done += part;
      }
    return from;
  }

  public SocketAddress receive(ByteBuffer dst) throws IOException
  {
    Buffers.checkWritable(dst);
    synchronized (readLock)
      {
        check();
        int[] from = receive(new ByteBuffer[] { dst }, 0, 1);
        return from == null ? null : new InetSocketAddress(Net.toAddress(from[0]), from[1]);
      }
  }

  public int read(ByteBuffer dst) throws IOException
  {
    return (int) read(new ByteBuffer[] { dst }, 0, 1);
  }

  public long read(ByteBuffer[] dsts, int offset, int length) throws IOException
  {
    if (offset < 0 || length < 0 || offset > dsts.length - length)
      throw new IndexOutOfBoundsException();
    for (int i = 0; i < length; i++)
      Buffers.checkWritable(dsts[offset + i]);
    synchronized (readLock)
      {
        checkConnected();
        int[] from = receive(dsts, offset, length);
        return from == null ? 0 : from[2];
      }
  }

  public int send(ByteBuffer src, SocketAddress target) throws IOException
  {
    synchronized (writeLock)
      {
        check();
        InetSocketAddress a = address(target);
        if (isConnected() && ! a.equals(socket.getRemoteSocketAddress()))
          throw new IllegalArgumentException("Connected address not equal to target address");
        return send(new ByteBuffer[] { src }, 0, 1, a);
      }
  }

  /** All buffers are one packet */
  private int send(ByteBuffer[] srcs, int offset, int length, InetSocketAddress target) throws IOException
  {
    int size = 0;
    for (int i = 0; i < length; i++)
      size += srcs[offset + i].remaining();
    byte[] data;
    int start = 0;
    if (length == 1 && srcs[offset].hasArray())
      {
        data = srcs[offset].array();
        start = srcs[offset].arrayOffset() + srcs[offset].position();
      }
    else
      {
        data = new byte[size];
        for (int i = 0, n = 0; i < length; i++)
          {
            ByteBuffer src = srcs[offset + i].duplicate();
            int part = src.remaining();
            src.get(data, n, part);
            n += part;
          }
      }
    bind();
    boolean done = false;
    try
      {
        begin();
        impl.channelSend(data, start, size, target.getAddress(), target.getPort());
        done = true;
      }
    finally
      {
        end(done);
      }
    for (int i = 0; i < length; i++)
      srcs[offset + i].position(srcs[offset + i].limit());
    return size;
  }

  public int write(ByteBuffer src) throws IOException
  {
    return (int) write(new ByteBuffer[] { src }, 0, 1);
  }

  public long write(ByteBuffer[] srcs, int offset, int length) throws IOException
  {
    if (offset < 0 || length < 0 || offset > srcs.length - length)
      throw new IndexOutOfBoundsException();
    synchronized (writeLock)
      {
        checkConnected();
        return send(srcs, offset, length, (InetSocketAddress) socket.getRemoteSocketAddress());
      }
  }

  protected void implConfigureBlocking(boolean block)
  {
  }

  protected void implCloseSelectableChannel()
  {
    impl.channelClose();
    socket.closeSocket();
  }

  public int getSocket()
  {
    return impl.getNativeFD();
  }

  public int waitFor(int interest)
  {
    return ((interest & SelectionKey.OP_READ) != 0 ? READ : 0) | ((interest & SelectionKey.OP_WRITE) != 0 ? WRITE : 0);
  }

  public int translate(int ready)
  {
    return ((ready & READ) != 0 ? SelectionKey.OP_READ : 0) | ((ready & WRITE) != 0 ? SelectionKey.OP_WRITE : 0);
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
