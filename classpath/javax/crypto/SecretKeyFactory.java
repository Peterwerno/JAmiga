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

import java.security.InvalidKeyException;
import java.security.NoSuchAlgorithmException;
import java.security.NoSuchProviderException;
import java.security.Provider;
import java.security.spec.InvalidKeySpecException;
import java.security.spec.KeySpec;

/** Makes keys from data or passwords */
public class SecretKeyFactory
{
  private final SecretKeyFactorySpi spi;
  private final Provider provider;
  private final String algorithm;

  protected SecretKeyFactory(SecretKeyFactorySpi spi, Provider provider, String algorithm)
  {
    this.spi = spi;
    this.provider = provider;
    this.algorithm = algorithm;
  }

  public static final SecretKeyFactory getInstance(String algorithm) throws NoSuchAlgorithmException
  {
    return make(Service.of("SecretKeyFactory", algorithm), algorithm);
  }

  public static final SecretKeyFactory getInstance(String algorithm, String provider)
    throws NoSuchAlgorithmException, NoSuchProviderException
  {
    return getInstance(algorithm, Service.provider(provider));
  }

  public static final SecretKeyFactory getInstance(String algorithm, Provider provider) throws NoSuchAlgorithmException
  {
    return make(Service.of("SecretKeyFactory", algorithm, provider), algorithm);
  }

  private static SecretKeyFactory make(Service s, String algorithm)
  {
    return new SecretKeyFactory((SecretKeyFactorySpi) s.spi, s.provider, algorithm);
  }

  public final Provider getProvider()
  {
    return provider;
  }

  public final String getAlgorithm()
  {
    return algorithm;
  }

  public final SecretKey generateSecret(KeySpec spec) throws InvalidKeySpecException
  {
    return spi.engineGenerateSecret(spec);
  }

  public final KeySpec getKeySpec(SecretKey key, Class type) throws InvalidKeySpecException
  {
    return spi.engineGetKeySpec(key, type);
  }

  public final SecretKey translateKey(SecretKey key) throws InvalidKeyException
  {
    return spi.engineTranslateKey(key);
  }
}
