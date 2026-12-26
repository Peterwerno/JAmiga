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

import java.io.IOException;
import java.io.InputStream;
import java.io.OutputStream;
import java.net.ProtocolException;
import java.net.URL;
import java.security.cert.Certificate;
import java.util.Map;
import javax.net.ssl.HostnameVerifier;
import javax.net.ssl.HttpsURLConnection;
import javax.net.ssl.SSLPeerUnverifiedException;
import javax.net.ssl.SSLSession;
import javax.net.ssl.SSLSocketFactory;

/**
 * The HttpsURLConnection for "https:". All the work is done by the class for
 * "http:", which gets its connections from Opener.
 */
final class Connection extends HttpsURLConnection
{
  private final Opener opener = new Opener();
  private final gnu.java.net.protocol.http.Connection http;

  Connection(URL url) throws IOException
  {
    super(url);
    http = new gnu.java.net.protocol.http.Connection(url, opener);
  }

  // --- HttpsURLConnection ---

  public void setHostnameVerifier(HostnameVerifier verifier)
  {
    super.setHostnameVerifier(verifier);
    opener.verifier = verifier;
  }

  public void setSSLSocketFactory(SSLSocketFactory factory)
  {
    super.setSSLSocketFactory(factory);
    opener.factory = factory;
  }

  private SSLSession session()
  {
    if (opener.session == null)
      throw new IllegalStateException("connection not yet open");
    return opener.session;
  }

  public String getCipherSuite()
  {
    return session().getCipherSuite();
  }

  public Certificate[] getLocalCertificates()
  {
    return session().getLocalCertificates();
  }

  public Certificate[] getServerCertificates() throws SSLPeerUnverifiedException
  {
    return session().getPeerCertificates();
  }

  // --- HttpURLConnection ---

  public void connect() throws IOException
  {
    http.connect();
    connected = true;
  }

  public void disconnect()
  {
    http.disconnect();
  }

  public boolean usingProxy()
  {
    return http.usingProxy();
  }

  public void setRequestMethod(String method) throws ProtocolException
  {
    http.setRequestMethod(method);
  }

  public String getRequestMethod()
  {
    return http.getRequestMethod();
  }

  public void setInstanceFollowRedirects(boolean follow)
  {
    http.setInstanceFollowRedirects(follow);
  }

  public boolean getInstanceFollowRedirects()
  {
    return http.getInstanceFollowRedirects();
  }

  public int getResponseCode() throws IOException
  {
    return http.getResponseCode();
  }

  public String getResponseMessage() throws IOException
  {
    return http.getResponseMessage();
  }

  public InputStream getErrorStream()
  {
    return http.getErrorStream();
  }

  // --- URLConnection ---

  public URL getURL()
  {
    return http.getURL();
  }

  public InputStream getInputStream() throws IOException
  {
    return http.getInputStream();
  }

  public OutputStream getOutputStream() throws IOException
  {
    return http.getOutputStream();
  }

  public String getHeaderField(String name)
  {
    return http.getHeaderField(name);
  }

  public String getHeaderField(int n)
  {
    return http.getHeaderField(n);
  }

  public String getHeaderFieldKey(int n)
  {
    return http.getHeaderFieldKey(n);
  }

  public long getHeaderFieldDate(String name, long value)
  {
    return http.getHeaderFieldDate(name, value);
  }

  public Map getHeaderFields()
  {
    return http.getHeaderFields();
  }

  public void setRequestProperty(String key, String value)
  {
    http.setRequestProperty(key, value);
  }

  public void addRequestProperty(String key, String value)
  {
    http.addRequestProperty(key, value);
  }

  public String getRequestProperty(String key)
  {
    return http.getRequestProperty(key);
  }

  public Map getRequestProperties()
  {
    return http.getRequestProperties();
  }

  public void setDoInput(boolean on)
  {
    http.setDoInput(on);
  }

  public boolean getDoInput()
  {
    return http.getDoInput();
  }

  public void setDoOutput(boolean on)
  {
    http.setDoOutput(on);
  }

  public boolean getDoOutput()
  {
    return http.getDoOutput();
  }

  public void setAllowUserInteraction(boolean on)
  {
    http.setAllowUserInteraction(on);
  }

  public boolean getAllowUserInteraction()
  {
    return http.getAllowUserInteraction();
  }

  public void setUseCaches(boolean on)
  {
    http.setUseCaches(on);
  }

  public boolean getUseCaches()
  {
    return http.getUseCaches();
  }

  public void setIfModifiedSince(long time)
  {
    http.setIfModifiedSince(time);
  }

  public long getIfModifiedSince()
  {
    return http.getIfModifiedSince();
  }
}
