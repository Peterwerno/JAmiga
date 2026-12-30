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
import java.security.InvalidAlgorithmParameterException;
import java.security.InvalidKeyException;
import java.security.Key;
import java.security.NoSuchAlgorithmException;
import java.security.SecureRandom;
import java.security.spec.AlgorithmParameterSpec;
import javax.crypto.KeyAgreementSpi;
import javax.crypto.SecretKey;
import javax.crypto.ShortBufferException;
import javax.crypto.interfaces.DHPrivateKey;
import javax.crypto.interfaces.DHPublicKey;
import javax.crypto.spec.DHParameterSpec;
import javax.crypto.spec.SecretKeySpec;

/** Diffie-Hellman, also with more than two partners */
public final class Agreement extends KeyAgreementSpi
{
  private BigInteger p, g, x;
  private BigInteger secret;

  public Agreement()
  {
  }

  protected void engineInit(Key key, SecureRandom random) throws InvalidKeyException
  {
    try
      {
        engineInit(key, null, random);
      }
    catch (InvalidAlgorithmParameterException e)
      {
        throw new InvalidKeyException(e.getMessage());
      }
  }

  protected void engineInit(Key key, AlgorithmParameterSpec params, SecureRandom random)
    throws InvalidKeyException, InvalidAlgorithmParameterException
  {
    secret = null;
    if (params != null && ! (params instanceof DHParameterSpec))
      throw new InvalidAlgorithmParameterException("Diffie-Hellman parameters expected");
    if (! (key instanceof DHPrivateKey))
      throw new InvalidKeyException("Diffie-Hellman private key expected");
    DHPrivateKey k = (DHPrivateKey) key;
    p = k.getParams().getP();
    g = k.getParams().getG();
    x = k.getX();
    if (params != null)
      {
        DHParameterSpec s = (DHParameterSpec) params;
        if (! p.equals(s.getP()) || ! g.equals(s.getG()))
          throw new InvalidKeyException("Incompatible parameters");
      }
  }

  protected Key engineDoPhase(Key key, boolean last) throws InvalidKeyException
  {
    if (x == null)
      throw new IllegalStateException("Not initialized");
    if (! (key instanceof DHPublicKey))
      throw new InvalidKeyException("Diffie-Hellman public key expected");
    DHPublicKey k = (DHPublicKey) key;
    if (! p.equals(k.getParams().getP()) || ! g.equals(k.getParams().getG()))
      throw new InvalidKeyException("Incompatible parameters");
    BigInteger y = k.getY();
    // With these numbers everybody would know the secret
    if (y.compareTo(Big.ONE) <= 0 || y.compareTo(p.subtract(Big.ONE)) >= 0)
      throw new InvalidKeyException("Diffie-Hellman public key is not in the right range");
    BigInteger s = Big.power(y, x, p);
    if (last)
      {
        secret = s;
        return null;
      }
    return new DhKey.Public(p, g, 0, s);
  }

  protected byte[] engineGenerateSecret()
  {
    if (secret == null)
      throw new IllegalStateException("Key agreement has not been completed yet");
    byte[] b = Big.bytes(secret, p.bitLength() + 7 >> 3);
    secret = null;
    return b;
  }

  protected int engineGenerateSecret(byte[] out, int offset) throws ShortBufferException
  {
    if (secret == null)
      throw new IllegalStateException("Key agreement has not been completed yet");
    int n = p.bitLength() + 7 >> 3;
    if (out.length - offset < n)
      throw new ShortBufferException("Buffer too short for shared secret");
    System.arraycopy(engineGenerateSecret(), 0, out, offset, n);
    return n;
  }

  protected SecretKey engineGenerateSecret(String algorithm) throws NoSuchAlgorithmException, InvalidKeyException
  {
    if (algorithm == null)
      throw new NoSuchAlgorithmException("null algorithm");
    String a = algorithm.toUpperCase(java.util.Locale.ENGLISH);
    int most = a.equals("DES") ? 8 : a.equals("DESEDE") || a.equals("TRIPLEDES") ? 24 : a.equals("AES") ? 32
      : a.equals("BLOWFISH") ? 56 : 0;
    if (most == 0 && ! a.equals("TLSPREMASTERSECRET"))
      throw new NoSuchAlgorithmException("Unsupported secret key algorithm: " + algorithm);
    byte[] all = engineGenerateSecret();
    if (most == 0)
      return new SecretKeySpec(all, algorithm);
    if (all.length < most)
      {
        if (most == 32)
          most = all.length >= 24 ? 24 : 16;
        else if (most == 24)
          throw new InvalidKeyException("Key material is too short");
        most = Math.min(most, all.length);
      }
    byte[] k = new byte[most];
    System.arraycopy(all, 0, k, 0, most);
    if (most == 8 && a.equals("DES") || most == 24 && ! a.equals("AES"))
      Secrets.parity(k);
    return new SecretKeySpec(k, a.equals("DESEDE") || a.equals("TRIPLEDES") ? "DESede" : a.equals("BLOWFISH")
                             ? "Blowfish" : a);
  }
}
