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

import java.io.IOException;
import java.io.InputStream;
import java.io.OutputStream;
import java.security.GeneralSecurityException;
import java.security.Key;
import java.security.KeyStoreException;
import java.security.NoSuchAlgorithmException;
import java.security.PrivateKey;
import java.security.SecureRandom;
import java.security.UnrecoverableKeyException;
import java.security.cert.CertificateException;
import java.security.spec.AlgorithmParameterSpec;
import java.util.ArrayList;
import java.util.Arrays;
import java.util.Date;
import java.util.HashMap;
import java.util.HashSet;
import java.util.Iterator;
import java.util.LinkedHashMap;
import java.util.List;
import java.util.Map;
import java.util.Set;
import javax.crypto.Cipher;
import javax.crypto.spec.IvParameterSpec;
import javax.crypto.spec.RC2ParameterSpec;
import javax.crypto.spec.SecretKeySpec;

/** Files of the type PKCS #12 (.p12, .pfx), which other programs use, too */
public final class Pkcs12 extends Store
{
  private static final String PBE = "1.2.840.113549.1.12.1.";
  private static final String BAG = "1.2.840.113549.1.12.10.1.";
  private static final String DATA = "1.2.840.113549.1.7.1";
  private static final String ENCRYPTED = "1.2.840.113549.1.7.6";
  private static final String X509 = "1.2.840.113549.1.9.22.1";
  private static final String NAME = "1.2.840.113549.1.9.20";
  private static final String KEY_ID = "1.2.840.113549.1.9.21";
  /** Of Sun: this certificate is a trusted one */
  private static final String TRUSTED = "2.16.840.1.113894.746875.1.1";
  private static final int COUNT = 1024;

  public Pkcs12()
  {
  }

  // --- encryption ---

  private static String hash(String oid) throws NoSuchAlgorithmException
  {
    String[] sha2 = { "SHA256", "SHA384", "SHA512", "SHA224" };
    if (oid.equals("1.3.14.3.2.26"))
      return "SHA1";
    if (oid.equals("1.2.840.113549.2.5"))
      return "MD5";
    for (int i = 0; i < 4; i++)
      if (oid.equals("2.16.840.1.101.3.4.2." + (i + 1)))
        return sha2[i];
    throw new NoSuchAlgorithmException("Unknown digest " + oid);
  }

  private static byte[] run(boolean decrypt, BlockCipher c, byte[] key, AlgorithmParameterSpec params, byte[] data)
    throws GeneralSecurityException
  {
    c.engineSetMode("CBC");
    c.engineInit(decrypt ? Cipher.DECRYPT_MODE : Cipher.ENCRYPT_MODE, new SecretKeySpec(key, "RAW"), params, null);
    return c.engineDoFinal(data, 0, data.length);
  }

  private static byte[] tripleDes(boolean decrypt, char[] password, byte[] salt, int count, int keyLength, byte[] data)
    throws GeneralSecurityException
  {
    byte[] k = PbeCipher.pkcs12("SHA1", password, salt, count, 1, keyLength);
    byte[] iv = PbeCipher.pkcs12("SHA1", password, salt, count, 2, 8);
    byte[] key = new byte[24];
    System.arraycopy(k, 0, key, 0, keyLength);
    if (keyLength == 16)
      System.arraycopy(k, 0, key, 16, 8);
    return run(decrypt, new BlockCipher.DesEde(), key, new IvParameterSpec(iv), data);
  }

  /** An empty password has two forms: programs do not agree about it */
  private static byte[] decrypt(byte[] algorithm, char[] password, byte[] data)
    throws IOException, GeneralSecurityException
  {
    if (password.length == 0)
      try
        {
          return decryptOnce(algorithm, password, data);
        }
      catch (GeneralSecurityException e)
        {
          password = new char[1];
        }
    return decryptOnce(algorithm, password, data);
  }

