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

import java.security.AlgorithmParameters;
import java.security.InvalidAlgorithmParameterException;
import java.security.InvalidKeyException;
import java.security.Key;
import java.security.NoSuchAlgorithmException;
import java.security.SecureRandom;
import java.security.spec.AlgorithmParameterSpec;
import java.security.spec.InvalidParameterSpecException;
import javax.crypto.Cipher;
import javax.crypto.NoSuchPaddingException;
import javax.crypto.spec.PBEParameterSpec;

/** Ciphers with a password, always CBC with PKCS5Padding */
public abstract class PbeCipher extends BlockCipher
{
  private final String scheme;
  private byte[] salt;
  private int count;

  PbeCipher(int algorithm, String scheme)
  {
    super(algorithm, scheme);
    this.scheme = scheme;
    try
      {
        super.engineSetMode("CBC");
      }
    catch (NoSuchAlgorithmException e)
      {
        throw new InternalError();
      }
  }

  /** The key, then the IV */
  abstract byte[] derive(Key key, byte[] salt, int count) throws InvalidKeyException;

  /** Bytes of the key */
  abstract int keyLength();

  protected void engineSetMode(String mode) throws NoSuchAlgorithmException
  {
    if (! mode.equalsIgnoreCase("CBC"))
      throw new NoSuchAlgorithmException("Invalid cipher mode: " + mode);
  }

  protected void engineSetPadding(String padding) throws NoSuchPaddingException
  {
    if (! padding.equalsIgnoreCase("PKCS5Padding"))
      throw new NoSuchPaddingException("Invalid padding scheme: " + padding);
  }

  protected void engineInit(int opmode, Key key, AlgorithmParameters params, SecureRandom random)
    throws InvalidKeyException, InvalidAlgorithmParameterException
  {
    AlgorithmParameterSpec spec = null;
    if (params != null)
      try
        {
          spec = params.getParameterSpec(PBEParameterSpec.class);
        }
      catch (InvalidParameterSpecException e)
        {
          throw new InvalidAlgorithmParameterException("Wrong parameter type: PBE expected");
        }
    engineInit(opmode, key, spec, random);
  }

  protected void engineInit(int opmode, Key key, AlgorithmParameterSpec params, SecureRandom random)
    throws InvalidKeyException, InvalidAlgorithmParameterException
  {
    boolean back = opmode == Cipher.DECRYPT_MODE || opmode == Cipher.UNWRAP_MODE;
    if (params == null)
      {
        if (back)
          throw new InvalidAlgorithmParameterException("Parameters missing");
        salt = new byte[8];
        (random == null ? new SecureRandom() : random).nextBytes(salt);
        count = 1024;
      }
    else if (params instanceof PBEParameterSpec)
      {
        PBEParameterSpec p = (PBEParameterSpec) params;
        salt = p.getSalt() == null ? null : (byte[]) p.getSalt().clone();
        count = p.getIterationCount();
        if (salt == null || salt.length != 8 && this instanceof Md5Des || salt.length < 8)
          throw new InvalidAlgorithmParameterException("Salt must be 8 bytes long");
        if (count <= 0)
          throw new InvalidAlgorithmParameterException("IterationCount must be a positive number");
      }
    else
      throw new InvalidAlgorithmParameterException("Wrong parameter type: PBE expected");
    if (key == null)
      throw new InvalidKeyException("Null key");
    byte[] both = derive(key, salt, count);
    byte[] k = new byte[keyLength()];
    byte[] iv = new byte[8];
    System.arraycopy(both, 0, k, 0, k.length);
    System.arraycopy(both, k.length, iv, 0, 8);
    init(back, k, iv);
    java.util.Arrays.fill(both, (byte) 0);
    java.util.Arrays.fill(k, (byte) 0);
  }

  protected AlgorithmParameters engineGetParameters()
  {
    try
      {
        AlgorithmParameters p = AlgorithmParameters.getInstance(scheme);
        if (salt == null)
          {
            salt = new byte[8];
            new SecureRandom().nextBytes(salt);
            count = 1024;
          }
        p.init(new PBEParameterSpec(salt, count));
        return p;
      }
    catch (NoSuchAlgorithmException e)
      {
        throw new RuntimeException(e.toString());
      }
    catch (InvalidParameterSpecException e)
      {
        throw new RuntimeException(e.toString());
      }
  }

  // --- passwords to keys ---

  private static byte[] bytes(Key key) throws InvalidKeyException
  {
    byte[] b = key.getEncoded();
    if (b == null || ! key.getAlgorithm().regionMatches(true, 0, "PBE", 0, 3))
      throw new InvalidKeyException("Missing password");
    return b;
  }

  static char[] password(Key key) throws InvalidKeyException
  {
    byte[] b = bytes(key);
    char[] c = new char[b.length];
    for (int i = 0; i < c.length; i++)
      c[i] = (char) (b[i] & 255);
    return c;
  }

