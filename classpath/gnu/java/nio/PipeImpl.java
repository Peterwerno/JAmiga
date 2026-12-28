/*
 * File:    classpath/gnu/java/nio/PipeImpl.java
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
import java.nio.ByteBuffer;
import java.nio.channels.ClosedChannelException;
import java.nio.channels.Pipe;
import java.nio.channels.SelectionKey;
import java.nio.channels.spi.SelectorProvider;
import java.util.ArrayList;

/**
 * A pipe in memory, for the threads of the program
 */
final class PipeImpl extends Pipe
{
  private static final int SIZE = 8192;

  // The lock for the rest
  private final Object lock = new Object();
  private final byte[] data = new byte[SIZE];
  private int start;
  private int count;
  private boolean sourceClosed;
  private boolean sinkClosed;
  private final ArrayList selectors = new ArrayList(2);

  private final Source source;
  private final Sink sink;

  PipeImpl(SelectorProvider provider)
  {
    source = new Source(provider);
    sink = new Sink(provider);
  }

  public Pipe.SourceChannel source()
  {
    return source;
  }

  public Pipe.SinkChannel sink()
  {
    return sink;
  }

  /** Not with the lock: a selector asks for readyNow() */
  private void changed()
  {
    Object[] all;
    synchronized (lock)
      {
        lock.notifyAll();
        if (selectors.isEmpty())
          return;
        all = selectors.toArray();
      }
    for (int i = 0; i < all.length; i++)
      ((SelectorImpl) all[i]).changed();
  }

  private void addSelector(SelectorImpl selector)
  {
    synchronized (lock)
      {
        selectors.add(selector);
      }
  }

  private void removeSelector(SelectorImpl selector)
  {
    synchronized (lock)
      {
        selectors.remove(selector);
      }
  }

  private int read(ByteBuffer dst, boolean block) throws InterruptedException
  {
    int n;
    synchronized (lock)
      {
        while (count == 0 && ! sinkClosed && block && ! sourceClosed)
          lock.wait();
        if (sourceClosed)
          return -1;
        if (count == 0)
          return sinkClosed ? -1 : 0;
        n = Math.min(count, dst.remaining());
        int first = Math.min(n, SIZE - start);
        dst.put(data, start, first);
        dst.put(data, 0, n - first);
        start = (start + n) % SIZE;
        count -= n;
      }
    changed();
    return n;
  }

  private int write(ByteBuffer src, boolean block) throws IOException, InterruptedException
  {
    int all = 0;
    while (src.hasRemaining())
      {
        synchronized (lock)
          {
            while (count == SIZE && block && ! sourceClosed && ! sinkClosed)
              lock.wait();
            if (sinkClosed)
              return all;
            if (sourceClosed)
              throw new IOException("Broken pipe");
            if (count == SIZE)
              return all;
            int end = (start + count) % SIZE;
            int n = Math.min(src.remaining(), Math.min(SIZE - count, SIZE - end));
            src.get(data, end, n);
            count += n;
            all += n;
          }
        changed();
      }
    return all;
  }

  private final class Source extends Pipe.SourceChannel implements NIOChannel
  {
    private final Object readLock = new Object();

    Source(SelectorProvider provider)
    {
      super(provider);
    }

    protected void implCloseSelectableChannel()
    {
      synchronized (lock)
        {
          sourceClosed = true;
        }
      changed();
    }

    protected void implConfigureBlocking(boolean block)
    {
    }

    public int read(ByteBuffer dst) throws IOException
    {
      Buffers.checkWritable(dst);
      synchronized (readLock)
        {
          if (! isOpen())
            throw new ClosedChannelException();
          if (! dst.hasRemaining())
            return 0;
          boolean done = false;
          try
            {
              begin();
              int n = PipeImpl.this.read(dst, isBlocking());
              done = isOpen();
              return n;
            }
          catch (InterruptedException e)
            {
              // closes the channel, and end() throws the exception
              Thread.currentThread().interrupt();
              return 0;
            }
          finally
            {
              end(done);
            }
        }
    }

    public long read(ByteBuffer[] dsts) throws IOException
    {
      return read(dsts, 0, dsts.length);
    }

    public long read(ByteBuffer[] dsts, int offset, int length) throws IOException
    {
      return Buffers.read(this, dsts, offset, length);
    }

    public int getSocket()
    {
      return -1;
    }

    public int waitFor(int interest)
    {
      return 0;
    }

    public int translate(int ready)
    {
      return 0;
    }

    public int readyNow()
    {
      synchronized (lock)
        {
          return count > 0 || sinkClosed ? SelectionKey.OP_READ : 0;
        }
    }

    public void addSelector(SelectorImpl selector)
    {
      PipeImpl.this.addSelector(selector);
    }

    public void removeSelector(SelectorImpl selector)
    {
      PipeImpl.this.removeSelector(selector);
    }
  }

  private final class Sink extends Pipe.SinkChannel implements NIOChannel
  {
    private final Object writeLock = new Object();

    Sink(SelectorProvider provider)
    {
      super(provider);
    }

    protected void implCloseSelectableChannel()
    {
      synchronized (lock)
        {
          sinkClosed = true;
        }
      changed();
    }

    protected void implConfigureBlocking(boolean block)
    {
    }

    public int write(ByteBuffer src) throws IOException
    {
      synchronized (writeLock)
        {
          if (! isOpen())
            throw new ClosedChannelException();
          boolean done = false;
          try
            {
              begin();
              int n = PipeImpl.this.write(src, isBlocking());
              done = isOpen();
              return n;
            }
          catch (InterruptedException e)
            {
              // closes the channel, and end() throws the exception
              Thread.currentThread().interrupt();
              return 0;
            }
          finally
            {
              end(done);
            }
        }
    }

    public long write(ByteBuffer[] srcs) throws IOException
    {
      return write(srcs, 0, srcs.length);
    }

    public long write(ByteBuffer[] srcs, int offset, int length) throws IOException
    {
      return Buffers.write(this, srcs, offset, length);
    }

    public int getSocket()
    {
      return -1;
    }

    public int waitFor(int interest)
    {
      return 0;
    }

    public int translate(int ready)
    {
      return 0;
    }

    public int readyNow()
    {
      synchronized (lock)
        {
          return count < SIZE || sourceClosed ? SelectionKey.OP_WRITE : 0;
        }
    }

    public void addSelector(SelectorImpl selector)
    {
      PipeImpl.this.addSelector(selector);
    }

    public void removeSelector(SelectorImpl selector)
    {
      PipeImpl.this.removeSelector(selector);
    }
  }
}
