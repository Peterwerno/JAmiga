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
import java.security.KeyFactory;
import java.security.NoSuchAlgorithmException;
import java.security.SecureRandom;
import java.security.spec.AlgorithmParameterSpec;
import java.security.spec.InvalidKeySpecException;
import java.security.spec.InvalidParameterSpecException;
import java.security.spec.PKCS8EncodedKeySpec;
import java.security.spec.X509EncodedKeySpec;
import javax.crypto.BadPaddingException;
import javax.crypto.Cipher;
import javax.crypto.CipherSpi;
import javax.crypto.IllegalBlockSizeException;
import javax.crypto.NoSuchPaddingException;
import javax.crypto.ShortBufferException;
import javax.crypto.spec.IvParameterSpec;
import javax.crypto.spec.RC2ParameterSpec;
import javax.crypto.spec.SecretKeySpec;

/**
 * Ciphers with blocks, their modes and paddings. How many bytes update()
 * gives back is the same as with the JDK.
 */
public class BlockCipher extends CipherSpi
{
  private static final int NONE = 0;
  private static final int PKCS5 = 1;
  private static final int ISO10126 = 2;

  final int algorithm;
  /** Of a block */
  final int size;
  private final String name;

  private int mode = Native.ECB;
  /** Bytes that OFB and CFB take at a time */
  private int segment;
  private int padding = PKCS5;

  private int[] cipher;
  private boolean decrypt;
  /** As given, for the next message; null with ECB */
  private byte[] firstIv;
  private byte[] iv;
  /** RC2 */
  private int effectiveBits;

  /** What waits for more data */
  private byte[] held;
  private int count;
  /** Of the message, modulo the size of a block: with segments, only the whole is padded */
  private int passed;
  /** CTR: what is left of a block */
  private byte[] stream;
  private int used;

  BlockCipher(int algorithm, String name)
  {
    this.algorithm = algorithm;
    this.name = name;
    size = algorithm == Native.AES ? 16 : 8;
    segment = size;
  }

  // --- mode, padding ---

  protected void engineSetMode(String name) throws NoSuchAlgorithmException
  {
    String s = name.toUpperCase(java.util.Locale.ENGLISH);
    segment = size;
    if (s.equals("ECB"))
      mode = Native.ECB;
    else if (s.equals("CBC"))
      mode = Native.CBC;
    else if (s.equals("PCBC"))
      mode = Native.PCBC;
    else if (s.equals("CTR"))
      mode = Native.CTR;
    else if (s.startsWith("OFB") || s.startsWith("CFB"))
      {
        mode = s.startsWith("O") ? Native.OFB : Native.CFB;
        if (s.length() > 3)
          {
            int bits = -1;
            try
              {
                bits = Integer.parseInt(s.substring(3));
              }
            catch (NumberFormatException e)
              {
                // -1
              }
            if (bits <= 0 || bits % 8 != 0 || bits > 8 * size)
              throw new NoSuchAlgorithmException("Invalid algorithm mode: " + name);
            segment = bits / 8;
          }
      }
    else
      throw new NoSuchAlgorithmException("Cipher mode: " + name + " not found");
    if (mode == Native.CTR)
      padding = NONE;
  }

  protected void engineSetPadding(String name) throws NoSuchPaddingException
  {
    if (name.equalsIgnoreCase("NoPadding"))
      padding = NONE;
    else if (name.equalsIgnoreCase("PKCS5Padding"))
      padding = PKCS5;
    else if (name.equalsIgnoreCase("ISO10126Padding"))
      padding = ISO10126;
    else
      throw new NoSuchPaddingException("Padding: " + name + " not implemented");
    if (mode == Native.CTR)
      padding = NONE;
  }

  protected int engineGetBlockSize()
  {
    return size;
  }

  protected byte[] engineGetIV()
  {
    return firstIv == null ? null : (byte[]) firstIv.clone();
  }

  // --- init ---

  protected void engineInit(int opmode, Key key, SecureRandom random) throws InvalidKeyException
  {
    try
      {
        engineInit(opmode, key, (AlgorithmParameterSpec) null, random);
      }
    catch (InvalidAlgorithmParameterException e)
      {
        throw new InvalidKeyException(e.getMessage());
      }
  }