  private static byte[] decryptOnce(byte[] algorithm, char[] password, byte[] data)
    throws IOException, GeneralSecurityException
  {
    Der id = new Der(algorithm).sequence();
    String oid = id.oid();
    Der p = id.sequence();
    if (oid.startsWith(PBE))
      {
        byte[] salt = p.octets();
        int count = p.integer().intValue();
        switch (oid.charAt(oid.length() - 1))
          {
          case '3':
            return tripleDes(true, password, salt, count, 24, data);
          case '4':
            return tripleDes(true, password, salt, count, 16, data);
          case '5':
          case '6':
            int n = oid.endsWith("5") ? 16 : 5;
            return run(true, new BlockCipher.Rc2(), PbeCipher.pkcs12("SHA1", password, salt, count, 1, n),
                       new RC2ParameterSpec(8 * n, PbeCipher.pkcs12("SHA1", password, salt, count, 2, 8)), data);
          }
      }
    if (! oid.equals("1.2.840.113549.1.5.13"))
      throw new NoSuchAlgorithmException("Unknown encryption " + KeyInfo.name(oid));
    // PBES2 of PKCS #5, version 2
    Der kdf = p.sequence();
    String derivation = kdf.oid();
    if (! derivation.equals("1.2.840.113549.1.5.12"))
      throw new NoSuchAlgorithmException("Unknown key derivation " + derivation);
    kdf = kdf.sequence();
    byte[] salt = kdf.octets();
    int count = kdf.integer().intValue();
    if (kdf.peek() == Der.INTEGER)
      kdf.integer();
    String prf = kdf.more() ? kdf.sequence().oid() : "1.2.840.113549.2.7";
    int which = prf.startsWith("1.2.840.113549.2.") ? Integer.parseInt(prf.substring(17)) - 7 : -1;
    if (which < 0 || which > 4)
      throw new NoSuchAlgorithmException("Unknown digest " + prf);
    String hash = new String[] { "SHA1", "SHA224", "SHA256", "SHA384", "SHA512" }[which];
    Der cipher = p.sequence();
    String name = cipher.oid();
    BlockCipher c = null;
    int length = 0;
    if (name.equals("1.2.840.113549.3.7"))
      {
        c = new BlockCipher.DesEde();
        length = 24;
      }
    else if (name.startsWith("2.16.840.1.101.3.4.1."))
      {
        int n = Integer.parseInt(name.substring(21));
        length = n == 2 ? 16 : n == 22 ? 24 : n == 42 ? 32 : 0;
        c = new BlockCipher.Aes();
      }
    if (length == 0)
      throw new NoSuchAlgorithmException("Unknown encryption " + name);
    byte[] b = password.length == 1 && password[0] == 0 ? new byte[0] : new String(password).getBytes("UTF-8");
    return run(true, c, Hmac.derive(hash, b, salt, count, length), new IvParameterSpec(cipher.octets()), data);
  }

  // (this way no table of characters has to be read)
  private static String unicode(byte[] b)
  {
    char[] c = new char[b.length / 2];
    for (int i = 0; i < c.length; i++)
      c[i] = (char) (b[2 * i] << 8 | b[2 * i + 1] & 255);
    return new String(c);
  }

  private static byte[] unicode(String s)
  {
    byte[] b = new byte[2 * s.length()];
    for (int i = 0; i < s.length(); i++)
      {
        b[2 * i] = (byte) (s.charAt(i) >> 8);
        b[2 * i + 1] = (byte) s.charAt(i);
      }
    return b;
  }

  private static byte[] salt()
  {
    byte[] b = new byte[20];
    new SecureRandom().nextBytes(b);
    return b;
  }

  /** Returns the algorithm with its parameters, and the data */
  private static byte[][] encrypt(char[] password, byte[] data) throws GeneralSecurityException
  {
    byte[] salt = salt();
    return new byte[][] {
      Der.sequence(Der.oid(PBE + 3), Der.sequence(Der.octets(salt), Der.integer(COUNT))),
      tripleDes(false, password, salt, COUNT, 24, data) };
  }

  private static byte[] mac(String hash, char[] password, byte[] salt, int count, byte[] data)
  {
    Digest digest = Digest.of(hash);
    int n = digest.engineGetDigestLength();
    return new Hmac(digest, PbeCipher.pkcs12(hash, password, salt, count, 3, n)).of(data);
  }

  // --- keys ---

  void protect(Entry entry, Key key, char[] password) throws KeyStoreException
  {
    if (! (key instanceof PrivateKey) || ! "PKCS#8".equals(key.getFormat()) || key.getEncoded() == null)
      throw new KeyStoreException("Only private keys can be stored in PKCS12");
    try
      {
        byte[][] e = encrypt(password == null ? new char[0] : password, key.getEncoded());
        entry.key = Der.sequence(e[0], Der.octets(e[1]));
      }
    catch (GeneralSecurityException e)
      {
        throw new KeyStoreException("Key protection failed: " + e);
      }
  }

  Key recover(Entry entry, char[] password) throws UnrecoverableKeyException
  {
    try
      {
        Der d = new Der(entry.key).sequence();
        if (d.peek() == Der.INTEGER)
          return toKey(entry.key);
        byte[] algorithm = d.raw();
        return toKey(decrypt(algorithm, password == null ? new char[0] : password, d.octets()));
      }
    catch (UnrecoverableKeyException e)
      {
        throw e;
      }
    catch (GeneralSecurityException e)
      {
        throw new UnrecoverableKeyException("Get Key failed: " + e.getMessage());
      }
    catch (IOException e)
      {
        throw new UnrecoverableKeyException("Get Key failed: " + e.getMessage());
      }
  }

  // --- reading ---

