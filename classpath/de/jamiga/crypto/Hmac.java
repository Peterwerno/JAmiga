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
import java.security.Key;
import java.security.spec.AlgorithmParameterSpec;
import javax.crypto.MacSpi;
import javax.crypto.SecretKey;
import javax.crypto.spec.PBEParameterSpec;

/** RFC 2104 */
public class Hmac extends MacSpi implements Cloneable
{
  private Digest digest;
  private byte[] inner;
  private byte[] outer;
  /** Something has come after the inner key */
  private boolean started;

  Hmac(Digest digest)
  {
    this.digest = digest;
  }

  Hmac(Digest digest, byte[] key)
  {
    this(digest);
    setKey(key);
  }

  final void setKey(byte[] key)
  {
    digest.engineReset();
    started = false;
    int n = digest.blockSize();
    if (key.length > n)
      key = digest.of(key);
    inner = new byte[n];
    outer = new byte[n];
    System.arraycopy(key, 0, inner, 0, key.length);
    for (int i = 0; i < n; i++)
      {
        outer[i] = (byte) (inner[i] ^ 0x5c);
        inner[i] ^= 0x36;
      }
  }

  final byte[] of(byte[] data)
  {
    engineUpdate(data, 0, data.length);
    return engineDoFinal();
  }

  protected int engineGetMacLength()
  {
    return digest.engineGetDigestLength();
  }

  protected void engineInit(Key key, AlgorithmParameterSpec params)
    throws InvalidKeyException, InvalidAlgorithmParameterException
  {
    if (params != null)
      throw new InvalidAlgorithmParameterException("HMAC does not use parameters");
    if (! (key instanceof SecretKey))
      throw new InvalidKeyException("Secret key expected");
    byte[] k = key.getEncoded();
    if (k == null)
      throw new InvalidKeyException("Missing key data");
    setKey(k);
  }

  protected void engineUpdate(byte b)
  {
    start();
    digest.engineUpdate(b);
  }

  protected void engineUpdate(byte[] data, int offset, int length)
  {
    start();
    digest.engineUpdate(data, offset, length);
  }

  private void start()
  {
    if (! started)
      {
        digest.engineUpdate(inner, 0, inner.length);
        started = true;
      }
  }

  protected byte[] engineDoFinal()
  {
    start();
    byte[] result = digest.engineDigest();
    digest.engineUpdate(outer, 0, outer.length);
    digest.engineUpdate(result, 0, result.length);
    started = false;
    return digest.engineDigest();
  }

  protected void engineReset()
  {
    if (started)
      digest.engineReset();
    started = false;
  }

  public Object clone() throws CloneNotSupportedException
  {
    Hmac h = (Hmac) super.clone();
    h.digest = (Digest) digest.clone();
    return h;
  }

  /** PBKDF2 (RFC 2898) */
  static byte[] derive(String hash, byte[] password, byte[] salt, int count, int length)
  {
    Digest d = Digest.of(hash);
    Hmac h = new Hmac(d, password);
    d.engineUpdate(h.inner, 0, h.inner.length);
    int[] in = d.state();
    d.engineReset();
    d.engineUpdate(h.outer, 0, h.outer.length);
    int[] out = d.state();
    d.engineReset();
    byte[] result = new byte[length];
    for (int at = 0, i = 1; at < length; i++)
      {
        h.engineUpdate(salt, 0, salt.length);
        byte[] u = h.of(new byte[] { (byte) (i >> 24), (byte) (i >> 16), (byte) (i >> 8), (byte) i });
        byte[] t = (byte[]) u.clone();
        Native.derive(d.algorithm(), in, out, u, t, count - 1);
        int n = Math.min(t.length, length - at);
        System.arraycopy(t, 0, result, at, n);
        at += n;
      }
    return result;
  }

  public static final class MD5 extends Hmac
  {
    public MD5()
    {
      super(new Digest.MD5());
    }
  }

  public static final class SHA1 extends Hmac
  {
    public SHA1()
    {
      super(new Digest.SHA1());
    }
  }

  public static final class SHA224 extends Hmac
  {
    public SHA224()
    {
      super(new Digest.SHA224());
    }
  }

  public static final class SHA256 extends Hmac
  {
    public SHA256()
    {
      super(new Digest.SHA256());
    }
  }

  public static final class SHA384 extends Hmac
  {
    public SHA384()
    {
      super(new Digest.SHA384());
    }
  }

  public static final class SHA512 extends Hmac
  {
    public SHA512()
    {
      super(new Digest.SHA512());
    }
  }

  /** The one of PKCS #12: the key comes from a password */
  public static final class PBESHA1 extends Hmac
  {
    public PBESHA1()
    {
      super(new Digest.SHA1());
    }

    protected void engineInit(Key key, AlgorithmParameterSpec params)
      throws InvalidKeyException, InvalidAlgorithmParameterException
    {
      if (! (params instanceof PBEParameterSpec))
        throw new InvalidAlgorithmParameterException("PBEParameterSpec type required");
      PBEParameterSpec p = (PBEParameterSpec) params;
      setKey(PbeCipher.pkcs12("SHA1", PbeCipher.password(key), p.getSalt(), p.getIterationCount(), 3, 20));
    }
  }
}
