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

package javax.crypto;

import java.security.AlgorithmParameters;
import java.security.InvalidAlgorithmParameterException;
import java.security.InvalidKeyException;
import java.security.InvalidParameterException;
import java.security.Key;
import java.security.NoSuchAlgorithmException;
import java.security.NoSuchProviderException;
import java.security.Provider;
import java.security.SecureRandom;
import java.security.Security;
import java.security.cert.Certificate;
import java.security.cert.X509Certificate;
import java.security.spec.AlgorithmParameterSpec;
import java.util.Set;

/** Encrypts and decrypts */
public class Cipher
{
  public static final int ENCRYPT_MODE = 1;
  public static final int DECRYPT_MODE = 2;
  public static final int WRAP_MODE = 3;
  public static final int UNWRAP_MODE = 4;
  public static final int PUBLIC_KEY = 1;
  public static final int PRIVATE_KEY = 2;
  public static final int SECRET_KEY = 3;

  private final CipherSpi spi;
  private final Provider provider;
  private final String transformation;
  private int opmode;
  private boolean ready;

  protected Cipher(CipherSpi spi, Provider provider, String transformation)
  {
    this.spi = spi;
    this.provider = provider;
    this.transformation = transformation;
  }

  /** Algorithm, mode and padding, the last two may be null */
  private static String[] split(String transformation) throws NoSuchAlgorithmException
  {
    if (transformation == null)
      throw new NoSuchAlgorithmException("No transformation given");
    int a = transformation.indexOf('/');
    int b = transformation.indexOf('/', a + 1);
    String[] parts = new String[3];
    if (a < 0)
      parts[0] = transformation.trim();
    else if (b < 0)
      throw new NoSuchAlgorithmException("Invalid transformation format:" + transformation);
    else
      {
        parts[0] = transformation.substring(0, a).trim();
        parts[1] = transformation.substring(a + 1, b).trim();
        parts[2] = transformation.substring(b + 1).trim();
        for (int i = 1; i < 3; i++)
          if (parts[i].length() == 0)
            parts[i] = null;
      }
    if (parts[0].length() == 0)
      throw new NoSuchAlgorithmException("Invalid transformation: algorithm not specified-" + transformation);
    return parts;
  }

  /** A provider may have a class for all, or one that gets the mode and the padding or one of them */
  private static CipherSpi find(String[] p, Provider provider) throws NoSuchAlgorithmException, NoSuchPaddingException
  {
    for (int i = p[1] == null && p[2] == null ? 3 : 0; i < 4; i++)
      {
        if (p[1] == null && i < 2 || p[2] == null && (i == 0 || i == 2))
          continue;
        String name = i == 0 ? p[0] + "/" + p[1] + "/" + p[2] : i == 1 ? p[0] + "/" + p[1]
          : i == 2 ? p[0] + "//" + p[2] : p[0];
        CipherSpi spi;
        try
          {
            spi = (CipherSpi) Service.of("Cipher", name, provider).spi;
          }
        catch (NoSuchAlgorithmException e)
          {
            if (i == 3)
              throw e;
            continue;
          }
        if (i >= 2 && p[1] != null)
          spi.engineSetMode(p[1]);
        if (i % 2 == 1 && p[2] != null)
          spi.engineSetPadding(p[2]);
        return spi;
      }
    throw new NoSuchAlgorithmException(p[0]);
  }

  public static final Cipher getInstance(String transformation) throws NoSuchAlgorithmException, NoSuchPaddingException
  {
    String[] parts = split(transformation);
    Provider[] all = Security.getProviders();
    for (int i = 0; i < all.length; i++)
      try
        {
          return new Cipher(find(parts, all[i]), all[i], transformation);
        }
      catch (NoSuchAlgorithmException e)
        {
          // the next one
        }
      catch (NoSuchPaddingException e)
        {
          // the next one
        }
    throw new NoSuchAlgorithmException("Cannot find any provider supporting " + transformation);
  }

