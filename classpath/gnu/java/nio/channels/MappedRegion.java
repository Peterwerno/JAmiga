/*
 * File:    classpath/gnu/java/nio/channels/MappedRegion.java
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

import java.io.File;
import java.io.IOException;
import java.util.ArrayList;

/**
 * A part of a file in memory, whose changes go back to the file: with force(),
 * before the channel reads or is closed, when no buffer is left, and at the
 * end of the program.
 */
final class MappedRegion
{
  /** All that are in use */
  private static final ArrayList regions = new ArrayList();
  private static boolean hook;

  private final byte[] data;
  private final String path;
  private final long position;
  /** null: closed */
  private FileChannelImpl channel;
  /** What was changed and is not in the file yet. MappedData sets it */
  int from = Integer.MAX_VALUE;
  int to;

  MappedRegion(FileChannelImpl channel, String path, long position, byte[] data)
  {
    this.channel = channel;
    this.path = path;
    this.position = position;
    this.data = data;
    synchronized (regions)
      {
        regions.add(this);
        if (hook)
          return;
        hook = true;
      }
    try
      {
        Runtime.getRuntime().addShutdownHook(new Thread()
        {
          public void run()
          {
            force(null);
          }
        });
      }
    catch (IllegalStateException e)
      {
        // the program is about to end
      }
  }

  /** Writes the changes of all regions of a channel, null: of all */
  static void force(FileChannelImpl channel)
  {
    Object[] all;
    synchronized (regions)
      {
        all = regions.toArray();
      }
    for (int i = 0; i < all.length; i++)
      if (channel == null || ((MappedRegion) all[i]).channel == channel)
        ((MappedRegion) all[i]).force();
  }

  /** The channel is about to be closed. The buffers can still be used */
  static void close(FileChannelImpl channel)
  {
    force(channel);
    synchronized (regions)
      {
        for (int i = 0; i < regions.size(); i++)
          {
            MappedRegion r = (MappedRegion) regions.get(i);
            if (r.channel == channel)
              r.channel = null;
          }
      }
  }

  /** The last buffer is gone */
  void end()
  {
    force();
    synchronized (regions)
      {
        regions.remove(this);
      }
  }

  void force()
  {
    int start, count;
    synchronized (this)
      {
        if (to == 0)
          return;
        start = from;
        count = to - from;
        from = Integer.MAX_VALUE;
        to = 0;
      }
    FileChannelImpl c = channel;
    try
      {
        if (c != null)
          c.writeAt(data, start, count, position + start);
        else if (new File(path).exists())
          {
            c = new FileChannelImpl(path, FileChannelImpl.READ | FileChannelImpl.WRITE);
            try
              {
                c.writeAt(data, start, count, position + start);
              }
            finally
              {
                c.close();
              }
          }
      }
    catch (IOException e)
      {
        // MappedByteBuffer.force() has no way to tell it. Try it again later
        synchronized (this)
          {
            if (start < from)
              from = start;
            if (start + count > to)
              to = start + count;
          }
      }
  }
}
