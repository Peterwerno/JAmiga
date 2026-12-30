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

import java.math.BigInteger;
import java.security.AlgorithmParameters;
import java.security.InvalidAlgorithmParameterException;
import java.security.InvalidKeyException;
import java.security.Key;
import java.security.NoSuchAlgorithmException;
import java.security.SecureRandom;
import java.security.interfaces.RSAKey;
import java.security.interfaces.RSAPrivateKey;
import java.security.interfaces.RSAPublicKey;
import java.security.spec.AlgorithmParameterSpec;
import javax.crypto.BadPaddingException;
import javax.crypto.Cipher;
import javax.crypto.CipherSpi;
import javax.crypto.IllegalBlockSizeException;
import javax.crypto.NoSuchPaddingException;
import javax.crypto.ShortBufferException;

/** RSA with PKCS1Padding, OAEP or NoPadding */
public final class RsaCipher extends CipherSpi
{
  private static final int NONE = 0;
  private static final int PKCS1 = 1;
  private static final int OAEP = 2;

  private int padding = PKCS1;
  private String hash = "SHA1";

  private Key key;
  private SecureRandom random;
  private boolean encrypt;
  /** Bytes of the modulus, and what fits in */
  private int size;
  private int most;
  private byte[] data;
  private int count;

  public RsaCipher()
  {
  }

  protected void engineSetMode(String mode) throws NoSuchAlgorithmException
  {
    if (! mode.equalsIgnoreCase("ECB"))
      throw new NoSuchAlgorithmException("Unsupported mode " + mode);
  }

  protected void engineSetPadding(String name) throws NoSuchPaddingException
  {
    String s = name.toUpperCase(java.util.Locale.ENGLISH);
    if (s.equals("NOPADDING"))
      padding = NONE;
    else if (s.equals("PKCS1PADDING"))
      padding = PKCS1;
    else if (s.equals("OAEPPADDING"))
      padding = OAEP;
    else if (s.startsWith("OAEPWITH") && s.endsWith("ANDMGF1PADDING"))
      {
        padding = OAEP;
        s = s.substring(8, s.length() - 14);
        if (s.startsWith("SHA-"))
          s = "SHA" + s.substring(4);
        if (! s.equals("MD5") && ! s.equals("SHA1") && ! s.equals("SHA224") && ! s.equals("SHA256")
            && ! s.equals("SHA384") && ! s.equals("SHA512"))
          throw new NoSuchPaddingException("Message Digest not available for " + name);
        hash = s;
      }
    else
      throw new NoSuchPaddingException("Padding " + name + " not supported");
  }

  protected int engineGetBlockSize()
  {
    return 0;
  }

  protected int engineGetOutputSize(int length)
  {
    return size;
  }

  protected byte[] engineGetIV()
  {
    return null;
  }

  protected AlgorithmParameters engineGetParameters()
  {
    return null;
  }

  protected void engineInit(int opmode, Key key, SecureRandom random) throws InvalidKeyException
  {
    if (! (key instanceof RSAPublicKey) && ! (key instanceof RSAPrivateKey))
      throw new InvalidKeyException("No installed provider supports this key: " + (key == null ? "(null)"
                                                                                    : key.getClass().getName()));
    encrypt = opmode == Cipher.ENCRYPT_MODE || opmode == Cipher.WRAP_MODE;
    size = ((RSAKey) key).getModulus().bitLength() + 7 >> 3;
    if (padding == OAEP)
      {
        if (encrypt != key instanceof RSAPublicKey)
          throw new InvalidKeyException("OAEP cannot be used to sign or verify signatures");
        most = size - 2 - 2 * Digest.of(hash).engineGetDigestLength();
        if (most <= 0)
          throw new InvalidKeyException("Key is too short for encryption using OAEPPadding with " + hash + " and MGF1SHA-1");
      }
    else
      most = padding == PKCS1 ? size - 11 : size;
    if (! encrypt)
      most = size;
    this.key = key;
    this.random = random;
    data = new byte[most];
    count = 0;
  }

  protected void engineInit(int opmode, Key key, AlgorithmParameterSpec params, SecureRandom random)
    throws InvalidKeyException, InvalidAlgorithmParameterException
  {
    if (params != null)
      throw new InvalidAlgorithmParameterException("Parameters not supported");
    engineInit(opmode, key, random);
  }

  protected void engineInit(int opmode, Key key, AlgorithmParameters params, SecureRandom random)
    throws InvalidKeyException, InvalidAlgorithmParameterException
  {
    if (params != null)
      throw new InvalidAlgorithmParameterException("Parameters not supported");
    engineInit(opmode, key, random);
  }

  protected byte[] engineUpdate(byte[] in, int offset, int length)
  {
    if (length > 0)
      {
        // more than fits in is an error at the end
        if (length <= most - count)
          System.arraycopy(in, offset, data, count, length);
        count = length > most - count ? most + 1 : count + length;
      }
    return new byte[0];
  }

  protected int engineUpdate(byte[] in, int offset, int length, byte[] out, int to)
  {
    engineUpdate(in, offset, length);
    return 0;
  }

  protected int engineDoFinal(byte[] in, int offset, int length, byte[] out, int to)
    throws IllegalBlockSizeException, BadPaddingException, ShortBufferException
  {
    if (size > out.length - to)
      throw new ShortBufferException("Need " + size + " bytes for output");
    byte[] result = engineDoFinal(in, offset, length);
    System.arraycopy(result, 0, out, to, result.length);
    return result.length;
  }

