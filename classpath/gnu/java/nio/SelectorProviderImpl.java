/*
 * File:    classpath/gnu/java/nio/SelectorProviderImpl.java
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

import java.io.IOException;
import java.nio.channels.DatagramChannel;
import java.nio.channels.Pipe;
import java.nio.channels.ServerSocketChannel;
import java.nio.channels.SocketChannel;
import java.nio.channels.spi.AbstractSelector;
import java.nio.channels.spi.SelectorProvider;

/**
 * Makes the channels and selectors
 */
public class SelectorProviderImpl extends SelectorProvider
{
  public SelectorProviderImpl()
  {
  }

  public DatagramChannel openDatagramChannel() throws IOException
  {
    return new DatagramChannelImpl(this);
  }

  public Pipe openPipe() throws IOException
  {
    return new PipeImpl(this);
  }

  public AbstractSelector openSelector() throws IOException
  {
    return new SelectorImpl(this);
  }

  public ServerSocketChannel openServerSocketChannel() throws IOException
  {
    return new ServerSocketChannelImpl(this);
  }

  public SocketChannel openSocketChannel() throws IOException
  {
    return new SocketChannelImpl(this);
  }
}
