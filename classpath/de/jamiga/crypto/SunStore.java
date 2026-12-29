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

import com.sun.crypto.provider.SealedObjectForKeyProtector;
import java.io.ByteArrayInputStream;
import java.io.ByteArrayOutputStream;
import java.io.DataInputStream;
import java.io.DataOutputStream;
import java.io.IOException;
import java.io.InputStream;
import java.io.ObjectInputStream;
import java.io.ObjectOutputStream;
import java.io.OutputStream;
import java.security.GeneralSecurityException;
import java.security.Key;
import java.security.KeyStoreException;
import java.security.NoSuchAlgorithmException;
import java.security.PrivateKey;
import java.security.UnrecoverableKeyException;
import java.security.cert.CertificateException;
import java.util.Arrays;
import java.util.Date;
import java.util.Iterator;
import java.util.LinkedHashMap;
import java.util.Map;
import javax.crypto.Cipher;
import javax.crypto.SecretKey;
import javax.crypto.spec.PBEParameterSpec;
import javax.crypto.spec.SecretKeySpec;

/** The keystores of Sun: JKS, and JCEKS with better protection and secret keys */
public abstract class SunStore extends Store
{
  static final int JKS = 0xfeedfeed;
  static final int JCEKS = 0xcececece;
  private static final String JKS_KEY = "1.3.6.1.4.1.42.2.17.1.1";
  private static final String JCEKS_KEY = "1.3.6.1.4.1.42.2.19.1";
  /** How often a password is mixed: the JDK takes 200000 now, too many for an Amiga */
  private static final int COUNT = 1024;

  private final int magic;
  /** Does the work if the file was one of PKCS #12 */
  private Pkcs12 other;

  SunStore(int magic)
  {
    this.magic = magic;
  }

  // --- file ---

  private static byte[] bytes(char[] password)
  {
    byte[] b = new byte[2 * password.length];
    for (int i = 0; i < password.length; i++)
      {
        b[2 * i] = (byte) (password[i] >> 8);
        b[2 * i + 1] = (byte) password[i];
      }
    return b;
  }

  private static byte[] check(char[] password, byte[] data, int length)
  {
    Digest sha = new Digest.SHA1();
    byte[] b = bytes(password);
    sha.engineUpdate(b, 0, b.length);
    b = "Mighty Aphrodite".getBytes();
    sha.engineUpdate(b, 0, b.length);
    sha.engineUpdate(data, 0, length);
    return sha.engineDigest();
  }

  public void engineLoad(InputStream stream, char[] password)
    throws IOException, NoSuchAlgorithmException, CertificateException
  {
    entries = new LinkedHashMap();
    other = null;
    if (stream == null)
      return;
    byte[] data = all(stream);
    if (data.length > 0 && data[0] == Der.SEQUENCE)
      {
        other = new Pkcs12();
        other.engineLoad(new ByteArrayInputStream(data), password);
        entries = other.entries;
        return;
      }
    ByteArrayInputStream b = new ByteArrayInputStream(data);
    DataInputStream in = new DataInputStream(b);
    int m = in.readInt();
    int version = in.readInt();
    if (m != JKS && m != JCEKS || version != 1 && version != 2)
      throw new IOException("Invalid keystore format");
    for (int n = in.readInt(); n > 0; n--)
      {
        int tag = in.readInt();
        String alias = in.readUTF();
        Entry e = new Entry();
        e.date = new Date(in.readLong());
        switch (tag)
          {
          case 1:
            e.key = part(in);
            e.chain = new Encoded[in.readInt()];
            for (int i = 0; i < e.chain.length; i++)
              e.chain[i] = certificate(in, version);
            break;
          case 2:
            e.chain = new Encoded[] { certificate(in, version) };
            break;
          case 3:
            try
              {
                e.secret = new ObjectInputStream(b).readObject();
              }
            catch (ClassNotFoundException x)
              {
                throw new IOException(x.toString());
              }
            break;
          default:
            throw new IOException("Unrecognized keystore entry");
          }
        entries.put(name(alias), e);
      }
    int end = data.length - b.available();
    byte[] check = new byte[20];
    in.readFully(check);
    if (password != null && ! Arrays.equals(check, check(password, data, end)))
      {
        IOException x = new IOException("Keystore was tampered with, or password was incorrect");
        x.initCause(new UnrecoverableKeyException("Password verification failed"));
        throw x;
      }
  }

