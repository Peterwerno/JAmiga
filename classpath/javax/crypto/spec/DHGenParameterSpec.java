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

package javax.crypto.spec;

import java.security.spec.AlgorithmParameterSpec;

/** How large the new numbers for Diffie-Hellman should be */
public class DHGenParameterSpec implements AlgorithmParameterSpec
{
  private final int primeSize;
  private final int exponentSize;

  public DHGenParameterSpec(int primeSize, int exponentSize)
  {
    this.primeSize = primeSize;
    this.exponentSize = exponentSize;
  }

  public int getPrimeSize()
  {
    return primeSize;
  }

  public int getExponentSize()
  {
    return exponentSize;
  }
}
