/*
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
 */

package gnu.java.net;

import de.jamiga.io.Net;
import java.io.IOException;
import java.io.InputStream;
import java.io.OutputStream;
import java.net.InetAddress;
import java.net.InetSocketAddress;
import java.net.SocketAddress;
import java.net.SocketException;
import java.net.SocketImpl;
import java.net.SocketOptions;

/**
 * The sockets of java.net.Socket and ServerSocket. Unlike the class of GNU
 * Classpath this one has no native methods; they are in de.jamiga.io.Net.
 */
public final class PlainSocketImpl extends SocketImpl
{
  /** The number for de.jamiga.io.Net, -1: none (yet or any more) */
  private volatile int socket = -1;

  private int timeout;
  private InetAddress localAddress;
  private boolean inputShutdown;

  // Each call of the TCP/IP stack takes some milliseconds, so read() for
  // single bytes takes what is there. Belongs to the lock of "in".
  private final byte[] ahead = new byte[256];
  private int aheadStart;
  private volatile int aheadCount;

  private boolean inChannelOperation;
  private InputStream in;
  private OutputStream out;

  public PlainSocketImpl()
  {
  }

  protected void finalize() throws Throwable
  {
    close();
    super.finalize();
  }

  public boolean isInChannelOperation()
  {
    return inChannelOperation;
  }

  public void setInChannelOperation(boolean b)
  {
    inChannelOperation = b;
  }

  public int getNativeFD()
  {
    return socket;
  }

  protected void create(boolean stream) throws IOException
  {
    socket = Net.check(Net.socket(stream), Net.OTHER);
  }

  protected void connect(String host, int port) throws IOException
  {
    connect(InetAddress.getByName(host), port);
  }

  protected void connect(InetAddress addr, int port) throws IOException
  {
    connect(addr, port, 0);
  }

  protected void connect(SocketAddress address, int timeout) throws IOException
  {
    InetSocketAddress a = (InetSocketAddress) address;
    if (timeout < 0)
      throw new IllegalArgumentException("connect: timeout can't be negative");
    if (a.getAddress() == null)
      throw new java.net.UnknownHostException(a.getHostName());
    connect(a.getAddress(), a.getPort(), timeout);
  }

  private void connect(InetAddress addr, int port, int timeout) throws IOException
  {
    int a = Net.toInt(addr);
    // 0.0.0.0 is this computer, which not every stack knows
    Net.check(Net.connect(socket, a == 0 ? 0x7f000001 : a, port, timeout), Net.CONNECT);
    address = addr;
    this.port = port;
    localAddress = null;
    findLocalPort();
  }

  /** The stack chooses the port if the program did not */
  private void findLocalPort() throws IOException
  {
    int[] name = new int[2];
    Net.check(Net.name(socket, false, name), Net.OTHER);
    localport = name[1];
    localAddress = name[0] == 0 ? InetAddress.getByAddress("0.0.0.0", new byte[4]) : Net.toAddress(name[0]);
  }

  protected void bind(InetAddress addr, int port) throws IOException
  {
    Net.check(Net.bind(socket, Net.toInt(addr), port), Net.BIND);
    findLocalPort();
  }

  protected void listen(int queuelen) throws IOException
  {
    Net.check(Net.listen(socket, queuelen), Net.OTHER);
  }

  protected void accept(SocketImpl impl) throws IOException
  {
    int[] from = new int[2];
    int result = Net.accept(socket, timeout, from);
    if (result == -1000)
      throw new java.net.SocketTimeoutException("Accept timed out");
    Net.check(result, Net.OTHER);
    PlainSocketImpl s = (PlainSocketImpl) impl;
    s.socket = result;
    s.address = Net.toAddress(from[0]);
    s.port = from[1];
    s.findLocalPort();
  }

  protected int available() throws IOException
  {
    return inputShutdown ? 0 : aheadCount + Net.check(Net.available(socket), Net.OTHER);
  }

  protected void close() throws IOException
  {
    int s;
    synchronized (this)
      {
        s = socket;
        socket = -1;
      }
    if (s >= 0)
      Net.close(s);
  }

  protected void shutdownInput() throws IOException
  {
    Net.check(Net.shutdown(socket, false), Net.OTHER);
    inputShutdown = true;
  }

  protected void shutdownOutput() throws IOException
  {
    Net.check(Net.shutdown(socket, true), Net.OTHER);
  }

  protected void sendUrgentData(int data) throws IOException
  {
    throw new SocketException("Urgent data not supported");
  }

