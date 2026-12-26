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

import java.security.InvalidAlgorithmParameterException;
import java.security.KeyStore;
import java.security.KeyStoreException;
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
    ArrayList list = new ArrayList();
    try
      {
        for (Enumeration e = store.aliases(); e.hasMoreElements();)
          {
            String alias = (String) e.nextElement();
            if (store.isCertificateEntry(alias))
              list.add(store.getCertificate(alias).getEncoded());
          }
      }
    catch (java.security.cert.CertificateEncodingException e)
      {
        throw new KeyStoreException(e.toString());
      }
    verifier = new Verifier(new Roots((byte[][]) list.toArray(new byte[list.size()][])));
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
