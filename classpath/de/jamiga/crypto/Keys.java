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

import java.io.IOException;
import java.math.BigInteger;
import java.security.InvalidKeyException;
import java.security.Key;
import java.security.KeyFactorySpi;
import java.security.PrivateKey;
import java.security.PublicKey;
import java.security.interfaces.DSAPrivateKey;
import java.security.interfaces.DSAPublicKey;
import java.security.interfaces.RSAPrivateCrtKey;
import java.security.interfaces.RSAPrivateKey;
import java.security.interfaces.RSAPublicKey;
import java.security.spec.DSAPrivateKeySpec;
import java.security.spec.DSAPublicKeySpec;
import java.security.spec.InvalidKeySpecException;
import java.security.spec.KeySpec;
import java.security.spec.PKCS8EncodedKeySpec;
import java.security.spec.RSAPrivateCrtKeySpec;
import java.security.spec.RSAPrivateKeySpec;
import java.security.spec.RSAPublicKeySpec;
import java.security.spec.X509EncodedKeySpec;
import javax.crypto.interfaces.DHPrivateKey;
import javax.crypto.interfaces.DHPublicKey;
import javax.crypto.spec.DHPrivateKeySpec;
import javax.crypto.spec.DHPublicKeySpec;

/** Makes keys from data and data from keys */
public abstract class Keys extends KeyFactorySpi
{
  /** null: any, from its encoded form */
  private final String algorithm;

  Keys(String algorithm)
  {
    this.algorithm = algorithm;
  }

  // --- encoded keys ---

  /** Returns null for an algorithm that is not known here */
  static PublicKey decodePublic(byte[] data) throws InvalidKeyException
  {
    try
      {
        Der key = new Der(data).sequence();
        Der id = key.sequence();
        String oid = id.oid();
        boolean rsa = oid.equals(RsaKey.OID);
        boolean dsa = oid.equals(DsaKey.OID) || oid.equals("1.3.14.3.2.12");
        boolean dh = oid.equals(DhKey.OID);
        if (! rsa && ! dsa && ! dh)
          return null;
        Der value = new Der(key.bits());
        if (rsa)
          {
            Der k = value.sequence();
            return new RsaKey.Public(positive(k.integer()), positive(k.integer()));
          }
        Der params = id.peek() == Der.SEQUENCE ? id.sequence() : null;
        if (dsa)
          return params == null ? new DsaKey.Public(null, null, null, value.integer())
            : new DsaKey.Public(params.integer(), params.integer(), params.integer(), value.integer());
        if (params == null)
          throw new InvalidKeyException("Parameters missing");
        return new DhKey.Public(params.integer(), params.integer(), params.more() ? params.integer().intValue() : 0,
                                value.integer());
      }
    catch (IOException e)
      {
        throw new InvalidKeyException("invalid key format: " + e.getMessage());
      }
  }

  private static BigInteger positive(BigInteger b)
  {
    // (some old programs forget the zero in front)
    return b.signum() < 0 ? new BigInteger(1, b.toByteArray()) : b;
  }

  static PrivateKey decodePrivate(byte[] data) throws InvalidKeyException
  {
    try
      {
        Der key = new Der(data).sequence();
        key.integer();
        Der id = key.sequence();
        String oid = id.oid();
        Der value = new Der(key.octets());
        if (oid.equals(RsaKey.OID))
          {
            Der k = value.sequence();
            k.integer();
            BigInteger n = k.integer();
            BigInteger e = k.integer();
            BigInteger d = k.integer();
            BigInteger p = k.integer();
            return p.signum() == 0 ? new RsaKey.Private(n, d)
              : new RsaKey.Crt(n, e, d, p, k.integer(), k.integer(), k.integer(), k.integer());
          }
        boolean dsa = oid.equals(DsaKey.OID) || oid.equals("1.3.14.3.2.12");
        if (! dsa && ! oid.equals(DhKey.OID))
          return null;
        Der params = id.sequence();
        if (dsa)
          return new DsaKey.Private(params.integer(), params.integer(), params.integer(), value.integer());
        return new DhKey.Private(params.integer(), params.integer(), params.more() ? params.integer().intValue() : 0,
                                 value.integer());
      }
    catch (IOException e)
      {
        throw new InvalidKeyException("invalid key format: " + e.getMessage());
      }
  }

