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

package org.jamiga.io;

import java.net.MalformedURLException;
import java.net.URL;

/**
 * Resources (any file, e.g. .properties) on JAmiga's class path, which is
 * the boot class path as well. ClassLoader.getResource() gives them as
 * "jres:/name" URLs (see gnu.java.net.protocol.jres.Handler).
 */
public final class Resources
{
  private Resources()
  {
  }

  /** The bytes of a resource, or null if there is none */
  public static native byte[] read(String name);

  /** A jres: URL for the resource, or null if there is none */
  public static URL find(String name)
  {
    while (name.startsWith("/"))
      name = name.substring(1);
    if (read(name) == null)
      return null;
    try
      {
        return new URL("jres", "", -1, "/" + name,
                       new gnu.java.net.protocol.jres.Handler());
      }
    catch (MalformedURLException e)
      {
        return null;
      }
  }
}