  protected void engineInit(int opmode, Key key, AlgorithmParameters params, SecureRandom random)
    throws InvalidKeyException, InvalidAlgorithmParameterException
  {
    AlgorithmParameterSpec spec = null;
    if (params != null)
      try
        {
          spec = params.getParameterSpec(algorithm == Native.RC2 ? RC2ParameterSpec.class : IvParameterSpec.class);
        }
      catch (InvalidParameterSpecException e)
        {
          throw new InvalidAlgorithmParameterException("Wrong parameter type: IV expected");
        }
    engineInit(opmode, key, spec, random);
  }

  protected void engineInit(int opmode, Key key, AlgorithmParameterSpec params, SecureRandom random)
    throws InvalidKeyException, InvalidAlgorithmParameterException
  {
    byte[] v = null;
    effectiveBits = 0;
    if (params instanceof RC2ParameterSpec && algorithm == Native.RC2)
      {
        effectiveBits = ((RC2ParameterSpec) params).getEffectiveKeyBits();
        v = ((RC2ParameterSpec) params).getIV();
      }
    else if (params instanceof IvParameterSpec)
      v = ((IvParameterSpec) params).getIV();
    else if (params != null)
      throw new InvalidAlgorithmParameterException("Wrong parameter type: IV expected");
    if (v != null && v.length != size)
      throw new InvalidAlgorithmParameterException("Wrong IV length: must be " + size + " bytes long");
    if (v != null && mode == Native.ECB)
      throw new InvalidAlgorithmParameterException("ECB mode cannot use IV");
    boolean back = opmode == Cipher.DECRYPT_MODE || opmode == Cipher.UNWRAP_MODE;
    if (v == null && mode != Native.ECB)
      {
        if (back)
          throw new InvalidAlgorithmParameterException("Parameters missing");
        v = new byte[size];
        (random == null ? new SecureRandom() : random).nextBytes(v);
      }
    byte[] k = "RAW".equalsIgnoreCase(key.getFormat()) ? key.getEncoded() : null;
    if (k == null)
      throw new InvalidKeyException("RAW bytes missing");
    init(back, k, v);
    java.util.Arrays.fill(k, (byte) 0);
  }

  final void init(boolean decrypt, byte[] key, byte[] iv) throws InvalidKeyException
  {
    this.decrypt = decrypt;
    if (algorithm == Native.RC2 && effectiveBits == 0)
      effectiveBits = Math.min(1024, 8 * key.length);
    int[] c = checkKey(key.length) ? Native.key(algorithm, key, effectiveBits, decrypt && mode <= Native.PCBC) : null;
    if (c == null)
      throw new InvalidKeyException("Invalid " + name + " key length: " + key.length + " bytes");
    cipher = c;
    firstIv = iv == null ? null : (byte[]) iv.clone();
    held = new byte[2 * size];
    stream = new byte[size];
    reset();
  }

  private boolean checkKey(int length)
  {
    return algorithm != Native.RC2 && algorithm != Native.BLOWFISH || length >= 5;
  }

  private void reset()
  {
    iv = firstIv == null ? null : (byte[]) firstIv.clone();
    count = passed = 0;
    used = size;
  }

  protected AlgorithmParameters engineGetParameters()
  {
    if (firstIv == null)
      return null;
    try
      {
        AlgorithmParameters p = AlgorithmParameters.getInstance(name);
        p.init(algorithm == Native.RC2 ? (AlgorithmParameterSpec) new RC2ParameterSpec(effectiveBits, firstIv)
               : new IvParameterSpec(firstIv));
        return p;
      }
    catch (NoSuchAlgorithmException e)
      {
        throw new RuntimeException("Cannot find " + name + " AlgorithmParameters implementation");
      }
    catch (InvalidParameterSpecException e)
      {
        throw new RuntimeException(e.toString());
      }
  }

  // --- data ---

  /** How many of these bytes can be done before the end is known */
  private int ready(int total)
  {
    if (padding != NONE && decrypt)
      total -= size;
    int unit = mode == Native.CTR ? 1 : segment;
    return total > 0 ? total - total % unit : 0;
  }

