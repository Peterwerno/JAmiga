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

package gnu.java.net.protocol.https;

import de.jamiga.ssl.TlsSocket;
import de.jamiga.ssl.TlsSocketFactory;
import gnu.java.net.protocol.http.Secure;
import java.io.IOException;
import java.io.InputStream;
import java.io.OutputStream;
import java.net.InetAddress;
import java.net.Socket;
import java.util.ArrayList;
import java.util.Arrays;
import java.util.List;
import java.util.StringTokenizer;
import javax.net.ssl.HostnameVerifier;
import javax.net.ssl.HttpsURLConnection;
import javax.net.ssl.SSLSession;
import javax.net.ssl.SSLSocket;
import javax.net.ssl.SSLSocketFactory;

/** Opens connections with TLS, also through a proxy, and looks who answers */
public final class Opener extends Secure
{
  /** null: the default of HttpsURLConnection */
  SSLSocketFactory factory;
  HostnameVerifier verifier;
  /** Of the latest connection */
  SSLSession session;
  private boolean nothingFits;

  public Opener()
  {
    verifier = HttpsURLConnection.getDefaultHostnameVerifier();
  }

  private SSLSocketFactory factory()
  {
    if (factory == null)
      factory = HttpsURLConnection.getDefaultSSLSocketFactory();
    return factory;
  }

  protected boolean isLike(Secure other)
  {
    Opener o = (Opener) other;
    return o.factory() == factory() && o.verifier == verifier;
  }

  protected void use(Socket socket)
  {
    session = ((SSLSocket) socket).getSession();
  }

  protected Socket open(String host, int port, String proxyHost, int proxyPort) throws IOException
  {
    nothingFits = false;
    try
      {
        return open(host, port, proxyHost, proxyPort, false);
      }
    catch (IOException e)
      {
        if (! nothingFits)
          throw e;
      }
    return open(host, port, proxyHost, proxyPort, true);
  }

  /** all: the second try, with what takes longer */
  private Socket open(String host, int port, String proxyHost, int proxyPort, boolean all) throws IOException
  {
    boolean direct = proxyHost == null;
    // (before the computing: most errors are found here)
    InetAddress address = InetAddress.getByName(direct ? host : proxyHost);
    Socket plain = null, socket = null;
    boolean done = false;
    try
      {
        if (factory() instanceof TlsSocketFactory)
          {
            TlsSocket s = ((TlsSocketFactory) factory).prepare(host, port);
            socket = s;
            if (all)
              s.allCurves();
            plain = new Socket(address, direct ? port : proxyPort);
            if (! direct)
              tunnel(plain, host, port);
            s.attach(plain);
          }
        else if (direct)
          socket = factory.createSocket(host, port);
        else
          {
            plain = new Socket(address, proxyPort);
            tunnel(plain, host, port);
            socket = factory.createSocket(plain, host, port, true);
          }
        SSLSocket s = (SSLSocket) socket;
        setProtocols(s);
        s.startHandshake();
        session = s.getSession();
        if (! (s instanceof TlsSocket && ((TlsSocket) s).matches(host)) && ! verifier.verify(host, session))
          throw new IOException("HTTPS hostname wrong:  should be <" + host + ">");
        done = true;
        return s;
      }
    finally
      {
        if (! done)
          {
            nothingFits = socket instanceof TlsSocket && ((TlsSocket) socket).nothingFits();
            if (socket != null)
              socket.close();
            if (plain != null)
              plain.close();
          }
      }
  }

  /** As the JDK: -Dhttps.protocols=TLSv1.2 or a list with commas */
  private static void setProtocols(SSLSocket s)
  {
    String wanted = System.getProperty("https.protocols");
    if (wanted == null)
      return;
    List known = Arrays.asList(s.getSupportedProtocols());
    ArrayList list = new ArrayList();
    for (StringTokenizer t = new StringTokenizer(wanted, ", "); t.hasMoreTokens();)
      {
        String name = t.nextToken();
        // old programs also want versions that are not safe any more
        if (known.contains(name))
          list.add(name);
      }
    if (! list.isEmpty())
      s.setEnabledProtocols((String[]) list.toArray(new String[list.size()]));
  }

  /** Asks the proxy for a connection to the server */
  private static void tunnel(Socket proxy, String host, int port) throws IOException
  {
    OutputStream out = proxy.getOutputStream();
    String name = host + ":" + port;
    out.write(("CONNECT " + name + " HTTP/1.1\r\nHost: " + name + "\r\nUser-Agent: Java/"
               + System.getProperty("java.version") + "\r\n\r\n").getBytes("ISO-8859-1"));
    InputStream in = proxy.getInputStream();
    String first = line(in);
    while (line(in).length() > 0)
      ;
    int space = first.indexOf(' ');
    if (! first.startsWith("HTTP/") || space < 0 || ! first.substring(space + 1).trim().startsWith("2"))
      throw new IOException("Unable to tunnel through proxy. Proxy returns \"" + first + "\"");
  }

  private static String line(InputStream in) throws IOException
  {
    StringBuffer b = new StringBuffer();
    int c;
    while ((c = in.read()) != '\n')
      {
        if (c < 0 || b.length() > 8192)
          throw new IOException("Unable to tunnel through proxy: no proper answer");
        if (c != '\r')
          b.append((char) c);
      }
    return b.toString();
  }
}
