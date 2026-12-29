/*
 * File:    classpath/gnu/java/nio/SelectorImpl.java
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

import de.jamiga.io.Net;

import java.io.IOException;
import java.nio.channels.ClosedSelectorException;
import java.nio.channels.IllegalSelectorException;
import java.nio.channels.SelectionKey;
import java.nio.channels.Selector;
import java.nio.channels.spi.AbstractSelectableChannel;
import java.nio.channels.spi.AbstractSelector;
import java.nio.channels.spi.SelectorProvider;
import java.util.Collections;
import java.util.HashSet;
import java.util.Iterator;
import java.util.Set;

/**
 * Waits for sockets and pipes. The network process waits for the sockets
 * (Net.select()); pipes are only memory and call changed(). So a selector for
 * pipes needs no TCP/IP stack.
 */
final class SelectorImpl extends AbstractSelector
{
  private static int count;

  /** The number for Net.select() and Net.wake() */
  private final int id;

  private final HashSet keys = new HashSet();
  private final Set publicKeys = Collections.unmodifiableSet(keys);
  private final Selected selected = new Selected();

  // The lock for the next three. Never taken for long.
  private final Object lock = new Object();
  /** wakeup() was called */
  private boolean woken;
  /** A pipe may be ready */
  private boolean changed;
  /** The thread is in Net.select() */
  private boolean inNet;

  /** Programs may only remove keys */
  private static final class Selected extends HashSet
  {
    public boolean add(Object key)
    {
      throw new UnsupportedOperationException();
    }

    void put(Object key)
    {
      super.add(key);
    }
  }

  SelectorImpl(SelectorProvider provider)
  {
    super(provider);
    synchronized (SelectorImpl.class)
      {
        id = ++count;
      }
  }

  private void check()
  {
    if (! isOpen())
      throw new ClosedSelectorException();
  }

  public Set keys()
  {
    check();
    return publicKeys;
  }

  public Set selectedKeys()
  {
    check();
    return selected;
  }

  protected SelectionKey register(AbstractSelectableChannel channel, int ops, Object attachment)
  {
    if (! (channel instanceof NIOChannel))
      throw new IllegalSelectorException();
    SelectionKeyImpl key = new SelectionKeyImpl(channel, this);
    key.attach(attachment);
    synchronized (keys)
      {
        check();
        keys.add(key);
      }
    key.interestOps(ops);
    ((NIOChannel) channel).addSelector(this);
    return key;
  }

  private void remove(SelectionKeyImpl key)
  {
    keys.remove(key);
    selected.remove(key);
    ((NIOChannel) key.channel()).removeSelector(this);
    deregister(key);
  }

  private void removeCancelled()
  {
    Set cancelled = cancelledKeys();
    Object[] all;
    synchronized (cancelled)
      {
        if (cancelled.isEmpty())
          return;
        all = cancelled.toArray();
        cancelled.clear();
      }
    for (int i = 0; i < all.length; i++)
      remove((SelectionKeyImpl) all[i]);
  }

  protected void implCloseSelector() throws IOException
  {
    wakeup();
    // (waits until select() has ended)
    synchronized (this)
      {
        synchronized (keys)
          {
            synchronized (selected)
              {
                Object[] all = keys.toArray();
                for (int i = 0; i < all.length; i++)
                  remove((SelectionKeyImpl) all[i]);
                selected.clear();
              }
          }
      }
  }

  public Selector wakeup()
  {
    synchronized (lock)
      {
        woken = true;
        wake();
      }
    return this;
  }

  /** Something has changed in a pipe */
  void changed()
  {
    synchronized (lock)
      {
        changed = true;
        wake();
      }
  }

  private void wake()
  {
    lock.notifyAll();
    if (inNet)
      Net.wake(id);
  }

  public int selectNow() throws IOException
  {
    return select(-1, true);
  }

  public int select() throws IOException
  {
    return select(-1, false);
  }

  public int select(long timeout) throws IOException
  {
    if (timeout < 0)
      throw new IllegalArgumentException("Negative timeout");
    return select(timeout == 0 ? -1 : timeout, false);
  }

  private int select(long timeout, boolean now) throws IOException
  {
    synchronized (this)
      {
        check();
        synchronized (keys)
          {
            synchronized (selected)
              {
                try
                  {
                    begin();
                    return doSelect(timeout, now);
                  }
                finally
                  {
                    end();
                    synchronized (lock)
                      {
                        woken = false;
                      }
                  }
              }
          }
      }
  }

  private int doSelect(long timeout, boolean now) throws IOException
  {
    long end = timeout < 0 ? 0 : System.currentTimeMillis() + timeout;
    for (;;)
      {
        removeCancelled();
        synchronized (lock)
          {
            changed = false;
          }
        int size = keys.size();
        SelectionKeyImpl[] key = new SelectionKeyImpl[size];
        int[] ready = new int[size];
        // For Net.select(): socket and operations of each
        int[] sockets = new int[size * 2];
        int[] index = new int[size];
        int n = 0;
        boolean any = false;
        Iterator it = keys.iterator();
        for (int i = 0; i < size; i++)
          {
            key[i] = (SelectionKeyImpl) it.next();
            if (! key[i].isValid())
              continue;
            NIOChannel channel = (NIOChannel) key[i].channel();
            int interest = key[i].interest;
            int ops = channel.waitFor(interest);
            int socket = ops == 0 ? -1 : channel.getSocket();
            if (socket >= 0)
              {
                sockets[n * 2] = socket;
                sockets[n * 2 + 1] = ops;
                index[n++] = i;
              }
            ready[i] = channel.readyNow() & interest;
            if (ready[i] != 0)
              any = true;
          }

        long left = timeout < 0 ? 0 : end - System.currentTimeMillis();
        boolean stop = now || any || timeout >= 0 && left <= 0;
        if (left > 1000000000)
          left = 1000000000;
        synchronized (lock)
          {
            if (woken)
              stop = true;
            if (! stop && changed)
              continue;
            if (n == 0 && ! stop)
              {
                try
                  {
                    lock.wait(left);
                  }
                catch (InterruptedException e)
                  {
                    // the program finds this out itself
                    woken = true;
                    Thread.currentThread().interrupt();
                  }
                continue;
              }
            inNet = n > 0;
          }
        if (n > 0)
          {
            int found;
            try
              {
                found = Net.select(id, sockets, n, stop ? -1 : (int) left);
              }
            finally
              {
                synchronized (lock)
                  {
                    inNet = false;
                  }
              }
            Net.check(found, Net.OTHER);
            if (found == 0 && ! stop)
              continue;
            for (int i = 0; i < n; i++)
              {
                SelectionKeyImpl k = key[index[i]];
                ready[index[i]] |= ((NIOChannel) k.channel()).translate(sockets[i * 2 + 1]) & k.interest;
              }
          }
        int result = 0;
        for (int i = 0; i < size; i++)
          if (ready[i] != 0 && update(key[i], ready[i]))
            result++;
        removeCancelled();
        return result;
      }
  }

  /** Returns whether there is something new */
  private boolean update(SelectionKeyImpl key, int ready)
  {
    if (! key.isValid())
      return false;
    if (! selected.contains(key))
      {
        key.ready = ready;
        selected.put(key);
        return true;
      }
    int old = key.ready;
    key.ready = old | ready;
    return key.ready != old;
  }
}
