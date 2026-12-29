/*
 * File:    classpath/gnu/java/nio/Interrupts.java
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

/**
 * Which threads wait in a channel or a selector: Thread.interrupt() closes the
 * channel or wakes the selector
 */
public final class Interrupts
{
  public interface Target
  {
    void interrupted(Thread thread);
  }

  private static final Object lock = new Object();
  private static Thread[] threads = new Thread[4];
  private static Target[] targets = new Target[4];
  private static int count;

  private Interrupts()
  {
  }

  /** The current thread may wait from now on */
  public static void begin(Target target)
  {
    Thread me = Thread.currentThread();
    synchronized (lock)
      {
        if (count == threads.length)
          {
            Thread[] t = new Thread[count * 2];
            Target[] u = new Target[count * 2];
            System.arraycopy(threads, 0, t, 0, count);
            System.arraycopy(targets, 0, u, 0, count);
            threads = t;
            targets = u;
          }
        threads[count] = me;
        targets[count++] = target;
      }
    if (me.isInterrupted())
      target.interrupted(me);
  }

  public static void end()
  {
    Thread me = Thread.currentThread();
    synchronized (lock)
      {
        int i = find(me);
        if (i < 0)
          return;
        count--;
        for (; i < count; i++)
          {
            threads[i] = threads[i + 1];
            targets[i] = targets[i + 1];
          }
        threads[count] = null;
        targets[count] = null;
      }
  }

  /** Called by Thread.interrupt() */
  public static void interrupted(Thread thread)
  {
    Target target = null;
    synchronized (lock)
      {
        int i = find(thread);
        if (i >= 0)
          target = targets[i];
      }
    if (target != null)
      target.interrupted(thread);
  }

  private static int find(Thread thread)
  {
    int i = count - 1;
    while (i >= 0 && threads[i] != thread)
      i--;
    return i;
  }
}
