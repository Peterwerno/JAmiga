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

/** A password, from which a key is made */
public class PBEKeySpec implements KeySpec
{
  private char[] password;
  private byte[] salt;
  private int count;
  private int length;

  public PBEKeySpec(char[] password)
  {
    this.password = password == null ? new char[0] : (char[]) password.clone();
  }

  public PBEKeySpec(char[] password, byte[] salt, int count)
  {
    this(password);
    if (salt == null)
      throw new NullPointerException("the salt parameter must be non-null");
    if (salt.length == 0)
      throw new IllegalArgumentException("the salt parameter must not be empty");
    if (count <= 0)
      throw new IllegalArgumentException("invalid iterationCount value");
    this.salt = (byte[]) salt.clone();
    this.count = count;
  }

  /** @param length of the key in bits */
  public PBEKeySpec(char[] password, byte[] salt, int count, int length)
  {
    this(password, salt, count);
    if (length <= 0)
      throw new IllegalArgumentException("invalid keyLength value");
    this.length = length;
  }

  public final void clearPassword()
  {
    if (password != null)
      java.util.Arrays.fill(password, ' ');
    password = null;
  }

  public final char[] getPassword()
  {
    if (password == null)
      throw new IllegalStateException("password has been cleared");
    return (char[]) password.clone();
  }

  public final byte[] getSalt()
  {
    return salt == null ? null : (byte[]) salt.clone();
  }

  public final int getIterationCount()
  {
    return count;
  }

  public final int getKeyLength()
  {
    return length;
  }
}