  /** Whole units, or anything with CTR */
  private void run(byte[] in, int from, byte[] out, int to, int n)
  {
    if (mode != Native.CTR)
      {
        if (n > 0)
          Native.run(cipher, mode, decrypt, iv, segment, in, from, out, to, n);
        return;
      }
    while (n > 0 && used < size)
      {
        out[to++] = (byte) (in[from++] ^ stream[used++]);
        n--;
      }
    int whole = n - n % size;
    if (whole > 0)
      Native.run(cipher, mode, false, iv, segment, in, from, out, to, whole);
    n -= whole;
    if (n > 0)
      {
        java.util.Arrays.fill(stream, (byte) 0);
        Native.run(cipher, mode, false, iv, segment, stream, 0, stream, 0, size);
        used = 0;
        run(in, from + whole, out, to + whole, n);
      }
  }

  protected byte[] engineUpdate(byte[] in, int offset, int length)
  {
    byte[] out = new byte[ready(count + length)];
    try
      {
        engineUpdate(in, offset, length, out, 0);
      }
    catch (ShortBufferException e)
      {
        throw new InternalError();
      }
    return out;
  }

  protected int engineUpdate(byte[] in, int offset, int length, byte[] out, int to) throws ShortBufferException
  {
    int n = ready(count + length);
    if (out == null || out.length - to < n)
      throw new ShortBufferException("Output buffer must be (at least) " + n + " bytes long");
    if (n == 0)
      {
        System.arraycopy(in, offset, held, count, length);
        count += length;
        return 0;
      }
    if (in == out && (count > 0 || offset != to) && offset < to + n && to < offset + length)
      {
        byte[] copy = new byte[length];
        System.arraycopy(in, offset, copy, 0, length);
        in = copy;
        offset = 0;
      }
    passed = (passed + n) % size;
    int end = offset + length;
    int done = 0;
    if (count > 0)
      {
        int unit = segment;
        done = Math.min(n, (count + unit - 1) / unit * unit);
        if (done > count)
          {
            System.arraycopy(in, offset, held, count, done - count);
            offset += done - count;
            count = done;
          }
        run(held, 0, out, to, done);
        count -= done;
        // (padding: more than one block can be left)
        System.arraycopy(held, done, held, 0, count);
      }
    if (count > 0)
      {
        // Here n was at its end inside of what was held
        System.arraycopy(in, offset, held, count, end - offset);
        count += end - offset;
        return n;
      }
    run(in, offset, out, to + done, n - done);
    offset += n - done;
    count = end - offset;
    System.arraycopy(in, offset, held, 0, count);
    return n;
  }

  /** The rest, without a change of the state */
  private byte[] finish(byte[] in, int offset, int length) throws IllegalBlockSizeException, BadPaddingException
  {
    int total = count + length;
    int pad = 0;
    boolean feedback = mode == Native.OFB || mode == Native.CFB;
    if (padding != NONE && ! decrypt)
      pad = size - (passed + total) % size;
    else if (padding != NONE && (passed + total) % size != 0)
      throw new IllegalBlockSizeException("Input length must be multiple of " + size
                                          + " when decrypting with padded cipher");
    else if (mode <= Native.PCBC && total % size != 0)
      throw new IllegalBlockSizeException("Input length not multiple of " + size + " bytes");
    byte[] all = new byte[total + pad];
    System.arraycopy(held, 0, all, 0, count);
    if (length > 0)
      System.arraycopy(in, offset, all, count, length);
    if (pad > 0)
      {
        if (padding == ISO10126)
          {
            byte[] r = new byte[pad];
            new SecureRandom().nextBytes(r);
            System.arraycopy(r, 0, all, total, pad);
            all[total + pad - 1] = (byte) pad;
          }
        else
          java.util.Arrays.fill(all, total, total + pad, (byte) pad);
      }
    int rest = feedback ? all.length % segment : 0;
    run(all, 0, all, 0, all.length - rest);
    if (rest > 0)
      {
        byte[] key = new byte[size];
        Native.run(cipher, Native.ECB, false, null, size, iv, 0, key, 0, size);
        for (int i = 0; i < rest; i++)
          all[all.length - rest + i] ^= key[i];
      }
    if (padding == NONE || ! decrypt || all.length == 0)
      return all;
    pad = all[all.length - 1] & 255;
    boolean ok = pad > 0 && pad <= size;
    for (int i = 1; ok && padding == PKCS5 && i < pad; i++)
      ok = all[all.length - 1 - i] == pad;
    if (! ok)
      throw new BadPaddingException("Given final block not properly padded");
    byte[] result = new byte[all.length - pad];
    System.arraycopy(all, 0, result, 0, result.length);
    return result;
  }

