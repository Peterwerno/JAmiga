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

import java.math.BigInteger;
import java.security.spec.AlgorithmParameterSpec;

/** The numbers that both partners of Diffie-Hellman use */
public class DHParameterSpec implements AlgorithmParameterSpec
{
  private final BigInteger p;
  private final BigInteger g;
  private final int l;

  public DHParameterSpec(BigInteger p, BigInteger g)
  {
    this(p, g, 0);
  }

  /** @param l bits of the private numbers */
  public DHParameterSpec(BigInteger p, BigInteger g, int l)
  {
    this.p = p;
    this.g = g;
    this.l = l;
  }

  public BigInteger getP()
  {
    return p;
  }

  public BigInteger getG()
  {
    return g;
  }

  public int getL()
  {
    return l;
  }
}
