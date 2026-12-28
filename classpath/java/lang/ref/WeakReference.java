/*
 * File:    classpath/java/lang/ref/WeakReference.java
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
 * Does not keep its object: get() gives null when nothing else refers to it.
 */
public class WeakReference extends Reference
{
  public WeakReference(Object referent)
  {
    super(referent, null, WEAK);
  }

  public WeakReference(Object referent, ReferenceQueue queue)
  {
    super(referent, queue, WEAK);
  }
}
