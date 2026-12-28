/*
 * File:    classpath/java/nio/channels/spi/AbstractSelectionKey.java
 * Project: JAmiga
 *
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
 *
 */

package java.nio.channels.spi;

import java.nio.channels.SelectionKey;

/**
 * A key that can be cancelled
 */
public abstract class AbstractSelectionKey extends SelectionKey
{
  private volatile boolean cancelled;

  protected AbstractSelectionKey()
  {
  }

  public final boolean isValid()
  {
    return ! cancelled;
  }

  public final void cancel()
  {
    synchronized (this)
      {
        if (cancelled)
          return;
        cancelled = true;
      }
    ((AbstractSelector) selector()).cancel(this);
  }

  /** The selector was closed */
  void invalidate()
  {
    cancelled = true;
  }
}
