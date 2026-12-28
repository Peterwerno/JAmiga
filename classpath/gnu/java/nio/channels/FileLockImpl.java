/*
 * File:    classpath/gnu/java/nio/channels/FileLockImpl.java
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

package gnu.java.nio.channels;

import java.io.IOException;
import java.nio.channels.ClosedChannelException;
import java.nio.channels.FileLock;

/**
 * A locked part of a file
 */
final class FileLockImpl extends FileLock
{
  FileLockImpl(FileChannelImpl channel, long position, long size, boolean shared)
  {
    super(channel, position, size, shared);
  }

  public boolean isValid()
  {
    return ((FileChannelImpl) channel()).isValid(this);
  }

  public void release() throws IOException
  {
    if (! channel().isOpen())
      throw new ClosedChannelException();
    ((FileChannelImpl) channel()).release(this);
  }
}
