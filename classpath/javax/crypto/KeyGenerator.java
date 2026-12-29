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

import java.security.InvalidAlgorithmParameterException;
import java.security.NoSuchAlgorithmException;
import java.security.NoSuchProviderException;
import java.security.Provider;
import java.security.SecureRandom;
import java.security.spec.AlgorithmParameterSpec;

/** Makes random keys */
public class KeyGenerator
{
  private final KeyGeneratorSpi spi;
  private final Provider provider;
  private final String algorithm;

  protected KeyGenerator(KeyGeneratorSpi spi, Provider provider, String algorithm)
  {
    this.spi = spi;
    this.provider = provider;
    this.algorithm = algorithm;
  }

  public static final KeyGenerator getInstance(String algorithm) throws NoSuchAlgorithmException
  {
    return make(Service.of("KeyGenerator", algorithm), algorithm);
  }

  public static final KeyGenerator getInstance(String algorithm, String provider)
    throws NoSuchAlgorithmException, NoSuchProviderException
  {
    return getInstance(algorithm, Service.provider(provider));
  }

  public static final KeyGenerator getInstance(String algorithm, Provider provider) throws NoSuchAlgorithmException
  {
    return make(Service.of("KeyGenerator", algorithm, provider), algorithm);
  }

  private static KeyGenerator make(Service s, String algorithm)
  {
    return new KeyGenerator((KeyGeneratorSpi) s.spi, s.provider, algorithm);
  }

  public final Provider getProvider()
  {
    return provider;
  }

  public final String getAlgorithm()
  {
    return algorithm;
  }

  public final void init(SecureRandom random)
  {
    spi.engineInit(random);
  }

  public final void init(AlgorithmParameterSpec params) throws InvalidAlgorithmParameterException
  {
    spi.engineInit(params, null);
  }

  public final void init(AlgorithmParameterSpec params, SecureRandom random) throws InvalidAlgorithmParameterException
  {
    spi.engineInit(params, random);
  }

  public final void init(int size)
  {
    spi.engineInit(size, null);
  }

  public final void init(int size, SecureRandom random)
  {
    spi.engineInit(size, random);
  }

  public final SecretKey generateKey()
  {
    return spi.engineGenerateKey();
  }
}
