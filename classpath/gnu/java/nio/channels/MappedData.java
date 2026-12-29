/*
 * File:    classpath/gnu/java/nio/channels/MappedData.java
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

/**
 * What all buffers of a FileChannel.map(READ_WRITE, ...) have in common. When
 * none is left the garbage collector ends this object, and then the changes
 * are written.
 */
public final class MappedData
{
  private final MappedRegion region;

  MappedData(MappedRegion region)
  {
    this.region = region;
  }

  /** These bytes were changed */
  public void changed(int from, int count)
  {
    MappedRegion r = region;
    // (most often a neighbour of the last one, or the same)
    if (count == 0 || from >= r.from && from + count <= r.to)
      return;
    synchronized (r)
      {
        if (from < r.from)
          r.from = from;
        if (from + count > r.to)
          r.to = from + count;
      }
  }

  public void force()
  {
    region.force();
  }

  protected void finalize()
  {
    region.end();
  }
}
