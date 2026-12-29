/*
 * File:    classpath/java/nio/Buffer.java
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

/**
 * What all buffers have in common: capacity, limit, position and mark
 */
public abstract class Buffer
{
  final int cap;
  int limit;
  int pos;
  int mark;

  Buffer(int capacity, int limit, int position, int mark)
  {
    if (capacity < 0)
      throw new IllegalArgumentException();
    cap = capacity;
    this.limit = limit;
    pos = position;
    this.mark = mark;
  }

  public final int capacity()
  {
    return cap;
  }

  public final Buffer clear()
  {
    limit = cap;
    pos = 0;
    mark = -1;
    return this;
  }

  public final Buffer flip()
  {
    limit = pos;
    pos = 0;
    mark = -1;
    return this;
  }

  public final boolean hasRemaining()
  {
    return pos < limit;
  }

  public abstract boolean isReadOnly();

  public final int limit()
  {
    return limit;
  }

  public final Buffer limit(int newLimit)
  {
    if (newLimit < 0 || newLimit > cap)
      throw new IllegalArgumentException();
    if (mark > newLimit)
      mark = -1;
    if (pos > newLimit)
      pos = newLimit;
    limit = newLimit;
    return this;
  }

  public final Buffer mark()
  {
    mark = pos;
    return this;
  }

  public final int position()
  {
    return pos;
  }

  public final Buffer position(int newPosition)
  {
    if (newPosition < 0 || newPosition > limit)
      throw new IllegalArgumentException();
    if (mark > newPosition)
      mark = -1;
    pos = newPosition;
    return this;
  }

  public final int remaining()
  {
    return limit - pos;
  }

  public final Buffer reset()
  {
    if (mark < 0)
      throw new InvalidMarkException();
    pos = mark;
    return this;
  }

  public final Buffer rewind()
  {
    pos = 0;
    mark = -1;
    return this;
  }

  // For the buffers of all types. n is the size of the value.

  /** Where the next value is read from; moves the position */
  final int nextGet(int n)
  {
    int p = pos;
    if (limit - p < n)
      throw new BufferUnderflowException();
    pos = p + n;
    return p;
  }

  final int nextPut(int n)
  {
    int p = pos;
    if (limit - p < n)
      throw new BufferOverflowException();
    pos = p + n;
    return p;
  }

  final int check(int index, int n)
  {
    if (index < 0 || n > limit - index)
      throw new IndexOutOfBoundsException();
    return index;
  }

  static void checkRange(int size, int offset, int length)
  {
    if (offset < 0 || length < 0 || length > size - offset)
      throw new IndexOutOfBoundsException();
  }

  public String toString()
  {
    return getClass().getName() + "[pos=" + pos + " lim=" + limit + " cap=" + cap + "]";
  }
}
