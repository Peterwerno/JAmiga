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

import java.io.IOException;
import java.security.AlgorithmParameters;
import java.security.NoSuchAlgorithmException;

/** Encrypted data with the name and the parameters of the cipher */
public final class KeyInfo
{
  /** Object identifiers of encryption with passwords, and their names */
  private static final String[] NAMES = {
    "1.2.840.113549.1.5.3", "PBEWithMD5AndDES",
    "1.2.840.113549.1.12.1.3", "PBEWithSHA1AndDESede",
    "1.2.840.113549.1.12.1.6", "PBEWithSHA1AndRC2_40",
    "1.3.6.1.4.1.42.2.19.1", "PBEWithMD5AndTripleDES",
    "1.2.840.113549.1.12.1.1", "PBEWithSHA1AndRC4_128",
    "1.2.840.113549.1.12.1.2", "PBEWithSHA1AndRC4_40",
    "1.2.840.113549.1.12.1.5", "PBEWithSHA1AndRC2_128",
    "1.2.840.113549.1.5.13", "PBES2",
    "1.2.840.113549.3.7", "DESede",
    "1.3.14.3.2.7", "DES",
    "2.16.840.1.101.3.4.1.2", "AES",
    "1.2.840.113549.1.1.1", "RSA",
    "1.2.840.10040.4.1", "DSA",
    "1.2.840.113549.1.3.1", "DH"
  };

  public final String name;
  public final AlgorithmParameters params;
  public final byte[] data;
  private final String oid;

  static String name(String oid)
  {
    for (int i = 0; i < NAMES.length; i += 2)
      if (NAMES[i].equals(oid))
        return NAMES[i + 1];
    return oid;
  }

  static String oid(String name) throws NoSuchAlgorithmException
  {
    for (int i = 1; i < NAMES.length; i += 2)
      if (NAMES[i].equalsIgnoreCase(name) || NAMES[i - 1].equals(name))
        return NAMES[i - 1];
    if (name.length() > 0 && Character.isDigit(name.charAt(0)) && name.indexOf('.') > 0)
      return name;
    throw new NoSuchAlgorithmException("unrecognized algorithm name: " + name);
  }

  public KeyInfo(String name, AlgorithmParameters params, byte[] data) throws NoSuchAlgorithmException
  {
    oid = oid(name);
    this.name = name(oid);
    this.params = params;
    this.data = data;
  }

  public KeyInfo(byte[] encoded) throws IOException
  {
    Der d = new Der(encoded).sequence();
    Der id = d.sequence();
    oid = id.oid();
    name = name(oid);
    AlgorithmParameters p = null;
    if (id.more() && id.peek() != Der.NULL)
      try
        {
          p = AlgorithmParameters.getInstance(name);
          p.init(id.raw());
        }
      catch (NoSuchAlgorithmException e)
        {
          // then nobody here can use them
        }
    params = p;
    data = d.octets();
    if (d.more())
      throw new IOException("overrun, bytes = " + d.rest().length);
  }

  public byte[] encode() throws IOException
  {
    return encode(oid, params == null ? Der.nothing() : params.getEncoded(), data);
  }

  static byte[] encode(String oid, byte[] params, byte[] data)
  {
    return Der.sequence(Der.sequence(Der.oid(oid), params), Der.octets(data));
  }

  /** Throws an exception if this is not a private key: then the password was wrong */
  public static void check(byte[] key) throws IOException
  {
    Der d = new Der(key).sequence();
    d.integer();
    d.sequence().oid();
    d.octets();
  }
}
