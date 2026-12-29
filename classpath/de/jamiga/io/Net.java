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

package de.jamiga.io;

import java.io.IOException;
import java.net.BindException;
import java.net.ConnectException;
import java.net.InetAddress;
import java.net.NoRouteToHostException;
import java.net.PortUnreachableException;
import java.net.SocketException;
import java.net.SocketTimeoutException;
import java.net.UnknownHostException;

/**
 * The network of AmigaOS (bsdsocket.library), for the classes of java.net.
 * The native methods are in javanet.library. Sockets are positive numbers,
 * addresses are ints with the first of the four numbers on top. A negative
 * result is an error, see check().
 */
public final class Net
{
  /** Results that do not come from the TCP/IP stack (java-net/netserver.h) */
  private static final int TIMEOUT = -1000;
  private static final int NO_STACK = -1001;
  private static final int NO_MEMORY = -1002;
  private static final int CLOSED = -1003;

  /** With a timeout of -1 (do not wait at all): not possible now */
  public static final int WOULD_BLOCK = -1005;

  /** This error is about connect(): then some numbers mean something else */
  public static final int CONNECT = 1;
  public static final int BIND = 2;
  public static final int OTHER = 0;

  static
  {
    System.loadLibrary("javanet");
  }

  private Net()
  {
  }

  /** A new TCP (stream) or UDP socket */
  public static native int socket(boolean stream);

  /** Timeouts are in milliseconds, 0 waits for ever, -1 not at all */
  public static native int connect(int socket, int address, int port, int timeout);

  /** After a connect() that did not wait */
  public static native int finishConnect(int socket, int timeout);

  public static native int bind(int socket, int address, int port);

  public static native int listen(int socket, int backlog);

  /** Returns the new socket; from gets address and port of the other end */
  public static native int accept(int socket, int timeout, int[] from);

  /** Returns the number of bytes, 0 at the end */
  public static native int read(int socket, byte[] buffer, int offset, int length, int timeout);

  /** Writes all bytes */
  public static native int write(int socket, byte[] buffer, int offset, int length);

  /** Writes what is possible without waiting, returns how much */
  public static native int writeSome(int socket, byte[] buffer, int offset, int length);

  /**
   * Waits until one of the sockets is ready. sockets has two numbers for each:
   * the socket and what to wait for (1: reading or accept(), 2: writing, 4:
   * the end of connect()). The second becomes what is possible. Returns how
   * many are ready; 0 also after wake(), Thread.interrupt() or if one of the
   * sockets was closed.
   */
  public static native int select(int id, int[] sockets, int count, int timeout);

  /** Ends select() for this id; if it has not begun yet, as soon as it does */
  public static native int wake(int id);

  public static native int sendTo(int socket, byte[] buffer, int offset, int length, int address, int port);

  /** peek: the packet can be received once more */
  public static native int receive(int socket, byte[] buffer, int offset, int length, int timeout,
                                   boolean peek, int[] from);

  public static native int available(int socket);

  /** Also ends what other threads are doing with the socket */
  public static native int close(int socket);

  public static native int shutdown(int socket, boolean output);

  /** The options are those of java.net.SocketOptions */
  public static native int getOption(int socket, int option, int[] value);

  public static native int setOption(int socket, int option, int value);

  /** Address and port of this or the other end */
  public static native int name(int socket, boolean other, int[] from);

  /** Joins or leaves a multicast group */
  public static native int group(int socket, int address, int device, boolean join);

  /** Returns how many addresses it has found, 0: unknown */
  private static native int lookup(String host, int[] addresses);

  /** The name of an address or null */
  private static native String lookup(int address);

  /** Name (or null) and address (or 0) of this computer */
  private static native String hostName();

  private static native int hostAddress();

  /** The address as an int; IPv6 is unknown to the stacks of AmigaOS 3 */
  public static int toInt(InetAddress address) throws SocketException
  {
    byte[] b = address.getAddress();
    if (b.length != 4)
      throw new SocketException("Protocol family unavailable");
    return toInt(b);
  }

  private static int toInt(byte[] b)
  {
    return b[0] << 24 | (b[1] & 0xff) << 16 | (b[2] & 0xff) << 8 | b[3] & 0xff;
  }

