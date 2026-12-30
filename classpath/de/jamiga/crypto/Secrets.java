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

import java.security.InvalidAlgorithmParameterException;
import java.security.InvalidKeyException;
import java.security.InvalidParameterException;
import java.security.SecureRandom;
import java.security.spec.AlgorithmParameterSpec;
import java.security.spec.InvalidKeySpecException;
import java.security.spec.KeySpec;
import javax.crypto.KeyGeneratorSpi;
import javax.crypto.SecretKey;
import javax.crypto.SecretKeyFactorySpi;
import javax.crypto.spec.DESKeySpec;
import javax.crypto.spec.DESedeKeySpec;
import javax.crypto.spec.PBEKeySpec;
import javax.crypto.spec.RC2ParameterSpec;
import javax.crypto.spec.SecretKeySpec;

/** Random keys for ciphers, and keys from passwords and other data */
public abstract class Secrets extends KeyGeneratorSpi
{
  final String name;
  /** Bits of the key to make */
  int size;
  private SecureRandom random;

  Secrets(String name, int size)
  {
    this.name = name;
    this.size = size;
  }

  /** The same number of ones in each byte: odd */
  static void parity(byte[] key)
  {
    for (int i = 0; i < key.length; i++)
      {
        int b = key[i] & 254;
        int n = b ^ b >> 4;
        n ^= n >> 2;
        n ^= n >> 1;
        key[i] = (byte) (b | ~n & 1);
      }
  }

  protected void engineInit(SecureRandom random)
  {
    this.random = random;
  }

  protected void engineInit(AlgorithmParameterSpec params, SecureRandom random)
    throws InvalidAlgorithmParameterException
  {
    if (name.equals("RC2") && params instanceof RC2ParameterSpec)
      engineInit(((RC2ParameterSpec) params).getEffectiveKeyBits(), random);
    else
      throw new InvalidAlgorithmParameterException(name + " key generation does not take any parameters");
  }

  protected void engineInit(int bits, SecureRandom random)
  {
    check(bits);
    size = bits;
    this.random = random;
  }

  abstract void check(int bits);

  final byte[] random(int bytes)
  {
    if (random == null)
      random = new SecureRandom();
    byte[] b = new byte[bytes];
    random.nextBytes(b);
    return b;
  }

  protected SecretKey engineGenerateKey()
  {
    return new SecretKeySpec(random(size + 7 >> 3), name);
  }

  public static final class Aes extends Secrets
  {
    public Aes()
    {
      super("AES", 128);
    }

    void check(int bits)
    {
      if (bits != 128 && bits != 192 && bits != 256)
        throw new InvalidParameterException("Wrong keysize: must be equal to 128, 192 or 256");
    }
  }

  public static final class Des extends Secrets
  {
    public Des()
    {
      super("DES", 56);
    }

    void check(int bits)
    {
      if (bits != 56)
        throw new InvalidParameterException("Wrong keysize: must be equal to 56");
    }

    protected SecretKey engineGenerateKey()
    {
      for (;;)
        {
          byte[] k = random(8);
          parity(k);
          try
            {
              if (! DESKeySpec.isWeak(k, 0))
                return new SecretKeySpec(k, name);
            }
          catch (InvalidKeyException e)
            {
              throw new InternalError();
            }
        }
    }
  }

  public static final class DesEde extends Secrets
  {
    public DesEde()
    {
      super("DESede", 168);
    }

    void check(int bits)
    {
      if (bits != 112 && bits != 168)
        throw new InvalidParameterException("Wrong keysize: must be equal to 112 or 168");
    }

    protected SecretKey engineGenerateKey()
    {
      byte[] k = random(24);
      parity(k);
      if (size == 112)
        System.arraycopy(k, 0, k, 16, 8);
      return new SecretKeySpec(k, name);
    }
  }

  public static final class Blowfish extends Secrets
  {
    public Blowfish()
    {
      super("Blowfish", 128);
    }

    void check(int bits)
    {
      if (bits % 8 != 0 || bits < 32 || bits > 448)
        throw new InvalidParameterException("Keysize must be multiple of 8, and can only range from 32 to 448 (inclusive)");
    }
  }

  public static final class Rc2 extends Secrets
  {
    public Rc2()
    {
      super("RC2", 128);
    }

    void check(int bits)
    {
      if (bits < 40 || bits > 1024)
        throw new InvalidParameterException("Key length for RC2 must be between 40 and 1024 bits");
    }
  }

