/*
 * File:    classpath/java/lang/ref/ReferenceQueue.java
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
package java.lang.ref;

/**
 * Gets the references whose objects are gone. The VM puts them in after a
 * round of the GC, in whatever thread that was. So nothing in here may
 * create an object while the lock is held, and the lock is not the queue
 * itself, which a program could have locked.
 */
public class ReferenceQueue
{
  private final Object lock = new Object();
  private Reference first;

  public ReferenceQueue()
  {
  }

  boolean enqueue(Reference r)
  {
    synchronized (lock)
      {
        if (r.queue != this)
          return false;
        r.queue = null;
        r.nextOnQueue = first == null ? r : first;
        first = r;
        lock.notifyAll();
        return true;
      }
  }

  /** The lock must be held. */
  private Reference take()
  {
    Reference r = first;
    if (r != null)
      {
        first = r.nextOnQueue == r ? null : r.nextOnQueue;
        r.nextOnQueue = null;
      }
    return r;
  }

  public Reference poll()
  {
    if (first == null)
      return null;
    synchronized (lock)
      {
        return take();
      }
  }

  public Reference remove() throws InterruptedException
  {
    return remove(0);
  }

  public Reference remove(long timeout) throws InterruptedException
  {
    if (timeout < 0)
      throw new IllegalArgumentException("Negative timeout value");
    long end = timeout == 0 ? 0 : System.currentTimeMillis() + timeout;
    synchronized (lock)
      {
        while (first == null)
          {
            long left = 0;
            if (timeout != 0)
              {
                left = end - System.currentTimeMillis();
                if (left <= 0)
                  return null;
                if (left > timeout)     // the clock was set back
                  left = timeout;
              }
            lock.wait(left);
          }
        return take();
      }
  }
}
