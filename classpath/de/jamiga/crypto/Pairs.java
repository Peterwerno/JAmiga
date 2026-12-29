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
import java.security.InvalidParameterException;
import java.security.KeyPair;
import java.security.KeyPairGeneratorSpi;
import java.security.SecureRandom;
import java.security.interfaces.DSAKeyPairGenerator;
import java.security.interfaces.DSAParams;
import java.security.spec.AlgorithmParameterSpec;
import java.security.spec.DSAParameterSpec;
import java.security.spec.RSAKeyGenParameterSpec;
import javax.crypto.spec.DHParameterSpec;

/** Makes new pairs of keys */
public abstract class Pairs extends KeyPairGeneratorSpi
{
  int size = 1024;
  SecureRandom random;

  Pairs()
  {
  }

  final SecureRandom random()
  {
    if (random == null)
      random = new SecureRandom();
    return random;
  }

  public static final class Rsa extends Pairs
  {
    private BigInteger e = RSAKeyGenParameterSpec.F4;

    public Rsa()
    {
    }

    public void initialize(int size, SecureRandom random)
    {
      if (size < 512 || size > 16384)
        throw new InvalidParameterException("RSA keys must be at least 512 bits long");
      this.size = size;
      this.random = random;
      e = RSAKeyGenParameterSpec.F4;
    }

    public void initialize(AlgorithmParameterSpec params, SecureRandom random) throws InvalidAlgorithmParameterException
    {
      if (! (params instanceof RSAKeyGenParameterSpec))
        throw new InvalidAlgorithmParameterException("Params must be instance of RSAKeyGenParameterSpec");
      RSAKeyGenParameterSpec p = (RSAKeyGenParameterSpec) params;
      BigInteger e = p.getPublicExponent();
      if (e == null || e.compareTo(BigInteger.valueOf(3)) < 0 || ! e.testBit(0) || e.bitLength() > p.getKeysize())
        throw new InvalidAlgorithmParameterException("Public exponent must be an odd number, 3 or larger");
      try
        {
          initialize(p.getKeysize(), random);
        }
      catch (InvalidParameterException x)
        {
          throw new InvalidAlgorithmParameterException(x.getMessage());
        }
      this.e = e;
    }

    private BigInteger prime(int bits)
    {
      for (;;)
        {
          BigInteger p = Big.prime(bits, random());
          if (p.subtract(Big.ONE).gcd(e).equals(Big.ONE))
            return p;
        }
    }

    public KeyPair generateKeyPair()
    {
      BigInteger p = prime((size + 1) / 2);
      for (;;)
        {
          BigInteger q = prime(size / 2);
          if (p.compareTo(q) < 0)
            {
              BigInteger t = p;
              p = q;
              q = t;
            }
          BigInteger n = p.multiply(q);
          if (n.bitLength() != size || p.equals(q))
            continue;
          BigInteger p1 = p.subtract(Big.ONE);
          BigInteger q1 = q.subtract(Big.ONE);
          BigInteger d = e.modInverse(p1.multiply(q1));
          return new KeyPair(new RsaKey.Public(n, e),
                             new RsaKey.Crt(n, e, d, p, q, d.mod(p1), d.mod(q1), q.modInverse(p)));
        }
    }
  }

  public static final class Dsa extends Pairs implements DSAKeyPairGenerator
  {
    private BigInteger[] params;

    public Dsa()
    {
    }

    public void initialize(int size, SecureRandom random)
    {
      initialize(size, false, random);
    }

    public void initialize(int size, boolean newParams, SecureRandom random)
    {
      if (size < 512 || size > 1024 || size % 64 != 0)
        throw new InvalidParameterException("Modulus size must range from 512 to 1024 and be a multiple of 64");
      this.size = size;
      this.random = random;
      params = newParams ? Generated.dsa(size, random()) : null;
    }

    public void initialize(DSAParams p, SecureRandom random)
    {
      if (p == null)
        throw new InvalidParameterException("Params must not be null");
      params = new BigInteger[] { p.getP(), p.getQ(), p.getG() };
      this.random = random;
    }

    public void initialize(AlgorithmParameterSpec params, SecureRandom random) throws InvalidAlgorithmParameterException
    {
      if (! (params instanceof DSAParameterSpec))
        throw new InvalidAlgorithmParameterException("Inappropriate parameter");
      initialize((DSAParams) params, random);
    }

    public KeyPair generateKeyPair()
    {
      if (params == null)
        params = Groups.dsa(size);
      if (params == null)
        params = Generated.dsa(size, random());
      BigInteger x = Big.below(params[1], random());
      BigInteger y = Big.power(params[2], x, params[0]);
      return new KeyPair(new DsaKey.Public(params[0], params[1], params[2], y),
                         new DsaKey.Private(params[0], params[1], params[2], x));
    }
  }

  public static final class Dh extends Pairs
  {
    private BigInteger p, g;
    private int l;

    public Dh()
    {
    }

    public void initialize(int size, SecureRandom random)
    {
      if (size < 512 || size > 2048 || size % 64 != 0)
        throw new InvalidParameterException("Keysize must be multiple of 64, and can only range from 512 to 2048 (inclusive)");
      this.size = size;
      this.random = random;
      p = null;
    }

    public void initialize(AlgorithmParameterSpec params, SecureRandom random) throws InvalidAlgorithmParameterException
    {
      if (! (params instanceof DHParameterSpec))
        throw new InvalidAlgorithmParameterException("Inappropriate parameter type");
      DHParameterSpec s = (DHParameterSpec) params;
      p = s.getP();
      g = s.getG();
      l = s.getL();
      if (l != 0 && l > p.bitLength())
        throw new InvalidAlgorithmParameterException("Exponent size must not be larger than modulus size");
      this.random = random;
    }

    public KeyPair generateKeyPair()
    {
      if (p == null)
        {
          l = 0;
          p = Groups.modp(size);
          g = BigInteger.valueOf(2);
          if (p == null)
            {
              BigInteger[] n = Groups.dsa(size);
              if (n == null)
                n = Generated.dsa(size, random());
              p = n[0];
              g = n[2];
            }
        }
      // Longer ones are not safer, but take longer
      int bits = l != 0 ? l : Math.min(p.bitLength() - 1, p.bitLength() <= 1024 ? 256 : 384);
      BigInteger limit = p.subtract(BigInteger.valueOf(2));
      BigInteger x;
      do
        x = Big.random(bits, random());
      while (x.signum() == 0 || x.compareTo(limit) > 0);
      return new KeyPair(new DhKey.Public(p, g, l, Big.power(g, x, p)), new DhKey.Private(p, g, l, x));
    }
  }
}