  public static final Cipher getInstance(String transformation, String provider)
    throws NoSuchAlgorithmException, NoSuchProviderException, NoSuchPaddingException
  {
    return getInstance(transformation, Service.provider(provider));
  }

  public static final Cipher getInstance(String transformation, Provider provider)
    throws NoSuchAlgorithmException, NoSuchPaddingException
  {
    if (provider == null)
      throw new IllegalArgumentException("Missing provider");
    return new Cipher(find(split(transformation), provider), provider, transformation);
  }

  public final Provider getProvider()
  {
    return provider;
  }

  public final String getAlgorithm()
  {
    return transformation;
  }

  public final int getBlockSize()
  {
    return spi.engineGetBlockSize();
  }

  public final int getOutputSize(int length) throws IllegalStateException
  {
    if (! ready && ! (this instanceof NullCipher))
      throw new IllegalStateException("Cipher not initialized");
    if (length < 0)
      throw new IllegalArgumentException("Input size must be equal to or greater than zero");
    return spi.engineGetOutputSize(length);
  }

  public final byte[] getIV()
  {
    return spi.engineGetIV();
  }

  public final AlgorithmParameters getParameters()
  {
    return spi.engineGetParameters();
  }

  /** null, as there are no limits */
  public final ExemptionMechanism getExemptionMechanism()
  {
    return null;
  }

  private static void check(int opmode)
  {
    if (opmode < ENCRYPT_MODE || opmode > UNWRAP_MODE)
      throw new InvalidParameterException("Invalid operation mode");
  }

  public final void init(int opmode, Key key) throws InvalidKeyException
  {
    init(opmode, key, (SecureRandom) null);
  }

  public final void init(int opmode, Key key, SecureRandom random) throws InvalidKeyException
  {
    ready = false;
    check(opmode);
    spi.engineInit(opmode, key, random);
    this.opmode = opmode;
    ready = true;
  }

  public final void init(int opmode, Key key, AlgorithmParameterSpec params)
    throws InvalidKeyException, InvalidAlgorithmParameterException
  {
    init(opmode, key, params, null);
  }

  public final void init(int opmode, Key key, AlgorithmParameterSpec params, SecureRandom random)
    throws InvalidKeyException, InvalidAlgorithmParameterException
  {
    ready = false;
    check(opmode);
    spi.engineInit(opmode, key, params, random);
    this.opmode = opmode;
    ready = true;
  }

  public final void init(int opmode, Key key, AlgorithmParameters params)
    throws InvalidKeyException, InvalidAlgorithmParameterException
  {
    init(opmode, key, params, null);
  }

  public final void init(int opmode, Key key, AlgorithmParameters params, SecureRandom random)
    throws InvalidKeyException, InvalidAlgorithmParameterException
  {
    ready = false;
    check(opmode);
    spi.engineInit(opmode, key, params, random);
    this.opmode = opmode;
    ready = true;
  }

  public final void init(int opmode, Certificate certificate) throws InvalidKeyException
  {
    init(opmode, certificate, null);
  }

  public final void init(int opmode, Certificate certificate, SecureRandom random) throws InvalidKeyException
  {
    ready = false;
    check(opmode);
    if (certificate instanceof X509Certificate)
      {
        // It may say what the key is for
        X509Certificate x = (X509Certificate) certificate;
        Set critical = x.getCriticalExtensionOIDs();
        boolean[] usage = critical != null && critical.contains("2.5.29.15") ? x.getKeyUsage() : null;
        if (usage != null && (opmode == ENCRYPT_MODE && usage.length > 3 && ! usage[3]
                              || opmode == WRAP_MODE && usage.length > 2 && ! usage[2]))
          throw new InvalidKeyException("Wrong key usage");
      }
    init(opmode, certificate == null ? null : certificate.getPublicKey(), random);
  }

