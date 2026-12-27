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
import java.util.ArrayList;
import java.util.Enumeration;
import java.util.HashMap;
import java.util.StringTokenizer;
import java.util.jar.Attributes;
import java.util.jar.JarFile;
import java.util.jar.Manifest;

/**
 * The packages on JAmiga's class path and what the manifests of the JAR
 * files say about them, for java.lang.Package. Few programs ask for this, so
 * the JAR files are read again here when the first one does.
 */
public final class ClassPathPackages
{
  /** The order of what find() returns, as in the constructor of Package */
  private static final Attributes.Name[] NAMES = {
    Attributes.Name.SPECIFICATION_TITLE, Attributes.Name.SPECIFICATION_VENDOR,
    Attributes.Name.SPECIFICATION_VERSION, Attributes.Name.IMPLEMENTATION_TITLE,
    Attributes.Name.IMPLEMENTATION_VENDOR, Attributes.Name.IMPLEMENTATION_VERSION
  };

  /** For the packages of JAmiga itself */
  private static final Object PLATFORM = new Object();

  /** Drawer of a package ("java/util") to PLATFORM or its Entry */
  private static HashMap packages;

  /** The drawers on the class path */
  private static ArrayList drawers;

  /** A JAR file on the class path */
  private static final class Entry
  {
    URL url;
    Manifest manifest;
  }

  private ClassPathPackages()
  {
  }

  /**
   * Looks for a package on the class path.
   *
   * @param name the name with dots
   * @return null if there is none, else title, vendor and version of the
   *         specification, the same three of the implementation (each can be
   *         null), and the URL of the JAR file if the package is sealed
   */
  public static synchronized Object[] find(String name)
  {
    if (packages == null)
      read();
    String dir = name.replace('.', '/');
    Object[] result = new Object[NAMES.length + 1];
    Object where = packages.get(dir);
    if (where == PLATFORM)
      {
        result[0] = "Java Platform API Specification";
        result[1] = System.getProperty("java.specification.vendor");
        result[2] = System.getProperty("java.specification.version");
        result[3] = "JAmiga";
        result[4] = System.getProperty("java.vendor");
        result[5] = System.getProperty("java.version");
        return result;
      }
    if (where != null)
      {
        Entry jar = (Entry) where;
        if (jar.manifest != null)
          {
            Attributes own = jar.manifest.getAttributes(dir + "/");
            Attributes main = jar.manifest.getMainAttributes();
            for (int i = 0; i < NAMES.length; i++)
              result[i] = value(own, main, NAMES[i]);
            if ("true".equalsIgnoreCase(value(own, main, Attributes.Name.SEALED)))
              result[NAMES.length] = jar.url;
          }
        return result;
      }
    for (int i = 0; i < drawers.size(); i++)
      {
        if (new File((String) drawers.get(i), dir).isDirectory())
          return result;
      }
    return null;
  }

  /** The names of all packages in JAR files and in JAmiga itself */
  public static synchronized String[] names()
  {
    if (packages == null)
      read();
    String[] names = (String[]) packages.keySet().toArray(new String[packages.size()]);
    for (int i = 0; i < names.length; i++)
      names[i] = names[i].replace('/', '.');
    return names;
  }

  private static String value(Attributes own, Attributes main, Attributes.Name name)
  {
    String value = own == null ? null : own.getValue(name);
    return value != null || main == null ? value : main.getValue(name);
  }

  private static void read()
  {
    HashMap found = new HashMap();
    drawers = new ArrayList();
    StringTokenizer path = new StringTokenizer(System.getProperty("java.class.path", ""), File.pathSeparator);
    while (path.hasMoreTokens())
      {
        String name = path.nextToken();
        // As the VM tells them apart, see src/jnienv.c
        if (name.indexOf(".jar") < 0 && name.indexOf(".zip") < 0)
          drawers.add(name);
        else if (! name.endsWith("classes.zip"))
          {
            try
              {
                readJar(new File(name), found);
              }
            catch (IOException e)
              {
                // The VM finds no classes in it either
              }
          }
      }
    byte[] list = Resources.read("JAMIGA.PKG");
    if (list != null)
      {
        StringTokenizer lines = new StringTokenizer(new String(list, 0), "\n");
        while (lines.hasMoreTokens())
          found.put(lines.nextToken(), PLATFORM);
      }
    packages = found;
  }

  private static void readJar(File file, HashMap found) throws IOException
  {
    JarFile jar = new JarFile(file, false);
    try
      {
        Entry entry = new Entry();
        entry.url = file.toURL();
        entry.manifest = jar.getManifest();
        Enumeration e = jar.entries();
        while (e.hasMoreElements())
          {
            String name = e.nextElement().toString();
            int slash = name.lastIndexOf('/');
            if (slash > 0 && name.endsWith(".class"))
              {
                name = name.substring(0, slash);
                if (! found.containsKey(name))
                  found.put(name, entry);
              }
          }
      }
    finally
      {
        jar.close();
      }
  }
}
