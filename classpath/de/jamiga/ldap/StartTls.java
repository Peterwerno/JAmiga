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

package de.jamiga.ldap;

import de.jamiga.ssl.TlsSocket;
import java.io.IOException;
import java.net.Socket;
import javax.naming.ldap.StartTlsResponse;
import javax.net.ssl.HostnameVerifier;
import javax.net.ssl.SSLPeerUnverifiedException;
import javax.net.ssl.SSLSession;
import javax.net.ssl.SSLSocket;
import javax.net.ssl.SSLSocketFactory;

/** The server is ready for TLS */
public final class StartTls extends StartTlsResponse
{
  private static final long serialVersionUID = -1126624615143411328L;

  private transient Connection connection;
  private transient SSLSocket socket;
  private transient String[] suites;
  private transient HostnameVerifier verifier;

  public StartTls()
  {
  }

  void set(Connection connection)
  {
    this.connection = connection;
  }

  public void setEnabledCipherSuites(String[] suites)
  {
    this.suites = suites;
  }

  public void setHostnameVerifier(HostnameVerifier verifier)
  {
    this.verifier = verifier;
  }

  public SSLSession negotiate() throws IOException
  {
    return negotiate(null);
  }

  public SSLSession negotiate(SSLSocketFactory factory) throws IOException
  {
    if (connection == null)
      throw new IOException("There is no connection for TLS");
    if (socket != null)
      return socket.getSession();
    if (factory == null)
      factory = (SSLSocketFactory) SSLSocketFactory.getDefault();
    Socket plain = connection.socket();
    // Another answer may have been waited for with a timeout
    plain.setSoTimeout(0);
    SSLSocket s = (SSLSocket) factory.createSocket(plain, connection.host, connection.port, false);
    boolean ok = false;
    try
      {
        if (suites != null)
          s.setEnabledCipherSuites(suites);
        s.startHandshake();
        SSLSession session = s.getSession();
        if (! (s instanceof TlsSocket && ((TlsSocket) s).matches(connection.host))
            && ! (verifier != null && verifier.verify(connection.host, session)))
          throw new SSLPeerUnverifiedException("hostname of the server '" + connection.host
                                               + "' does not match the hostname in the server's certificate.");
        connection.change(s);
        socket = s;
        ok = true;
        return session;
      }
    finally
      {
        if (! ok)
          s.close();
      }
  }

  /** Without TLS again; many servers end the connection then */
  public void close() throws IOException
  {
    if (socket == null)
      return;
    socket.close();
    socket = null;
    connection.change(null);
  }
}
