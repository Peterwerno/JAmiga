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

package de.jamiga.io;

import java.io.File;
import java.io.IOException;
import java.net.URL;
import java.security.AllPermission;
import java.security.CodeSource;
import java.security.Permissions;
import java.security.ProtectionDomain;
import java.security.cert.Certificate;
import java.util.StringTokenizer;
import java.util.zip.ZipFile;

/**
 * Where a class of the program comes from: programs look for their own files
 * next to their JAR this way.
 */
public final class CodeLocation
{
  private CodeLocation()
  {
  }

  /** The domain of a class that the VM found on the class path, null: a class of the library */
  public static ProtectionDomain find(Class c)
  {
    if (c.isPrimitive() || c.isArray())
      return null;
    ClassLoader loader = c.getClassLoader();
    if (loader != null && loader != ClassLoader.getSystemClassLoader())
      return null;
    String name = c.getName().replace('.', '/') + ".class";
    StringTokenizer t = new StringTokenizer(System.getProperty("java.class.path", ""),
                                            File.pathSeparator);
    while (t.hasMoreTokens())
      {
        File entry = new File(t.nextToken());
        try
          {
            if (! has(entry, name))
              continue;
            Permissions all = new Permissions();
            all.add(new AllPermission());
            URL url = entry.toURL();
            return new ProtectionDomain(new CodeSource(url, (Certificate[]) null), all);
          }
        catch (IOException e)
          {
            // not a JAR: the next one
          }
      }
    return null;
  }

  private static boolean has(File entry, String name) throws IOException
  {
    if (entry.isDirectory())
      return new File(entry, name).isFile();
    if (! entry.isFile())
      return false;
    ZipFile zip = new ZipFile(entry);
    try
      {
        return zip.getEntry(name) != null;
      }
    finally
      {
        zip.close();
      }
  }
}
