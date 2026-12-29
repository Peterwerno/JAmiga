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

package de.jamiga.ssl;

import de.jamiga.io.Resources;
import java.io.ByteArrayInputStream;
import java.io.ByteArrayOutputStream;
import java.io.FileInputStream;
import java.io.IOException;
import java.io.InputStream;

/**
 * The root certificates: whose signature is trusted. The usual ones are the
 * list of Mozilla in extra.zip, in 16 files after the first four bits of the
 * hash that Tls.issuer() has (ci/cacerts.py). A program can add its own with
 * the property de.jamiga.ssl.roots, the name of a file with certificates
 * (PEM or DER). As with the JDK, the property javax.net.ssl.trustStore names a
 * keystore whose certificates are taken instead of all others.
 */
final class Roots
{
  private static final byte[] NONE = new byte[0];

  /** The usual ones, and what the property adds */
  private static Roots standard;

  private static int lastNumber = -1;
  private static byte[] last;

  /** Own ones */
  private final byte[] own;
  /** Together with the usual ones */
  private final boolean usual;

  private Roots(byte[] own, boolean usual)
  {
    this.own = own;
    this.usual = usual;
  }

  /** Only these certificates (DER) */
  Roots(byte[][] certificates)
  {
    ByteArrayOutputStream all = new ByteArrayOutputStream();
    for (int i = 0; i < certificates.length; i++)
      add(all, certificates[i]);
    own = all.toByteArray();
    usual = false;
  }

  static synchronized Roots standard() throws IOException
  {
    if (standard == null)
      {
        String file = null;
        String store = null;
        try
          {
            store = System.getProperty("javax.net.ssl.trustStore");
            file = System.getProperty("de.jamiga.ssl.roots");
          }
        catch (SecurityException e)
          {
            // then without
          }
        if (store != null && store.length() > 0 && ! store.equals("NONE"))
          return standard = new Roots(ManagerFactory.read(store));
        standard = new Roots(file == null || file.length() == 0 ? NONE : read(file), true);
      }
    return standard;
  }

  /** The results of verify() are good for every program */
  boolean isShared()
  {
    return usual && own.length == 0;
  }

  boolean needsFile()
  {
    return usual;
  }

  /** At least all the roots with this hash */
  byte[] find(int issuer) throws IOException
  {
    if (! usual)
      return own;
    byte[] some = file(issuer >>> 28);
    if (own.length == 0)
      return some;
    byte[] all = new byte[own.length + some.length];
    System.arraycopy(own, 0, all, 0, own.length);
    System.arraycopy(some, 0, all, own.length, some.length);
    return all;
  }

  byte[] own()
  {
    return own;
  }

  private static synchronized byte[] file(int number) throws IOException
  {
    if (number != lastNumber)
      {
        String name = "de/jamiga/ssl/roots" + Integer.toHexString(number);
        byte[] data = Resources.read(name);
        if (data == null)
          throw new IOException("No " + name + " in extra.zip");
        last = data;
        lastNumber = number;
      }
    return last;
  }

  private static boolean add(ByteArrayOutputStream all, byte[] certificate)
  {
    byte[] root = Tls.makeRoot(certificate);
    if (root == null)
      return false;
    all.write(root, 0, root.length);
    return true;
  }

  private static byte[] read(String file) throws IOException
  {
    ByteArrayOutputStream data = new ByteArrayOutputStream();
    InputStream in = new FileInputStream(file);
    try
      {
        byte[] b = new byte[2048];
        int n;
        while ((n = in.read(b)) > 0)
          data.write(b, 0, n);
      }
    finally
      {
        in.close();
      }
    ByteArrayOutputStream all = new ByteArrayOutputStream();
    String text = data.toString("ISO-8859-1");
    int i = text.indexOf("-----BEGIN CERTIFICATE-----");
    boolean ok = i >= 0 || add(all, data.toByteArray());
    while (ok && i >= 0)
      {
        int end = text.indexOf("-----END", i);
        ok = end >= 0 && add(all, decode(text.substring(i + 27, end)));
        i = text.indexOf("-----BEGIN CERTIFICATE-----", i + 1);
      }
    if (! ok)
      throw new IOException("Not a certificate that JAmiga can use: " + file);
    return all.toByteArray();
  }

  /** Base 64 */
  static byte[] decode(String text)
  {
    ByteArrayOutputStream out = new ByteArrayOutputStream(text.length() * 3 / 4);
    int bits = 0, count = 0;
    for (int i = 0; i < text.length(); i++)
      {
        int v = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/".indexOf(text.charAt(i));
        if (v < 0)
          continue;
        bits = bits << 6 | v;
        count += 6;
        if (count >= 8)
          {
            count -= 8;
            out.write(bits >> count);
          }
      }
    return out.toByteArray();
  }
}
