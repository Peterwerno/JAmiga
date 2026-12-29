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

import gnu.java.security.Engine;
import java.lang.reflect.InvocationTargetException;
import java.security.NoSuchAlgorithmException;
import java.security.NoSuchProviderException;
import java.security.Provider;
import java.security.Security;

/** Finds the class that does the work for an algorithm */
final class Service
{
  final Object spi;
  final Provider provider;

  private Service(Object spi, Provider provider)
  {
    this.spi = spi;
    this.provider = provider;
  }

  static Provider provider(String name) throws NoSuchProviderException
  {
    if (name == null || name.length() == 0)
      throw new IllegalArgumentException("missing provider");
    Provider p = Security.getProvider(name);
    if (p == null)
      throw new NoSuchProviderException("no such provider: " + name);
    return p;
  }

  static Service of(String type, String algorithm, Provider provider) throws NoSuchAlgorithmException
  {
    if (algorithm == null)
      throw new NullPointerException("null algorithm name");
    if (provider == null)
      throw new IllegalArgumentException("missing provider");
    try
      {
        return new Service(Engine.getInstance(type, algorithm.trim(), provider), provider);
      }
    catch (InvocationTargetException e)
      {
        throw new NoSuchAlgorithmException(algorithm + ": " + e.getTargetException());
      }
    catch (NoSuchAlgorithmException e)
      {
        throw new NoSuchAlgorithmException("no such algorithm: " + algorithm + " for provider "
                                           + provider.getName());
      }
  }

  static Service of(String type, String algorithm) throws NoSuchAlgorithmException
  {
    if (algorithm == null)
      throw new NullPointerException("null algorithm name");
    Provider[] all = Security.getProviders();
    for (int i = 0; i < all.length; i++)
      try
        {
          return of(type, algorithm, all[i]);
        }
      catch (NoSuchAlgorithmException e)
        {
          // the next one
        }
    throw new NoSuchAlgorithmException("Algorithm " + algorithm + " not available");
  }
}
