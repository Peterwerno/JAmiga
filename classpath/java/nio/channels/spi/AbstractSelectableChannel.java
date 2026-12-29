/*
 * File:    classpath/java/nio/channels/spi/AbstractSelectableChannel.java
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

import java.io.IOException;
import java.nio.channels.ClosedChannelException;
import java.nio.channels.IllegalBlockingModeException;
import java.nio.channels.SelectableChannel;
import java.nio.channels.SelectionKey;
import java.nio.channels.Selector;
import java.util.ArrayList;

/**
 * A channel with its blocking mode and its keys
 */
public abstract class AbstractSelectableChannel extends SelectableChannel
{
  private final SelectorProvider provider;
  private final Object blockingLock = new Object();
  private volatile boolean blocking = true;
  /** Also the lock for itself */
  private final ArrayList keys = new ArrayList(2);

  protected AbstractSelectableChannel(SelectorProvider provider)
  {
    this.provider = provider;
  }

  public final SelectorProvider provider()
  {
    return provider;
  }

  public final Object blockingLock()
  {
    return blockingLock;
  }

  public final boolean isBlocking()
  {
    return blocking;
  }

  public final SelectableChannel configureBlocking(boolean block) throws IOException
  {
    synchronized (blockingLock)
      {
        if (! isOpen())
          throw new ClosedChannelException();
        if (block == blocking)
          return this;
        if (block && hasValidKey())
          throw new IllegalBlockingModeException();
        implConfigureBlocking(block);
        blocking = block;
      }
    return this;
  }

  protected abstract void implConfigureBlocking(boolean block) throws IOException;

  protected final void implCloseChannel() throws IOException
  {
    Object[] old;
    synchronized (keys)
      {
        old = keys.toArray();
      }
    for (int i = 0; i < old.length; i++)
      ((SelectionKey) old[i]).cancel();
    implCloseSelectableChannel();
  }

  protected abstract void implCloseSelectableChannel() throws IOException;

  public final boolean isRegistered()
  {
    synchronized (keys)
      {
        return ! keys.isEmpty();
      }
  }

  private boolean hasValidKey()
  {
    synchronized (keys)
      {
        for (int i = 0; i < keys.size(); i++)
          if (((SelectionKey) keys.get(i)).isValid())
            return true;
      }
    return false;
  }

  public final SelectionKey keyFor(Selector selector)
  {
    synchronized (keys)
      {
        for (int i = 0; i < keys.size(); i++)
          {
            SelectionKey key = (SelectionKey) keys.get(i);
            if (key.selector() == selector)
              return key;
          }
      }
    return null;
  }

  public final SelectionKey register(Selector selector, int ops, Object attachment)
    throws ClosedChannelException
  {
    synchronized (blockingLock)
      {
        if (! isOpen())
          throw new ClosedChannelException();
        if ((ops & ~validOps()) != 0)
          throw new IllegalArgumentException();
        if (blocking)
          throw new IllegalBlockingModeException();
        SelectionKey key = keyFor(selector);
        if (key != null)
          {
            key.interestOps(ops);
            key.attach(attachment);
            return key;
          }
        key = ((AbstractSelector) selector).register(this, ops, attachment);
        synchronized (keys)
          {
            keys.add(key);
          }
        if (! isOpen())
          key.cancel();
        return key;
      }
  }

  /** Called by AbstractSelector.deregister() */
  void removeKey(SelectionKey key)
  {
    synchronized (keys)
      {
        keys.remove(key);
      }
  }
}
