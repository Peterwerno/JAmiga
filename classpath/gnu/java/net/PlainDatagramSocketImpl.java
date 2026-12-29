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
import java.net.DatagramPacket;
import java.net.DatagramSocketImpl;
import java.net.InetAddress;
import java.net.InetSocketAddress;
import java.net.NetworkInterface;
import java.net.SocketAddress;
import java.net.SocketException;
import java.util.Enumeration;

/**
 * The sockets of java.net.DatagramSocket and MulticastSocket, see
 * PlainSocketImpl
 */
public final class PlainDatagramSocketImpl extends DatagramSocketImpl
{
  /** Number for the option, as in GNU Classpath */
  private static final int IP_TTL = 0x1E61;

  private volatile int socket = -1;
  private int timeout;

  public PlainDatagramSocketImpl()
  {
  }

  protected void finalize() throws Throwable
  {
    close();
    super.finalize();
  }

  public int getNativeFD()
  {
    return socket;
  }

  protected void create() throws SocketException
  {
    // (a channel has done it already)
    if (socket < 0)
      socket = Net.checkSocket(Net.socket(false), Net.OTHER);
  }

  // For the channels of java.nio (gnu.java.nio)

  public void channelCreate() throws IOException
  {
    create();
  }

  /** Returns the length of the packet, or -1 if there is none and it must not wait */
  public int channelReceive(byte[] buf, int offset, int len, boolean block, int[] from) throws IOException
  {
    int n = Net.receive(socket, buf, offset, len, block ? 0 : -1, false, from);
    return n == Net.WOULD_BLOCK ? -1 : Net.check(n, Net.OTHER);
  }

  public void channelSend(byte[] buf, int offset, int len, InetAddress addr, int port) throws IOException
  {
    int a = Net.toInt(addr);
    Net.check(Net.sendTo(socket, buf, offset, len, a == 0 ? 0x7f000001 : a, port), Net.OTHER);
  }

  public void channelClose()
  {
    close();
  }

  protected void bind(int port, InetAddress addr) throws SocketException
  {
    Net.checkSocket(Net.bind(socket, Net.toInt(addr), port), Net.BIND);
    int[] name = new int[2];
    Net.checkSocket(Net.name(socket, false, name), Net.OTHER);
    localPort = name[1];
  }

  protected void close()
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

  protected void send(DatagramPacket p) throws IOException
  {
    if (p.getAddress() == null)
      throw new NullPointerException("null address");
    int a = Net.toInt(p.getAddress());
    Net.check(Net.sendTo(socket, p.getData(), p.getOffset(), p.getLength(), a == 0 ? 0x7f000001 : a,
                         p.getPort()), Net.OTHER);
  }

  protected void receive(DatagramPacket p) throws IOException
  {
    receive(p, false);
  }

  protected int peekData(DatagramPacket p) throws IOException
  {
    receive(p, true);
    return p.getPort();
  }

  protected int peek(InetAddress i) throws IOException
  {
    // The address cannot be changed
    throw new IOException("Not supported");
  }

  private void receive(DatagramPacket p, boolean peek) throws IOException
  {
    int[] from = new int[2];
    int n = Net.check(Net.receive(socket, p.getData(), p.getOffset(), p.getLength(), timeout, peek, from),
                      Net.OTHER);
    p.setAddress(Net.toAddress(from[0]));
    p.setPort(from[1]);
    // (DatagramSocket restores the size of the buffer)
    p.setLength(n);
  }

  public void setOption(int option, Object value) throws SocketException
  {
    if (option == SO_TIMEOUT)
      timeout = ((Integer) value).intValue();
    else if (option == IP_MULTICAST_LOOP)
      // true means "no loopback" here
      PlainSocketImpl.setOption(socket, option, Boolean.valueOf(! ((Boolean) value).booleanValue()));
    else
      PlainSocketImpl.setOption(socket, option, value);
  }

  public Object getOption(int option) throws SocketException
  {
    if (option == SO_TIMEOUT)
      return new Integer(timeout);
    Object value = PlainSocketImpl.getOption(socket, option);
    if (option == IP_MULTICAST_LOOP)
      return Boolean.valueOf(! ((Boolean) value).booleanValue());
    return value;
  }

  protected void setTimeToLive(int ttl) throws IOException
  {
    setOption(IP_TTL, new Integer(ttl));
  }

  protected int getTimeToLive() throws IOException
  {
    return ((Integer) getOption(IP_TTL)).intValue();
  }

  protected void setTTL(byte ttl) throws IOException
  {
    setTimeToLive(ttl & 0xff);
  }

  protected byte getTTL() throws IOException
  {
    return (byte) getTimeToLive();
  }

  protected void join(InetAddress addr) throws IOException
  {
    Net.check(Net.group(socket, Net.toInt(addr), 0, true), Net.OTHER);
  }

  protected void leave(InetAddress addr) throws IOException
  {
    Net.check(Net.group(socket, Net.toInt(addr), 0, false), Net.OTHER);
  }

  protected void joinGroup(SocketAddress address, NetworkInterface netIf) throws IOException
  {
    group(address, netIf, true);
  }

  protected void leaveGroup(SocketAddress address, NetworkInterface netIf) throws IOException
  {
    group(address, netIf, false);
  }

  private void group(SocketAddress address, NetworkInterface netIf, boolean join) throws IOException
  {
    int device = 0;
    if (netIf != null)
      {
        Enumeration e = netIf.getInetAddresses();
        if (e.hasMoreElements())
          device = Net.toInt((InetAddress) e.nextElement());
      }
    Net.check(Net.group(socket, Net.toInt(((InetSocketAddress) address).getAddress()), device, join), Net.OTHER);
  }
}