  private static byte[] part(DataInputStream in) throws IOException
  {
    int n = in.readInt();
    if (n < 0 || n > in.available())
      throw new java.io.EOFException();
    byte[] b = new byte[n];
    in.readFully(b);
    return b;
  }

  private static Encoded certificate(DataInputStream in, int version) throws IOException
  {
    String type = version == 1 ? "X.509" : in.readUTF();
    return new Encoded(type, part(in));
  }

  public void engineStore(OutputStream stream, char[] password)
    throws IOException, NoSuchAlgorithmException, CertificateException
  {
    if (password == null)
      throw new IllegalArgumentException("password can't be null");
    if (other != null)
      {
        other.entries = entries;
        other.engineStore(stream, password);
        return;
      }
    ByteArrayOutputStream b = new ByteArrayOutputStream();
    DataOutputStream out = new DataOutputStream(b);
    out.writeInt(magic);
    out.writeInt(2);
    out.writeInt(entries.size());
    for (Iterator i = entries.entrySet().iterator(); i.hasNext();)
      {
        Map.Entry m = (Map.Entry) i.next();
        Entry e = (Entry) m.getValue();
        out.writeInt(e.key != null ? 1 : e.secret != null ? 3 : 2);
        out.writeUTF((String) m.getKey());
        out.writeLong(e.date.getTime());
        if (e.secret != null)
          {
            ObjectOutputStream o = new ObjectOutputStream(b);
            o.writeObject(e.secret);
            o.flush();
            continue;
          }
        if (e.key != null)
          {
            out.writeInt(e.key.length);
            out.write(e.key);
            out.writeInt(e.chain.length);
          }
        for (int c = 0; c < e.chain.length; c++)
          {
            out.writeUTF(e.chain[c].type);
            out.writeInt(e.chain[c].data.length);
            out.write(e.chain[c].data);
          }
      }
    byte[] data = b.toByteArray();
    stream.write(data);
    stream.write(check(password, data, data.length));
    stream.flush();
  }

  // --- keys ---

  void protect(Entry entry, Key key, char[] password) throws KeyStoreException
  {
    if (other != null)
      {
        other.protect(entry, key, password);
        return;
      }
    if (password == null)
      throw new KeyStoreException("Key cannot be stored without a password");
    if (key instanceof PrivateKey)
      {
        byte[] plain = key.getEncoded();
        if (plain == null || ! "PKCS#8".equalsIgnoreCase(key.getFormat()))
          throw new KeyStoreException("Private key is not encoded as PKCS#8");
        entry.key = magic == JKS ? seal(plain, bytes(password)) : encrypt(plain, password);
      }
    else if (key instanceof SecretKey && magic == JCEKS)
      try
        {
          entry.secret = new SealedObjectForKeyProtector(new SecretKeySpec(key.getEncoded(), key.getAlgorithm()),
                                                         cipher(Cipher.ENCRYPT_MODE, password, salt(8), COUNT));
        }
      catch (IOException e)
        {
          throw new KeyStoreException(e.toString());
        }
      catch (GeneralSecurityException e)
        {
          throw new KeyStoreException(e.toString());
        }
    else
      throw new KeyStoreException(magic == JKS ? "Cannot store non-PrivateKeys" : "Cannot store this key");
  }

