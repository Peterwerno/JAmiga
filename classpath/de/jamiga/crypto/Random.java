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

package de.jamiga.crypto;

import java.security.SecureRandomSpi;

/**
 * "SHA1PRNG", which gives the same numbers after setSeed() as the one of
 * Sun: some programs make keys from passwords with it. Without setSeed()
 * it starts with a random number of the library.
 */
public class Random extends SecureRandomSpi implements java.io.Serializable
{
  private static final long serialVersionUID = 1L;

  private byte[] state;
  private byte[] rest;
  private int used;

  public Random()
  {
  }

  /** The library has 32 bytes at a time */
  static byte[] seed(int length)
  {
    byte[] result = new byte[length];
    byte[] some = new byte[32];
    for (int i = 0; i < length; i += 32)
      {
        Native.seed(some);
        System.arraycopy(some, 0, result, i, Math.min(32, length - i));
      }
    return result;
  }

  protected synchronized void engineSetSeed(byte[] seed)
  {
    Digest sha = new Digest.SHA1();
    if (state != null)
      sha.engineUpdate(state, 0, 20);
    // (what is left of the last 20 bytes comes first, as with Sun's)
    state = sha.of(seed);
  }

  protected synchronized void engineNextBytes(byte[] result)
  {
    if (state == null)
      state = new Digest.SHA1().of(seed(32));
    int at = 0;
    while (at < result.length)
      {
        if (rest == null)
          {
            rest = new Digest.SHA1().of(state);
            int carry = 1;
            boolean changed = false;
            for (int i = 0; i < 20; i++)
              {
                carry += state[i] + rest[i];
                changed |= state[i] != (byte) carry;
                state[i] = (byte) carry;
                carry >>= 8;
              }
            if (! changed)
              state[0]++;
            used = 0;
          }
        int n = Math.min(20 - used, result.length - at);
        System.arraycopy(rest, used, result, at, n);
        java.util.Arrays.fill(rest, used, used + n, (byte) 0);
        at += n;
        used += n;
        if (used == 20)
          rest = null;
      }
  }

  protected byte[] engineGenerateSeed(int length)
  {
    return seed(length);
  }

  /** For new SecureRandom(): here setSeed() only adds to the random number at the start */
  public static final class Seeded extends Random
  {
    private static final long serialVersionUID = 1L;

    private boolean ready;

    public Seeded()
    {
    }

    protected synchronized void engineSetSeed(byte[] seed)
    {
      if (! ready)
        super.engineSetSeed(seed(32));
      ready = true;
      super.engineSetSeed(seed);
    }
  }
}
