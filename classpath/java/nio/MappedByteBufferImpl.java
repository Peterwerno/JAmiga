/*
 * File:    classpath/java/nio/MappedByteBufferImpl.java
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
 * Public only for gnu.java.nio.channels.FileChannelImpl
 */
public final class MappedByteBufferImpl extends MappedByteBuffer
{
  private MappedByteBufferImpl(byte[] data, int base, int capacity, int limit, int position, int mark,
                               boolean readOnly, MappedData mapped)
  {
    super(data, base, capacity, limit, position, mark, readOnly, mapped);
  }

  /** mapped is null if nothing goes back to the file */
  public static MappedByteBuffer create(byte[] data, boolean readOnly, MappedData mapped)
  {
    return new MappedByteBufferImpl(data, 0, data.length, data.length, 0, -1, readOnly, mapped);
  }

  ByteBuffer copy(int base, int capacity, int limit, int position, int mark, boolean readOnly)
  {
    return new MappedByteBufferImpl(data, base, capacity, limit, position, mark, readOnly, mapped);
  }
}