  // --- KeyFactorySpi ---

  private Key check(Key key) throws InvalidKeySpecException
  {
    if (key == null || algorithm != null && ! algorithm.equals(key.getAlgorithm()))
      throw new InvalidKeySpecException("Not a key for " + (algorithm == null ? "RSA, DSA or DH" : algorithm));
    return key;
  }

  protected PublicKey engineGeneratePublic(KeySpec spec) throws InvalidKeySpecException
  {
    if (spec instanceof X509EncodedKeySpec)
      try
        {
          return (PublicKey) check(decodePublic(((X509EncodedKeySpec) spec).getEncoded()));
        }
      catch (InvalidKeyException e)
        {
          throw new InvalidKeySpecException(e.toString());
        }
    PublicKey key = open(spec);
    if (key == null)
      throw new InvalidKeySpecException("Inappropriate key specification");
    return key;
  }

  protected PrivateKey engineGeneratePrivate(KeySpec spec) throws InvalidKeySpecException
  {
    if (spec instanceof PKCS8EncodedKeySpec)
      try
        {
          return (PrivateKey) check(decodePrivate(((PKCS8EncodedKeySpec) spec).getEncoded()));
        }
      catch (InvalidKeyException e)
        {
          throw new InvalidKeySpecException(e.toString());
        }
    PrivateKey key = secret(spec);
    if (key == null)
      throw new InvalidKeySpecException("Inappropriate key specification");
    return key;
  }

  PublicKey open(KeySpec spec)
  {
    return null;
  }

  PrivateKey secret(KeySpec spec)
  {
    return null;
  }

  /** For a class of java.security.spec or javax.crypto.spec; null: not possible */
  KeySpec spec(Key key, Class type)
  {
    return null;
  }

  protected KeySpec engineGetKeySpec(Key key, Class type) throws InvalidKeySpecException
  {
    KeySpec spec = null;
    if (key instanceof PublicKey && type.isAssignableFrom(X509EncodedKeySpec.class))
      spec = new X509EncodedKeySpec(key.getEncoded());
    else if (key instanceof PrivateKey && type.isAssignableFrom(PKCS8EncodedKeySpec.class))
      spec = new PKCS8EncodedKeySpec(key.getEncoded());
    else
      spec = spec(key, type);
    if (spec == null)
      throw new InvalidKeySpecException("Inappropriate key specification");
    return spec;
  }

  protected Key engineTranslateKey(Key key) throws InvalidKeyException
  {
    if (key instanceof EncodedKey && (algorithm == null || algorithm.equals(key.getAlgorithm())))
      return key;
    try
      {
        if (key instanceof PublicKey)
          return check(decodePublic(key.getEncoded()));
        if (key instanceof PrivateKey)
          return check(decodePrivate(key.getEncoded()));
      }
    catch (InvalidKeySpecException e)
      {
        throw new InvalidKeyException(e.getMessage());
      }
    throw new InvalidKeyException("Wrong algorithm type");
  }

  public static final class Any extends Keys
  {
    public Any()
    {
      super(null);
    }
  }

  public static final class Rsa extends Keys
  {
    public Rsa()
    {
      super("RSA");
    }

    PublicKey open(KeySpec spec)
    {
      if (! (spec instanceof RSAPublicKeySpec))
        return null;
      RSAPublicKeySpec s = (RSAPublicKeySpec) spec;
      return new RsaKey.Public(s.getModulus(), s.getPublicExponent());
    }

    PrivateKey secret(KeySpec spec)
    {
      if (spec instanceof RSAPrivateCrtKeySpec)
        {
          RSAPrivateCrtKeySpec s = (RSAPrivateCrtKeySpec) spec;
          return new RsaKey.Crt(s.getModulus(), s.getPublicExponent(), s.getPrivateExponent(), s.getPrimeP(),
                                s.getPrimeQ(), s.getPrimeExponentP(), s.getPrimeExponentQ(), s.getCrtCoefficient());
        }
      if (! (spec instanceof RSAPrivateKeySpec))
        return null;
      RSAPrivateKeySpec s = (RSAPrivateKeySpec) spec;
      return new RsaKey.Private(s.getModulus(), s.getPrivateExponent());
    }

