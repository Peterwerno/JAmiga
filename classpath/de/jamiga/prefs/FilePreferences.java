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

import java.util.prefs.AbstractPreferences;
import java.util.prefs.BackingStoreException;

/** A node of the tree; all data is in the Store */
final class FilePreferences extends AbstractPreferences
{
  private final Store store;
  private final boolean user;
  /** "" for the root, else as absolutePath() */
  private final String path;

  /** The root */
  FilePreferences(Store store, boolean user)
  {
    super(null, "");
    this.store = store;
    this.user = user;
    path = "";
  }

  private FilePreferences(FilePreferences parent, String name)
  {
    super(parent, name);
    store = parent.store;
    user = parent.user;
    path = parent.path + "/" + name;
    newNode = store.addNode(path);
  }

  public boolean isUserNode()
  {
    return user;
  }

  protected String[] childrenNamesSpi() throws BackingStoreException
  {
    return store.children(path);
  }

  protected AbstractPreferences childSpi(String name)
  {
    return new FilePreferences(this, name);
  }

  protected String[] keysSpi() throws BackingStoreException
  {
    return store.keys(path);
  }

  protected String getSpi(String key)
  {
    return store.get(path, key);
  }

  protected void putSpi(String key, String value)
  {
    store.put(path, key, value);
  }

  protected void removeSpi(String key)
  {
    store.put(path, key, null);
  }

  protected void removeNodeSpi() throws BackingStoreException
  {
    store.removeNode(path);
  }

  // The file holds all nodes, so there is nothing left to do for the children

  protected void flushSpi() throws BackingStoreException
  {
    store.write();
  }

  protected void syncSpi() throws BackingStoreException
  {
    store.sync();
  }

  public void flush() throws BackingStoreException
  {
    flushSpi();
  }

  public void sync() throws BackingStoreException
  {
    synchronized (lock)
      {
        if (isRemoved())
          throw new IllegalStateException("Node removed");
      }
    syncSpi();
  }
}