  public static final class Rc4 extends Secrets
  {
    public Rc4()
    {
      super("ARCFOUR", 128);
    }

    void check(int bits)
    {
      if (bits < 40 || bits > 1024)
        throw new InvalidParameterException("Key length for ARCFOUR must be between 40 and 1024 bits");
    }
  }

  private abstract static class Mac extends Secrets
  {
    Mac(String name, int bytes)
    {
      super(name, 8 * bytes);
    }

    void check(int bits)
    {
      if (bits < (name.endsWith("MD5") || name.endsWith("SHA1") ? 1 : 40))
        throw new InvalidParameterException("Key length must be at least 40 bits");
    }
  }

  public static final class HmacMd5 extends Mac
  {
    public HmacMd5()
    {
      super("HmacMD5", 64);
    }
  }

  public static final class HmacSha1 extends Mac
  {
    public HmacSha1()
    {
      super("HmacSHA1", 64);
    }
  }

  public static final class HmacSha224 extends Mac
  {
    public HmacSha224()
    {
      super("HmacSHA224", 28);
    }
  }

  public static final class HmacSha256 extends Mac
  {
    public HmacSha256()
    {
      super("HmacSHA256", 32);
    }
  }

  public static final class HmacSha384 extends Mac
  {
    public HmacSha384()
    {
      super("HmacSHA384", 48);
    }
  }

  public static final class HmacSha512 extends Mac
  {
    public HmacSha512()
    {
      super("HmacSHA512", 64);
    }
  }

  // --- SecretKeyFactory ---

  public static class DesFactory extends SecretKeyFactorySpi
  {
    private final int length;
    private final String name;

    public DesFactory()
    {
      this(8, "DES");
    }

    DesFactory(int length, String name)
    {
      this.length = length;
      this.name = name;
    }

    protected SecretKey engineGenerateSecret(KeySpec spec) throws InvalidKeySpecException
    {
      byte[] k;
      if (length == 8 && spec instanceof DESKeySpec)
        k = ((DESKeySpec) spec).getKey();
      else if (length == 24 && spec instanceof DESedeKeySpec)
        k = ((DESedeKeySpec) spec).getKey();
      else if (spec instanceof SecretKeySpec && ((SecretKeySpec) spec).getEncoded().length == length)
        k = ((SecretKeySpec) spec).getEncoded();
      else
        throw new InvalidKeySpecException("Inappropriate key specification");
      k = (byte[]) k.clone();
      parity(k);
      return new SecretKeySpec(k, name);
    }

    private byte[] bytes(SecretKey key)
    {
      return name.equalsIgnoreCase(key.getAlgorithm()) && "RAW".equalsIgnoreCase(key.getFormat())
        && key.getEncoded().length == length ? key.getEncoded() : null;
    }

    protected KeySpec engineGetKeySpec(SecretKey key, Class type) throws InvalidKeySpecException
    {
      byte[] k = key == null ? null : bytes(key);
      if (k == null)
        throw new InvalidKeySpecException("Inappropriate key format/algorithm");
      try
        {
          if (length == 8 && type.isAssignableFrom(DESKeySpec.class))
            return new DESKeySpec(k);
          if (length == 24 && type.isAssignableFrom(DESedeKeySpec.class))
            return new DESedeKeySpec(k);
        }
      catch (InvalidKeyException e)
        {
          // cannot be
        }
      throw new InvalidKeySpecException("Inappropriate key specification");
    }

    protected SecretKey engineTranslateKey(SecretKey key) throws InvalidKeyException
    {
      byte[] k = key == null ? null : bytes(key);
      if (k == null)
        throw new InvalidKeyException("Inappropriate key format/algorithm");
      return key instanceof SecretKeySpec ? key : new SecretKeySpec(k, name);
    }
  }

  public static final class DesEdeFactory extends DesFactory
  {
    public DesEdeFactory()
    {
      super(24, "DESede");
    }
  }

  /** The key is the password; the cipher does the rest */
  public abstract static class Password extends SecretKeyFactorySpi
  {
    private final String name;

    Password(String name)
    {
      this.name = name;
    }

    protected SecretKey engineGenerateSecret(KeySpec spec) throws InvalidKeySpecException
    {
      if (! (spec instanceof PBEKeySpec))
        throw new InvalidKeySpecException("Invalid key spec");
      return new PasswordKey(((PBEKeySpec) spec).getPassword(), name);
    }