  private void data(byte[] input, int offset, int length)
  {
    if (! (this instanceof NullCipher))
      {
        if (! ready)
          throw new IllegalStateException("Cipher not initialized");
        if (opmode > DECRYPT_MODE)
          throw new IllegalStateException("Cipher not initialized for encryption/decryption");
      }
    if (input == null)
      throw new IllegalArgumentException("Null input buffer");
    if (offset < 0 || length < 0 || length > input.length - offset)
      throw new IllegalArgumentException("Bad arguments");
  }

  private static final byte[] EMPTY = new byte[0];

  public final byte[] update(byte[] input) throws IllegalStateException
  {
    return update(input, 0, input == null ? 0 : input.length);
  }

  public final byte[] update(byte[] input, int offset, int length) throws IllegalStateException
  {
    data(input, offset, length);
    return length == 0 ? null : spi.engineUpdate(input, offset, length);
  }

  public final int update(byte[] input, int offset, int length, byte[] output)
    throws IllegalStateException, ShortBufferException
  {
    return update(input, offset, length, output, 0);
  }

  public final int update(byte[] input, int offset, int length, byte[] output, int outputOffset)
    throws IllegalStateException, ShortBufferException
  {
    data(input, offset, length);
    if (outputOffset < 0)
      throw new IllegalArgumentException("Bad arguments");
    return length == 0 ? 0 : spi.engineUpdate(input, offset, length, output, outputOffset);
  }

  public final byte[] doFinal() throws IllegalStateException, IllegalBlockSizeException, BadPaddingException
  {
    return doFinal(EMPTY, 0, 0);
  }

  public final int doFinal(byte[] output, int outputOffset)
    throws IllegalStateException, IllegalBlockSizeException, ShortBufferException, BadPaddingException
  {
    if (output == null || outputOffset < 0)
      throw new IllegalArgumentException("Bad arguments");
    return doFinal(EMPTY, 0, 0, output, outputOffset);
  }

  public final byte[] doFinal(byte[] input) throws IllegalStateException, IllegalBlockSizeException, BadPaddingException
  {
    return doFinal(input, 0, input == null ? 0 : input.length);
  }

  public final byte[] doFinal(byte[] input, int offset, int length)
    throws IllegalStateException, IllegalBlockSizeException, BadPaddingException
  {
    data(input, offset, length);
    return spi.engineDoFinal(input, offset, length);
  }

  public final int doFinal(byte[] input, int offset, int length, byte[] output)
    throws IllegalStateException, ShortBufferException, IllegalBlockSizeException, BadPaddingException
  {
    return doFinal(input, offset, length, output, 0);
  }

  public final int doFinal(byte[] input, int offset, int length, byte[] output, int outputOffset)
    throws IllegalStateException, ShortBufferException, IllegalBlockSizeException, BadPaddingException
  {
    data(input, offset, length);
    if (outputOffset < 0)
      throw new IllegalArgumentException("Bad arguments");
    return spi.engineDoFinal(input, offset, length, output, outputOffset);
  }

  public final byte[] wrap(Key key) throws IllegalStateException, IllegalBlockSizeException, InvalidKeyException
  {
    if (! (this instanceof NullCipher))
      {
        if (! ready)
          throw new IllegalStateException("Cipher not initialized");
        if (opmode != WRAP_MODE)
          throw new IllegalStateException("Cipher not initialized for wrapping keys");
      }
    return spi.engineWrap(key);
  }

  public final Key unwrap(byte[] wrapped, String algorithm, int type)
    throws IllegalStateException, InvalidKeyException, NoSuchAlgorithmException
  {
    if (! (this instanceof NullCipher))
      {
        if (! ready)
          throw new IllegalStateException("Cipher not initialized");
        if (opmode != UNWRAP_MODE)
          throw new IllegalStateException("Cipher not initialized for unwrapping keys");
      }
    if (type != SECRET_KEY && type != PRIVATE_KEY && type != PUBLIC_KEY)
      throw new InvalidParameterException("Invalid key type");
    return spi.engineUnwrap(wrapped, algorithm, type);
  }
}
