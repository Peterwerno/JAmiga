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

package de.jamiga.prefs;

import java.util.prefs.Preferences;
import java.util.prefs.PreferencesFactory;

/** The trees of java.util.prefs, one file each (see Store) */
public final class FileFactory implements PreferencesFactory
{
  private Preferences user;
  private Preferences system;

  public synchronized Preferences userRoot()
  {
    if (user == null)
      user = new FilePreferences(new Store("User.prefs"), true);
    return user;
  }

  public synchronized Preferences systemRoot()
  {
    if (system == null)
      system = new FilePreferences(new Store("System.prefs"), false);
    return system;
  }
}