  public void setOption(int option, Object value) throws SocketException
  {
    if (option == SO_TIMEOUT)
      {
        if (socket < 0)
          throw new SocketException("Socket closed");
        timeout = ((Integer) value).intValue();
        return;
      }
    setOption(socket, option, value);
  }

  public Object getOption(int option) throws SocketException
  {
    if (option == SO_TIMEOUT)
      return new Integer(timeout);
    if (option == SO_BINDADDR && localAddress != null)
      return localAddress;
    return getOption(socket, option);
  }

  // These two also for PlainDatagramSocketImpl

  static void setOption(int socket, int option, Object value) throws SocketException
  {
    int number;
    if (value instanceof Integer)
      number = ((Integer) value).intValue();
    else if (value instanceof InetAddress)
      number = Net.toInt((InetAddress) value);
    else if (option == SocketOptions.SO_LINGER)
      number = -1;      // Boolean.FALSE
    else
      number = ((Boolean) value).booleanValue() ? 1 : 0;
    Net.checkSocket(Net.setOption(socket, option, number), Net.OTHER);
  }

  static Object getOption(int socket, int option) throws SocketException
  {
    int[] value = new int[2];
    if (option == SocketOptions.SO_BINDADDR)
      {
        Net.checkSocket(Net.name(socket, false, value), Net.OTHER);
        return Net.toAddress(value[0]);
      }
    Net.checkSocket(Net.getOption(socket, option, value), Net.OTHER);
    switch (option)
      {
      case SocketOptions.IP_MULTICAST_IF:
        return Net.toAddress(value[0]);
      case SocketOptions.SO_LINGER:
        if (value[0] < 0)
          return Boolean.FALSE;
        return new Integer(value[0]);
      case SocketOptions.TCP_NODELAY:
      case SocketOptions.SO_REUSEADDR:
      case SocketOptions.SO_KEEPALIVE:
      case SocketOptions.SO_BROADCAST:
      case SocketOptions.SO_OOBINLINE:
      case SocketOptions.IP_MULTICAST_LOOP:
        return Boolean.valueOf(value[0] != 0);
      default:
        return new Integer(value[0]);
      }
  }

  protected synchronized InputStream getInputStream() throws IOException
  {
    if (in == null)
      in = new SocketInputStream();
    return in;
  }

  protected synchronized OutputStream getOutputStream() throws IOException
  {
    if (out == null)
      out = new SocketOutputStream();
    return out;
  }

  static void checkRange(byte[] buf, int offset, int len)
  {
    if (offset < 0 || len < 0 || offset > buf.length - len)
      throw new ArrayIndexOutOfBoundsException();
  }

  private final class SocketInputStream extends InputStream
  {
    private boolean end;

    public int available() throws IOException
    {
      return PlainSocketImpl.this.available();
    }

    public void close() throws IOException
    {
      PlainSocketImpl.this.close();
    }

    public synchronized int read() throws IOException
    {
      if (aheadCount == 0 || socket < 0 || inputShutdown)
        {
          int n = receive(ahead, 0, ahead.length);
          if (n < 0)
            return -1;
          aheadStart = 0;
          aheadCount = n;
        }
      aheadCount--;
      return ahead[aheadStart++] & 0xff;
    }

    public synchronized int read(byte[] buf, int offset, int len) throws IOException
    {
      checkRange(buf, offset, len);
      if (len == 0)
        return 0;
      if (aheadCount == 0 || socket < 0 || inputShutdown)
        return receive(buf, offset, len);
      int n = Math.min(len, aheadCount);
      System.arraycopy(ahead, aheadStart, buf, offset, n);
      aheadStart += n;
      aheadCount -= n;
      return n;
    }

    /** Waits for data; -1: the other side has ended the connection */
    private int receive(byte[] buf, int offset, int len) throws IOException
    {
      if (end || inputShutdown)
        return -1;
      int n = Net.check(Net.read(socket, buf, offset, len, timeout), Net.OTHER);
      if (n > 0)
        return n;
      end = true;
      return -1;
    }
  }

  private final class SocketOutputStream extends OutputStream
  {
    public void close() throws IOException
    {
      PlainSocketImpl.this.close();
    }

    public void write(int b) throws IOException
    {
      write(new byte[] { (byte) b }, 0, 1);
    }

    public void write(byte[] buf, int offset, int len) throws IOException
    {
      checkRange(buf, offset, len);
      if (len > 0)
        Net.check(Net.write(socket, buf, offset, len), Net.OTHER);
    }
  }
}
