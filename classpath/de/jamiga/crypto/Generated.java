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
import java.security.AlgorithmParameterGeneratorSpi;
import java.security.AlgorithmParameters;
import java.security.InvalidAlgorithmParameterException;
import java.security.InvalidParameterException;
import java.security.NoSuchAlgorithmException;
import java.security.SecureRandom;
import java.security.spec.AlgorithmParameterSpec;
import java.security.spec.DSAParameterSpec;
import java.security.spec.InvalidParameterSpecException;
import javax.crypto.spec.DHGenParameterSpec;
import javax.crypto.spec.DHParameterSpec;

/** Finds new numbers for DSA and Diffie-Hellman */
public abstract class Generated extends AlgorithmParameterGeneratorSpi
{
  int size = 1024;
  SecureRandom random;

  Generated()
  {
  }

  /** p, q and g by the rules of FIPS 186-2: q has 160 bits and divides p - 1 */
  static BigInteger[] dsa(int size, SecureRandom random)
  {
    Digest sha = new Digest.SHA1();
    BigInteger limit = Big.ONE.shiftLeft(size - 1);
    for (;;)
      {
        byte[] seed = new byte[20];
        random.nextBytes(seed);
        byte[] u = sha.of(seed);
        byte[] v = sha.of(plus(seed, 1));
        for (int i = 0; i < 20; i++)
          u[i] ^= v[i];
        u[0] |= 128;
        u[19] |= 1;
        BigInteger q = new BigInteger(1, u);
        if (! q.equals(Big.next(q)) || ! Big.isPrime(q, random))
          continue;
        BigInteger twice = q.shiftLeft(1);
        int n = (size - 1) / 160;
        for (int counter = 0, offset = 2; counter < 4096; counter++, offset += n + 1)
          {
            BigInteger w = Big.ZERO;
            for (int k = n; k >= 0; k--)
              w = w.shiftLeft(160).or(new BigInteger(1, sha.of(plus(seed, offset + k))));
            BigInteger x = w.mod(limit).add(limit);
            BigInteger p = x.subtract(x.mod(twice).subtract(Big.ONE));
            if (p.compareTo(limit) < 0 || ! quick(p) || ! Big.isPrime(p, random))
              continue;
            BigInteger e = p.subtract(Big.ONE).divide(q);
            for (int h = 2;; h++)
              {
                BigInteger g = Big.power(BigInteger.valueOf(h), e, p);
                if (! g.equals(Big.ONE))
                  return new BigInteger[] { p, q, g };
              }
          }
      }
  }

  private static final BigInteger SMALL = new BigInteger("3234846615");

  private static boolean quick(BigInteger p)
  {
    if (! p.gcd(SMALL).equals(Big.ONE))
      return false;
    // 2 ^ (p - 1), which finds nearly all others
    return Big.power(BigInteger.valueOf(2), p.subtract(Big.ONE), p).equals(Big.ONE);
  }

  private static byte[] plus(byte[] seed, int n)
  {
    byte[] b = (byte[]) seed.clone();
    for (int i = b.length - 1; i >= 0 && n != 0; i--)
      {
        n += b[i] & 255;
        b[i] = (byte) n;
        n >>= 8;
      }
    return b;
  }

  final SecureRandom random()
  {
    if (random == null)
      random = new SecureRandom();
    return random;
  }

  static AlgorithmParameters make(String name, AlgorithmParameterSpec spec)
  {
    try
      {
        AlgorithmParameters p = AlgorithmParameters.getInstance(name);
        p.init(spec);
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

  public static final class Dsa extends Generated
  {
    public Dsa()
    {
    }

    protected void engineInit(int size, SecureRandom random)
    {
      if (size < 512 || size > 1024 || size % 64 != 0)
        throw new InvalidParameterException("Prime size must range from 512 to 1024 and be a multiple of 64");
      this.size = size;
      this.random = random;
    }

    protected void engineInit(AlgorithmParameterSpec params, SecureRandom random)
      throws InvalidAlgorithmParameterException
    {
      throw new InvalidAlgorithmParameterException("Invalid parameter");
    }

    protected AlgorithmParameters engineGenerateParameters()
    {
      BigInteger[] n = dsa(size, random());
      return make("DSA", new DSAParameterSpec(n[0], n[1], n[2]));
    }
  }

  public static final class Dh extends Generated
  {
    private int l;

    public Dh()
    {
    }

    protected void engineInit(int size, SecureRandom random)
    {
      if (size < 512 || size > 2048 || size % 64 != 0)
        throw new InvalidParameterException("Keysize must be multiple of 64, and can only range from 512 to 2048 (inclusive)");
      this.size = size;
      this.random = random;
      l = 0;
    }

    protected void engineInit(AlgorithmParameterSpec params, SecureRandom random)
      throws InvalidAlgorithmParameterException
    {
      if (! (params instanceof DHGenParameterSpec))
        throw new InvalidAlgorithmParameterException("Inappropriate parameter type");
      DHGenParameterSpec s = (DHGenParameterSpec) params;
      if (s.getExponentSize() <= 0 || s.getExponentSize() >= s.getPrimeSize())
        throw new InvalidAlgorithmParameterException("Exponent size must be less than modulus size");
      try
        {
          engineInit(s.getPrimeSize(), random);
        }
      catch (InvalidParameterException e)
        {
          throw new InvalidAlgorithmParameterException(e.getMessage());
        }
      l = s.getExponentSize();
    }

    protected AlgorithmParameters engineGenerateParameters()
    {
      BigInteger[] n = dsa(size, random());
      return make("DH", l == 0 ? new DHParameterSpec(n[0], n[2]) : new DHParameterSpec(n[0], n[2], l));
    }
  }
}
