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

package de.jamiga.ssl;

import java.io.IOException;
import java.net.InetAddress;
import java.net.InetSocketAddress;
import java.net.Socket;
import javax.net.ssl.SSLSocketFactory;

/** Makes the sockets of a TlsContext */
public final class TlsSocketFactory extends SSLSocketFactory
{
  private final TlsContext context;

  TlsSocketFactory(TlsContext context)
  {
    this.context = context;
  }

  /**
   * A socket that waits for TlsSocket.attach(). It has computed what is
   * possible before there is a connection.
   */
  public TlsSocket prepare(String host, int port) throws IOException
  {
    TlsSocket s = new TlsSocket(context, null, true);
    s.prepare(host, port);
    return s;
  }

  public Socket createSocket() throws IOException
  {
    return new TlsSocket(context, new Socket(), true);
  }

  public Socket createSocket(String host, int port) throws IOException
  {
    return createSocket(host, port, null, 0);
  }

  public Socket createSocket(String host, int port, InetAddress localHost, int localPort) throws IOException
  {
    InetSocketAddress address = new InetSocketAddress(host, port);
    TlsSocket s = new TlsSocket(context, new Socket(), true);
    if (! address.isUnresolved())
      s.prepare(host, port);
    return connect(s, address, localHost, localPort);
  }

  public Socket createSocket(InetAddress host, int port) throws IOException
  {
    return createSocket(host, port, null, 0);
  }

  public Socket createSocket(InetAddress host, int port, InetAddress localHost, int localPort) throws IOException
  {
    return connect(new TlsSocket(context, new Socket(), true), new InetSocketAddress(host, port), localHost, localPort);
  }

  private static Socket connect(Socket s, InetSocketAddress address, InetAddress localHost, int localPort)
    throws IOException
  {
    boolean done = false;
    try
      {
        if (address.isUnresolved())
          throw new java.net.UnknownHostException(address.getHostName());
        if (localHost != null || localPort != 0)
          s.bind(new InetSocketAddress(localHost, localPort));
        s.connect(address);
        done = true;
        return s;
      }
    finally
      {
        if (! done)
          s.close();
      }
  }

  public Socket createSocket(Socket socket, String host, int port, boolean autoClose) throws IOException
  {
    if (! socket.isConnected())
      throw new java.net.SocketException("Underlying socket is not connected");
    TlsSocket s = new TlsSocket(context, socket, autoClose);
    s.prepare(host, port);
    return s;
  }

  public String[] getDefaultCipherSuites()
  {
    return (String[]) TlsSession.SUITES.clone();
  }

  public String[] getSupportedCipherSuites()
  {
    return (String[]) TlsSession.SUITES.clone();
  }
}
