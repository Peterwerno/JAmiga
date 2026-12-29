/*
 * File:    classpath/java/nio/MappedByteBuffer.java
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

package java.nio;

import gnu.java.nio.channels.MappedData;

/**
 * A part of a file in memory, from FileChannel.map(). AmigaOS cannot load a
 * file when it is needed, so all of it is in memory from the start, and
 * MappedData writes what was changed.
 */
public abstract class MappedByteBuffer extends ByteBuffer
{
  MappedByteBuffer(byte[] data, int base, int capacity, int limit, int position, int mark,
                   boolean readOnly, MappedData mapped)
  {
    super(data, base, capacity, limit, position, mark, readOnly, mapped);
  }

  public final MappedByteBuffer force()
  {
    if (mapped != null)
      mapped.force();
    return this;
  }

  public final boolean isLoaded()
  {
    return true;
  }

  public final MappedByteBuffer load()
  {
    return this;
  }

  public boolean isDirect()
  {
    return true;
  }
}
