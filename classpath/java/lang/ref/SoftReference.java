/*
 * File:    classpath/java/lang/ref/SoftReference.java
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
 * Keeps its object as long as there is enough memory: for caches. The less
 * memory is free, the sooner objects go that nobody has asked for lately.
 */
public class SoftReference extends Reference
{
  public SoftReference(Object referent)
  {
    super(referent, null, SOFT);
  }

  public SoftReference(Object referent, ReferenceQueue queue)
  {
    super(referent, queue, SOFT);
  }

  public Object get()
  {
    age = 0;
    return referent;
  }
}