  private static byte[] toBytes(int a)
  {
    return new byte[] { (byte) (a >> 24), (byte) (a >> 16), (byte) (a >> 8), (byte) a };
  }

  public static InetAddress toAddress(int address)
  {
    try
      {
        return InetAddress.getByAddress(toBytes(address));
      }
    catch (UnknownHostException e)
      {
        throw new InternalError();
      }
  }

  /** Throws the exception for a negative result, else returns it */
  public static int check(int result, int what) throws IOException
  {
    if (result >= 0)
      return result;
    switch (result)
      {
      case TIMEOUT:
        throw new SocketTimeoutException(what == CONNECT ? "connect timed out" : "Read timed out");
      case -60:
        if (what == CONNECT)
          throw new ConnectException("Connection timed out");
        break;
      case -61:
        if (what == CONNECT)
          throw new ConnectException("Connection refused");
        throw new PortUnreachableException("ICMP Port Unreachable");
      case -51:
        throw new NoRouteToHostException("Network is unreachable");
      case -64:
      case -65:
        throw new NoRouteToHostException("No route to host");
      case -13:
      case -48:
      case -49:
        if (what == BIND)
          throw new BindException(text(result));
      }
    throw new SocketException(text(result));
  }

  /** The same for methods that may only throw a SocketException */
  public static int checkSocket(int result, int what) throws SocketException
  {
    try
      {
        return check(result, what);
      }
    catch (SocketException e)
      {
        throw e;
      }
    catch (IOException e)
      {
        throw new SocketException(e.getMessage());
      }
  }

  private static String text(int result)
  {
    switch (result)
      {
      case NO_STACK:
        return "No TCP/IP stack is running (bsdsocket.library)";
      case NO_MEMORY:
        return "Out of memory or signals";
      case CLOSED:
      case -9:
        return "Socket closed";
      case -13:
        return "Permission denied";
      case -24:
        return "Too many open sockets";
      case -32:
        return "Broken pipe";
      case -40:
        return "Message too long";
      case -42:
        return "Protocol not available";
      case -48:
        return "Address already in use";
      case -49:
        return "Cannot assign requested address";
      case -50:
        return "Network is down";
      case -53:
        return "Software caused connection abort";
      case -54:
        return "Connection reset";
      case -55:
        return "No buffer space available";
      case -57:
        return "Socket is not connected";
      case -58:
        return "Cannot send after socket shutdown";
      case -60:
        return "Connection timed out";
      default:
        return "Network error " + -result;
      }
  }

  // For java.net.InetAddress

  /** The addresses of a computer */
  public static byte[][] getHostByName(String host) throws UnknownHostException
  {
    int[] found = new int[16];
    int count = host.length() == 0 ? 0 : lookup(host, found);
    if (count <= 0 && host.equalsIgnoreCase("localhost"))
      {
        // also without a stack
        found[0] = 0x7f000001;
        count = 1;
      }
    if (count == NO_STACK)
      throw new UnknownHostException(host + ": " + text(NO_STACK));
    if (count <= 0)
      throw new UnknownHostException(host);
    byte[][] result = new byte[count][];
    for (int i = 0; i < count; i++)
      result[i] = toBytes(found[i]);
    return result;
  }

  public static String getHostByAddr(byte[] address) throws UnknownHostException
  {
    int a = toInt(address);
    String name = a == 0 ? "0.0.0.0" : lookup(a);
    if (name == null && a == 0x7f000001)
      name = "localhost";
    if (name == null)
      throw new UnknownHostException();
    return name;
  }

  /** This computer: 127.0.0.1 if the stack does not know better */
  public static InetAddress getLocalHost() throws UnknownHostException
  {
    String name = hostName();
    if (name == null)
      name = "localhost";
    else
      try
        {
          return InetAddress.getByName(name);
        }
      catch (UnknownHostException e)
        {
          // not in the list of hosts of the stack
        }
    int address = getLocalAddress();
    return InetAddress.getByAddress(name, toBytes(address != 0 ? address : 0x7f000001));
  }

  /** The address of the first interface that is not the loopback, or 0 */
  public static int getLocalAddress()
  {
    int address = hostAddress();
    return address >>> 24 == 127 ? 0 : address;
  }
}