    KeySpec spec(Key key, Class type)
    {
      if (key instanceof RSAPublicKey && type.isAssignableFrom(RSAPublicKeySpec.class))
        {
          RSAPublicKey k = (RSAPublicKey) key;
          return new RSAPublicKeySpec(k.getModulus(), k.getPublicExponent());
        }
      if (key instanceof RSAPrivateCrtKey && type.isAssignableFrom(RSAPrivateCrtKeySpec.class))
        {
          RSAPrivateCrtKey k = (RSAPrivateCrtKey) key;
          return new RSAPrivateCrtKeySpec(k.getModulus(), k.getPublicExponent(), k.getPrivateExponent(), k.getPrimeP(),
                                          k.getPrimeQ(), k.getPrimeExponentP(), k.getPrimeExponentQ(),
                                          k.getCrtCoefficient());
        }
      if (key instanceof RSAPrivateKey && type.isAssignableFrom(RSAPrivateKeySpec.class))
        {
          RSAPrivateKey k = (RSAPrivateKey) key;
          return new RSAPrivateKeySpec(k.getModulus(), k.getPrivateExponent());
        }
      return null;
    }
  }

  public static final class Dsa extends Keys
  {
    public Dsa()
    {
      super("DSA");
    }

    PublicKey open(KeySpec spec)
    {
      if (! (spec instanceof DSAPublicKeySpec))
        return null;
      DSAPublicKeySpec s = (DSAPublicKeySpec) spec;
      return new DsaKey.Public(s.getP(), s.getQ(), s.getG(), s.getY());
    }

    PrivateKey secret(KeySpec spec)
    {
      if (! (spec instanceof DSAPrivateKeySpec))
        return null;
      DSAPrivateKeySpec s = (DSAPrivateKeySpec) spec;
      return new DsaKey.Private(s.getP(), s.getQ(), s.getG(), s.getX());
    }

    KeySpec spec(Key key, Class type)
    {
      if (key instanceof DSAPublicKey && type.isAssignableFrom(DSAPublicKeySpec.class))
        {
          DSAPublicKey k = (DSAPublicKey) key;
          return new DSAPublicKeySpec(k.getY(), k.getParams().getP(), k.getParams().getQ(), k.getParams().getG());
        }
      if (key instanceof DSAPrivateKey && type.isAssignableFrom(DSAPrivateKeySpec.class))
        {
          DSAPrivateKey k = (DSAPrivateKey) key;
          return new DSAPrivateKeySpec(k.getX(), k.getParams().getP(), k.getParams().getQ(), k.getParams().getG());
        }
      return null;
    }
  }

  public static final class Dh extends Keys
  {
    public Dh()
    {
      super("DH");
    }

    PublicKey open(KeySpec spec)
    {
      if (! (spec instanceof DHPublicKeySpec))
        return null;
      DHPublicKeySpec s = (DHPublicKeySpec) spec;
      return new DhKey.Public(s.getP(), s.getG(), 0, s.getY());
    }

    PrivateKey secret(KeySpec spec)
    {
      if (! (spec instanceof DHPrivateKeySpec))
        return null;
      DHPrivateKeySpec s = (DHPrivateKeySpec) spec;
      return new DhKey.Private(s.getP(), s.getG(), 0, s.getX());
    }

    KeySpec spec(Key key, Class type)
    {
      if (key instanceof DHPublicKey && type.isAssignableFrom(DHPublicKeySpec.class))
        {
          DHPublicKey k = (DHPublicKey) key;
          return new DHPublicKeySpec(k.getY(), k.getParams().getP(), k.getParams().getG());
        }
      if (key instanceof DHPrivateKey && type.isAssignableFrom(DHPrivateKeySpec.class))
        {
          DHPrivateKey k = (DHPrivateKey) key;
          return new DHPrivateKeySpec(k.getX(), k.getParams().getP(), k.getParams().getG());
        }
      return null;
    }
  }
}
