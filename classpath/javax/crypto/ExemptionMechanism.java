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

import java.security.AlgorithmParameters;
import java.security.InvalidAlgorithmParameterException;
import java.security.InvalidKeyException;
import java.security.Key;
import java.security.NoSuchAlgorithmException;
import java.security.NoSuchProviderException;
import java.security.Provider;
import java.security.spec.AlgorithmParameterSpec;

/** Key recovery and the like, for the export rules of old: no provider has any */
public class ExemptionMechanism
{
  private final ExemptionMechanismSpi spi;
  private final Provider provider;
  private final String name;
  private Key key;
  private boolean done;

  protected ExemptionMechanism(ExemptionMechanismSpi spi, Provider provider, String name)
  {
    this.spi = spi;
    this.provider = provider;
    this.name = name;
  }

  public static final ExemptionMechanism getInstance(String name) throws NoSuchAlgorithmException
  {
    return make(Service.of("ExemptionMechanism", name), name);
  }

  public static final ExemptionMechanism getInstance(String name, String provider)
    throws NoSuchAlgorithmException, NoSuchProviderException
  {
    return getInstance(name, Service.provider(provider));
  }

  public static final ExemptionMechanism getInstance(String name, Provider provider) throws NoSuchAlgorithmException
  {
    return make(Service.of("ExemptionMechanism", name, provider), name);
  }

  private static ExemptionMechanism make(Service s, String name)
  {
    return new ExemptionMechanism((ExemptionMechanismSpi) s.spi, s.provider, name);
  }

  public final Provider getProvider()
  {
    return provider;
  }

  public final String getName()
  {
    return name;
  }

  private void check()
  {
    if (key == null)
      throw new IllegalStateException("ExemptionMechanism not initialized");
  }

  public final boolean isCryptoAllowed(Key key) throws ExemptionMechanismException
  {
    return done && key.equals(this.key);
  }

  public final int getOutputSize(int length) throws IllegalStateException
  {
    check();
    if (length < 0)
      throw new IllegalArgumentException("Input size must be equal to or greater than zero");
    return spi.engineGetOutputSize(length);
  }

  public final void init(Key key) throws InvalidKeyException, ExemptionMechanismException
  {
    done = false;
    spi.engineInit(key);
    this.key = key;
  }

  public final void init(Key key, AlgorithmParameterSpec params)
    throws InvalidKeyException, InvalidAlgorithmParameterException, ExemptionMechanismException
  {
    done = false;
    spi.engineInit(key, params);
    this.key = key;
  }

  public final void init(Key key, AlgorithmParameters params)
    throws InvalidKeyException, InvalidAlgorithmParameterException, ExemptionMechanismException
  {
    done = false;
    spi.engineInit(key, params);
    this.key = key;
  }

  public final byte[] genExemptionBlob() throws IllegalStateException, ExemptionMechanismException
  {
    check();
    byte[] blob = spi.engineGenExemptionBlob();
    done = true;
    return blob;
  }

  public final int genExemptionBlob(byte[] output)
    throws IllegalStateException, ShortBufferException, ExemptionMechanismException
  {
    return genExemptionBlob(output, 0);
  }

  public final int genExemptionBlob(byte[] output, int offset)
    throws IllegalStateException, ShortBufferException, ExemptionMechanismException
  {
    check();
    int n = spi.engineGenExemptionBlob(output, offset);
    done = true;
    return n;
  }

  protected void finalize()
  {
    key = null;
  }
}