  protected byte[] engineDoFinal(byte[] in, int offset, int length) throws IllegalBlockSizeException, BadPaddingException
  {
    byte[] result = finish(in, offset, length);
    reset();
    return result;
  }

  protected int engineDoFinal(byte[] in, int offset, int length, byte[] out, int to)
    throws IllegalBlockSizeException, BadPaddingException, ShortBufferException
  {
    byte[] oldIv = iv == null ? null : (byte[]) iv.clone();
    byte[] oldStream = (byte[]) stream.clone();
    int oldUsed = used;
    byte[] result = finish(in, offset, length);
    if (out.length - to < result.length)
      {
        iv = oldIv;
        stream = oldStream;
        used = oldUsed;
        throw new ShortBufferException("Output buffer too short: " + (out.length - to) + " bytes given, "
                                       + result.length + " bytes needed");
      }
    System.arraycopy(result, 0, out, to, result.length);
    reset();
    return result.length;
  }

  protected int engineGetOutputSize(int length)
  {
    int total = count + length;
    return padding == NONE || decrypt ? total : total + size - (passed + total) % size;
  }

  protected int engineGetKeySize(Key key) throws InvalidKeyException
  {
    byte[] k = key.getEncoded();
    if (k == null)
      throw new InvalidKeyException("RAW bytes missing");
    return algorithm == Native.DES ? 56 : algorithm == Native.DESEDE ? 112 : 8 * k.length;
  }

  // --- keys as data ---

  protected byte[] engineWrap(Key key) throws IllegalBlockSizeException, InvalidKeyException
  {
    return wrap(this, key);
  }

  protected Key engineUnwrap(byte[] wrapped, String algorithm, int type)
    throws InvalidKeyException, NoSuchAlgorithmException
  {
    try
      {
        return toKey(engineDoFinal(wrapped, 0, wrapped.length), algorithm, type);
      }
    catch (BadPaddingException e)
      {
        throw new InvalidKeyException("The wrapped key is not padded correctly");
      }
    catch (IllegalBlockSizeException e)
      {
        throw new InvalidKeyException("The wrapped key does not have the correct length");
      }
  }

  private static byte[] wrap(BlockCipher c, Key key) throws IllegalBlockSizeException, InvalidKeyException
  {
    byte[] k = key.getEncoded();
    if (k == null || k.length == 0)
      throw new InvalidKeyException("Cannot get an encoding of the key to be wrapped");
    try
      {
        return c.engineDoFinal(k, 0, k.length);
      }
    catch (BadPaddingException e)
      {
        throw new InvalidKeyException(e.getMessage());
      }
  }

  static Key toKey(byte[] data, String algorithm, int type) throws InvalidKeyException, NoSuchAlgorithmException
  {
    try
      {
        switch (type)
          {
          case Cipher.SECRET_KEY:
            return new SecretKeySpec(data, algorithm);
          case Cipher.PRIVATE_KEY:
            return KeyFactory.getInstance(algorithm).generatePrivate(new PKCS8EncodedKeySpec(data));
          case Cipher.PUBLIC_KEY:
            return KeyFactory.getInstance(algorithm).generatePublic(new X509EncodedKeySpec(data));
          }
      }
    catch (InvalidKeySpecException e)
      {
        throw new InvalidKeyException("The wrapped key is not usable: " + e.getMessage());
      }
    throw new InvalidKeyException("Unknown key type " + type);
  }

  public static final class Aes extends BlockCipher
  {
    public Aes()
    {
      super(Native.AES, "AES");
    }
  }

  public static final class Des extends BlockCipher
  {
    public Des()
    {
      super(Native.DES, "DES");
    }
  }

  public static final class DesEde extends BlockCipher
  {
    public DesEde()
    {
      super(Native.DESEDE, "DESede");
    }
  }

  public static final class Blowfish extends BlockCipher
  {
    public Blowfish()
    {
      super(Native.BLOWFISH, "Blowfish");
    }
  }

  public static final class Rc2 extends BlockCipher
  {
    public Rc2()
    {
      super(Native.RC2, "RC2");
    }
  }
}
