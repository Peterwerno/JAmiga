/*
 * File:    classpath/java/nio/channels/spi/AbstractSelector.java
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

import gnu.java.nio.Interrupts;

import java.io.IOException;
import java.nio.channels.SelectionKey;
import java.nio.channels.Selector;
import java.util.HashSet;
import java.util.Set;

/**
 * A selector with its cancelled keys, woken when its thread is interrupted
 */
public abstract class AbstractSelector extends Selector
{
  private final SelectorProvider provider;
  private final HashSet cancelled = new HashSet();
  private volatile boolean closed;
  private Interrupts.Target target;

  protected AbstractSelector(SelectorProvider provider)
  {
    this.provider = provider;
  }

  public final void close() throws IOException
  {
    synchronized (cancelled)
      {
        if (closed)
          return;
        closed = true;
      }
    implCloseSelector();
  }

  protected abstract void implCloseSelector() throws IOException;

  public final boolean isOpen()
  {
    return ! closed;
  }

  public final SelectorProvider provider()
  {
    return provider;
  }

  /** Synchronize on the set while using it */
  protected final Set cancelledKeys()
  {
    return cancelled;
  }

  void cancel(SelectionKey key)
  {
    synchronized (cancelled)
      {
        cancelled.add(key);
      }
  }

  protected abstract SelectionKey register(AbstractSelectableChannel channel, int ops, Object attachment);

  protected final void deregister(AbstractSelectionKey key)
  {
    key.invalidate();
    ((AbstractSelectableChannel) key.channel()).removeKey(key);
  }

  protected final void begin()
  {
    if (target == null)
      target = new Interrupts.Target()
      {
        public void interrupted(Thread thread)
        {
          wakeup();
        }
      };
    Interrupts.begin(target);
  }

  protected final void end()
  {
    Interrupts.end();
  }
}
