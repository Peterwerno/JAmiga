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

import java.security.cert.Certificate;
import java.security.cert.CertificateException;
import java.util.HashMap;
import javax.net.ssl.SSLPeerUnverifiedException;
import javax.net.ssl.SSLSession;
import javax.net.ssl.SSLSessionContext;

/**
 * What was agreed with a server. The next connection to the same server can
 * go on with it, which saves nearly all of the computing.
 */
final class TlsSession implements SSLSession
{
  /** In the order of java-ssl/tls.c */
  static final String[] SUITES = {
    "TLS_ECDHE_ECDSA_WITH_CHACHA20_POLY1305_SHA256", "TLS_ECDHE_RSA_WITH_CHACHA20_POLY1305_SHA256",
    "TLS_ECDHE_ECDSA_WITH_AES_128_GCM_SHA256", "TLS_ECDHE_RSA_WITH_AES_128_GCM_SHA256",
    "TLS_ECDHE_ECDSA_WITH_AES_256_GCM_SHA384", "TLS_ECDHE_RSA_WITH_AES_256_GCM_SHA384",
    "TLS_ECDHE_ECDSA_WITH_AES_128_CBC_SHA256", "TLS_ECDHE_RSA_WITH_AES_128_CBC_SHA256",
    "TLS_ECDHE_ECDSA_WITH_AES_256_CBC_SHA384", "TLS_ECDHE_RSA_WITH_AES_256_CBC_SHA384",
    "TLS_RSA_WITH_AES_128_GCM_SHA256", "TLS_RSA_WITH_AES_256_GCM_SHA384",
    "TLS_RSA_WITH_AES_128_CBC_SHA256", "TLS_RSA_WITH_AES_256_CBC_SHA256"
  };
  private static final int[] NUMBERS = {
    0xcca9, 0xcca8, 0xc02b, 0xc02f, 0xc02c, 0xc030, 0xc023, 0xc027, 0xc024, 0xc028, 0x9c, 0x9d, 0x3c, 0x3d
  };

  private final TlsContext context;
  private final String host;
  final int port;
  /** From Tls.session(): ID (32), its length, version (at 34), suite, keys */
  private final byte[] data;
  /** Of the server, as they came */
  private final byte[][] chain;
  private Certificate[] certificates;
  private final long created = System.currentTimeMillis();
  private long used = created;
  private boolean valid = true;
  private final HashMap values = new HashMap();
  /** A name that was found in the certificate */
  private String matched;

  TlsSession(TlsContext context, String host, int port, byte[] data, byte[][] chain)
  {
    this.context = context;
    this.host = host;
    this.port = port;
    this.data = data;
    this.chain = chain;
  }

  /** null, or what Tls.start() needs to go on with this session */
  synchronized byte[] resume()
  {
    return valid && data[32] == 32 ? data : null;
  }

  synchronized void use()
  {
    used = System.currentTimeMillis();
  }

  /** The certificate is for this server */
  synchronized boolean matches(int tls, String name)
  {
    if (name.equalsIgnoreCase(matched))
      return true;
    // a connection that goes on with an older session has no certificates
    if (chain.length > 0 && Tls.certificate(tls, 0) == null)
      Tls.add(tls, chain[0]);
    if (! Tls.matches(tls, name))
      return false;
    matched = name;
    return true;
  }

  static String authType(byte[] data)
  {
    String suite = suite(data);
    int with = suite.indexOf("_WITH_");
    return with < 0 ? "UNKNOWN" : suite.substring(4, with);
  }

  private static String suite(byte[] data)
  {
    int n = (data[36] & 0xff) << 8 | data[37] & 0xff;
    for (int i = 0; i < NUMBERS.length; i++)
      if (NUMBERS[i] == n)
        return SUITES[i];
    return "SSL_NULL_WITH_NULL_NULL";
  }

  public String getCipherSuite()
  {
    return suite(data);
  }

  public String getProtocol()
  {
    return "TLSv1.2";
  }

  public byte[] getId()
  {
    byte[] id = new byte[data[32]];
    System.arraycopy(data, 0, id, 0, id.length);
    return id;
  }

  public long getCreationTime()
  {
    return created;
  }

  public synchronized long getLastAccessedTime()
  {
    return used;
  }

  public Certificate[] getLocalCertificates()
  {
    return null;
  }

  public synchronized Certificate[] getPeerCertificates() throws SSLPeerUnverifiedException
  {
    if (chain.length == 0)
      throw new SSLPeerUnverifiedException("peer not verified");
    if (certificates == null)
      try
        {
          certificates = Verifier.toCertificates(chain);
        }
      catch (CertificateException e)
        {
          throw new SSLPeerUnverifiedException("Cannot read the certificates of the server: " + e.getMessage());
        }
    return (Certificate[]) certificates.clone();
  }

  public javax.security.cert.X509Certificate[] getPeerCertificateChain() throws SSLPeerUnverifiedException
  {
    if (chain.length == 0)
      throw new SSLPeerUnverifiedException("peer not verified");
    javax.security.cert.X509Certificate[] result = new javax.security.cert.X509Certificate[chain.length];
    try
      {
        for (int i = 0; i < chain.length; i++)
          result[i] = javax.security.cert.X509Certificate.getInstance(chain[i]);
      }
    catch (javax.security.cert.CertificateException e)
      {
        throw new SSLPeerUnverifiedException("Cannot read the certificates of the server: " + e.getMessage());
      }
    return result;
  }

  public String getPeerHost()
  {
    return host;
  }

  public SSLSessionContext getSessionContext()
  {
    return context;
  }

  public synchronized void invalidate()
  {
    valid = false;
  }

  public Object getValue(String name)
  {
    synchronized (values)
      {
        return values.get(name);
      }
  }

  public String[] getValueNames()
  {
    synchronized (values)
      {
        return (String[]) values.keySet().toArray(new String[values.size()]);
      }
  }

  public void putValue(String name, Object value)
  {
    if (name == null || value == null)
      throw new IllegalArgumentException("arguments can not be null");
    synchronized (values)
      {
        values.put(name, value);
      }
  }

  public void removeValue(String name)
  {
    synchronized (values)
      {
        values.remove(name);
      }
  }
}