  /** Issuer (0) and subject (1), as a string to compare */
  private static String[] names(byte[] certificate) throws IOException
  {
    Der d = new Der(certificate).sequence().sequence();
    if (d.peek() == Der.CONTEXT)
      d.skip();
    d.skip();
    d.skip();
    String issuer = new String(d.raw(), "ISO-8859-1");
    d.skip();
    return new String[] { issuer, new String(d.raw(), "ISO-8859-1") };
  }

  private static final class Bag
  {
    byte[] key;
    byte[] certificate;
    String name;
    String id;
    boolean trusted;
  }

  public void engineLoad(InputStream stream, char[] password)
    throws IOException, NoSuchAlgorithmException, CertificateException
  {
    entries = new LinkedHashMap();
    if (stream == null)
      return;
    Der file = new Der(all(stream)).sequence();
    if (file.integer().intValue() != 3)
      throw new IOException("PKCS12 keystore not in version 3 format");
    Der d = file.sequence();
    if (! d.oid().equals(DATA))
      throw new IOException("public key protected PKCS12 not supported");
    byte[] safes = d.in(Der.CONTEXT).octets();
    try
      {
        if (password != null && file.more())
          {
            Der m = file.sequence();
            Der info = m.sequence();
            String hash = hash(info.sequence().oid());
            byte[] mac = info.octets();
            byte[] salt = m.octets();
            int count = m.more() ? m.integer().intValue() : 1;
            if (! Arrays.equals(mac, mac(hash, password, salt, count, safes))
                && (password.length > 0 || ! Arrays.equals(mac, mac(hash, new char[1], salt, count, safes))))
              throw new UnrecoverableKeyException("Failed PKCS12 integrity checking");
          }
        List bags = new ArrayList();
        d = new Der(safes).sequence();
        while (d.more())
          {
            Der safe = d.sequence();
            String type = safe.oid();
            if (type.equals(DATA))
              bags(new Der(safe.in(Der.CONTEXT).octets()).sequence(), bags);
            else if (! type.equals(ENCRYPTED))
              throw new IOException("public key protected PKCS12 not supported");
            else if (password != null)
              {
                Der e = safe.in(Der.CONTEXT).sequence();
                e.integer();
                e = e.sequence();
                e.oid();
                byte[] algorithm = e.raw();
                bags(new Der(decrypt(algorithm, password, e.octets(0x80))).sequence(), bags);
              }
          }
        sort(bags);
      }
    catch (NoSuchAlgorithmException e)
      {
        throw e;
      }
    catch (GeneralSecurityException e)
      {
        IOException x = new IOException("keystore password was incorrect");
        x.initCause(e);
        throw x;
      }
  }

  private static void bags(Der d, List bags) throws IOException
  {
    while (d.more())
      {
        Der b = d.sequence();
        String type = b.oid();
        Der value = b.in(Der.CONTEXT);
        Bag bag = new Bag();
        if (type.equals(BAG + 6))
          {
            bags(value.sequence(), bags);
            continue;
          }
        if (type.equals(BAG + 1) || type.equals(BAG + 2))
          bag.key = value.raw();
        else if (type.equals(BAG + 3))
          {
            value = value.sequence();
            if (! value.oid().equals(X509))
              continue;
            bag.certificate = value.in(Der.CONTEXT).octets();
          }
        else
          // lists of revoked certificates and secret keys
          continue;
        Der attributes = b.more() ? b.in(Der.SET) : null;
        while (attributes != null && attributes.more())
          {
            Der a = attributes.sequence();
            String name = a.oid();
            Der v = a.in(Der.SET);
            if (name.equals(NAME) && v.more())
              bag.name = unicode(v.bytes(Der.BMP));
            else if (name.equals(KEY_ID) && v.more())
              bag.id = new String(v.octets(), "ISO-8859-1");
            else if (name.equals(TRUSTED))
              bag.trusted = true;
          }
        bags.add(bag);
      }
  }

  /** Finds the certificates of each key */
  private void sort(List bags) throws IOException
  {
    Map subjects = new HashMap();
    for (Iterator i = bags.iterator(); i.hasNext();)
      {
        Bag b = (Bag) i.next();
        if (b.certificate != null && ! b.trusted)
          {
            String[] n = names(b.certificate);
            if (! subjects.containsKey(n[1]))
              subjects.put(n[1], b);
          }
      }
    int count = 0;
    for (Iterator i = bags.iterator(); i.hasNext();)
      {
        Bag b = (Bag) i.next();
        if (b.key == null && ! b.trusted)
          continue;
        Entry e = new Entry();
        e.key = b.key;
        if (b.trusted)
          e.chain = new Encoded[] { new Encoded("X.509", b.certificate) };
        else
          {
            Bag first = null;
            for (Iterator k = bags.iterator(); first == null && k.hasNext();)
              {
                Bag c = (Bag) k.next();
                if (c.certificate != null && b.id != null && b.id.equals(c.id))
                  first = c;
              }
            e.chain = chain(first, subjects);
            if (b.id != null && b.id.startsWith("Time "))
              try
                {
                  e.date = new Date(Long.parseLong(b.id.substring(5)));
                }
              catch (NumberFormatException x)
                {
                  // the time of now
                }
          }
        String alias = b.name;
        if (alias == null)
          alias = String.valueOf(++count);
        entries.put(name(alias), e);
      }
  }

