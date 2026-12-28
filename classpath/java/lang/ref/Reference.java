/*
 * File:    classpath/java/lang/ref/Reference.java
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
 * A reference that the garbage collector (src/gc.c) knows: it does not keep
 * its object alive, or only as long as there is enough memory.
 */
public abstract class Reference
{
  /* Kinds; a SoftReference has 0 or more, see age */
  static final int SOFT = 0;
  static final int WEAK = -1;
  static final int PHANTOM = -2;

  /** The object. The GC sets this to null. */
  Object referent;

  /** Where it goes when the object is gone; null: nowhere, or it was there. */
  volatile ReferenceQueue queue;

  /** The next one in the queue, the last one has itself; null: in no queue. */
  Reference nextOnQueue;

  /** The kind. Of a SoftReference: rounds of the GC since the last get(). */
  int age;

  /** Only for the GC: its list of references. Not an object for Java. */
  private int gcNext;

  Reference(Object referent, ReferenceQueue queue, int kind)
  {
    this.referent = referent;
    this.queue = queue;
    age = kind;
    if (referent != null)
      watch(this);
  }

  /** From now on the GC does not follow the field referent. */
  private static native void watch(Reference r);

  public Object get()
  {
    return referent;
  }

  public void clear()
  {
    referent = null;
  }

  public boolean isEnqueued()
  {
    return nextOnQueue != null;
  }

  public boolean enqueue()
  {
    return toQueue();
  }

  /**
   * Also called by the VM after the GC has cleared the reference (not
   * enqueue(), which a program can override).
   */
  final boolean toQueue()
  {
    ReferenceQueue q = queue;
    return q != null && q.enqueue(this);
  }
}
