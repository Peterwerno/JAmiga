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
import java.util.Arrays;

/** For RC5, which needs a provider of its own */
public class RC5ParameterSpec implements AlgorithmParameterSpec
{
  private final int version;
  private final int rounds;
  private final int wordSize;
  private final byte[] iv;

  public RC5ParameterSpec(int version, int rounds, int wordSize)
  {
    this.version = version;
    this.rounds = rounds;
    this.wordSize = wordSize;
    iv = null;
  }

  public RC5ParameterSpec(int version, int rounds, int wordSize, byte[] iv)
  {
    this(version, rounds, wordSize, iv, 0);
  }

  public RC5ParameterSpec(int version, int rounds, int wordSize, byte[] iv, int offset)
  {
    this.version = version;
    this.rounds = rounds;
    this.wordSize = wordSize;
    this.iv = RC2ParameterSpec.copy(iv, offset, 2 * (wordSize / 8));
  }

  public int getVersion()
  {
    return version;
  }

  public int getRounds()
  {
    return rounds;
  }

  public int getWordSize()
  {
    return wordSize;
  }

  /** null: none was given */
  public byte[] getIV()
  {
    return iv == null ? null : (byte[]) iv.clone();
  }

  public boolean equals(Object o)
  {
    if (! (o instanceof RC5ParameterSpec))
      return false;
    RC5ParameterSpec s = (RC5ParameterSpec) o;
    return version == s.version && rounds == s.rounds && wordSize == s.wordSize && Arrays.equals(iv, s.iv);
  }

  public int hashCode()
  {
    int h = 0;
    if (iv != null)
      for (int i = 1; i < iv.length; i++)
        h += iv[i] * i;
    return h + version + rounds + wordSize;
  }
}
