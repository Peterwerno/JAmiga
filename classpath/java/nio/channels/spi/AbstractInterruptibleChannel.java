/*
 * File:    classpath/java/nio/channels/spi/AbstractInterruptibleChannel.java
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
import java.nio.channels.AsynchronousCloseException;
import java.nio.channels.Channel;
import java.nio.channels.ClosedByInterruptException;
import java.nio.channels.InterruptibleChannel;

/**
 * A channel that is closed when a thread that waits in it is interrupted
 */
public abstract class AbstractInterruptibleChannel implements Channel, InterruptibleChannel
{
  private final Object closeLock = new Object();
  private volatile boolean closed;
  /** This thread was interrupted in begin() ... end() */
  private volatile Thread interrupted;
  private Interrupts.Target target;

  protected AbstractInterruptibleChannel()
  {
  }

  public final void close() throws IOException
  {
    synchronized (closeLock)
      {
        if (closed)
          return;
        closed = true;
        implCloseChannel();
      }
  }

  protected abstract void implCloseChannel() throws IOException;

  public final boolean isOpen()
  {
    return ! closed;
  }

  protected final void begin()
  {
    if (target == null)
      target = new Interrupts.Target()
      {
        public void interrupted(Thread thread)
        {
          synchronized (closeLock)
            {
              if (closed)
                return;
              interrupted = thread;
              closed = true;
              try
                {
                  implCloseChannel();
                }
              catch (IOException e)
                {
                }
            }
        }
      };
    Interrupts.begin(target);
  }

  protected final void end(boolean completed) throws AsynchronousCloseException
  {
    Interrupts.end();
    if (interrupted == Thread.currentThread())
      {
        interrupted = null;
        throw new ClosedByInterruptException();
      }
    if (! completed && closed)
      throw new AsynchronousCloseException();
  }
}