  /** The way of PKCS #12. id: 1 key, 2 IV, 3 key for a MAC */
  static byte[] pkcs12(String hash, char[] password, byte[] salt, int count, int id, int length)
  {
    Digest digest = Digest.of(hash);
    int v = digest.blockSize();
    int n = password.length == 1 && password[0] == 0 ? 0 : 2 * password.length + 2;
    int saltLength = (salt.length + v - 1) / v * v;
    byte[] data = new byte[saltLength + (n + v - 1) / v * v];
    for (int i = 0; i < saltLength; i++)
      data[i] = salt[i % salt.length];
    for (int i = saltLength; i < data.length; i++)
      {
        int at = (i - saltLength) % n;
        int c = at >> 1 < password.length ? password[at >> 1] : 0;
        data[i] = (byte) ((at & 1) == 0 ? c >> 8 : c);
      }
    byte[] result = new byte[length];
    byte[] d = new byte[v];
    java.util.Arrays.fill(d, (byte) id);
    byte[] nothing = new byte[0];
    for (int at = 0;;)
      {
        digest.engineUpdate(d, 0, v);
        byte[] a = digest.of(data);
        if (a.length <= 32)
          Native.repeat(digest.algorithm(), a, nothing, count - 1);
        else
          for (int i = 1; i < count; i++)
            a = digest.of(a);
        int some = Math.min(a.length, length - at);
        System.arraycopy(a, 0, result, at, some);
        at += some;
        if (at == length)
          return result;
        for (int block = 0; block < data.length; block += v)
          {
            int carry = 1;
            for (int i = v - 1; i >= 0; i--)
              {
                carry += (data[block + i] & 255) + (a[i % a.length] & 255);
                data[block + i] = (byte) carry;
                carry >>= 8;
              }
          }
      }
  }

  /** PKCS #5, version 1.5 */
  public static class Md5Des extends PbeCipher
  {
    public Md5Des()
    {
      this(Native.DES, "PBEWithMD5AndDES");
    }

    Md5Des(int algorithm, String scheme)
    {
      super(algorithm, scheme);
    }

    int keyLength()
    {
      return 8;
    }

    byte[] derive(Key key, byte[] salt, int count) throws InvalidKeyException
    {
      byte[] password = bytes(key);
      Digest md5 = new Digest.MD5();
      md5.engineUpdate(password, 0, password.length);
      byte[] result = md5.of(salt);
      Native.repeat(Native.MD5, result, new byte[0], count - 1);
      return result;
    }
  }

  /** Sun's own, with which keystores of the type JCEKS protect their keys */
  public static final class Md5DesEde extends Md5Des
  {
    public Md5DesEde()
    {
      super(Native.DESEDE, "PBEWithMD5AndTripleDES");
    }

    int keyLength()
    {
      return 24;
    }

    byte[] derive(Key key, byte[] salt, int count) throws InvalidKeyException
    {
      byte[] password = bytes(key);
      salt = (byte[]) salt.clone();
      boolean same = true;
      for (int i = 0; i < 4; i++)
        same &= salt[i] == salt[i + 4];
      if (same)
        // Turn the first half round, or the key would be three times the same
        for (int i = 0; i < 2; i++)
          {
            byte b = salt[i];
            salt[i] = salt[3 - i];
            salt[3 - i] = b;
          }
      byte[] result = new byte[32];
      Digest md5 = new Digest.MD5();
      for (int half = 0; half < 2; half++)
        {
          md5.engineUpdate(salt, 4 * half, 4);
          byte[] h = md5.of(password);
          if (password.length <= 39)
            Native.repeat(Native.MD5, h, password, count - 1);
          else
            for (int i = 1; i < count; i++)
              {
                md5.engineUpdate(h, 0, 16);
                h = md5.of(password);
              }
          System.arraycopy(h, 0, result, 16 * half, 16);
        }
      return result;
    }
  }

  private abstract static class Sha1 extends PbeCipher
  {
    Sha1(int algorithm, String scheme)
    {
      super(algorithm, scheme);
    }

    byte[] derive(Key key, byte[] salt, int count) throws InvalidKeyException
    {
      char[] password = password(key);
      int n = keyLength();
      byte[] result = new byte[n + 8];
      System.arraycopy(pkcs12("SHA1", password, salt, count, 1, n), 0, result, 0, n);
      System.arraycopy(pkcs12("SHA1", password, salt, count, 2, 8), 0, result, n, 8);
      return result;
    }
  }

  public static final class Sha1DesEde extends Sha1
  {
    public Sha1DesEde()
    {
      super(Native.DESEDE, "PBEWithSHA1AndDESede");
    }

    int keyLength()
    {
      return 24;
    }
  }

  public static final class Sha1Rc2 extends Sha1
  {
    public Sha1Rc2()
    {
      super(Native.RC2, "PBEWithSHA1AndRC2_40");
    }

    int keyLength()
    {
      return 5;
    }
  }
}
