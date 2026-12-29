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
import java.security.spec.AlgorithmParameterSpec;

/** A checksum that only those who have the key can make */
public class Mac implements Cloneable
{
  private MacSpi spi;
  private final Provider provider;
  private final String algorithm;
  private boolean ready;

  protected Mac(MacSpi spi, Provider provider, String algorithm)
  {
    this.spi = spi;
    this.provider = provider;
    this.algorithm = algorithm;
  }

  public static final Mac getInstance(String algorithm) throws NoSuchAlgorithmException
  {
    return make(Service.of("Mac", algorithm), algorithm);
  }

  public static final Mac getInstance(String algorithm, String provider)
    throws NoSuchAlgorithmException, NoSuchProviderException
  {
    return getInstance(algorithm, Service.provider(provider));
  }

  public static final Mac getInstance(String algorithm, Provider provider) throws NoSuchAlgorithmException
  {
    return make(Service.of("Mac", algorithm, provider), algorithm);
  }

  private static Mac make(Service s, String algorithm)
  {
    return new Mac((MacSpi) s.spi, s.provider, algorithm);
  }

  public final Provider getProvider()
  {
    return provider;
  }

  public final String getAlgorithm()
  {
    return algorithm;
  }

  private void check()
  {
    if (! ready)
      throw new IllegalStateException("MAC not initialized");
  }

  public final int getMacLength()
  {
    return spi.engineGetMacLength();
  }

  public final void init(Key key) throws InvalidKeyException
  {
    try
      {
        spi.engineInit(key, null);
      }
    catch (InvalidAlgorithmParameterException e)
      {
        throw new InvalidKeyException("init() failed: " + e.getMessage());
      }
    ready = true;
  }

  public final void init(Key key, AlgorithmParameterSpec params)
    throws InvalidKeyException, InvalidAlgorithmParameterException
  {
    spi.engineInit(key, params);
    ready = true;
  }

  public final void update(byte input) throws IllegalStateException
  {
    check();
    spi.engineUpdate(input);
  }

  public final void update(byte[] input) throws IllegalStateException
  {
    check();
    if (input != null)
      spi.engineUpdate(input, 0, input.length);
  }

  public final void update(byte[] input, int offset, int length) throws IllegalStateException
  {
    check();
    if (input == null)
      return;
    if (offset < 0 || length < 0 || length > input.length - offset)
      throw new IllegalArgumentException("Bad arguments");
    spi.engineUpdate(input, offset, length);
  }

  public final byte[] doFinal() throws IllegalStateException
  {
    check();
    byte[] mac = spi.engineDoFinal();
    spi.engineReset();
    return mac;
  }

  public final void doFinal(byte[] output, int offset) throws ShortBufferException, IllegalStateException
  {
    check();
    int length = getMacLength();
    if (output == null || output.length - offset < length)
      throw new ShortBufferException("Cannot store MAC in output buffer");
    System.arraycopy(doFinal(), 0, output, offset, length);
  }

  public final byte[] doFinal(byte[] input) throws IllegalStateException
  {
    update(input);
    return doFinal();
  }

  public final void reset()
  {
    spi.engineReset();
  }

  public final Object clone() throws CloneNotSupportedException
  {
    Mac m = (Mac) super.clone();
    m.spi = (MacSpi) spi.clone();
    return m;
  }
}
