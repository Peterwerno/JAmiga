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

import java.io.FileInputStream;
import java.io.IOException;
import java.security.GeneralSecurityException;
import java.security.InvalidAlgorithmParameterException;
import java.security.KeyStore;
import java.security.KeyStoreException;
import java.security.cert.Certificate;
import java.security.cert.CertificateException;
import java.util.ArrayList;
import java.util.Enumeration;
import javax.net.ssl.KeyManager;
import javax.net.ssl.KeyManagerFactorySpi;
import javax.net.ssl.ManagerFactoryParameters;
import javax.net.ssl.TrustManager;
import javax.net.ssl.TrustManagerFactorySpi;

/** Behind javax.net.ssl.TrustManagerFactory: the usual roots, or those of a KeyStore */
public final class ManagerFactory extends TrustManagerFactorySpi
{
  private Verifier verifier;

  protected TrustManager[] engineGetTrustManagers()
  {
    if (verifier == null)
      throw new IllegalStateException("TrustManagerFactoryImpl is not initialized");
    return new TrustManager[] { verifier };
  }

  protected void engineInit(ManagerFactoryParameters params) throws InvalidAlgorithmParameterException
  {
    throw new InvalidAlgorithmParameterException("Only a KeyStore is possible");
  }

  protected void engineInit(KeyStore store) throws KeyStoreException
  {
    if (store == null)
      {
        verifier = new Verifier(null);
        return;
      }
    try
      {
        verifier = new Verifier(new Roots(certificates(store)));
      }
    catch (CertificateException e)
      {
        throw new KeyStoreException(e.toString());
      }
  }

  /** The trusted ones, and the own ones of the keys */
  private static byte[][] certificates(KeyStore store) throws KeyStoreException, CertificateException
  {
    ArrayList list = new ArrayList();
    for (Enumeration e = store.aliases(); e.hasMoreElements();)
      {
        Certificate c = store.getCertificate((String) e.nextElement());
        if (c != null)
          list.add(c.getEncoded());
      }
    return (byte[][]) list.toArray(new byte[list.size()][]);
  }

  /** For the property javax.net.ssl.trustStore */
  static byte[][] read(String file) throws IOException
  {
    String type = System.getProperty("javax.net.ssl.trustStoreType");
    String password = System.getProperty("javax.net.ssl.trustStorePassword");
    FileInputStream in = new FileInputStream(file);
    try
      {
        KeyStore store = KeyStore.getInstance(type == null || type.length() == 0 ? KeyStore.getDefaultType() : type);
        store.load(in, password == null || password.length() == 0 ? null : password.toCharArray());
        return certificates(store);
      }
    catch (GeneralSecurityException e)
      {
        throw (IOException) new IOException(file + ": " + e).initCause(e);
      }
    finally
      {
        in.close();
      }
  }

  /** Certificates of the client are not possible: there is never a manager */
  public static final class Keys extends KeyManagerFactorySpi
  {
    protected KeyManager[] engineGetKeyManagers()
    {
      return new KeyManager[0];
    }

    protected void engineInit(ManagerFactoryParameters params) throws InvalidAlgorithmParameterException
    {
      throw new InvalidAlgorithmParameterException("Only a KeyStore is possible");
    }

    protected void engineInit(KeyStore store, char[] password)
    {
    }
  }
}
