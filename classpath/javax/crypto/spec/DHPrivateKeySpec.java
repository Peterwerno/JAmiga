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
import java.security.spec.KeySpec;

/** A private key of Diffie-Hellman with its parameters */
public class DHPrivateKeySpec implements KeySpec
{
  private final BigInteger x;
  private final BigInteger p;
  private final BigInteger g;

  public DHPrivateKeySpec(BigInteger x, BigInteger p, BigInteger g)
  {
    this.x = x;
    this.p = p;
    this.g = g;
  }

  public BigInteger getX()
  {
    return x;
  }

  public BigInteger getP()
  {
    return p;
  }

  public BigInteger getG()
  {
    return g;
  }
}
