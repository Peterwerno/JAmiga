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

import java.security.KeyManagementException;
import java.security.SecureRandom;
import java.util.Enumeration;
import java.util.LinkedHashMap;
import java.util.Vector;
import javax.net.ssl.KeyManager;
import javax.net.ssl.SSLContextSpi;
import javax.net.ssl.SSLServerSocketFactory;
import javax.net.ssl.SSLSession;
import javax.net.ssl.SSLSessionContext;
import javax.net.ssl.SSLSocketFactory;
import javax.net.ssl.TrustManager;
import javax.net.ssl.X509TrustManager;

/**
 * Behind javax.net.ssl.SSLContext: who decides about certificates, and the
 * sessions with the servers. Only for clients, and without certificates of
 * the client.
 */
public final class TlsContext extends SSLContextSpi implements SSLSessionContext
{
  private static TlsContext standard;

  private X509TrustManager trust = new Verifier(null);
  private final TlsSocketFactory factory = new TlsSocketFactory(this);
  /** The latest session of each server, by "host:port", the oldest first */
  private final LinkedHashMap sessions = new LinkedHashMap();
  private int cacheSize = 8;
  private int timeout = 86400;

  public TlsContext()
  {
  }

  /** For https: and SSLSocketFactory.getDefault() */
  public static synchronized TlsContext getDefault()
  {
    if (standard == null)
      standard = new TlsContext();
    return standard;
  }

  public SSLSocketFactory getSocketFactory()
  {
    return factory;
  }

  X509TrustManager trust()
  {
    return trust;
  }

  private static String key(String host, int port)
  {
    return host.toLowerCase(java.util.Locale.ENGLISH) + ":" + port;
  }

  TlsSession find(String host, int port)
  {
    if (host == null)
      return null;
    synchronized (sessions)
      {
        String key = key(host, port);
        TlsSession s = (TlsSession) sessions.get(key);
        if (s == null)
          return null;
        long age = System.currentTimeMillis() - s.getCreationTime();
        if (s.isUsable() && age >= 0 && (timeout == 0 || age / 1000 < timeout))
          return s;
        sessions.remove(key);
        return null;
      }
  }

  void remember(TlsSession s)
  {
    if (s.getPeerHost() == null || ! s.isUsable())
      return;
    synchronized (sessions)
      {
        String key = key(s.getPeerHost(), s.port);
        sessions.remove(key);
        sessions.put(key, s);
        trim();
      }
  }

  void forget(TlsSession s)
  {
    synchronized (sessions)
      {
        sessions.values().remove(s);
      }
  }

  private void trim()
  {
    while (cacheSize > 0 && sessions.size() > cacheSize)
      sessions.remove(sessions.keySet().iterator().next());
  }

  // --- SSLContextSpi ---

  protected void engineInit(KeyManager[] keys, TrustManager[] managers, SecureRandom random)
    throws KeyManagementException
  {
    X509TrustManager found = null;
    for (int i = 0; managers != null && i < managers.length && found == null; i++)
      if (managers[i] instanceof X509TrustManager)
        found = (X509TrustManager) managers[i];
    // As the JDK: null means the usual one, but an array without a manager trusts nobody
    if (found == null)
      found = new Verifier(managers == null ? null : new Roots(new byte[0][]));
    trust = found;
    synchronized (sessions)
      {
        sessions.clear();
      }
  }

  protected SSLSocketFactory engineGetSocketFactory()
  {
    return factory;
  }

  protected SSLServerSocketFactory engineGetServerSocketFactory()
  {
    throw new UnsupportedOperationException("JAmiga has no SSLServerSocket");
  }

  protected SSLSessionContext engineGetClientSessionContext()
  {
    return this;
  }

  protected SSLSessionContext engineGetServerSessionContext()
  {
    return new TlsContext();
  }

  // --- SSLSessionContext ---

  public Enumeration getIds()
  {
    Vector ids = new Vector();
    synchronized (sessions)
      {
        for (java.util.Iterator i = sessions.values().iterator(); i.hasNext();)
          ids.add(((TlsSession) i.next()).getId());
      }
    return ids.elements();
  }

  public SSLSession getSession(byte[] id)
  {
    synchronized (sessions)
      {
        for (java.util.Iterator i = sessions.values().iterator(); i.hasNext();)
          {
            TlsSession s = (TlsSession) i.next();
            if (java.util.Arrays.equals(id, s.getId()))
              return s;
          }
      }
    return null;
  }

  public int getSessionCacheSize()
  {
    return cacheSize;
  }

  public void setSessionCacheSize(int size)
  {
    if (size < 0)
      throw new IllegalArgumentException();
    synchronized (sessions)
      {
        cacheSize = size;
        trim();
      }
  }

  public int getSessionTimeout()
  {
    return timeout;
  }

  public void setSessionTimeout(int seconds)
  {
    if (seconds < 0)
      throw new IllegalArgumentException();
    timeout = seconds;
  }
}
