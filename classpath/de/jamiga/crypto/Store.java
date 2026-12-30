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

package de.jamiga.crypto;

import java.io.ByteArrayInputStream;
import java.io.ByteArrayOutputStream;
import java.io.IOException;
import java.io.InputStream;
import java.security.Key;
import java.security.KeyStoreException;
import java.security.KeyStoreSpi;
import java.security.NoSuchAlgorithmException;
import java.security.UnrecoverableKeyException;
import java.security.cert.Certificate;
import java.security.cert.CertificateException;
import java.security.cert.CertificateFactory;
import java.util.Arrays;
import java.util.Collections;
import java.util.Date;
import java.util.Enumeration;
import java.util.Iterator;
import java.util.LinkedHashMap;
import java.util.Map;

/**
 * What all keystores have in common. Certificates stay encoded until a
 * program asks for them: a store may have more than hundred.
 */
abstract class Store extends KeyStoreSpi
{
  static final class Encoded
  {
    final String type;
    final byte[] data;
    private Certificate certificate;

    Encoded(String type, byte[] data)
    {
      this.type = type;
      this.data = data;
    }

    synchronized Certificate get()
    {
      if (certificate == null)
        try
          {
            certificate = CertificateFactory.getInstance(type).generateCertificate(new ByteArrayInputStream(data));
          }
        catch (CertificateException e)
          {
            throw new IllegalStateException("Unusable certificate: " + e.getMessage());
          }
      return certificate;
    }

    static Encoded[] of(Certificate[] chain) throws KeyStoreException
    {
      Encoded[] e = new Encoded[chain == null ? 0 : chain.length];
      try
        {
          for (int i = 0; i < e.length; i++)
            {
              e[i] = new Encoded(chain[i].getType(), chain[i].getEncoded());
              e[i].certificate = chain[i];
            }
        }
      catch (CertificateException x)
        {
          throw new KeyStoreException(x.toString());
        }
      return e;
    }
  }

  static final class Entry
  {
    Date date = new Date();
    /** Encrypted private key (PKCS #8), or null */
    byte[] key;
    /** Encrypted secret key (JCEKS), or null */
    Object secret;
    /** Of the key, or a single trusted one */
    Encoded[] chain = new Encoded[0];

    boolean isKey()
    {
      return key != null || secret != null;
    }
  }

  Map entries = new LinkedHashMap();

  static String name(String alias)
  {
    return alias.toLowerCase(java.util.Locale.ENGLISH);
  }

  final Entry get(String alias)
  {
    return (Entry) entries.get(name(alias));
  }

  static byte[] all(InputStream in) throws IOException
  {
    ByteArrayOutputStream b = new ByteArrayOutputStream();
    byte[] some = new byte[4096];
    int n;
    while ((n = in.read(some)) >= 0)
      b.write(some, 0, n);
    return b.toByteArray();
  }

  /** Encrypts a key into the entry */
  abstract void protect(Entry entry, Key key, char[] password) throws KeyStoreException;

  abstract Key recover(Entry entry, char[] password) throws UnrecoverableKeyException, NoSuchAlgorithmException;

  static Key toKey(byte[] pkcs8) throws UnrecoverableKeyException
  {
    try
      {
        KeyInfo.check(pkcs8);
        Key key = Keys.decodePrivate(pkcs8);
        if (key != null)
          return key;
        Der d = new Der(pkcs8).sequence();
        d.integer();
        throw new UnrecoverableKeyException("Unknown algorithm of the key: " + d.sequence().oid());
      }
    catch (IOException e)
      {
        throw new UnrecoverableKeyException("Private key not stored as PKCS#8 EncryptedPrivateKeyInfo: "
                                            + e.getMessage());
      }
    catch (java.security.InvalidKeyException e)
      {
        throw new UnrecoverableKeyException(e.getMessage());
      }
  }

  public Key engineGetKey(String alias, char[] password) throws NoSuchAlgorithmException, UnrecoverableKeyException
  {
    Entry e = get(alias);
    return e == null || ! e.isKey() ? null : recover(e, password);
  }

  public Certificate[] engineGetCertificateChain(String alias)
  {
    Entry e = get(alias);
    if (e == null || ! e.isKey() || e.chain.length == 0)
      return null;
    Certificate[] c = new Certificate[e.chain.length];
    for (int i = 0; i < c.length; i++)
      c[i] = e.chain[i].get();
    return c;
  }

  public Certificate engineGetCertificate(String alias)
  {
    Entry e = get(alias);
    return e == null || e.chain.length == 0 ? null : e.chain[0].get();
  }

  public Date engineGetCreationDate(String alias)
  {
    Entry e = get(alias);
    return e == null ? null : new Date(e.date.getTime());
  }

  public void engineSetKeyEntry(String alias, Key key, char[] password, Certificate[] chain) throws KeyStoreException
  {
    Entry e = new Entry();
    protect(e, key, password);
    e.chain = Encoded.of(chain);
    entries.put(name(alias), e);
  }

  public void engineSetKeyEntry(String alias, byte[] key, Certificate[] chain) throws KeyStoreException
  {
    Entry e = new Entry();
    try
      {
        Der d = new Der(key).sequence();
        d.sequence().oid();
        d.octets();
      }
    catch (IOException x)
      {
        throw new KeyStoreException("key is not encoded as EncryptedPrivateKeyInfo");
      }
    e.key = (byte[]) key.clone();
    e.chain = Encoded.of(chain);
    entries.put(name(alias), e);
  }

  public void engineSetCertificateEntry(String alias, Certificate certificate) throws KeyStoreException
  {
    Entry e = get(alias);
    if (e != null && e.isKey())
      throw new KeyStoreException("Cannot overwrite own certificate");
    e = new Entry();
    e.chain = Encoded.of(new Certificate[] { certificate });
    entries.put(name(alias), e);
  }

  public void engineDeleteEntry(String alias) throws KeyStoreException
  {
    entries.remove(name(alias));
  }

  public Enumeration engineAliases()
  {
    return Collections.enumeration(entries.keySet());
  }

  public boolean engineContainsAlias(String alias)
  {
    return get(alias) != null;
  }

  public int engineSize()
  {
    return entries.size();
  }

  public boolean engineIsKeyEntry(String alias)
  {
    Entry e = get(alias);
    return e != null && e.isKey();
  }

  public boolean engineIsCertificateEntry(String alias)
  {
    Entry e = get(alias);
    return e != null && ! e.isKey();
  }

  public String engineGetCertificateAlias(Certificate certificate)
  {
    byte[] data;
    try
      {
        data = certificate.getEncoded();
      }
    catch (CertificateException e)
      {
        return null;
      }
    for (Iterator i = entries.entrySet().iterator(); i.hasNext();)
      {
        Map.Entry m = (Map.Entry) i.next();
        Entry e = (Entry) m.getValue();
        if (e.chain.length > 0 && Arrays.equals(data, e.chain[0].data))
          return (String) m.getKey();
      }
    return null;
  }
}