    protected KeySpec engineGetKeySpec(SecretKey key, Class type) throws InvalidKeySpecException
    {
      if (key == null || ! key.getAlgorithm().equalsIgnoreCase(name) || ! type.isAssignableFrom(PBEKeySpec.class))
        throw new InvalidKeySpecException("Invalid key spec");
      byte[] b = key.getEncoded();
      char[] c = new char[b.length];
      for (int i = 0; i < c.length; i++)
        c[i] = (char) (b[i] & 127);
      return new PBEKeySpec(c);
    }

    protected SecretKey engineTranslateKey(SecretKey key) throws InvalidKeyException
    {
      if (key == null || ! key.getAlgorithm().equalsIgnoreCase(name) || ! "RAW".equalsIgnoreCase(key.getFormat()))
        throw new InvalidKeyException("Invalid key format/algorithm");
      return key;
    }
  }

  /** Not a SecretKeySpec, as a password may be empty */
  private static final class PasswordKey implements SecretKey
  {
    private static final long serialVersionUID = 1L;

    private final byte[] password;
    private final String name;

    PasswordKey(char[] c, String name) throws InvalidKeySpecException
    {
      password = new byte[c.length];
      for (int i = 0; i < c.length; i++)
        {
          if (c[i] < 32 || c[i] > 126)
            throw new InvalidKeySpecException("Password is not ASCII");
          password[i] = (byte) c[i];
        }
      this.name = name;
    }

    public String getAlgorithm()
    {
      return name;
    }

    public String getFormat()
    {
      return "RAW";
    }

    public byte[] getEncoded()
    {
      return (byte[]) password.clone();
    }

    public boolean equals(Object o)
    {
      return o instanceof SecretKey && ((SecretKey) o).getAlgorithm().equalsIgnoreCase(name)
        && java.util.Arrays.equals(password, ((SecretKey) o).getEncoded());
    }

    public int hashCode()
    {
      return new String(password).hashCode() ^ name.toLowerCase(java.util.Locale.ENGLISH).hashCode();
    }
  }

  public static final class PbeMd5Des extends Password
  {
    public PbeMd5Des()
    {
      super("PBEWithMD5AndDES");
    }
  }

  public static final class PbeMd5DesEde extends Password
  {
    public PbeMd5DesEde()
    {
      super("PBEWithMD5AndTripleDES");
    }
  }

  public static final class PbeSha1DesEde extends Password
  {
    public PbeSha1DesEde()
    {
      super("PBEWithSHA1AndDESede");
    }
  }

  public static final class PbeSha1Rc2 extends Password
  {
    public PbeSha1Rc2()
    {
      super("PBEWithSHA1AndRC2_40");
    }
  }

  /** PBKDF2: here the key is computed at once */
  public abstract static class Derived extends SecretKeyFactorySpi
  {
    private final String hash;

    Derived(String hash)
    {
      this.hash = hash;
    }

    protected SecretKey engineGenerateSecret(KeySpec spec) throws InvalidKeySpecException
    {
      if (! (spec instanceof PBEKeySpec))
        throw new InvalidKeySpecException("Invalid key spec");
      PBEKeySpec s = (PBEKeySpec) spec;
      if (s.getSalt() == null || s.getIterationCount() == 0 || s.getKeyLength() == 0)
        throw new InvalidKeySpecException("Salt, iteration count and key length are needed");
      byte[] password;
      try
        {
          password = new String(s.getPassword()).getBytes("UTF-8");
        }
      catch (java.io.UnsupportedEncodingException e)
        {
          throw new InternalError();
        }
      byte[] k = Hmac.derive(hash, password, s.getSalt(), s.getIterationCount(), s.getKeyLength() / 8);
      return new SecretKeySpec(k, "PBKDF2WithHmac" + hash);
    }

    protected KeySpec engineGetKeySpec(SecretKey key, Class type) throws InvalidKeySpecException
    {
      throw new InvalidKeySpecException("The password cannot be found from the key");
    }

    protected SecretKey engineTranslateKey(SecretKey key) throws InvalidKeyException
    {
      if (key == null || ! key.getAlgorithm().equalsIgnoreCase("PBKDF2WithHmac" + hash))
        throw new InvalidKeyException("Invalid key format/algorithm");
      return key;
    }
  }

  public static final class DerivedSha1 extends Derived
  {
    public DerivedSha1()
    {
      super("SHA1");
    }
  }

  public static final class DerivedSha256 extends Derived
  {
    public DerivedSha256()
    {
      super("SHA256");
    }
  }

  public static final class DerivedSha512 extends Derived
  {
    public DerivedSha512()
    {
      super("SHA512");
    }
  }
}