  protected byte[] engineDoFinal(byte[] in, int offset, int length) throws IllegalBlockSizeException, BadPaddingException
  {
    engineUpdate(in, offset, length);
    int n = count;
    count = 0;
    if (n > most)
      throw new IllegalBlockSizeException("Data must not be longer than " + most + " bytes");
    byte[] block;
    if (! encrypt || padding == NONE)
      {
        block = new byte[n];
        System.arraycopy(data, 0, block, 0, n);
      }
    else
      block = padding == PKCS1 ? pad(n) : oaep(n);
    BigInteger m = new BigInteger(1, block);
    if (m.compareTo(((RSAKey) key).getModulus()) >= 0)
      throw new BadPaddingException("Message is larger than modulus");
    m = key instanceof RSAPublicKey ? RsaKey.open((RSAPublicKey) key, m) : RsaKey.secret((RSAPrivateKey) key, m);
    byte[] result = Big.bytes(m, size);
    if (encrypt || padding == NONE)
      return result;
    if (n != size)
      throw new BadPaddingException("Decryption error");
    return padding == PKCS1 ? unpad(result) : unOaep(result);
  }

  private SecureRandom random()
  {
    if (random == null)
      random = new SecureRandom();
    return random;
  }

  private byte[] pad(int n)
  {
    byte[] b = new byte[size];
    int fill = size - 3 - n;
    if (key instanceof RSAPrivateKey)
      {
        b[1] = 1;
        java.util.Arrays.fill(b, 2, 2 + fill, (byte) 255);
      }
    else
      {
        b[1] = 2;
        byte[] r = new byte[fill];
        random().nextBytes(r);
        for (int i = 0; i < fill; i++)
          {
            while (r[i] == 0)
              r[i] = (byte) random().nextInt();
            b[2 + i] = r[i];
          }
      }
    System.arraycopy(data, 0, b, size - n, n);
    return b;
  }

  private byte[] unpad(byte[] b) throws BadPaddingException
  {
    int type = key instanceof RSAPrivateKey ? 2 : 1;
    int i = 2;
    while (i < size && b[i] != 0 && (type == 2 || b[i] == -1))
      i++;
    if (b[0] != 0 || b[1] != type || i < 10 || i >= size || b[i] != 0)
      throw new BadPaddingException("Decryption error");
    byte[] result = new byte[size - i - 1];
    System.arraycopy(b, i + 1, result, 0, result.length);
    return result;
  }

  // As with Sun's, the mask is always made with SHA-1

  private static void mask(byte[] from, int start, int length, byte[] to, int at, int n)
  {
    Digest sha = new Digest.SHA1();
    for (int i = 0; n > 0; i++)
      {
        sha.engineUpdate(from, start, length);
        byte[] h = sha.of(new byte[] { 0, 0, (byte) (i >> 8), (byte) i });
        for (int j = 0; j < 20 && n > 0; j++, n--)
          to[at++] ^= h[j];
      }
  }

  private byte[] oaep(int n)
  {
    Digest d = Digest.of(hash);
    int h = d.engineGetDigestLength();
    byte[] b = new byte[size];
    byte[] seed = new byte[h];
    random().nextBytes(seed);
    System.arraycopy(seed, 0, b, 1, h);
    System.arraycopy(d.engineDigest(), 0, b, 1 + h, h);
    b[size - n - 1] = 1;
    System.arraycopy(data, 0, b, size - n, n);
    mask(b, 1, h, b, 1 + h, size - 1 - h);
    mask(b, 1 + h, size - 1 - h, b, 1, h);
    return b;
  }

  private byte[] unOaep(byte[] b) throws BadPaddingException
  {
    byte[] empty = Digest.of(hash).engineDigest();
    int h = empty.length;
    mask(b, 1 + h, size - 1 - h, b, 1, h);
    mask(b, 1, h, b, 1 + h, size - 1 - h);
    // One message for all, so that nobody learns more from it
    int wrong = b[0];
    for (int i = 0; i < h; i++)
      wrong |= b[1 + h + i] ^ empty[i];
    int i = 1 + 2 * h;
    while (i < size && b[i] == 0)
      i++;
    if (wrong != 0 || i >= size || b[i] != 1)
      throw new BadPaddingException("Decryption error");
    byte[] result = new byte[size - i - 1];
    System.arraycopy(b, i + 1, result, 0, result.length);
    return result;
  }

  protected int engineGetKeySize(Key key) throws InvalidKeyException
  {
    if (! (key instanceof RSAKey))
      throw new InvalidKeyException("Not an RSA key");
    return ((RSAKey) key).getModulus().bitLength();
  }

  protected byte[] engineWrap(Key k) throws IllegalBlockSizeException, InvalidKeyException
  {
    byte[] b = k.getEncoded();
    if (b == null || b.length == 0)
      throw new InvalidKeyException("Could not obtain encoded key");
    if (b.length > most)
      throw new InvalidKeyException("Key is too long for wrapping");
    try
      {
        return engineDoFinal(b, 0, b.length);
      }
    catch (BadPaddingException e)
      {
        throw new InvalidKeyException("Wrapping failed: " + e.getMessage());
      }
  }

  protected Key engineUnwrap(byte[] wrapped, String algorithm, int type)
    throws InvalidKeyException, NoSuchAlgorithmException
  {
    try
      {
        return BlockCipher.toKey(engineDoFinal(wrapped, 0, wrapped.length), algorithm, type);
      }
    catch (BadPaddingException e)
      {
        throw new InvalidKeyException("Unwrapping failed: " + e.getMessage());
      }
    catch (IllegalBlockSizeException e)
      {
        throw new InvalidKeyException("Key is too long for unwrapping");
      }
  }
}