  private static Encoded[] chain(Bag first, Map subjects) throws IOException
  {
    List list = new ArrayList();
    Set seen = new HashSet();
    while (first != null && seen.add(first))
      {
        list.add(new Encoded("X.509", first.certificate));
        String[] n = names(first.certificate);
        first = n[0].equals(n[1]) ? null : (Bag) subjects.get(n[0]);
      }
    return (Encoded[]) list.toArray(new Encoded[list.size()]);
  }

  // --- writing ---

  private static byte[] attribute(String oid, byte[] value)
  {
    return Der.sequence(Der.oid(oid), Der.make(Der.SET, value));
  }

  private static byte[] bag(int type, byte[] value, String name, String id, boolean trusted) throws IOException
  {
    byte[] nothing = new byte[0];
    byte[] attributes = Der.join(new byte[][] {
      name == null ? nothing : attribute(NAME, Der.make(Der.BMP, unicode(name))),
      id == null ? nothing : attribute(KEY_ID, Der.octets(id.getBytes("ISO-8859-1"))),
      trusted ? attribute(TRUSTED, Der.oid("2.5.29.37.0")) : nothing });
    return Der.sequence(Der.oid(BAG + type), Der.make(Der.CONTEXT, value),
                        attributes.length == 0 ? nothing : Der.make(Der.SET, attributes));
  }

  private static byte[] certificate(byte[] data, String name, String id, boolean trusted) throws IOException
  {
    return bag(3, Der.sequence(Der.oid(X509), Der.make(Der.CONTEXT, Der.octets(data))), name, id, trusted);
  }

  private static byte[] data(byte[] content)
  {
    return Der.sequence(Der.oid(DATA), Der.make(Der.CONTEXT, Der.octets(content)));
  }

  private static byte[] join(List parts)
  {
    return Der.sequence((byte[][]) parts.toArray(new byte[parts.size()][]));
  }

  public void engineStore(OutputStream stream, char[] password)
    throws IOException, NoSuchAlgorithmException, CertificateException
  {
    if (password == null)
      throw new IllegalArgumentException("password can't be null");
    List keys = new ArrayList();
    List certificates = new ArrayList();
    Set written = new HashSet();
    int number = 0;
    for (Iterator i = entries.entrySet().iterator(); i.hasNext();)
      {
        Map.Entry m = (Map.Entry) i.next();
        String alias = (String) m.getKey();
        Entry e = (Entry) m.getValue();
        if (e.key == null)
          {
            certificates.add(certificate(e.chain[0].data, alias, null, true));
            continue;
          }
        // This also tells which certificate belongs to the key
        String id = "Time " + e.date.getTime();
        while (! written.add(id))
          id = "Time " + (e.date.getTime() + ++number);
        Der d = new Der(e.key).sequence();
        keys.add(bag(d.peek() == Der.INTEGER ? 1 : 2, e.key, alias, id, false));
        for (int c = 0; c < e.chain.length; c++)
          if (c == 0)
            certificates.add(certificate(e.chain[c].data, alias, id, false));
          else if (written.add(new String(e.chain[c].data, "ISO-8859-1")))
            certificates.add(certificate(e.chain[c].data, null, null, false));
      }
    byte[] safes;
    try
      {
        List parts = new ArrayList();
        if (! keys.isEmpty())
          parts.add(data(join(keys)));
        if (! certificates.isEmpty())
          {
            byte[][] e = encrypt(password, join(certificates));
            parts.add(Der.sequence(Der.oid(ENCRYPTED), Der.make(Der.CONTEXT, Der.sequence(Der.integer(0),
              Der.sequence(Der.oid(DATA), e[0], Der.make(0x80, e[1]))))));
          }
        safes = join(parts);
      }
    catch (GeneralSecurityException e)
      {
        throw new IOException(e.toString());
      }
    byte[] salt = salt();
    byte[] mac = mac("SHA1", password, salt, COUNT, safes);
    stream.write(Der.sequence(Der.integer(3), data(safes), Der.sequence(
      Der.sequence(Der.sequence(Der.oid("1.3.14.3.2.26"), Der.nothing()), Der.octets(mac)), Der.octets(salt),
      Der.integer(COUNT))));
    stream.flush();
  }
}
