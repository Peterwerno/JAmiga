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

import java.security.spec.KeySpec;
import java.util.Arrays;
import javax.crypto.SecretKey;

/** A key that is just its bytes */
public class SecretKeySpec implements KeySpec, SecretKey
{
  private static final long serialVersionUID = 6577238317307289933L;

  private byte[] key;
  private String algorithm;

  public SecretKeySpec(byte[] key, String algorithm)
  {
    if (key == null || algorithm == null)
      throw new IllegalArgumentException("Missing argument");
    if (key.length == 0)
      throw new IllegalArgumentException("Empty key");
    this.key = (byte[]) key.clone();
    this.algorithm = algorithm;
  }

  public SecretKeySpec(byte[] key, int offset, int length, String algorithm)
  {
    if (key == null || algorithm == null)
      throw new IllegalArgumentException("Missing argument");
    if (key.length == 0)
      throw new IllegalArgumentException("Empty key");
    if (key.length - offset < length)
      throw new IllegalArgumentException("Invalid offset/length combination");
    if (length < 0)
      throw new ArrayIndexOutOfBoundsException("len is negative");
    this.key = new byte[length];
    System.arraycopy(key, offset, this.key, 0, length);
    this.algorithm = algorithm;
  }

  public String getAlgorithm()
  {
    return algorithm;
  }

  public String getFormat()
  {
    return "RAW";
  }

  public byte[] getEncoded()
  {
    return (byte[]) key.clone();
  }

  private static String name(String algorithm)
  {
    String a = algorithm.toLowerCase(java.util.Locale.ENGLISH);
    return a.equals("tripledes") ? "desede" : a;
  }

  public int hashCode()
  {
    int h = 0;
    for (int i = 1; i < key.length; i++)
      h += key[i] * i;
    return h ^ name(algorithm).hashCode();
  }

  public boolean equals(Object o)
  {
    if (o == this)
      return true;
    if (! (o instanceof SecretKey))
      return false;
    SecretKey k = (SecretKey) o;
    return name(algorithm).equals(name(k.getAlgorithm())) && Arrays.equals(key, k.getEncoded());
  }
}
