/*
 * File:    classpath/gnu/java/nio/SelectionKeyImpl.java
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

package gnu.java.nio;

import java.nio.channels.CancelledKeyException;
import java.nio.channels.SelectableChannel;
import java.nio.channels.SelectionKey;
import java.nio.channels.Selector;
import java.nio.channels.spi.AbstractSelectionKey;

/**
 * A channel and a selector
 */
final class SelectionKeyImpl extends AbstractSelectionKey
{
  private final SelectableChannel channel;
  private final SelectorImpl selector;
  volatile int interest;
  volatile int ready;

  SelectionKeyImpl(SelectableChannel channel, SelectorImpl selector)
  {
    this.channel = channel;
    this.selector = selector;
  }

  public SelectableChannel channel()
  {
    return channel;
  }

  public Selector selector()
  {
    return selector;
  }

  private void check()
  {
    if (! isValid())
      throw new CancelledKeyException();
  }

  public int interestOps()
  {
    check();
    return interest;
  }

  public SelectionKey interestOps(int ops)
  {
    check();
    if ((ops & ~channel.validOps()) != 0)
      throw new IllegalArgumentException();
    interest = ops;
    return this;
  }

  public int readyOps()
  {
    check();
    return ready;
  }
}
