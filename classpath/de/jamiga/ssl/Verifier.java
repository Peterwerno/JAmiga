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

import java.io.ByteArrayInputStream;
import java.io.IOException;
import java.security.cert.CertificateException;
import java.security.cert.CertificateFactory;
import java.security.cert.X509Certificate;
import java.util.Date;
import javax.net.ssl.X509TrustManager;

/**
 * Checks the certificates of servers against root certificates. For the
 * sockets of JAmiga this happens in the library without any object for a
 * certificate; programs can use it as an X509TrustManager.
 */
final class Verifier implements X509TrustManager
{
  /** 1 January 2026: no clock can be right that shows an earlier time */
  private static final long OLDEST = 1767225600000L;
  private static final int DAYS_TO_1970 = 719528;

  /** null: the standard ones */
  private final Roots roots;

  Verifier(Roots roots)
  {
    this.roots = roots;
  }

  /** null or why nothing can be verified on this computer */
  static String clockProblem()
  {
    long now = System.currentTimeMillis();
    return now >= OLDEST ? null : "The clock of this computer is not set (" + new Date(now)
      + "), certificates cannot be checked";
  }

  /** Returns null if all is well, or what is wrong */
  String verify(int tls) throws IOException
  {
    String problem = clockProblem();
    if (problem != null)
      return problem;
    Roots r = roots == null ? Roots.standard() : roots;
    long now = System.currentTimeMillis() / 1000;
    int days = DAYS_TO_1970 + (int) (now / 86400);
    int seconds = (int) (now % 86400);
    int result;
    do
      {
        int issuer = Tls.issuer(tls);
        byte[] some = issuer == 0 || r.isShared() && Tls.known(tls) ? r.own() : r.find(issuer);
        result = Tls.verify(tls, days, seconds, some, some.length, r.isShared());
      }
    while (result == 0);
    return result == 1 ? null : text(result);
  }

  private static String text(int result)
  {
    switch (result)
      {
      case -54:
        return "The certificate of the server has expired or is not valid yet, or the clock of this computer is wrong ("
          + new Date() + ")";
      case -62:
      case -1001:
        return "The certificate of the server is not signed by an authority that is known here";
      case -52:
        return "The signature of a certificate is wrong";
      case -58:
        return "A certificate was signed by one that may not do that";
      case -60:
        return "The key of a certificate is too short";
      case -1003:
        return "Out of memory";
      case -1004:
        return "The certificate of the server is not meant for this";
      default:
        return "The certificate of the server is not usable (error " + -result + ")";
      }
  }

  static X509Certificate[] toCertificates(byte[][] chain) throws CertificateException
  {
    CertificateFactory factory = CertificateFactory.getInstance("X.509");
    X509Certificate[] result = new X509Certificate[chain.length];
    for (int i = 0; i < chain.length; i++)
      result[i] = (X509Certificate) factory.generateCertificate(new ByteArrayInputStream(chain[i]));
    return result;
  }

  // --- for programs ---

  public void checkClientTrusted(X509Certificate[] chain, String authType) throws CertificateException
  {
    checkServerTrusted(chain, authType);
  }

  public void checkServerTrusted(X509Certificate[] chain, String authType) throws CertificateException
  {
    if (chain == null || chain.length == 0 || authType == null || authType.length() == 0)
      throw new IllegalArgumentException();
    int tls = Tls.create(null);
    try
      {
        for (int i = 0; i < chain.length; i++)
          if (! Tls.add(tls, chain[i].getEncoded()))
            throw new CertificateException("Out of memory, or too many certificates");
        String problem = verify(tls);
        if (problem != null)
          throw new CertificateException(problem);
      }
    catch (IOException e)
      {
        throw new CertificateException(e.toString());
      }
    finally
      {
        Tls.free(tls);
      }
  }

  /** Only the names and keys of the roots are there, so there is nothing to show */
  public X509Certificate[] getAcceptedIssuers()
  {
    return new X509Certificate[0];
  }
}
