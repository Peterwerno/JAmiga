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
import java.security.InvalidKeyException;
import java.security.Key;
import java.security.NoSuchAlgorithmException;
import java.security.NoSuchProviderException;
import java.security.Provider;
import java.security.SecureRandom;
import java.security.spec.AlgorithmParameterSpec;

/** Two or more partners make the same secret, though everybody may listen */
public class KeyAgreement
{
  private final KeyAgreementSpi spi;
  private final Provider provider;
  private final String algorithm;

  protected KeyAgreement(KeyAgreementSpi spi, Provider provider, String algorithm)
  {
    this.spi = spi;
    this.provider = provider;
    this.algorithm = algorithm;
  }

  public static final KeyAgreement getInstance(String algorithm) throws NoSuchAlgorithmException
  {
    return make(Service.of("KeyAgreement", algorithm), algorithm);
  }

  public static final KeyAgreement getInstance(String algorithm, String provider)
    throws NoSuchAlgorithmException, NoSuchProviderException
  {
    return getInstance(algorithm, Service.provider(provider));
  }

  public static final KeyAgreement getInstance(String algorithm, Provider provider) throws NoSuchAlgorithmException
  {
    return make(Service.of("KeyAgreement", algorithm, provider), algorithm);
  }

  private static KeyAgreement make(Service s, String algorithm)
  {
    return new KeyAgreement((KeyAgreementSpi) s.spi, s.provider, algorithm);
  }

  public final Provider getProvider()
  {
    return provider;
  }

  public final String getAlgorithm()
  {
    return algorithm;
  }

  public final void init(Key key) throws InvalidKeyException
  {
    spi.engineInit(key, null);
  }

  public final void init(Key key, SecureRandom random) throws InvalidKeyException
  {
    spi.engineInit(key, random);
  }

  public final void init(Key key, AlgorithmParameterSpec params)
    throws InvalidKeyException, InvalidAlgorithmParameterException
  {
    spi.engineInit(key, params, null);
  }

  public final void init(Key key, AlgorithmParameterSpec params, SecureRandom random)
    throws InvalidKeyException, InvalidAlgorithmParameterException
  {
    spi.engineInit(key, params, random);
  }

  public final Key doPhase(Key key, boolean last) throws InvalidKeyException, IllegalStateException
  {
    return spi.engineDoPhase(key, last);
  }

  public final byte[] generateSecret() throws IllegalStateException
  {
    return spi.engineGenerateSecret();
  }

  public final int generateSecret(byte[] secret, int offset) throws IllegalStateException, ShortBufferException
  {
    return spi.engineGenerateSecret(secret, offset);
  }

  public final SecretKey generateSecret(String algorithm)
    throws IllegalStateException, NoSuchAlgorithmException, InvalidKeyException
  {
    return spi.engineGenerateSecret(algorithm);
  }
}