  Key recover(Entry e, char[] password) throws UnrecoverableKeyException, NoSuchAlgorithmException
  {
    if (other != null)
      return other.recover(e, password);
    if (password == null)
      throw new UnrecoverableKeyException("Password must not be null");
    try
      {
        if (e.secret != null)
          {
            SealedObjectForKeyProtector s = (SealedObjectForKeyProtector) e.secret;
            Der d = new Der(s.params()).sequence();
            return s.open(cipher(Cipher.DECRYPT_MODE, password, d.octets(), d.integer().intValue()));
          }
        Der d = new Der(e.key).sequence();
        Der id = d.sequence();
        String oid = id.oid();
        byte[] data = d.octets();
        if (oid.equals(JKS_KEY))
          return toKey(open(data, bytes(password)));
        if (! oid.equals(JCEKS_KEY))
          throw new UnrecoverableKeyException("Unsupported key protection algorithm");
        d = id.sequence();
        return toKey(cipher(Cipher.DECRYPT_MODE, password, d.octets(), d.integer().intValue()).doFinal(data));
      }
    catch (UnrecoverableKeyException x)
      {
        throw x;
      }
    catch (GeneralSecurityException x)
      {
        throw new UnrecoverableKeyException(x.getMessage());
      }
    catch (IOException x)
      {
        throw new UnrecoverableKeyException(x.getMessage());
      }
    catch (ClassNotFoundException x)
      {
        throw new UnrecoverableKeyException(x.toString());
      }
  }

  private static byte[] salt(int length)
  {
    byte[] b = new byte[length];
    new java.security.SecureRandom().nextBytes(b);
    return b;
  }

  /** Mixes with SHA-1 of the password and what came out before */
  private static void mix(byte[] data, byte[] password, byte[] salt, byte[] to, int at)
  {
    Digest sha = new Digest.SHA1();
    byte[] h = salt;
    for (int i = 0; i < data.length; i++)
      {
        if (i % 20 == 0)
          {
            sha.engineUpdate(password, 0, password.length);
            h = sha.of(h);
          }
        to[at + i] = (byte) (data[i] ^ h[i % 20]);
      }
  }

  private static byte[] seal(byte[] plain, byte[] password)
  {
    byte[] salt = salt(20);
    byte[] all = new byte[40 + plain.length];
    System.arraycopy(salt, 0, all, 0, 20);
    mix(plain, password, salt, all, 20);
    Digest sha = new Digest.SHA1();
    sha.engineUpdate(password, 0, password.length);
    System.arraycopy(sha.of(plain), 0, all, 20 + plain.length, 20);
    return KeyInfo.encode(JKS_KEY, Der.nothing(), all);
  }

  private static byte[] open(byte[] all, byte[] password) throws UnrecoverableKeyException
  {
    int n = all.length - 40;
    if (n < 0)
      throw new UnrecoverableKeyException("Cannot recover key");
    byte[] salt = new byte[20];
    byte[] data = new byte[n];
    byte[] check = new byte[20];
    System.arraycopy(all, 0, salt, 0, 20);
    System.arraycopy(all, 20, data, 0, n);
    System.arraycopy(all, 20 + n, check, 0, 20);
    mix(data, password, salt, data, 0);
    Digest sha = new Digest.SHA1();
    sha.engineUpdate(password, 0, password.length);
    if (! Arrays.equals(check, sha.of(data)))
      throw new UnrecoverableKeyException("Cannot recover key");
    return data;
  }

  private static Cipher cipher(int mode, char[] password, byte[] salt, int count) throws GeneralSecurityException
  {
    Cipher c = Cipher.getInstance("PBEWithMD5AndTripleDES");
    c.init(mode, javax.crypto.SecretKeyFactory.getInstance("PBEWithMD5AndTripleDES")
           .generateSecret(new javax.crypto.spec.PBEKeySpec(password)), new PBEParameterSpec(salt, count));
    return c;
  }

  private static byte[] encrypt(byte[] plain, char[] password) throws KeyStoreException
  {
    try
      {
        byte[] salt = salt(8);
        return KeyInfo.encode(JCEKS_KEY, Der.sequence(Der.octets(salt), Der.integer(COUNT)),
                              cipher(Cipher.ENCRYPT_MODE, password, salt, COUNT).doFinal(plain));
      }
    catch (GeneralSecurityException e)
      {
        throw new KeyStoreException(e.toString());
      }
  }

  public static final class Jks extends SunStore
  {
    public Jks()
    {
      super(JKS);
    }
  }

  public static final class Jceks extends SunStore
  {
    public Jceks()
    {
      super(JCEKS);
    }
  }
}
